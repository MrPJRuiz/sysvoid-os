#include "changes.h"
#include "performance.h"
#include "gaming.h"
#include "theme.h"
#include "hardware.h"

#include "inventory.h"
#include "settings_pages.h"
#include "dashboard.h"
#include "module_view.h"
#include "detail_pages.h"

static void addGamingControls(QVBoxLayout *rows,bool showBoost) {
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
        auto logo=new lake::IconLabel(lake::icon(icon),32);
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
    struct Library { bool proton=false; QList<QPair<QString,QString>> titles; };
    auto scan=[]{
        Library result;
        auto home=QDir::homePath();
        bool hasProton=false;
        for (auto base:{"/.steam/steam","/.steam/root","/.steam/debian-installation","/.local/share/Steam"})
            hasProton |= QFileInfo(home+base+"/compatibilitytools.d/GE-Proton11-20-x86_64/proton").isExecutable();
        result.proton=hasProton;
        QSet<QString> ids;
        const QRegularExpression manifest(R"(^appmanifest_([0-9]+)\.acf$)");
        const QRegularExpression title(R"rx("name"\s+"([^"]+)")rx");
        QSet<QString> scanned;
        for (auto prefix:{"/.local/share/Steam","/.steam/steam","/.steam/debian-installation","/.var/app/com.valvesoftware.Steam/data/Steam"}){
            QDir folder(home+prefix+"/steamapps");
            auto path=folder.canonicalPath();
            if(path.isEmpty() || scanned.contains(path)) continue;
            scanned.insert(path);
            for (auto file:folder.entryList({"appmanifest_*.acf"},QDir::Files)){
                auto id=manifest.match(file).captured(1);
                if (id.isEmpty() || ids.contains(id)) continue;
                auto name=title.match(sysvoid::read(folder.filePath(file))).captured(1);
                if (name.isEmpty() || name.startsWith("Steam Linux Runtime",Qt::CaseInsensitive)
                    || name.startsWith("Proton ",Qt::CaseInsensitive)) continue;
                ids.insert(id);
                result.titles.append({name,id});
            }
        }
        return result;
    };
    auto watch=new QFutureWatcher<Library>(games);
    watch->setProperty("loaded",false);
    auto refresh=[=]{
        if(!watch->isRunning()) watch->setFuture(QtConcurrent::run(scan));
    };
    compatibility->hide();
    games->hide();
    play->hide();
    open->setVisible(QFileInfo("/usr/games/steam").isExecutable());
    description->setText("Checking your Steam library…");
    QObject::connect(watch,&QFutureWatcher<Library>::finished,games,[=]{
        const auto result=watch->result();
        watch->setProperty("loaded",true);
        compatibility->setVisible(result.proton);
        bool installed=QFileInfo("/usr/games/steam").isExecutable();
        open->setVisible(installed);
        setup->setObjectName(installed?"setup":"go");
        setup->style()->unpolish(setup);
        setup->style()->polish(setup);
        auto selected=games->currentData();
        games->clear();
        for(const auto &[name,id]:result.titles) games->addItem(name,id);
        if (selected.isValid()) games->setCurrentIndex(qMax(0,games->findData(selected)));
        games->setVisible(!result.titles.isEmpty());
        play->setVisible(!result.titles.isEmpty());
        description->setText(!result.titles.isEmpty()?"Choose a game from your Steam library.":
            installed?"Open Steam to install your first game. Your games will appear here.":
            "Gaming Setup includes Steam, GE-Proton, 32-bit libraries and Easy Anti-Cheat for supported games.");
    });
    refresh();
    QObject::connect(qApp,&QGuiApplication::applicationStateChanged,games,[refresh,watch](Qt::ApplicationState state){
        if (state==Qt::ApplicationActive && watch->property("loaded").toBool()) refresh();
    });

    if(!showBoost) return;
    auto performance=card("pref-trophy","sysVoid GameBoost");
    auto mode=new QCheckBox("Enable GameBoost for Steam games");
    auto hud=new QCheckBox("Show FPS and system stats with MangoHud");
    mode->setToolTip("Apply GameBoost automatically when a Steam game starts.");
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
    QDir().mkpath(QFileInfo(prefs.fileName()).absolutePath());
    changes::observe(hint,prefs.fileName(),showStatus);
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
    SettingsWindow window;
    window.setWindowTitle("Settings");
    window.setWindowIcon(lake::icon("settings"));
    window.resize(1180,760);
    window.setObjectName("base");
    lake::style(window);

    auto layout=new QHBoxLayout(&window);
    layout->setContentsMargins(14,14,34,16);
    layout->setSpacing(34);
    auto side=new QVBoxLayout;
    layout->addLayout(side);
    auto profile=new QHBoxLayout;
    auto avatar=new lake::IconLabel(dashboard::face(),60);
    avatar->setObjectName("profilePhoto");
    profile->addWidget(avatar);
    auto user=qEnvironmentVariable("USER").toHtmlEscaped();
    profile->addWidget(new QLabel("<b>"+user+"</b>"),1);
    side->addLayout(profile);
    side->addSpacing(4);
    auto search=new QLineEdit;
    search->setPlaceholderText("Find a setting");
    search->setClearButtonEnabled(true);
    side->addWidget(search);
    auto nav=new QListWidget;
    nav->setFixedWidth(272);
    nav->setStyleSheet("QListWidget::item {padding:7px 8px}");
    nav->setIconSize({18,18});
    nav->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    side->addWidget(nav,1);
    auto pane=new QVBoxLayout;
    layout->addLayout(pane,1);
    auto title=new QLabel;
    title->setStyleSheet("font-size:28px;font-weight:600;padding:8px 0 15px");
    title->setWordWrap(true);
    auto header=new QHBoxLayout;
    auto previous=new QPushButton("←");
    previous->setAccessibleName("Back");
    previous->setToolTip("Back (Alt+Left)");
    previous->setFixedSize(42,38);
    header->addWidget(previous);
    header->addWidget(title,1);
    pane->addLayout(header);
    auto scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    auto stack=new QStackedWidget;
    stack->addWidget(scroll);
    auto modules=new ModuleView(stack);
    window.details=modules;
    stack->addWidget(modules);
    pane->addWidget(stack);
    QString gpu="Detecting graphics…";
    QString sb="Checking…";
    using Hardware=QPair<QString,QString>;
    QFutureWatcher<Hardware> hardware;
    auto formatRow=[](QString title,QString detail){
        return title.toHtmlEscaped()+"<br><span style='font-size:13px'>"+detail.toHtmlEscaped()+"</span>";
    };
    auto system=QSysInfo::machineHostName()+"  ·  Linux "+QSysInfo::kernelVersion();
    auto channel=sysvoid::read("/etc/sysvoid-os/channel");
    auto pages=settingsPages(system,gpu.trimmed(),sb,channel);
    QHash<QString,int> ids;
    for(int i=0;i<pages.size();++i) {
        const auto &p=pages[i];
        if(ids.contains(p.name)) qFatal("Duplicate settings page");
        ids.insert(p.name,i);
        if(p.parent.isEmpty()){
            if(nav->count()!=i) qFatal("Sidebar entries must precede subpages");
            new QListWidgetItem(lake::icon(p.icon),p.name,nav);
        }
    }
    auto parent=[&](int i){return ids.value(pages[i].parent,-1);};
    for(int i=0;i<pages.size();++i) {
        if(!pages[i].parent.isEmpty() && (parent(i)<0 || parent(i)>=i)) qFatal("Invalid settings parent");
        for(const auto &r:pages[i].rows)
            if(r.action.startsWith('@') && !ids.contains(r.action.mid(1))) qFatal("Unknown settings link");
    }
    if (app.arguments().contains("--test-icons")) {
        QMap<QString,QString> names;
        auto check=[&](QString id, QString label) {
            if (id.isEmpty() || (names.contains(id) && names[id]!=label))
                qFatal("Missing or reused Settings icon for %s",qPrintable(label));
            names[id]=label;
        };
        for (const auto &page:pages) {
            if(page.parent.isEmpty()) check(page.icon,"section:"+page.name);
            for (const auto &row:page.rows) check(row.icon,"row:"+row.title+":"+row.action);
        }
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
    int currentPage=0;
    std::function<void()> render;
    QList<int> history;
    auto leave=[&]{
        if(!modules->active()) return true;
        if(!modules->canLeave())return false;
        stack->setCurrentWidget(scroll);
        modules->clear();
        return true;
    };
    auto open=[&](int i,bool remember=true){
        if(!leave()) {
            int top=currentPage;
            while(parent(top)>=0)top=parent(top);
            QSignalBlocker block(nav);
            nav->setCurrentRow(top);
            return;
        }
        if(remember && i!=currentPage) history.append(currentPage);
        currentPage=i;
        while(parent(i)>=0) i=parent(i);
        QSignalBlocker blockNav(nav);
        nav->setCurrentRow(i);
        if(!search->text().isEmpty()){search->clear();return;}
        render();
    };
    auto back=[&]{
        if(modules->active()){if(leave())render();}
        else if(!search->text().isEmpty()) search->clear();
        else if(!history.isEmpty()) open(history.takeLast(),false);
        else if(parent(currentPage)>=0) open(parent(currentPage),false);
    };
    QObject::connect(previous,&QPushButton::clicked,&window,back);
    QObject::connect(new QShortcut(QKeySequence("Alt+Left"),&window),&QShortcut::activated,&window,back);
    QObject::connect(title,&QLabel::linkActivated,&window,[&](QString link){if(leave()){history.clear();open(link.toInt(),false);}});
    auto showModule=[&](QString id,QString name){
        if(!leave())return;
        QString detail,icon;
        for(auto &p:pages)for(auto &r:p.rows){
            if(r.title==name && r.action.section(' ',-1)==id){detail=r.detail;icon=r.icon;}
        }
        if(!modules->enter(id,detail,icon)){
            QMessageBox::warning(&window,"Settings","Could not load "+name+".");
            return;
        }
        QString parentTitle=title->text();
        if(parentTitle.isEmpty())parentTitle=pages[currentPage].name.toHtmlEscaped();
        title->setText(name==pages[currentPage].name && search->text().isEmpty()
                       ? parentTitle : parentTitle+"  ›  "+name.toHtmlEscaped());
        previous->show();
        stack->setCurrentWidget(modules);
    };
    auto act=[&](QString a){
        auto info=[&](QString msg){QMessageBox::information(&window,"sysVoid OS",msg);};
        if(a.startsWith('@')) open(ids.value(a.mid(1)));
        else if(a.startsWith("kcm_") || a.startsWith("kcmshell6 kcm_")){
            QString name;
            for(auto &p:pages)for(auto &r:p.rows)
                if(r.action==a && (name.isEmpty() || p.name==pages[currentPage].name))name=r.title;
            showModule(a.section(' ',-1),name.isEmpty()?ModuleView::metadata(a.section(' ',-1)).name():name);
        }
        else if(a=="panel" || a=="top" || a=="widgets") {
            if(a=="top") info("In desktop edit mode, choose Add Panel and drag the new panel to the top edge.");
            QDBusInterface shell("org.kde.plasmashell","/PlasmaShell","org.kde.PlasmaShell");
            shell.setTimeout(1800);
            if(!shell.isValid() || !shell.setProperty("editMode",true))
                info("Right-click the desktop and choose Enter Edit Mode to configure panels and widgets.");
            else if(a=="widgets" && shell.call("toggleWidgetExplorer").type()==QDBusMessage::ErrorMessage)
                info("Choose Add Widgets in the desktop toolbar.");
            else window.showMinimized();
        }
        else if(a=="flight") {
            QMessageBox d(&window);
            d.setWindowTitle("Flight mode");
            d.setText("Wi-Fi and mobile broadband");
            d.setInformativeText("Turning off network radios disconnects wireless networks. Bluetooth is controlled separately in Bluetooth and devices.");
            auto off=d.addButton("Turn off",QMessageBox::ActionRole);
            auto on=d.addButton("Turn on",QMessageBox::ActionRole);
            d.addButton(QMessageBox::Cancel);
            d.exec();
            if(d.clickedButton()!=on && d.clickedButton()!=off)return;
            QProcess radio;
            radio.start("/usr/bin/nmcli",{"radio","all",d.clickedButton()==off?"off":"on"});
            if(!radio.waitForFinished(3500) || radio.exitCode() || radio.exitStatus()!=QProcess::NormalExit)
                info("NetworkManager could not change the radio state. Check your hardware switch and permissions.");
            else render();
        }
        else if(a=="boot") {
            auto dialog=new QDialog(&window);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->setWindowTitle("Startup disk");
            auto layout=new QVBoxLayout(dialog);
            auto text=new QPlainTextEdit;
            text->setReadOnly(true);
            layout->addWidget(text);
            text->setPlainText(sysvoid::probe("/usr/bin/efibootmgr",{}));
            dialog->resize(680,430);
            dialog->show();
        }
        else if (a=="repo") QDesktopServices::openUrl(QUrl("https://github.com/MrPJRuiz/sysvoid-os/tree/"+channel));
        else {
            auto args=a.split(' ');
            auto cmd=args.takeFirst();
            if (!QProcess::startDetached(cmd,args)) info("Unable to launch "+cmd);
        }
    };
    render=[&]{
        auto query=search->text().trimmed();
        int index=currentPage;
        QString heading=pages[index].name.toHtmlEscaped();
        for(int i=parent(index);i>=0;i=parent(i))
            heading=QString("<a style='text-decoration:none;color:%1' href='%2'>%3</a>  ›  ")
                .arg(lake::dark()?"#98d8e6":"#26667a").arg(i).arg(pages[i].name.toHtmlEscaped())+heading;
        previous->setVisible(!history.isEmpty() || parent(index)>=0 || !query.isEmpty());
        title->setText(query.isEmpty()?heading:"Search results");
        auto content=new QWidget;
        content->setObjectName("content");
        auto rows=new QVBoxLayout(content);
        rows->setContentsMargins(0,0,6,0);
        rows->setSpacing(1);
        const auto page=pages[index].name;
        QVBoxLayout *left=nullptr,*right=nullptr;
        if(query.isEmpty()) {
            dashboard::intro(page,rows,act);
            details::populate(page,rows,act);
            if(page=="Gaming Center" || page=="Steam and games") addGamingControls(rows,page=="Steam and games");
            if(page=="Accessibility") {
                auto columns=new QGridLayout;
                rows->addLayout(columns);
                left=dashboard::panel(columns,0,0);
                right=dashboard::panel(columns,0,1);
                left->addWidget(new QLabel("<b>Seeing</b>"));
                right->addWidget(new QLabel("<b>Hearing</b>"));
                panels::Config effects{"kwinrc","Plugins"};
                auto shake=panels::toggle(left,"Shake to find the pointer",effects.get("shakecursorEnabled",true),
                    "Move the mouse quickly to enlarge the pointer.");
                QObject::connect(shake,&QCheckBox::clicked,shake,[=](bool on){
                    if(effects.put("shakecursorEnabled",on,shake))panels::reloadKwin();
                    else shake->setChecked(!on);
                });
                panels::Config{"kaccessrc","Bell"}.option(right,"Flash the screen for alert sounds","VisibleBell",false);
            }
        }
        if (query.isEmpty() && pages[index].name=="Hardware Center") inventory::show(rows);
        QSet<QString> seen;
        for (int i=0;i<pages.size();i++){
            if (query.isEmpty() && i!=index) continue;
            for (auto &r:pages[i].rows){
                QString keywords=pages[i].name+" "+r.title+" "+r.detail;
                if (r.action=="@Gaming Center") keywords+=" GameBoost profiles graphics refresh HDR GPU devices audio mouse cooling benchmark FPS launch options Gaming Setup Steam and games 32-bit libraries GE-Proton Steam Linux Runtime 4 Proton Easy Anti-Cheat MangoHud Steam library";
                if (seen.contains(r.icon) || !keywords.contains(query,Qt::CaseInsensitive)) continue;
                seen.insert(r.icon);
                QVBoxLayout *section=rows;
                if(query.isEmpty()) {
                    if(page=="Home" || (page=="Privacy and security" && QStringList{"pref-protect","pref-wall","pref-ssh"}.contains(r.icon))
                        || (page=="Updates" && r.icon=="pref-upgrade")) continue;
                    if(left) section=QStringList{"pref-text","pref-pointer","pref-assist","pref-contrast"}.contains(r.icon)?left:right;
                    auto heading=[&](QString label){section->addSpacing(13);section->addWidget(new QLabel("<b>"+label+"</b>"));};
                    if(r.icon=="pref-osk"){
                        heading("Keyboard and touch");
                        panels::Config keyboard{"kaccessrc","Keyboard"};
                        keyboard.option(section,"Sticky keys","StickyKeys",false);
                        keyboard.option(section,"Sound when a modifier key is pressed","StickyKeysBeep",false);
                        keyboard.option(section,"Bounce keys","BounceKeys",false);
                        keyboard.option(section,"Slow keys","SlowKeys",false);
                        keyboard.duration(section,"Slow key delay","SlowKeysDelay",500,1000,{100,250,500,750,1000});
                        keyboard.duration(section,"Ignore repeated keys for","BounceKeysDelay",500,1000,{100,250,500,750,1000});
                        keyboard.option(section,"Sound for rejected repeats","BounceKeysRejectBeep",false);
                        keyboard.option(section,"Sound when a slow key is accepted","SlowKeysAcceptBeep",false);
                    }
                    if(page=="Privacy and security" && r.icon=="pref-perm")heading("App permissions");
                    if(page=="Privacy and security" && r.icon=="pref-search")heading("Search and history");
                    if(page=="Updates" && r.icon=="pref-changes")heading("Recently installed");
                    if(page=="Apps" && r.icon=="store")heading("Get more apps");
                }
                if (r.action=="kcm_kwin_effects") {
                    auto effects=new QHBoxLayout;
                    effects->addWidget(performance::toggle("startupSound","Play a sound at sign-in",false));
                    auto reduced=new QCheckBox("Reduce motion");
                    reduced->setChecked(sysvoid::probe("/usr/bin/kreadconfig6",{"--file","kdeglobals","--group","KDE","--key","AnimationDurationFactor","--default","1"}).toDouble()==0);
                    QObject::connect(reduced,&QCheckBox::toggled,reduced,[](bool on){
                        QProcess::execute("kwriteconfig6",{"--file","kdeglobals","--group","KDE","--key","AnimationDurationFactor","--notify",on?"0":"0.5"});
                    });
                    effects->addWidget(reduced);
                    dashboard::link(effects,"System sounds","pref-sound","kcm_soundtheme",act);
                    rows->addLayout(effects);
                }
                auto button=new QPushButton;
                if(query.isEmpty()) button->setStyleSheet("QPushButton {border:none;border-radius:3px;padding:0} QPushButton:focus{border:2px solid "+lake::accent()+"}");
                button->setAccessibleName(r.title);
                button->setMinimumHeight(62);
                auto line=new QHBoxLayout(button);
                line->setContentsMargins(18,8,21,8);
                line->setSpacing(15);
                auto image=new lake::IconLabel(lake::icon(r.icon),22);
                line->addWidget(image);
                auto desc=new QLabel(formatRow(r.title,r.detail));
                if(r.action=="@Graphics driver" || r.action=="@Secure Boot") desc->setObjectName(r.icon);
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
                for (auto l:{static_cast<QLabel *>(image),desc,arrow}) l->setAttribute(Qt::WA_TransparentForMouseEvents);
                section->addWidget(button);
                QObject::connect(button,&QPushButton::clicked,[&,a=r.action,label=r.title]{
                    if(a.startsWith("kcm_") || a.startsWith("kcmshell6 kcm_"))showModule(a.section(' ',-1),label);
                    else act(a);
                });
            }
        }
        if(left){left->addStretch();right->addStretch();}
        if (!query.isEmpty() && seen.isEmpty()) rows->addWidget(new QLabel("No matching settings"));
        rows->addStretch();
        if(auto old=scroll->takeWidget()) old->deleteLater();
        scroll->setWidget(content);
        scroll->verticalScrollBar()->setValue(0);
    };
    QObject::connect(nav,&QListWidget::currentRowChanged,&window,[&](int i){if(i>=0)open(i);});
    QObject::connect(nav,&QListWidget::itemClicked,&window,[&]{
        if(modules->active() || !search->text().isEmpty() || currentPage!=nav->currentRow()) open(nav->currentRow());
    });
    QObject::connect(search,&QLineEdit::textChanged,&window,[&,last=QString()](QString text) mutable {
        if(!leave()){QSignalBlocker block(search);search->setText(last);return;}
        last=text;
        render();
    });
    if (app.arguments().contains("--test-pages")) {
        for(int i=0;i<pages.size();++i) {
            open(i,false);
            QCoreApplication::processEvents();
            if(!scroll->widget() || !title->text().contains(pages[i].name))return 4;
            for(auto &r:pages[i].rows) {
                if(!r.action.startsWith('@'))continue;
                act(r.action);
                if(currentPage!=ids.value(r.action.mid(1)))return 5;
                back();
                if(currentPage!=i)return 6;
            }
            QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        }
        search->setText("screen saver");
        if(!title->text().contains("Search results"))return 7;
        qInfo()<<nav->count()<<"sections,"<<pages.size()<<"pages checked";
        return 0;
    }
    int initial=app.arguments().contains("--hardware")?ids.value("Hardware Center"):
        app.arguments().contains("--gaming")?ids.value("Steam and games"):0;
    open(initial,false);
    QString current=lake::name();
    int mode=lake::choice();
    changes::appearance(&window,[&]{
        if (current==lake::name() && mode==lake::choice()) return;
        mode=lake::choice();
        current=lake::name();
        lake::style(window);
        window.setWindowIcon(lake::icon("settings"));
        for (int i=0; i<nav->count(); ++i) nav->item(i)->setIcon(lake::icon(pages[i].icon));
        avatar->setIcon(dashboard::face());
        if(modules->active())modules->appearance();
        else render();
    });
    QObject::connect(&hardware,&QFutureWatcher<Hardware>::finished,&window,[&]{
        const auto result=hardware.result();
        gpu=result.first;
        sb=result.second;
        for(auto &page:pages) for(auto &row:page.rows){
            if(row.action=="@Graphics driver") row.detail=gpu;
            else if(row.action=="@Secure Boot") row.detail="Firmware status: "+sb+"  ·  View machine owner key status";
            else continue;
            if(auto label=scroll->widget()->findChild<QLabel *>(row.icon))
                label->setText(formatRow(row.title,row.detail));
        }
    });
    if(window.screen()->availableGeometry().width()<1220 || window.screen()->availableGeometry().height()<790)
        window.showMaximized();
    else window.show();
    QTimer::singleShot(0,&window,[&]{
        hardware.setFuture(QtConcurrent::run([]{
            QStringList names;
            for(const auto &card:sysvoid::adapters()) names << card.name+"  ·  "+card.driver;
            return Hardware{names.isEmpty()?QString("Check graphics adapters"):names.join("  ·  "),sysvoid::secureBoot()};
        }));
    });
    if(app.arguments().contains("--probe-module")) {
        auto id=app.arguments().last();
        if(!ModuleView::metadata(id).isValid())return 9;
        showModule(id,id);
        if(!modules->active())return 10;
        QTimer::singleShot(950,&app,[&]{modules->clear();QTimer::singleShot(100,&app,&QCoreApplication::quit);});
    }
    return app.exec();
}
