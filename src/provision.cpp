#include "hardware.h"
#include <unistd.h>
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
int start(bool gpu) {
    if (!QFile::exists("/run/live/medium/live/filesystem.squashfs")) return fail("Start from the sysVoid OS live USB.");
    QLockFile lock("/run/sysvoid-install.lock");
    if (!lock.tryLock()) return fail("The installer is already open.");
    auto disk=target();
    if (!disk.ok()) return fail(disk.error);
    QProcess signatures;
    signatures.start("/usr/sbin/wipefs",{"--no-act","--noheadings","--output","TYPE",disk.path});
    if (!signatures.waitForFinished() || signatures.exitStatus()!=QProcess::NormalExit || signatures.exitCode() ||
        !signatures.readAllStandardOutput().trimmed().isEmpty()) return fail("Cannot confirm a blank disk. Check for filesystem or partition signatures.");
    QTextStream input(stdin);
    if (input.readLine()!=disk.path) return fail("Storage changed. Reopen setup.");
    QDir d(plan);
    if (d.exists() && !d.removeRecursively()) return fail("Cannot reset the installation plan.");
    if (::mkdir(plan.toUtf8().constData(),0700)) return fail("Cannot create the installation plan.");
    auto cleanup=qScopeGuard([&]{d.removeRecursively();});
    if (gpu) {
        if (!nvidia(adapters())) return fail("NVIDIA adapter not detected.");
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
    if (!save(plan+"/disk",disk.path.toUtf8())) return fail("Cannot record the target.");
    return run("/usr/bin/calamares",{}) ? 0 : 1;
}
int driver() {
    QDir cache("/opt/sysvoid/nvidia");
    if (!QDir::setCurrent(cache.path())) return fail("Driver bundle missing.");
    if (!run("/usr/bin/sha256sum",{"-c","--quiet","SHA256SUMS"})) return fail("Driver cache checksum mismatch.");
    auto packages=cache.entryList({"*.deb"},QDir::Files);
    if (packages.isEmpty()) return fail("Empty graphics driver bundle.");
    QStringList args{"-o","Dir::Etc::sourcelist=/dev/null","-o","Dir::Etc::sourceparts=-","-y","--no-remove","--no-install-recommends","install"};
    for (auto f:packages) args<<cache.absoluteFilePath(f);
    qputenv("DEBIAN_FRONTEND","noninteractive");
    qputenv("DKMS_KERNEL_VERSION","7.4-amd64");
    if (!run("/usr/bin/apt-get",args)) return fail("Offline NVIDIA package installation failed.");
    if (!run("/usr/sbin/dkms",{"autoinstall","-k","7.4-amd64"})) return fail("NVIDIA build failed.");
    for (QString mod:{"nvidia","nvidia_drm","nvidia_modeset","nvidia_uvm"}) {
        const QStringList options{"-k","7.4-amd64","-F","signer",mod};
        if (probe("/usr/sbin/modinfo",options).isEmpty()) return fail("Missing module signature on "+mod);
    }
    if (!run("/usr/sbin/update-initramfs",{"-u","-k","7.4-amd64"})) return fail("Cannot update initial RAM disk.");
    return 0;
}
int boot(QStringList args) {
    if (!args.contains("--target=x86_64-efi") || !QFile::exists(plan+"/disk")) return fail("Missing UEFI install plan.");
    auto esp=probe("/usr/bin/findmnt",{"-no","SOURCE","/boot/efi"});
    auto disk=probe("/usr/bin/lsblk",{"-ndo","PKNAME",esp});
    if (disk.isEmpty() || "/dev/"+disk!=read(plan+"/disk")) return fail("EFI partition is on a different disk.");
    bool gpu=read(plan+"/driver")=="nvidia";
    if (gpu && driver()!=0) return 1;
    // The signed Debian GRUB loader looks for its configuration under EFI/debian.
    if (!run("/usr/sbin/grub-install",{"--target=x86_64-efi","--efi-directory=/boot/efi","--bootloader-id=debian",
                "--uefi-secure-boot","--force-extra-removable","--no-nvram"})) return fail("Signed EFI installation failed.");
    for (QString f:{"BOOTX64.EFI","grubx64.efi","mmx64.efi"}) {
        auto path="/boot/efi/EFI/BOOT/"+f;
        if (!probe("/usr/bin/sbverify",{"--list",path}).contains("signature 1")) return fail("Missing signed EFI component "+f);
    }
    if (gpu && QFile::exists(plan+"/hash")) {
        if (!run("/usr/bin/mokutil",{"--import","/var/lib/dkms/mok.pub","--hash-file",plan+"/hash"}))
            return fail("Firmware key request failed.");
    }
    return 0;
}
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    if (geteuid()!=0) return fail("Administrator access is required.");
    qputenv("PATH","/usr/sbin:/usr/bin:/sbin:/bin");
    auto args=app.arguments().mid(1);
    if (args==QStringList{"--standard"}) return start(false);
    if (args==QStringList{"--nvidia"}) return start(true);
    if (args==QStringList{"--driver-test"} && QFile::exists("/run/sysvoid-lab")) return driver();
    return boot(args);
}
