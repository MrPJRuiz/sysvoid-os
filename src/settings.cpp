#include "changes.h"
#include "performance.h"
#include "gaming.h"
#include "theme.h"
#include "hardware.h"

#include "inventory.h"
#include "settings_pages.h"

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
    auto avatar=new lake::IconLabel(lake::icon("start"),48);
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
    pane->addWidget(scroll);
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
    int currentPage=0;
    std::function<void()> render;
    QList<int> history;
    auto open=[&](int i,bool remember=true){
        if(remember && i!=currentPage) history.append(currentPage);
        currentPage=i;
        while(parent(i)>=0) i=parent(i);
        QSignalBlocker blockNav(nav);
        nav->setCurrentRow(i);
        if(!search->text().isEmpty()){search->clear();return;}
        render();
    };
    auto back=[&]{
        if(!search->text().isEmpty()) search->clear();
        else if(!history.isEmpty()) open(history.takeLast(),false);
        else if(parent(currentPage)>=0) open(parent(currentPage),false);
    };
    QObject::connect(previous,&QPushButton::clicked,&window,back);
    QObject::connect(new QShortcut(QKeySequence("Alt+Left"),&window),&QShortcut::activated,&window,back);
    QObject::connect(title,&QLabel::linkActivated,&window,[&](QString link){history.clear();open(link.toInt(),false);});
    auto act=[&](QString a){
        auto info=[&](QString msg){QMessageBox::information(&window,"sysVoid OS",msg);};
        if(a.startsWith('@')) open(ids.value(a.mid(1)));
        else if(a=="performance") performance::hub(&window,4);
        else if(a=="panel") info("Right-click the taskbar and choose Enter Edit Mode to change its position, size or visibility. Right-click a running app to pin it.");
        else if(a=="top") info("Right-click the desktop and enter Edit Mode. Choose Add Panel, then drag the new panel to the top of your screen.");
        else if(a=="widgets") info("Right-click a blank area of the desktop, enter Edit Mode and choose Add Widgets. Drag a widget onto the desktop or a panel.");
        else if(a=="flight") info("Open Networks in the system tray and select Airplane Mode. Check the Bluetooth icon if you also want to disconnect wireless accessories.");
        else if(a=="log" || a=="updates" || a=="boot") {
            QDialog dialog(&window);
            auto layout=new QVBoxLayout(&dialog);
            auto text=new QPlainTextEdit;
            text->setReadOnly(true);
            layout->addWidget(text);
            QString report;
            if(a=="log"){
                dialog.setWindowTitle("History  ·  Current boot");
                report=sysvoid::probe("/usr/bin/journalctl",{"-b","-p","warning","-n","100","--no-pager"});
            }else if(a=="boot"){
                dialog.setWindowTitle("Startup disk");
                layout->insertWidget(0,new QLabel("Use your PC’s firmware boot menu to select a different startup disk."));
                report=sysvoid::probe("/usr/bin/efibootmgr",{});
            }else{
                dialog.setWindowTitle("Update history");
                report=sysvoid::read("/var/log/apt/history.log").right(16000);
                auto flatpak=sysvoid::probe("/usr/bin/flatpak",{"history"}).left(16000);
                if(!flatpak.isEmpty()) report+="\n\nFlatpak\n"+flatpak;
            }
            text->setPlainText(report.trimmed().isEmpty()?"No information available for this account.":report);
            dialog.resize(740,440);
            dialog.exec();
        }
        else if (a=="graphics") performance::hub(&window);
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
        rows->setSpacing(7);
        if (query.isEmpty() && pages[index].name=="Hardware Center") inventory::show(rows);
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
                        QProcess::execute("kwriteconfig6",{"--file","kdeglobals","--group","KDE","--key","AnimationDurationFactor","--notify",on?"0":"0.5"});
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
                auto image=new lake::IconLabel(lake::icon(r.icon),32);
                line->addWidget(image);
                auto desc=new QLabel(formatRow(r.title,r.detail));
                if(r.action=="graphics" || r.action=="secure") desc->setObjectName(r.icon);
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
                rows->addWidget(button);
                QObject::connect(button,&QPushButton::clicked,[&,a=r.action]{act(a);});
            }
        }
        if (seen.isEmpty()) rows->addWidget(new QLabel("No matching settings"));
        rows->addStretch();
        if(auto old=scroll->takeWidget()) old->deleteLater();
        scroll->setWidget(content);
        scroll->verticalScrollBar()->setValue(0);
    };
    QObject::connect(nav,&QListWidget::currentRowChanged,&window,[&](int i){if(i>=0)open(i);});
    QObject::connect(nav,&QListWidget::itemClicked,&window,[&]{
        if(!search->text().isEmpty() || currentPage!=nav->currentRow()) open(nav->currentRow());
    });
    QObject::connect(search,&QLineEdit::textChanged,&window,render);
    int initial=app.arguments().contains("--hardware")?ids.value("Hardware Center"):
        app.arguments().contains("--gaming")?ids.value("Gaming"):0;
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
        avatar->setIcon(lake::icon("start"));
        render();
    });
    QObject::connect(&hardware,&QFutureWatcher<Hardware>::finished,&window,[&]{
        const auto result=hardware.result();
        gpu=result.first;
        sb=result.second;
        for(auto &page:pages) for(auto &row:page.rows){
            if(row.action=="graphics") row.detail=gpu;
            else if(row.action=="secure") row.detail="Firmware status: "+sb+"  ·  View machine owner key status";
            else continue;
            if(auto label=scroll->widget()->findChild<QLabel *>(row.icon))
                label->setText(formatRow(row.title,row.detail));
        }
    });
    window.showMaximized();
    QTimer::singleShot(0,&window,[&]{
        hardware.setFuture(QtConcurrent::run([]{
            QStringList names;
            for(const auto &card:sysvoid::adapters()) names << card.name+"  ·  "+card.driver;
            return Hardware{names.isEmpty()?QString("Check graphics adapters"):names.join("  ·  "),sysvoid::secureBoot()};
        }));
    });
    return app.exec();
}
