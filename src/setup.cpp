#include <QtWidgets>
#include "hardware.h"

#include "storage.h"
static int tests() {
    using namespace storage;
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
    QWidget window;
    window.setWindowTitle("Install sysVoid OS");
    window.setWindowIcon(QIcon("/usr/share/sysvoid-os/icons/start.svg"));
    window.resize(920,610);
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
    auto rail=new QLabel("Install sysVoid OS\n\n\nStorage & graphics\n\nLanguage & region\n\nKeyboard\n\nAccount\n\nReview & install");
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
    label("Storage and graphics")->setStyleSheet("font-size:26px;font-weight:600");
    QProcess inspect;
    inspect.start("/usr/bin/sudo",{"-n","/usr/sbin/sysvoid-provision","--inspect"});
    inspect.waitForFinished(60000);
    auto drives=QJsonDocument::fromJson(inspect.readAllStandardOutput()).array();
    if (inspect.state()!=QProcess::NotRunning || inspect.exitStatus()!=QProcess::NormalExit || inspect.exitCode()) drives={};
    auto choices=new QComboBox;
    choices->addItem("Choose a destination");
    QStringList blocked;
    for(auto v:drives){
        auto d=v.toObject();
        if(d.contains("error")) blocked<<d["error"].toString();
        else choices->addItem((d["shared"].toBool()?"Alongside Windows  ·  ":"Blank drive  ·  ")+d["summary"].toString(),d);
    }
    body->addWidget(choices);
    auto details=label("","card");
    details->setTextFormat(Qt::PlainText);
    auto confirm=new QCheckBox("I verified this destination and backed up my data");
    body->addWidget(confirm);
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
        next->setEnabled(choices->currentIndex()>0 && confirm->isChecked() && (!enroll || saved->isChecked()));
    };
    auto selection=[&]{
        confirm->setChecked(false);
        auto d=choices->currentData().toJsonObject();
        if(d.isEmpty()) {
            auto msg=blocked.isEmpty()?QString::fromUtf8(inspect.readAllStandardError()).trimmed():blocked.join("\n");
            details->setText(choices->count()>1?"Only unallocated space will be used. Existing partitions will stay in place.":
                "No safe target. "+msg.left(400));
        } else {
            auto sector=d["sector"].toInt();
            auto start=d["first"].toInteger()*sector/storage::MiB;
            auto size=d["count"].toInteger()*sector/storage::MiB;
            details->setText((d["shared"].toBool()?QString("Keep Windows and all existing partitions. "):QString("Create a new GPT on the blank disk. "))+
                QString("Use unallocated space from %1 to %2 MiB for a new 512 MiB EFI partition and %3 MiB Linux partition.").arg(start).arg(start+size).arg(size-512));
        }
        confirm->setEnabled(!d.isEmpty());
        refresh();
    };
    QObject::connect(choices,&QComboBox::currentIndexChanged,selection);
    QObject::connect(confirm,&QCheckBox::toggled,refresh);
    selection();
    QObject::connect(gpu,&QCheckBox::toggled,refresh);
    QObject::connect(saved,&QCheckBox::toggled,refresh);
    QObject::connect(cancel,&QPushButton::clicked,&window,&QWidget::close);
    QProcess helper;
    QObject::connect(next,&QPushButton::clicked,[&]{
        auto disk=choices->currentData().toJsonObject();
        helper.start("/usr/bin/sudo",{"-n","/usr/sbin/sysvoid-provision",gpu->isChecked()?"--nvidia":"--standard"});
        if (!helper.waitForStarted()) {
            QMessageBox::critical(&window,"Setup",helper.errorString());
            return;
        }
        helper.write(disk["token"].toString().toUtf8()+"\n");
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
