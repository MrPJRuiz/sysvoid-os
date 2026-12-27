#pragma once
#include <KConfig>
#include <KConfigGroup>
#include <QDateTime>
#include <QTimeZone>
#include <QSettings>

namespace quiet {
inline QDateTime endOfWindow(QDateTime now,QTime start,QTime end){
    if(!start.isValid() || !end.isValid() || start==end)return {};
    auto t=now.time();
    if(start<end ? (t<start || t>=end) : (t<start && t>=end))return {};
    return QDateTime(now.date().addDays(start>end && t>=start),end,now.timeZone());
}
inline void update(){
    QSettings p("sysvoid-os","quiet");
    auto now=QDateTime::currentDateTime();
    auto end=p.value("enabled",false).toBool()?
        endOfWindow(now,p.value("start",QTime(22,0)).toTime(),p.value("end",QTime(7,0)).toTime()):QDateTime();
    auto last=p.value("owned").toDateTime();
    if(!last.isValid() && !end.isValid())return;
    KConfig cfg("plasmanotifyrc",KConfig::SimpleConfig);
    auto d=cfg.group("DoNotDisturb");
    auto until=d.readEntry("Until",QDateTime());
    if(last.isValid() && until!=last){
        // Respect a manual interruption until the next scheduled interval.
        p.setValue("skip",last);
        p.remove("owned");
        last={};
    }
    if(end.isValid() && p.value("skip").toDateTime()==end)return;
    if((until>now && until!=last) || end==last || d.isEntryImmutable("Until"))return;
    d.writeEntry("Until",end,KConfigBase::Notify);
    if(cfg.syncNow())p.setValue("owned",end);
}
}
