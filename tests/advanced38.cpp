#include "panels35.h"

int main(int argc,char **argv){
    QTemporaryDir home;
    if(!home.isValid())return 1;
    qputenv("XDG_CONFIG_HOME",home.path().toUtf8());
    qputenv("HOME",home.path().toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS","unix:path=/nonexistent-sysvoid-test");
    QApplication app(argc,argv);
    QWidget panel;
    auto rows=new QVBoxLayout(&panel);
    panels::corners(rows);
    panels::powerTimers(rows);
    auto select=[&](QString label,QString text){
        for(auto box:panel.findChildren<QComboBox*>()){
            if(box->accessibleName()!=label)continue;
            int i=box->findText(text);
            if(i<0)break;
            box->setCurrentIndex(i);
            box->activated(i);
            return;
        }
        qFatal("Missing option %s",qPrintable(text));
    };
    select("Top left","Lock screen");
    select("Bottom right","Overview");
    panels::Config edges{"kwinrc","ElectricBorders"},overview{"kwinrc","Effect-overview"};
    if(edges.get("TopLeft",QString())!="LockScreen" || overview.get("BorderActivate",QList<int>())!=QList<int>{3})return 2;
    select("Top left","Overview");
    if(!overview.get("BorderActivate",QList<int>()).contains(3))return 3;
    select("Screen and sleep","On battery");
    select("When I close the lid","Lock screen");
    select("Screen and sleep","Plugged in");
    select("When I close the lid","Sleep");
    auto action=[](QString profile){
        KConfig c("powerdevilrc",KConfig::SimpleConfig);
        return c.group(profile).group("SuspendAndShutdown").readEntry("LidAction",-1);
    };
    if(action("AC")!=1 || action("Battery")!=32 || action("LowBattery")!=-1)return 4;
    select("When I close the lid","System default");
    if(action("AC")!=-1 || action("Battery")!=32)return 5;
    panels::Config{"kwinrulesrc","General"}.put("Order",QStringList{"sample"},&panel);
    panels::Config rule{"kwinrulesrc","sample"};
    rule.put("Description",QString("Sample"),&panel);
    panels::windowRules(rows);
    select("Keep above other windows","Always");
    if(!rule.get("above",false) || rule.get("aboverule",0)!=2)return 6;
    return 0;
}
