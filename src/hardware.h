#pragma once
#include <QtCore>

namespace sysvoid {
inline QString read(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
}

inline QString probe(const QString &bin, const QStringList &args, int ms=4500) {
    QProcess p;
    p.setProcessEnvironment([]{
        auto env=QProcessEnvironment::systemEnvironment();
        env.insert("LC_ALL","C");
        return env;
    }());
    p.start(bin,args);
    if (!p.waitForFinished(ms) || p.exitStatus()!=QProcess::NormalExit || p.exitCode()) return {};
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}

inline QString secureBoot() {
    auto result=probe("/usr/bin/mokutil",{"--sb-state"});
    if (result.contains("SecureBoot enabled") && !result.contains("disabled")) return "Enabled";
    if (result.contains("SecureBoot disabled")) return "Disabled";
    return "Unknown";
}

struct Adapter {
    QString slot,name,driver;
    bool nvidia;
};
inline QList<Adapter> adapters(QString bus="/sys/bus/pci/devices") {
    QList<Adapter> found;
    QDir pci(bus);
    for (auto slot:pci.entryList(QDir::Dirs|QDir::NoDotAndDotDot)) {
        QString folder=pci.filePath(slot)+"/";
        if (!read(folder+"class").startsWith("0x03")) continue;
        auto id=read(folder+"vendor");
        auto name=probe("/usr/bin/lspci",{"-s",slot,"-nn"}).section(": ",1);
        if (name.isEmpty()) name=id+" "+read(folder+"device");
        QString driver=QFileInfo(QFile::symLinkTarget(folder+"driver")).fileName();
        found.append({slot,name,driver.isEmpty() ? "No active driver" : driver,id=="0x10de"});
    }
    return found;
}
inline bool nvidia(const QList<Adapter> &list) {
    return std::any_of(list.cbegin(),list.cend(),[](auto &a){return a.nvidia;});
}
struct Target {
    QString path,summary,error;
    bool ok() const { return !path.isEmpty() && error.isEmpty(); }
};
inline Target checkDisks(QByteArray json,QString medium) {
    const auto items=QJsonDocument::fromJson(json).object().value("blockdevices").toArray();
    QList<QJsonObject> disks;
    for (auto v:items) {
        const auto d=v.toObject();
        if (d["type"]!="disk" || d["ro"].toBool() || d["path"].toString()==medium) continue;
        disks.append(d);
    }
    auto stop=[](QString msg){return Target{{},{},msg};};
    if (disks.size()!=1) return stop("For dual boot, disconnect the Windows drive first. Connect only one blank internal disk and the live USB.");
    const auto d=disks.first();
    QString path=d["path"].toString();
    if (!QRegularExpression("^/dev/(sd[a-z]+|vd[a-z]+|nvme[0-9]+n[0-9]+)$").match(path).hasMatch()
        || d["rm"].toBool() || d["tran"]=="usb")
        return stop("Use a fixed SATA, NVMe or VirtIO drive. USB installation targets are excluded.");
    if (!d["children"].toArray().isEmpty() || !d["fstype"].toString().isEmpty()
        || !d["pttype"].toString().isEmpty() || !d["mountpoint"].toString().isEmpty())
        return stop("Existing data or partitioning detected on "+path+". Installation is blocked to protect it.");
    auto size=d["size"].toInteger();
    if (size<32LL*1024*1024*1024) return stop("A test disk of at least 32 GiB is required.");
    return {path,QString("%1   ·   %2   ·   %3 GiB").arg(path,d["model"].toString().trimmed()).arg(size>>30),{}};
}
inline Target target() {
    if (!QFileInfo::exists("/sys/firmware/efi")) return {{},{},"Restart the installer in UEFI mode."};
    QString source=probe("/usr/bin/findmnt",{"-n","-o","SOURCE","/run/live/medium"});
    if (!source.startsWith("/dev/")) return {{},{},"Cannot identify the live medium."};
    QString parent=probe("/usr/bin/lsblk",{"-ndo","PKNAME",source});
    QString drives=probe("/usr/bin/lsblk",{"-Jbp","-o","NAME,PATH,TYPE,SIZE,MODEL,RO,RM,TRAN,FSTYPE,PTTYPE,MOUNTPOINT"});
    return checkDisks(drives.toUtf8(),parent.isEmpty() ? source : "/dev/"+parent);
}
}
