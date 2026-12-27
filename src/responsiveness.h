#pragma once
#include <QtCore>

namespace responsive {
struct Load {
    qint64 totalMiB=0, freeMiB=0;
    double cpu=-1, io=-1, memory=-1;
    bool quiet() const {
        return cpu>=0 && io>=0 && memory>=0 && cpu<10 && io<2 && memory<0.5;
    }
    int warmMiB(bool battery,bool gaming) const {
        if (battery || gaming || !quiet() || totalMiB<7168 || freeMiB<3072 || freeMiB<totalMiB/4) return 0;
        return totalMiB>=14336 && freeMiB>=6144 ? 24 : 12;
    }
};

inline Load sample() {
    Load result;
    QFile mem("/proc/meminfo");
    if(mem.open(QIODevice::ReadOnly)){
        for(const auto &line:mem.readAll().split('\n')){
            auto field=line.simplified().split(' ');
            if(field.value(0)=="MemTotal:") result.totalMiB=field.value(1).toLongLong()/1024;
            if(field.value(0)=="MemAvailable:") result.freeMiB=field.value(1).toLongLong()/1024;
        }
    }
    auto pressure=[](QString name){
        QFile f("/proc/pressure/"+name);
        if(!f.open(QIODevice::ReadOnly)) return -1.;
        auto line=f.readLine();
        if(!line.startsWith("some avg10=")) return -1.;
        bool ok=false;
        double value=line.mid(11).split(' ').first().toDouble(&ok);
        return ok?value:-1.;
    };
    result.cpu=pressure("cpu");
    result.io=pressure("io");
    result.memory=pressure("memory");
    return result;
}
}
