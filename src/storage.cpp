#include "storage.h"
#include "hardware.h"
#include <sys/file.h>
#include <sys/stat.h>
#include <linux/fs.h>
#include <sys/ioctl.h>

namespace storage {
namespace {
const QString esp="C12A7328-F81F-11D2-BA4B-00A0C93EC93B";
const QString data="EBD0A0A2-B9E5-4433-87C0-68B6B72699C7";
const QString reserved="E3C9E316-0B5C-4DB8-817D-F92DF00215AE";
const QString recovery="DE94BBA4-06D1-4D40-A16A-BFD50179D6AC";
const QString linuxFs="0FC63DAF-8483-4772-8E79-3D69D8477DE4";
void require(bool value,QString reason) { if(!value) throw reason; }
QString cmd(QString bin,QStringList args,int timeout=15000,bool strict=false) {
    QProcess p;
    p.start(bin,args);
    require(p.waitForFinished(timeout) && p.exitStatus()==QProcess::NormalExit && p.exitCode()==0,
            QFileInfo(bin).fileName()+" failed. "+QString::fromUtf8(p.readAllStandardError().left(300)));
    if(strict) require(p.readAllStandardError().trimmed().isEmpty(),bin+" reported a storage warning.");
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}
QString node(QString disk,int n) {
    return disk+(disk.back().isDigit()?"p":"")+QString::number(n);
}
QJsonObject table(QString disk) {
    auto out=cmd("/usr/sbin/sfdisk",{"--json",disk},15000,true);
    auto t=QJsonDocument::fromJson(out.toUtf8()).object()["partitiontable"].toObject();
    require(t["label"]=="gpt" && t["unit"]=="sectors" && t["device"]==disk &&
            !t["id"].toString().isEmpty() && t["partitions"].isArray(),"A readable GPT is required.");
    return t;
}
QString sequence(QString path) {
    auto s=sysvoid::read("/sys/class/block/"+QFileInfo(path).fileName()+"/diskseq");
    require(s.toULongLong()>0,"Missing disk identity.");
    return s;
}
bool idle(QJsonObject d){
    return d["mountpoints"].isArray() && (d["mountpoints"].toArray().isEmpty() || d["mountpoints"].toArray()==QJsonArray{QJsonValue::Null})
        && d["ro"].isBool() && !d["ro"].toBool();
}
void verifyGpt(QString disk) {
    auto v=cmd("/usr/sbin/sgdisk",{"--verify",disk},15000,true);
    require(v.startsWith("No problems found."),"Damaged or nonstandard GPT. Installation blocked.");
}
QJsonObject candidate(QJsonObject d){
    auto disk=d["path"].toString();
    require(QRegularExpression("^/dev/(sd[a-z]+|vd[a-z]+|nvme[0-9]+n[0-9]+)$").match(disk).hasMatch()
        && idle(d) && d["rm"].isBool() && !d["rm"].toBool() && !d["hotplug"].toBool()
        && d["tran"]!="usb" && d["fstype"].toString().isEmpty(),"Unsupported, external or busy disk.");
    auto seq=sequence(disk);
    auto bytes=d["size"].toInteger();
    int sector=d["log-sec"].toInt();
    require((sector==512 || sector==4096) && bytes>=32LL*1024*MiB && bytes%sector==0,"Unsupported disk geometry.");
    auto sectors=bytes/sector;
    auto parts=d["children"].toArray();
    bool shared=!parts.isEmpty();
    QJsonObject t;
    int highest=0;
    QList<Gap> used;
    QFile f(disk);
    require(f.open(QIODevice::ReadOnly|QIODevice::Unbuffered),"Cannot inspect disk.");
    auto front=f.read(4*MiB);
    require(front.size()==4*MiB,"Cannot read disk header.");
    if(!shared) {
        require(d["pttype"].toString().isEmpty() && front==QByteArray(4*MiB,0)
            && f.seek(bytes-4*MiB) && f.read(4*MiB)==QByteArray(4*MiB,0)
            && cmd("/usr/sbin/wipefs",{"--no-act","--noheadings","--output","TYPE",disk},15000,true).isEmpty(),
            "Existing data detected. A separate drive must be blank.");
    } else {
        require(d["pttype"]=="gpt" && quint8(front[450])==0xee && !front[466] && !front[482] && !front[498],
            "Only standard Windows GPT disks are supported.");
        verifyGpt(disk);
        t=table(disk);
        auto existing=t["partitions"].toArray();
        require(existing.size()==parts.size() && t["sectorsize"].toInt()==sector &&
            t["firstlba"].toInteger()>=2+16384/sector && t["lastlba"].toInteger()<=sectors-2-16384/sector,
            "Partition map inconsistent.");
        int efi=0, ntfs=0;
        QSet<QString> ids;
        for(auto val:existing) {
            auto p=val.toObject();
            auto path=p["node"].toString();
            int n=path.mid(node(disk,1).size()-1).toInt();
            require(n>0 && n<=126 && path==node(disk,n),"Unsupported partition numbering.");
            highest=qMax(highest,n);
            QJsonObject child;
            for(auto c:parts) if(c.toObject()["path"]==path) child=c.toObject();
            QString id=p["uuid"].toString().toUpper();
            require(!id.isEmpty() && !ids.contains(id) && child["partuuid"].toString().toUpper()==id
                && idle(child) && !child.contains("children") && child["type"]=="part"
                && child["size"].toInteger()==p["size"].toInteger()*sector,
                "Mounted, busy or inconsistent partition. Shut down Windows fully and unmount all volumes.");
            ids.insert(id);
            auto type=p["type"].toString().toUpper();
            if(type==esp) {
                require(child["fstype"]=="vfat","Unsupported EFI partition.");
                for(QString name:{"bootmgfw.efi","BCD"})
                    cmd("/usr/bin/mdir",{"-i",path,"::/EFI/Microsoft/Boot/"+name});
                ++efi;
            } else if(type==data) {
                require(child["fstype"]=="ntfs","Only unencrypted NTFS basic data volumes are supported on a shared drive.");
                ++ntfs;
            } else require(type==reserved || type==recovery,"Unsupported partition type on shared drive.");
            used.append({p["start"].toInteger(),p["size"].toInteger()});
        }
        require(efi==1 && ntfs>0,"No supported Windows installation detected.");
    }
    auto gap=largest(sectors,sector,used,shared?t["firstlba"].toInteger():MiB/sector,
                     shared?t["lastlba"].toInteger():sectors-MiB/sector-1);
    require(gap.count>0,"No contiguous 32 GiB unallocated space. Use Windows Disk Management to shrink the volume first.");
    require(seq==sequence(disk),"Disk changed during inspection.");
    auto summary=QString("%1  ·  %2  ·  %3 GiB  ·  %4").arg(disk,d["model"].toString().simplified())
        .arg(bytes/(1024*MiB)).arg(d["serial"].toString().right(8));
    QJsonObject result{{"path",disk},{"seq",seq},{"bytes",bytes},{"sector",sector},{"summary",summary},
        {"shared",shared},{"table",t},{"first",gap.start},{"count",gap.count},{"number",highest+1}};
    result.insert("token",QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(result).toJson(QJsonDocument::Compact),
                        QCryptographicHash::Sha256).toHex()));
    return result;
}
}
QJsonArray inspect(){
    require(QFile::exists("/sys/firmware/efi/efivars") &&
        QFile::exists("/run/live/medium/live/filesystem.squashfs"),"Start the live USB in UEFI mode.");
    auto medium=cmd("/usr/bin/findmnt",{"-no","SOURCE","/run/live/medium"});
    require(medium.startsWith("/dev/"),"Cannot identify live USB.");
    auto parent=cmd("/usr/bin/lsblk",{"-ndo","PKNAME",medium});
    if(!parent.isEmpty()) medium="/dev/"+parent;
    auto listing=cmd("/usr/bin/lsblk",{"-Jbp","-o","NAME,PATH,TYPE,SIZE,MODEL,SERIAL,RO,RM,HOTPLUG,TRAN,FSTYPE,PTTYPE,PARTUUID,LOG-SEC,MOUNTPOINTS"});
    QJsonArray result;
    for(auto v:QJsonDocument::fromJson(listing.toUtf8()).object()["blockdevices"].toArray()) {
        auto d=v.toObject();
        if(d["type"]!="disk" || d["path"]==medium) continue;
        try {result.append(candidate(d));}
        catch(const QString &reason){result.append(QJsonObject{{"error",d["path"].toString()+" — "+reason}});}
    }
    return result;
}
QJsonObject approved(QString token) {
    require(token.size()==64,"Missing disk confirmation.");
    for(auto v:inspect()) if(v.toObject()["token"]==token) return v.toObject();
    throw QString("Disk or partition layout changed. Restart setup.");
}

QJsonArray partition(QString token) {
    auto choice=approved(token);
    auto disk=choice["path"].toString();
    auto seq=choice["seq"].toString();
    const auto old=choice["table"].toObject();
    int sector=choice["sector"].toInt(), num=choice["number"].toInt();
    qint64 start=choice["first"].toInteger(), end=start+choice["count"].toInteger(), middle=start+512*MiB/sector;
    struct NewPart { int n; qint64 start,end; QString type,code,uuid,mount,fs; };
    auto guid=[] {return QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper();};
    QList<NewPart> fresh{{num,start,middle,esp,"ef00",guid(),"/boot/efi","vfat"},
                         {num+1,middle,end,linuxFs,"8300",guid(),"/","ext4"}};
    QFile guard(disk);
    require(guard.open(QIODevice::ReadOnly|QIODevice::Unbuffered) && flock(guard.handle(),LOCK_EX|LOCK_NB)==0,
            "Cannot lock disk.");
    quint64 active=0;
    require(ioctl(guard.handle(),BLKGETDISKSEQ,&active)==0 && active==seq.toULongLong(),"Disk identity changed.");
    require(approved(token)==choice,"Layout changed. No space allocated.");
    QStringList args{"--set-alignment=1"};
    for(const auto &p:fresh){
        require(!QFile::exists(node(disk,p.n)),"Partition number already in use.");
        args<<QString("--new=%1:%2:%3").arg(p.n).arg(p.start).arg(p.end-1)
            <<QString("--typecode=%1:%2").arg(p.n).arg(p.code)
            <<QString("--partition-guid=%1:%2").arg(p.n).arg(p.uuid);
    }
    args<<disk;
    cmd("/usr/sbin/sgdisk",args,60000);
    guard.close();
    cmd("/usr/bin/udevadm",{"settle","--timeout=20"},25000);
    verifyGpt(disk);
    auto after=table(disk);
    auto rows=after["partitions"].toArray();
    require(preserved(old,after,choice["shared"].toBool()),"Unexpected GPT changes. Stopped before formatting.");
    auto verify=[&](const NewPart &p) {
        auto path=node(disk,p.n);
        auto base="/sys/class/block/"+QFileInfo(path).fileName()+"/";
        QJsonObject match;
        for(auto v:rows) if(v.toObject()["node"]==path) match=v.toObject();
        require(sequence(disk)==seq && match["uuid"].toString().toUpper()==p.uuid &&
            match["type"].toString().toUpper()==p.type && match["start"].toInteger()==p.start &&
            match["size"].toInteger()==p.end-p.start &&
            sysvoid::read(base+"start").toLongLong()==p.start*(sector/512) &&
            sysvoid::read(base+"size").toLongLong()==(p.end-p.start)*(sector/512) &&
            cmd("/usr/sbin/blkid",{"-p","-s","PART_ENTRY_UUID","-o","value",path}).toUpper()==p.uuid,
            "New partition identity or boundaries failed verification.");
    };
    for(auto &p:fresh) verify(p);
    QJsonArray mounts;
    for(auto &p:fresh) {
        verify(p);
        auto path=node(disk,p.n);
        if(p.fs=="vfat") cmd("/usr/sbin/mkfs.fat",{"-F","32","-n","SYSVOID",path});
        else cmd("/usr/sbin/mkfs.ext4",{"-q","-L","sysVoid",path},300000);
        auto id=cmd("/usr/sbin/blkid",{"-p","-s","UUID","-o","value",path});
        require(!id.isEmpty(),"Filesystem creation failed.");
        mounts.append(QJsonObject{{"device",path},{"mountPoint",p.mount},{"fs",p.fs},
            {"fsName",p.fs},{"uuid",id},{"claimed",true},{"disk",disk}});
    }
    return mounts;
}
}
