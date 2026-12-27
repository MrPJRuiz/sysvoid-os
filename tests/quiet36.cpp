#include "quiet_hours.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTimeZone>

int main(int argc,char **argv) {
    QTemporaryDir dir;
    if(!dir.isValid())return 1;
    qputenv("XDG_CONFIG_HOME",dir.path().toUtf8());
    qputenv("HOME",dir.path().toUtf8());
    QCoreApplication app(argc,argv);
    auto now=QDateTime::currentDateTime();
    QSettings p("sysvoid-os","quiet");
    auto read=[]{
        KConfig cfg("plasmanotifyrc",KConfig::SimpleConfig);
        return cfg.group("DoNotDisturb").readEntry("Until",QDateTime());
    };
    p.setValue("enabled",true);
    p.setValue("start",now.addSecs(-1800).time());
    p.setValue("end",now.addSecs(1800).time());
    p.sync();
    quiet::update();
    if(!read().isValid() || qAbs(now.secsTo(read())-1800)>2)return 2;
    p.setValue("enabled",false);
    p.sync();
    quiet::update();
    if(read().isValid())return 3;
    {
        KConfig cfg("plasmanotifyrc",KConfig::SimpleConfig);
        cfg.group("DoNotDisturb").writeEntry("Until",now.addSecs(7200));
        if(!cfg.syncNow())return 4;
    }
    p.setValue("enabled",true);
    p.sync();
    quiet::update();
    if(qAbs(now.secsTo(read())-7200)>2)return 5;
    return 0;
}
