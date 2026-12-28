#define SYSVOID_STEAM_TEST
#include "../src/steam.cpp"

#define CHECK(x) do { if (!(x)) qFatal("Check failed at line %d: %s",__LINE__,#x); } while (false)

int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    Result counts;
    CHECK(options(marker+"a "+legacy+hud+"%command%",mode+hud,counts)==marker+"a "+mode+hud+"%command%");
    counts={};
    for (auto tools:{mode,hud,mode+hud}) {
        for (QByteArray input:{"","-novid -high","%command% -v","FOO=1 %command% -windowed"}) {
            auto value=options(input,tools,counts);
            CHECK(value.contains(tools+"%command%"));
            CHECK(options(value,tools,counts)==value);
            CHECK(options(value,{},counts)==input);
            CHECK(options(options(value,hud,counts),{},counts)==input);
        }
    }
    for (auto input:{"gamescope -- %command%","mangohud %command%","%command% %command%","-v; echo test"}) {
        try { options(input,mode,counts); CHECK(false); } catch (Invalid &) {}
    }
    QTemporaryDir dir;
    CHECK(dir.isValid());
    QSettings prefs(dir.filePath("gaming.ini"),QSettings::IniFormat);
    const GamingOptions defaults(prefs);
    CHECK(defaults.mode && !defaults.hud);
    prefs.setValue("autoMode",false);
    prefs.setValue("autoHud",true);
    const GamingOptions saved(prefs);
    CHECK(!saved.mode && saved.hud);
    auto root=dir.path();
    auto config=root+"/userdata/123/config";
    CHECK(QDir().mkpath(config) && QDir().mkpath(root+"/config"));
    CHECK(QDir().mkpath(root+"/steamapps") && QDir().mkpath(root+"/other drive/steamapps"));
    CHECK(writePrivate(root+"/config/loginusers.vdf",R"("users" { "76561197960265851" { "MostRecent" "1" } "76561197960265852" { "MostRecent" "0" } })"));
    CHECK(account(root)=="123");
    CHECK(writePrivate(root+"/steamapps/libraryfolders.vdf","\"libraryfolders\" { \"1\" { \"path\" \""+root.toUtf8()+"/other drive\" } }"));
    CHECK(writePrivate(root+"/other drive/steamapps/appmanifest_42.acf",R"("AppState" {"appid" "42" "name" "Test"})"));
    CHECK(writePrivate(root+"/steamapps/appmanifest_44.acf",R"("AppState" {"appid" "44" "name" "Proton Experimental"})"));
    CHECK(installed(root)==QSet<QByteArray>{"42"});
    auto path=config+"/localconfig.vdf";
    QByteArray original=R"("UserLocalConfigStore" { "Software" { "Valve" { "Steam" { "Apps" {
        // preserve comments and escapes
        "42" { "LaunchOptions" "-arg \"hello world\"" }
        "43" { "LastPlayed" "123" }
        "44" { "LaunchOptions" "gamescope -- %command%" }
    } } } } })";
    CHECK(writePrivate(path,original));
    CHECK(syncGames(root,true,true).contains("Applied"));
    auto changed=readFile(path);
    CHECK(changed.contains(mode+hud+"%command% -arg"));
    CHECK(readFile(path+".sysvoid-backup")==original);
    CHECK(recover(changed,original).data==original);
    auto manual=changed;
    manual.replace("hello world","user edit");
    CHECK(recover(manual,original).data==manual);
    auto later=changed,expected=original;
    later.replace("123","456");
    expected.replace("123","456");
    CHECK(recover(later,original).data==expected);
    CHECK(syncGames(root,true,true).contains("Applied"));
    CHECK(readFile(path+".sysvoid-backup")==original);
    CHECK(syncGames(root,false,false).contains("off"));
    CHECK(readFile(path)==original);
    Result totals;
    auto added=update(original,{"43","44","45"},mode,totals);
    CHECK(totals.applied==2 && totals.skipped==1 && added.count(marker)==2);
    CHECK(update(added,{"43","44","45"},mode,totals)==added);
    CHECK(!update(added,{}, {},totals).contains(marker));
    CHECK(writePrivate(path,original.chopped(1)));
    CHECK(syncGames(root,true,false).contains("Could not"));
    CHECK(readFile(path)==original.chopped(1));
    return 0;
}
