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
    auto cache=panel.findChild<QComboBox*>();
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
