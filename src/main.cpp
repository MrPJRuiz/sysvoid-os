#include <QImageReader>
#include "responsiveness.h"
#include "changes.h"
#include "enrollment.h"
#include "theme.h"
#include <QtDBus>
#include <KIconLoader>
#include <LayerShellQt/Window>
#include <KApplicationTrader>
#include <KService>
#include "quiet_hours.h"

namespace {
QString readText(QString file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
}
// Use KDE's existing Wayland idle monitor. Do not start a second input
// monitor or change the user's own pause/enable setting.
class IndexBudget final: public QObject {
    Q_OBJECT
    QProcess update;
    bool idle=false;
    int last=0;
    void adjust() {
        if(update.state()!=QProcess::NotRunning) return;
        const auto bus=QDBusConnection::sessionBus();
        if(!bus.interface() || !bus.interface()->isServiceRegistered("org.kde.baloo").value()) return;
        const bool gaming=bus.interface()->isServiceRegistered("org.sysvoid.GameBoost").value();
        const int budget=preferences::quota(idle && !gaming && responsive::sample().quiet(),preferences::enabled("quietIndex"));
        if(last==budget) return;
        last=budget;
        update.start("/usr/bin/systemctl",{"--user","set-property","--runtime",
                     "background-sysvoidindex.slice",QString("CPUQuota=%1%").arg(budget)});
    }
public:
    explicit IndexBudget(QObject *parent):QObject(parent) {
        // A new account may have no preferences directory when the session starts.
        const auto file=QSettings("sysvoid-os","preferences").fileName();
        QDir().mkpath(QFileInfo(file).absolutePath());
        changes::observe(this,file,[this]{adjust();});
        auto indexer=new QDBusServiceWatcher("org.kde.baloo",QDBusConnection::sessionBus(),
            QDBusServiceWatcher::WatchForOwnerChange,this);
        connect(indexer,&QDBusServiceWatcher::serviceOwnerChanged,this,[this]{last=0;adjust();});
        auto bus=QDBusConnection::sessionBus();
        bus.connect("org.kde.baloo_idle_monitor","/","org.freedesktop.DBus.Properties",
                    "PropertiesChanged",this,SLOT(changed(QString,QVariantMap,QStringList)));
        auto games=new QDBusServiceWatcher("org.sysvoid.GameBoost",bus,
            QDBusServiceWatcher::WatchForOwnerChange,this);
        connect(games,&QDBusServiceWatcher::serviceOwnerChanged,this,[this]{adjust();});
        connect(&update,&QProcess::finished,this,[this](int code){
            if(code) last=0;
            else adjust();
        });
        // Search can activate Baloo early. Otherwise start once the desktop
        // has settled, keeping the existing condition for disabled indexing.
        auto start=new QTimer(this);
        start->setTimerType(Qt::VeryCoarseTimer);
        connect(start,&QTimer::timeout,this,[this,start,bus]{
            if(!bus.interface() || bus.interface()->isServiceRegistered("org.sysvoid.GameBoost").value()) return;
            if(!bus.interface()->isServiceRegistered("org.kde.baloo").value())
                QProcess::startDetached("/usr/bin/systemctl",{"--user","start","sysvoid-idle.target"});
            adjust();
            start->deleteLater();
        });
        start->start(75000);
    }
private slots:
    void changed(const QString &,const QVariantMap &values,const QStringList &) {
        if(!values.contains("idle")) return;
        idle=values.value("idle").toBool();
        adjust();
    }
};
void scheduleBackground(QCoreApplication &app) {
    new IndexBudget(&app);
    preferences::motion();
    auto poll=new QTimer(&app);
    QObject::connect(poll,&QTimer::timeout,&app,preferences::motion);
    poll->setTimerType(Qt::VeryCoarseTimer);
    poll->start(15000);
    QTimer::singleShot(35000,&app,[]{
        if(preferences::enabled("preload",true) && responsive::sample().warmMiB(false,false))
            QProcess::startDetached("/usr/libexec/sysvoid-warm",{});
    });
}
void syncBin() {
    const QString path = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+"/03-trash.desktop";
    if (!QFileInfo(path).isFile() || QFileInfo(path).isSymLink()) return;
    QSettings bin(path,QSettings::IniFormat);
    bin.beginGroup("Desktop Entry");
    if (bin.value("Exec")!="sysvoid-files trash:/") return;
    const QString current=bin.value("Icon").toString();
    if (current!="user-trash" && current!="user-trash-full") return;
    const QSettings status(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/trashrc",QSettings::IniFormat);
    const QString icon=status.value("Status/Empty",true).toBool()?"user-trash":"user-trash-full";
    if (current!=icon) QProcess::execute("kwriteconfig6",{"--file",path,"--group","Desktop Entry","--key","Icon",icon});
}
void applyScene() {
    syncBin();
    static int previous = lake::automatic;
    const int scene = lake::currentScene();
    QSettings prefs("sysvoid-os","sysvoid-os");
    auto folder=prefs.value("slideFolder").toString();
    int minutes=qBound(1,prefs.value("slideMinutes",15).toInt(),1440);
    auto slot=QDateTime::currentSecsSinceEpoch()/(60*minutes);
    static qint64 lastSlot=-1;
    static QString lastFolder;
    bool rotate=!folder.isEmpty() && QDir::isAbsolutePath(folder);
    if(previous==scene && folder==lastFolder && (!rotate || lastSlot==slot))return;
    auto bus = QDBusConnection::sessionBus();
    if (!bus.interface() || !bus.interface()->isServiceRegistered("org.kde.plasmashell")) return;
    const bool dark = lake::darkScene(scene);
    const QString theme = dark ? "SysVoidNight" : "SysVoidDay";
    const QString wallpaper = lake::wallpaper(scene);
    auto photo=QSettings("sysvoid-os","sysvoid-os").value("customPhoto").toString();
    if(!QDir::isAbsolutePath(photo)||!QFileInfo(photo).isFile()) photo="/usr/share/sysvoid-os/"+wallpaper;
    if(rotate){
        QDir dir(folder);
        auto files=dir.entryList({"*.png","*.jpg","*.jpeg","*.webp"},QDir::Files|QDir::Readable|QDir::NoSymLinks,QDir::Name);
        for(int i=0;i<files.size();++i){
            auto path=dir.filePath(files.at((slot+i)%files.size()));
            if(QImageReader(path).canRead()){photo=path;break;}
        }
    }
    if(previous==scene){
        if(!QProcess::execute("plasma-apply-wallpaperimage",{photo})){lastSlot=slot;lastFolder=folder;}
        return;
    }
    lastSlot=slot;
    lastFolder=folder;
    if(!prefs.contains("lockPhoto"))for (const auto &key : {"Image","ImagePreview"})
        QProcess::execute("kwriteconfig6",{"--file","kscreenlockerrc","--group","Greeter","--group","Wallpaper",
            "--group","org.kde.image","--group","General","--key",key,"--notify","file:///usr/share/sysvoid-os/"+wallpaper});
    if (previous != lake::automatic && lake::darkScene(previous) == dark) {
        if (!QProcess::execute("plasma-apply-wallpaperimage",{photo}))
            previous = scene;
        return;
    }
    // Run helpers in order so concurrent writes cannot undo the icon change.
    if (QProcess::execute("kwriteconfig6",{"--file","kdeglobals","--group","Icons","--key","Theme","--notify",theme}))
        return;
    // Invalidate both KIconLoader and Qt platform caches before Plasma
    // repaints the panel in response to the palette change.
    for (int group=KIconLoader::FirstGroup; group<KIconLoader::LastGroup; ++group) {
        KIconLoader::emitChange(static_cast<KIconLoader::Group>(group));
        auto signal = QDBusMessage::createSignal("/KGlobalSettings","org.kde.KGlobalSettings","notifyChange");
        signal << 4 << group; // IconChanged
        bus.send(signal);
    }
    auto accent=QSettings("sysvoid-os","sysvoid-os").value("accent").toString();
    QStringList scheme{theme};
    if(QRegularExpression("^#[a-fA-F0-9]{6}$").match(accent).hasMatch()) scheme<<"--accent-color"<<accent;
    if (QProcess::execute("plasma-apply-colorscheme",scheme)) return;
    if (QProcess::execute("plasma-apply-wallpaperimage",{photo})) return;
    if (!QStandardPaths::findExecutable("gsettings").isEmpty()) {
        for (auto pair : {QStringList{"color-scheme",dark?"prefer-dark":"default"},
                          QStringList{"icon-theme",theme},
                          QStringList{"gtk-theme","Breeze"}})
            QProcess::execute("gsettings",QStringList{"set","org.gnome.desktop.interface"}+pair);
    }
    previous = scene;
}
void launch(QString program, QStringList args = {}) {
    if (!QProcess::startDetached(program,args))
        QMessageBox::warning(nullptr,"sysVoid OS",program + " could not start.");
}
}

int main(int argc, char **argv) {
    if (argc == 2 && QString(argv[1]) == "--test") {
        auto at=[](int h){ return QDateTime(QDate(2026,1,1),QTime(h,0)); };
        if(quiet::endOfWindow(at(23),QTime(22,0),QTime(7,0))!=at(7).addDays(1)
           || quiet::endOfWindow(at(7),QTime(22,0),QTime(7,0)).isValid()
           || quiet::endOfWindow(at(1),QTime(22,0),QTime(7,0))!=at(7)
           || quiet::endOfWindow(at(12),QTime(9,0),QTime(15,0))!=at(15))return 3;
        const QStringList images{"night.png","dawn.png","day.png","sunset.png"};
        for (int h = 0; h < 24; ++h) {
            const auto mode = lake::scene(h);
            if (mode != "000001122222222223300000"[h]-'0' || lake::wallpaper(mode) != images.at(mode)) return 1;
            if (lake::darkScene(mode) != (h < 7 || h >= 19)) return 2;
        }
        return 0;
    }
    const bool live = QFile::exists("/run/live/medium/live/filesystem.squashfs");
    if (argc==2 && QString(argv[1])=="--session") {
        // The desktop coordinator doesn't own any widgets or windows.
        QCoreApplication app(argc,argv);
        app.setOrganizationName("sysvoid-os");
        app.setApplicationName("sysvoid-os");
        if (!QDBusConnection::sessionBus().registerService("org.sysvoid.Session")) return 0;
        QTimer quietTimer;
        quietTimer.setTimerType(Qt::VeryCoarseTimer);
        QObject::connect(&quietTimer,&QTimer::timeout,&app,quiet::update);
        quietTimer.start(30000);
        quiet::update();
        QTimer::singleShot(6000,&app,[]{
            const QSettings prefs("sysvoid-os","gaming");
            if (prefs.value("fastDisplay",false).toBool()) QProcess::startDetached("sysvoid-refresh",{"--auto"});
            if (prefs.value("startupSound",false).toBool())
                QProcess::startDetached("pw-play",{"/usr/share/sounds/sysvoid/stereo/desktop-login.wav"});
        });
        if (!live) QTimer::singleShot(9000,&app,[]{
            if (!enrollment::relevant()) return;
            bool ok=enrollment::enrolled();
            auto id=sysvoid::probe("/usr/bin/openssl",{"x509","-in",enrollment::cert,"-inform","DER","-fingerprint","-sha256","-noout"});
            QSettings state("sysvoid-os","enrollment");
            if (ok && !id.isEmpty() && state.value("confirmed")==id) return;
            if (ok) state.setValue("confirmed",id); else state.remove("confirmed");
            QProcess::startDetached("/usr/bin/notify-send",{"Secure Boot",ok?"Local driver key enrolled.":"Driver key unconfirmed. Open Settings → System → Graphics drivers to review enrollment."});
        });
        if (!live)
            QTimer::singleShot(4000, &app, [] { QProcess::startDetached("/usr/bin/sysvoid-welcome", {"--first-login"}); });
        // The first-login installer can add Steam after the desktop starts.
        scheduleBackground(app);
        auto games=new QFileSystemWatcher(&app);
        games->addPath("/usr/games");
        auto startSteamSync=[games]{
            if(!QFileInfo("/usr/games/steam").isExecutable() &&
               !QFile::exists(QDir::homePath()+"/.steam/root/config/loginusers.vdf") &&
               !QFile::exists(QDir::homePath()+"/.steam/steam/config/loginusers.vdf") &&
               !QFile::exists(QDir::homePath()+"/.local/share/Steam/config/loginusers.vdf") &&
               !QFile::exists(QDir::homePath()+"/.steam/debian-installation/config/loginusers.vdf")) return;
            if(QProcess::startDetached("/usr/libexec/sysvoid-steam",{})) games->deleteLater();
        };
        QObject::connect(games,&QFileSystemWatcher::directoryChanged,games,startSteamSync);
        QTimer::singleShot(900,games,startSteamSync);
        changes::appearance(&app,applyScene);
        changes::observe(&app,QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/trashrc",syncBin);
        QTimer::singleShot(1500,applyScene);
        QTimer::singleShot(6000,applyScene);
        if (live && readText("/proc/cmdline").split(' ').contains("sysvoid.install"))
            QTimer::singleShot(1600,&app,[]{
                if(!QProcess::startDetached("sysvoid-setup",{}))
                    QProcess::startDetached("notify-send",{"sysVoid OS","Could not start the installer."});
            });
        return app.exec();
    }
    QApplication app(argc,argv);
    app.setOrganizationName("sysvoid-os");
    app.setApplicationName("sysvoid-os");
    app.setApplicationDisplayName("sysVoid OS");
    auto icon = lake::icon;
    auto install = [live] { if (live) launch("sysvoid-setup"); };
    if (app.arguments().contains("--install")) { install(); return 0; }
    if (app.arguments().contains("--guide")) {
        QMessageBox::information(nullptr,"sysVoid OS Guide",
            "Open Start to search applications. Use Settings for personalisation and Windows Mode for virtualisation.\n\n"
            "Boot the USB in UEFI mode. Choose a blank SSD or install alongside Windows. Back up first. Fully shut down Windows before resizing NTFS. Confirm the disk and the new partitions. Keep a backup and recovery key.\n\n"
            "If setup issued a code, choose Enroll MOK, Continue, Yes, enter your code, then reboot.");
        return 0;
    }
    if (!QDBusConnection::sessionBus().registerService("org.sysvoid.Start")) return 0;
    QWidget menu(nullptr,Qt::FramelessWindowHint | Qt::Tool);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.setWindowTitle("Start");
    menu.setWindowIcon(icon("start"));
    const QSize screen = app.primaryScreen()->availableSize();
    menu.setFixedSize(qMin(548,screen.width()-12),qMin(436,screen.height()-36));
    if (app.platformName().startsWith("wayland")) {
        menu.winId();
        using W = LayerShellQt::Window;
        auto surface = W::get(menu.windowHandle());
        surface->setLayer(W::LayerOverlay);
        surface->setAnchors(W::AnchorBottom);
        surface->setMargins({0,0,0,14});
        surface->setKeyboardInteractivity(W::KeyboardInteractivityOnDemand);
        surface->setActivateOnShow(true);
        surface->setScope("sysvoid-start");
    }
    auto frame = new QVBoxLayout(&menu);
    frame->setContentsMargins(0,0,0,0);
    auto card = new QFrame;
    card->setObjectName("card");
    frame->addWidget(card);
    lake::style(menu);
    auto body = new QVBoxLayout(card);
    body->setContentsMargins(0,0,0,0);
    auto main = new QVBoxLayout;
    main->setContentsMargins(28,26,28,0);
    main->setSpacing(16);
    body->addLayout(main,1);
    auto header = new QHBoxLayout;
    auto wolf=new lake::IconLabel(lake::icon("start"),42);
    header->addWidget(wolf);
    header->addStretch();
    auto power = new QPushButton(lake::symbol("system-shutdown",22),QString());
    power->setAccessibleName("Power");
    power->setToolTip("Power");
    power->setIconSize({22,22});
    QObject::connect(power,&QPushButton::clicked,[&]{
        launch("qdbus6",{"org.kde.LogoutPrompt","/LogoutPrompt","promptLogout"});
        app.quit();
    });
    header->addWidget(power);
    main->addLayout(header);
    auto search = new QLineEdit;
    search->addAction(lake::symbol("edit-find"),QLineEdit::LeadingPosition);
    search->setPlaceholderText("Search apps, files and settings");
    search->setFixedHeight(46);
    search->setClearButtonEnabled(true);
    main->addWidget(search);
    auto nav = new QHBoxLayout;
    auto label = new QLabel("Pinned");
    nav->addWidget(label);
    nav->addStretch();
    auto store = new QPushButton(icon("store"),"Software Store");
    store->setIconSize({22,22});
    nav->addWidget(store);
    QObject::connect(store,&QPushButton::clicked,[&]{
        auto text=search->text().trimmed();
        launch("/usr/local/bin/plasma-discover",text.isEmpty()?QStringList{}:QStringList{"--search",text});
        app.quit();
    });
    auto more = new QPushButton("All apps   ›");
    nav->addWidget(more);
    main->addLayout(nav);
    auto grid = new QListWidget;
    grid->setViewMode(QListView::IconMode);
    grid->setMovement(QListView::Static);
    grid->setResizeMode(QListView::Adjust);
    grid->setIconSize({56,56});
    grid->setGridSize({(menu.width()-82)/4,95});
    grid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    main->addWidget(grid,1);
    struct Entry { QString name, image, command; QStringList args{}; };
    const auto home = QDir::homePath();
    QList<Entry> pinned{
        {"Files","files","sysvoid-files"},{"Mail","mail","kmail"},
        {"Calendar","calendar","korganizer"},{"Settings","settings","sysvoid-settings"},
        {"Chromium","chromium","flatpak",{"run","org.chromium.Chromium"}},{"Music","music","elisa"},
        {"Photos","photos","gwenview"},{"Terminal","terminal","konsole"}
    };
    QList<Entry> apps;
    QStringList homeEntries;
    bool indexed=false;
    bool all = false;
    auto fill = [&] {
        const QString q = search->text().trimmed();
        const bool listing = all || !q.isEmpty();
        if (listing && apps.isEmpty()) {
            for (const auto &s : KApplicationTrader::query([](const KService::Ptr &s){return !s->noDisplay();}))
                apps.append({s->name(),s->icon(),"kstart",{"--application",s->desktopEntryName()}});
            apps.append({"Gaming Center","input-gaming","sysvoid-settings",{"--gaming"}});
            std::sort(apps.begin(),apps.end(),[](const Entry &a,const Entry &b){return a.name.localeAwareCompare(b.name)<0;});
        }
        label->setText(!q.isEmpty() ? "Search results" : all ? "All apps" : "Pinned");
        store->setText(q.isEmpty()?"Software Store":"Search Store");
        more->setText(listing ? "‹   Back" : "All apps   ›");
        grid->clear();
        auto append = [&](const Entry &e) {
            auto badge = icon(e.image);
            if (badge.isNull()) badge = QIcon::fromTheme("application-x-executable");
            auto item = new QListWidgetItem(badge,e.name,grid);
            item->setToolTip(e.name);
            item->setData(Qt::UserRole,e.command);
            item->setData(Qt::UserRole+1,e.args);
        };
        for (const auto &e : listing ? apps : pinned)
            if (q.isEmpty() || e.name.contains(q,Qt::CaseInsensitive)) append(e);
        if (!q.isEmpty()) {
            QDir folder(home);
            if(!indexed){
                homeEntries=folder.entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
                indexed=true;
            }
            for (const auto &file : std::as_const(homeEntries))
                if (file.contains(q,Qt::CaseInsensitive))
                    append({file,"folder","xdg-open",{folder.absoluteFilePath(file)}});
        }
    };
    auto open = [&](QListWidgetItem *item) {
        if (!item || item->data(Qt::UserRole).toString().isEmpty()) return;
        const auto command = item->data(Qt::UserRole).toString();
        item->setData(Qt::UserRole,QString());
        launch(command,item->data(Qt::UserRole+1).toStringList());
        app.quit();
    };
    QObject::connect(more,&QPushButton::clicked,[&]{all = !all && search->text().isEmpty(); search->clear(); fill();});
    QObject::connect(search,&QLineEdit::textChanged,fill);
    QObject::connect(search,&QLineEdit::returnPressed,[&]{open(grid->item(0));});
    QObject::connect(grid,&QListWidget::itemClicked,open);
    QObject::connect(grid,&QListWidget::itemActivated,[&](QListWidgetItem *item){ if (!QApplication::mouseButtons()) open(item); });
    fill();
    QShortcut escape(QKeySequence(Qt::Key_Escape),&menu);
    QObject::connect(&escape,&QShortcut::activated,&app,&QApplication::quit);
    QObject::connect(&app,&QGuiApplication::applicationStateChanged,[&](Qt::ApplicationState s){
        if (s == Qt::ApplicationInactive) app.quit();
    });
    menu.show();
    search->setFocus();
    return app.exec();
}

#include "main.moc"
