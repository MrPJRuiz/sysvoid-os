#pragma once
#include "solar.h"
#include <QtCore>
#include "boost.h"

namespace preferences {
inline const QList<int> defaults{300,420,1020,1140};
inline bool ordered(const QList<int> &times) {
    return times.size()==4 && times.first()>=0 && times.last()<1440
        && times[0]<times[1] && times[1]<times[2] && times[2]<times[3];
}
inline QList<int> times() {
    QSettings s("sysvoid-os","sysvoid-os");
    QList<int> result;
    for(auto item:s.value("sceneTimes").toList()) result.append(item.toInt());
    return ordered(result)?result:defaults;
}
inline bool enabled(QString key,bool fallback=false) {
    return QSettings("sysvoid-os","preferences").value(key,fallback).toBool();
}
inline int quota(bool idle,bool quiet) {return quiet?(idle?25:5):(idle?80:15);}
inline QString motionPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/sysvoid-os/motion.ini";
}
inline void motion() {
    QSettings file(motionPath(),QSettings::IniFormat);
    const bool animate=!enabled("still") && !(enabled("stillBattery") && boost::onBattery());
    if(file.value("animate",true).toBool()!=animate)file.setValue("animate",animate);
}
inline QString cacheConfig() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/environment.d/90-sysvoid-mesa.conf";
}
inline bool cacheLimit(int gb) {
    if(!QList<int>{0,1,2,4,8}.contains(gb))return false;
    QString path=cacheConfig();
    if(!gb)return !QFileInfo::exists(path)||QFile::remove(path);
    if(!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
    QSaveFile f(path);
    QByteArray line="MESA_SHADER_CACHE_MAX_SIZE="+QByteArray::number(gb)+"G\n";
    return f.open(QFile::WriteOnly) && f.write(line)==line.size() && f.commit();
}
}
