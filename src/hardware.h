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
}
