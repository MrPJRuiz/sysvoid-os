#include "../src/responsiveness.h"
#include "../src/boost.h"
#include "../src/display.h"
#define REQUIRE(x) do{if (!(x)) qFatal("Failed line %d",__LINE__);}while(false)
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    responsive::Load load{8192,4096,0,0,0};
    REQUIRE(load.warmMiB(false,false)==12);
    REQUIRE(!load.warmMiB(true,false) && !load.warmMiB(false,true));
    load.totalMiB=4096; REQUIRE(!load.warmMiB(false,false));
    load.totalMiB=16384; load.freeMiB=8192; REQUIRE(load.warmMiB(false,false)==24);
    load.freeMiB=1800; REQUIRE(!load.warmMiB(false,false));
    load.freeMiB=8100; load.memory=1; REQUIRE(!load.warmMiB(false,false));
    load.memory=0; load.io=5; REQUIRE(!load.warmMiB(false,false));
    load.io=0; load.cpu=-1; REQUIRE(!load.warmMiB(false,false));
    QTemporaryDir dir;
    QSettings s(dir.filePath("gaming.ini"),QSettings::IniFormat);
    auto defaults=boost::Plan(s,false);
    REQUIRE(defaults.profile==boost::Gaming && defaults.quiet && defaults.defer && defaults.awake && defaults.pause);
    REQUIRE(boost::Plan(s,true).power=="power-saver");
    REQUIRE(boost::arguments(s,true,{"test"})==QStringList{"test"});
    REQUIRE(boost::arguments(s,false,{"test"}).first()=="/usr/games/gamemoderun");
    s.setValue("profile",boost::Balanced);
    REQUIRE(!boost::Plan(s,false).gamemode && boost::Plan(s,false).power.isEmpty());
    s.setValue("profile",boost::Custom);
    for (auto key:{"boostCpu","boostQuiet","boostPause","boostAwake","boostDefer"}) s.setValue(key,false);
    auto custom=boost::Plan(s,false);
    REQUIRE(!custom.gamemode && !custom.quiet && !custom.pause && !custom.awake && !custom.defer);
    s.setValue("fpsLimit",999);
    REQUIRE(boost::limit(s)==500);
    REQUIRE(boost::arguments(s,false,{"/usr/bin/mangohud","test"}).count("/usr/bin/mangohud")==1);
    s.setValue("useDiscrete",true);
    REQUIRE(boost::arguments(s,true,{"test"}).first()!="/usr/bin/switcherooctl");
    auto fixture=QJsonDocument::fromJson(R"([{"name":"DP-1","enabled":true,"connected":true,"currentModeId":"1","modes":[
    {"id":"1","refreshRate":60,"size":{"width":1920,"height":1080}},
    {"id":"2","refreshRate":240,"size":{"width":800,"height":600}},
    {"id":"3","refreshRate":144,"size":{"width":1920,"height":1080}},
    {"id":"4","refreshRate":165,"interlaced":true,"size":{"width":1920,"height":1080}}]}])").array();
    auto changes=display::targets(fixture);
    REQUIRE(changes.size()==1 && changes.first().best=="3" && changes.first().original=="1");
    auto output=fixture.first().toObject();
    output["enabled"]=false;
    REQUIRE(display::targets({output}).isEmpty());
    output["enabled"]=true;
    output["currentModeId"]="3";
    REQUIRE(display::targets({output}).isEmpty());
}
