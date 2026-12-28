#include "storage.h"
#include <unistd.h>
#include "hardware.h"
#include <cerrno>
#include <QThread>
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

void ntfsHeader(QString path,qint64 size) {
    QFile device(path);
    require(device.open(QIODevice::ReadOnly|QIODevice::Unbuffered),"Cannot verify Windows boot sector.");
    auto head=device.read(512);
    require(head.size()==512 && head.mid(3,8)=="NTFS    " && qFromLittleEndian<quint16>(head.constData()+11)==512
            && head[13]==8 && quint8(head[510])==0x55 && quint8(head[511])==0xaa,
            "Only standard 512-byte NTFS sectors with 4 KiB clusters support automatic shrinking.");
    auto count=qFromLittleEndian<quint64>(head.constData()+40);
    require(count>0 && count<quint64(size/512) && quint64(size/512)-count<=8
            && device.seek(size-512) && device.read(512)==head,
            "NTFS size or backup boot sector does not match its partition. Resize blocked.");
}
void checkClean(QString path) {
    cmd("/usr/bin/ntfs-3g.probe",{"--readwrite",path},30000,true);
    auto info=cmd("/usr/bin/ntfsinfo",{"-m",path},30000,true);
    require(QRegularExpression(R"(Volume Flags:\s*0x0000\s)").match(info).hasMatch(),
            "Windows volume requires repair or a full shutdown.");
}
void checkWindows(QString path,qint64 size) {
    ntfsHeader(path,size);
    checkClean(path);
    for(QString marker:{"/Windows/System32/config/SYSTEM","/Windows/System32/winload.efi"})
        require(cmd("/usr/bin/ntfsinfo",{"-F",marker,path},30000,true).contains("Dumping Inode"),
                "Unable to identify a supported Windows system volume.");
}
QJsonObject resizeOption(const QJsonObject &part,int n,const QList<Gap> &used,qint64 last) {
    const auto path=part["node"].toString();
    const auto start=part["start"].toInteger(), len=part["size"].toInteger();
    const auto end=start+len;
    const auto bytes=len*512;
    qint64 bound=last+1;
    for(auto g:used) if(g.start>=end) bound=qMin(bound,g.start);
    bound=bound/2048*2048;
    require(start%2048==0 && len%2048==0 && bound>=end && bytes>64*GiB &&
            !part.contains("attrs"),"Automatic resize requires an aligned Windows volume larger than 64 GiB.");
    auto adjacent=(bound-end)*512;
    checkWindows(path,bytes);
    auto info=cmd("/usr/sbin/ntfsresize",{"-P","--info",path},-1,true);
    auto minimum=QRegularExpression(R"(You might resize at ([0-9]+) bytes)").match(info).captured(1).toLongLong();
    auto limit=resizeLimit(bytes,minimum,adjacent);
    require(limit>=32 && limit>adjacent/GiB && limit<=INT_MAX,"Windows needs more free space to shrink safely.");
    return {{"device",path},{"number",n},{"bytes",bytes},{"minimum",minimum},{"limit",limit},
            {"end",bound},{"adjacent",adjacent},{"start",start}};
}
// Never terminate a filesystem or partition-table writer on a timer.
QString writeCommand(QString bin,QStringList args,QByteArray input) {
    QProcess child;
    child.setProcessChannelMode(QProcess::MergedChannels);
    child.start(bin,args);
    require(child.waitForStarted(),"Failed to start "+bin);
    child.write(input);
    child.closeWriteChannel();
    bool finished=child.waitForFinished(-1);
    auto output=QString::fromUtf8(child.readAll()).trimmed();
    require(finished && child.exitStatus()==QProcess::NormalExit && child.exitCode()==0,
            bin+" stopped. Do not format or reuse any space. "+output.right(350));
    return output;
}
QJsonObject shrink(const QJsonObject &choice,qint64 first) {
    auto disk=choice["path"].toString();
    auto option=choice["windows"].toObject();
    auto path=option["device"].toString();
    auto expected=choice["table"].toObject();
    auto parts=expected["partitions"].toArray();
    qint64 newSize=first-option["start"].toInteger();
    auto bytes=option["bytes"].toInteger();
    require(choice["sector"]==512 && first%2048==0 && newSize*512>=64*GiB && newSize*512<bytes,
            "Invalid Windows resize boundary.");
    bool changed=false;
    for(int i=0;i<parts.size();++i){
        auto p=parts[i].toObject();
        if(p["node"]!=path) continue;
        require(!changed && p["type"].toString().toUpper()==data && p["size"].toInteger()==bytes/512 &&
                p["start"].toInteger()+newSize==first,"Windows geometry mismatch.");
        p.insert("size",newSize);
        parts[i]=p;
        changed=true;
    }
    require(changed,"Windows partition not found.");
    expected.insert("partitions",parts);
    auto stillValid=[&]{
        require(sequence(disk)==choice["seq"].toString() && table(disk)==choice["table"].toObject() &&
            cmd("/usr/sbin/blockdev",{"--getsize64",path}).toLongLong()==bytes &&
            sysvoid::read("/sys/class/block/"+QFileInfo(path).fileName()+"/start").toLongLong()==option["start"].toInteger()
            && cmd("/usr/bin/lsblk",{"-nr","-o","MOUNTPOINTS",disk}).isEmpty(),
            "Storage changed during resizing. Stopping.");
    };
    stillValid();
    checkWindows(path,bytes);
    QStringList edit{"--lock=no","--wipe","never","--wipe-partitions","never","-N",QString::number(option["number"].toInt()),disk};
    QByteArray spec="size="+QByteArray::number(newSize)+"\n";
    writeCommand("/usr/sbin/sfdisk",QStringList{"--no-act"}+edit,spec);
    QStringList resize{"-P","--size",QString::number(newSize*512),path};
    require(cmd("/usr/sbin/ntfsresize",QStringList{"--no-action"}+resize,-1,true)
        .contains("The read-only test run ended successfully."),"Windows resize rehearsal failed.");
    cmd("/usr/sbin/sgdisk",{"--backup=/run/udev/sysvoid-install/original.gpt",disk},30000,true);
    stillValid();
    checkWindows(path,bytes);
    require(writeCommand("/usr/sbin/ntfsresize",resize,"y\n").contains("Successfully resized NTFS"),
            "Cannot confirm NTFS resize. Original partition boundaries retained. Stop and check Windows.");
    ntfsHeader(path,newSize*512);
    stillValid();
    writeCommand("/usr/sbin/sfdisk",edit,spec);
    verifyGpt(disk);
    require(sequence(disk)==choice["seq"].toString() && table(disk)==expected &&
            cmd("/usr/sbin/blockdev",{"--getsize64",path}).toLongLong()==newSize*512,
            "Could not verify the shortened Windows partition. No new partitions formatted.");
    ntfsHeader(path,newSize*512);
    QFile guardDevice(disk);
    require(guardDevice.open(QIODevice::ReadOnly) && ::fsync(guardDevice.handle())==0,"Cannot flush the new Windows layout. Stop and check the drive.");
    return expected;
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
    int highest=0, dataNumber=0, dataCount=0;
    QJsonObject win;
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
        int efi=0;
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
                try {checkClean(path);}
                catch(const QString &) {throw QString("Windows volume is busy or needs a disk check. After resizing, run chkdsk %SystemDrive% /f in an administrator Command Prompt, schedule it and restart Windows. Verify your files and fully shut down.");}
                win=p;
                dataNumber=n;
                ++dataCount;
            } else require(type==reserved || type==recovery,"Unsupported partition type on shared drive.");
            used.append({p["start"].toInteger(),p["size"].toInteger()});
        }
        require(efi==1 && dataCount>0,"No supported Windows installation detected.");
    }
    auto gap=largest(sectors,sector,used,shared?t["firstlba"].toInteger():MiB/sector,
                     shared?t["lastlba"].toInteger():sectors-MiB/sector-1);
    QJsonObject option;
    QString reason="No contiguous 32 GiB gap. Automatic shrinking needs one supported Windows NTFS partition.";
    if(shared && !gap.count && sector==512 && dataCount==1){
        try {option=resizeOption(win,dataNumber,used,t["lastlba"].toInteger());}
        catch(const QString &why){reason="Cannot shrink Windows. Fully shut down Windows, disable Fast Startup and check the volume. "+why;}
    }
    require(gap.count>0 || !option.isEmpty(),reason);
    require(seq==sequence(disk),"Disk changed during inspection.");
    auto summary=QString("%1  ·  %2  ·  %3 GiB  ·  %4").arg(disk,d["model"].toString().simplified())
        .arg(bytes/(1024*MiB)).arg(d["serial"].toString().right(8));
    QJsonObject result{{"path",disk},{"seq",seq},{"bytes",bytes},{"sector",sector},{"summary",summary},
        {"windows",option},{"shared",shared},{"table",t},{"first",gap.start},{"count",gap.count},{"number",highest+1}};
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
    auto fields=token.split(':');
    require(fields.size()==3 && fields[0].size()==64,"Missing disk confirmation.");
    auto size=fields[1].toInt();
    require(size>=32,"Allocate at least 32 GiB.");
    for(auto v:inspect()){
        auto d=v.toObject();
        if(d["token"]!=fields[0]) continue;
        auto win=d["windows"].toObject();
        qint64 sectors=qint64(size)*GiB/d["sector"].toInt();
        if(fields[2]=="prepare-windows"){
            require(!win.isEmpty() && size<=win["limit"].toInteger() && size*GiB>win["adjacent"].toInteger(),
                    "Requested shrink exceeds Windows limits.");
            d.insert("first",win["end"].toInteger()-sectors);
            d.insert("resize",true);
        } else require(fields[2]=="free" && sectors<=d["count"].toInteger(),"Size exceeds unallocated space.");
        d.insert("count",sectors);
        return d;
    }
    throw QString("Disk or partition layout changed. Restart setup.");
}

// Resize and allocation are mutually exclusive. Windows must process the
// pending NTFS check before inspection can offer the newly vacant space.
static QJsonArray execute(QString token,bool preparing) {
    auto choice=approved(token);
    auto disk=choice["path"].toString();
    auto seq=choice["seq"].toString();
    auto old=choice["table"].toObject();
    int sector=choice["sector"].toInt(), num=choice["number"].toInt();
    qint64 start=choice["first"].toInteger(), end=start+choice["count"].toInteger(), middle=start+512*MiB/sector;
    struct NewPart { int n; qint64 start,end; QString type,code,uuid,mount,fs; };
    auto guid=[] {return QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper();};
    QList<NewPart> fresh{{num,start,middle,esp,"ef00",guid(),"/boot/efi","vfat"},
                         {num+1,middle,end,linuxFs,"8300",guid(),"/","ext4"}};
    QFile guard(disk);
    require(guard.open(QIODevice::ReadOnly|QIODevice::Unbuffered),"Cannot open the selected disk.");
    // A short-lived filesystem probe can hold a shared lock after discovery.
    // Never proceed without exclusivity. Revalidate the device and plan below.
    for (int attempt=0; flock(guard.handle(),LOCK_EX|LOCK_NB)!=0; ++attempt) {
        const int error=errno;
        require(error==EWOULDBLOCK || error==EINTR,"Cannot lock the selected disk.");
        require(attempt<50,"The disk is busy. Close apps using it and restart setup. No changes were made.");
        QThread::msleep(100);
    }
    quint64 active=0;
    require(ioctl(guard.handle(),BLKGETDISKSEQ,&active)==0 && active==seq.toULongLong(),"Disk identity changed.");
    require(approved(token)==choice,"Layout changed. No space allocated.");
    require(preparing==choice["resize"].toBool(),"Wrong installation stage. Inspect the disk again.");
    if(preparing){
        shrink(choice,start);
        return {};
    }
    QStringList args{"--set-alignment=1"};
    for(const auto &p:fresh){
        require(!QFile::exists(node(disk,p.n)),"Partition number already in use.");
        args<<QString("--new=%1:%2:%3").arg(p.n).arg(p.start).arg(p.end-1)
            <<QString("--typecode=%1:%2").arg(p.n).arg(p.code)
            <<QString("--partition-guid=%1:%2").arg(p.n).arg(p.uuid);
    }
    args<<disk;
    cmd("/usr/sbin/sgdisk",args,-1);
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
void prepareWindows(QString token) { execute(token,true); }
QJsonArray partition(QString token) { return execute(token,false); }
}
