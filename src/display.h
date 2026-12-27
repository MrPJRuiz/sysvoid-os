#pragma once
#include <QtCore>
namespace display {
struct Target { QString name,original,best; double hz; };
inline QList<Target> targets(const QJsonArray &outputs) {
    QList<Target> result;
    for (const auto &value:outputs) {
        auto o=value.toObject();
        if (!o["connected"].toBool() || !o["enabled"].toBool()) continue;
        auto id=o["currentModeId"].toVariant().toString();
        auto name=o["name"].toString();
        if (id.isEmpty() || name.isEmpty() || o["replicationSource"].toVariant().toInt()!=0) continue;
        const auto modes=o["modes"].toArray();
        QJsonObject current;
        for (QJsonValue m:modes) if (m["id"].toVariant().toString()==id) current=m.toObject();
        if (current.isEmpty() || current["size"].toObject().isEmpty()) continue;
        Target t{name,id,id,current["refreshRate"].toDouble()};
        for (QJsonValue m:modes) {
            double hz=m["refreshRate"].toDouble();
            auto mid=m["id"].toVariant().toString();
            if (!mid.isEmpty() && m["size"]==current["size"] && !m["interlaced"].toBool() && hz>t.hz+0.1) {
                t.best=mid;
                t.hz=hz;
            }
        }
        if (t.best!=id) result<<t;
    }
    return result;
}
}
