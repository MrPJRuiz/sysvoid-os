#include "boot_order.h"
#include "storage.h"
#include "profile.h"
#include "hardware.h"
#include <unistd.h>
#include <sched.h>
#include <sys/stat.h>
#include <cstdio>

using namespace sysvoid;
namespace {
const QString plan="/run/udev/sysvoid-install";
bool run(const QString &cmd,QStringList args) {
    QProcess p;
    p.setProcessChannelMode(QProcess::ForwardedChannels);
    p.start(cmd,args);
    return p.waitForFinished(-1) && p.exitStatus()==QProcess::NormalExit && p.exitCode()==0;
}
int fail(const QString &why) {
    QTextStream(stderr) << why << Qt::endl;
    return 1;
}
bool save(const QString &file,const QByteArray &data) {
    QSaveFile f(file);
    return f.open(QIODevice::WriteOnly) && f.write(data)==data.size() && f.commit();
}
bool checkBundle(bool install) {
    QDir cache("/opt/sysvoid/nvidia");
    if (!QDir::setCurrent(cache.path())) return false;
    if (!run("/usr/bin/sha256sum",{"-c","--quiet","SHA256SUMS"})) return false;
    auto packages=cache.entryList({"*.deb"},QDir::Files);
    if (!packages.contains("nvidia-open_620.85.02-0sysvoid1_amd64.deb")) return false;
    QStringList args{"-o","Dir::Etc::sourcelist=/opt/sysvoid/offline/sources.list","-o","Dir::Etc::sourceparts=/opt/sysvoid/offline/sources.list.d",
                     "-y","--no-remove","--no-install-recommends"};
    if (!install) args<<"--simulate";
    args<<"install";
    for (const auto &f:packages) args<<cache.absoluteFilePath(f);
    qputenv("DEBIAN_FRONTEND","noninteractive");
    qputenv("DKMS_KERNEL_VERSION","7.4-amd64");
    return run("/usr/bin/apt-get",args);
}
int start(bool gpu) {
    // Keep the wizard and every child, including target chroot jobs, offline.
    if (::unshare(CLONE_NEWNET)) return fail("Cannot isolate the installer network.");
    if (!QFile::exists("/run/live/medium/live/filesystem.squashfs")) return fail("Start from the sysVoid OS live USB.");
    QLockFile lock("/run/sysvoid-install.lock");
    if (!lock.tryLock()) return fail("The installer is already open.");
    QTextStream input(stdin);
    auto token=input.readLine();
    auto disk=storage::approved(token);
    QDir d(plan);
    if (d.exists() && !d.removeRecursively()) return fail("Cannot reset the installation plan.");
    if (::mkdir(plan.toUtf8().constData(),0700)) return fail("Cannot create the installation plan.");
    auto cleanup=qScopeGuard([&]{d.removeRecursively();});
    if(disk["resize"].toBool()){
        if(gpu)return fail("Prepare Windows before selecting drivers.");
        storage::prepareWindows(token);
        QTextStream(stdout)<<"SYSVOID_CHECK_WINDOWS"<<Qt::endl;
        return 0;
    }
    if (gpu) {
        if (!nvidia(adapters())) return fail("NVIDIA adapter not detected.");
        if (!checkBundle(false)) return fail("Offline NVIDIA bundle is damaged or incomplete. Recreate the USB.");
        QString state=secureBoot();
        if (state=="Unknown") return fail("Unable to verify Secure Boot status.");
        if (state=="Enabled") {
            auto digits=input.readLine().toUtf8();
            if (!QRegularExpression("^[0-9]{8}$").match(QString::fromLatin1(digits)).hasMatch()) return fail("Invalid enrollment code.");
            QProcess hash;
            hash.start("/usr/bin/openssl",{"passwd","-6","-stdin"});
            hash.write(digits+"\n");
            digits.fill(0);
            hash.closeWriteChannel();
            if (!hash.waitForFinished() || hash.exitCode()) return fail("Cannot prepare enrollment.");
            auto out=hash.readAllStandardOutput().trimmed();
            if (!out.startsWith("$6$") || !save(plan+"/hash",out)) return fail("Cannot protect enrollment data.");
        }
        if (!save(plan+"/driver","nvidia")) return fail("Cannot save the driver choice.");
    }
    if (!save(plan+"/disk",disk["path"].toString().toUtf8()) || !save(plan+"/token",token.toUtf8())) return fail("Cannot record the target.");
    auto picture=input.readLine();
    if(!picture.isEmpty() && (profile::path(picture).isEmpty() || !save(plan+"/picture",picture.toLatin1())))
        return fail("Invalid profile picture.");
    if(!run("/usr/bin/calamares",{})) return 1;
    if(QFile::exists(plan+"/short-timeout")) QTextStream(stdout)<<"SYSVOID_SHORT_MOK"<<Qt::endl;
    return 0;
}
int driver() {
    if (::unshare(CLONE_NEWNET)) return fail("Cannot isolate the driver installation.");
    if (!checkBundle(true)) return fail("Offline NVIDIA package installation failed.");
    if (!run("/usr/sbin/dkms",{"autoinstall","-k","7.4-amd64"})) return fail("NVIDIA build failed.");
    for (QString mod:{"nvidia","nvidia_drm","nvidia_modeset","nvidia_uvm"}) {
        const QStringList options{"-k","7.4-amd64","-F","signer",mod};
        if (probe("/usr/sbin/modinfo",options).isEmpty()) return fail("Missing module signature on "+mod);
    }
    if (!run("/usr/sbin/update-initramfs",{"-u","-k","7.4-amd64"})) return fail("Cannot update initial RAM disk.");
    return 0;
}
// Some firmware discards HD() entries during removable-media startup.
// Register a missing Microsoft loader behind sysVoid. Never mount the
// Windows volume or replace /EFI/BOOT or /EFI/Microsoft on its ESP.
bool ensureWindowsEntry(){
    const QString tool="/usr/bin/efibootmgr";
    const auto firmware=probe(tool,{"-v"});
    if(firmware.isEmpty())return false;
    QStringList candidates;
    auto disks=probe("/usr/bin/lsblk",{"-nr","-o","KNAME,PKNAME,PARTTYPE,PARTUUID,RM"});
    for(auto line:disks.split('\n')){
        auto f=line.simplified().split(' ');
        if(f.size()!=5 || f[4]!="0" || f[2].toLower()!="c12a7328-f81f-11d2-ba4b-00a0c93ec93b")continue;
        auto disk="/dev/"+f[1], device="/dev/"+f[0];
        if(probe("/usr/bin/lsblk",{"-ndo","TRAN",disk})=="usb")continue;
        auto number=read("/sys/class/block/"+f[0]+"/partition");
        if(number.toUInt()==0 || probe("/usr/bin/mdir",{"-i",device,"::/EFI/Microsoft/Boot/bootmgfw.efi"}).isEmpty()
           || probe("/usr/bin/mdir",{"-i",device,"::/EFI/Microsoft/Boot/BCD"}).isEmpty())continue;
        for(auto entry:firmware.split('\n')){
            if(entry.contains(f[3],Qt::CaseInsensitive) &&
               entry.contains("\\EFI\\Microsoft\\Boot\\bootmgfw.efi",Qt::CaseInsensitive))return true;
        }
        if(!candidates.isEmpty())return true; // no guessing between Windows installations
        candidates={disk,number,f[3].toLower()};
    }
    if(candidates.isEmpty())return true;
    QTemporaryFile options("/run/sysvoid-boot-XXXXXX");
    auto data=selector::windowsOptions();
    if(!options.open() || options.write(data)!=data.size() || !options.flush())return false;
    if(!run(tool,{"--append-binary-args",options.fileName(),"--create","--index","1","--disk",candidates[0],"--part",candidates[1],
                     "--label","Windows Boot Manager","--loader","\\EFI\\Microsoft\\Boot\\bootmgfw.efi"}))return false;
    return !selector::windowsEntry(probe(tool,{"-v"}),{candidates.last()}).isEmpty();
}
int boot(QStringList args) {
    if (!args.contains("--target=x86_64-efi") || !QFile::exists(plan+"/disk")) return fail("Missing UEFI install plan.");
    auto esp=probe("/usr/bin/findmnt",{"-no","SOURCE","/boot/efi"});
    auto disk=probe("/usr/bin/lsblk",{"-ndo","PKNAME",esp});
    if (disk.isEmpty() || "/dev/"+disk!=read(plan+"/disk")) return fail("EFI partition is on a different disk.");
    if (esp!=read(plan+"/esp") || probe("/usr/bin/findmnt",{"-no","SOURCE","/"})!=read(plan+"/root"))
        return fail("Unexpected target mount.");
    bool gpu=read(plan+"/driver")=="nvidia";
    if (gpu && driver()!=0) return 1;
    // The signed Debian GRUB loader looks for its configuration under EFI/debian.
    if (!run("/usr/sbin/grub-install",{"--target=x86_64-efi","--efi-directory=/boot/efi","--bootloader-id=debian",
                "--uefi-secure-boot","--force-extra-removable","--no-nvram"})) return fail("Signed EFI installation failed.");
    for (QString f:{"BOOTX64.EFI","grubx64.efi","mmx64.efi"}) {
        auto path="/boot/efi/EFI/BOOT/"+f;
        if (!probe("/usr/bin/sbverify",{"--list",path}).contains("signature 1")) return fail("Missing signed EFI component "+f);
    }
    auto number=read("/sys/class/block/"+QFileInfo(esp).fileName()+"/partition");
    if (!number.toInt() || !run("/usr/bin/efibootmgr",{"--create","--disk",read(plan+"/disk"),
          "--part",number,"--label","sysVoid OS","--loader","\\EFI\\BOOT\\BOOTX64.EFI"}))
        return fail("Cannot register the new sysVoid OS UEFI entry.");
    if(!ensureWindowsEntry())return fail("Cannot register Windows Boot Manager in firmware.");
    if(!profile::install(read(plan+"/picture")))
        QTextStream(stderr)<<"Account picture unavailable. Choose one in Settings."<<Qt::endl;
    if (gpu && QFile::exists(plan+"/hash")) {
        if (!run("/usr/bin/mokutil",{"--import","/var/lib/dkms/mok.pub","--hash-file",plan+"/hash"}))
            return fail("Firmware key request failed.");
        if(!run("/usr/bin/mokutil",{"--timeout","30"}))
            save(plan+"/short-timeout","1");
    }
    return 0;
}
}
int main(int argc,char **argv) try {
    QCoreApplication app(argc,argv);
    if (geteuid()!=0) return fail("Administrator access is required.");
    qputenv("PATH","/usr/sbin:/usr/bin:/sbin:/bin");
    qputenv("LC_ALL","C.UTF-8");
    auto args=app.arguments().mid(1);
    if (args==QStringList{"--inspect"}) {
        QTextStream(stdout)<<QJsonDocument(storage::inspect()).toJson(QJsonDocument::Compact)<<Qt::endl;
        return 0;
    }
    if (args==QStringList{"--allocate"}) {
        auto mounts=storage::partition(read(plan+"/token"));
        for(auto v:mounts){
            auto p=v.toObject();
            if(!save(plan+(p["mountPoint"]=="/"?"/root":"/esp"),p["device"].toString().toUtf8()))
                return fail("Could not save mount identity.");
        }
        if(!save(plan+"/mounts",QJsonDocument(mounts).toJson())) return fail("Cannot save mount plan.");
        return 0;
    }
    if (args==QStringList{"--standard"}) return start(false);
    if (args==QStringList{"--nvidia"}) return start(true);
    if (args==QStringList{"--driver-test"} && QFile::exists("/run/sysvoid-lab")) return driver();
    return boot(args);
} catch (const QString &why) {return fail(why);}
