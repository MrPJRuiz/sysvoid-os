#include "theme.h"
#include <QDBusConnection>

int main(int argc, char **argv) {
    QApplication app(argc,argv);
    QSettings settings("sysvoid-os","welcome");
    if (app.arguments().contains("--first-login") && settings.value("done",false).toBool()) return 0;
    if (!QDBusConnection::sessionBus().registerService("org.sysvoid.Welcome")) return 0;
    if (QFile::exists("/run/live/medium/live/filesystem.squashfs")) {
        QMessageBox::information(nullptr,"Gaming Setup","Sign in after installing sysVoid OS to set up gaming.");
        return 0;
    }
    QWidget window;
    window.setObjectName("base");
    window.setWindowTitle("Gaming Setup");
    window.setWindowIcon(lake::icon("start"));
    lake::style(window);
    auto column=new QVBoxLayout(&window);
    column->setContentsMargins(32,26,32,26);
    column->setSpacing(14);
    auto header=new QHBoxLayout;
    auto wolf=new QLabel;
    wolf->setPixmap(lake::icon("start").pixmap(56,56));
    header->addWidget(wolf);
    header->addSpacing(12);
    auto title=new QLabel("Ready to play?");
    title->setStyleSheet("font:600 29px 'Noto Sans'");
    header->addWidget(title,1);
    column->addLayout(header);
    auto label=[&](QString text) {
        auto l=new QLabel(text);
        l->setWordWrap(true);
        column->addWidget(l);
        return l;
    };
    label("Choose what to install. You can return anytime in Settings → Gaming → Gaming Setup.");
    auto card=new QFrame;
    card->setObjectName("card");
    auto list=new QVBoxLayout(card);
    list->setContentsMargins(18,16,18,16);
    list->setSpacing(5);
    column->addWidget(card);
    auto option=[&](QString name,QString description) {
        auto check=new QCheckBox(name);
        check->setStyleSheet("font:600 16px 'Noto Sans';spacing:9px");
        list->addWidget(check);
        auto desc=new QLabel(description);
        desc->setWordWrap(true);
        desc->setIndent(25);
        list->addWidget(desc);
        return check;
    };
    auto libs=option("32-bit app support","Local OpenGL and Vulkan libraries for older apps and games.");
    list->addSpacing(10);
    auto steam=option("Steam","Includes 32-bit support. Steam downloads the client when you open it.");
    list->addSpacing(10);
    auto eac=option("Proton Easy Anti-Cheat Runtime","Opens the installation in Steam after sign-in. Only supported games can use it.");
    label("EA Javelin requires Windows. The Proton runtime is for Easy Anti-Cheat only.");
    auto status=label("Steam needs an internet connection. You can install the local components offline.");
    status->setStyleSheet("color:"+lake::accent());
    auto buttons=new QHBoxLayout;
    column->addLayout(buttons);
    auto skip=new QPushButton("Skip setup");
    auto later=new QPushButton("Remind me later");
    auto go=new QPushButton("Install selected");
    go->setObjectName("go");
    buttons->addWidget(skip);
    buttons->addWidget(later);
    buttons->addStretch();
    buttons->addWidget(go);
    auto finish=[&]{ settings.setValue("done",true); window.close(); };
    QObject::connect(skip,&QPushButton::clicked,finish);
    QObject::connect(later,&QPushButton::clicked,&window,&QWidget::close);
    auto update=[&]{
        if (eac->isChecked()) steam->setChecked(true);
        if (steam->isChecked()) libs->setChecked(true);
        steam->setEnabled(!eac->isChecked());
        libs->setEnabled(!steam->isChecked());
        go->setEnabled(libs->isChecked());
    };
    for (auto box:{libs,steam,eac}) QObject::connect(box,&QCheckBox::toggled,update);
    steam->setChecked(true);
    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    auto complete=[&]{
        if (steam->isChecked()) {
            QStringList args;
            if (eac->isChecked()) args << "steam://install/1826330";
            if (!QProcess::startDetached("/usr/games/steam",args)) {
                status->setText("Could not open Steam. Retry from Settings → Gaming.");
                return;
            }
        } else QMessageBox::information(&window,"Gaming Setup","32-bit libraries are installed.");
        finish();
    };
    QObject::connect(go,&QPushButton::clicked,[&]{
        if (steam->isChecked() && QFile::exists("/usr/games/steam")) { complete(); return; }
        status->setText("Approve the administrator prompt to install local packages.");
        window.setEnabled(false);
        process.start("/usr/bin/pkexec",{"/usr/libexec/sysvoid-install-games",steam->isChecked()?"steam":"compat32"});
    });
    QObject::connect(&process,&QProcess::readyRead,[&]{
        process.readAll();
        status->setText("Installing local packages…");
    });
    QObject::connect(&process,&QProcess::errorOccurred,[&]{
        window.setEnabled(true);
        status->setText("Could not run the installer. Try again from Settings → Gaming.");
    });
    QObject::connect(&process,&QProcess::finished,[&](int code,QProcess::ExitStatus exit){
        window.setEnabled(true);
        if (exit==QProcess::NormalExit && !code) complete();
        else status->setText(code==126?"Authorization canceled. You can try again.":"Setup failed. Check administrator access and available disk space, then retry.");
    });
    window.resize(570,window.sizeHint().height());
    window.show();
    return app.exec();
}
