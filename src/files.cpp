#include "changes.h"
#include <QtConcurrent>
#include "theme.h"
#include <KDirOperator>
#include <KFileItem>
#include <KIO/PasteJob>
#include <KIO/RestoreJob>
#include <KUrlNavigator>

using Dir=KDirOperator;
using Paths=QStandardPaths;
const QUrl home("sysvoid:/home"), root("file:///"), bin("trash:/");
static QUrl user(){return QUrl::fromLocalFile(QDir::homePath());}
static QString title(QUrl u){
    if(u==home) return "Home";
    if(u==root) return "My Computer";
    if(u==bin) return "Recycle Bin";
    return u.fileName().isEmpty()?u.toDisplayString():u.fileName();
}

class Page : public QWidget {
    QTabWidget *tabs;
    Dir *dir=new Dir(user(),this);
    KUrlNavigator *address=new KUrlNavigator(this);
    QLineEdit *search=new QLineEdit;
    QListWidget *rail=new QListWidget;
    QTreeWidget *recent=new QTreeWidget;
    QWidget *landing=new QWidget;
    QStackedWidget *body=new QStackedWidget;
    QLabel *count=new QLabel;
    QLabel *details=new QLabel;
    QToolButton *back,*forward,*up,*restore;
    QList<QToolButton*> tools;
    QList<QUrl> history;
    int at=-1;
    bool syncing=false, gallery=false;
    QUrl current() const {return history.value(at,home);}

    void openFile(QUrl u){
        const auto path=u.toLocalFile();
        if(u.isLocalFile() && path.endsWith(".AppImage",Qt::CaseInsensitive)) {
            if(!QProcess::startDetached("/usr/bin/sysvoid-appimage",{path})) return;
        } else if(u.isLocalFile() && path.endsWith(".deb",Qt::CaseInsensitive)) {
            if(!QProcess::startDetached("/usr/local/bin/plasma-discover",{"--local-filename",path})) return;
        } else if(!QDesktopServices::openUrl(u) || !u.isLocalFile()) return;
        QSettings prefs("sysvoid-os","files");
        if (!prefs.value("remember",true).toBool())return;
        auto paths=prefs.value("recent").toStringList();
        paths.removeAll(u.toLocalFile());
        paths.prepend(u.toLocalFile());
        prefs.setValue("recent",paths.mid(0,30));
    }
    static QString itemCount(int n){return n==1 ? "1 item" : QString("%1 items").arg(n);}
    void filterRecent(){
        int shown=0;
        const auto text=search->text();
        for(int i=0;i<recent->topLevelItemCount();++i){
            auto row=recent->topLevelItem(i);
            const bool match=row->text(0).contains(text,Qt::CaseInsensitive);
            row->setHidden(!match);
            if(match) ++shown;
        }
        count->setText(shown==1 ? "1 recent file" : QString("%1 recent files").arg(shown));
    }
    int recentRequest=0;
    void showRecent(){
        recent->clear();
        const int request=++recentRequest;
        QSettings prefs("sysvoid-os","files");
        const auto paths=prefs.value("remember",true).toBool()?prefs.value("recent").toStringList():QStringList{};
        if(paths.isEmpty()){filterRecent();return;}
        count->setText("Loading recent files…");
        auto watch=new QFutureWatcher<QList<QFileInfo>>(this);
        connect(watch,&QFutureWatcher<QList<QFileInfo>>::finished,this,[this,request,watch]{
            watch->deleteLater();
            if(request!=recentRequest || current()!=home) return;
            QFileIconProvider provider;
            for(const auto &f:watch->result()){
                auto line=new QTreeWidgetItem(recent,{f.fileName(),QLocale().toString(f.lastModified(),QLocale::ShortFormat),
                                                      f.absolutePath(),QLocale().formattedDataSize(f.size())});
                line->setIcon(0,provider.icon(f));
                line->setData(0,Qt::UserRole,QUrl::fromLocalFile(f.filePath()));
            }
            filterRecent();
        });
        watch->setFuture(QtConcurrent::run([paths]{
            QList<QFileInfo> entries;
            for(const auto &path:paths){
                QFileInfo file(path);
                if(file.isFile()) entries.append(file);
            }
            return entries;
        }));
    }
    void go(QUrl u,bool remember=true){
        u=u.adjusted(QUrl::NormalizePathSegments|QUrl::StripTrailingSlash);
        if(syncing || !u.isValid()) return;
        if(u.isLocalFile() && QFileInfo(u.toLocalFile()).isFile()){openFile(u);return;}
        if(remember && at>=0 && current()==u) return;
        QScopedValueRollback<bool> guard(syncing,true);
        if(remember){
            history=history.mid(0,at+1);
            history.append(u);
            ++at;
        }
        if(gallery){
            gallery=false;
            dir->setIconSize(48);
            dir->setInlinePreviewShown(false);
        }
        bool start=u==home;
        tabs->setTabText(tabs->indexOf(this),title(u));
        back->setEnabled(at>0);
        forward->setEnabled(at+1<history.size());
        up->setEnabled(!start && u!=root && u!=bin);
        const bool trash=u.scheme()=="trash";
        restore->setVisible(trash);
        for(auto b:tools) {
            b->setVisible(!trash || b->menu());
            b->setEnabled(!start);
        }
        search->clear();
        search->setPlaceholderText("Search "+title(u));
        address->setLocationUrl(start?user():u);
        body->setCurrentWidget(start?landing:dir);
        details->setText("Select an item to see its details.");
        rail->setCurrentRow(-1);
        for(int i=0;i<rail->count();++i)
            if(i!=1 && rail->item(i)->data(Qt::UserRole).toUrl()==u){rail->setCurrentRow(i);break;}
        if(start) showRecent();
        else{
            count->clear();
            dir->clearFilter();
            if(!dir->url().matches(u,QUrl::StripTrailingSlash)) dir->setUrl(u,true);
            else dir->updateDir();
        }
    }
    void clip(bool cut){
        auto urls=dir->selectedItems().urlList();
        if(urls.empty()) return;
        auto data=new QMimeData;
        data->setUrls(urls);
        data->setData("application/x-kde-cutselection",cut?"1":"0");
        QApplication::clipboard()->setMimeData(data);
    }
    void paste(){
        auto data=QApplication::clipboard()->mimeData();
        if(data && data->hasUrls()) KIO::paste(data,dir->url());
    }
    void choosePlace(QListWidgetItem *item){
        auto url=item->data(Qt::UserRole).toUrl();
        const bool pictures=item->text()=="Gallery";
        if(gallery && !pictures && current()==url) go(url,false);
        else go(url);
        if(pictures){
            gallery=true;
            rail->setCurrentItem(item);
            dir->setViewMode(KFile::Simple);
            dir->setDecorationPosition(QStyleOptionViewItem::Top);
            dir->setIconSize(96);
            dir->setInlinePreviewShown(true);
        }
    }
    void setupHome(){
        auto add=[this](QString name,QString icon,QUrl url){
            auto item=new QListWidgetItem(QIcon::fromTheme(icon),name,rail);
            item->setData(Qt::UserRole,url);
        };
        add("Home","go-home",home);
        add("Gallery","image-x-generic",QUrl::fromLocalFile(Paths::writableLocation(Paths::PicturesLocation)));
        add(title(user()),"user-identity",user());
        auto layout=new QVBoxLayout(landing);
        layout->setContentsMargins(17,14,17,10);
        layout->setSpacing(13);
        auto heading=new QLabel("Quick access");
        heading->setStyleSheet("font-weight:600;font-size:15px");
        layout->addWidget(heading);
        auto cards=new QGridLayout;
        cards->setSpacing(10);
        layout->addLayout(cards);
        struct Place {QString name,icon; Paths::StandardLocation path;};
        int i=0;
        for(const auto &place:QList<Place>{
            {"Desktop","computer",Paths::DesktopLocation},{"Downloads","downloads",Paths::DownloadLocation},
            {"Documents","documents",Paths::DocumentsLocation},{"Pictures","photos",Paths::PicturesLocation},
            {"Music","music",Paths::MusicLocation},{"Videos","videos",Paths::MoviesLocation}}){
            auto url=QUrl::fromLocalFile(Paths::writableLocation(place.path));
            add(place.name,place.path==Paths::DesktopLocation?"user-desktop":"folder-"+place.name.toLower(),url);
            auto card=new QPushButton;
            card->setObjectName("quick");
            card->setAccessibleName(place.name);
            card->setToolTip(url.toLocalFile());
            card->setMinimumHeight(68);
            auto line=new QHBoxLayout(card);
            line->setContentsMargins(12,6,10,6);
            line->setSpacing(11);
            auto icon=new lake::IconLabel(lake::icon(place.icon),40);
            line->addWidget(icon);
            auto caption=new QLabel("<b>"+place.name+"</b><br><small>"+title(user()).toHtmlEscaped()+"</small>");
            caption->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            line->addWidget(caption,1);
            auto pin=new lake::IconLabel(lake::symbol("pin",14),14);
            line->addWidget(pin);
            cards->addWidget(card,i/3,i%3);
            ++i;
            connect(card,&QPushButton::clicked,this,[this,url]{go(url);});
        }
        add("My Computer","computer",root);
        add("Recycle Bin","user-trash",bin);
        auto volumes=new QFutureWatcher<QList<QStorageInfo>>(this);
        connect(volumes,&QFutureWatcher<QList<QStorageInfo>>::finished,this,[volumes,add]{
            volumes->deleteLater();
            for(const auto &disk:volumes->result()){
                auto path=disk.rootPath();
                if(disk.isReady() && (path.startsWith("/media/") || path.startsWith("/run/media/") || path.startsWith("/mnt/")))
                    add(disk.displayName(),"drive-harddisk",QUrl::fromLocalFile(path));
            }
        });
        volumes->setFuture(QtConcurrent::run([]{return QStorageInfo::mountedVolumes();}));
        connect(rail,&QListWidget::itemClicked,this,&Page::choosePlace);
        connect(rail,&QListWidget::itemActivated,this,&Page::choosePlace);
        layout->addWidget(new QLabel("Recent files"));
        recent->setRootIsDecorated(false);
        recent->setHeaderLabels({"Name","Date","File location","Size"});
        recent->header()->setStretchLastSection(false);
        recent->header()->setSectionResizeMode(2,QHeaderView::Stretch);
        recent->setColumnWidth(0,205);
        recent->setColumnWidth(1,160);
        recent->setColumnWidth(3,92);
        layout->addWidget(recent,1);
        changes::observe(this,QSettings("sysvoid-os","files").fileName(),[this]{
            if(current()==home){details->clear();showRecent();}
        });
        connect(recent,&QTreeWidget::itemActivated,this,[this](auto item,int){openFile(item->data(0,Qt::UserRole).toUrl());});
        connect(recent,&QTreeWidget::currentItemChanged,this,[this](auto item,auto){if(item) details->setText(item->data(0,Qt::UserRole).toUrl().toLocalFile());});
    }
    QToolButton *button(QBoxLayout *row,QString icon,QString tip,bool text=false){
        auto b=new QToolButton;
        b->setIcon(QIcon::fromTheme(icon));
        b->setIconSize(QSize(18,18));
        b->setText(tip);
        b->setToolTip(tip);
        b->setAutoRaise(true);
        b->setMinimumHeight(32);
        if(text) b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        row->addWidget(b);
        return b;
    }
    void setupTools(QHBoxLayout *row){
        auto tool=[&](QString icon,QString tip,auto fn,bool text=false){
            auto b=button(row,icon,tip,text);
            tools.append(b);
            connect(b,&QToolButton::clicked,this,fn);
        };
        tool("folder-new","New folder",[this]{dir->action(Dir::NewFolder)->trigger();},true);
        tool("edit-cut","Cut",[this]{clip(true);});
        tool("edit-copy","Copy",[this]{clip(false);});
        tool("edit-paste","Paste",[this]{paste();});
        tool("edit-rename","Rename",[this]{dir->action(Dir::Rename)->trigger();});
        tool("user-trash","Move to Recycle Bin",[this]{dir->action(Dir::Trash)->trigger();});
        restore=button(row,"edit-undo","Restore",true);
        connect(restore,&QToolButton::clicked,this,[this]{
            auto urls=dir->selectedItems().urlList();
            if(!urls.isEmpty()) KIO::restoreFromTrash(urls);
        });
        auto menu=[&](QString icon,QString title,std::initializer_list<Dir::Action> actions){
            auto b=button(row,icon,title,true);
            tools.append(b);
            auto m=new QMenu(b);
            for(auto action:actions) if(auto a=dir->action(action)) m->addAction(a);
            b->setMenu(m);
            b->setPopupMode(QToolButton::InstantPopup);
        };
        menu("view-sort","Sort",{Dir::SortByName,Dir::SortBySize,Dir::SortByDate,Dir::SortByType,Dir::SortAscending,Dir::SortDescending,Dir::SortFoldersFirst});
        menu("view-list-icons","View",{Dir::ViewIconsView,Dir::ViewDetailsView,Dir::ShowHiddenFiles,Dir::ShowPreview});
        row->addStretch();
        auto panel=button(row,"view-sidetree","Details",true);
        panel->setCheckable(true);
        connect(panel,&QToolButton::toggled,details,&QLabel::setVisible);
    }
public:
    Page(QTabWidget *parent,QUrl start):tabs(parent){
        tabs->addTab(this,lake::symbol("folder"),"Home");
        tabs->setCurrentWidget(this);
        auto layout=new QVBoxLayout(this);
        layout->setContentsMargins(10,5,10,6);
        layout->setSpacing(6);
        auto nav=new QHBoxLayout;
        layout->addLayout(nav);
        back=button(nav,"go-previous","Back");
        forward=button(nav,"go-next","Forward");
        up=button(nav,"go-up","Up");
        auto refresh=button(nav,"view-refresh","Refresh");
        back->setShortcut(QKeySequence::Back);
        forward->setShortcut(QKeySequence::Forward);
        refresh->setShortcut(QKeySequence::Refresh);
        connect(back,&QToolButton::clicked,this,[this]{go(history.at(--at),false);});
        connect(forward,&QToolButton::clicked,this,[this]{go(history.at(++at),false);});
        connect(up,&QToolButton::clicked,dir,&Dir::cdUp);
        connect(refresh,&QToolButton::clicked,this,[this]{if(current()==home)showRecent();else dir->rereadDir();});
        address->setPlacesSelectorVisible(false);
        nav->addWidget(address,1);
        connect(address,&KUrlNavigator::urlChanged,this,[this](QUrl url){go(url);});
        search->setClearButtonEnabled(true);
        search->setFixedWidth(234);
        search->addAction(lake::symbol("edit-find"),QLineEdit::LeadingPosition);
        nav->addWidget(search);
        connect(search,&QLineEdit::textChanged,this,[this](QString text){
            if(syncing) return;
            if(current()==home){filterRecent();return;}
            dir->setNameFilter(text.isEmpty()?QString():"*"+text+"*");
            dir->updateDir();
        });
        auto find=new QShortcut(QKeySequence::Find,this);
        auto location=new QShortcut(QKeySequence("Ctrl+L"),this);
        for(auto shortcut:{find,location}) shortcut->setContext(Qt::WidgetWithChildrenShortcut);
        connect(find,&QShortcut::activated,search,[this]{search->setFocus();});
        connect(location,&QShortcut::activated,address,[this]{address->setUrlEditable(true);address->setFocus();});
        dir->setFollowNewDirectories(false);
        dir->setMode(KFile::Files | KFile::Directory | KFile::ExistingOnly);
        dir->setViewMode(KFile::Simple);
        dir->setDecorationPosition(QStyleOptionViewItem::Top);
        dir->setIconSize(48);
        dir->setOnlyDoubleClickSelectsFiles(true);
        dir->showOpenWithActions(true);
        dir->setupMenu(Dir::AllActions);
        auto bar=new QHBoxLayout;
        layout->addLayout(bar);
        setupTools(bar);
        auto content=new QHBoxLayout;
        layout->addLayout(content,1);
        rail->setIconSize(QSize(18,18));
        rail->setFixedWidth(185);
        rail->setObjectName("places");
        rail->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        content->addWidget(rail);
        content->addWidget(body,1);
        body->addWidget(landing);
        body->addWidget(dir);
        details->setFixedWidth(162);
        details->setWordWrap(true);
        details->setTextFormat(Qt::PlainText);
        details->setAlignment(Qt::AlignTop);
        details->hide();
        content->addWidget(details);
        setupHome();
        layout->addWidget(count);
        connect(dir,&Dir::urlEntered,this,[this](QUrl url){go(url);});
        connect(dir,&Dir::fileSelected,this,[this](const KFileItem &item){
            if(item.isDir()) go(item.url()); else if(!item.isNull()) openFile(item.url());
        });
        connect(dir,&Dir::fileHighlighted,this,[this](const KFileItem &item){
            details->setText(item.name()+"\n\n"+item.mimeComment()+"\n"+QLocale().formattedDataSize(item.size()));
        });
        connect(dir,&Dir::finishedLoading,this,[this]{
            if(current()!=home) count->setText(itemCount(dir->numFiles()+dir->numDirs()));
        });
        connect(dir,&Dir::updateInformation,this,[this](int files,int dirs){
            if(current()!=home) count->setText(itemCount(files+dirs));
        });
        connect(dir,&Dir::contextMenuAboutToShow,this,[this](const KFileItem &,QMenu *m){
            for(auto action:m->actions()) if(action->property("sysvoid").toBool()) delete action;
            const auto existing=m->actions();
            m->addSeparator();
            m->addAction("Copy",this,[this]{clip(false);});
            if(current().scheme()=="trash") m->addAction("Restore",this,[this]{KIO::restoreFromTrash(dir->selectedItems().urlList());});
            else {
                m->addAction("Cut",this,[this]{clip(true);});
                m->addAction("Paste",this,[this]{paste();});
            }
            for(auto action:m->actions()) if(!existing.contains(action)) action->setProperty("sysvoid",true);
        });
        for(auto key:{QKeySequence::Copy,QKeySequence::Cut,QKeySequence::Paste}){
            auto sc=new QShortcut(key,dir);
            sc->setContext(Qt::WidgetWithChildrenShortcut);
            connect(sc,&QShortcut::activated,this,[this,key]{if(key==QKeySequence::Paste) paste(); else clip(key==QKeySequence::Cut);});
        }
        go(start);
    }
};

int main(int argc,char **argv){
    QApplication app(argc,argv);
    app.setDesktopFileName("sysvoid-files");
    QTabWidget tabs;
    tabs.setWindowTitle("File Explorer");
    tabs.setWindowIcon(lake::icon("files"));
    tabs.setObjectName("base");
    tabs.setTabsClosable(true);
    tabs.setMovable(true);
    auto plus=new QToolButton;
    plus->setIcon(lake::symbol("list-add"));
    plus->setToolTip("New tab (Ctrl+T)");
    tabs.setCornerWidget(plus);
    QObject::connect(new QShortcut(QKeySequence("Ctrl+T"),&tabs),&QShortcut::activated,plus,&QToolButton::click);
    QObject::connect(plus,&QToolButton::clicked,[&]{new Page(&tabs,home);});
    auto close=[&](int index){
        if(tabs.count()==1) tabs.close();
        else tabs.widget(index)->deleteLater();
    };
    QObject::connect(&tabs,&QTabWidget::tabCloseRequested,close);
    QObject::connect(new QShortcut(QKeySequence::Close,&tabs),&QShortcut::activated,[&]{close(tabs.currentIndex());});
    auto style=[&]{
        lake::style(tabs);
        bool d=lake::dark();
        tabs.setStyleSheet(tabs.styleSheet()+QString(R"(
            QTabWidget::pane {border:0;background:%1}
            QTabBar::tab {padding:8px 12px;min-width:144px;border-radius:8px}
            QTabBar::tab:selected,QToolButton:hover,QToolButton:checked {background:%2}
            QToolButton {border:0;border-radius:7px;padding:3px 6px}
            QToolButton:disabled {color:%5}
            QToolButton::menu-indicator {subcontrol-position:right center}
            QToolButton[popupMode="2"] {padding-right:15px}
            QTreeWidget,QHeaderView::section {background:transparent;border:none}
            QHeaderView::section {padding:8px;border-bottom:1px solid %4}
            QListWidget#places {border-right:1px solid %4;padding-right:6px}
            QListWidget::item {padding:3px 9px}
            QListWidget#places::item:selected {border:2px solid transparent;background:%6}
            QPushButton#quick {background:%2;border:1px solid %4;border-radius:12px;padding:0}
            QPushButton#quick:hover,QPushButton#quick:focus {border:1px solid %3}
        )").arg(d?"#273541":"#eef5fa",d?"#394a5b":"#ffffff",lake::accent(),d?"#516270":"#d2e1ea",d?"#a0b6c9":"#637b88",d?"#3b5368":"#cce8ee"));
    };
    style();
    auto args=app.arguments().mid(1);
    if(args.empty()) new Page(&tabs,home);
    for(auto path:args) new Page(&tabs,QUrl::fromUserInput(path,QDir::currentPath(),QUrl::AssumeLocalFile));
    tabs.resize(1040,660);
    tabs.show();
    bool dark=lake::dark();
    changes::appearance(&tabs,[&]{if(dark!=lake::dark()){dark=!dark;style();}});
    return app.exec();
}
