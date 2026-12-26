#pragma once
#include <QtCore>

namespace storage {
constexpr qint64 MiB=1048576;
struct Gap { qint64 start=0, count=0; };
inline Gap largest(qint64 sectors, int sector, QList<Gap> used, qint64 first, qint64 last) {
    if ((sector!=512 && sector!=4096) || sectors<=0 || first<2 || last>=sectors || first>last) return {};
    const qint64 align=MiB/sector;
    std::sort(used.begin(),used.end(),[](Gap a,Gap b){return a.start<b.start;});
    Gap best;
    auto cursor=first;
    auto consider=[&](qint64 end){
        auto begin=((cursor+align-1)/align)*align;
        auto count=(end/align)*align-begin;
        if (count>best.count) best={begin,count};
    };
    for(auto g:used) {
        if(g.start<cursor || g.start>last || g.count<=0 || g.count>last-g.start+1) return {};
        consider(g.start);
        cursor=g.start+g.count;
    }
    consider(last+1);
    return best.count*sector>=32LL*1024*MiB ? best : Gap{};
}
inline bool preserved(const QJsonObject &old, const QJsonObject &now, bool shared) {
    const auto before=old.value("partitions").toArray();
    const auto after=now.value("partitions").toArray();
    if (after.size()!=before.size()+2) return false;
    if (!shared) return old.isEmpty();
    if (before.isEmpty() || old.value("id").toString().isEmpty()) return false;
    for (QString key:{"id","firstlba","lastlba","sectorsize","device","label"})
        if (old.value(key)!=now.value(key)) return false;
    for (auto p:before) if (!after.contains(p)) return false;
    return true;
}
QJsonArray inspect();
QJsonObject approved(QString token);
QJsonArray partition(QString token);
}
