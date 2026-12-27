#include "boost.h"
#include <QtDBus>
#include <sys/syscall.h>
#include <unistd.h>

namespace {
const QString service="org.sysvoid.GameBoost";
const QString pp="org.freedesktop.UPower.PowerProfiles";
QDBusMessage call(QDBusConnection bus,QString name,QString path,QString iface,QString method,QVariantList args={}) {
    auto m=QDBusMessage::createMethodCall(name,path,iface,method);
    m.setArguments(args);
    return bus.call(m,QDBus::Block,1200);
}
// Ask the user manager to put this launcher and its future children in
// their own scope. Never change the priority of the Steam client itself.
void gameScope(const QDBusConnection &bus) {
    using Property=QPair<QString,QDBusVariant>;
    using Properties=QList<Property>;
    using Auxiliary=QPair<QString,Properties>;
    using Units=QList<Auxiliary>;
    qDBusRegisterMetaType<Property>();
    qDBusRegisterMetaType<Properties>();
    qDBusRegisterMetaType<Auxiliary>();
    qDBusRegisterMetaType<Units>();
    const uint pid=getpid();
    Properties props{
        {"PIDs",QDBusVariant(QVariant::fromValue(QList<uint>{pid}))},
        {"Slice",QDBusVariant("app.slice")},
        {"CPUWeight",QDBusVariant(QVariant::fromValue(qulonglong(300)))},
        {"IOWeight",QDBusVariant(QVariant::fromValue(qulonglong(200)))}
    };
    auto request=QDBusMessage::createMethodCall("org.freedesktop.systemd1","/org/freedesktop/systemd1",
                                               "org.freedesktop.systemd1.Manager","StartTransientUnit");
    request.setAutoStartService(false);
    request << QString("app-sysvoid-game-%1.scope").arg(pid) << QString("fail")
            << QVariant::fromValue(props) << QVariant::fromValue(Units{});
    const auto reply=bus.call(request,QDBus::Block,500);
    if(reply.type()==QDBusMessage::ErrorMessage)
        qWarning()<<"Game scope unavailable, continuing with GameMode:"<<reply.errorName();
}
int ctl(QStringList args) {
    QProcess p;
    p.start("/usr/bin/systemctl",QStringList{"--user"}+args);
    if (!p.waitForFinished(1800) || p.exitStatus()!=QProcess::NormalExit) return -1;
    return p.exitCode();
}
QString marker() {return QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/sysvoid-index-paused";}
void thaw() {
    if (QFileInfo::exists(marker()) && !ctl({"thaw","kde-baloo.service"})) QFile::remove(marker());
}
class Session:public QObject,protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface","org.sysvoid.GameBoost")
    int active=0;
    QDBusUnixFileDescriptor inhibitor;
    QTimer powerCheck;
    uint hold=0;
    bool battery=false;
    void power(bool discharging) {
        battery=discharging;
        auto sys=QDBusConnection::systemBus();
        if (hold) call(sys,pp,"/org/freedesktop/UPower/PowerProfiles",pp,"ReleaseProfile",{hold});
        hold=0;
        boost::Plan p(QSettings("sysvoid-os","gaming"),battery);
        if (!p.power.isEmpty()) {
            QDBusReply<uint> reply=call(sys,pp,"/org/freedesktop/UPower/PowerProfiles",pp,"HoldProfile",{p.power,"Running a game","sysvoid-gameboost"});
            if (reply.isValid()) hold=reply.value();
        }
    }
public:
    Session() {
        connect(&powerCheck,&QTimer::timeout,this,[this]{
            bool b=boost::onBattery();
            if (b!=battery) power(b);
        });
        QTimer::singleShot(15000,this,[this]{if(!active) QCoreApplication::quit();});
    }
public slots:
    bool Begin() {
        auto bus=QDBusConnection::sessionBus();
        const auto pid=bus.interface()->servicePid(message().service());
        if (!pid.isValid() || !pid.value()) return false;
        // Track the caller across exec. The kernel closes the lease even after a crash.
        int fd=syscall(SYS_pidfd_open,pid.value(),0);
        if (fd<0) return false;
        auto watch=new QSocketNotifier(fd,QSocketNotifier::Read,this);
        connect(watch,&QSocketNotifier::activated,this,[this,watch,fd]{
            watch->setEnabled(false);
            close(fd);
            watch->deleteLater();
            if (!--active) {
                thaw();
                QCoreApplication::quit();
            }
        });
        if (active++) return true;
        power(boost::onBattery());
        powerCheck.start(10000);
        boost::Plan p(QSettings("sysvoid-os","gaming"),battery);
        if (p.defer) bus.registerService("org.sysvoid.DeferUpdates");
        if (p.quiet) call(bus,"org.freedesktop.Notifications","/org/freedesktop/Notifications",
                          "org.freedesktop.Notifications","Inhibit",{"sysvoid-gameboost","Playing a game",QVariantMap{}});
        if (p.awake) {
            QDBusReply<QDBusUnixFileDescriptor> reply=call(QDBusConnection::systemBus(),"org.freedesktop.login1",
                "/org/freedesktop/login1","org.freedesktop.login1.Manager","Inhibit",
                {"idle:sleep","sysVoid GameBoost","Playing a game","block"});
            if (reply.isValid()) inhibitor=reply.value();
        }
        if (p.pause && !ctl({"is-active","--quiet","kde-baloo.service"})) {
            QProcess state;
            state.start("/usr/bin/systemctl",{"--user","show","-p","FreezerState","--value","kde-baloo.service"});
            if (state.waitForFinished(1000) && state.readAllStandardOutput().trimmed()=="running") {
                QFile owned(marker());
                if (owned.open(QIODevice::WriteOnly|QIODevice::NewOnly) && ctl({"freeze","kde-baloo.service"})) owned.remove();
            }
        }
        return true;
    }
};
}
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    auto args=app.arguments().mid(1);
    if (args.isEmpty()) return 2;
    if (args.first()=="--cleanup") {thaw();return 0;}
    auto bus=QDBusConnection::sessionBus();
    if (args.first()=="--service") {
        Session session;
        if (!bus.registerObject("/GameBoost",&session,QDBusConnection::ExportAllSlots) || !bus.registerService(service)) return 1;
        return app.exec();
    }
    QSettings settings("sysvoid-os","gaming");
    if (bus.isConnected()) {
        auto m=QDBusMessage::createMethodCall(service,"/GameBoost",service,"Begin");
        if (bus.call(m,QDBus::Block,8500).type()==QDBusMessage::ErrorMessage)
            qWarning()<<"Desktop controls unavailable. Continuing launch.";
    }
    const bool battery=boost::onBattery();
    const auto plan=boost::Plan(settings,battery);
    if (plan.gamemode && bus.isConnected()) gameScope(bus);
    if (plan.profile==boost::Competitive) {
        qputenv("__GL_MaxFramesAllowed","1");
        qputenv("MESA_VK_WSI_PRESENT_MODE","mailbox");
    }
    if (int cap=boost::limit(settings)) {
        auto config=qgetenv("MANGOHUD_CONFIG");
        if (!config.isEmpty()) config+=",";
        if (args.first()!="/usr/bin/mangohud") config+="no_display,";
        qputenv("MANGOHUD_CONFIG",config+"fps_limit="+QByteArray::number(cap));
    }
    args=boost::arguments(settings,battery,args);
    QList<QByteArray> values;
    for (const auto &arg:args) values<<QFile::encodeName(arg);
    QList<char*> raw;
    for (auto &v:values) raw<<v.data();
    raw<<nullptr;
    execvp(raw.first(),raw.data());
    perror("GameBoost");
    return 127;
}
#include "boost.moc"
