#include <QtWidgets>
#include "hardware.h"

static int tests() {
    auto valid=[](QByteArray extra,QByteArray second=""){
        return sysvoid::checkDisks(R"({"blockdevices":[{"type":"disk","path":"/dev/sda"},{"type":"disk","path":"/dev/nvme0n1","size":85899345920)" + extra + "}" + second + "]}","/dev/sda").ok();
    };
    if (!valid("") || valid("",R"(,{"type":"disk","path":"/dev/sdb"})")) return 1;
    for (QByteArray field:{R"(,"children":[{}])",R"(,"rm":true)",R"(,"ro":true)",R"(,"tran":"usb")",R"(,"pttype":"gpt")",R"(,"fstype":"ext4")",R"(,"mountpoint":"/")"})
        if (valid(field)) return 2;
    return 0;
}
int main(int argc,char **argv) {
    if (argc==2 && QString(argv[1])=="--test") return tests();
    QApplication app(argc,argv);
    QWidget window;
    window.setWindowTitle("Install sysVoid OS");
    window.setWindowIcon(QIcon("/usr/share/sysvoid-os/icons/start.svg"));
    window.resize(860,550);
    window.setStyleSheet(R"(
        QWidget {background:white;color:#172033;font:14px "Noto Sans"}
        QLabel#rail {background:#e9f2ff;color:#174a98;padding:26px;font-weight:600}
        QLabel#card {background:#f2f5f9;border-radius:9px;padding:14px}
        QLabel#code {background:#fff3d9;border-radius:8px;padding:15px}
        QPushButton {padding:9px 25px;border:1px solid #ccd4e0;border-radius:6px}
        QPushButton#go {background:#185dc6;color:white}
        QPushButton#go:disabled {background:#abb4c1}
    )");
    auto row=new QHBoxLayout(&window);
    row->setContentsMargins(0,0,0,0);
    auto rail=new QLabel("Install sysVoid OS\n\n\nGraphics & boot\n\nLanguage & region\n\nKeyboard\n\nStorage\n\nAccount\n\nReview & install");
    rail->setObjectName("rail");
    rail->setAlignment(Qt::AlignTop);
    row->addWidget(rail);
    auto body=new QVBoxLayout;
    row->addLayout(body,1);
    body->setContentsMargins(26,24,32,24);
    body->setSpacing(14);
    auto label=[&](QString text,QString id=""){
        auto l=new QLabel(text);
        l->setObjectName(id);
        l->setWordWrap(true);
        body->addWidget(l);
        return l;
    };
    label("Graphics & boot")->setStyleSheet("font-size:26px;font-weight:600");
    auto disk=sysvoid::target();
    auto cards=sysvoid::adapters();
    auto sb=sysvoid::secureBoot();
    QString info="Secure Boot    "+sb;
    for (auto &c:cards) info+="\n"+c.name+"   ·   "+c.driver;
    label(info,"card")->setTextFormat(Qt::PlainText);
    auto gpu=new QCheckBox("Install NVIDIA 620 open kernel modules and driver offline");
    gpu->setVisible(sysvoid::nvidia(cards));
    gpu->setEnabled(sb!="Unknown");
    body->addWidget(gpu);
    if (sysvoid::nvidia(cards)) label("Select only for a supported Turing or newer GPU. Leave unchecked for the standard Linux graphics stack.");
    auto pin=QString::number(QRandomGenerator::system()->bounded(100000000)).rightJustified(8,'0');
    auto code=label("<b>One-time enrollment code &nbsp; "+pin+"</b><br>On reboot press any key. Choose Enroll MOK → Continue → Yes. Enter the digits, then choose Reboot. Only enroll the key you requested here.","code");
    auto saved=new QCheckBox("I saved my enrollment code");
    body->addWidget(saved);
    if (disk.ok()) label("Dual boot on separate drives: install with Windows disconnected. Shut down, reconnect Windows, then start the sysVoid OS drive to choose either system.");
    body->addStretch();
    label(disk.ok() ? "Installation will erase this disk after confirmation.\n"+disk.summary : disk.error,"card")->setTextFormat(Qt::PlainText);
    auto buttons=new QHBoxLayout;
    body->addLayout(buttons);
    buttons->addStretch();
    auto cancel=new QPushButton("Cancel"), next=new QPushButton("Continue");
    next->setObjectName("go");
    buttons->addWidget(cancel);
    buttons->addWidget(next);
    auto refresh=[&] {
        bool enroll=gpu->isChecked() && sb=="Enabled";
        code->setVisible(enroll);
        saved->setVisible(enroll);
        next->setEnabled(disk.ok() && (!enroll || saved->isChecked()));
    };
    refresh();
    QObject::connect(gpu,&QCheckBox::toggled,refresh);
    QObject::connect(saved,&QCheckBox::toggled,refresh);
    QObject::connect(cancel,&QPushButton::clicked,&window,&QWidget::close);
    QProcess helper;
    QObject::connect(next,&QPushButton::clicked,[&]{
        helper.start("/usr/bin/sudo",{"-n","/usr/sbin/sysvoid-provision",gpu->isChecked()?"--nvidia":"--standard"});
        if (!helper.waitForStarted()) {
            QMessageBox::critical(&window,"Setup",helper.errorString());
            return;
        }
        helper.write(disk.path.toUtf8()+"\n");
        if (gpu->isChecked() && sb=="Enabled") helper.write(pin.toLatin1()+"\n");
        helper.closeWriteChannel();
        window.hide();
    });
    QObject::connect(&helper,&QProcess::finished,[&](int status,QProcess::ExitStatus exit){
        if (status || exit!=QProcess::NormalExit)
            QMessageBox::warning(nullptr,"Setup",QString::fromUtf8(helper.readAllStandardError().right(900)));
        app.quit();
    });
    window.show();
    return app.exec();
}
