#include "display.h"
#include "hardware.h"
#include "theme.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/sysvoid-refresh.lock");
    if (!lock.tryLock()) return 1;
    QSettings settings("sysvoid-os","gaming");
    bool autoRun=app.arguments().contains("--auto");
    if (autoRun && !settings.value("fastDisplay",false).toBool()) return 0;
    auto data=sysvoid::probe("/usr/bin/kscreen-doctor",{"-j"});
    auto outputs=QJsonDocument::fromJson(data.toUtf8()).object()["outputs"].toArray();
    auto targets=display::targets(outputs);
    if (targets.isEmpty()) {
        if (!autoRun) QMessageBox::information(nullptr,"Refresh rates",outputs.isEmpty()?"Display information is unavailable. Use Display settings.":"No higher refresh rate found at your current resolution.");
        return 0;
    }
    QStringList apply,rollback,summary;
    for (auto t:targets) {
        auto prefix="output."+t.name+".mode.";
        apply<<prefix+t.best;
        rollback<<prefix+t.original;
        summary<<QString("%1   %2 Hz").arg(t.name).arg(t.hz,0,'f',2);
    }
    auto run=[](const QStringList &args){return QProcess::execute("/usr/bin/kscreen-doctor",args)==0;};
    if (autoRun) {settings.setValue("fastDisplay",false);settings.sync();}
    QMessageBox ask(QMessageBox::Question,"Refresh rates","",QMessageBox::Yes|QMessageBox::No);
    lake::style(ask);
    ask.setDefaultButton(QMessageBox::No);
    ask.setInformativeText(summary.join("\n"));
    int left=15;
    auto tick=[&]{ask.setText(QString("Keep these refresh rates? Reverting in %1 seconds.").arg(left));};
    QTimer timer;
    QObject::connect(&timer,&QTimer::timeout,&ask,[&]{if (--left<=0) ask.reject();else tick();});
    if (run(apply)) {
        tick();timer.start(1000);
        if (ask.exec()==QMessageBox::Yes) {
            if (autoRun) settings.setValue("fastDisplay",true);
            return 0;
        }
    }
    if (!run(rollback)) QMessageBox::warning(nullptr,"Display","Check your display settings. The previous modes could not be restored.");
    return 1;
}
