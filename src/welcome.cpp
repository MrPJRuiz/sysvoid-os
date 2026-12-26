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
    QWidget window;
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
    label("Choose what to install. You can return anytime in Settings → Gaming → Gaming Setup.");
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
    auto libs=option("32-bit app support","Local OpenGL and Vulkan libraries for older apps and games.");
    list->addSpacing(10);
    auto steam=option("Steam","Download and set up Steam. Includes 32-bit support.");
    list->addSpacing(10);
    auto ge=option("GE-Proton 11-20","Optional compatibility tool for Windows games (572 MiB download). Steam supplies Linux Runtime 4 when needed.");
    list->addSpacing(10);
    auto eac=option("Proton Easy Anti-Cheat Runtime","Request the runtime through Steam for compatible games.");
    auto status=label("Steam requires internet access and may ask you to sign in or confirm the runtime.");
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
    QObject::connect(later,&QPushButton::clicked,&window,&QWidget::close);
    QObject::connect(ge,&QCheckBox::toggled,[&](bool on){ if (on) steam->setChecked(true); });
    QObject::connect(eac,&QCheckBox::toggled,[&](bool on){ if (on) steam->setChecked(true); });
    QObject::connect(steam,&QCheckBox::toggled,[&](bool on){
        if (on) libs->setChecked(true);
        else { eac->setChecked(false); ge->setChecked(false); }
    });
    QObject::connect(libs,&QCheckBox::toggled,[&](bool on){
        if (!on) steam->setChecked(false);
        go->setEnabled(on);
    });
    eac->setChecked(true);
    ge->setChecked(true);

    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    QTimer retry;
    retry.setSingleShot(true);
    enum class Step { Packages, Steam, Proton };
    Step step=Step::Packages;
    auto prepare=[&]{
        step=Step::Steam;
        status->setText("Downloading and verifying the Steam launcher…");
        process.start("/usr/libexec/sysvoid-prepare-steam",QStringList{});
    };
    QObject::connect(&retry,&QTimer::timeout,prepare);
    QObject::connect(go,&QPushButton::clicked,[&]{
        card->setEnabled(false);
        for (auto b:{skip,later,go}) b->setEnabled(false);
        if (steam->isChecked() && QFile::exists("/usr/games/steam")) { prepare(); return; }
        step=Step::Packages;
        status->setText("Enter your administrator password to install the selected components.");
        process.start("/usr/bin/pkexec",{"/usr/libexec/sysvoid-install-games",steam->isChecked()?"steam":"compat32"});
    });
    QObject::connect(&process,&QProcess::readyRead,[&]{
        process.readAll();
        if (step==Step::Packages) status->setText("Installing local packages…");
    });
    QObject::connect(&process,&QProcess::errorOccurred,[&]{
        card->setEnabled(true);
        for (auto b:{skip,later,go}) b->setEnabled(true);
        status->setText("Could not run the installer. Try again from Settings → Gaming.");
    });
    QObject::connect(&process,&QProcess::finished,[&](int code,QProcess::ExitStatus exit){
        if (exit==QProcess::NormalExit && !code) {
            if (!steam->isChecked()) { finish(); return; }
            if (step==Step::Packages) { prepare(); return; }
            if (step==Step::Steam && ge->isChecked()) {
                step=Step::Proton;
                status->setText("Downloading and verifying GE-Proton (572 MiB). Keep setup open.");
                process.start("/usr/libexec/sysvoid-prepare-proton",QStringList{});
                return;
            }
            QStringList args;
            if (eac->isChecked()) args << "steam://install/1826330";
            if (QProcess::startDetached("/usr/games/steam",args)) { finish(); return; }
            status->setText("Could not open Steam. Retry from Settings → Gaming.");
        } else if (step==Step::Proton) {
            status->setText(code==12 ? "Existing Steam or GE-Proton files need attention. Uncheck GE-Proton to continue." :
                code==10 ? "GE-Proton download failed. Retry or uncheck GE-Proton to continue." :
                "Could not verify or extract GE-Proton. Check disk space or uncheck it to continue.");
        } else if (step==Step::Steam && code==10) {
            status->setText("Local packages installed. Steam download unavailable. Retrying in one minute. Close to stop.");
            retry.start(60000);
            return;
        } else if (step==Step::Steam) {
            status->setText(code==12 ? "Existing Steam files found. Open Steam to repair the installation." :
                                      "Could not verify or unpack Steam. Check disk space and retry.");
        } else {
            status->setText(code==126 ? "Authorization canceled. You can try again." :
                                        "Setup failed. Check administrator access and available disk space, then retry.");
        }
        card->setEnabled(true);
        for (auto b:{skip,later,go}) b->setEnabled(true);
    });
    window.resize(570,window.sizeHint().height());
    window.show();
    return app.exec();
}
