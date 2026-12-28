#pragma once
#include <QtCore>
#include <cmath>
#include <numbers>

namespace solar {
struct Place {
    QString name;
    double lat=91,lon=181;
    bool valid()const{return std::abs(lat)<=90 && std::abs(lon)<=180;}
};
inline const QMap<QString,Place>& cities(){
    static const auto table=[]{
        QMap<QString,Place> result;
        QFile f("/usr/share/zoneinfo/zone.tab");
        if(!f.open(QFile::ReadOnly))return result;
        const QRegularExpression coord("^([+-][0-9]{4}(?:[0-9]{2})?)([+-][0-9]{5}(?:[0-9]{2})?)$");
        auto degrees=[](QString s,int n){
            return (s[0]=='-'?-1:1)*(s.mid(1,n).toInt()+s.mid(n+1,2).toInt()/60.0+s.mid(n+3,2).toInt()/3600.0);
        };
        while(!f.atEnd()){
            auto fields=QString::fromUtf8(f.readLine()).trimmed().split('\t');
            if(fields.size()<3 || fields.first().startsWith('#'))continue;
            auto m=coord.match(fields[1]);
            if(m.hasMatch())result.insert(fields[2],{fields[2].section('/',-1).replace('_',' ')+", "+fields[0],
                degrees(m.captured(1),2),degrees(m.captured(2),3)});
        }
        return result;
    }();
    return table;
}
inline Place saved(){
    QSettings s("sysvoid-os","sysvoid-os");
    if(!s.contains("latitude"))return cities().value(QString::fromUtf8(QTimeZone::systemTimeZoneId()));
    bool a=false,b=false;
    Place p{s.value("location").toString(),s.value("latitude").toDouble(&a),s.value("longitude").toDouble(&b)};
    return a&&b?p:Place{};
}
// NOAA fractional-year approximation. Convert each UTC event separately so
// daylight saving offsets are those in effect at the event, not at midnight.
inline QList<int> times(QDate date,const Place &p,const QTimeZone &zone){
    if(!p.valid() || !date.isValid() || !zone.isValid())return {};
    constexpr double rad=std::numbers::pi/180.;
    const double g=360*rad*(date.dayOfYear()-1)/date.daysInYear();
    const double eq=229.18*(.000075+.001868*cos(g)-.032077*sin(g)-.014615*cos(2*g)-.040849*sin(2*g));
    const double dec=.006918-.399912*cos(g)+.070257*sin(g)-.006758*cos(2*g)+.000907*sin(2*g)-.002697*cos(3*g)+.00148*sin(3*g);
    const double latitude=p.lat*rad;
    const double x=(cos(90.833*rad)-sin(latitude)*sin(dec))/(cos(latitude)*cos(dec));
    if(!std::isfinite(x)||std::abs(x)>=1)return {};
    const double delta=4*acos(x)/rad;
    auto minute=[&](double shift){
        auto base=QDateTime(date,QTime(0,0),QTimeZone::UTC).addSecs(60*qRound(720-4*p.lon-eq+shift));
        for(int d:{0,1,-1}){
            auto local=base.addDays(d).toTimeZone(zone);
            if(local.date()==date)return local.time().msecsSinceStartOfDay()/60000;
        }
        return -1;
    };
    int rise=minute(-delta),set=minute(delta);
    if(rise<0 || set-rise<2 || set>=1439)return {};
    return {rise,rise+qMin(60,(set-rise)/2),set,qMin(set+60,1439)};
}
inline QList<int> today(const Place &p){
    return times(QDate::currentDate(),p,QTimeZone::systemTimeZone());
}
}
