#pragma once
#include <QtCore>

namespace boost {
enum Profile { Automatic, Eco, Balanced, Gaming, Competitive, Custom };
inline const QStringList profiles{"Automatic","Eco","Balanced","Gaming","Competitive","Custom"};
inline bool onBattery(const QString &path="/sys/class/power_supply") {
    for (auto dir:QDir(path).entryList(QDir::Dirs|QDir::NoDotAndDotDot)) {
        QFile status(path+"/"+dir+"/status");
        if (status.open(QIODevice::ReadOnly) && status.readAll().trimmed()=="Discharging") return true;
    }
    return false;
}
struct Plan {
    int profile;
    bool gamemode,quiet,pause,awake,defer;
    QString power;
    Plan(const QSettings &s,bool battery) {
        profile=s.value("profile",Automatic).toInt();
        if (profile<Automatic || profile>Custom) profile=Automatic;
        if (profile==Automatic) profile=battery?Eco:Gaming;
        auto option=[&](QString key){ return profile!=Custom || s.value(key,true).toBool(); };
        gamemode=profile!=Eco && profile!=Balanced && option("boostCpu");
        quiet=option("boostQuiet");
        pause=option("boostPause");
        awake=option("boostAwake");
        defer=option("boostDefer");
        if (gamemode) power="performance";
        if (profile==Eco) power="power-saver";
    }
};
inline int limit(const QSettings &s) { return qBound(0,s.value("fpsLimit",0).toInt(),500); }
inline QStringList arguments(const QSettings &s,bool battery,QStringList args) {
    const Plan plan(s,battery);
    if (limit(s) && args.value(0)!="/usr/bin/mangohud") args.prepend("/usr/bin/mangohud");
    if (plan.gamemode) args.prepend("/usr/games/gamemoderun");
    if (s.value("useDiscrete",false).toBool() && !battery) {
        args.prepend("launch");
        args.prepend("/usr/bin/switcherooctl");
    }
    return args;
}
}
