#include "performance.h"
#include "gaming.h"
#include "theme.h"
#include "hardware.h"

struct Row {QString title,detail,action,icon;};
struct Page {QString name,icon; QList<Row> rows;};

static void addGamingControls(QVBoxLayout *rows) {
    auto card=[&](QString icon,QString title) {
        auto frame=new QFrame;
        frame->setStyleSheet(QString("QFrame#gamingPanel {background:%1;border:1px solid %2;border-radius:12px}")
            .arg(lake::dark()?"#394a5b":"#f8fcff",lake::dark()?"#738699":"#c0d5e1"));
        frame->setObjectName("gamingPanel");
        rows->addWidget(frame);
        auto grid=new QGridLayout(frame);
        grid->setContentsMargins(18,13,18,13);
        grid->setHorizontalSpacing(15);
        grid->setVerticalSpacing(7);
        grid->setColumnStretch(1,1);
        auto logo=new QLabel;
        logo->setPixmap(lake::icon(icon).pixmap(QSize(32,32),frame->devicePixelRatioF()));
        grid->addWidget(logo,0,0);
        auto heading=new QLabel(title);
        heading->setStyleSheet("font-size:17px;font-weight:600");
        grid->addWidget(heading,0,1);
        return grid;
    };
    auto steam=card("pref-steam","Steam and games");
    auto description=new QLabel;
    description->setWordWrap(true);
    steam->addWidget(description,1,1,1,2);
    auto actions=new QHBoxLayout;
    steam->addLayout(actions,0,2);
    auto launch=[&](QString name,QString program) {
        auto button=new QPushButton(name);
        actions->addWidget(button);
        QObject::connect(button,&QPushButton::clicked,button,[button,program,name]{
            if (!QProcess::startDetached(program,{}))
                QMessageBox::warning(button,name,"Could not start "+program);
        });
        return button;
    };
    auto setup=launch("Gaming Setup","/usr/bin/sysvoid-welcome");
    setup->setIcon(lake::icon("pref-game-setup"));
    setup->setIconSize({20,20});
    auto open=launch("Open Steam","/usr/games/steam");
    open->setObjectName("go");
    auto games=new QComboBox;
    games->setAccessibleName("Installed Steam games");
    games->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    steam->addWidget(games,2,1);
    auto play=new QPushButton("Play");
    steam->addWidget(play,2,2,Qt::AlignRight);
    QObject::connect(play,&QPushButton::clicked,games,[games]{
        auto id=games->currentData().toString();
        if (!id.isEmpty() && !QDesktopServices::openUrl(QUrl("steam://rungameid/"+id)))
            QMessageBox::warning(games,"Play","Open Steam and sign in to start this game.");
    });
    auto compatibility=new QLabel("In Steam, open a game’s Properties → Compatibility to choose GE-Proton. Restart Steam if it was open during setup.");
    compatibility->setWordWrap(true);
    compatibility->setStyleSheet("font-size:13px");
    steam->addWidget(compatibility,3,1,1,2);
    auto refresh=[=]{
        bool installed=QFileInfo("/usr/games/steam").isExecutable();
        open->setVisible(installed);
        setup->setObjectName(installed?"setup":"go");
        setup->style()->unpolish(setup);
        setup->style()->polish(setup);
        auto selected=games->currentData();
        games->clear();
        auto home=QDir::homePath();
        bool hasProton=false;
        for (auto base:{"/.steam/steam","/.steam/root","/.steam/debian-installation","/.local/share/Steam"})
            hasProton |= QFileInfo(home+base+"/compatibilitytools.d/GE-Proton11-20-x86_64/proton").isExecutable();
        compatibility->setVisible(hasProton);
        QSet<QString> ids;
        for (auto prefix:{"/.local/share/Steam","/.steam/steam","/.steam/debian-installation","/.var/app/com.valvesoftware.Steam/data/Steam"}){
            QDir folder(home+prefix+"/steamapps");
            for (auto file:folder.entryList({"appmanifest_*.acf"},QDir::Files)){
                auto id=QRegularExpression("^appmanifest_([0-9]+)\\.acf$").match(file).captured(1);
                if (id.isEmpty() || ids.contains(id)) continue;
                auto name=QRegularExpression("\"name\"\\s+\"([^\"]+)\"").match(sysvoid::read(folder.filePath(file))).captured(1);
                if (name.isEmpty() || name.startsWith("Steam Linux Runtime",Qt::CaseInsensitive)
                    || name.startsWith("Proton ",Qt::CaseInsensitive)) continue;
                ids.insert(id);
                games->addItem(name,id);
            }
        }
        if (selected.isValid()) games->setCurrentIndex(qMax(0,games->findData(selected)));
        games->setVisible(!ids.isEmpty());
        play->setVisible(!ids.isEmpty());
        description->setText(!ids.isEmpty()?"Choose a game from your Steam library.":
            installed?"Open Steam to install your first game. Your games will appear here.":
            "Gaming Setup includes Steam, GE-Proton, 32-bit libraries and Easy Anti-Cheat for supported games.");
    };
    refresh();
    QObject::connect(qApp,&QGuiApplication::applicationStateChanged,games,[refresh](Qt::ApplicationState state){
        if (state==Qt::ApplicationActive) refresh();
    });

    auto performance=card("pref-trophy","sysVoid GameBoost");
    auto mode=new QCheckBox("Enable GameBoost for Steam games");
    auto hud=new QCheckBox("Show FPS and system stats with MangoHud");
    auto status=sysvoid::probe("/usr/bin/gamemoded",{"-s"});
    if (!status.isEmpty()) mode->setToolTip(status);
    performance->addWidget(mode,2,1,1,2);
    performance->addWidget(hud,3,1,1,2);
    auto hint=new QLabel;
    hint->setWordWrap(true);
    hint->setStyleSheet("font-size:13px");
    performance->addWidget(hint,6,1,1,2);
    QSettings prefs("sysvoid-os","gaming");
    const GamingOptions options(prefs);
    mode->setChecked(options.mode);
    hud->setChecked(options.hud);
    performance::controls(performance,mode);
    auto showStatus=[hint]{
        QSettings settings("sysvoid-os","gaming");
        hint->setText(settings.value("status","Applies to the last Steam account used on this PC. Exit Steam to apply changes.").toString());
    };
    auto timer=new QTimer(hint);
    QObject::connect(timer,&QTimer::timeout,hint,showStatus);
    timer->start(1200);
    showStatus();
    auto changed=[=]{
        QSettings settings("sysvoid-os","gaming");
        settings.setValue("autoMode",mode->isChecked());
        settings.setValue("autoHud",hud->isChecked());
        settings.setValue("revision",QUuid::createUuid().toString());
        settings.setValue("status","Checking Steam games...");
        settings.sync();
        if (settings.status()!=QSettings::NoError ||
            !QProcess::startDetached("/usr/libexec/sysvoid-steam",{})) {
            settings.setValue("status","Could not start automatic setup. Try again after signing in.");
        }
        showStatus();
    };
    QObject::connect(mode,&QCheckBox::toggled,hint,changed);
    QObject::connect(hud,&QCheckBox::toggled,hint,changed);
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QWidget window;
    window.setWindowTitle("Settings");
    window.setWindowIcon(lake::icon("settings"));
    window.resize(1160,740);
    window.setObjectName("base");
    lake::style(window);

    auto layout=new QHBoxLayout(&window);
    layout->setContentsMargins(14,14,34,16);
    layout->setSpacing(34);
    auto side=new QVBoxLayout;
    layout->addLayout(side);
    auto profile=new QHBoxLayout;
    auto avatar=new QLabel;
    avatar->setPixmap(lake::icon("start").pixmap(48,48));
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
    nav->setStyleSheet("QListWidget::item {padding:2px 8px}");
    nav->setIconSize({24,24});
    nav->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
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
    Row graphics{"Graphics and devices",gpu.trimmed().isEmpty()?"Check graphics adapters":gpu.trimmed(),"graphics","pref-gpu"};
    Row power{"Power and battery","Power profiles, screen timeout and sleep","kcm_powerdevilprofilesconfig","pref-power"};
    Row security{"Secure Boot","Firmware status: "+sb+"  ·  View machine owner key status","secure","pref-secure"};
    Row wallpaper{"Appearance","Choose a lake scene or follow the time of day","scene","photos"};
    Row automatic{"Automatic theme","Sunrise at 5 AM, day at 7 AM, sunset at 5 PM and night at 7 PM","automatic","pref-auto"};
    Row remote{"SSH and SFTP","Set up remote access, trusted networks and file transfers","sysvoid-remote","pref-ssh"};
    Row updates{"Software updates","Review available Debian and Flatpak updates","/usr/local/bin/plasma-discover --mode update","pref-upgrade"};
    QList<Page> pages{
        {"Home","home",{{"sysVoid OS  ·  "+channel,system,"systemsettings","pref-about"},wallpaper,graphics,security,updates}},
        {"System","computer",{{"Display","Resolution, scaling and multiple displays","kcm_kscreen","pref-display"},{"Sound","Output, input and volume","kcm_pulseaudio","pref-sound"},{"Notifications","Application alerts and Do Not Disturb","kcm_notifications","pref-bell"},power,{"Storage",QString("%1 GiB available on the system volume").arg(disk.bytesAvailable()>>30),"sysvoid-files /","pref-storage"},{"Task Manager","Processes and resource use","sysvoid-tasks","monitor"}}},
        {"Bluetooth and devices","pref-devices",{graphics,{"Bluetooth","Pair and manage devices","kcm_bluetooth","pref-bluetooth"},{"Mouse","Pointer speed and buttons","kcm_mouse","pref-mouse"},{"Touchpad","Gestures and scrolling","kcm_touchpad","pref-touchpad"},{"Removable storage","Automatic mounting","kcm_device_automounter","pref-usb"}}},
        {"Network and internet","pref-network",{remote,{"Connections","Wi-Fi, Ethernet and VPN","kcm_networkmanagement","pref-connections"},{"Proxy","Configure network proxy","kcm_proxy","pref-proxy"}}},
        {"Personalization","pref-personal",{automatic,wallpaper,{"Colors","Light, dark and accent colors","kcm_colors","pref-colors"},{"Themes","Desktop appearance","kcm_lookandfeel","pref-themes"},{"Fonts","Size and rendering","kcm_fonts","pref-fonts"},{"Night light","Warm display colors after dark","kcm_nightlight","pref-night"}}},
        {"Apps","pref-apps",{{"Software Store","Search Debian and Flathub for apps","/usr/local/bin/plasma-discover","store"},{"Installed apps","Browse or remove Debian packages and Flatpaks","/usr/local/bin/plasma-discover --mode installed","report"},{"AppImages","Add portable apps to Start or remove them","sysvoid-appimage","archive"},{"Default apps","Browser, email and file manager","kcm_componentchooser","pref-defaults"},{"Startup apps","Choose what starts at sign-in","kcm_autostart","pref-startup"}}},
        {"Windows apps","pref-windows",{{"Windows Mode","Create or open a virtual machine using your own Windows ISO and license","virt-manager --connect qemu:///system","pref-vm"},{"Virtualization",QFile::exists("/dev/kvm")?"KVM device present":"KVM unavailable. Check firmware virtualization support.","kvm","info"}}},
        {"Accounts","pref-accounts",{{"Your account","Profile, password and other users","kcm_users","pref-profile"},{"Session","Restore applications after sign-in","kcm_smserver","taskview"}}},
        {"Time and language","pref-time",{{"Date and time","Clock, time zone and synchronization","kcm_clock","calendar"},{"Language and region","Display language and formats","kcm_regionandlang","pref-region"},{"Keyboard","Input layouts and typing","kcm_keyboard","pref-keyboard"}}},
        {"Gaming","games",{{"Gaming Center","Steam setup, game library, GameMode and performance overlay","gaming","pref-trophy"},graphics,{"Game controllers","View connected controllers and test input","kcm_gamecontroller","pref-controller"},power,{"Anti-cheat","Check support before installing a game","anti","pref-anti"}}},
        {"Accessibility","pref-accessibility",{{"Accessibility","Visual cues, keyboard filters and screen reader","kcm_access","pref-assist"},{"Shortcuts","Customize keyboard commands","kcm_keys","pref-shortcuts"},{"Desktop effects","Magnification and animations","kcm_kwin_effects","pref-effects"}}},
        {"Privacy and security","pref-privacy",{remote,security,{"Screen lock","Automatic locking and password protection","kcm_screenlocker","pref-lock"},{"Recent activity","Manage file and application history","kcm_recentFiles","pref-history"},{"Search","Choose indexed folders","kcm_baloofile","pref-search"}}},
        {"Updates","updates",{updates,{"Automatic updates","Let the store install app and system updates in the background","auto-updates","backup"},{"sysVoid OS  ·  "+channel,"View builds and installation notes","repo","pref-release"}}}
    };
    if (app.arguments().contains("--test-icons")) {
        QMap<QString,QString> names;
        auto check=[&](QString id, QString label) {
            if (id.isEmpty() || (names.contains(id) && names[id]!=label))
                qFatal("Missing or reused Settings icon for %s",qPrintable(label));
            names[id]=label;
        };
        for (const auto &page:pages) {
            check(page.icon,"section:"+page.name);
            for (const auto &row:page.rows) check(row.icon,"row:"+row.title+":"+row.action);
        }
        check("pref-steam","Gaming Center: Steam");
        check("pref-game-setup","Gaming Center: Gaming Setup");
        for (QString theme:{"SysVoidDay","SysVoidNight"}) {
            QSet<QByteArray> rendered;
            for (const auto &id:names.keys()) {
                QString path="/usr/share/icons/"+theme+"/scalable/apps/sysvoid-app-"+id+".svg";
                auto im=QIcon(path).pixmap(32,32).toImage().convertToFormat(QImage::Format_RGBA8888);
                QByteArray pixels(reinterpret_cast<const char*>(im.constBits()),im.sizeInBytes());
                bool visible=false;
                for (int i=3;i<pixels.size();i+=4) visible |= pixels.at(i)!=0;
                if (!visible || rendered.contains(pixels)) qFatal("Blank or duplicate icon %s",qPrintable(path));
                rendered.insert(pixels);
            }
            qInfo()<<theme<<rendered.size()<<"distinct Settings icons";
        }
        return 0;
    }
    for (auto &p:pages) new QListWidgetItem(lake::icon(p.icon),p.name,nav);
    auto act=[&](QString a){
        auto info=[&](QString msg){QMessageBox::information(&window,"sysVoid OS",msg);};
        if (a=="graphics") performance::hub(&window);
        else if (a=="secure"){
            QString key="/var/lib/dkms/mok.pub";
            auto result=sysvoid::probe("/usr/bin/mokutil",{"--test-key",key});
            info(gpu+"\nSecure Boot: "+sb+"\n"+(result.isEmpty()?"No confirmed DKMS key enrollment.":result));
        } else if (a=="scene"){
            QStringList options{"Automatic","Sunrise","Day","Sunset","Night"};
            const QList<int> modes{lake::automatic,lake::sunrise,lake::day,lake::sunset,lake::night};
            auto choice=QInputDialog::getItem(&window,"Appearance","Wallpaper, icons and colors",
                options,modes.indexOf(lake::choice()),false);
            if (!choice.isEmpty()) lake::select(modes.at(options.indexOf(choice)));
        } else if (a=="kvm") info("Windows Mode uses Virtual Machine Manager. Enable Intel VT-x or AMD-V, then choose Create a new virtual machine and select your Windows installation media.");
        else if (a=="anti") info("Check the publisher’s Linux or Proton support for each game. Some anti-cheat systems require a native Windows installation.");
        else if (a=="repo") QDesktopServices::openUrl(QUrl("https://github.com/MrPJRuiz/sysvoid-os/tree/"+channel));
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
        rows->setSpacing(7);
        QSet<QString> seen;
        for (int i=0;i<pages.size();i++){
            if (query.isEmpty() && i!=index) continue;
            for (auto &r:pages[i].rows){
                QString keywords=pages[i].name+" "+r.title+" "+r.detail;
                if (r.action=="gaming") keywords+=" GameBoost profiles graphics refresh HDR GPU devices audio mouse cooling benchmark FPS launch options Gaming Setup Steam and games 32-bit libraries GE-Proton Steam Linux Runtime 4 Proton Easy Anti-Cheat MangoHud Steam library";
                if (seen.contains(r.icon) || !keywords.contains(query,Qt::CaseInsensitive)) continue;
                seen.insert(r.icon);
                if (r.action=="gaming") {
                    addGamingControls(rows);
                    continue;
                }
                if (r.action=="kcm_kwin_effects") {
                    auto effects=new QHBoxLayout;
                    effects->addWidget(performance::toggle("startupSound","Play a sound at sign-in",false));
                    auto reduced=new QCheckBox("Reduce motion");
                    reduced->setChecked(sysvoid::probe("/usr/bin/kreadconfig6",{"--file","kdeglobals","--group","KDE","--key","AnimationDurationFactor","--default","1"}).toDouble()==0);
                    QObject::connect(reduced,&QCheckBox::toggled,reduced,[](bool on){
                        QProcess::execute("kwriteconfig6",{"--file","kdeglobals","--group","KDE","--key","AnimationDurationFactor","--notify",on?"0":"1"});
                    });
                    effects->addWidget(reduced);
                    effects->addWidget(performance::action("System sounds","systemsettings",{"kcm_soundtheme"}));
                    rows->addLayout(effects);
                }
                auto button=new QPushButton;
                button->setAccessibleName(r.title);
                button->setMinimumHeight(62);
                auto line=new QHBoxLayout(button);
                line->setContentsMargins(18,8,21,8);
                line->setSpacing(15);
                auto image=new QLabel;
                image->setAlignment(Qt::AlignCenter);
                image->setPixmap(lake::icon(r.icon).pixmap(QSize(32,32),window.devicePixelRatioF()));
                line->addWidget(image);
                auto desc=new QLabel(r.title.toHtmlEscaped()+"<br><span style='font-size:13px'>"+r.detail.toHtmlEscaped()+"</span>");
                desc->setWordWrap(true);
                line->addWidget(desc,1);
                auto arrow=new QLabel("›");
                arrow->setStyleSheet("font-size:22px");
                if (r.action=="automatic" || r.action=="auto-updates") {
                    bool updates=r.action=="auto-updates";
                    auto toggle=new QPushButton;
                    toggle->setObjectName("automatic");
                    toggle->setMinimumWidth(68);
                    toggle->setAccessibleName(r.title);
                    toggle->setCheckable(true);
                    const QStringList keys{"--file","PlasmaDiscoverUpdates","--group","Global","--key","UseUnattendedUpdates"};
                    auto enabled=[keys]{return sysvoid::probe("/usr/bin/kreadconfig6",keys).trimmed()=="true";};
                    toggle->setChecked(updates ? enabled() : lake::choice()==lake::automatic);
                    toggle->setText(toggle->isChecked()?"On":"Off");
                    line->addWidget(toggle);
                    delete arrow;
                    QObject::connect(toggle,&QPushButton::clicked,[toggle,updates,keys,enabled](bool on){
                        if (updates) {
                            auto args=keys+QStringList{"--notify","--type","bool",on?"true":"false"};
                            if (QProcess::execute("/usr/bin/kwriteconfig6",args)!=0 || enabled()!=on) {
                                toggle->setChecked(enabled());
                                QMessageBox::warning(toggle,"Automatic updates","Could not save this setting.");
                            }
                        } else lake::select(on ? lake::automatic : lake::currentScene());
                        toggle->setText(toggle->isChecked()?"On":"Off");
                    });
                    QObject::connect(button,&QPushButton::clicked,toggle,&QPushButton::click);
                    rows->addWidget(button);
                    continue;
                }
                line->addWidget(arrow);
                for (auto l:{image,desc,arrow}) l->setAttribute(Qt::WA_TransparentForMouseEvents);
                rows->addWidget(button);
                QObject::connect(button,&QPushButton::clicked,[&,a=r.action]{act(a);});
            }
        }
        if (seen.isEmpty()) rows->addWidget(new QLabel("No matching settings"));
        rows->addStretch();
        scroll->setWidget(content);
    };
    QObject::connect(nav,&QListWidget::currentRowChanged,[&]{search->clear();render();});
    QObject::connect(nav,&QListWidget::itemClicked,[&]{search->clear();});
    QObject::connect(search,&QLineEdit::textChanged,render);
    nav->setCurrentRow(app.arguments().contains("--gaming")?9:0);
    QTimer poll;
    QString current=lake::name();
    int mode=lake::choice();
    QObject::connect(&poll,&QTimer::timeout,&window,[&]{
        if (current==lake::name() && mode==lake::choice()) return;
        mode=lake::choice();
        current=lake::name();
        lake::style(window);
        window.setWindowIcon(lake::icon("settings"));
        for (int i=0; i<nav->count(); ++i) nav->item(i)->setIcon(lake::icon(pages[i].icon));
        avatar->setPixmap(lake::icon("start").pixmap(48,48));
        render();
    });
    poll.start(1000);
    window.showMaximized();
    return app.exec();
}
