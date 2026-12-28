#include "enrollment.h"
#include "theme.h"
#include "hardware.h"

#include "storage.h"
#include "profile.h"
static QString choosePicture(QWidget *parent) {
    QDialog d(parent);
    d.setWindowTitle("Account picture");
    lake::style(d);
    auto box=new QVBoxLayout(&d);
    box->addWidget(new QLabel("<h2>Choose your account picture</h2>For the account you create in the next wizard. You can change it later in Settings."));
    auto grid=new QGridLayout;
    box->addLayout(grid);
    auto group=new QButtonGroup(&d);
    for(int i=0;i<profile::names.size();++i) {
        auto name=profile::names[i];
        auto b=new QToolButton;
        b->setText(name);
        b->setIcon(QIcon(profile::path(name)));
        b->setIconSize({108,108});
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setCheckable(true);
        b->setStyleSheet("QToolButton {padding:10px;border-radius:14px;border:2px solid transparent} QToolButton:checked,QToolButton:focus{border-color:"+lake::accent()+"}");
        group->addButton(b,i);
        grid->addWidget(b,i/4,i%4);
    }
    group->button(0)->setChecked(true);
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Cancel|QDialogButtonBox::Ok);
    buttons->button(QDialogButtonBox::Ok)->setText("Continue");
    buttons->button(QDialogButtonBox::Ok)->setObjectName("go");
    QObject::connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    box->addWidget(buttons);
    if(!d.exec())return {};
    return profile::names.at(group->checkedId());
}
static int tests() {
    using namespace storage;
    if(resizeLimit(112*GiB,80*MiB,0)!=48 || resizeLimit(64*GiB,1,0) ||
       resizeLimit(150*GiB,100*GiB,2*GiB)!=32 || resizeLimit(200*GiB,150*GiB,0)!=20 ||
       resizeLimit(112*GiB,0,0) || resizeLimit(112*GiB,120*GiB,0)) return 10;
    const QJsonObject fresh{{"partitions",QJsonArray{"efi","linux"}}};
    const QJsonObject windows{{"id","original"},{"partitions",QJsonArray{"windows"}}};
    QJsonObject combined{{"id","original"},{"partitions",QJsonArray{"windows","efi","linux"}}};
    if (!preserved({},fresh,false) || preserved(windows,fresh,false) || preserved({},fresh,true)) return 7;
    if (!preserved(windows,combined,true)) return 8;
    combined["partitions"]=QJsonArray{"modified","efi","linux"};
    if (preserved(windows,combined,true)) return 9;
    for(int sector:{512,4096}) {
        auto m=MiB/sector, total=80000*m;
        QList<Gap> parts{{75000*m,100*m},{m,5000*m}};
        Gap gap=largest(total,sector,parts,34,total-34);
        if(gap.start!=5001*m || gap.count!=69999*m) return 1;
        if(largest(total,sector,{{m,70000*m}},34,total-34).count) return 2;
        if(largest(total,sector,{{m,10*m},{5*m,20*m}},34,total-34).count) return 3;
        if(largest(total,sector,{{m,total}},34,total-34).count) return 4;
        if(largest(total,sector,{{m,0}},34,total-34).count) return 5;
        if(largest(total,sector,{{m,20000*m},{40000*m,20000*m}},34,total-34).count) return 6;
    }
    return 0;
}
int main(int argc,char **argv) {
    if (argc==2 && QString(argv[1])=="--test") return tests();
    QApplication app(argc,argv);
    if(app.arguments().contains("--preview-picture"))return choosePicture(nullptr).isEmpty()?1:0;
    QWidget window;
    window.setWindowTitle("Install sysVoid OS");
    window.setWindowIcon(lake::icon("start"));
    window.resize(920,610);
    window.setObjectName("base");
    lake::style(window);
    auto row=new QHBoxLayout(&window);
    row->setContentsMargins(0,0,0,0);
    struct Rail : QLabel {
        using QLabel::QLabel;
        QPixmap picture{"/usr/share/sysvoid-os/night.png"};
        void paintEvent(QPaintEvent *event) override {
            QPainter painter(this);
            QSize size=picture.size().scaled(this->size(),Qt::KeepAspectRatioByExpanding);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.drawPixmap(QRect((width()-size.width())/2,(height()-size.height())/2,size.width(),size.height()),picture);
            painter.fillRect(rect(),QColor(12,28,45,140));
            painter.end();
            QLabel::paintEvent(event);
        }
    };
    auto rail=new Rail("Install sysVoid OS\n\n\nStorage & graphics\n\nLanguage & region\n\nKeyboard\n\nAccount\n\nReview & install");
    rail->setObjectName("rail");
    rail->setStyleSheet("QLabel#rail {background:transparent;color:white; padding:24px;}");
    rail->setAlignment(Qt::AlignTop);
    row->addWidget(rail);
    auto body=new QVBoxLayout;
    row->addLayout(body,1);
    body->setContentsMargins(26,24,32,24);
    body->setSpacing(9);
    auto label=[&](QString text,QString id=""){
        auto l=new QLabel(text);
        l->setObjectName(id);
        l->setWordWrap(true);
        body->addWidget(l);
        return l;
    };
    label("Storage and graphics")->setStyleSheet("font-size:26px;font-weight:600");
    QProcess inspect;
    inspect.start("/usr/bin/sudo",{"-n","/usr/sbin/sysvoid-provision","--inspect"});
    QProgressDialog scanning("Checking disks and NTFS resize limits…",QString(),0,0);
    scanning.setWindowTitle("Install sysVoid OS");
    scanning.setCancelButton(nullptr);
    scanning.setMinimumDuration(0);
    scanning.show();
    while (inspect.state()!=QProcess::NotRunning) {
        inspect.waitForFinished(100);
        app.processEvents();
    }
    scanning.hide();
    auto drives=QJsonDocument::fromJson(inspect.readAllStandardOutput()).array();
    if (inspect.state()!=QProcess::NotRunning || inspect.exitStatus()!=QProcess::NormalExit || inspect.exitCode()) drives={};
    auto choices=new QComboBox;
    choices->addItem("Choose a destination");
    QStringList blocked;
    for(auto v:drives){
        auto d=v.toObject();
        if(d.contains("error")) blocked<<d["error"].toString();
        else {
            if(d["count"].toInteger()>0)
                choices->addItem((d["shared"].toBool()?"Unallocated space  ·  ":"Blank drive  ·  ")+d["summary"].toString(),d);
            if(!d["windows"].toObject().isEmpty()){
                d.insert("resize",true);
                choices->addItem("Shrink Windows  ·  "+d["summary"].toString(),d);
            }
        }
    }
    body->addWidget(choices);
    auto sizes=new QHBoxLayout;
    body->addLayout(sizes);
    auto caption=new QLabel("sysVoid OS space");
    sizes->addWidget(caption);
    auto slider=new QSlider(Qt::Horizontal);
    auto amount=new QSpinBox;
    amount->setSuffix(" GiB");
    amount->setKeyboardTracking(false);
    sizes->addWidget(slider,1);
    sizes->addWidget(amount);
    auto details=label("","card");
    details->setTextFormat(Qt::PlainText);
    auto confirm=new QCheckBox("I verified this destination and backed up my data");
    body->addWidget(confirm);
    auto consent=new QCheckBox("I agree to shrink Windows and will keep the computer powered on");
    body->addWidget(consent);
    auto cards=sysvoid::adapters();
    auto sb=sysvoid::secureBoot();
    QString info="Secure Boot    "+sb;
    for (auto &c:cards) info+="\n"+c.name+"   ·   "+c.driver;
    label(info,"card")->setTextFormat(Qt::PlainText);
    auto gpu=new QCheckBox("Install NVIDIA 620.85.02 open kernel modules and driver offline");
    gpu->setVisible(sysvoid::nvidia(cards));
    gpu->setEnabled(sb!="Unknown");
    body->addWidget(gpu);
    if (sysvoid::nvidia(cards)) label("Select only for a supported Turing or newer GPU. Leave unchecked for the standard Linux graphics stack.");
    QString pin;
    auto buttons=new QHBoxLayout;
    body->addLayout(buttons);
    buttons->addStretch();
    auto cancel=new QPushButton("Cancel"), next=new QPushButton("Continue");
    next->setObjectName("go");
    buttons->addWidget(cancel);
    buttons->addWidget(next);
    auto refresh=[&] {
        bool enroll=gpu->isChecked() && sb=="Enabled";
        next->setText(choices->currentData().toJsonObject()["resize"].toBool()?"Prepare space":enroll?"Review Secure Boot":"Continue");
        next->setEnabled(choices->currentIndex()>0 && confirm->isChecked() && (consent->isHidden() || consent->isChecked()));
    };
    auto updateSize=[&] {
        confirm->setChecked(false);
        consent->setChecked(false);
        const auto d=choices->currentData().toJsonObject();
        if(d.isEmpty()) return;
        auto win=d["windows"].toObject();
        auto size=amount->value();
        if(d["resize"].toBool()){
            auto remaining=win["bytes"].toInteger()+win["adjacent"].toInteger()-size*storage::GiB;
            details->setText(QString("Windows on %1   %2 → %3 GiB\nFree %4 GiB, then restart into Windows for its disk check. Return to the USB to install. Resizing can cause data loss.")
                .arg(win["device"].toString()).arg(win["bytes"].toInteger()/double(storage::GiB),0,'f',2)
                .arg(remaining/double(storage::GiB),0,'f',2).arg(size));
        } else details->setText((d["shared"].toBool()?QString("Keep existing partitions. "):QString("Create a new GPT on the blank disk. "))+
                QString("Use %1 GiB of unallocated space, including 512 MiB for boot.").arg(size));
        refresh();
    };
    auto selection=[&]{
        const auto d=choices->currentData().toJsonObject();
        auto win=d["windows"].toObject();
        bool resize=d["resize"].toBool();
        consent->setVisible(resize);
        gpu->setEnabled(!resize && sb!="Unknown");
        slider->setVisible(!d.isEmpty());
        caption->setVisible(!d.isEmpty());
        amount->setVisible(!d.isEmpty());
        confirm->setEnabled(!d.isEmpty());
        if(d.isEmpty()) {
            auto msg=blocked.isEmpty()?QString::fromUtf8(inspect.readAllStandardError()).trimmed():blocked.join("\n");
            details->setText(choices->count()>1?"Choose an installation plan. Use existing unallocated space to avoid resizing Windows.":
                "No safe target. "+msg.left(400));
        } else {
            int min=resize?qMax(32,int(win["adjacent"].toInteger()/storage::GiB)+1):32;
            int max=resize?win["limit"].toInt():int(d["count"].toInteger()*d["sector"].toInt()/storage::GiB);
            slider->setRange(min,max);
            amount->setRange(min,max);
            amount->setValue(resize?min:max);
            slider->setValue(amount->value());
        }
        updateSize();
        refresh();
    };
    QObject::connect(slider,&QSlider::valueChanged,amount,&QSpinBox::setValue);
    QObject::connect(amount,&QSpinBox::valueChanged,slider,&QSlider::setValue);
    QObject::connect(amount,&QSpinBox::valueChanged,updateSize);
    QObject::connect(consent,&QCheckBox::toggled,refresh);
    QObject::connect(choices,&QComboBox::currentIndexChanged,selection);
    QObject::connect(confirm,&QCheckBox::toggled,refresh);
    selection();
    QObject::connect(gpu,&QCheckBox::toggled,refresh);
    QObject::connect(cancel,&QPushButton::clicked,&window,&QWidget::close);
    QProcess helper;
    QObject::connect(next,&QPushButton::clicked,[&]{
        auto disk=choices->currentData().toJsonObject();
        if(!next->isEnabled() || helper.state()!=QProcess::NotRunning) return;
        bool resize=disk["resize"].toBool();
        if(resize && QMessageBox::warning(&window,"Confirm Windows resize",details->text()+
                "\n\nShrink Windows now? This changes your disk immediately. Only continue with a verified backup and reliable power.\n\nSetup will stop after resizing. Boot Windows and let it finish checking the disk before installing sysVoid OS.",
                QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes) return;
        if(resize){
            helper.start("/usr/bin/sudo",{"-n","/usr/sbin/sysvoid-provision","--standard"});
            if(!helper.waitForStarted()){
                QMessageBox::critical(&window,"Prepare space",helper.errorString());
                return;
            }
            helper.write(disk["token"].toString().toUtf8()+":"+QByteArray::number(amount->value())+":prepare-windows\n");
            helper.closeWriteChannel();
            auto progress=new QProgressDialog("Preparing space for sysVoid OS…\nKeep the PC powered on. This can take a while.",QString(),0,0,&window);
            progress->setWindowFlags(Qt::Dialog|Qt::CustomizeWindowHint|Qt::WindowTitleHint);
            progress->setWindowModality(Qt::ApplicationModal);
            progress->setCancelButton(nullptr);
            window.hide();
            progress->show();
            app.setQuitOnLastWindowClosed(false);
            QObject::connect(&helper,&QProcess::finished,progress,&QWidget::hide);
            return;
        }
        if (gpu->isChecked() && sb=="Enabled") {
            pin=enrollment::generate();
            if (!enrollment::instructions(&window,pin)) return;
        }
        auto picture=choosePicture(&window);
        if(picture.isEmpty())return;
        helper.start("/usr/bin/sudo",{"-n","/usr/sbin/sysvoid-provision",gpu->isChecked()?"--nvidia":"--standard"});
        if (!helper.waitForStarted()) {
            QMessageBox::critical(&window,"Setup",helper.errorString());
            return;
        }
        helper.write(disk["token"].toString().toUtf8()+":"+QByteArray::number(amount->value())+":free\n");
        if (gpu->isChecked() && sb=="Enabled") helper.write(pin.toLatin1()+"\n");
        helper.write(picture.toLatin1()+"\n");
        helper.closeWriteChannel();
        window.hide();
    });
    QObject::connect(&helper,&QProcess::finished,[&](int status,QProcess::ExitStatus exit){
        const auto result=helper.readAllStandardOutput();
        if (status || exit!=QProcess::NormalExit)
            QMessageBox::warning(nullptr,"Setup",QString::fromUtf8(helper.readAllStandardError().right(900)));
        else if(result.contains("SYSVOID_CHECK_WINDOWS"))
            QMessageBox::information(nullptr,"Space prepared  ·  Check Windows next",
                "1. Shut down, remove the USB and start Windows Boot Manager.\n\n"
                "2. Do not skip the disk check. If it never runs, open Command Prompt as administrator in Windows. Run chkdsk %SystemDrive% /f, agree to schedule the check and restart Windows.\n\n3. Sign in, verify your files and check that Windows reports no outstanding errors. Stop if anything looks wrong.\n\n"
                "4. Hold Shift while choosing Shut down in Windows. Boot this USB again and choose Unallocated space on the same drive.\n\n"
                "No sysVoid partitions were created. Setup requires a clean Windows volume before installation.");
        else if(result.contains("SYSVOID_SHORT_MOK"))
            QMessageBox::warning(nullptr,"Secure Boot","Enrollment was queued, but the 30-second timeout was not accepted. Press a key immediately on the blue screen.");
        app.quit();
    });
    window.show();
    return app.exec();
}
