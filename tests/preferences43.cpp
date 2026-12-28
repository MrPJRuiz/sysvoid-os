#include "changes.h"
#include "performance.h"
#include "gaming.h"
#include "theme.h"
#include "hardware.h"
#include "inventory.h"
#include "settings_pages.h"
#include "dashboard.h"
#include "controls43.h"

#define REQUIRE(expr) do { if(!(expr))qFatal("Failed: %s", #expr); } while(false)
int main(int argc,char **argv) {
    QTemporaryDir tmp;
    REQUIRE(tmp.isValid());
    qputenv("HOME",tmp.path().toUtf8());
    qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
    qputenv("XDG_CACHE_HOME",tmp.path().toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS","unix:path=/nonexistent-sysvoid-test");
    QApplication app(argc,argv);
    solar::Place ny{"New York",40.7128,-74.006};
    QTimeZone east("America/New_York");
    auto june=solar::times(QDate(2026,6,21),ny,east);
    auto winter=solar::times(QDate(2026,12,21),ny,east);
    REQUIRE(preferences::ordered(june) && preferences::ordered(winter));
    REQUIRE(qAbs(june[0]-325)<6 && qAbs(june[2]-1231)<6);
    REQUIRE(qAbs(winter[0]-436)<6 && qAbs(winter[2]-992)<6);
    auto before=solar::times(QDate(2026,3,7),ny,east);
    auto after=solar::times(QDate(2026,3,8),ny,east);
    REQUIRE(after[0]-before[0]>55 && after[0]-before[0]<62);
    REQUIRE(solar::times(QDate(2026,6,21),{"",85,0},east).isEmpty());
    REQUIRE(solar::times(QDate(2026,6,21),{},east).isEmpty());
    REQUIRE(preferences::ordered(solar::times(QDate(2026,2,10),{"Sydney",-33.86,151.2},QTimeZone("Australia/Sydney"))));
    REQUIRE(solar::cities().value("America/New_York").valid());
    QWidget panel;
    auto rows=new QVBoxLayout(&panel);
    controls::schedule(rows);
    controls::history(rows);
    controls::maintenance(rows);
    controls::memory(rows);
    controls::option(rows,"still","Still");
    auto click=[&](QString name){
        for(auto b:panel.findChildren<QAbstractButton*>())
            if(b->text()==name){b->click();return;}
        qFatal("Missing %s",qPrintable(name));
    };
    auto times=panel.findChildren<QTimeEdit*>();
    REQUIRE(times.size()==4);
    times[0]->setTime(QTime(8,30));
    click("Apply schedule");
    REQUIRE(preferences::times()==preferences::defaults);
    times[0]->setTime(QTime(4,30));
    click("Apply schedule");
    REQUIRE(preferences::times().first()==270);
    click("Restore default times");
    REQUIRE(preferences::times()==preferences::defaults);
    click("Remember recent files in File Explorer");
    REQUIRE(!QSettings("sysvoid-os","files").value("remember",true).toBool());
    click("Limit background indexing");
    REQUIRE(preferences::enabled("quietIndex"));
    REQUIRE(preferences::quota(true,true)==25 && preferences::quota(false,true)==5);
    click("Preload frequently used app components");
    REQUIRE(!preferences::enabled("preload",true));
    click("Still");
    REQUIRE(!QSettings(preferences::motionPath(),QSettings::IniFormat).value("animate",true).toBool());
    QComboBox *cache=nullptr;
    for(auto c:panel.findChildren<QComboBox*>())if(c->accessibleName()=="Mesa shader cache limit")cache=c;
    REQUIRE(cache && cache->accessibleName()=="Mesa shader cache limit");
    for(int gb:{1,2,4,8,0}){
        cache->setCurrentIndex(cache->findData(gb));
        cache->activated(cache->currentIndex());
        QFile file(preferences::cacheConfig());
        if(!gb) REQUIRE(!file.exists());
        else REQUIRE(file.open(QFile::ReadOnly) && file.readAll()=="MESA_SHADER_CACHE_MAX_SIZE="+QByteArray::number(gb)+"G\n");
    }
    REQUIRE(!preferences::cacheLimit(17));
    QThreadPool::globalInstance()->waitForDone();
}
