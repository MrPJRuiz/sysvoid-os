#pragma once
#include <unistd.h>
#include "dashboard.h"
#include "appearance.h"
#include "inventory.h"
#include "performance.h"
#include "profile.h"
#include "panels35.h"
#include <QDBusInterface>

void remotePanel(QWidget &window);

namespace details {
using dashboard::Action;
using dashboard::link;

inline QLabel *note(QVBoxLayout *rows,QString text) {
    auto l=new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setObjectName("card");
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    rows->addWidget(l);
    return l;
}
inline void report(QVBoxLayout *rows,std::function<QString()> collect) {
    auto out=new QPlainTextEdit;
    out->setReadOnly(true);
    out->setPlaceholderText("Checking…");
    out->setMinimumHeight(310);
    rows->addWidget(out,1);
    auto task=new QFutureWatcher<QString>(out);
    QObject::connect(task,&QFutureWatcher<QString>::finished,out,[task,out]{
        out->setPlainText(task->result().isEmpty()?"No entries available for this account.":task->result());
    });
    task->setFuture(QtConcurrent::run(collect));
}
inline void desktopIcons(QVBoxLayout *rows,Action act) {
    const auto folder=QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    QDir desktop(folder);
    const QStringList names{"My Computer","Home","Recycle Bin"};
    const QStringList files{"01-computer.desktop","02-home.desktop","03-trash.desktop"};
    for(int i=0;i<files.size();++i) {
        auto show=new QCheckBox(names[i]);
        show->setMinimumHeight(52);
        auto path=desktop.filePath(files[i]),hidden=desktop.filePath("."+files[i]);
        show->setChecked(QFileInfo::exists(path));
        rows->addWidget(show);
        QObject::connect(show,&QCheckBox::clicked,show,[show,path,hidden,file=files[i]](bool on){
            auto src=on?hidden:path,dst=on?path:hidden;
            auto original="/etc/skel/Desktop/"+file;
            auto exec=[](QString p){return QSettings(p,QSettings::IniFormat).value("Desktop Entry/Exec").toString();};
            bool done=false;
            if(!QFileInfo::exists(dst) && !QFileInfo(dst).isSymLink() && !QFileInfo(src).isSymLink()) {
                if(on && !QFileInfo::exists(src))done=QFile::copy(original,dst);
                else if(QFileInfo(src).isFile() && !exec(original).isEmpty() && exec(src)==exec(original))
                    done=QFile::rename(src,dst);
            }
            if(!done){
                show->setChecked(!on);
                QMessageBox::warning(show,"Desktop icons","Check desktop permissions or a conflicting shortcut. Existing files have been preserved.");
            }
        });
    }
    link(rows,"Icon theme","pref-desk","kcm_icons",act);
}
inline void account(QVBoxLayout *rows,Action act) {
    auto avatar=new lake::IconLabel(dashboard::face(),88);
    rows->addWidget(avatar,0,Qt::AlignHCenter);
    auto user=qEnvironmentVariable("USER");
    note(rows,user+"   ·   Local account");
    auto grid=new QGridLayout;
    rows->addLayout(grid);
    for(int i=0;i<profile::names.size();++i) {
        auto name=profile::names[i],path=profile::path(name);
        auto b=new QToolButton;
        b->setIcon(QIcon(path));
        b->setIconSize({76,76});
        b->setText(name);
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        grid->addWidget(b,i/4,i%4);
        QObject::connect(b,&QToolButton::clicked,b,[path,b,avatar]{
            QDBusInterface account("org.freedesktop.Accounts","/org/freedesktop/Accounts/User"+QString::number(getuid()),
                                     "org.freedesktop.Accounts.User",QDBusConnection::systemBus());
            // AccountsService can retain a /usr/share path by reference. Import
            // a user-owned copy so the greeter also sees the updated icon.
            QFile source(path);
            QTemporaryFile picture(QDir::homePath()+"/.sysvoid-avatar-XXXXXX.png");
            if(!source.open(QIODevice::ReadOnly) || !picture.open() ||
               picture.write(source.readAll())!=source.size() || !picture.flush()){
                QMessageBox::warning(b,"Account picture","Could not prepare this picture in your home folder.");
                return;
            }
            picture.close();
            auto result=account.call(QDBus::Block,"SetIconFile",picture.fileName());
            if(result.type()==QDBusMessage::ErrorMessage){
                QMessageBox::warning(b,"Account picture",result.errorMessage());
                return;
            }
            avatar->setIcon(QIcon(path));
            if(auto side=b->window()->findChild<QLabel*>("profilePhoto"))
                static_cast<lake::IconLabel*>(side)->setIcon(QIcon(path));
        });
    }
    link(rows,"Change name or browse for a picture","pref-profile","kcm_users",act);
}
inline void saver(QVBoxLayout *rows,Action act) {
    QImageReader img("/usr/share/sysvoid-os/previews/night.png");
    auto picture=new QLabel;
    picture->setPixmap(QPixmap::fromImage(img.read()));
    rows->addWidget(picture,0,Qt::AlignHCenter);
    auto buttons=new QHBoxLayout;
    rows->addLayout(buttons);
    auto name=link(buttons,"Northern Watch   ·   Preview 30 seconds","pref-sleep","sysvoid-saver",act);
    name->setToolTip("Press any key or click to leave the preview");
    auto select=new QPushButton("Use on lock screen");
    buttons->addWidget(select);
    auto applied=[select]{
        bool active=sysvoid::probe("/usr/bin/kreadconfig6",{"--file","kscreenlockerrc","--group","Greeter","--key","WallpaperPlugin"})=="com.sysvoid.northernwatch";
        select->setEnabled(!active);
        select->setText(active?"Selected":"Use on lock screen");
    };
    applied();
    QObject::connect(select,&QPushButton::clicked,select,[select,applied]{
        if(QProcess::execute("/usr/bin/kwriteconfig6",{"--file","kscreenlockerrc","--group","Greeter","--key","WallpaperPlugin","--notify","com.sysvoid.northernwatch"}))
            QMessageBox::warning(select,"Screen saver","Could not save the wallpaper.");
        applied();
    });
    note(rows,"Choose when to lock the screen. Set a longer display timeout to keep the animation visible.");
    link(rows,"Lock after inactivity and require a password","pref-screen","kcm_screenlocker",act);
    link(rows,"Display timeout and sleep","pref-power","kcm_powerdevilprofilesconfig",act);
}
inline void about(QVBoxLayout *rows,Action act) {
    auto details=QString("Device specifications\n%1\n%2\n%3 RAM   ·   %4\n\nsysVoid OS specifications\nBeta 36   ·   Linux %5")
        .arg(QSysInfo::machineHostName(),inventory::field(sysvoid::read("/proc/cpuinfo"),"model name"),
             inventory::memory(),QSysInfo::currentCpuArchitecture(),QSysInfo::kernelVersion());
    note(rows,details);
    auto buttons=new QHBoxLayout;
    rows->addLayout(buttons);
    auto copy=new QPushButton("Copy specifications");
    buttons->addWidget(copy);
    QObject::connect(copy,&QPushButton::clicked,copy,[details]{QApplication::clipboard()->setText(details);});
    auto rename=new QPushButton("Rename this PC");
    buttons->addWidget(rename);
    QObject::connect(rename,&QPushButton::clicked,rename,[rename]{
        auto name=QInputDialog::getText(rename,"Rename this PC","Computer name",QLineEdit::Normal,QSysInfo::machineHostName()).trimmed();
        if(name.isEmpty() || name==QSysInfo::machineHostName())return;
        if(!QRegularExpression("^[a-zA-Z0-9]([a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?$").match(name).hasMatch()){
            QMessageBox::warning(rename,"Computer name","Use up to 63 letters, digits and internal hyphens.");return;
        }
        auto job=new QProcess(rename);
        QObject::connect(job,&QProcess::finished,rename,[job,rename](int code){
            if(code) QMessageBox::warning(rename,"Rename failed",job->readAllStandardError());
            else QMessageBox::information(rename,"Computer name","Name updated. Reopen Settings to see the new name.");
            job->deleteLater();
        });
        job->start("/usr/bin/hostnamectl",{"hostname",name});
    });
    link(rows,"Privacy and security","pref-privacy","@Privacy and security",act);
}
inline void storage(QVBoxLayout *rows) {
    QSet<QByteArray> seen;
    for(auto volume:QStorageInfo::mountedVolumes()) {
        if(!volume.isValid() || !volume.isReady() || volume.bytesTotal()<=0 ||
           (volume.rootPath()!="/" && !volume.device().startsWith("/dev/")) ||
           volume.fileSystemType()=="squashfs" || seen.contains(volume.device()))continue;
        seen.insert(volume.device());
        note(rows,volume.rootPath()+"   ·   "+inventory::gib(volume.bytesAvailable())+" free of "+inventory::gib(volume.bytesTotal()));
        auto meter=new QProgressBar;
        meter->setValue(100-int(100.0*volume.bytesAvailable()/volume.bytesTotal()));
        rows->addWidget(meter);
    }
}
inline void apps(QVBoxLayout *rows,Action act) {
    auto filter=new QLineEdit;
    filter->setPlaceholderText("Search installed applications");
    rows->addWidget(filter);
    auto list=new QListWidget;
    list->setMinimumHeight(320);
    rows->addWidget(list,1);
    auto loaded=new QFutureWatcher<QMap<QString,QString>>(list);
    QObject::connect(loaded,&QFutureWatcherBase::finished,list,[list,loaded,filter]{
        auto values=loaded->result();
        for(auto i=values.cbegin();i!=values.cend();++i){
            auto item=new QListWidgetItem(i.key(),list);
            item->setData(Qt::UserRole,i.value());
            item->setHidden(!i.key().contains(filter->text(),Qt::CaseInsensitive));
        }
        list->sortItems();
    });
    loaded->setFuture(QtConcurrent::run([]{
        QMap<QString,QString> result;
        QSet<QString> seen;
        auto roots=QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
        for(auto root:roots)for(auto entry:QDir(root).entryList({"*.desktop"},QDir::Files)){
            if(seen.contains(entry))continue;
            seen.insert(entry);
            QSettings file(root+"/"+entry,QSettings::IniFormat);
            file.beginGroup("Desktop Entry");
            auto name=file.value("Name").toString();
            if(name.isEmpty() || file.value("Type")!="Application" || file.value("Hidden").toBool() ||
               file.value("NoDisplay").toBool())continue;
            result[name]=entry;
        }
        return result;
    }));
    QObject::connect(filter,&QLineEdit::textChanged,list,[list](QString q){
        for(int i=0;i<list->count();++i)list->item(i)->setHidden(!list->item(i)->text().contains(q,Qt::CaseInsensitive));
    });
    QObject::connect(list,&QListWidget::itemActivated,list,[](QListWidgetItem *item){
        QUrl link;
        link.setScheme("appstream");
        link.setPath(item->data(Qt::UserRole).toString());
        QDesktopServices::openUrl(link);
    });
    link(rows,"Manage or uninstall in Software Store","store","/usr/local/bin/plasma-discover --mode installed",act);
}
}

namespace details {
inline void taskbar(QVBoxLayout *rows){
    // Ask Plasma for the panel containing the task manager, never assume panel 0.
    auto panel=[](QString change){
        QDBusInterface shell("org.kde.plasmashell","/PlasmaShell","org.kde.PlasmaShell");
        shell.setTimeout(2000);
        if(!shell.isValid())return QJsonObject{};
        QString script=R"JS((function(){
            const bars=panels();
            for(const p of bars){
                const items=p.widgets();
                if(!items.some(w=>w.type==="org.kde.plasma.icontasks"||w.type==="org.kde.plasma.taskmanager"))continue;
                %1
                print(JSON.stringify({location:p.location,height:p.height,floating:p.floating}));
                return;
            }
        })())JS";
        auto result=shell.call("evaluateScript",script.arg(change));
        if(result.type()!=QDBusMessage::ReplyMessage || result.arguments().isEmpty())return QJsonObject{};
        return QJsonDocument::fromJson(result.arguments().first().toByteArray()).object();
    };
    auto state=panel("");
    if(state.isEmpty())return;
    auto form=new QFormLayout;
    rows->addLayout(form);
    auto size=new QSpinBox;
    size->setRange(32,128);
    size->setSuffix(" px");
    size->setValue(state["height"].toInt());
    auto edge=new QComboBox;
    edge->addItems({"Bottom","Left","Right","Top"});
    edge->setCurrentIndex(edge->findText(state["location"].toString(),Qt::MatchFixedString));
    auto floating=new QCheckBox("Floating taskbar");
    floating->setChecked(state["floating"].toBool());
    form->addRow("Size",size);
    form->addRow("Position",edge);
    form->addRow("",floating);
    auto apply=new QPushButton("Apply to taskbar");
    form->addRow("",apply);
    QObject::connect(apply,&QPushButton::clicked,apply,[=]{
        if(edge->currentIndex()<0)return;
        auto change=QString("p.location='%1';p.height=%2;p.floating=%3;")
            .arg(edge->currentText().toLower()).arg(size->value()).arg(floating->isChecked()?"true":"false");
        if(panel(change).isEmpty())QMessageBox::warning(apply,"Taskbar","Use Edit taskbar to change this panel.");
    });
}
inline void populate(const QString &page,QVBoxLayout *rows,Action act) {
    rows->setSpacing(4);
    panels::extras(page,rows,act);
    if(page=="Display")panels::screens(rows,act);
    else if(page=="Night light")panels::night(rows,act);
    else if(page=="AutoPlay"){
        link(rows,"Removable drives at sign-in and when attached","pref-usb","kcm_device_automounter",act);
        link(rows,"Device actions for drives, cameras and memory cards","pref-devices","kcm_solid_actions",act);
    } else if(page=="Themes"){
        appearance::destination(rows,"Global theme","Apply a matching set of colors, icons and window styles.","pref-themes","kcm_lookandfeel",act);
        appearance::destination(rows,"Desktop style","Change panels, widgets and pop-up menus.","pref-desk","kcm_desktoptheme",act);
        appearance::destination(rows,"Application style","Choose how buttons, checkboxes and menus look in apps.","pref-apps","kcm_style",act);
        appearance::destination(rows,"Icons","Change the icon set across your desktop and apps.","pref-personal","kcm_icons",act);
        appearance::destination(rows,"Window borders and buttons","Move the close button or choose a different title bar.","pref-focus","kcm_kwindecoration",act);
    } else if(page=="Fonts"){
        auto preview=new QLineEdit("The quick brown fox jumps over the lazy dog");
        auto chooser=new QFontComboBox;
        rows->addWidget(chooser);
        rows->addWidget(preview);
        chooser->setAccessibleName("Preview font");
        preview->setAccessibleName("Sample text");
        QObject::connect(chooser,&QFontComboBox::currentFontChanged,preview,[preview](QFont font){
            font.setPointSize(16);
            preview->setFont(font);
        });
        link(rows,"System fonts, size and rendering","pref-text","kcm_fonts",act);
        link(rows,"Install or manage fonts","pref-fonts","kcm_fontinst",act);
    } else if(page=="Searching files"){
        link(rows,"Index files and exclude folders","pref-search","kcm_baloofile",act);
        link(rows,"Search providers and results","pref-apps","kcm_plasmasearch",act);
        link(rows,"Activity history","pref-history","kcm_recentFiles",act);
    } else if(page=="Mouse"){
        link(rows,"Primary button, pointer speed and scrolling","pref-mouse","kcm_mouse",act);
        panels::Config mouse{"kdeglobals","KDE"};
        auto speed=panels::row(rows,"Double-click speed","Move right to require faster clicks.");
        auto control=new QSlider(Qt::Horizontal);
        control->setAccessibleName("Double-click speed");
        control->setRange(100,2000);
        control->setTracking(false);
        control->setValue(2100-mouse.get("DoubleClickInterval",400));
        speed->addWidget(control,1);
        QObject::connect(control,&QSlider::valueChanged,control,[=](int n){
            if(!mouse.put("DoubleClickInterval",2100-n,control)){
                QSignalBlocker guard(control);
                control->setValue(2100-mouse.get("DoubleClickInterval",400));
                return;
            }
            auto signal=QDBusMessage::createSignal("/KGlobalSettings","org.kde.KGlobalSettings","notifyChange");
            signal<<3<<0;
            QDBusConnection::sessionBus().send(signal);
        });
        link(rows,"Pointer size and appearance","pref-pointer","kcm_cursortheme",act);
        note(rows,"Files and folders");
        auto clicks=new QComboBox;
        clicks->addItems({"Double-click to open an item","Single-click to open an item"});
        QStringList keys{"--file","kdeglobals","--group","KDE","--key","SingleClick"};
        clicks->setCurrentIndex(sysvoid::probe("/usr/bin/kreadconfig6",keys).trimmed()=="true");
        rows->addWidget(clicks);
        QObject::connect(clicks,&QComboBox::activated,clicks,[keys,clicks](int value){
            if(QProcess::execute("/usr/bin/kwriteconfig6",keys+QStringList{"--notify","--type","bool",value?"true":"false"})){
                clicks->setCurrentIndex(sysvoid::probe("/usr/bin/kreadconfig6",keys).trimmed()=="true");
                QMessageBox::warning(clicks,"Mouse","Could not update the click behavior.");
            }
        });

    } else if(page=="Sound"){
        for(bool input:{false,true}){
            QString device=input?"@DEFAULT_AUDIO_SOURCE@":"@DEFAULT_AUDIO_SINK@";
            auto title=new QLabel(input?"<b>Input</b>":"<b>Output</b>");
            rows->addWidget(title);
            auto line=new QHBoxLayout;
            rows->addLayout(line);
            auto slider=new QSlider(Qt::Horizontal);
            slider->setAccessibleName(input?"Input volume":"Output volume");
            slider->setRange(0,100);
            slider->setTracking(false);
            line->addWidget(slider,1);
            auto percent=new QLabel;
            line->addWidget(percent);
            auto mute=new QPushButton;
            line->addWidget(mute);
            auto refresh=[=]{
                auto value=sysvoid::probe("/usr/bin/wpctl",{"get-volume",device});
                auto match=QRegularExpression("Volume: ([0-9.]+)").match(value);
                QSignalBlocker block(slider);
                slider->setEnabled(match.hasMatch());
                mute->setEnabled(match.hasMatch());
                int level=qRound(100*match.captured(1).toDouble());
                slider->setValue(level);
                percent->setText(match.hasMatch()?QString::number(level)+"%":"Unavailable");
                mute->setText(value.contains("MUTED")?"Unmute":"Mute");
            };
            refresh();
            QObject::connect(slider,&QSlider::valueChanged,slider,[=](int level){
                QProcess::execute("/usr/bin/wpctl",{"set-volume",device,QString::number(level)+"%"});
                refresh();
            });
            QObject::connect(mute,&QPushButton::clicked,mute,[=]{
                QProcess::execute("/usr/bin/wpctl",{"set-mute",device,"toggle"});
                refresh();
            });
        }
        panels::audioApps(rows);
        link(rows,"Devices, volume mixer and speaker test","pref-sound","kcm_pulseaudio",act);
        link(rows,"Sound scheme","pref-bell","kcm_soundtheme",act);
        rows->addWidget(performance::toggle("startupSound","Play a sound at sign-in",false));
    } else if(page=="Wi-Fi" || page=="Ethernet"){
        bool wireless=page=="Wi-Fi";
        if(wireless){
            auto radio=new QCheckBox("Wi-Fi");
            auto state=[] {return sysvoid::probe("/usr/bin/nmcli",{"-t","-f","WIFI","general"}).trimmed();};
            auto status=state();
            radio->setEnabled(status=="enabled" || status=="disabled");
            radio->setChecked(status=="enabled");
            rows->addWidget(radio);
            QObject::connect(radio,&QCheckBox::clicked,radio,[radio,state](bool on){
                if(QProcess::execute("/usr/bin/nmcli",{"radio","wifi",on?"on":"off"})){
                    radio->setChecked(state()=="enabled");
                    QMessageBox::warning(radio,"Wi-Fi","NetworkManager could not change this radio.");
                }
            });
        }
        bool found=false;
        for(auto iface:QNetworkInterface::allInterfaces()){
            if(iface.type()!=(wireless?QNetworkInterface::Wifi:QNetworkInterface::Ethernet))continue;
            QStringList lines{iface.humanReadableName(),iface.hardwareAddress()};
            for(auto addr:iface.addressEntries())lines<<addr.ip().toString();
            note(rows,lines.join("\n"));
            found=true;
        }
        if(!found)note(rows,"No "+page+" adapter detected.");
        link(rows,"Manage connections, IP addresses and DNS","pref-connections","kcm_networkmanagement",act);
        link(rows,"Advanced network settings","pref-advanced","@Advanced network settings",act);
    } else if(page=="About")about(rows,act);
    else if(page=="Your info")account(rows,act);
    else if(page=="Other users"){
        for(auto line:sysvoid::read("/etc/passwd").split('\n')){
            auto f=line.split(':');
            if(f.size()!=7 || f[2].toInt()<1000 || f[2].toInt()>=60000 || !f[5].startsWith("/home/"))continue;
            note(rows,f[0]+(f[0]==qEnvironmentVariable("USER")?"   ·   Current account":"   ·   Local account"));
        }
        link(rows,"Add or manage accounts","pref-users","kcm_users",act);
    } else if(page=="Sign-in options"){
        link(rows,"Change password","pref-signin","kcm_users",act);
        link(rows,"Require a password after sleep","pref-lock","kcm_screenlocker",act);
    } else if(page=="Desktop icons")desktopIcons(rows,act);
    else if(page=="Background") {
        dashboard::wallpaperSettings(rows,act);
        dashboard::scenes(rows);
        link(rows,"Picture, slideshow and wallpaper options","photos","kcm_wallpaper",act);
    } else if(page=="Screen saver")saver(rows,act);
    else if(page=="Graphics driver"){
        performance::graphics(rows);
    } else if(page=="SSH and SFTP"){
        auto panel=new QWidget;
        rows->addWidget(panel);
        remotePanel(*panel);
    } else if(page=="Windows Mode"){
        note(rows,QFileInfo("/dev/kvm").isReadable() && QFileInfo("/dev/kvm").isWritable()?
             "Virtualization is available. Choose an existing machine or create one using your Windows ISO and license.":
             "Hardware virtualization is unavailable to this account. Check virtualization in firmware and your KVM access.");
        link(rows,"Open Virtual Machine Manager","pref-vm","virt-manager --connect qemu:///system",act);
    } else if(page=="Storage" || page=="Free up space"){
        if(page=="Storage")storage(rows);
        if(page=="Free up space"){
            link(rows,"Find large folders with Filelight","pref-space","filelight",act);
            link(rows,"Review downloads","files",QString(),[](QString){QDesktopServices::openUrl(QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)));});
            link(rows,"Review Recycle Bin","bin-open","sysvoid-files trash:/",act);
        }
    } else if(page=="Installed apps")apps(rows,act);
    else if(page=="History" || page=="Update history"){
        report(rows,[page]{
            if(page=="History")return sysvoid::probe("/usr/bin/journalctl",{"-b","-p","warning","-n","100","--no-pager"});
            return (sysvoid::read("/var/log/apt/history.log").right(16000)+"\n"+sysvoid::probe("/usr/bin/flatpak",{"history"}).left(16000)).trimmed();
        });
    } else if(page=="Anti-cheat" || page=="Secure Boot"){
        const bool gaming=page=="Anti-cheat";
        if(gaming)note(rows,"Game publishers decide which games support anti-cheat through Proton. These checks describe your PC and cannot guarantee a particular game will run.");
        dashboard::asyncLabel(rows,[gaming]{
            QStringList lines;
            lines<<"Secure Boot   ·   "+sysvoid::secureBoot();
            if(QFileInfo::exists(enrollment::cert))lines<<(enrollment::enrolled()?"Driver key enrolled":"Driver key enrollment not confirmed");
            if(gaming) {
                lines<<QString("Steam   ·   ")+(QFileInfo("/usr/games/steam").isExecutable()?"Installed":"Not detected");
                lines<<QString("IOMMU groups   ·   ")+QString::number(QDir("/sys/kernel/iommu_groups").entryList(QDir::Dirs|QDir::NoDotAndDotDot).size());
                lines<<QString("TPM   ·   ")+(QFileInfo::exists("/sys/class/tpm/tpm0")?"Detected":"Not detected");
            }
            return lines.join("\n\n");
        });
        if(gaming)link(rows,"Gaming Setup","pref-game-setup","sysvoid-welcome",act);
        else enrollment::controls(rows,rows->parentWidget());
        if(gaming)link(rows,"Secure Boot and driver keys","pref-secure","@Device security",act);

    } else if(page=="Taskbar" || page=="Top bar"){
        bool top=page=="Top bar";
        if(!top)taskbar(rows);
        note(rows,top?"Add a panel in edit mode and drag it to the top edge.":"In edit mode, adjust size, position, alignment, floating style and visibility. Right-click an application to pin or unpin it.");
        link(rows,top?"Configure top panel":"Edit taskbar","pref-panel",top?"top":"panel",act);
        if(!top)link(rows,"Add a widget","pref-widgets","widgets",act);
        if(!top)link(rows,"Clock and calendar","calendar","kcm_clock",act);
    }
}
}
