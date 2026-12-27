#pragma once
#include "dashboard.h"
#include "quiet_hours.h"
#include <KConfig>
#include <KConfigGroup>
#include <QDBusInterface>

namespace panels {
using dashboard::Action;
using dashboard::link;
inline QHBoxLayout *row(QVBoxLayout *area,QString label,QString tip={},QString icon={}){
    auto surface=new QFrame;
    surface->setObjectName("settingRow");
    surface->setStyleSheet(QString("QFrame#settingRow {background:%1;border-radius:12px}")
        .arg(lake::dark()?"#394a5b":"#f8fcff"));
    auto line=new QHBoxLayout(surface);
    line->setContentsMargins(16,11,16,11);
    if(!icon.isEmpty())line->addWidget(new lake::IconLabel(lake::icon(icon),24));
    auto title=new QLabel(label.toHtmlEscaped()+(tip.isEmpty()?"":"<br><span style='font-size:13px'>"+tip.toHtmlEscaped()+"</span>"));
    title->setWordWrap(true);
    line->addWidget(title,1);
    area->addWidget(surface);
    return line;
}
inline QCheckBox *toggle(QVBoxLayout *rows,QString name,bool value,QString detail={},QString icon={}){
    auto b=new QCheckBox;
    b->setAccessibleName(name);
    b->setChecked(value);
    auto show=[b](bool on){b->setText(on?"On":"Off");};
    show(value);
    b->setLayoutDirection(Qt::RightToLeft);
    b->setStyleSheet(QString("QCheckBox::indicator{width:34px;height:18px;border-radius:10px;border:2px solid #839ba5;background:#71818a} QCheckBox::indicator:checked{background:%1;border:2px solid %1}").arg(lake::accent()));
    QObject::connect(b,&QCheckBox::toggled,b,show);
    row(rows,name,detail,icon)->addWidget(b);
    return b;
}
inline QComboBox *choice(QVBoxLayout *rows,QString label,QStringList options){
    auto box=new QComboBox;
    box->setAccessibleName(label);
    box->addItems(options);
    row(rows,label)->addWidget(box);
    return box;
}
inline void reloadKwin(){
    QDBusInterface("org.kde.KWin","/KWin","org.kde.KWin").asyncCall("reconfigure");
}
inline void night(QVBoxLayout *rows,Action act){
    KConfig cfg("kwinrc",KConfig::SimpleConfig),clock("knighttimerc",KConfig::SimpleConfig);
    auto g=cfg.group("NightColor");
    auto active=toggle(rows,"Night light",g.readEntry("Active",false),"Use warmer colors after dark","pref-night");
    auto strength=row(rows,"Strength");
    auto percent=new QLabel;
    auto slider=new QSlider(Qt::Horizontal);
    slider->setAccessibleName("Strength");
    slider->setRange(0,100);
    auto nightK=new QSpinBox;
    auto dayK=new QSpinBox;
    for(auto spin:{nightK,dayK}){
        spin->setRange(1000,6500);
        spin->setSingleStep(100);
        spin->setSuffix(" K");
        spin->setKeyboardTracking(false);
    }
    nightK->setValue(g.readEntry("NightTemperature",4500));
    slider->setValue(qRound((6500-nightK->value())/55.0));
    slider->setMinimumWidth(170);
    strength->addWidget(percent);
    strength->addWidget(slider);
    auto schedule=choice(rows,"Schedule night light",{"All day","Set hours","Sunset to sunrise"});
    auto mode=g.readEntry("Mode",QString("DarkLight"));
    auto source=clock.group("General").readEntry("Source",QString("Location"));
    schedule->setCurrentIndex(mode=="Constant" || mode=="0"?0:source=="Times" || source=="1"?1:2);
    auto hours=new QWidget;
    auto line=new QHBoxLayout(hours);
    auto start=new QTimeEdit(clock.group("Times").readEntry("SunsetStart",QTime(18,0)));
    auto end=new QTimeEdit(clock.group("Times").readEntry("SunriseStart",QTime(6,0)));
    for(auto time:{start,end}){
        time->setDisplayFormat("h:mm AP");
        line->addWidget(new QLabel(time==start?"Turn on":"Turn off"));
        line->addWidget(time);
    }
    rows->addWidget(hours);
    auto day=toggle(rows,"Warmer during the day",g.readEntry("DayTemperature",6500)<6500,"Use a gentler tint during daylight hours");
    dayK->setValue(day->isChecked()?g.readEntry("DayTemperature",5500):5500);
    auto advanced=new QPushButton("Color temperature");
    advanced->setCheckable(true);
    rows->addWidget(advanced);
    auto temperatures=new QWidget;
    auto form=new QFormLayout(temperatures);
    form->addRow("Night temperature",nightK);
    form->addRow("Day temperature",dayK);
    rows->addWidget(temperatures);
    temperatures->hide();
    QObject::connect(advanced,&QPushButton::toggled,temperatures,&QWidget::setVisible);
    auto refresh=[=]{
        percent->setText(QString::number(slider->value())+"%");
        slider->setEnabled(active->isChecked());
        schedule->setEnabled(active->isChecked());
        hours->setVisible(active->isChecked() && schedule->currentIndex()==1);
        day->setEnabled(active->isChecked() && schedule->currentIndex()!=0);
        nightK->setEnabled(active->isChecked());
        dayK->setEnabled(day->isEnabled() && day->isChecked());
    };
    refresh();
    auto save=[=]{
        refresh();
        KConfig k("kwinrc",KConfig::SimpleConfig),c("knighttimerc",KConfig::SimpleConfig);
        auto n=k.group("NightColor");
        auto notify=KConfigBase::Notify;
        n.writeEntry("Active",active->isChecked(),notify);
        n.writeEntry("Mode",schedule->currentIndex()?"DarkLight":"Constant",notify);
        n.writeEntry("NightTemperature",nightK->value(),notify);
        n.writeEntry("DayTemperature",day->isChecked()?dayK->value():6500,notify);
        if(schedule->currentIndex())c.group("General").writeEntry("Source",schedule->currentIndex()==1?"Times":"Location",notify);
        if(schedule->currentIndex()==1){
            c.group("Times").writeEntry("SunsetStart",start->time(),notify);
            c.group("Times").writeEntry("SunriseStart",end->time(),notify);
        }
        if(!c.syncNow() || !k.syncNow())QMessageBox::warning(active,"Night light","Could not save these settings.");
        else reloadKwin();
    };
    for(auto b:{active,day})QObject::connect(b,&QCheckBox::clicked,b,save);
    slider->setTracking(false);
    QObject::connect(slider,&QSlider::valueChanged,slider,[=](int value){
        QSignalBlocker block(nightK);
        nightK->setValue(6500-value*55);
        save();
    });
    QObject::connect(nightK,&QSpinBox::valueChanged,nightK,[=](int value){
        QSignalBlocker block(slider);
        slider->setValue(qRound((6500-value)/55.0));
        save();
    });
    QObject::connect(dayK,&QSpinBox::valueChanged,dayK,save);
    QObject::connect(schedule,&QComboBox::activated,schedule,save);
    for(auto t:{start,end})QObject::connect(t,&QTimeEdit::editingFinished,t,save);
    link(rows,"Location and transition timing","pref-time","kcm_nighttime",act);
}
inline QJsonArray outputs(){
    return QJsonDocument::fromJson(sysvoid::probe("/usr/bin/kscreen-doctor",{"-j"},3000).toUtf8())["outputs"].toArray();
}
inline QString resolution(QJsonObject m){
    auto s=m["size"].toObject();
    return QString("%1 × %2").arg(s["width"].toInt()).arg(s["height"].toInt());
}
inline void screens(QVBoxLayout *rows,Action act){
    auto preview=new QFrame;
    preview->setObjectName("monitors");
    preview->setStyleSheet(QString("QFrame#monitors {background:%1;border-radius:12px} QPushButton:checked{border:2px solid %2;border-radius:8px}").arg(lake::dark()?"#2d3844":"#d8e8ef",lake::accent()));
    auto strip=new QHBoxLayout(preview);
    preview->setMinimumHeight(126);
    rows->addWidget(preview);
    auto commands=new QHBoxLayout;
    rows->addLayout(commands);
    auto state=new QLabel("Detecting displays…");
    state->setWordWrap(true);
    commands->addWidget(state,1);
    link(commands,"Identify and arrange","pref-arrange","kcm_kscreen",act);
    auto detect=new QPushButton("Detect");
    commands->addWidget(detect);
    auto holder=new QWidget;
    auto grid=new QGridLayout(holder);
    grid->setContentsMargins(0,0,0,0);
    rows->addWidget(holder);
    auto left=new QVBoxLayout,right=new QVBoxLayout;
    grid->addLayout(left,0,0);
    grid->addLayout(right,0,1);
    auto res=choice(left,"Resolution",{});
    auto scale=choice(left,"Scale",{});
    auto rotation=choice(left,"Orientation",{"Landscape","Portrait left","Landscape flipped","Portrait right"});
    auto rate=choice(right,"Refresh rate",{});
    auto placement=choice(right,"Position",{"Keep current layout","Left of other display","Right of other display","Above other display","Below other display"});
    auto apply=new QPushButton("Preview changes");
    right->addWidget(apply);
    right->addStretch();
    auto group=new QButtonGroup(preview);
    auto watcher=new QFutureWatcher<QJsonArray>(preview);
    auto load=[=]{
        if(watcher->isRunning())return;
        detect->setEnabled(false);
        holder->setEnabled(false);
        watcher->setFuture(QtConcurrent::run(outputs));
    };
    auto rates=[=]{
        rate->clear();
        auto o=res->property("output").toJsonObject();
        for(auto mode:o["modes"].toArray()){
            auto m=mode.toObject();
            if(resolution(m)!=res->currentText())continue;
            auto id=m["id"].toVariant().toString();
            if(id.isEmpty())continue;
            rate->addItem(QString::number(m["refreshRate"].toDouble(),'f',2)+" Hz",id);
            if(id==o["currentModeId"].toVariant().toString())rate->setCurrentIndex(rate->count()-1);
        }
        apply->setEnabled(rate->count()>0 && !o["currentModeId"].toVariant().toString().isEmpty());
    };
    QObject::connect(res,&QComboBox::activated,res,rates);
    QObject::connect(detect,&QPushButton::clicked,detect,load);
    QObject::connect(watcher,&QFutureWatcherBase::finished,preview,[=]{
        detect->setEnabled(true);
        for(auto b:group->buttons()){group->removeButton(b);delete b;}
        int i=0;
        for(auto value:watcher->result()){
            auto o=value.toObject();
            if(!o["enabled"].toBool() || !o["connected"].toBool())continue;
            auto b=new QPushButton(QString::number(++i)+"\n"+o["name"].toString());
            b->setMinimumHeight(86);
            b->setMaximumWidth(210);
            b->setCheckable(true);
            group->addButton(b);
            strip->addWidget(b);
            QObject::connect(b,&QPushButton::clicked,b,[=]{
                placement->setCurrentIndex(0);
                placement->setEnabled(false);
                QList<QJsonObject> others;
                for(auto entry:watcher->result()){
                    auto second=entry.toObject();
                    if(second["enabled"].toBool() && second["connected"].toBool() && second["name"]!=o["name"])others<<second;
                }
                if(others.size()==1 && !others.first()["replicationSource"].toInt() && !o["replicationSource"].toInt()){
                    placement->setProperty("second",others.first());
                    placement->setEnabled(true);
                }
                res->clear();
                res->setProperty("output",o);
                for(auto v:o["modes"].toArray()){
                    auto m=v.toObject();
                    auto label=resolution(m);
                    if(res->findText(label)<0)res->addItem(label);
                    if(m["id"].toVariant()==o["currentModeId"].toVariant())res->setCurrentText(label);
                }
                rates();
                scale->clear();
                for(int p=75;p<=300;p+=25)scale->addItem(QString::number(p)+"%",p/100.);
                auto s=o["scale"].toDouble(1);
                if(scale->findData(s)<0)scale->addItem(QString::number(s*100)+"%",s);
                scale->setCurrentIndex(scale->findData(s));
                rotation->setCurrentIndex(QList<int>{1,2,4,8}.indexOf(o["rotation"].toInt(1)));
                holder->setEnabled(!o["replicationSource"].toInt() && rotation->currentIndex()>=0);
            });
            if(i==1)b->click();
        }
        holder->setVisible(i>0);
        state->setText(i?"Select a display. Changes revert after 15 seconds unless you keep them.":"No active display detected. Check advanced display settings.");
    });
    QObject::connect(apply,&QPushButton::clicked,apply,[=]{
        const auto o=res->property("output").toJsonObject();
        const auto prefix="output."+o["name"].toString()+".";
        const QStringList turns{"none","left","inverted","right"};
        auto args=[&](QString mode,double s,int r){
            return QStringList{prefix+"mode."+mode,prefix+"scale."+QString::number(s),prefix+"rotation."+turns.at(r)};
        };
        auto rollback=args(o["currentModeId"].toVariant().toString(),o["scale"].toDouble(1),QList<int>{1,2,4,8}.indexOf(o["rotation"].toInt(1)));
        auto changes=args(rate->currentData().toString(),scale->currentData().toDouble(),rotation->currentIndex());
        const auto position=placement->currentIndex();
        if(position && placement->isEnabled()){
            auto second=placement->property("second").toJsonObject();
            auto otherPrefix="output."+second["name"].toString()+".position.";
            auto coords=[](QJsonObject d){
                auto pos=d["pos"].toObject();
                return QString::number(pos["x"].toInt())+","+QString::number(pos["y"].toInt());
            };
            auto size=[](QJsonObject d,QString mode,int turn,double factor){
                for(auto value:d["modes"].toArray()){
                    auto item=value.toObject();
                    if(item["id"].toVariant().toString()!=mode || factor<=0)continue;
                    auto s=item["size"].toObject();
                    QSize extent(qRound(s["width"].toInt()/factor),qRound(s["height"].toInt()/factor));
                    return turn==2 || turn==8 ? extent.transposed() : extent;
                }
                return QSize();
            };
            auto firstSize=size(o,rate->currentData().toString(),1<<rotation->currentIndex(),scale->currentData().toDouble());
            auto secondSize=size(second,second["currentModeId"].toVariant().toString(),second["rotation"].toInt(),second["scale"].toDouble(1));
            if(firstSize.isEmpty() || secondSize.isEmpty() || !o["pos"].isObject() || !second["pos"].isObject()){
                QMessageBox::warning(apply,"Position","Use Identify and arrange for this display configuration.");return;
            }
            bool first=position==1 || position==3;
            auto extent=first?firstSize:secondSize;
            auto offset=position<=2?QString::number(extent.width())+",0":"0,"+QString::number(extent.height());
            changes<<prefix+"position."+(first?QString("0,0"):offset)<<otherPrefix+(first?offset:QString("0,0"));
            rollback<<prefix+"position."+coords(o)<<otherPrefix+coords(second);
            if(watcher->result()!=outputs()){load();return;}
        }
        if(changes==rollback)return;
        bool current=false;
        for(auto item:outputs()){
            auto now=item.toObject();
            if(now["name"]!=o["name"])continue;
            current=now["currentModeId"]==o["currentModeId"] && now["rotation"]==o["rotation"] &&
                    now["scale"]==o["scale"] && now["enabled"].toBool();
        }
        if(!current){load();return;}
        auto run=[](QStringList args){return QProcess::execute("/usr/bin/kscreen-doctor",args)==0;};
        if(!run(changes)){run(rollback);QMessageBox::warning(apply,"Display","The selected settings could not be applied.");load();return;}
        QMessageBox confirm(QMessageBox::Question,"Display","Keep these display settings?",QMessageBox::Yes|QMessageBox::No,apply);
        confirm.setDefaultButton(QMessageBox::No);
        QTimer::singleShot(15000,&confirm,&QDialog::reject);
        if(confirm.exec()!=QMessageBox::Yes && !run(rollback))QMessageBox::warning(apply,"Display","Could not restore the previous settings. Open Advanced display.");
        load();
    });
    holder->hide();
    load();
    rows->addWidget(new QLabel("<b>Brightness and color</b>"));
}
}
#include <Sonnet/Settings>
namespace panels {
struct Config {
    QString file,group;
    template<class T> T get(QString key,T fallback) const{
        KConfig cfg(file,KConfig::SimpleConfig);
        return cfg.group(group).readEntry(key,fallback);
    }
    template<class T> bool put(QString key,T value,QWidget *owner) const{
        KConfig cfg(file,KConfig::SimpleConfig);
        auto g=cfg.group(group);
        if(!g.isEntryImmutable(key)){
            g.writeEntry(key,value,KConfigBase::Notify);
            if(cfg.syncNow())return true;
        }
        QMessageBox::warning(owner,"Settings","Could not save this change. Check the permissions on "+file+".");
        return false;
    }
    void option(QVBoxLayout *area,QString label,QString key,bool initial)const{
        auto b=toggle(area,label,get(key,initial));
        QObject::connect(b,&QCheckBox::clicked,b,[cfg=*this,key,b](bool on){
            if(!cfg.put(key,on,b))b->setChecked(!on);
        });
    }
    void duration(QVBoxLayout *area,QString label,QString key,int initial,int unit,QList<int> values)const{
        int current=get(key,initial);
        if(!values.contains(current)){values.append(current);std::sort(values.begin(),values.end());}
        auto c=choice(area,label,{});
        for(int value:values)c->addItem(value?QString::number(value/double(unit))+" seconds":"Immediately",value);
        c->setCurrentIndex(values.indexOf(current));
        QObject::connect(c,&QComboBox::activated,c,[cfg=*this,c,key,initial]{
            if(!cfg.put(key,c->currentData().toInt(),c))c->setCurrentIndex(c->findData(cfg.get(key,initial)));
        });
    }
};
inline void notifications(QVBoxLayout *area){
    QSettings prefs("sysvoid-os","quiet");
    auto daily=toggle(area,"Quiet hours",prefs.value("enabled",false).toBool(),"Pause alerts every day, including overnight.","pref-bell");
    auto hours=row(area,"Schedule");
    auto start=new QTimeEdit(prefs.value("start",QTime(22,0)).toTime());
    auto end=new QTimeEdit(prefs.value("end",QTime(7,0)).toTime());
    for(auto edit:{start,end}){
        edit->setDisplayFormat("h:mm AP");
        edit->setAccessibleName(edit==start?"Quiet hours start":"Quiet hours end");
        hours->addWidget(edit);
        if(edit==start)hours->addWidget(new QLabel("to"));
    }
    auto save=new QPushButton("Save schedule");
    hours->addWidget(save);
    auto commit=[=]{
        QSettings p("sysvoid-os","quiet");
        if(daily->isChecked() && start->time()==end->time()){
            daily->setChecked(p.value("enabled",false).toBool());
            QMessageBox::warning(save,"Quiet hours","Choose different start and end times.");return;
        }
        p.setValue("enabled",daily->isChecked());
        p.setValue("start",start->time());
        p.setValue("end",end->time());
        p.remove("skip");
        p.sync();
        quiet::update();
    };
    QObject::connect(save,&QPushButton::clicked,save,commit);
    QObject::connect(daily,&QCheckBox::clicked,daily,commit);
    Config d{"plasmanotifyrc","DoNotDisturb"},n{"plasmanotifyrc","Notifications"};
    auto until=d.get("Until",QDateTime());
    auto quiet=toggle(area,"Do not disturb",until>QDateTime::currentDateTime(),"Pause noncritical alerts for one hour","pref-bell");
    QObject::connect(quiet,&QCheckBox::clicked,quiet,[=](bool on){
        if(!d.put("Until",on?QDateTime::currentDateTime().addSecs(3600):QDateTime(),quiet))quiet->setChecked(!on);
    });
    auto tick=new QTimer(quiet);
    QObject::connect(tick,&QTimer::timeout,quiet,[=]{quiet->setChecked(d.get("Until",QDateTime())>QDateTime::currentDateTime());});
    tick->start(30000);
    d.option(area,"Silence alerts while sharing the screen","WhenScreenSharing",true);
    d.option(area,"Silence alerts in full screen","WhenFullscreen",true);
    Config{"plasmanotifyrc","Badges"}.option(area,"Show badges on taskbar apps","InTaskManager",true);
    n.duration(area,"Show notification banners for","PopupTimeout",5000,1000,{5000,7000,15000,30000,60000});
    auto corners=choice(area,"Banner position",{"Near notifications","Top left","Top center","Top right","Bottom left","Bottom center","Bottom right"});
    QStringList names{"CloseToWidget","TopLeft","TopCenter","TopRight","BottomLeft","BottomCenter","BottomRight"};
    corners->setCurrentIndex(names.indexOf(n.get("PopupPosition",names.first())));
    QObject::connect(corners,&QComboBox::activated,corners,[=](int i){n.put("PopupPosition",names.at(i),corners);});
}
inline void lock(QVBoxLayout *rows,Action act){
    Config d{"kscreenlockerrc","Daemon"};
    auto timeout=choice(rows,"Lock the screen after",{"Never"});
    double minutes=d.get("Timeout",5.);
    QList<double> times{1,2,3,5,10,15,30,60};
    if(!times.contains(minutes))times<<minutes;
    for(double m:times)timeout->addItem(QString::number(m)+(m==1?" minute":" minutes"),m);
    timeout->setCurrentIndex(d.get("Autolock",true)?times.indexOf(minutes)+1:0);
    QObject::connect(timeout,&QComboBox::activated,timeout,[=](int i){
        if(i && !d.put("Timeout",timeout->currentData().toDouble(),timeout))return;
        d.put("Autolock",i!=0,timeout);
    });
    d.option(rows,"Lock after waking from sleep","LockOnResume",true);
    d.duration(rows,"Ask for the password","LockGrace",5,1,{0,5,10,15,30,60});
    link(rows,"Lock screen picture","pref-screen","@Lock screen",act);
    link(rows,"Screen saver","pref-sleep","@Screen saver",act);
    link(rows,"Advanced locking options","pref-lock","kcm_screenlocker",act);
}
inline void typing(QVBoxLayout *rows,Action act){
    auto s=new Sonnet::Settings(rows->parentWidget());
    auto bind=[=](QString name,bool checked,auto setter){
        auto b=toggle(rows,name,checked);
        QObject::connect(b,&QCheckBox::clicked,b,[=](bool value){(s->*setter)(value);s->save();});
    };
    bind("Check spelling",s->checkerEnabledByDefault(),&Sonnet::Settings::setCheckerEnabledByDefault);
    bind("Check as I type",s->backgroundCheckerEnabled(),&Sonnet::Settings::setBackgroundCheckerEnabled);
    bind("Ignore words in capitals",s->skipUppercase(),&Sonnet::Settings::setSkipUppercase);
    link(rows,"Spelling language and dictionaries","pref-spell","kcm_spellchecking",act);
    auto line=row(rows,"Your dictionary","Ignore these words in applications that use Sonnet.");
    auto edit=new QLineEdit;
    edit->setPlaceholderText("Type a word");
    edit->setMaxLength(100);
    line->addWidget(edit);
    auto add=new QPushButton("Add");
    line->addWidget(add);
    auto list=new QListWidget;
    list->addItems(s->currentIgnoreList());
    list->setMinimumHeight(120);
    rows->addWidget(list);
    auto remove=new QPushButton("Remove selected word");
    rows->addWidget(remove);
    auto save=[=]{
        QStringList words;
        for(int i=0;i<list->count();++i)words<<list->item(i)->text();
        s->setCurrentIgnoreList(words);s->save();
    };
    QObject::connect(edit,&QLineEdit::returnPressed,add,&QPushButton::click);
    QObject::connect(add,&QPushButton::clicked,add,[=]{
        auto word=edit->text().trimmed();
        if(word.isEmpty() || !list->findItems(word,Qt::MatchFixedString).isEmpty())return;
        list->addItem(word);edit->clear();save();
    });
    QObject::connect(remove,&QPushButton::clicked,remove,[=]{
        if(list->currentRow()>=0){delete list->takeItem(list->currentRow());save();}
    });
}
inline void extras(QString page,QVBoxLayout *rows,Action act){
    if(page=="Notifications")notifications(rows);
    else if(page=="Screen lock")lock(rows,act);
    else if(page=="Lock screen"){
        auto image=new QLabel;
        auto current=Config{"kscreenlockerrc","Greeter"}.get("WallpaperPlugin",QString());
        QString url;
        KConfig cfg("kscreenlockerrc",KConfig::SimpleConfig);
        url=cfg.group("Greeter").group("Wallpaper").group(current).group("General").readEntry("Image",QString());
        auto file=QUrl(url).toLocalFile();
        if(current=="com.sysvoid.northernwatch")file="/usr/share/sysvoid-os/previews/night.png";
        if(!file.isEmpty() && QFileInfo(file).isFile()){
            QImageReader reader(file);
            reader.setScaledSize(reader.size().scaled(440,220,Qt::KeepAspectRatio));
            image->setPixmap(QPixmap::fromImage(reader.read()));
        }else image->setText("Lock screen picture");
        rows->addWidget(image,0,Qt::AlignHCenter);
        link(rows,"Choose the picture behind the clock","photos","kcm_screenlocker",act);
        link(rows,"Screen lock","pref-lock","@Screen lock",act);
        link(rows,"Northern Watch","pref-sleep","@Screen saver",act);
    }else if(page=="Typing")typing(rows,act);
    else if(page=="Date and time"){
        dashboard::intro("Time and language",rows,act);
        QDBusInterface clock("org.freedesktop.timedate1","/org/freedesktop/timedate1","org.freedesktop.timedate1",QDBusConnection::systemBus());
        auto ntp=toggle(rows,"Set time automatically",clock.property("NTP").toBool());
        ntp->setEnabled(clock.property("CanNTP").toBool());
        QObject::connect(ntp,&QCheckBox::clicked,ntp,[ntp](bool on){
            auto call=QDBusMessage::createMethodCall("org.freedesktop.timedate1","/org/freedesktop/timedate1","org.freedesktop.timedate1","SetNTP");
            call<<on<<true;
            call.setInteractiveAuthorizationAllowed(true);
            auto job=new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call),ntp);
            ntp->setEnabled(false);
            QObject::connect(job,&QDBusPendingCallWatcher::finished,ntp,[=]{
                ntp->setEnabled(true);
                if(job->isError()){ntp->setChecked(!on);QMessageBox::warning(ntp,"Automatic time",job->error().message());}
                job->deleteLater();
            });
        });
        link(rows,"Time zone and manual date and time","calendar","kcm_clock",act);
        link(rows,"Regional clock format","pref-format","@Language and region",act);
    }else if(page=="Language and region"){
        QLocale locale;
        row(rows,"Display language",locale.nativeLanguageName(),"pref-layouts");
        row(rows,"Regional format",locale.nativeTerritoryName(),"pref-format");
        row(rows,"Short date",locale.toString(QDate::currentDate(),QLocale::ShortFormat));
        row(rows,"Long date",locale.toString(QDate::currentDate(),QLocale::LongFormat));
        row(rows,"Time",locale.toString(QTime::currentTime(),QLocale::ShortFormat));
        row(rows,"Money",locale.toCurrencyString(1234.56));
        row(rows,"Numbers",locale.toString(1234567.89,'f',2));
        row(rows,"First day of the week",locale.dayName(locale.firstDayOfWeek()));
        link(rows,"Keyboard","pref-keyboard","@Keyboard",act);
    }else if(page=="Keyboard"){
        auto input=new QLineEdit;
        input->setPlaceholderText("Try it here");
        input->setClearButtonEnabled(true);
        row(rows,"Keys","Hold a key to test how fast it repeats.","pref-keyboard")->addWidget(input,1);
        Config k{"kcminputrc","Keyboard"};
        auto num=choice(rows,"Num Lock when you sign in",{"On","Off","Leave unchanged"});
        num->setCurrentIndex(k.get("NumLock",2));
        QObject::connect(num,&QComboBox::activated,num,[=](int i){k.put("NumLock",i,num);});
        link(rows,"Typing and spelling","pref-spell","@Typing",act);
        link(rows,"Typing methods","pref-type","kcm_virtualkeyboard",act);
    }else if(page=="Bluetooth"){
        auto devices=QDir("/sys/class/bluetooth").entryList({"hci*"},QDir::Dirs|QDir::NoDotAndDotDot);
        if(devices.isEmpty())row(rows,"No Bluetooth adapter detected","Connect an adapter to pair a device.","pref-bluetooth");
        else{
            for(QString device:devices){
                auto path="/org/bluez/"+device;
                QDBusInterface adapter("org.bluez",path,"org.bluez.Adapter1",QDBusConnection::systemBus());
                if(!adapter.isValid())continue;
                auto power=toggle(rows,"Bluetooth",adapter.property("Powered").toBool(),adapter.property("Alias").toString(),"pref-bluetooth");
                QObject::connect(power,&QCheckBox::clicked,power,[=](bool on){
                    QDBusInterface target("org.bluez",path,"org.bluez.Adapter1",QDBusConnection::systemBus());
                    if(!target.setProperty("Powered",on)){power->setChecked(!on);QMessageBox::warning(power,"Bluetooth","Could not change the adapter state.");}
                });
            }
            link(rows,"Add a device","pref-bluetooth","bluedevil-wizard",act);
        }
        link(rows,"Devices and connections","pref-devices","kcm_bluetooth",act);
    }else if(page=="Multitasking"){
        Config w{"kwinrc","Windows"};
        for(auto pair:QList<QPair<QString,QString>>{{"Snap windows","ElectricBorderTiling"},{"Maximize at the top edge","ElectricBorderMaximize"}}){
            auto b=toggle(rows,pair.first,w.get(pair.second,true));
            QObject::connect(b,&QCheckBox::clicked,b,[=](bool on){
                if(w.put(pair.second,on,b))reloadKwin();
                else b->setChecked(!on);
            });
        }
        auto delay=choice(rows,"Hot corner delay",{"Instant","Short","Long"});
        auto values=QList<int>{0,75,500};
        int current=w.get("ElectricBorderDelay",75);
        if(!values.contains(current)){values<<current;delay->addItem(QString::number(current)+" ms");}
        delay->setCurrentIndex(values.indexOf(current));
        QObject::connect(delay,&QComboBox::activated,delay,[=](int i){
            if(w.put("ElectricBorderDelay",values.at(i),delay))reloadKwin();
        });
    }else if(page=="Power and battery"){
        auto ctl="/usr/bin/powerprofilesctl";
        auto profile=sysvoid::probe(ctl,{"get"},1300);
        auto available=sysvoid::probe(ctl,{"list"},1300);
        if(!profile.isEmpty()){
            auto profiles=choice(rows,"Power mode",{});
            for(auto pair:QList<QPair<QString,QString>>{{"Best power efficiency","power-saver"},{"Balanced","balanced"},{"Best performance","performance"}})
                if(available.contains(pair.second+":"))profiles->addItem(pair.first,pair.second);
            profiles->setCurrentIndex(profiles->findData(profile));
            QObject::connect(profiles,&QComboBox::activated,profiles,[=]{
                if(QProcess::execute(ctl,{"set",profiles->currentData().toString()})!=0){
                    profiles->setCurrentIndex(profiles->findData(sysvoid::probe(ctl,{"get"})));
                    QMessageBox::warning(profiles,"Power mode","The requested power profile is unavailable.");
                }
            });
        }

    }else if(page=="On-screen keyboard"){
        link(rows,"Typing and spelling","pref-spell","@Typing",act);
    }else if(page=="Touchpad"){
        link(rows,"Mouse and pointer options","pref-mouse","@Mouse",act);
    }else if(page=="App permissions"){
        dashboard::asyncLabel(rows,[]{
            auto apps=sysvoid::probe("/usr/bin/flatpak",{"list","--app","--columns=name"});
            return apps.isEmpty()?QString("No Flatpak applications reported."):QString("Applications with sandbox permissions\\n")+apps;
        });
    }else if(page=="Colors"){
        dashboard::personal(rows,act);
        link(rows,"Color schemes and contrast","pref-colors","kcm_colors",act);
    }else if(page=="Startup"){
        QDir folder(QDir::homePath()+"/.config/autostart");
        for(auto file:folder.entryList({"*.desktop"},QDir::Files)){
            QSettings entry(folder.filePath(file),QSettings::IniFormat);
            entry.beginGroup("Desktop Entry");
            row(rows,entry.value("Name",file).toString(),entry.value("Hidden",false).toBool()?"Disabled":"Starts at sign-in","pref-startup");
        }
        link(rows,"Add, remove or change startup applications","pref-startup","kcm_autostart",act);
    }else if(page=="Printers and scanners"){
        dashboard::asyncLabel(rows,[]{
            auto list=sysvoid::probe("/usr/bin/lpstat",{"-p","-d"},2500);
            return list.isEmpty()?QString("No printers reported by the print service."):list;
        });
    }else if(page=="Default apps"){
        for(auto type:QStringList{"x-scheme-handler/https","x-scheme-handler/mailto","inode/directory","application/pdf"}){
            auto b=new QPushButton;
            auto name=type.endsWith("https")?"Browser":type.endsWith("mailto")?"Mail":type.startsWith("inode")?"File Explorer":"PDF documents";
            auto current=QSettings(QDir::homePath()+"/.config/mimeapps.list",QSettings::IniFormat).value("Default Applications/"+type).toStringList().value(0).section(';',0,0);
            auto path=current.isEmpty()?QString():QStandardPaths::locate(QStandardPaths::ApplicationsLocation,current);
            auto title=path.isEmpty()?QString():QSettings(path,QSettings::IniFormat).value("Desktop Entry/Name").toString();
            b->setText(title.isEmpty()?"Choose":title);
            row(rows,name)->addWidget(b);
            QObject::connect(b,&QPushButton::clicked,b,[=]{act(type=="application/pdf"?"kcm_filetypes":"kcm_componentchooser");});
        }
    }
}
}
