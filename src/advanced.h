#pragma once
#include <QMimeDatabase>

namespace panels {
inline void audioApps(QVBoxLayout *rows){
    auto refresh=new QPushButton("Refresh");
    row(rows,"Volume mixer","Start playing audio to see an app here.","pref-sound")->addWidget(refresh);
    auto streams=new QWidget;
    auto list=new QVBoxLayout(streams);
    list->setContentsMargins(0,0,0,0);
    rows->addWidget(streams);
    auto scan=new QFutureWatcher<QJsonArray>(streams);
    auto load=[=]{
        refresh->setEnabled(false);
        scan->setFuture(QtConcurrent::run([]{
            auto data=sysvoid::probe("/usr/bin/pw-dump",{},2500);
            return QJsonDocument::fromJson(data.toUtf8()).array();
        }));
    };
    QObject::connect(refresh,&QPushButton::clicked,refresh,load);
    QObject::connect(scan,&QFutureWatcherBase::finished,streams,[=]{
        while(auto item=list->takeAt(0)){delete item->widget();delete item;}
        refresh->setEnabled(true);
        for(QJsonValue value:scan->result()){
            auto props=value["info"]["props"].toObject();
            if(props["media.class"]!="Stream/Output/Audio")continue;
            auto id=QString::number(value["id"].toInt());
            auto name=props["application.name"].toString(props["node.name"].toString());
            auto serial=props["object.serial"].toVariant().toString();
            if(serial.isEmpty())continue;
            auto line=row(list,name,props["media.name"].toString());
            auto slider=new QSlider(Qt::Horizontal);
            slider->setAccessibleName(name+" volume");
            slider->setRange(0,100);
            slider->setTracking(false);
            auto percent=new QLabel;
            auto mute=new QPushButton;
            line->addWidget(slider,1);
            line->addWidget(percent);
            line->addWidget(mute);
            auto read=[=]{
                auto volume=sysvoid::probe("/usr/bin/wpctl",{"get-volume",id});
                auto match=QRegularExpression("Volume: ([0-9.]+)").match(volume);
                QSignalBlocker block(slider);
                slider->setEnabled(match.hasMatch());
                mute->setEnabled(match.hasMatch());
                auto level=qRound(100*match.captured(1).toDouble());
                slider->setValue(level);
                percent->setText(match.hasMatch()?QString::number(level)+"%":"Stopped");
                mute->setText(volume.contains("MUTED")?"Unmute":"Mute");
            };
            auto write=[=](QString key,QString arg){
                auto obj=QJsonDocument::fromJson(sysvoid::probe("/usr/bin/pw-dump",{id}).toUtf8()).array();
                if(obj.isEmpty() || obj.first()["info"]["props"]["object.serial"].toVariant().toString()!=serial ||
                   QProcess::execute("/usr/bin/wpctl",{key,id,arg})){load();return;}
                read();
            };
            read();
            QObject::connect(slider,&QSlider::valueChanged,slider,[=](int v){write("set-volume",QString::number(v)+"%");});
            QObject::connect(mute,&QPushButton::clicked,mute,[=]{write("set-mute","toggle");});
        }
    });
    load();
}

inline void appAlerts(QVBoxLayout *rows){
    auto app=choice(rows,"Notifications from apps",{});
    QMap<QString,QString> apps;
    for(auto entry:KApplicationTrader::query({})){
        if(!entry->noDisplay())apps[entry->name()]=entry->desktopEntryName();
    }
    KConfig cfg("plasmanotifyrc",KConfig::SimpleConfig);
    for(auto key:cfg.group("Applications").groupList())if(!apps.values().contains(key))apps[key]=key;
    for(auto it=apps.begin();it!=apps.end();++it)if(!it.value().isEmpty())app->addItem(it.key(),it.value());
    if(!app->count()){app->setEnabled(false);return;}
    for(auto [key,title]:QList<QPair<QString,QString>>{
        {"ShowPopups","Show notification banners"},{"ShowPopupsInDndMode","Allow banners during do not disturb"},
        {"ShowInHistory","Keep in notification history"},{"ShowBadges","Show a taskbar badge"}}){
        auto check=toggle(rows,title,false);
        auto read=[=]{
            KConfig c("plasmanotifyrc",KConfig::SimpleConfig);
            auto g=c.group("Applications").group(app->currentData().toString());
            check->setChecked(g.readEntry(key,key!="ShowPopupsInDndMode"));
            check->setEnabled(!g.isEntryImmutable(key));
        };
        read();
        QObject::connect(app,&QComboBox::currentIndexChanged,check,read);
        QObject::connect(check,&QCheckBox::clicked,check,[=](bool on){
            KConfig c("plasmanotifyrc",KConfig::SimpleConfig);
            auto g=c.group("Applications").group(app->currentData().toString());
            g.writeEntry(key,on,KConfigBase::Notify);
            if(!c.syncNow()){read();QMessageBox::warning(check,title,"Could not save this preference.");}
        });
    }
}

inline void corners(QVBoxLayout *rows){
    rows->addWidget(new QLabel("<b>Hot corners</b>"));
    auto grid=new QGridLayout;
    rows->addLayout(grid);
    QStringList edges{"TopLeft","TopRight","BottomLeft","BottomRight"};
    QStringList actions{"None","ShowDesktop","LockScreen","KRunner","ApplicationLauncher","Overview","Grid","Windows"};
    QList<QPair<QString,QString>> effects{{"Effect-overview","BorderActivate"},{"Effect-overview","GridBorderActivate"},{"Effect-windowview","BorderActivateAll"}};
    for(int i=0;i<4;++i){
        auto column=new QVBoxLayout;
        grid->addLayout(column,i/2,i%2);
        int edge=QList<int>{7,1,5,3}.at(i);
        auto key=edges.at(i);
        auto box=choice(column,QStringList{"Top left","Top right","Bottom left","Bottom right"}.at(i),
            {"Nothing","Show desktop","Lock screen","Search","Start menu","Overview","Desktop grid","All windows"});
        auto read=[=]{
            KConfig cfg("kwinrc",KConfig::SimpleConfig);
            auto current=cfg.group("ElectricBorders").readEntry(key,QString("None"));
            int index=actions.indexOf(current);
            for(int j=0;j<effects.size();++j){
                auto [group,field]=effects.at(j);
                if(cfg.group(group).readEntry(field,QList<int>{j?-1:7}).contains(edge))index=5+j;
            }
            box->setCurrentIndex(index);
        };
        read();
        QObject::connect(box,&QComboBox::activated,box,[=](int index){
            KConfig cfg("kwinrc",KConfig::SimpleConfig);
            cfg.group("ElectricBorders").writeEntry(key,index<5?actions.at(index):QString("None"),KConfigBase::Notify);
            for(int j=0;j<effects.size();++j){
                auto [group,field]=effects.at(j);
                auto g=cfg.group(group);
                auto values=g.readEntry(field,QList<int>{j?-1:7});
                values.removeAll(edge);
                if(index==5+j){values.removeAll(-1);values<<edge;}
                if(values.isEmpty())values<<-1;
                g.writeEntry(field,values,KConfigBase::Notify);
            }
            if(cfg.syncNow())reloadKwin();
            else{read();QMessageBox::warning(box,"Hot corners","Unable to save this assignment.");}
        });
    }
}

inline void inputs(QVBoxLayout *rows,bool pen){
    QDBusInterface manager("org.kde.KWin","/org/kde/KWin/InputDeviceManager","org.kde.KWin.InputDeviceManager");
    bool found=false;
    for(auto id:manager.property("devicesSysNames").toStringList()){
        auto device=new QDBusInterface("org.kde.KWin","/org/kde/KWin/InputDevice/"+id,
            "org.kde.KWin.InputDevice",QDBusConnection::sessionBus(),rows);
        if(!device->property(pen?"tabletTool":"touchpad").toBool())continue;
        found=true;
        row(rows,device->property("name").toString(),{},pen?"pref-pen":"pref-mouse");
        auto option=[=](QString label,const char *key,const char *supported){
            if(!device->property(supported).toInt() || !device->property(key).isValid())return;
            auto b=toggle(rows,label,device->property(key).toBool());
            QObject::connect(b,&QCheckBox::clicked,b,[=](bool on){
                if(!device->setProperty(key,on))QMessageBox::warning(b,label,"This device could not accept the change.");
                b->setChecked(device->property(key).toBool());
            });
        };
        option("Left-handed mode","leftHanded","supportsLeftHanded");
        if(pen){
            option("Move the pointer relative to its current position","tabletToolIsRelative","tabletTool");
            auto screen=choice(rows,"Drawing area",{"All screens"});
            for(auto s:QGuiApplication::screens())screen->addItem(s->name(),s->name());
            auto read=[=]{
                auto name=device->property("outputName").toString();
                screen->setCurrentIndex(name.isEmpty()?0:screen->findData(name));
            };
            read();
            QObject::connect(screen,&QComboBox::activated,screen,[=]{
                if(!device->setProperty("outputName",screen->currentData().toString()))
                    QMessageBox::warning(screen,"Drawing area","Could not change the display.");
                read();
            });
        }else{
            option("Tap to click","tapToClick","tapFingerCount");
            option("Tap and drag","tapAndDrag","tapFingerCount");
            option("Keep dragging when I lift my finger","tapDragLock","tapFingerCount");
            option("Disable while typing","disableWhileTyping","supportsDisableWhileTyping");
            option("Natural scrolling","naturalScroll","supportsNaturalScroll");
            option("Middle-click with both buttons","middleEmulation","supportsMiddleEmulation");
            if(device->property("supportsPointerAcceleration").toBool()){
                auto s=new QSlider(Qt::Horizontal);
                s->setRange(-100,100);
                s->setTracking(false);
                s->setAccessibleName("Touchpad speed");
                row(rows,"Pointer speed")->addWidget(s,1);
                s->setValue(qRound(device->property("pointerAcceleration").toDouble()*100));
                QObject::connect(s,&QSlider::valueChanged,s,[=](int v){
                    device->setProperty("pointerAcceleration",v/100.);
                    QSignalBlocker block(s);
                    s->setValue(qRound(device->property("pointerAcceleration").toDouble()*100));
                });
            }
        }
    }
    if(!found)row(rows,pen?"No drawing tablet found":"No touchpad found",
        manager.isValid()?"Connect or enable a device to see its settings.":"The input service is unavailable.");
}
}

namespace panels {
inline void fileTypes(QVBoxLayout *rows){
    auto field=new QLineEdit;
    field->setPlaceholderText("Extension, e.g. .webp");
    field->setAccessibleName("File extension");
    row(rows,"Choose defaults by file type")->addWidget(field);
    auto apps=choice(rows,"Open with",{});
    apps->setMaximumWidth(300);
    auto find=[=]{
        apps->clear();
        apps->setEnabled(false);
        apps->setPlaceholderText("Enter a file extension");
        auto ext=field->text().trimmed();
        if(ext.startsWith('.'))ext.remove(0,1);
        if(ext.isEmpty() || ext.contains('/'))return;
        auto type=QMimeDatabase().mimeTypeForFile("example."+ext,QMimeDatabase::MatchExtension);
        if(!type.isValid() || type.isDefault()){apps->setPlaceholderText("Unknown file type");return;}
        apps->setToolTip(type.name());
        auto preferred=KApplicationTrader::preferredService(type.name());
        for(auto app:KApplicationTrader::queryByMimeType(type.name()))
            apps->addItem(QIcon::fromTheme(app->icon()),app->name(),app->storageId());
        apps->setCurrentIndex(preferred?apps->findData(preferred->storageId()):-1);
        apps->setPlaceholderText(apps->count()?"Choose an app":"No compatible apps");
        apps->setEnabled(apps->count()>0);
    };
    find();
    QObject::connect(field,&QLineEdit::textChanged,field,find);
    QObject::connect(apps,&QComboBox::activated,apps,[=]{
        auto id=apps->currentData().toString();
        auto app=KService::serviceByStorageId(id);
        if(app)KApplicationTrader::setPreferredService(apps->toolTip(),app);
        find();
        if(apps->currentData()!=id)QMessageBox::warning(field,"File type","Could not change the default app.");
    });
}

inline void windowRules(QVBoxLayout *rows){
    KConfig config("kwinrulesrc",KConfig::SimpleConfig);
    auto list=config.group("General").readEntry("Order",QStringList());
    if(list.isEmpty())return;
    auto rules=choice(rows,"Window rules",{});
    rules->setMaximumWidth(300);
    for(auto id:list)if(config.hasGroup(id))
        rules->addItem(config.group(id).readEntry("Description",id),id);
    if(!rules->count())return;
    for(auto [key,title]:QList<QPair<QString,QString>>{{"above","Keep above other windows"},{"skiptaskbar","Hide from taskbar"}}){
        auto box=choice(rows,title,{"Leave unchanged","Always","Never"});
        auto read=[=]{
            Config cfg{"kwinrulesrc",rules->currentData().toString()};
            auto policy=cfg.get(key+"rule",0);
            box->setPlaceholderText("Custom rule");
            box->setCurrentIndex(!policy?0:policy==2?(cfg.get(key,false)?1:2):-1);
        };
        read();
        QObject::connect(rules,&QComboBox::currentIndexChanged,box,read);
        QObject::connect(box,&QComboBox::activated,box,[=](int index){
            KConfig c("kwinrulesrc",KConfig::SimpleConfig);
            auto id=rules->currentData().toString();
            if(!c.hasGroup(id))return;
            auto group=c.group(id);
            if(group.readEntry(key+"rule",0)!=0 && QMessageBox::question(box,title,"Replace this part of the existing rule?")!=QMessageBox::Yes){read();return;}
            group.writeEntry(key+"rule",index?2:0);
            if(index)group.writeEntry(key,index==1);
            if(c.syncNow())reloadKwin();
            else QMessageBox::warning(box,title,"Could not change the window rule.");
            read();
        });
    }
}

inline void permissions(QVBoxLayout *rows){
    auto app=choice(rows,"App permissions",{});
    auto items=sysvoid::probe("/usr/bin/flatpak",{"list","--app","--columns=application,name"});
    for(auto line:items.split('\n',Qt::SkipEmptyParts)){
        auto fields=line.split('\t');
        if(fields.size()==2 && !fields.first().startsWith('-'))app->addItem(fields.last(),fields.first());
    }
    if(!app->count()){app->setPlaceholderText("No Flatpak apps");app->setEnabled(false);return;}
    row(rows,"Personal overrides","Changes apply the next time you open the app. Blocking access can disable features.");
    for(auto [title,kind,name]:QList<std::tuple<QString,QString,QString>>{
        {"Internet and local network","share","network"},{"Audio playback and recording","socket","pulseaudio"}}){
        auto b=toggle(rows,title,false);
        auto read=[=]{
            auto info=sysvoid::probe("/usr/bin/flatpak",{"info","--show-permissions",app->currentData().toString()});
            b->setEnabled(info.contains("[Context]"));
            QString field=kind=="share"?"shared=":"sockets=";
            b->setChecked(false);
            for(auto line:info.split('\n'))if(line.startsWith(field))b->setChecked(line.mid(field.size()).split(';').contains(name));
        };
        read();
        QObject::connect(app,&QComboBox::currentIndexChanged,b,read);
        QObject::connect(b,&QCheckBox::clicked,b,[=](bool on){
            QString flag=on?"--":kind=="share"?"--un":"--no";
            if(on && QMessageBox::question(b,title,"Grant "+app->currentText()+" access to "+title.toLower()+"?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes){read();return;}
            int result=QProcess::execute("/usr/bin/flatpak",{"override","--user",flag+kind+"="+name,app->currentData().toString()});
            read();
            if(result || b->isChecked()!=on)QMessageBox::warning(b,title,"Could not verify the permission change.");
        });
    }
}

inline void network(QVBoxLayout *rows,Action act){
    auto profiles=choice(rows,"Saved connections",{});
    profiles->setMaximumWidth(285);
    auto nm=[](QStringList args){return sysvoid::probe("/usr/bin/nmcli",args,1600);};
    auto list=nm({"-t","-e","no","-f","UUID,TYPE,NAME","connection","show"});
    for(auto item:list.split('\n',Qt::SkipEmptyParts)){
        auto type=item.section(':',1,1);
        if(type.contains("wireless") || type.contains("ethernet"))profiles->addItem(item.section(':',2),item.section(':',0,0));
    }
    if(!profiles->count()){
        profiles->setEnabled(false);
        profiles->setPlaceholderText("No saved Wi-Fi or Ethernet");
    }else{
        auto method=choice(rows,"IPv4",{"Automatic (DHCP)","Manual"});
        auto field=[=](QString title,QString hint){
            auto edit=new QLineEdit;
            edit->setAccessibleName(title);
            edit->setPlaceholderText(hint);
            row(rows,title)->addWidget(edit,1);
            return edit;
        };
        auto ip=field("Address and prefix","192.168.1.20/24");
        auto gateway=field("Gateway","Optional");
        auto dns=field("DNS servers","Automatic or comma-separated IPv4 addresses");
        auto save=new QPushButton("Save for next connection");
        rows->addWidget(save);
        auto enable=[=]{ip->setEnabled(method->currentIndex()==1);gateway->setEnabled(ip->isEnabled());};
        auto query=[=]{return nm({"-g","ipv4.method,ipv4.addresses,ipv4.gateway,ipv4.dns,ipv4.ignore-auto-dns","con","show","uuid",profiles->currentData().toString()});};
        auto read=[=]{
            auto raw=query();
            auto values=raw.split('\n');
            method->setCurrentIndex(QStringList{"auto","manual"}.indexOf(values.value(0)));
            ip->setText(values.value(1));
            gateway->setText(values.value(2));
            dns->setText(values.value(3));
            bool simple=values.size()==5 && method->currentIndex()>=0 && !ip->text().contains(',') &&
                (method->currentIndex()==1 || (ip->text().isEmpty() && gateway->text().isEmpty()));
            save->setProperty("snapshot",raw);
            save->setEnabled(simple);
            save->setText(simple?"Save for next connection":"Use All connection settings for this profile");
            enable();
        };
        read();
        QObject::connect(profiles,&QComboBox::currentIndexChanged,profiles,read);
        QObject::connect(method,&QComboBox::currentIndexChanged,method,enable);
        QObject::connect(save,&QPushButton::clicked,save,[=]{
            auto valid=[](QString value){return QHostAddress(value).protocol()==QAbstractSocket::IPv4Protocol;};
            auto addr=ip->text().trimmed(),gw=gateway->text().trimmed(),servers=dns->text().trimmed();
            bool manual=method->currentIndex()==1;
            auto subnet=QHostAddress::parseSubnet(addr);
            if(manual && (!addr.contains('/') || !valid(addr.section('/',0,0)) || subnet.second<1 || (!gw.isEmpty() && !valid(gw)))){
                QMessageBox::warning(ip,"IPv4","Check the address, prefix and gateway.");return;
            }
            if(!servers.isEmpty())for(auto value:servers.split(','))if(!valid(value.trimmed())){
                QMessageBox::warning(dns,"DNS","Enter IPv4 addresses separated by commas.");return;
            }
            if(QMessageBox::question(save,"Save IPv4 settings","Replace IPv4 and DNS settings for "+profiles->currentText()+" on the next connection?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(query()!=save->property("snapshot").toString() || QProcess::execute("/usr/bin/nmcli",{"--wait","5","con","modify","uuid",profiles->currentData().toString(),
                "ipv4.method",manual?"manual":"auto","ipv4.addresses",manual?addr:QString(),"ipv4.gateway",manual?gw:QString(),
                "ipv4.dns",servers,"ipv4.ignore-auto-dns",servers.isEmpty()?"no":"yes"}))
                QMessageBox::warning(save,"IPv4","Could not save. Check the current connection and permissions.");
            read();
        });
    }
    link(rows,"Add or manage a VPN","pref-connections","kcm_networkmanagement",act);
    for(auto item:list.split('\n',Qt::SkipEmptyParts)){
        if(!QStringList{"vpn","wireguard"}.contains(item.section(':',1,1)))continue;
        auto uuid=item.section(':',0,0);
        auto button=new QPushButton;
        row(rows,item.section(':',2),"VPN")->addWidget(button);
        auto active=[=]{return nm({"-g","UUID","con","show","--active"}).split('\n').contains(uuid);};
        auto read=[=]{button->setText(active()?"Disconnect":"Connect");button->setEnabled(true);};
        read();
        QObject::connect(button,&QPushButton::clicked,button,[=]{
            bool up=active();
            if(up && QMessageBox::question(button,"Disconnect VPN","Traffic may leave the VPN. Continue?")!=QMessageBox::Yes)return;
            auto process=new QProcess(button);
            button->setEnabled(false);
            QObject::connect(process,&QProcess::finished,button,[=](int code){
                read();process->deleteLater();
                if(code)QMessageBox::warning(button,"VPN","Open All connection settings to check the VPN and its credentials.");
            });
            process->start("/usr/bin/nmcli",{"--wait","25","con",up?"down":"up","uuid",uuid});
        });
    }
}
}
