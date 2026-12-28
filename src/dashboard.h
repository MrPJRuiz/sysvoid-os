#pragma once
#include "theme.h"
#include "hardware.h"
#include <QtConcurrent>
#include <QNetworkInterface>

namespace dashboard {
using Action = std::function<void(QString)>;
inline QIcon face() {
    QString user=qEnvironmentVariable("USER");
    for(const auto &path:{"/var/lib/AccountsService/icons/"+user,QDir::homePath()+"/.face.icon",QDir::homePath()+"/.face"}) {
        if(!QFileInfo(path).isFile())continue;
        QImageReader image(path);
        image.setScaledSize({192,192});
        auto portrait=image.read();
        if(!portrait.isNull())return QIcon(QPixmap::fromImage(portrait));
    }
    return lake::icon("start");
}
inline QVBoxLayout *panel(QGridLayout *grid,int row,int col) {
    auto box=new QFrame;
    box->setObjectName("tile");
    box->setStyleSheet(QString("QFrame#tile {background:%1;border-radius:12px} #tile QPushButton {border:none;background:transparent;text-align:left;padding:4px} #tile QPushButton:hover,#tile QPushButton:focus {background:%2}")
        .arg(lake::dark()?"#394a5b":"#f8fcff",lake::dark()?"#486079":"#cce8ee"));
    grid->addWidget(box,row,col);
    grid->setColumnStretch(col,1);
    auto v=new QVBoxLayout(box);
    v->setContentsMargins(14,12,14,12);
    v->setSpacing(5);
    return v;
}
inline QPushButton *link(QBoxLayout *box,QString title,QString icon,QString target,Action act) {
    auto b=new QPushButton(lake::icon(icon),title);
    b->setCursor(Qt::PointingHandCursor);
    b->setIconSize({22,22});
    b->setAccessibleName(title);
    box->addWidget(b);
    QObject::connect(b,&QPushButton::clicked,b,[act,target]{act(target);});
    return b;
}
inline void asyncLabel(QVBoxLayout *box,std::function<QString()> work,QAbstractButton *refresh=nullptr) {
    auto l=new QLabel("Checking…");
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    box->addWidget(l);
    auto job=new QFutureWatcher<QString>(l);
    QObject::connect(job,&QFutureWatcher<QString>::finished,l,[job,l]{l->setText(job->result());});
    job->setFuture(QtConcurrent::run(work));
    if(refresh) {
        auto timer=new QTimer(l);
        timer->setSingleShot(true);
        QObject::connect(refresh,&QAbstractButton::clicked,l,[timer]{timer->start(750);});
        QObject::connect(timer,&QTimer::timeout,l,[job,work,timer]{
            if(job->isRunning())timer->start(500);
            else job->setFuture(QtConcurrent::run(work));
        });
    }
}
inline void swatches(QVBoxLayout *box,Action act) {
    auto row=new QHBoxLayout;
    box->addLayout(row);
    for(QString c:{"#528dec","#30b9b1","#83bf74","#efb843","#ea8774","#ac8de2","custom"}) {
        auto b=new QPushButton(c=="custom"?"+":"");
        b->setAccessibleName(c=="custom"?"Custom accent":"Accent "+c);
        b->setFixedSize(26,26);
        b->setStyleSheet("QPushButton{border-radius:13px;border:2px solid transparent;padding:0;background:"+ (c=="custom"?lake::accent():c)+"} QPushButton:hover,QPushButton:focus{border-color:white}");
        row->addWidget(b);
        QObject::connect(b,&QPushButton::clicked,b,[b,c,act]{
            if(c=="custom"){act("kcm_colors");return;}
            if(QProcess::execute("plasma-apply-colorscheme",{"--accent-color",c})==0)
                QSettings("sysvoid-os","sysvoid-os").setValue("accent",c);
            else QMessageBox::warning(b,"Accent color","Plasma could not apply this color.");
        });
    }
    row->addStretch();
}
inline void scenes(QVBoxLayout *box) {
    auto strip=new QHBoxLayout;
    box->addLayout(strip);
    for(int mode:{lake::sunrise,lake::day,lake::sunset,lake::night}) {
        auto b=new QPushButton;
        QImageReader reader("/usr/share/sysvoid-os/previews/"+lake::wallpaper(mode));
        reader.setScaledSize({168,94});
        b->setIcon(QPixmap::fromImage(reader.read()));
        b->setIconSize({82,46});
        b->setMinimumWidth(0);
        b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        b->setToolTip(QStringList{"Night","Sunrise","Day","Sunset"}[mode]);
        b->setAccessibleName(b->toolTip());
        strip->addWidget(b,1);
        QObject::connect(b,&QPushButton::clicked,b,[mode]{lake::select(mode);});
    }
}
inline QString connection() {
    for(auto iface:QNetworkInterface::allInterfaces()){
        auto flags=iface.flags();
        if(!flags.testFlag(QNetworkInterface::IsRunning)||flags.testFlag(QNetworkInterface::IsLoopBack)) continue;
        for(const auto &entry:iface.addressEntries())
            if(entry.ip().isGlobal()) return iface.humanReadableName();
    }
    return "Not connected";
}
inline void home(QVBoxLayout *rows,Action act) {
    auto top=new QHBoxLayout;
    top->setSpacing(14);
    rows->addLayout(top);
    auto pc=link(top,QSysInfo::machineHostName()+"\nsysVoid OS","computer","@About",act);
    pc->setIconSize({60,42});
    QImageReader preview("/usr/share/sysvoid-os/previews/"+lake::wallpaper(lake::currentScene()));
    preview.setScaledSize({120,84});
    pc->setIcon(QPixmap::fromImage(preview.read()));
    link(top,connection()+"\nNetwork","pref-wifi","@Connections",act);
    link(top,"Updates\nCheck now","updates","@Software updates",act);
    for(int i=0;i<top->count();++i) {
        auto item=top->itemAt(i)->widget();
        item->setMinimumHeight(76);
        item->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        item->setStyleSheet("QPushButton{border:none;text-align:left;background:transparent} QPushButton:hover,QPushButton:focus{border:1px solid "+lake::accent()+"}");
    }
    rows->addSpacing(12);
    auto g=new QGridLayout;
    g->setSpacing(12);
    rows->addLayout(g);
    auto looks=panel(g,0,0);
    link(looks,"Personalize     ›","pref-personal","@Personalization",act);
    looks->addWidget(new QLabel("Background and accent color"));
    link(looks,"Appearance","pref-themes","@Appearance",act);
    auto shield=panel(g,0,1);
    link(shield,"Security     ›","pref-privacy","@Accounts & security",act);
    asyncLabel(shield,[]{return "Secure Boot   ·   "+sysvoid::secureBoot();});
    link(shield,"Firewall","pref-wall","@Firewall",act);
    link(shield,"App permissions","pref-perm","@App permissions",act);
    auto disk=panel(g,1,0);
    link(disk,"Storage     ›","pref-storage","@Storage",act);
    QStorageInfo root=QStorageInfo::root();
    disk->addWidget(new QLabel(QString("System disk   ·   %1 GiB free of %2 GiB").arg(root.bytesAvailable()>>30).arg(root.bytesTotal()>>30)));
    auto bar=new QProgressBar;
    bar->setTextVisible(false);
    bar->setFixedHeight(7);
    if(root.bytesTotal()>0) bar->setValue(100-100*root.bytesAvailable()/root.bytesTotal());
    bar->setStyleSheet("QProgressBar {background:#90a6b5;border-radius:3px} QProgressBar::chunk {background:"+lake::accent()+";border-radius:3px}");
    disk->addWidget(bar);
    link(disk,"Backup and restore","pref-rewind","@Backup and Rewind",act);
    auto bt=panel(g,1,1);
    link(bt,"Bluetooth     ›","pref-bluetooth","@Bluetooth",act);
    asyncLabel(bt,[]{
        if(QDir("/sys/class/bluetooth").entryList({"hci*"},QDir::Dirs).isEmpty())return QString("No Bluetooth adapter detected");
        auto s=sysvoid::probe("/usr/bin/bluetoothctl",{"devices","Connected"},1600);
        QStringList names;
        for(auto row:s.split('\n'))if(row.startsWith("Device ")) names<<row.mid(25);
        return names.isEmpty()?QString("No connected devices reported"):names.mid(0,3).join("\n");
    });
    bt->addStretch();
    link(bt,"Manage devices","pref-devices","@Bluetooth and devices",act);
    auto vm=panel(g,2,0);
    link(vm,"Windows Mode     ›","pref-vm","@Windows Mode",act);
    vm->addWidget(new QLabel(QFileInfo::exists("/dev/kvm")?"Hardware virtualization available":"Hardware virtualization unavailable"));
    link(vm,"Open Virtual Machine Manager","pref-windows","virt-manager --connect qemu:///system",act);
    auto power=panel(g,2,1);
    link(power,"Power     ›","pref-power","@Power and battery",act);
    asyncLabel(power,[]{
        auto p=sysvoid::probe("/usr/bin/powerprofilesctl",{"get"},1200);
        QStringList lines;
        for(auto bat:QDir("/sys/class/power_supply").entryList({"BAT*"},QDir::Dirs)){
            auto path="/sys/class/power_supply/"+bat+"/";
            lines<<sysvoid::read(path+"capacity")+"%   "+sysvoid::read(path+"status");
        }
        lines<<(p.isEmpty()?"Power profile unavailable":"Power mode   ·   "+p);
        return lines.join("\n");
    });
    link(power,"Sleep and display timeout","pref-sleep","kcm_powerdevilprofilesconfig",act);
    for(int i=0;i<g->count();++i) g->itemAt(i)->widget()->setMinimumHeight(i<2?180:148);
}
}

namespace dashboard {
inline void personal(QVBoxLayout *rows,Action act) {
    auto top=new QHBoxLayout;
    rows->addLayout(top);
    auto picture=new QLabel;
    QImageReader reader("/usr/share/sysvoid-os/previews/"+lake::wallpaper(lake::currentScene()));
    reader.setScaledSize({456,256});
    auto px=QPixmap::fromImage(reader.read());
    px.setDevicePixelRatio(2);
    picture->setPixmap(px);
    top->addWidget(picture);
    top->addSpacing(14);
    auto controls=new QVBoxLayout;
    top->addLayout(controls,1);
    controls->addWidget(new QLabel("<b>Theme</b>"));
    auto grid=new QGridLayout;
    controls->addLayout(grid);
    const QList<int> modes{lake::night,lake::day,lake::automatic,lake::sunrise,lake::sunset};
    QStringList names{"Dark","Light","Automatic","Sunrise","Sunset"};
    for(int i=0;i<modes.size();++i) {
        auto b=new QPushButton(names[i]);
        if(lake::choice()==modes[i]) b->setObjectName("go");
        grid->addWidget(b,i/3,i%3);
        QObject::connect(b,&QPushButton::clicked,b,[mode=modes[i]]{lake::select(mode);});
    }
    controls->addWidget(new QLabel("<b>Accent color</b>"));
    swatches(controls,act);
}
inline void wallpaperSettings(QVBoxLayout *rows,Action act) {
    auto wallpaper=new QHBoxLayout;
    rows->addLayout(wallpaper);
    auto current=new QLabel;
    auto refresh=[current] {
        QSettings prefs("sysvoid-os","sysvoid-os");
        auto path=prefs.value("slideFolder",prefs.value("customPhoto")).toString();
        current->setTextFormat(Qt::PlainText);
        current->setText("Wallpaper\n"+(path.isEmpty()?QString("sysVoid OS"):QFontMetrics(current->font()).elidedText(QFileInfo(path).fileName(),Qt::ElideMiddle,200)));
    };
    refresh();
    wallpaper->addWidget(current,1);
    auto browse=new QPushButton("Browse photos");
    auto reset=new QPushButton("Use lake");
    wallpaper->addWidget(browse);
    wallpaper->addWidget(reset);
    auto cycle=new QHBoxLayout;
    rows->addLayout(cycle);
    cycle->addWidget(new QLabel("Change wallpaper automatically"),1);
    auto interval=new QComboBox;
    interval->setAccessibleName("Change wallpaper every");
    interval->addItem("Off",0);
    for(int m:{1,5,15,30,60,1440})interval->addItem(m==1440?"Daily":m==60?"Hourly":QString::number(m)+" minutes",m);
    cycle->addWidget(interval);
    auto folder=new QPushButton("Choose folder");
    cycle->addWidget(folder);
    auto sync=[=]{
        QSettings prefs("sysvoid-os","sysvoid-os");
        interval->setCurrentIndex(interval->findData(prefs.contains("slideFolder")?prefs.value("slideMinutes",15).toInt():0));
        folder->setToolTip(prefs.value("slideFolder").toString());
        refresh();
    };
    sync();
    auto choose=[=]{
        auto dir=QFileDialog::getExistingDirectory(folder,"Choose photos",QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
        if(!dir.isEmpty()){
            if(QDir(dir).entryList({"*.png","*.jpg","*.jpeg","*.webp"},QDir::Files|QDir::Readable|QDir::NoSymLinks).isEmpty())
                QMessageBox::warning(folder,"Wallpaper","Choose a folder containing photos.");
            else{
                QSettings prefs("sysvoid-os","sysvoid-os");
                prefs.setValue("slideMinutes",interval->currentIndex()?interval->currentData().toInt():15);
                prefs.setValue("slideFolder",dir);
            }
        }
        sync();
    };
    QObject::connect(folder,&QPushButton::clicked,folder,choose);
    QObject::connect(interval,&QComboBox::activated,interval,[=](int i){
        QSettings prefs("sysvoid-os","sysvoid-os");
        if(!i)prefs.remove("slideFolder");
        else if(!prefs.contains("slideFolder")){choose();return;}
        else prefs.setValue("slideMinutes",interval->currentData().toInt());
        prefs.sync();
        sync();
    });
    QObject::connect(browse,&QPushButton::clicked,browse,[browse,sync]{
        auto file=QFileDialog::getOpenFileName(browse,"Choose a wallpaper",QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
                                              "Photos (*.png *.jpg *.jpeg *.webp)");
        if(file.isEmpty())return;
        if(!QImageReader(file).canRead() || QProcess::execute("plasma-apply-wallpaperimage",{file})!=0) {
            QMessageBox::warning(browse,"Wallpaper","Unable to set this picture.");
            return;
        }
        QSettings("sysvoid-os","sysvoid-os").remove("slideFolder");
        QSettings("sysvoid-os","sysvoid-os").setValue("customPhoto",file);
        sync();
    });
    QObject::connect(reset,&QPushButton::clicked,reset,[sync,reset]{
        if(QProcess::execute("plasma-apply-wallpaperimage",{"/usr/share/sysvoid-os/"+lake::wallpaper(lake::currentScene())})!=0) {
            QMessageBox::warning(reset,"Wallpaper","Unable to restore the lake wallpaper.");
            return;
        }
        QSettings("sysvoid-os","sysvoid-os").remove("slideFolder");
        QSettings("sysvoid-os","sysvoid-os").remove("customPhoto");
        sync();
    });
}
inline void intro(QString page,QVBoxLayout *rows,Action act) {
    if(page=="Home") home(rows,act);
    if(page=="Personalization") personal(rows,act);
    if(page=="Accounts") {
        auto b=link(rows,qEnvironmentVariable("USER")+"\nLocal account","pref-profile","@Your info",act);
        b->setIcon(face());
        b->setIconSize({64,64});
        b->setStyleSheet("text-align:left;padding:16px");
        rows->addWidget(new QLabel("<b>Account settings</b>"));
    }
    if(page=="Time and language") {
        auto clock=new QLabel;
        clock->setObjectName("card");
        auto refresh=[clock]{
            auto now=QDateTime::currentDateTime();
            clock->setText("<span style='font-size:30px'>"+now.toString("h:mm AP")+
                "</span> &nbsp; "+QLocale().toString(now.date(),QLocale::LongFormat)+
                "<br>Time zone &nbsp; "+QString::fromUtf8(QTimeZone::systemTimeZoneId())+" &nbsp; · &nbsp; "+QLocale().nativeLanguageName());
        };
        auto tick=new QTimer(clock);
        QObject::connect(tick,&QTimer::timeout,clock,refresh);
        tick->start(10000);
        refresh();
        rows->addWidget(clock);
    }
    if(page=="Network and internet") {
        auto net=link(rows,connection()+"\nWi-Fi and Ethernet settings","pref-wifi","kcm_networkmanagement",act);
        net->setStyleSheet("text-align:left;padding:20px");
        net->setIconSize({52,52});
    }
    if(page=="Windows apps") {
        rows->addWidget(new QLabel("Windows apps run inside a virtual machine using your Windows license."));
        rows->addWidget(new QLabel("<b>Windows app support</b>"));
    }
    if(page=="Privacy and security") {
        auto sec=link(rows,"Security     ·     Review protection","pref-protect","@Advanced protection",act);
        sec->setStyleSheet("text-align:left;padding:16px");
        sec->setIconSize({42,42});
        auto tools=new QHBoxLayout;
        rows->addLayout(tools);
        link(tools,"Secure Boot","pref-secure","@Secure Boot",act);
        link(tools,"Firewall","pref-wall","@Firewall",act);
        link(tools,"SSH and SFTP","pref-ssh","@SSH and SFTP",act);
    }
    if(page=="Updates") {
        auto u=link(rows,"Software updates\nCheck for updates in Software Store","updates","/usr/local/bin/plasma-discover --mode update",act);
        u->setStyleSheet("text-align:left;padding:18px");
        u->setIconSize({48,48});
    }
}
}
