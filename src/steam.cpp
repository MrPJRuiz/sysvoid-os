#include "gaming.h"
#include "changes.h"
#include <QtCore>
#include <unistd.h>

namespace {
struct Invalid {};
// Keep offsets into the original bytes. Steam owns every field except our prefix.
struct Field {
    QByteArray key,value;
    int start=0,end=0;
    bool object=false;
    QList<Field> children;

    const Field *find(QByteArray name) const {
        const Field *found=nullptr;
        for (auto &f:children) if (f.key.compare(name,Qt::CaseInsensitive)==0) {
            if (found) throw Invalid{};
            found=&f;
        }
        return found;
    }
    QByteArray get(QByteArray name) const {
        auto f=find(name);
        return f?f->value:QByteArray();
    }
};

struct Parser {
    const QByteArray &data;
    int i=0;
    void skip() {
        while (i<data.size()) {
            if (QByteArray(" \r\n\t").contains(data[i])) ++i;
            else if (data[i]=='/' && i+1<data.size() && data[i+1]=='/') {
                while (i<data.size() && data[i]!='\n') ++i;
            } else break;
        }
    }
    QByteArray quoted() {
        if (i>=data.size() || data[i++]!='"') throw Invalid{};
        int from=i;
        while (i<data.size()) {
            if (data[i]=='"') {
                auto result=data.mid(from,i-from);
                ++i;
                return result;
            }
            if (data[i]=='\\') ++i;
            ++i;
        }
        throw Invalid{};
    }
    Field parse(int depth=0) {
        if (depth>64) throw Invalid{};
        if (!depth && data.startsWith("\xef\xbb\xbf")) i=3;
        Field parent;
        parent.object=true;
        for (;;) {
            skip();
            if (i>=data.size()) {
                if (depth) throw Invalid{};
                return parent;
            }
            if (depth && data[i]=='}') {
                parent.end=i++;
                return parent;
            }
            auto name=quoted();
            skip();
            if (i>=data.size()) throw Invalid{};
            Field child;
            if (data[i]=='{') {
                ++i;
                child=parse(depth+1);
            } else {
                child.start=i+1;
                child.value=quoted();
                child.end=i-1;
            }
            child.key=name;
            parent.children.append(std::move(child));
        }
    }
};

QByteArray readFile(QString path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size()>64*1024*1024) throw Invalid{};
    auto bytes=f.readAll();
    if (f.error()!=QFile::NoError || bytes.contains('\0')) throw Invalid{};
    return bytes;
}

bool running() {
    // Recheck a known Steam process cheaply. Never infer that Steam has
    // exited from a stale PID alone, especially before a config write.
    static QString lastPid;
    auto steam=[](const QString &pid){
        QFile comm("/proc/"+pid+"/comm");
        return QFileInfo(comm).ownerId()==getuid() && comm.open(QIODevice::ReadOnly)
            && comm.readLine().trimmed()=="steam";
    };
    if (!lastPid.isEmpty() && steam(lastPid)) return true;
    lastPid.clear();
    QDir proc("/proc");
    for (const auto &pid:proc.entryList({"[0-9]*"},QDir::Dirs,QDir::Unsorted)) {
        if (steam(pid)) { lastPid=pid; return true; }
    }
    return false;
}

QString account(QString root) {
    auto content=readFile(root+"/config/loginusers.vdf");
    auto tree=Parser{content}.parse();
    auto users=tree.find("users");
    if (!users) throw Invalid{};
    QString result;
    for (auto &user:users->children) {
        if (user.get("MostRecent")!="1" && users->children.size()!=1) continue;
        bool ok=false;
        auto id=user.key.toULongLong(&ok);
        if (!ok || (id>>32)!=0x01100001 || !result.isEmpty()) throw Invalid{};
        result=QString::number(quint32(id));
    }
    if (result.isEmpty()) throw Invalid{};
    return result;
}

QSet<QByteArray> installed(QString root) {
    QSet<QString> folders{root};
    auto file=root+"/steamapps/libraryfolders.vdf";
    if (QFileInfo::exists(file)) {
        auto bytes=readFile(file);
        auto tree=Parser{bytes}.parse();
        if (auto libs=tree.find("libraryfolders")) for (auto &lib:libs->children) {
            QString path=QString::fromUtf8(lib.get("path")).replace("\\\\","\\");
            if (path.startsWith('/')) folders.insert(path);
        }
    }
    QSet<QByteArray> ids;
    for (auto folder:folders) {
        QDir dir(folder+"/steamapps");
        for (auto file:dir.entryList({"appmanifest_*.acf"},QDir::Files|QDir::NoSymLinks)) {
            try {
                auto data=readFile(dir.filePath(file));
                auto tree=Parser{data}.parse();
                auto app=tree.find("AppState");
                if (!app) continue;
                auto id=app->get("appid");
                auto name=app->get("name").toLower();
                if (!id.toUInt() || file!="appmanifest_"+QString::fromLatin1(id)+".acf"
                    || name.isEmpty() || name.startsWith("proton ") || name.startsWith("steam linux runtime")
                    || name.startsWith("steamworks common") || name=="steamworks sdk redist"
                    || name=="steamvr" || name=="steam controller configs") continue;
                ids.insert(id);
            } catch (Invalid &) { continue; }
        }
    }
    return ids;
}

struct Result { int applied=0, skipped=0; };
const QByteArray marker="/usr/bin/env SYSVOID_GAME=";
const QByteArray legacy="/usr/games/gamemoderun ";
const QByteArray mode="/usr/bin/sysvoid-boost ";
const QByteArray hud="/usr/bin/mangohud ";
QByteArray options(QByteArray old, QByteArray tools, Result &counts) {
    // 'a' includes a generated placeholder. 'c' keeps the user's command intact.
    bool owned=false;
    for (auto previous:{mode,hud,mode+hud,legacy,legacy+hud}) {
        auto generated=marker+"a "+previous+"%command%";
        auto custom=marker+"c "+previous;
        if (old==generated || old.startsWith(generated+" ")) {
            old=old.mid(generated.size()+1);
            owned=true;
            break;
        }
        if (old.contains(custom+"%command%")) {
            old.replace(custom+"%command%","%command%");
            owned=true;
            break;
        }
    }
    if (tools.isEmpty()) {
        if (owned) ++counts.applied;
        return old;
    }
    auto lower=old.toLower();
    if (lower.contains("sysvoid-boost") || lower.contains("gamemoderun") || lower.contains("mangohud") || lower.contains("sysvoid_game=")
        || old.count("%command%")>1 || old.contains('\n') || old.contains('\r')) throw Invalid{};
    for (auto c:QByteArray(";&|`$<>")) if (old.contains(c)) throw Invalid{};
    auto at=old.indexOf("%command%");
    if (at>=0) {
        // Only plain environment assignments may precede the game command.
        static const QRegularExpression safe(R"(^(?:[A-Za-z_][A-Za-z_0-9]*=[a-zA-Z0-9_./,:+-]*[ \t]+)*$)");
        if (!safe.match(QString::fromUtf8(old.left(at))).hasMatch()) throw Invalid{};
        old.insert(at,marker+"c "+tools);
    } else {
        old=marker+"a "+tools+"%command%"+(old.isEmpty()?QByteArray():" "+old);
    }
    ++counts.applied;
    return old;
}

QByteArray update(const QByteArray &bytes,QSet<QByteArray> ids,QByteArray tools,Result &counts) {
    auto tree=Parser{bytes}.parse();
    const Field *apps=&tree;
    for (auto key:{"UserLocalConfigStore","Software","Valve","Steam","apps"}) {
        apps=apps->find(key);
        if (!apps || !apps->object) throw Invalid{};
    }
    QMap<int,QPair<int,QByteArray>> edits;
    QSet<QByteArray> seen;
    QByteArray extra;
    for (auto &app:apps->children) {
        if (!app.key.toUInt()) continue;
        if (seen.contains(app.key) || !app.object) throw Invalid{};
        seen.insert(app.key);
        auto field=app.find("LaunchOptions");
        if (field && field->object) throw Invalid{};
        auto old=field?field->value:QByteArray();
        if (!ids.remove(app.key) && !old.contains(marker)) continue;
        QByteArray value;
        try { value=options(old,tools,counts); }
        catch (Invalid &) { ++counts.skipped; continue; }
        if (old==value) continue;
        if (field) edits[field->start]={int(old.size()),value};
        else edits[app.end]={0,"\n\t\t\t\t\t\t\"LaunchOptions\"\t\t\""+value+"\"\n\t\t\t\t\t"};
    }
    if (!tools.isEmpty()) for (auto id:ids) {
        auto value=options({},tools,counts);
        extra+="\n\t\t\t\t\t\""+id+"\"\n\t\t\t\t\t{\n\t\t\t\t\t\t\"LaunchOptions\"\t\t\""+value+"\"\n\t\t\t\t\t}\n";
    }
    QByteArray output=bytes;
    if (!extra.isEmpty()) output.insert(apps->end,extra);
    auto it=edits.constEnd();
    while (it!=edits.constBegin()) {
        --it;
        output.replace(it.key(),it.value().first,it.value().second);
    }
    return output;
}

bool writePrivate(QString path,const QByteArray &data) {
    QSaveFile f(path);
    return f.open(QIODevice::WriteOnly) && f.setPermissions(QFile::ReadOwner|QFile::WriteOwner)
        && f.write(data)==data.size() && f.commit();
}

QString steamRoot() {
    for (auto suffix:{"/.steam/root","/.steam/steam","/.steam/debian-installation","/.local/share/Steam"}) {
        auto root=QDir::homePath()+suffix;
        if(QFileInfo::exists(root+"/config/loginusers.vdf"))return root;
    }
    return {};
}

struct Recovery {
    QByteArray data;
    QStringList changes;
};

// Keep Steam's ordering, whitespace and all unrelated account fields. Only
// undo managed entries. A user's subsequent manual edit wins over our backup.
Recovery recover(const QByteArray &current,const QByteArray &saved) {
    auto apps=[](const QByteArray &raw) {
        auto tree=Parser{raw}.parse();
        const Field *p=&tree;
        for(auto key:{"UserLocalConfigStore","Software","Valve","Steam","apps"}) {
            p=p->find(key);
            if(!p||!p->object)throw Invalid{};
        }
        QMap<QByteArray,Field> result;
        for(auto &app:p->children) {
            if(!app.key.toUInt())continue;
            if(!app.object || result.contains(app.key))throw Invalid{};
            auto field=app.find("LaunchOptions");
            if(field && field->object)throw Invalid{};
            result.insert(app.key,field?*field:Field{});
        }
        return result;
    };
    const auto before=apps(saved),now=apps(current);
    Recovery out{current,{}};
    QMap<int,QPair<int,QByteArray>> edits;
    for(auto it=now.cbegin();it!=now.cend();++it) {
        const auto &field=it.value();
        const auto prior=before.value(it.key()).value;
        if(!field.value.contains(marker)||field.value==prior)continue;
        Result counts;
        if(options(field.value,{},counts)!=options(prior,{},counts))continue;
        edits.insert(field.start,{int(field.value.size()),prior});
        out.changes << "App "+QString::fromLatin1(it.key())+"\n  Current   "+QString::fromUtf8(field.value)
            +"\n  Restore   "+(prior.isEmpty()?QString("Default"):QString::fromUtf8(prior));
    }
    for(auto it=edits.cend();it!=edits.cbegin();) {
        --it;
        out.data.replace(it.key(),it->first,it->second);
    }
    Parser{out.data}.parse();
    return out;
}

int review(QSettings &prefs,QString approved) {
    QTextStream text(stdout);
    QLockFile lock(prefs.fileName()+".sync-lock");
    if(!lock.tryLock()||running()){text<<"Exit Steam fully and try again.";return 1;}
    try {
        const auto root=steamRoot();
        if(root.isEmpty())throw Invalid{};
        const auto id=account(root),path=root+"/userdata/"+id+"/config/localconfig.vdf";
        const auto backup=path+".sysvoid-backup";
        for(auto name:{path,backup}) {
            QFileInfo info(name);
            if(!info.isFile()||info.isSymLink()||info.ownerId()!=getuid())throw Invalid{};
        }
        auto current=readFile(path),saved=readFile(backup);
        auto result=recover(current,saved);
        if(result.changes.isEmpty()){text<<"No managed launch options to restore for account "<<id<<".";return 1;}
        auto tag=QString::fromLatin1(QCryptographicHash::hash(id.toLatin1()+'\0'+current+'\0'+saved,QCryptographicHash::Sha256).toHex());
        if(approved.isEmpty()) {
            text<<tag<<"\nSteam account "<<id<<"\n\n"<<result.changes.join("\n\n");
            return 0;
        }
        if(tag!=approved||running()||account(root)!=id||readFile(path)!=current)throw Invalid{};
        const bool paused=prefs.value("syncPaused",false).toBool();
        prefs.setValue("syncPaused",true);
        prefs.sync();
        if(prefs.status()!=QSettings::NoError||running()||!writePrivate(path,result.data)){
            prefs.setValue("syncPaused",paused);
            throw Invalid{};
        }
        prefs.setValue("status","Previous options restored. Automatic launch changes are paused until you resume.");
        text<<"Restored launch options for "<<result.changes.size()<<" games.";
        return 0;
    } catch(Invalid &) {
        text<<"No usable backup or the Steam configuration changed. Review it again before restoring.";
        return 1;
    }
}

QString syncGames(QString root,bool useMode,bool useHud) {
    QByteArray tools;
    if (useMode) tools+=mode;
    if (useHud) tools+=hud;
    if (!QFileInfo::exists(root+"/config/loginusers.vdf"))
        return "Saved. Sign in to Steam, then exit Steam to apply your choices.";
    try {
        auto path=root+"/userdata/"+account(root)+"/config/localconfig.vdf";
        QFileInfo info(path);
        if (!info.isFile() || info.isSymLink() || info.ownerId()!=getuid()) throw Invalid{};
        auto original=readFile(path);
        Result counts;
        auto changed=update(original,tools.isEmpty()?QSet<QByteArray>{}:installed(root),tools,counts);
        if (changed!=original) {
            Parser{changed}.parse();
            if (running() || !writePrivate(path+".sysvoid-backup",original)
                || readFile(path)!=original || running() || !writePrivate(path,changed))
                return "Could not safely save launch options. Exit Steam and try again.";
        }
        QString msg=tools.isEmpty()?"Automatic launch options are off.":
            counts.applied?QString("Applied to %1 Steam %2.").arg(counts.applied).arg(counts.applied==1?"game":"games"):
            "No matching games yet. New games are updated when Steam exits.";
        if (counts.skipped) msg+=QString(" Kept custom options for %1.").arg(counts.skipped);
        return msg;
    } catch (Invalid &) {
        return "Could not read the last Steam account safely. Sign in, then exit Steam and try again.";
    }
}
}

#ifndef SYSVOID_STEAM_TEST
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QSettings prefs("sysvoid-os","gaming");
    // On first login the settings directory may not exist yet.
    if (!QDir().mkpath(QFileInfo(prefs.fileName()).absolutePath())) return 1;
    if(argc==2 && app.arguments()[1]=="--review")return review(prefs,{});
    if(argc==3 && app.arguments()[1]=="--restore")return review(prefs,app.arguments()[2]);
    QLockFile lock(prefs.fileName()+".steam-watch");
    if (!lock.tryLock()) return 0;
    QString last;
    bool pending=true, hadAccount=false;
    QTimer timer;
    timer.setSingleShot(true);
    QFileSystemWatcher files;
    QTimer changed;
    changed.setSingleShot(true);
    // The client creates/removes steam.pid in ~/.steam on start and exit.
    // The periodic check also covers installations without notifications.
    QObject::connect(&files,&QFileSystemWatcher::directoryChanged,&changed,[&]{changed.start(250);});
    auto tick=[&]{
        timer.start(30000);
        const QString steamDir=QDir::homePath()+"/.steam";
        if(files.directories().isEmpty() && QFileInfo(steamDir).isDir()) files.addPath(steamDir);
        prefs.sync();
        QString revision=prefs.value("revision").toString();
        if (revision!=last) { pending=true; last=revision; }
        const GamingOptions options(prefs);
        if (!pending && !options.mode && !options.hud) return;
        const auto root=steamRoot();
        const bool accountFound=!root.isEmpty();
        if (accountFound && !hadAccount) pending=true;
        hadAccount=accountFound;
        if (!pending && !accountFound) return;
        if(prefs.value("syncPaused",false).toBool())return;
        if (accountFound && running()) {
            timer.start(2500);
            const QString message="Saved. Exit Steam fully to apply changes before the next launch.";
            if (prefs.value("status")!=message) prefs.setValue("status",message);
            pending=true;
            return;
        }
        if (!pending) return;
        QLockFile guard(prefs.fileName()+".sync-lock");
        if(!guard.tryLock()){timer.start(1000);return;}
        prefs.sync();
        if(prefs.value("syncPaused",false).toBool())return;
        auto msg=accountFound?syncGames(root,options.mode,options.hud):QString("Saved. Sign in to Steam, then exit Steam to apply your choices.");
        prefs.sync();
        if (last==prefs.value("revision").toString()) prefs.setValue("status",msg);
        pending=false;
    };
    QObject::connect(&timer,&QTimer::timeout,&app,tick);
    QObject::connect(&changed,&QTimer::timeout,&app,tick);
    changes::observe(&app,prefs.fileName(),[&]{
        prefs.sync();
        if(last!=prefs.value("revision").toString()) tick();
    });
    tick();
    if(!hadAccount && !QFileInfo("/usr/games/steam").isExecutable()) return 0;
    return app.exec();
}
#endif
