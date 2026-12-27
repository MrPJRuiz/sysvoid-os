#pragma once
#include "dashboard.h"
#include "quiet_hours.h"
#include <KConfig>
#include <KApplicationTrader>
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
class MonitorButton final : public QPushButton {
    QPoint origin;
public:
    using QPushButton::QPushButton;
    std::function<void(int)> place;
    void mousePressEvent(QMouseEvent *e) override{
        origin=e->globalPosition().toPoint();
        QPushButton::mousePressEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e) override{
        auto delta=e->globalPosition().toPoint()-origin;
        if(e->button()==Qt::LeftButton && delta.manhattanLength()>30 && place){
            setDown(false);
            click();
            place(qAbs(delta.x())>qAbs(delta.y())?(delta.x()<0?1:2):(delta.y()<0?3:4));
            e->accept();
            return;
        }
        QPushButton::mouseReleaseEvent(e);
    }
};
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
    auto placement=choice(right,"Position",{"Keep current layout","Left of other display","Right of other display","Above other display","Below other display","Mirror other display"});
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
            auto b=new MonitorButton(QString::number(++i)+"\n"+o["name"].toString());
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
                if(others.size()==1 && !others.first()["replicationSource"].toInt()){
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
                holder->setEnabled((!o["replicationSource"].toInt() || placement->isEnabled()) && rotation->currentIndex()>=0);
            });
            b->place=[=](int direction){
                if(placement->isEnabled())placement->setCurrentIndex(direction);
            };
            if(i==1)b->click();
        }
        holder->setVisible(i>0);
        if(i==2)for(auto b:group->buttons()){
            b->setToolTip("Drag left, right, up or down to set Position, then preview.");
            b->setCursor(Qt::OpenHandCursor);
        }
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
            auto original=o["replicationSource"].toInt()?second["name"].toString():QString("none");
            rollback<<prefix+"mirror."+original;
            changes<<prefix+"mirror."+(position==5?second["name"].toString():QString("none"));
            bool first=position==1 || position==3;
            auto extent=first?firstSize:secondSize;
            auto offset=position<=2?QString::number(extent.width())+",0":"0,"+QString::number(extent.height());
            if(position!=5)changes<<prefix+"position."+(first?QString("0,0"):offset)<<otherPrefix+(first?offset:QString("0,0"));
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
    d.option(area,"Silence alerts when screens are mirrored","WhenScreensMirrored",true);
    n.option(area,"Let urgent notifications through","CriticalInDndMode",true);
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
inline void defaultApps(QVBoxLayout *rows){
    struct Category {QString title,detail,icon; QStringList types;};
    const QList<Category> categories{
        {"Web browser","Opens web links","pref-adapter",{"x-scheme-handler/https","x-scheme-handler/http","text/html"}},
        {"Email","Opens email addresses","pref-apps",{"x-scheme-handler/mailto"}},
        {"Pictures","Photos and other images","photos",{"image/jpeg","image/png","image/webp","image/gif","image/bmp","image/avif"}},
        {"Music","Songs and other audio","pref-sound",{"audio/mpeg","audio/flac","audio/ogg","audio/x-wav","audio/mp4"}},
        {"Videos","Films and clips","pref-display",{"video/mp4","video/webm","video/x-matroska","video/mpeg","video/quicktime"}},
        {"PDF documents","Opens PDF files","pref-text",{"application/pdf"}},
        {"Text files","Plain text and notes","pref-text",{"text/plain"}},
        {"Files and folders","Opens folders","files",{"inode/directory"}}
    };
    for(const auto &category:categories){
        auto box=new QComboBox;
        box->setAccessibleName(category.title);
        box->setMaximumWidth(260);
        auto primary=category.types.first();
        auto services=KApplicationTrader::queryByMimeType(primary);
        auto preferred=KApplicationTrader::preferredService(primary);
        for(const auto &service:services)
            box->addItem(QIcon::fromTheme(service->icon()),service->name(),service->storageId());
        box->setPlaceholderText(services.isEmpty()?"No app available":"Choose an app");
        box->setEnabled(!services.isEmpty());
        box->setCurrentIndex(preferred?box->findData(preferred->storageId()):-1);
        row(rows,category.title,category.detail,category.icon)->addWidget(box);
        QObject::connect(box,&QComboBox::activated,box,[=](int i){
            const auto app=services.at(i);
            QStringList failed;
            for(const auto &type:category.types){
                if(type!=primary && !app->hasMimeType(type))continue;
                KApplicationTrader::setPreferredService(type,app);
                auto selected=KApplicationTrader::preferredService(type);
                if(!selected || selected->storageId()!=app->storageId())failed<<type;
            }
            if(!failed.isEmpty()){
                auto current=KApplicationTrader::preferredService(primary);
                box->setCurrentIndex(current?box->findData(current->storageId()):-1);
                QMessageBox::warning(box,"Default apps","Could not confirm the default for "+failed.join(", "));
            }
        });
    }
}
inline void repeatControls(QVBoxLayout *rows,Config k){
    auto mode=k.get("KeyRepeat",QString("repeat"));
    auto repeat=toggle(rows,"Repeat a key while you hold it down",mode=="repeat");
    QList<QSlider*> controls;
    for(bool delay:{true,false}){
        auto key=QString(delay?"RepeatDelay":"RepeatRate");
        auto label=QString(delay?"Repeat delay":"Repeat rate");
        auto line=row(rows,label);
        auto value=new QLabel;
        auto slider=new QSlider(Qt::Horizontal);
        slider->setAccessibleName(label);
        slider->setRange(delay?100:1,delay?2000:100);
        slider->setSingleStep(delay?10:1);
        slider->setValue(qRound(k.get(key,delay?600.0:25.0)));
        slider->setEnabled(repeat->isChecked());
        slider->setTracking(false);
        controls<<slider;
        auto show=[=](int n){value->setText(QString::number(n)+(delay?" ms":" per second"));};
        show(slider->value());
        line->addWidget(value);
        line->addWidget(slider,1);
        QObject::connect(slider,&QSlider::sliderMoved,slider,show);
        QObject::connect(slider,&QSlider::valueChanged,slider,[=](int n){
            if(k.put(key,n,slider))reloadKwin();
            else {QSignalBlocker guard(slider);slider->setValue(k.get(key,delay?600:25));}
            show(slider->value());
        });
    }
    QObject::connect(repeat,&QCheckBox::clicked,repeat,[=](bool enabled){
        if(k.put("KeyRepeat",QString(enabled?"repeat":"nothing"),repeat))reloadKwin();
        else repeat->setChecked(!enabled);
        for(auto s:controls)s->setEnabled(repeat->isChecked());
    });
}
inline void powerTimers(QVBoxLayout *rows){
    auto profile=choice(rows,"Screen and sleep",{"Plugged in","On battery","Low battery"});
    QStringList ids{"AC","Battery","LowBattery"};
    auto service=new QDBusInterface("org.kde.Solid.PowerManagement","/org/kde/Solid/PowerManagement",
        "org.kde.Solid.PowerManagement",QDBusConnection::sessionBus(),profile);
    service->setTimeout(1200);
    int current=service->isValid()?ids.indexOf(service->call("currentProfile").arguments().value(0).toString()):-1;
    profile->setCurrentIndex(qMax(0,current));
    for(bool lid:{false,true}){
        auto key=QString(lid?"LidAction":"PowerButtonAction");
        auto box=choice(rows,lid?"When I close the lid":"When I press the power button",{});
        for(auto [id,name]:QList<QPair<int,QString>>{{-1,"System default"},{0,"Do nothing"},{1,"Sleep"},{8,"Shut down"},{16,"Show power menu"},{32,"Lock screen"},{64,"Turn off screen"}})
            box->addItem(name,id);
        auto read=[=]{
            KConfig c("powerdevilrc",KConfig::SimpleConfig);
            auto g=c.group(ids.at(profile->currentIndex())).group("SuspendAndShutdown");
            box->setCurrentIndex(box->findData(g.readEntry(key,-1)));
            box->setPlaceholderText("Custom action");
        };
        read();
        QObject::connect(profile,&QComboBox::currentIndexChanged,box,read);
        QObject::connect(box,&QComboBox::activated,box,[=]{
            KConfig c("powerdevilrc",KConfig::SimpleConfig);
            auto g=c.group(ids.at(profile->currentIndex())).group("SuspendAndShutdown");
            int action=box->currentData().toInt();
            if(action==8 && QMessageBox::question(box,"Shut down","Unsaved work could be lost. Use this action?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes){read();return;}
            if(action<0)g.deleteEntry(key);else g.writeEntry(key,action);
            if(c.syncNow())service->asyncCall("refreshStatus");
            else QMessageBox::warning(box,"Power","Could not update the power profile.");
            read();
        });
    }
    for(bool sleep:{false,true}){
        auto box=choice(rows,sleep?"Put my device to sleep after":"Turn off my screen after",{});
        auto group=QString(sleep?"SuspendAndShutdown":"Display");
        auto flag=QString(sleep?"AutoSuspendAction":"TurnOffDisplayWhenIdle");
        auto key=QString(sleep?"AutoSuspendIdleTimeoutSec":"TurnOffDisplayIdleTimeoutSec");
        auto read=[=]{
            KConfig config("powerdevilrc",KConfig::SimpleConfig);
            auto g=config.group(ids.at(profile->currentIndex())).group(group);
            box->clear();
            box->addItem("Use system default",-1);
            box->addItem("Never",0);
            for(int minutes:{1,2,3,5,10,15,20,30,45,60,90,120})
                box->addItem(QString::number(minutes)+(minutes==1?" minute":" minutes"),minutes*60);
            auto action=sleep?g.readEntry(flag,1):int(g.readEntry(flag,true));
            int sec=action?g.readEntry(key,-1):0;
            if(action>1){box->addItem("Custom power action",-2);sec=-2;}
            if(box->findData(sec)<0)box->addItem(QString::number(sec)+" seconds",sec);
            box->setCurrentIndex(box->findData(sec));
            box->setEnabled(service->isValid() && !g.isEntryImmutable(flag) && !g.isEntryImmutable(key));
        };
        read();
        QObject::connect(profile,&QComboBox::activated,box,read);
        QObject::connect(box,&QComboBox::activated,box,[=](int i){
            KConfig config("powerdevilrc",KConfig::SimpleConfig);
            auto g=config.group(ids.at(profile->currentIndex())).group(group);
            int sec=box->itemData(i).toInt();
            if(sec==-2)return;
            if(sleep && g.readEntry(flag,1)>1 && QMessageBox::question(box,"Sleep",
                "Replace the custom idle action for this power profile?")!=QMessageBox::Yes){read();return;}
            if(sec<0){g.deleteEntry(flag);g.deleteEntry(key);}
            else{
                if(sleep)g.writeEntry(flag,int(sec>0));else g.writeEntry(flag,sec>0);
                if(sec>0)g.writeEntry(key,sec);
            }
            if(!config.syncNow())QMessageBox::warning(box,"Power","Could not save the power profile.");
            else service->asyncCall("refreshStatus");
            read();
        });
    }
}
}
#include "advanced.h"
namespace panels {
inline void extras(QString page,QVBoxLayout *rows,Action act){
    if(page=="Notifications"){notifications(rows);appAlerts(rows);}
    else if(page=="Advanced network settings")network(rows,act);
    else if(page=="Pen and tablet")inputs(rows,true);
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
        auto photos=row(rows,"Lock screen wallpaper","A still photo replaces the animated screen saver.");
        auto browse=new QPushButton("Browse photos");
        auto reset=new QPushButton("Northern Watch");
        photos->addWidget(browse);
        photos->addWidget(reset);
        auto set=[=](QString path){
            KConfig c("kscreenlockerrc",KConfig::SimpleConfig);
            auto g=c.group("Greeter");
            g.writeEntry("WallpaperPlugin",path.isEmpty()?"com.sysvoid.northernwatch":"org.kde.image",KConfigBase::Notify);
            if(!path.isEmpty()){
                auto photo=g.group("Wallpaper").group("org.kde.image").group("General");
                for(auto key:{"Image","ImagePreview"})photo.writeEntry(key,QUrl::fromLocalFile(path).toString(),KConfigBase::Notify);
            }
            if(!c.syncNow()){QMessageBox::warning(image,"Lock screen","Could not update the wallpaper.");return;}
            QSettings prefs("sysvoid-os","sysvoid-os");
            if(path.isEmpty())prefs.remove("lockPhoto");else prefs.setValue("lockPhoto",path);
            QImageReader reader(path.isEmpty()?"/usr/share/sysvoid-os/previews/night.png":path);
            reader.setScaledSize(reader.size().scaled(440,220,Qt::KeepAspectRatio));
            image->setPixmap(QPixmap::fromImage(reader.read()));
        };
        QObject::connect(browse,&QPushButton::clicked,browse,[=]{
            auto file=QFileDialog::getOpenFileName(image,"Lock screen picture",QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),"Photos (*.png *.jpg *.jpeg *.webp)");
            if(file.isEmpty())return;
            if(QImageReader(file).canRead())set(file);
            else QMessageBox::warning(image,"Lock screen","Unable to read this picture.");
        });
        QObject::connect(reset,&QPushButton::clicked,reset,[=]{set({});});
        link(rows,"More lock screen options","photos","kcm_screenlocker",act);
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
        auto zone=choice(rows,"Time zone",{});
        for(const auto &id:QTimeZone::availableTimeZoneIds())
            zone->addItem(QString::fromUtf8(id).replace('_',' '),QString::fromUtf8(id));
        zone->setCurrentIndex(zone->findData(clock.property("Timezone").toString()));
        zone->setEnabled(clock.isValid());
        zone->setMaximumWidth(320);
        auto change=new QPushButton("Change");
        row(rows,"Set the date and time manually","Turn off automatic time first.","calendar")->addWidget(change);
        change->setEnabled(clock.isValid() && !ntp->isChecked());
        QObject::connect(ntp,&QCheckBox::toggled,change,[=](bool on){change->setEnabled(!on);});
        auto request=[](QWidget *owner,QString method,QVariantList args){
            auto call=QDBusMessage::createMethodCall("org.freedesktop.timedate1","/org/freedesktop/timedate1",
                "org.freedesktop.timedate1",method);
            call.setArguments(args);
            call.setInteractiveAuthorizationAllowed(true);
            auto job=new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call,120000),owner);
            owner->setEnabled(false);
            QObject::connect(job,&QDBusPendingCallWatcher::finished,owner,[=]{
                owner->setEnabled(true);
                if(job->isError())QMessageBox::warning(owner,"Date and time",job->error().message());
                if(auto combo=qobject_cast<QComboBox*>(owner)){
                    QDBusInterface clock("org.freedesktop.timedate1","/org/freedesktop/timedate1",
                        "org.freedesktop.timedate1",QDBusConnection::systemBus());
                    combo->setCurrentIndex(combo->findData(clock.property("Timezone").toString()));
                }
                job->deleteLater();
            });
        };
        QObject::connect(zone,&QComboBox::activated,zone,[=](int i){
            request(zone,"SetTimezone",{zone->itemData(i),true});
        });
        QObject::connect(change,&QPushButton::clicked,change,[=]{
            QDialog dialog(change);
            dialog.setWindowTitle("Set the date and time");
            auto layout=new QVBoxLayout(&dialog);
            auto edit=new QDateTimeEdit(QDateTime::currentDateTime());
            edit->setDisplayFormat("MMMM d, yyyy   h:mm:ss AP");
            edit->setCalendarPopup(true);
            layout->addWidget(edit);
            auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            layout->addWidget(buttons);
            QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            if(dialog.exec()==QDialog::Accepted && edit->dateTime().isValid())
                request(change,"SetTime",{edit->dateTime().toMSecsSinceEpoch()*1000LL,false,true});
        });
        link(rows,"More clock settings","calendar","kcm_clock",act);
        link(rows,"Regional clock format","pref-format","@Language and region",act);
    }else if(page=="Language and region"){
        QLocale locale;
        row(rows,"Display language",locale.nativeLanguageName(),"pref-layouts");
        row(rows,"Regional format",locale.nativeTerritoryName(),"pref-format");
        row(rows,"Short date",locale.toString(QDate::currentDate(),QLocale::ShortFormat));
        row(rows,"Long date",locale.toString(QDate::currentDate(),QLocale::LongFormat));
        row(rows,"Time",locale.toString(QTime::currentTime(),QLocale::ShortFormat));
        row(rows,"Measurements",locale.measurementSystem()==QLocale::MetricSystem?"Metric":"Imperial");
        row(rows,"Money",locale.toCurrencyString(1234.56));
        row(rows,"Numbers",locale.toString(1234567.89,'f',2));
        row(rows,"First day of the week",locale.dayName(locale.firstDayOfWeek()));
        link(rows,"Keyboard","pref-keyboard","@Keyboard",act);
    }else if(page=="Keyboard"){
        repeatControls(rows,{"kcminputrc","Keyboard"});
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
        corners(rows);
        windowRules(rows);
        Config w{"kwinrc","Windows"};
        auto command=choice(rows,"Double-clicking a title bar will",{"Maximize or restore","Minimize","Show on all desktops","Lower","Do nothing"});
        QStringList ops{"Maximize","Minimize","OnAllDesktops","Lower","Nothing"};
        auto getCommand=[=]{return ops.indexOf(w.get("TitlebarDoubleClickCommand",ops.first()));};
        command->setCurrentIndex(getCommand());
        QObject::connect(command,&QComboBox::activated,command,[=](int i){
            if(w.put("TitlebarDoubleClickCommand",ops.at(i),command))reloadKwin();
            else command->setCurrentIndex(getCommand());
        });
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
        powerTimers(rows);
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
        inputs(rows,false);
        link(rows,"Mouse and pointer options","pref-mouse","@Mouse",act);
    }else if(page=="App permissions"){
        permissions(rows);
    }else if(page=="Colors"){
        dashboard::personal(rows,act);
        link(rows,"Color schemes and contrast","pref-colors","kcm_colors",act);
    }else if(page=="Startup"){
        QDir folder(QDir::homePath()+"/.config/autostart");
        for(auto file:folder.entryList({"*.desktop"},QDir::Files)){
            QSettings entry(folder.filePath(file),QSettings::IniFormat);
            entry.beginGroup("Desktop Entry");
            auto enabled=toggle(rows,entry.value("Name",file).toString(),!entry.value("Hidden",false).toBool(),"Start at sign-in","pref-startup");
            QObject::connect(enabled,&QCheckBox::clicked,enabled,[=](bool on){
                if(!Config{folder.filePath(file),"Desktop Entry"}.put("Hidden",!on,enabled))enabled->setChecked(!on);
            });
        }
        link(rows,"Add, remove or change startup applications","pref-startup","kcm_autostart",act);
    }else if(page=="Printers and scanners"){
        dashboard::asyncLabel(rows,[]{
            auto list=sysvoid::probe("/usr/bin/lpstat",{"-p","-d"},2500);
            return list.isEmpty()?QString("No printers reported by the print service."):list;
        });
    }else if(page=="Default apps"){
        defaultApps(rows);
        fileTypes(rows);
    }
}
}
