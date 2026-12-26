#include <QtWidgets>
#include <QtDBus>
#include <array>
#include <LayerShellQt/Window>
#include <KApplicationTrader>
#include <KService>

namespace {
constexpr std::array names{"night","dawn","day","sunset"};
constexpr int scene(int h) {
    if (h < 5 || h >= 20) return 0;
    if (h < 8) return 1;
    return h < 17 ? 2 : 3;
}
QString readText(QString file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
}
void applyScene() {
    int i = QSettings().value("scene",-1).toInt();
    if (i < 0 || i >= int(names.size())) i = scene(QTime::currentTime().hour());
    static int previous = -1;
    if (previous == i) return;
    auto bus = QDBusConnection::sessionBus().interface();
    if (!bus || !bus->isServiceRegistered("org.kde.plasmashell")) return;
    if (QProcess::startDetached("plasma-apply-wallpaperimage",
        {QString("/usr/share/sysvoid-os/%1.png").arg(names.at(i))})) previous = i;
}
void launch(QString program, QStringList args = {}) {
    if (!QProcess::startDetached(program,args))
        QMessageBox::warning(nullptr,"sysVoid OS",program + " could not start.");
}
}

int main(int argc, char **argv) {
    if (argc == 2 && QString(argv[1]) == "--test") {
        constexpr std::array expected{0,0,0,0,0,1,1,1,2,2,2,2,2,2,2,2,2,3,3,3,0,0,0,0};
        for (int i = 0; i < 24; ++i) if (scene(i) != expected[i]) return 1;
        return 0;
    }
    QApplication app(argc,argv);
    app.setOrganizationName("sysvoid-os");
    app.setApplicationName("sysvoid-os");
    app.setApplicationDisplayName("sysVoid OS");
    const QString base = "/usr/share/sysvoid-os/icons/";
    auto icon = [&](QString id){
        auto file = base + id + ".svg";
        return QFile::exists(file) ? QIcon(file) : QIcon::fromTheme(id);
    };
    const bool live = QFile::exists("/run/live/medium/live/filesystem.squashfs");
    const bool vm = live && readText("/sys/class/dmi/id/sys_vendor").contains("QEMU");
    auto install = [vm] {
        if (vm) launch("sudo",{"-n","/usr/bin/calamares"});
        else QMessageBox::information(nullptr,"sysVoid OS","Installation is available in a disposable QEMU VM.");
    };
    if (app.arguments().contains("--install")) { install(); return 0; }
    if (app.arguments().contains("--session")) {
        if (!QDBusConnection::sessionBus().registerService("org.sysvoid.Session")) return 0;
        app.setQuitOnLastWindowClosed(false);
        QTimer clock;
        QObject::connect(&clock,&QTimer::timeout,applyScene);
        clock.start(60000);
        QTimer::singleShot(1500,applyScene);
        QTimer::singleShot(6000,applyScene);
        if (live && readText("/proc/cmdline").split(' ').contains("sysvoid.install"))
            QTimer::singleShot(1600,install);
        return app.exec();
    }
    if (app.arguments().contains("--guide")) {
        QMessageBox::information(nullptr,"sysVoid OS Guide",
            "Open Start to search applications. Use Settings for personalisation and Windows Mode for virtualisation.\n\n"
            "This beta is for disposable QEMU virtual machines. Install erases the selected disk. "
            "Use only a blank virtual disk and eject the ISO before restarting.\n\n"
            "Secure Boot enrollment is not available. Do not import a key for this build.");
        return 0;
    }
    if (!QDBusConnection::sessionBus().registerService("org.sysvoid.Start")) return 0;
    QWidget menu(nullptr,Qt::FramelessWindowHint | Qt::Tool);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.setWindowTitle("Start");
    menu.setWindowIcon(icon("start"));
    const QSize screen = app.primaryScreen()->availableSize();
    menu.setFixedSize(qMin(740,screen.width()-12),qMin(652,screen.height()-36));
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
    menu.setStyleSheet(R"(
      #card {background:rgba(244,245,248,248);border:1px solid #d2d7e1;border-radius:20px;}
      QWidget {color:#18202c;font:10pt "Noto Sans";}
      QLineEdit {border:1px solid #d6dce3;border-radius:22px;background:#f9fafe;padding:0 16px;}
      QLabel {font-weight:600;}
      QPushButton {border:0;border-radius:7px;padding:8px;background:#e8ebee;}
      QPushButton:hover,QListWidget::item:hover,QListWidget::item:selected {background:white;border-radius:9px;}
      QListWidget {background:transparent;border:0;outline:0;}
      #foot {background:#f8f9fc;border-top:1px solid #e1e4eb;border-bottom-left-radius:20px;border-bottom-right-radius:20px;}
      #foot QPushButton {background:transparent;}
      #foot QPushButton:hover {background:#ebeff5;}
    )");
    auto body = new QVBoxLayout(card);
    body->setContentsMargins(0,0,0,0);
    auto main = new QVBoxLayout;
    main->setContentsMargins(28,26,28,0);
    main->setSpacing(16);
    body->addLayout(main,1);
    auto search = new QLineEdit;
    search->addAction(QIcon::fromTheme("edit-find"),QLineEdit::LeadingPosition);
    search->setPlaceholderText("Search apps, files and settings");
    search->setFixedHeight(46);
    search->setClearButtonEnabled(true);
    main->addWidget(search);
    auto nav = new QHBoxLayout;
    auto label = new QLabel("Pinned");
    nav->addWidget(label);
    nav->addStretch();
    auto more = new QPushButton("All apps   ›");
    nav->addWidget(more);
    main->addLayout(nav);
    auto grid = new QListWidget;
    grid->setViewMode(QListView::IconMode);
    grid->setMovement(QListView::Static);
    grid->setResizeMode(QListView::Adjust);
    grid->setIconSize({42,42});
    grid->setGridSize({(menu.width()-82)/6,94});
    grid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    main->addWidget(grid,1);
    struct Entry { QString name, image, command; QStringList args{}; };
    const auto home = QDir::homePath();
    QList<Entry> pinned{
        {"Steam","application-x-executable","xdg-open",{"https://store.steampowered.com/about/"}},
        {"Gaming","input-gaming","wildos-games"},{"Files","files","wildos-files"},
        {"Store","store","wildos-store"},{"Chromium","browser","chromium"},
        {"Settings","settings","wildos-settings"},{"Terminal","terminal","wildos-terminal"},
        {"Mail","mail","wildos-mail"},{"Calendar","calendar","wildos-calendar"},
        {"Write","write","wildos-write"},{"Tables","tables","wildos-tables"},
        {"Slides","slides","wildos-slides"},{"Calculator","calculator","kcalc"},
        {"Notes","notes","wildos-notes"},{"Music","music","wildos-music"},
        {"Videos","videos","wildos-videos"},{"Documents","folder-documents","wildos-files",{home+"/Documents"}},
        {"Pictures","folder-pictures","wildos-files",{home+"/Pictures"}}
    };
    QList<Entry> apps;
    bool all = false;
    auto fill = [&] {
        const QString q = search->text().trimmed();
        const bool listing = all || !q.isEmpty();
        if (listing && apps.isEmpty()) {
            for (const auto &s : KApplicationTrader::query([](const KService::Ptr &s){return !s->noDisplay();}))
                apps.append({s->name(),s->icon(),"kstart",{"--application",s->desktopEntryName()}});
            std::sort(apps.begin(),apps.end(),[](const Entry &a,const Entry &b){return a.name.localeAwareCompare(b.name)<0;});
        }
        label->setText(!q.isEmpty() ? "Search results" : all ? "All apps" : "Pinned");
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
            for (const auto &file : folder.entryList(QDir::AllEntries | QDir::NoDotAndDotDot))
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
    auto foot = new QFrame;
    foot->setObjectName("foot");
    foot->setFixedHeight(64);
    auto tools = new QHBoxLayout(foot);
    tools->setContentsMargins(28,8,24,8);
    auto user = new QLabel;
    user->setPixmap(icon("user-identity").pixmap(34,34));
    tools->addWidget(user);
    tools->addWidget(new QLabel(live ? "Live User" : qEnvironmentVariable("USER")));
    tools->addStretch();
    auto shortcut = [&](QString title,QString id,QString cmd,QStringList args = {}) {
        auto b = new QPushButton(icon(id),QString());
        b->setAccessibleName(title);
        b->setToolTip(title);
        b->setFixedSize(40,40);
        QObject::connect(b,&QPushButton::clicked,[&,cmd,args]{launch(cmd,args);app.quit();});
        tools->addWidget(b);
    };
    shortcut("Files","folder-open","wildos-files");
    shortcut("Settings","configure","wildos-settings");
    shortcut("Power","system-shutdown","qdbus6",{"org.kde.LogoutPrompt","/LogoutPrompt","promptLogout"});
    body->addWidget(foot);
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
