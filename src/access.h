#pragma once
#include <QtCore>
#include <QNetworkInterface>
#include <pwd.h>
#include <unistd.h>

namespace accessSetup {
inline const QString persistent="/etc/sysvoid-os/access.json", session="/run/sysvoid-access.json",
    unit="sysvoid-access.service", key="/etc/sysvoid-os/host_ed25519", config="/run/sysvoid-sshd.conf";

inline bool run(QString exe,QStringList args,QString *result=nullptr){
    QProcess p;
    p.start(exe,args);
    if(!p.waitForFinished(15000) || p.exitStatus()!=QProcess::NormalExit || p.exitCode()!=0) return false;
    if(result) *result=QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    return true;
}
inline QJsonObject state(){
    QFile f(QFile::exists(session)?session:persistent);
    return f.open(QIODevice::ReadOnly)?QJsonDocument::fromJson(f.readAll()).object():QJsonObject{};
}
struct Network { QString uuid, device, ip, subnet; };
inline QList<Network> networks(){
    QString rows;
    QList<Network> out;
    if(!run("/usr/bin/nmcli",{"-t","-f","UUID,DEVICE","connection","show","--active"},&rows)) return out;
    for(auto row:rows.split('\n')){
        QString uuid=row.section(':',0,0),dev=row.section(':',1);
        if(QUuid(uuid).isNull()) continue;
        auto link=QNetworkInterface::interfaceFromName(dev);
        if(!link.isValid() || link.flags().testFlag(QNetworkInterface::IsLoopBack)) continue;
        for(auto entry:link.addressEntries()){
            auto ip=entry.ip();
            if(ip.protocol()!=QAbstractSocket::IPv4Protocol) continue;
            int prefix=entry.prefixLength();
            if(!((ip.isInSubnet(QHostAddress("10.0.0.0"),8) && prefix>=8) ||
                 (ip.isInSubnet(QHostAddress("172.16.0.0"),12) && prefix>=12) ||
                 (ip.isInSubnet(QHostAddress("192.168.0.0"),16) && prefix>=16))) continue;
            QString cidr=QHostAddress(ip.toIPv4Address() & entry.netmask().toIPv4Address()).toString()+"/"+QString::number(prefix);
            out.append({uuid,dev,ip.toString(),cidr});
            break;
        }
    }
    return out;
}
inline QString account(uid_t id){
    auto pw=getpwuid(id);
    if(!pw || id<1000 || id==65534) return {};
    auto name=QString::fromLocal8Bit(pw->pw_name);
    return QRegularExpression("^[a-zA-Z_][a-zA-Z0-9_.-]{0,63}$").match(name).hasMatch()?name:QString();
}
inline QString publicKey(QString text){
    auto parts=text.trimmed().split(QRegularExpression("[ \\t]+"));
    if(parts.size()<2 || parts[0]!="ssh-ed25519" || text.trimmed().contains('\n')) return {};
    auto bytes=QByteArray::fromBase64(parts[1].toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
    if(bytes.size()!=51 || !bytes.startsWith(QByteArray::fromHex("0000000b7373682d6564323535313900000020"))) return {};
    return "ssh-ed25519 "+QString::fromLatin1(bytes.toBase64());
}
}
