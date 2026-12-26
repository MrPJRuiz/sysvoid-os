#include <QtWidgets>
#include "hardware.h"

struct Row {QString title,detail,action;};
struct Page {QString name,icon; QList<Row> rows;};

static void gamingCenter(QWidget *parent) {
    QDialog dialog(parent);
    dialog.setWindowTitle("Gaming Center");
    dialog.resize(550,430);
    auto col=new QVBoxLayout(&dialog);
    auto status=sysvoid::probe("/usr/bin/gamemoded",{"-s"});
    col->addWidget(new QLabel(status.isEmpty()?"GameMode status unavailable":status));
    auto mode=new QCheckBox("Request GameMode while playing");
    auto hud=new QCheckBox("Show performance with MangoHud");
    auto options=new QLineEdit;
    options->setReadOnly(true);
    auto copy=new QPushButton("  Copy Steam launch options");
    copy->setMinimumHeight(36);
    col->addWidget(mode);
    col->addWidget(hud);
    col->addWidget(options);
    col->addWidget(copy);
    QSettings prefs("sysvoid-os","gaming");
    mode->setChecked(prefs.value("mode",true).toBool());
    hud->setChecked(prefs.value("hud",false).toBool());
    auto refresh=[&]{
        prefs.setValue("mode",mode->isChecked());
        prefs.setValue("hud",hud->isChecked());
        QStringList args;
        if (mode->isChecked()) args<<"/usr/games/gamemoderun";
        if (hud->isChecked()) args<<"mangohud";
        options->setText((args<<"%command%").join(' '));
        copy->setText("  Copy Steam launch options");
    };
    QObject::connect(mode,&QCheckBox::toggled,&dialog,refresh);
    QObject::connect(hud,&QCheckBox::toggled,&dialog,refresh);
    QObject::connect(copy,&QPushButton::clicked,&dialog,[&]{
        QApplication::clipboard()->setText(options->text());
        copy->setText("  Copied. Paste into the game’s Properties in Steam.");
    });
    refresh();
    col->addWidget(new QLabel("Games in your default Steam library"));
    auto games=new QListWidget;
    col->addWidget(games);
    auto home=QDir::homePath();
    QSet<QString> ids;
    for (auto prefix:{"/.local/share/Steam","/.steam/steam","/.var/app/com.valvesoftware.Steam/data/Steam"}){
        QDir folder(home+prefix+"/steamapps");
        for (auto file:folder.entryList({"appmanifest_*.acf"},QDir::Files)){
            auto id=QRegularExpression("^appmanifest_([0-9]+)\\.acf$").match(file).captured(1);
            if (id.isEmpty() || ids.contains(id)) continue;
            auto name=QRegularExpression("\"name\"\\s+\"([^\"]+)\"").match(sysvoid::read(folder.filePath(file))).captured(1);
            if (name.isEmpty()) continue;
            ids.insert(id);
            auto item=new QListWidgetItem(name,games);
            item->setData(Qt::UserRole,id);
        }
    }
    if (ids.isEmpty()) games->addItem("No local installations found");
    QObject::connect(games,&QListWidget::itemActivated,&dialog,[](QListWidgetItem *item){
        auto id=item->data(Qt::UserRole).toString();
        if (!id.isEmpty()) QDesktopServices::openUrl(QUrl("steam://rungameid/"+id));
    });
    dialog.exec();
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QWidget window;
    window.setWindowTitle("Settings");
    window.setWindowIcon(QIcon("/usr/share/sysvoid-os/icons/settings.svg"));
    window.resize(1160,740);
    window.setStyleSheet(R"(
        QWidget {color:#182331;font:14px "Noto Sans"}
        QWidget#base {background:#f3f3f3}
        QLineEdit {background:white;border:1px solid #ccd2dc;border-bottom:1px solid #777f8d;border-radius:6px;padding:8px}
        QLineEdit:focus {border-bottom:2px solid #2266cc}
        QListWidget,QScrollArea,QWidget#content {background:transparent;border:none;outline:none}
        QListWidget::item {padding:5px 10px;border-left:3px solid transparent;margin:1px 0;border-radius:6px}
        QListWidget::item:hover {background:#e8ecf2}
        QListWidget::item:selected {background:#eaeaea;color:#172031;border-left-color:#1766cd}
        QScrollBar:vertical {width:6px;background:#eee}
        QScrollBar::handle:vertical {background:#b5bbc0;border-radius:3px}
        QPushButton {background:#fdfdfd;border-bottom:1px solid #eee;text-align:left}
        QPushButton:hover {background:#f9fcff;border-color:#acbfdc}
        QPushButton:focus {border:2px solid #2466c7}
        QLabel {background:transparent}
    )");
    window.setObjectName("base");
    auto layout=new QHBoxLayout(&window);
    layout->setContentsMargins(14,14,34,16);
    layout->setSpacing(34);
    auto side=new QVBoxLayout;
    layout->addLayout(side);
    auto profile=new QHBoxLayout;
    auto avatar=new QLabel;
    QPixmap portrait(58,58);
    portrait.fill(Qt::transparent);
    {
        QPainter paint(&portrait);
        paint.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
        QPainterPath circle;
        circle.addEllipse(0,0,58,58);
        paint.setClipPath(circle);
        auto photo=QPixmap("/usr/share/sysvoid-os/day.png");
        int h=photo.height();
        paint.drawPixmap(0,0,58,58,photo,photo.width()-h,0,h,h);
    }
    avatar->setPixmap(portrait);
    profile->addWidget(avatar);
    auto user=qEnvironmentVariable("USER").toHtmlEscaped();
    profile->addWidget(new QLabel("<b>"+user+"</b><br><small>Local account</small>"),1);
    side->addLayout(profile);
    side->addSpacing(4);
    auto search=new QLineEdit;
    search->setPlaceholderText("Find a setting");
    search->setClearButtonEnabled(true);
    side->addWidget(search);
    auto nav=new QListWidget;
    nav->setFixedWidth(272);
    nav->setIconSize({18,18});
    side->addWidget(nav,1);
    auto pane=new QVBoxLayout;
    layout->addLayout(pane,1);
    auto title=new QLabel;
    title->setStyleSheet("font-size:28px;font-weight:600;padding:8px 0 15px");
    pane->addWidget(title);
    auto scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    pane->addWidget(scroll);
    QString gpu;
    for (auto card:sysvoid::adapters()) gpu+=card.name+"  ·  "+card.driver+"\n";
    auto sb=sysvoid::secureBoot();
    auto disk=QStorageInfo::root();
    auto system=QSysInfo::machineHostName()+"  ·  Linux "+QSysInfo::kernelVersion();
    auto channel=sysvoid::read("/etc/sysvoid-os/channel");
    Row graphics{"Graphics driver",gpu.trimmed().isEmpty()?"Check graphics adapters":gpu.trimmed(),"graphics"};
    Row power{"Power and battery","Power profiles, screen timeout and sleep","kcm_powerdevilprofilesconfig"};
    Row security{"Secure Boot","Firmware status: "+sb+"  ·  View machine owner key status","graphics"};
    Row wallpaper{"Desktop background","Daylight cycle, dawn, day, sunset or night","scene"};
    Row updates{"Software updates","Check installed packages in Discover","plasma-discover --mode update"};
    QList<Page> pages{
        {"Home","go-home",{{"sysVoid OS  ·  "+channel,system,"systemsettings"},wallpaper,graphics,security,updates}},
        {"System","computer",{{"Display","Resolution, scaling and multiple displays","kcm_kscreen"},{"Sound","Output, input and volume","kcm_pulseaudio"},{"Notifications","Application alerts and Do Not Disturb","kcm_notifications"},power,{"Storage",QString("%1 GiB available on the system volume").arg(disk.bytesAvailable()>>30),"dolphin /"},{"System monitor","Processes and resource use","plasma-systemmonitor"}}},
        {"Bluetooth and devices","preferences-system-bluetooth",{{"Bluetooth","Pair and manage devices","kcm_bluetooth"},{"Mouse","Pointer speed and buttons","kcm_mouse"},{"Touchpad","Gestures and scrolling","kcm_touchpad"},{"Removable storage","Automatic mounting","kcm_device_automounter"}}},
        {"Network and internet","network-wireless",{{"Connections","Wi-Fi, Ethernet and VPN","kcm_networkmanagement"},{"Proxy","Configure network proxy","kcm_proxy"}}},
        {"Personalization","preferences-desktop-theme",{wallpaper,{"Colors","Light, dark and accent colors","kcm_colors"},{"Themes","Desktop appearance","kcm_lookandfeel"},{"Fonts","Size and rendering","kcm_fonts"},{"Night light","Warm display colors after dark","kcm_nightlight"}}},
        {"Apps","applications-other",{{"Installed apps","Browse or remove software","plasma-discover --mode installed"},{"Default apps","Browser, email and file manager","kcm_componentchooser"},{"Startup apps","Choose what starts at sign-in","kcm_autostart"}}},
        {"Windows apps","computer",{{"Windows Mode","Create or open a virtual machine using your own Windows ISO and license","virt-manager --connect qemu:///system"},{"Virtualization",QFile::exists("/dev/kvm")?"KVM device present":"KVM unavailable. Check firmware virtualization support.","kvm"}}},
        {"Accounts","user-identity",{{"Your account","Profile, password and other users","kcm_users"},{"Session","Restore applications after sign-in","kcm_smserver"}}},
        {"Time and language","preferences-system-time",{{"Date and time","Clock, time zone and synchronization","kcm_clock"},{"Language and region","Display language and formats","kcm_regionandlang"},{"Keyboard","Input layouts and typing","kcm_keyboard"}}},
        {"Gaming","input-gaming",{{"Gaming Center","Steam library, GameMode and performance overlay","gaming"},{"Steam and games","Launch Steam or visit the official download page","steam"},graphics,{"Game controllers","View connected controllers and test input","kcm_gamecontroller"},power,{"Anti-cheat","Check support before installing a game","anti"}}},
        {"Accessibility","preferences-desktop-accessibility",{{"Accessibility","Visual cues, keyboard filters and screen reader","kcm_access"},{"Shortcuts","Customize keyboard commands","kcm_keys"},{"Desktop effects","Magnification and animations","kcm_kwin_effects"}}},
        {"Privacy and security","security-high",{security,{"Screen lock","Automatic locking and password protection","kcm_screenlocker"},{"Recent activity","Manage file and application history","kcm_recentFiles"},{"Search","Choose indexed folders","kcm_baloofile"}}},
        {"Updates","system-software-update",{updates,{"sysVoid OS  ·  "+channel,"View builds and installation notes","repo"}}}
    };
    for (auto &p:pages) new QListWidgetItem(QIcon::fromTheme(p.icon),p.name,nav);
    auto act=[&](QString a){
        auto info=[&](QString msg){QMessageBox::information(&window,"sysVoid OS",msg);};
        if (a=="graphics"){
            QString key="/var/lib/dkms/mok.pub";
            auto result=sysvoid::probe("/usr/bin/mokutil",{"--test-key",key});
            info(gpu+"\nSecure Boot: "+sb+"\n"+(result.isEmpty()?"No confirmed DKMS key enrollment.":result));
        } else if (a=="scene"){
            QStringList options{"Daylight cycle","Night","Dawn","Day","Sunset"};
            QSettings prefs("sysvoid-os","sysvoid-os");
            auto choice=QInputDialog::getItem(&window,"Desktop background","Wallpaper",options,prefs.value("scene",-1).toInt()+1,false);
            if (!choice.isEmpty()) prefs.setValue("scene",options.indexOf(choice)-1);
        } else if (a=="kvm") info("Windows Mode uses Virtual Machine Manager. Enable Intel VT-x or AMD-V, then choose Create a new virtual machine and select your Windows installation media.");
        else if (a=="gaming") gamingCenter(&window);
        else if (a=="anti") info("Check the publisher’s Linux or Proton support for each game. Some anti-cheat systems require a native Windows installation.");
        else if (a=="repo") QDesktopServices::openUrl(QUrl("https://github.com/MrPJRuiz/sysvoid-os/tree/"+channel));
        else if (a=="steam" && QStandardPaths::findExecutable("steam").isEmpty()) QDesktopServices::openUrl(QUrl("https://store.steampowered.com/about/"));
        else {
            if (a.startsWith("kcm_")) a.prepend("systemsettings ");
            auto args=a.split(' ');
            auto cmd=args.takeFirst();
            if (!QProcess::startDetached(cmd,args)) info("Unable to launch "+cmd);
        }
    };
    auto render=[&]{
        auto query=search->text().trimmed();
        int index=nav->currentRow();
        title->setText(query.isEmpty()?pages[index].name:"Search results");
        auto content=new QWidget;
        content->setObjectName("content");
        auto rows=new QVBoxLayout(content);
        rows->setContentsMargins(0,0,6,0);
        rows->setSpacing(0);
        QSet<QString> seen;
        for (int i=0;i<pages.size();i++){
            if (query.isEmpty() && i!=index) continue;
            for (auto &r:pages[i].rows){
                if (seen.contains(r.title) || !(pages[i].name+" "+r.title+" "+r.detail).contains(query,Qt::CaseInsensitive)) continue;
                seen.insert(r.title);
                auto button=new QPushButton;
                button->setAccessibleName(r.title);
                button->setMinimumHeight(62);
                auto line=new QHBoxLayout(button);
                line->setContentsMargins(18,8,21,8);
                line->setSpacing(15);
                auto image=new QLabel;
                static const QMap<QString,QString> symbols{
                    {"graphics","video-display"},{"anti","security-high"},{"steam","applications-games"},
                    {"gaming","input-gaming"},{"kcm_powerdevilprofilesconfig","battery"},
                    {"kcm_gamecontroller","input-gaming"},{"scene","preferences-desktop-wallpaper"},
                    {"kcm_pulseaudio","audio-volume-high"},{"kcm_kscreen","video-display"}
                };
                image->setPixmap(QIcon::fromTheme(symbols.value(r.action,pages[i].icon)).pixmap(18,18));
                line->addWidget(image);
                auto desc=new QLabel(r.title.toHtmlEscaped()+"<br><span style='color:#566374;font-size:13px'>"+r.detail.toHtmlEscaped()+"</span>");
                desc->setWordWrap(true);
                line->addWidget(desc,1);
                auto arrow=new QLabel("›");
                arrow->setStyleSheet("font-size:22px");
                if (r.action=="steam") {
                    auto status=new QLabel(QStandardPaths::findExecutable("steam").isEmpty()?"Steam not detected":"Installed");
                    status->setStyleSheet("font-size:12px;color:#566374");
                    status->setAttribute(Qt::WA_TransparentForMouseEvents);
                    line->addWidget(status);
                }
                line->addWidget(arrow);
                for (auto l:{image,desc,arrow}) l->setAttribute(Qt::WA_TransparentForMouseEvents);
                rows->addWidget(button);
                QObject::connect(button,&QPushButton::clicked,[&,a=r.action]{act(a);});
            }
        }
        if (seen.isEmpty()) rows->addWidget(new QLabel("No matching settings"));
        auto list=content->findChildren<QPushButton*>();
        if (!list.isEmpty()){
            list.first()->setStyleSheet("border-top-left-radius:12px;border-top-right-radius:12px");
            list.last()->setStyleSheet(list.last()->styleSheet()+";border-bottom-left-radius:12px;border-bottom-right-radius:12px");
        }
        rows->addStretch();
        scroll->setWidget(content);
    };
    QObject::connect(nav,&QListWidget::currentRowChanged,[&]{search->clear();render();});
    QObject::connect(nav,&QListWidget::itemClicked,[&]{search->clear();});
    QObject::connect(search,&QLineEdit::textChanged,render);
    nav->setCurrentRow(app.arguments().contains("--gaming")?9:0);
    window.showMaximized();
    return app.exec();
}
