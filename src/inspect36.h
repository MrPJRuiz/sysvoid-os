#pragma once
#include <QtWidgets>
#include <QtConcurrent>
#include <QNetworkInterface>

namespace inspect36 {
struct Report {QString label,program;QStringList args;};
inline bool enter(QString id,QFrame *body){
    QList<Report> sources;
    if(id=="kcm_pci")sources={{"Cards and drivers","/usr/bin/lspci",{"-nnk"}},{"Bus hierarchy","/usr/bin/lspci",{"-tv"}}};
    else if(id=="kcm_network")sources={{"Network adapters","/usr/bin/nmcli",{"-f","GENERAL,IP4,IP6,WIRED-PROPERTIES","device","show"}},
        {"Link statistics","/usr/bin/ip",{"-s","link"}},{"Routes","/usr/bin/ip",{"route","show"}}};
    else if(id=="kcm_firmware_security")sources={{"Platform security","/usr/bin/fwupdmgr",{"security","--no-security-fix","--no-unreported-check","--no-metadata-check"}},
        {"Secure Boot","/usr/bin/mokutil",{"--sb-state"}},{"Enrolled keys","/usr/bin/mokutil",{"--list-enrolled"}}};
    else if(id=="kcm_usb")sources={{"Connected devices","/usr/bin/lsusb",{}},{"USB hierarchy","/usr/bin/lsusb",{"-t"}}};
    else return false;
    auto layout=new QVBoxLayout(body);
    layout->setContentsMargins(16,14,16,14);
    auto bar=new QHBoxLayout;
    layout->addLayout(bar);
    auto tabs=new QComboBox;
    tabs->setAccessibleName("Show details");
    for(const auto &source:sources)tabs->addItem(source.label);
    bar->addWidget(tabs);
    auto filter=new QLineEdit;
    filter->setPlaceholderText("Find in this list");
    filter->setClearButtonEnabled(true);
    bar->addWidget(filter,1);
    auto reload=new QPushButton("Refresh");
    bar->addWidget(reload);
    auto view=new QPlainTextEdit;
    view->setReadOnly(true);
    view->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    view->setFrameShape(QFrame::NoFrame);
    layout->addWidget(view,1);
    auto copy=new QPushButton("Copy visible details");
    layout->addWidget(copy,0,Qt::AlignRight);
    QObject::connect(copy,&QPushButton::clicked,view,[view]{QApplication::clipboard()->setText(view->toPlainText());});
    auto update=[view,filter]{
        auto lines=view->property("fullText").toString().split('\n');
        if(!filter->text().isEmpty())lines=lines.filter(filter->text(),Qt::CaseInsensitive);
        view->setPlainText(lines.isEmpty()?"No matching lines":lines.join('\n'));
    };
    QObject::connect(filter,&QLineEdit::textChanged,view,update);
    auto read=[=]{
        const auto source=sources.at(tabs->currentIndex());
        for(QWidget *w:QList<QWidget*>{reload,tabs,filter,copy})w->setEnabled(false);
        view->setPlainText("Reading device information…");
        auto watcher=new QFutureWatcher<QString>(view);
        QObject::connect(watcher,&QFutureWatcher<QString>::finished,view,[=]{
            view->setProperty("fullText",watcher->result());
            update();
            for(QWidget *w:QList<QWidget*>{reload,tabs,filter,copy})w->setEnabled(true);
            watcher->deleteLater();
        });
        watcher->setFuture(QtConcurrent::run([source]()->QString{
            QProcess p;
            p.setStandardInputFile(QProcess::nullDevice());
            p.start(source.program,source.args);
            if(!p.waitForStarted(2000))return p.errorString();
            if(!p.waitForFinished(12000)){p.kill();p.waitForFinished();return "The device service did not respond. Try Refresh.";}
            auto text=QString::fromUtf8(p.readAllStandardOutput()).trimmed();
            if(p.exitCode()!=0 || p.exitStatus()!=QProcess::NormalExit){
                auto error=QString::fromUtf8(p.readAllStandardError()).trimmed();
                return "Information unavailable on this system.\n"+error+"\n"+text;
            }
            return text.isEmpty()?QStringLiteral("No devices reported."):text;
        }));
    };
    QObject::connect(reload,&QPushButton::clicked,reload,read);
    QObject::connect(tabs,&QComboBox::activated,tabs,[=]{filter->clear();read();});
    read();
    return true;
}
}
