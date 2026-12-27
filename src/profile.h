#pragma once
#include <QtCore>

namespace profile {
inline const QStringList names{"Luna","Summit","Grove","Tide","Orbit","Nova","Ember","Scout"};
inline QString path(const QString &id){
    if(!names.contains(id)) return {};
    return "/usr/share/plasma/avatars/sysVoid-"+id+".png";
}
// Apply only to the new, unique local account in the offline target.
inline bool install(const QString &id,const QString &root={}) {
    if(id.isEmpty()) return true;
    if(path(id).isEmpty()) return false;
    QFile accounts(root+"/etc/passwd"),picture(root+path(id));
    if(!accounts.open(QIODevice::ReadOnly)||!picture.open(QIODevice::ReadOnly))return false;
    QString name;
    while(!accounts.atEnd()){
        auto entry=QString::fromUtf8(accounts.readLine()).split(':');
        if(entry.size()!=7 || entry[2].toInt()<1000 || entry[2].toInt()>=60000 || !entry[5].startsWith("/home/")) continue;
        if(!name.isEmpty() || !QRegularExpression("^[a-zA-Z_][a-zA-Z0-9_.-]*$").match(entry[0]).hasMatch()) return false;
        name=entry[0];
    }
    if(name.isEmpty())return false;
    QString dir=root+"/var/lib/AccountsService/";
    QString icon="/var/lib/AccountsService/icons/"+name;
    if(!QDir().mkpath(dir+"icons") || !QDir().mkpath(dir+"users"))return false;
    auto bytes=picture.readAll();
    QSaveFile target(root+icon);
    if(!bytes.startsWith("\x89PNG") || !target.open(QIODevice::WriteOnly) ||
       target.write(bytes)!=bytes.size() || !target.commit())return false;
    QSettings config(dir+"users/"+name,QSettings::IniFormat);
    config.setValue("User/Icon",icon);
    config.sync();
    QFile::setPermissions(config.fileName(),QFile::ReadOwner|QFile::WriteOwner);
    return config.status()==QSettings::NoError;
}
}
