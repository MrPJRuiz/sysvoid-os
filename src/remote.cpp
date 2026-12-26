#include "theme.h"
#include "access.h"
using namespace accessSetup;

static QLabel *note(QString text){
    auto l=new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    return l;
}
static QString commands(QJsonObject d){
    auto target=d["user"].toString()+"@"+d["ip"].toString();
    auto port=QString::number(d["port"].toInt());
    QStringList lines;
    if(d["mode"]!="files") lines<<"ssh -p "+port+" "+target;
    if(d["mode"]!="shell") lines<<"sftp -P "+port+" "+target;
    return lines.join("\n");
}
static bool authorize(QWidget *parent,QStringList args){
    QProcess p;
    p.setProgram("/usr/bin/pkexec");
    p.setArguments(QStringList{"/usr/libexec/sysvoid-access"}+args);
    QEventLoop wait;
    QObject::connect(&p,&QProcess::finished,&wait,&QEventLoop::quit);
    p.start();
    if(!p.waitForStarted()) return false;
    parent->setEnabled(false);
    if(p.state()!=QProcess::NotRunning) wait.exec(QEventLoop::ExcludeUserInputEvents);
    parent->setEnabled(true);
    if(p.exitStatus()==QProcess::NormalExit && p.exitCode()==0) return true;
    auto error=QString::fromUtf8(p.readAllStandardError()).trimmed();
    QMessageBox::warning(parent,"SSH and SFTP",error.isEmpty()?"Changes were not applied.":error);
    return false;
}

class Setup : public QWizard {
    QString name=account(getuid());
    QList<Network> links;
    QComboBox *network=new QComboBox, *mode=new QComboBox, *auth=new QComboBox;
    QSpinBox *port=new QSpinBox;
    QCheckBox *trust=new QCheckBox("I trust this private network"), *boot=new QCheckBox("Start on this network after reboot");
    QLineEdit *pub=new QLineEdit;
    QLabel *review=note("");
    QJsonObject target;
    const QStringList modes{"both","files","shell"};
    QVBoxLayout *step(QString title,QString intro){
        auto page=new QWizardPage;
        page->setTitle(title);
        auto layout=new QVBoxLayout(page);
        layout->setSpacing(14);
        layout->addWidget(note(intro));
        addPage(page);
        return layout;
    }
public:
    Setup(QWidget *parent):QWizard(parent){
        setWindowTitle("SSH and SFTP setup");
        setWizardStyle(QWizard::ModernStyle);
        setOption(QWizard::NoBackButtonOnStartPage);
        setButtonText(FinishButton,"Enable access");
        resize(600,500);
        auto saved=state();
        auto start=step("1   ·   Choose access","Allow remote connections to your local account ("+name+"). Applying a new setup replaces the previous account and key.");
        mode->addItems({"Shell and SFTP","SFTP only","Shell only"});
        mode->setCurrentIndex(qMax(0,modes.indexOf(saved["mode"].toString())));
        start->addWidget(mode);
        start->addWidget(note("File-only mode blocks shell sessions and forwarding. It uses your account’s file permissions and does not confine access to your home folder."));
        start->addWidget(note("Sign-in method"));
        auth->addItems({"Ed25519 public key (recommended)","Existing account password"});
        start->addWidget(auth);
        auto keys=new QHBoxLayout;
        pub->setPlaceholderText("Paste the connecting computer’s public key");
        if(saved["user"]==name) pub->setText(saved["key"].toString());
        keys->addWidget(pub);
        auto import=new QPushButton("Import .pub");
        keys->addWidget(import);
        start->addLayout(keys);
        start->addWidget(note("Keep private keys on the connecting computer. Password mode uses your existing login password."));
        connect(import,&QPushButton::clicked,this,[this]{
            QFile f(QFileDialog::getOpenFileName(this,"Import public key",QDir::homePath(),"Public keys (*.pub)"));
            if(f.open(QIODevice::ReadOnly)) pub->setText(publicKey(QString::fromUtf8(f.read(8192))));
        });
        connect(auth,&QComboBox::currentIndexChanged,this,[=,this](int i){pub->setEnabled(!i); import->setEnabled(!i);});
        auto net=step("2   ·   Trusted network","Choose a connected private IPv4 network. Only devices on this subnet may sign in. Avoid shared or public networks.");
        links=networks();
        for(auto n:links) network->addItem(n.device+"   ·   "+n.ip+"   ·   "+n.subnet);
        if(links.isEmpty()) network->setPlaceholderText("Connect to a private network and reopen setup");
        net->addWidget(network);
        net->addWidget(trust);
        net->addWidget(note("Listening port"));
        port->setRange(1,65535);
        port->setValue(saved["port"].toInt(22));
        net->addWidget(port);
        boot->setChecked(saved["startup"].toBool());
        net->addWidget(boot);
        net->addWidget(note("Leave startup off for access until the next reboot. Network profiles can be reused on wired connections. Disable access before changing locations."));
        net->addStretch();
        auto finish=step("3   ·   Review and enable","You’ll be asked for administrator approval. Root login and forwarding are blocked.");
        review->setObjectName("card");
        finish->addWidget(review);
        finish->addStretch();
    }
    bool validateCurrentPage() override {
        QString error;
        if(currentId()==0 && !auth->currentIndex() && publicKey(pub->text()).isEmpty())
            error="Import or paste a valid ssh-ed25519 public key.";
        if(currentId()==1){
            if(network->currentIndex()<0 || !trust->isChecked()) error="Choose a private network and confirm you trust it.";
            else {
                auto n=links.at(network->currentIndex());
                target={{"user",name},{"port",port->value()},{"mode",modes.at(mode->currentIndex())},
                    {"password",auth->currentIndex()==1},{"key",publicKey(pub->text())},
                    {"startup",boot->isChecked()},{"uuid",n.uuid},{"ip",n.ip},{"subnet",n.subnet}};
                review->setText(name+"   ·   "+mode->currentText()+"\n"+auth->currentText()+"\n\n"+
                    n.device+"   ·   "+n.subnet+"\n"+(boot->isChecked()?"Start after reboot":"Until reboot")+"\n\n"+commands(target));
            }
        }
        if(!error.isEmpty()){QMessageBox::warning(this,"Check setup",error);return false;}
        return currentId()!=2 || authorize(this,{"apply",QString::fromUtf8(QJsonDocument(target).toJson(QJsonDocument::Compact))});
    }
};

int main(int argc,char **argv){
    QApplication app(argc,argv);
    app.setApplicationDisplayName("SSH and SFTP");
    QWidget window;
    window.setObjectName("base");
    window.setWindowTitle("SSH and SFTP");
    window.setWindowIcon(lake::icon("terminal"));
    lake::style(window);
    auto layout=new QVBoxLayout(&window);
    layout->setContentsMargins(28,22,28,22);
    layout->setSpacing(14);
    auto heading=note("SSH and SFTP");
    heading->setStyleSheet("font-size:26px;font-weight:600");
    layout->addWidget(heading);
    auto status=note("");
    status->setObjectName("card");
    layout->addWidget(status);
    auto output=note("");
    output->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(output);
    auto buttons=new QHBoxLayout;
    layout->addLayout(buttons);
    auto copy=new QPushButton("Copy commands");
    auto disable=new QPushButton("Disable access");
    auto setup=new QPushButton("Set up access");
    setup->setObjectName("go");
    buttons->addWidget(copy);
    buttons->addStretch();
    buttons->addWidget(disable);
    buttons->addWidget(setup);
    const bool live=QFile::exists("/run/live/medium/live/filesystem.squashfs");
    auto refresh=[&]{
        auto d=state();
        bool active=run("/usr/bin/systemctl",{"is-active",unit});
        bool configured=!d.isEmpty() || active;
        setup->setEnabled(!live && !account(getuid()).isEmpty());
        setup->setText(configured?"Change access":"Set up access");
        disable->setVisible(configured);
        copy->setVisible(active);
        status->setText(active?"On   ·   "+d["user"].toString()+"   ·   "+d["subnet"].toString():
            configured?"Paused   ·   Check your trusted network or change access.":"Off   ·   Incoming remote access is disabled.");
        QString identity;
        if(active) run("/usr/bin/ssh-keygen",{"-lf",key+".pub"},&identity);
        output->setText(live?"Install sysVoid OS before enabling incoming connections.":
            active?commands(d)+"\n\nVerify the host fingerprint on your other device.\n"+identity.section(' ',1,1):
            "Connect from another computer using a terminal or transfer files over SFTP. Setup is limited to your account on a trusted private network.");
    };
    QObject::connect(copy,&QPushButton::clicked,[]{QApplication::clipboard()->setText(commands(state()));});
    QObject::connect(disable,&QPushButton::clicked,[&]{authorize(&window,{"off"});refresh();});
    QObject::connect(setup,&QPushButton::clicked,[&]{Setup wizard(&window);wizard.exec();refresh();});
    refresh();
    window.resize(640,380);
    window.show();
    return app.exec();
}
