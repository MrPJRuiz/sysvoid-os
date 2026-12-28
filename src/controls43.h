#pragma once
#include "detail_pages.h"
#include "preferences.h"
#include "appearance.h"

namespace controls {
using details::note;
using dashboard::link;
using dashboard::Action;

inline QVBoxLayout *fold(QVBoxLayout *rows,QString title,bool expanded=false) {
    auto button=new QPushButton;
    button->setAccessibleName(title);
    button->setCheckable(true);
    button->setMinimumHeight(49);
    button->setObjectName("subtle");
    auto box=new QWidget;
    auto body=new QVBoxLayout(box);
    body->setContentsMargins(12,6,4,10);
    rows->addWidget(button);
    rows->addWidget(box);
    auto show=[=](bool on){
        button->setText((on?"▾   ":"›   ")+QString(title).replace("&","&&"));
        box->setVisible(on);
    };
    QObject::connect(button,&QPushButton::toggled,box,show);
    button->setChecked(expanded);
    show(expanded);
    return body;
}
inline QCheckBox *option(QVBoxLayout *rows,QString key,QString title,bool def=false,QString file="preferences"){
    auto c=new QCheckBox(title);
    c->setChecked(QSettings("sysvoid-os",file).value(key,def).toBool());
    rows->addWidget(c);
    QObject::connect(c,&QCheckBox::clicked,c,[=](bool on){
        QSettings s("sysvoid-os",file);
        s.setValue(key,on);s.sync();
        if(s.status()!=QSettings::NoError){
            c->setChecked(!on);
            QMessageBox::warning(c,title,"Could not save the setting.");
        }else if(key=="still"||key=="stillBattery")preferences::motion();
    });
    return c;
}
inline void schedule(QVBoxLayout *rows){
    using appearance::label;
    auto area=appearance::panel(rows);
    auto line=new QHBoxLayout;
    line->addWidget(new lake::IconLabel(lake::icon("pref-time"),30));
    line->addSpacing(6);
    line->addWidget(label("Daily schedule",18,true),1);
    auto mode=new QComboBox;
    mode->addItems({"Fixed times","Local sunrise & sunset"});
    mode->setAccessibleName("Daily schedule");
    line->addWidget(mode);area->addLayout(line);
    auto where=new QHBoxLayout;
    auto location=label("");
    auto change=new QPushButton("Change location");
    where->addWidget(location,1);where->addWidget(change);area->addLayout(where);
    auto hint=label("");area->addWidget(hint);
    QList<QTimeEdit*> fields;
    auto form=new QHBoxLayout;
    area->addLayout(form);
    for(QString name:{"Sunrise","Day","Sunset","Night"}){
        auto t=new QTimeEdit;
        t->setDisplayFormat("h:mm AP");t->setAccessibleName(name);
        auto column=new QVBoxLayout;
        column->setSpacing(5);column->addWidget(label(name,14,true));column->addWidget(t);
        form->addLayout(column,1);fields<<t;
    }
    auto apply=new QPushButton("Apply schedule");
    apply->setObjectName("go");
    auto reset=new QPushButton("Restore default times");
    auto status=label("");
    auto buttons=new QHBoxLayout;
    buttons->addWidget(status,1);buttons->addWidget(reset);buttons->addWidget(apply);
    area->addLayout(buttons);
    auto refresh=[=]{
        QSettings prefs("sysvoid-os","sysvoid-os");
        const bool local=prefs.value("sunSchedule",false).toBool();
        QSignalBlocker block(mode);
        mode->setCurrentIndex(local);
        auto p=solar::saved();
        auto times=local?solar::today(p):preferences::times();
        auto fallback=!preferences::ordered(times);
        if(fallback)times=preferences::times();
        location->setText(p.name+"    ·    "+QDate::currentDate().toString("MMM d")+"    ·    Calculated on this device");
        location->setVisible(local);change->setVisible(local);
        hint->setText(local?(fallback?"No usable daylight range today. Using your fixed times.":
            "Sunrise and sunset follow the sun. Day and night begin up to an hour later."):
            "Select a time to edit it. Applying this schedule turns on Automatic.");
        apply->setVisible(!local);reset->setVisible(!local);status->setVisible(!local);
        for(int i=0;i<4;++i){
            auto t=fields[i];
            t->setReadOnly(local);
            t->setButtonSymbols(QAbstractSpinBox::NoButtons);
            t->setTime(QTime(0,0).addSecs(60*times[i]));
            t->setStyleSheet(local?"font-size:20px;font-weight:600;border:none;background:transparent;padding:0;color:"+lake::accent():"");
        }
    };
    refresh();
    QObject::connect(mode,&QComboBox::activated,mode,[=](int i){
        if(i && !QSettings("sysvoid-os","sysvoid-os").value("sunSchedule",false).toBool())
            appearance::chooseLocation(mode);
        if(!i)QSettings("sysvoid-os","sysvoid-os").setValue("sunSchedule",false);
        refresh();
    });
    QObject::connect(change,&QPushButton::clicked,change,[=]{appearance::chooseLocation(change);refresh();});
    auto timer=new QTimer(mode);
    QObject::connect(timer,&QTimer::timeout,mode,[=]{if(mode->currentIndex())refresh();});
    timer->start(60000);
    auto save=[=](bool restore){
        QList<int> ordered;QVariantList values;
        for(int i=0;i<4;++i){
            if(restore)fields[i]->setTime(QTime(0,0).addSecs(60*preferences::defaults[i]));
            int minutes=fields[i]->time().msecsSinceStartOfDay()/60000;
            ordered<<minutes;values<<minutes;
        }
        if(!preferences::ordered(ordered)){status->setText("Choose four increasing times.");return;}
        QSettings prefs("sysvoid-os","sysvoid-os");
        prefs.setValue("sceneTimes",values);prefs.setValue("sunSchedule",false);prefs.setValue("scene",lake::automatic);
        prefs.sync();
        status->setText(prefs.status()==QSettings::NoError?"Saved":"Could not save times.");
    };
    QObject::connect(apply,&QPushButton::clicked,apply,[save]{save(false);});
    QObject::connect(reset,&QPushButton::clicked,reset,[save]{save(true);});
    area->addWidget(label("The login screen keeps its own schedule. Night Light adjusts screen warmth separately."));
}
inline void weather(QVBoxLayout *rows){
    auto box=new QCheckBox("Show local weather on the login screen");
    rows->addWidget(box);
    auto check=[] {return sysvoid::read("/usr/share/sddm/themes/sysvoid/theme.conf").contains("Weather=true");};
    box->setChecked(check());
    note(rows,"Applies to all accounts at the next login screen. When enabled, wttr.in receives a network request and estimates your location from your IP address.");
    QObject::connect(box,&QCheckBox::clicked,box,[=](bool on){
        box->setEnabled(false);
        auto job=new QProcess(qApp);
        QObject::connect(job,&QProcess::finished,box,[=](int){
            box->setEnabled(true);box->setChecked(check());
            if(check()!=on)QMessageBox::warning(box,"Weather","Login weather was not changed.");
        });
        QObject::connect(job,&QProcess::finished,job,&QObject::deleteLater);
        job->start("/usr/bin/pkexec",{"/usr/local/sbin/sysvoid-login-weather",on?"true":"false"});
    });
}
inline void history(QVBoxLayout *rows){
    option(rows,"remember","Remember recent files in File Explorer",true,"files");
    note(rows,"File Explorer remembers up to 30 paths separately from KDE activity. Turning this off hides the list and stops adding entries.");
    auto clear=new QPushButton("Clear recent files");
    rows->addWidget(clear);
    QObject::connect(clear,&QPushButton::clicked,clear,[clear]{
        if(QMessageBox::question(clear,"File Explorer","Clear the recent list? Your files will stay on disk.",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
        QSettings prefs("sysvoid-os","files");
        prefs.remove("recent");prefs.sync();
        clear->setText(prefs.status()==QSettings::NoError?"Recent files cleared":"Could not clear recent files");
    });
    auto quiet=option(rows,"quietIndex","Limit background indexing");
    note(rows,"Quiet mode limits the indexer to 5% of one core during use and 25% while idle. Automatic mode uses 15% and 80%. GameBoost can pause indexing during play.");
    dashboard::asyncLabel(rows,[]{
        auto state=sysvoid::probe("/usr/bin/balooctl6",{"status"},2000).section('\n',0,1);
        auto quota=sysvoid::probe("/usr/bin/systemctl",{"--user","show","background-sysvoidindex.slice","-p","CPUQuotaPerSecUSec","--value"});
        return (state.isEmpty()?QString("Indexer status unavailable"):state)+(quota.isEmpty()?QString():"\nCPU budget per second    "+quota);
    },quiet);
}
inline void memory(QVBoxLayout *rows){
    option(rows,"preload","Preload frequently used app components",true);
    note(rows,"At sign-in, use available memory to speed up launches. Skipped on battery, during gameplay or when resources are low.");
    auto area=fold(rows,"Advanced memory and diagnostics");
    auto mib=[](QString val){return QString::number(val.toLongLong()/1048576)+" MiB";};
    auto data=sysvoid::read("/sys/block/zram0/mm_stat").simplified().split(' ');
    auto size=sysvoid::read("/sys/block/zram0/disksize");
    note(area,size.toLongLong()>0 && data.size()>=3?
        "Compressed memory  ·  Automatic\nCapacity   "+mib(size)+"\nData stored   "+mib(data.at(0))+"\nPhysical memory used   "+mib(data.at(2)):
        "Compressed memory is inactive or unavailable.");
    performance::row(area,{performance::action("Run benchmark","konsole",{"-e","/usr/bin/sysvoid-benchmark"}),performance::action("Task Manager","sysvoid-tasks")});
}
inline void maintenance(QVBoxLayout *rows){
    auto area=fold(rows,"SSD maintenance and graphics cache");
    dashboard::asyncLabel(area,[]{
        auto stamp=[](QString key){
            auto text=sysvoid::probe("/usr/bin/systemctl",{"show","fstrim.timer","-p",key,"--value","--timestamp=unix"});
            bool ok=false;
            auto seconds=text.mid(1).toLongLong(&ok);
            return text.startsWith('@') && ok && seconds>0
                ?QDateTime::fromSecsSinceEpoch(seconds).toString("MMM d, yyyy  h:mm AP"):QString();
        };
        auto last=stamp("LastTriggerUSec");
        auto next=stamp("NextElapseUSecRealtime");
        auto result=sysvoid::probe("/usr/bin/systemctl",{"show","fstrim.service","-p","Result","--value"});
        if(last.isEmpty()||last=="n/a")last="No recorded run";
        else if(!result.isEmpty())last+="  ·  "+result;
        if(next.isEmpty())next="Unavailable";
        return "Weekly SSD TRIM  ·  Supported drives only\nLast trigger   "+last+"\nNext scheduled   "+next;
    });
    dashboard::asyncLabel(area,[]{
        const auto root=QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
        qint64 bytes=0;
        for(auto name:QDir(root).entryList({"mesa_shader_cache*"},QDir::Dirs|QDir::NoSymLinks)){
            QDirIterator it(root+"/"+name,QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);
            while(it.hasNext()){it.next();bytes+=it.fileInfo().size();}
        }
        return QString("Mesa shader cache   %1 MiB").arg(bytes/1048576);
    });
    note(area,"Applies to Mesa after signing out and back in. A smaller limit can cause shader stutter. Proprietary NVIDIA caches are separate.");
    auto limit=new QComboBox;
    limit->setAccessibleName("Mesa shader cache limit");
    limit->addItem("System default (2 GB)",0);
    for(int gb:{1,2,4,8})limit->addItem(QString::number(gb)+" GB",gb);
    auto read=[=]{
        QString gb=sysvoid::read(preferences::cacheConfig()).section('=',1).chopped(1);
        limit->setCurrentIndex(qMax(0,limit->findData(gb.toInt())));
    };
    read();
    QObject::connect(limit,&QComboBox::activated,limit,[=](int){
        if(!preferences::cacheLimit(limit->currentData().toInt())){
            read();QMessageBox::warning(limit,"Graphics cache","Could not save the cache limit.");
        }
    });
    area->addWidget(limit);
}
inline void steam(QVBoxLayout *rows){
    auto area=fold(rows,"Launch option recovery");
    note(area,"Review the last backup for the most recent Steam account. Close Steam first. Only matching managed options will change.");
    auto review=new QPushButton("Review previous launch options");
    auto resume=new QPushButton("Resume automatic changes");
    resume->setVisible(QSettings("sysvoid-os","gaming").value("syncPaused",false).toBool());
    area->addWidget(review);area->addWidget(resume);
    QObject::connect(resume,&QPushButton::clicked,resume,[=]{
        QSettings s("sysvoid-os","gaming");
        s.remove("syncPaused");s.setValue("revision",QUuid::createUuid().toString());
        s.setValue("status","Checking Steam games…");s.sync();
        QProcess::startDetached("/usr/libexec/sysvoid-steam",{});
        resume->hide();
    });
    QObject::connect(review,&QPushButton::clicked,review,[=]{
        auto run=[&](QStringList args,QString &output){
            QProcess p;
            p.start("/usr/libexec/sysvoid-steam",args);
            if(!p.waitForFinished(10000)){output="Steam configuration unavailable.";return false;}
            output=QString::fromUtf8(p.readAllStandardOutput());
            return p.exitStatus()==QProcess::NormalExit && !p.exitCode();
        };
        QString text;
        if(!run({"--review"},text)){QMessageBox::information(review,"Launch options",text);return;}
        QDialog dialog(review);
        dialog.setWindowTitle("Review Steam launch options");
        auto layout=new QVBoxLayout(&dialog);
        auto preview=new QPlainTextEdit(text.section('\n',1));
        preview->setReadOnly(true);
        layout->addWidget(preview);
        note(layout,"Restoring pauses automatic changes until you choose Resume. Other Steam preferences stay unchanged.");
        auto actions=new QDialogButtonBox(QDialogButtonBox::Cancel);
        auto restore=actions->addButton("Restore launch options",QDialogButtonBox::AcceptRole);
        restore->setAutoDefault(false);
        layout->addWidget(actions);
        QObject::connect(actions,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        QObject::connect(actions,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        dialog.resize(620,390);
        if(!dialog.exec())return;
        QString message;
        run({"--restore",text.section('\n',0,0)},message);
        QMessageBox::information(review,"Steam recovery",message);
        resume->setVisible(QSettings("sysvoid-os","gaming").value("syncPaused",false).toBool());
    });
}
inline void extras(QString page,QVBoxLayout *rows,Action act,bool searching) {
    if(page=="Gaming"){
        steam(rows);
        link(rows,"Game controllers and lighting","pref-controller","@Controllers & lighting",act);
        link(rows,"Graphics drivers","pref-driver","@Graphics drivers",act);
    }else if(page=="Appearance")schedule(rows);
    else if(page=="Display")performance::refresh(rows);
    else if(page=="Power & performance"){
        performance::cooling(rows);
        memory(rows);
    }else if(page=="Search & history")history(rows);
    else if(page=="Storage")maintenance(rows);
    else if(page=="Lock screen & screen saver"){
        option(rows,"still","Reduce motion on the lock screen");
        option(rows,"stillBattery","Use a still image on battery");
        weather(rows);
    }else if(page=="Controllers & lighting"){
        link(rows,"Pair a device","pref-bluetooth","@Bluetooth",act);
        link(rows,"Test racing wheel","games","konsole -e /usr/libexec/sysvoid-wheel",act);
        link(rows,"RGB lighting","pref-colors","openrgb",act);
    }else if(page=="Mouse & touchpad")link(rows,"Supported gaming mice","pref-mouse","piper",act);
    else if(page=="Sound"){
        link(rows,"Audio routing","pref-mic","pavucontrol",act);
        link(rows,"Equalizer and noise reduction","pref-sound","easyeffects",act);
    }else if(page=="Graphics drivers")link(rows,"Secure Boot and driver key","pref-secure","@Device security",act);
    else if(page=="SSH & SFTP")link(rows,"Firewall","pref-wall","@Firewall",act);
    else if(page=="Recovery"){
        link(rows,"Restore files","pref-restore","@Backup & restore",act);
        link(rows,"Session recovery","taskview","@Sign-in & locking",act);
    }else if(page=="Vision"){
        panels::Config effects{"kwinrc","Plugins"};
        auto shake=panels::toggle(rows,"Shake to find the pointer",effects.get("shakecursorEnabled",true),"Move the mouse quickly to enlarge the pointer.");
        QObject::connect(shake,&QCheckBox::clicked,shake,[=](bool on){
            if(effects.put("shakecursorEnabled",on,shake))panels::reloadKwin();
            else shake->setChecked(!on);
        });
        link(rows,"Text size and contrast","pref-contrast","@Appearance",act);
    }else if(page=="Hearing"){
        panels::Config{"kaccessrc","Bell"}.option(rows,"Flash the screen for alert sounds","VisibleBell",false);
        link(rows,"Accessibility alerts","pref-eye","kcm_access",act);
        link(rows,"Sound and microphone","pref-mic","@Sound",act);
    }else if(page=="Typing & movement"){
        panels::Config keyboard{"kaccessrc","Keyboard"};
        keyboard.option(rows,"Sticky keys","StickyKeys",false);
        keyboard.option(rows,"Sound when a modifier key is pressed","StickyKeysBeep",false);
        keyboard.option(rows,"Bounce keys","BounceKeys",false);
        keyboard.option(rows,"Slow keys","SlowKeys",false);
        keyboard.duration(rows,"Slow key delay","SlowKeysDelay",500,1000,{100,250,500,750,1000});
        keyboard.duration(rows,"Ignore repeated keys for","BounceKeysDelay",500,1000,{100,250,500,750,1000});
        keyboard.option(rows,"Sound for rejected repeats","BounceKeysRejectBeep",false);
        keyboard.option(rows,"Sound when a slow key is accepted","SlowKeysAcceptBeep",false);
        link(rows,"Keyboard shortcuts and on-screen keyboard","pref-osk","@Keyboard & typing",act);
        link(rows,"Reduce desktop motion","pref-effects","@Windows & multitasking",act);
    }
}
}
