#include "responsiveness.h"
#include "preferences.h"
#include <QtDBus>
#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>

// Issue a bounded hint to the kernel's reclaimable page cache. No user
// files, browser profiles, app processes or private copies of those pages.
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    if (!preferences::enabled("preload",true))return 0;
    setpriority(PRIO_PROCESS,0,15);
    auto bus=QDBusConnection::sessionBus();
    if(!bus.isConnected() || !bus.interface()) return 0;
    auto allowance=[&]{
        auto playing=bus.interface()->isServiceRegistered("org.sysvoid.GameBoost");
        return responsive::sample().warmMiB(boost::onBattery(),!playing.isValid() || playing.value());
    };
    const qint64 limit=qint64(allowance())*1024*1024;
    if(!limit) return 0;
    qint64 advised=0;
    for(const char *path:{
            "/usr/bin/sysvoid-os","/usr/bin/sysvoid-settings","/usr/bin/sysvoid-files",
            "/usr/bin/konsole","/usr/lib/x86_64-linux-gnu/libKF6KIOFileWidgets.so.6",
            "/usr/lib/x86_64-linux-gnu/libKF6KIOWidgets.so.6",
            "/usr/lib/x86_64-linux-gnu/libQt6Widgets.so.6",
            "/usr/lib/x86_64-linux-gnu/libQt6Gui.so.6"}) {
        if(advised>=limit || !allowance()) break;
        QFile file(QString::fromLatin1(path));
        if(!file.open(QIODevice::ReadOnly)) continue;
        qint64 bytes=qMin(limit-advised,file.size());
        if(bytes>0 && posix_fadvise(file.handle(),0,bytes,POSIX_FADV_WILLNEED)==0) advised+=bytes;
    }
    qInfo()<<"sysVoid launch cache requested"<<advised<<"bytes";
    return 0;
}
