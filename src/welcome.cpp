#include "theme.h"
#include <QDBusConnection>

int main(int argc, char **argv) {
    QApplication app(argc,argv);
    QSettings settings("sysvoid-os","welcome");
    if (app.arguments().contains("--first-login") && settings.value("done",false).toBool()) return 0;
    if (!QDBusConnection::sessionBus().registerService("org.sysvoid.Welcome")) return 0;
    if (QFile::exists("/run/live/medium/live/filesystem.squashfs")) {
        QMessageBox::information(nullptr,"Gaming Setup","Sign in after installing sysVoid OS to set up gaming.");
        return 0;
    }
    struct Window : QWidget {
        bool busy=false;
        void closeEvent(QCloseEvent *e) override {
            if (busy) {e->ignore();showMinimized();} else QWidget::closeEvent(e);
        }
    } window;
    window.setObjectName("base");
    window.setWindowTitle("Gaming Setup");
    window.setWindowIcon(lake::icon("start"));
    lake::style(window);
    auto column=new QVBoxLayout(&window);
    column->setContentsMargins(32,26,32,26);
    column->setSpacing(14);
    auto header=new QHBoxLayout;
    auto wolf=new QLabel;
    wolf->setPixmap(lake::icon("start").pixmap(56,56));
    header->addWidget(wolf);
    header->addSpacing(12);
    auto title=new QLabel("Ready to play?");
    title->setStyleSheet("font:600 29px 'Noto Sans'");
    header->addWidget(title,1);
    column->addLayout(header);
    auto label=[&](QString text) {
        auto l=new QLabel(text);
        l->setWordWrap(true);
        column->addWidget(l);
        return l;
    };
    auto intro=label("Choose what to install. You can return anytime in Settings → Gaming → Gaming Setup.");
    auto card=new QFrame;
    card->setObjectName("card");
    auto list=new QVBoxLayout(card);
    list->setContentsMargins(18,16,18,16);
    list->setSpacing(5);
    column->addWidget(card);
    auto option=[&](QString name,QString description) {
        auto check=new QCheckBox(name);
        check->setStyleSheet("font:600 16px 'Noto Sans';spacing:9px");
        list->addWidget(check);
        auto desc=new QLabel(description);
        desc->setWordWrap(true);
        desc->setIndent(25);
        list->addWidget(desc);
        return check;
    };
    auto eac=option("Easy Anti-Cheat","Install Epic’s Linux service for this account and request the Proton runtime in Steam. Supported games only.");
    list->addSpacing(10);
    auto steam=option("Steam and 32-bit support","Install Steam with the graphics libraries older games need.");
    auto libs=new QCheckBox("Install only the 32-bit libraries");
    list->addWidget(libs);
    list->addSpacing(10);
    auto ge=option("GE-Proton 11-20","Additional compatibility for Windows games. Downloads 572 MiB.");
    auto progress=new QFrame;
    progress->setObjectName("card");
    auto grid=new QGridLayout(progress);
    grid->setContentsMargins(20,18,20,18);
    grid->setVerticalSpacing(22);
    grid->setHorizontalSpacing(12);
    column->addWidget(progress);
    progress->hide();
    enum Row { Anti, Client, Compatibility };
    QLabel *state[3],*name[3];
    const QStringList icons{"pref-anti","pref-steam","games"};
    for(int i=0;i<3;++i) {
        auto image=new QLabel;
        image->setPixmap(lake::icon(icons[i]).pixmap(32,32));
        grid->addWidget(image,i,0);
        name[i]=new QLabel;
        grid->addWidget(name[i],i,1);
        state[i]=new QLabel;
        state[i]->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        grid->addWidget(state[i],i,2);
    }
    grid->setColumnStretch(1,1);
    auto bar=new QProgressBar;
    bar->setRange(0,0);
    bar->setFixedHeight(5);
    bar->setStyleSheet("QProgressBar{border:none;background:transparent}QProgressBar::chunk{background:"+lake::accent()+";border-radius:2px}");
    grid->addWidget(bar,3,0,1,3);
    auto status=label("One administrator prompt. Downloads require internet. Steam may ask you to sign in or confirm the runtime.");
    status->setStyleSheet("color:"+lake::accent());
    auto buttons=new QHBoxLayout;
    column->addLayout(buttons);
    auto skip=new QPushButton("Skip setup");
    auto later=new QPushButton("Remind me later");
    auto go=new QPushButton("Install");
    go->setObjectName("go");
    buttons->addWidget(skip);
    buttons->addWidget(later);
    buttons->addStretch();
    buttons->addWidget(go);
    auto finish=[&]{ settings.setValue("done",true); window.close(); };
    QObject::connect(skip,&QPushButton::clicked,finish);
    QObject::connect(ge,&QCheckBox::toggled,[&](bool on){ if (on) steam->setChecked(true); });
    QObject::connect(eac,&QCheckBox::toggled,[&](bool on){ if (on) steam->setChecked(true); });
    QObject::connect(steam,&QCheckBox::toggled,[&](bool on){
        libs->setVisible(!on);
        libs->setChecked(!on);
        if (!on) { eac->setChecked(false); ge->setChecked(false); }
        go->setEnabled(on || libs->isChecked());
    });
    QObject::connect(libs,&QCheckBox::toggled,[&](bool on){go->setEnabled(on || steam->isChecked());});
    eac->setChecked(true);
    ge->setChecked(true);

    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    QTimer retry;
    retry.setSingleShot(true);
    enum class Step { Packages, Steam, Proton };
    Step step=Step::Packages;
    int failures=0;
    bool inEos=false,complete=false;
    auto mark=[&](Row i,QString text){
        state[i]->setText(text);
        state[i]->setStyleSheet(text=="✓ Ready"?"font-weight:600;color:"+lake::accent():"");
    };
    auto stop=[&](QString message,bool success=false){
        window.busy=false;
        complete=success;
        bar->hide();
        intro->setText(message);
        title->setText(success?"Gaming setup complete":"Setup needs attention");
        status->setText(success?"You can change these options in Settings → Gaming.":"You can change your selections and try again.");
        if (success) settings.setValue("done",true);
        later->setVisible(!success);
        later->setText("Change options");
        go->setText(success?"Done":"Retry");
        go->show();
        if (window.isMinimized()) QProcess::startDetached("/usr/bin/notify-send",{"Gaming Setup",title->text()});
    };
    QObject::connect(later,&QPushButton::clicked,[&]{
        if (window.busy) {
            if (retry.isActive()) {retry.stop();stop("Automatic retry stopped.");}
            else window.showMinimized();
        } else if (card->isVisible()) window.close();
        else {
            progress->hide();card->show();skip->show();
            title->setText("Ready to play?");
            intro->setText("Choose the components you want to install.");
            later->setText("Remind me later");go->setText("Install");
            status->setText("Steam and Epic’s service require an internet connection.");
        }
    });
    auto download=[&]{
        const bool proton=step==Step::Proton;
        mark(proton?Compatibility:Client,"Downloading…");
        status->setText(proton?"Downloading and verifying GE-Proton.":"Checking the Steam launcher and downloading any missing files.");
        later->setText("Hide");
        process.start(proton?"/usr/libexec/sysvoid-prepare-proton":"/usr/libexec/sysvoid-prepare-steam",QStringList{});
    };
    QObject::connect(&retry,&QTimer::timeout,download);
    QObject::connect(go,&QPushButton::clicked,[&]{
        if (complete) {finish();return;}
        window.busy=true;
        card->hide();skip->hide();go->hide();progress->show();bar->show();
        later->setText("Hide");
        title->setText("Getting ready for gaming");
        intro->setText("Keep using your desktop. Hide minimizes this window to the taskbar.");
        name[Anti]->setText("Easy Anti-Cheat");
        name[Client]->setText(steam->isChecked()?"Steam and 32-bit support":"32-bit support");
        name[Compatibility]->setText("GE-Proton 11-20");
        mark(Anti,eac->isChecked()?"Waiting":"Skipped");
        mark(Client,"Installing…");
        mark(Compatibility,ge->isChecked()?"Waiting":"Skipped");
        step=Step::Packages;inEos=false;failures=0;
        status->setText("Approve the administrator prompt to install local packages.");
        QString mode=eac->isChecked()?"gaming":steam->isChecked()?"steam":"compat32";
        process.start("/usr/bin/pkexec",{"/usr/libexec/sysvoid-install-games",mode});
    });
    QObject::connect(&process,&QProcess::readyRead,[&]{
        while (process.canReadLine()) {
            auto line=process.readLine().trimmed();
            if (step!=Step::Packages || inEos) continue;
            if (line=="SYSVOID_EOS") {
                inEos=true;
                mark(Client,"Libraries ready");
                mark(Anti,"Installing…");
                status->setText("Installing Epic’s Linux service and checking access for your account.");
            } else status->setText("Installing 32-bit libraries from the local package cache.");
        }
    });
    QObject::connect(&process,&QProcess::errorOccurred,[&](QProcess::ProcessError error){
        if (error==QProcess::FailedToStart) stop("Could not start the installer.");
    });
    QObject::connect(&process,&QProcess::finished,[&](int code,QProcess::ExitStatus exit){
        Row row=step==Step::Proton?Compatibility:step==Step::Packages && inEos?Anti:Client;
        if (exit!=QProcess::NormalExit || code) {
            if (step!=Step::Packages && code==10 && failures++<3) {
                mark(row,"Retrying…");
                status->setText("Download unavailable. Trying again in one minute.");
                later->setText("Stop retrying");
                retry.start(60000);
                return;
            }
            mark(row,"Needs attention");
            if (row==Anti) stop(code==21?"Epic’s download differs from the verified version. It was not run. Check for a sysVoid update.":
                code==20?"Could not reach Epic after several tries. Check your connection or continue without Easy Anti-Cheat.":
                "Could not verify Epic’s service and account access.");
            else if (step==Step::Packages) stop(code==126?"Authorization canceled.":"Could not install local packages. Check administrator access and free space.");
            else stop(code==12?"Existing files need attention. Check your Steam installation.":"The download or file verification failed. Check your connection and disk space.");
            return;
        }
        if (step==Step::Packages && eac->isChecked()) mark(Anti,"✓ Ready");
        if (step==Step::Packages && steam->isChecked()) {step=Step::Steam;download();return;}
        mark(row,"✓ Ready");
        if (step==Step::Steam && ge->isChecked()) {step=Step::Proton;failures=0;download();return;}
        if (!steam->isChecked()) {stop("32-bit support installed.",true);return;}
        QStringList args;
        if (eac->isChecked()) args<<"steam://install/1826330";
        if (!QProcess::startDetached("/usr/games/steam",args)) {stop("Could not start Steam.");return;}
        stop(eac->isChecked()?"Epic’s service is verified. Steam received the Proton Easy Anti-Cheat Runtime request. Sign in to Steam to finish any remaining prompts.":"Sign in to Steam to finish setup.",true);
    });
    window.resize(560,window.sizeHint().height());
    window.show();
    return app.exec();
}
