#pragma once
#include "boost.h"
#include "hardware.h"
#include "theme.h"
#include <QtDBus>

namespace performance {
inline void set(QString key,QVariant value) {
    QSettings("sysvoid-os","gaming").setValue(key,value);
}
inline QLabel *note(QString text) {
    auto label=new QLabel(text);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}
inline QCheckBox *toggle(QString key,QString text,bool initial) {
    auto check=new QCheckBox(text);
    check->setChecked(QSettings("sysvoid-os","gaming").value(key,initial).toBool());
    QObject::connect(check,&QCheckBox::toggled,check,[key](bool enabled){set(key,enabled);});
    return check;
}
inline QPushButton *action(QString title,QString program,QStringList args={}) {
    auto b=new QPushButton(title);
    QObject::connect(b,&QPushButton::clicked,b,[=]{
        if (!QProcess::startDetached(program,args)) QMessageBox::warning(b,title,"Could not open "+program);
    });
    return b;
}
inline void controls(QGridLayout *layout,QCheckBox *mode) {
    auto profile=new QComboBox;
    profile->addItems(boost::profiles);
    profile->setAccessibleName("GameBoost profile");
    QSettings s("sysvoid-os","gaming");
    profile->setCurrentIndex(qBound(0,s.value("profile",0).toInt(),5));
    auto details=note("");
    layout->addWidget(profile,0,2);
    layout->addWidget(details,1,1,1,2);
    auto custom=new QWidget;
    auto group=new QGridLayout(custom);
    group->setContentsMargins(0,2,0,2);
    group->addWidget(toggle("boostCpu","GameMode and performance power",true),0,0);
    group->addWidget(toggle("boostPause","Pause file indexing",true),0,1);
    group->addWidget(toggle("boostQuiet","Quiet notifications",true),1,0);
    group->addWidget(toggle("boostAwake","Prevent sleep",true),1,1);
    group->addWidget(toggle("boostDefer","Defer store updates",true),2,0);
    layout->addWidget(custom,4,1,1,2);
    auto explain=[=]{
        const QStringList tips{
            "Gaming on AC power, Eco on battery. The desktop returns to its previous power profile after play.",
            "Requests power saver and skips GameMode. Keeps background interruptions to a minimum.",
            "Keeps your current power and CPU settings while reducing background interruptions.",
            "Requests performance power and GameMode. Pauses indexing, holds sleep and quiets notifications.",
            "Gaming plus lower queue depth for compatible NVIDIA OpenGL and Mesa Vulkan games. Try it before keeping it.",
            "Choose the controls for your next gaming session."};
        custom->setVisible(profile->currentIndex()==boost::Custom);
        const bool on=mode->isChecked();
        profile->setEnabled(on);
        custom->setEnabled(on);
        details->setText(on?tips.at(profile->currentIndex()):"Turn on GameBoost to use the selected profile.");
    };
    QObject::connect(profile,&QComboBox::currentIndexChanged,profile,[=](int index){set("profile",index);explain();});
    QObject::connect(mode,&QCheckBox::toggled,details,explain);
    explain();
    auto cap=new QSpinBox;
    cap->setAccessibleName("Frame rate limit");
    cap->setRange(0,500);
    cap->setSpecialValueText("Uncapped");
    cap->setSuffix(" FPS");
    cap->setValue(boost::limit(s));
    cap->setEnabled(mode->isChecked());
    QObject::connect(mode,&QCheckBox::toggled,cap,&QWidget::setEnabled);
    QObject::connect(cap,&QSpinBox::valueChanged,cap,[](int value){set("fpsLimit",value);});
    layout->addWidget(new QLabel("Frame limit for MangoHud-compatible games"),5,1);
    layout->addWidget(cap,5,2);
}
inline void row(QVBoxLayout *page,QList<QWidget*> buttons) {
    auto line=new QHBoxLayout;
    for (auto b:buttons) line->addWidget(b,1);
    page->addLayout(line);
}
inline void restore(QWidget *parent) {
    auto check=new QProcess(parent);
    QObject::connect(check,&QProcess::errorOccurred,parent,[parent](auto){QMessageBox::warning(parent,"Graphics","Could not start the driver tool.");});
    QObject::connect(check,&QProcess::finished,parent,[=](int code,QProcess::ExitStatus status){
        auto text=QString::fromUtf8(check->readAllStandardOutput()+check->readAllStandardError()).trimmed();
        if (code || status!=QProcess::NormalExit) {
            QMessageBox::warning(parent,"Driver check stopped",text.right(800));
        } else if (check->arguments().last()=="--check" && text.contains(" -> ")) {
            if (QMessageBox::question(parent,"Restore offline drivers?",text+"\n\nThese older packages may lack security fixes. Close games, save work and restart afterward.",
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes) {
                check->start("/usr/bin/pkexec",{"/usr/local/sbin/sysvoid-restore-graphics","--restore"});
                return;
            }
        } else QMessageBox::information(parent,"Offline drivers",text.right(600));
        check->deleteLater();
    });
    check->start("/usr/bin/pkexec",{"/usr/local/sbin/sysvoid-restore-graphics","--check"});
}
inline void hub(QWidget *owner,int selected=0) {
    auto w=new QDialog(owner);
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->setWindowTitle("Graphics and devices");
    lake::style(*w);
    auto frame=new QVBoxLayout(w);
    frame->setContentsMargins(20,18,20,20);
    auto tabs=new QTabWidget;
    frame->addWidget(tabs);
    auto page=[&](QString title){
        auto pane=new QWidget;
        pane->setObjectName("base");
        pane->setAttribute(Qt::WA_StyledBackground);
        auto v=new QVBoxLayout(pane);
        v->setContentsMargins(16,16,16,16);
        v->setSpacing(12);
        tabs->addTab(pane,title);
        return v;
    };
    auto gpu=page("Graphics");
    auto cards=sysvoid::adapters();
    QStringList names;
    for (const auto &card:cards) {
        auto version=sysvoid::probe("/usr/sbin/modinfo",{"-F","version",card.driver},800);
        names<<card.name+"\n"+card.driver+"  ·  "+(version.isEmpty()?"Linux "+QSysInfo::kernelVersion():version);
    }
    auto mesa=sysvoid::probe("/usr/bin/dpkg-query",{"-W","-f=${Version}","mesa-vulkan-drivers:amd64"});
    names<<"Mesa "+mesa+"   ·   Secure Boot "+sysvoid::secureBoot();
    if (sysvoid::nvidia(cards)) names<<sysvoid::probe("/usr/bin/mokutil",{"--test-key","/var/lib/dkms/mok.pub"});
    auto heading=note(names.join("\n"));
    heading->setObjectName("card");
    gpu->addWidget(heading);
    auto stats=note("");
    gpu->addWidget(stats);
    auto readStats=[=]{
        if (tabs->currentIndex()!=0) return;
        QStringList info;
        for (const auto &card:cards) {
            auto d="/sys/bus/pci/devices/"+card.slot+"/";
            auto busy=sysvoid::read(d+"gpu_busy_percent");
            auto used=sysvoid::read(d+"mem_info_vram_used");
            if (!busy.isEmpty()) info<<card.driver+"  "+busy+"% busy";
            if (!used.isEmpty()) info<<QString::number(used.toLongLong()>>20)+" MiB VRAM";
            for (auto item:QDir(d+"hwmon").entryList({"hwmon*"},QDir::Dirs)) {
                auto temp=sysvoid::read(d+"hwmon/"+item+"/temp1_input");
                if (!temp.isEmpty()) info<<QString::number(temp.toDouble()/1000,'f',1)+" °C";
            }
        }
        stats->setText(info.isEmpty()?"Open System Monitor for available GPU sensors.":info.join("   ·   "));
    };
    auto timer=new QTimer(stats);
    QObject::connect(timer,&QTimer::timeout,stats,readStats);timer->start(2500);readStats();
    if (sysvoid::nvidia(cards) && QFileInfo::exists("/usr/bin/nvidia-smi")) {
        auto n=new QProcess(stats);
        auto line=note("");gpu->addWidget(line);
        QObject::connect(timer,&QTimer::timeout,n,[=]{
            if (tabs->currentIndex()==0 && n->state()==QProcess::NotRunning)
                n->start("/usr/bin/nvidia-smi",{"--query-gpu=name,utilization.gpu,temperature.gpu,memory.used","--format=csv,noheader"});
        });
        QObject::connect(n,&QProcess::finished,line,[=]{line->setText(QString::fromUtf8(n->readAllStandardOutput()).trimmed());});
    }
    auto back=new QPushButton("Check rollback");
    QObject::connect(back,&QPushButton::clicked,w,[w]{restore(w);});
    row(gpu,{action("Driver updates","/usr/local/bin/plasma-discover",{"--mode","update"}),back,action("System Monitor","plasma-systemmonitor")});
    auto discrete=toggle("useDiscrete","Prefer the discrete GPU for GameBoost launches on AC power",false);
    discrete->setEnabled(cards.size()>1);gpu->addWidget(discrete);
    gpu->addWidget(note("DLSS requires a supported RTX GPU and game. FSR and XeSS depend on the title and renderer. Select upscaling in the game’s video settings."));
    gpu->addStretch();
    auto screen=page("Displays");
    for (auto s:QGuiApplication::screens()) {
        auto line=note(QString("%1    %2 × %3    %4 Hz").arg(s->name()).arg(s->size().width()).arg(s->size().height()).arg(s->refreshRate(),0,'f',2));
        line->setObjectName("card");screen->addWidget(line);
    }
    screen->addWidget(note("Choose each display’s refresh rate, HDR, scaling and adaptive sync in Display settings. VRR and G-SYNC availability depends on the monitor, cable and driver."));
    row(screen,{action("Display settings","systemsettings",{"kcm_kscreen"}),action("Try highest refresh","sysvoid-refresh")});
    screen->addWidget(toggle("fastDisplay","Try the highest advertised rate at sign-in",false));
    screen->addWidget(note("Keeps the same resolution. A new rate needs confirmation within 15 seconds. Leave off to keep your custom rates."));
    screen->addStretch();
    auto gear=page("Devices");
    gear->addWidget(note("Connect Xbox, PlayStation and Switch controllers using USB or Bluetooth. Test sticks, buttons and racing wheel axes after pairing."));
    row(gear,{action("Controllers","systemsettings",{"kcm_gamecontroller"}),action("Bluetooth","systemsettings",{"kcm_bluetooth"}),action("Wheel test","konsole",{"-e","/usr/libexec/sysvoid-wheel"})});
    gear->addWidget(note("Use Piper for supported mice and OpenRGB for compatible lighting. Devices are configured only when you open the tools."));
    row(gear,{action("Mouse","piper"),action("RGB lighting","openrgb"),action("Keyboard","systemsettings",{"kcm_keyboard"})});
    gear->addWidget(note("Use your vendor’s firmware controls for fan curves. The sensor view reads temperatures and fan speeds without writing controller settings."));
    row(gear,{action("Cooling sensors","konsole",{"-e","/usr/libexec/sysvoid-sensors"}),action("Power and battery","systemsettings",{"kcm_powerdevilprofilesconfig"})});
    auto thermal=sysvoid::read("/sys/firmware/acpi/platform_profile_choices").simplified().split(' ',Qt::SkipEmptyParts);
    if (!thermal.isEmpty()) {
        auto form=new QHBoxLayout;
        form->addWidget(new QLabel("Firmware cooling profile"));
        auto combo=new QComboBox;
        combo->addItems(thermal);
        combo->setCurrentText(sysvoid::read("/sys/firmware/acpi/platform_profile"));
        form->addWidget(combo,1);
        auto apply=new QPushButton("Apply");
        form->addWidget(apply);
        QObject::connect(apply,&QPushButton::clicked,w,[combo,apply]{
            auto proc=new QProcess(apply);
            apply->setEnabled(false);
            QObject::connect(proc,&QProcess::finished,apply,[combo,apply,proc](int code){
                apply->setEnabled(true);
                combo->setCurrentText(sysvoid::read("/sys/firmware/acpi/platform_profile"));
                if (code) QMessageBox::warning(apply,"Cooling","The firmware profile could not be applied.");
                proc->deleteLater();
            });
            proc->start("/usr/bin/pkexec",{"/usr/local/sbin/sysvoid-cooling",combo->currentText()});
        });
        gear->addLayout(form);
    }
    gear->addStretch();
    auto audio=page("Audio");
    audio->addWidget(note("Pair a headset over Bluetooth or connect a USB receiver. Choose the playback device, microphone and supported surround profile."));
    row(audio,{action("Sound settings","systemsettings",{"kcm_pulseaudio"}),action("Audio routing","pavucontrol")});
    audio->addWidget(note("Open EasyEffects to add an output equalizer or input noise reduction. Enable effects only when needed to minimize latency."));
    row(audio,{action("Equalizer and noise reduction","easyeffects"),action("Pair headset","systemsettings",{"kcm_bluetooth"})});
    audio->addStretch();
    auto system=page("Performance");
    auto mem=sysvoid::read("/proc/swaps").section('\n',1);
    system->addWidget(note("Compressed memory\n"+(mem.isEmpty()?QString("No swap device active"):mem)));
    system->addWidget(note("The Mesa shader cache is bounded and reused between launches. Clearing it can cause temporary shader stutter. Weekly TRIM runs on supported SSDs."));
    row(system,{action("Run local benchmark","konsole",{"-e","/usr/bin/sysvoid-benchmark"}),action("Task Manager","sysvoid-tasks")});
    system->addStretch();
    tabs->setCurrentIndex(selected);
    w->resize(qMin(770,owner->width()-32),qMin(570,owner->height()-40));
    w->show();
}
}
