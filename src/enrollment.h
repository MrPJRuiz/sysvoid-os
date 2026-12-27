#pragma once
#include "theme.h"
#include "hardware.h"

namespace enrollment {
inline const QString cert="/var/lib/dkms/mok.pub";
inline QString generate() {
    return QString::number(QRandomGenerator::system()->bounded(100000000)).rightJustified(8,'0');
}
inline bool enrolled() {
    QProcess p;
    p.start("/usr/bin/mokutil",{"--test-key",cert});
    return p.waitForFinished(3000) && p.exitStatus()==QProcess::NormalExit && p.exitCode()==0;
}
inline bool relevant() {
    return QFile::exists(cert) && sysvoid::secureBoot()=="Enabled";
}
inline bool instructions(QWidget *owner,QString pin,bool request=false) {
    QDialog d(owner);
    d.setWindowTitle("Secure Boot  ·  NVIDIA");
    lake::style(d);
    auto v=new QVBoxLayout(&d);
    v->setContentsMargins(24,20,24,20);
    v->setSpacing(14);
    auto heading=new QLabel("Save your one-time code");
    heading->setStyleSheet("font-size:23px;font-weight:600");
    v->addWidget(heading);
    auto panel=new QFrame;
    panel->setObjectName("enrollment");
    panel->setMinimumHeight(112);
    panel->setStyleSheet("QFrame#enrollment{background:#17293b;border:2px solid #efc06f;border-radius:16px}QLabel{color:#ffe1a5;}");
    auto block=new QVBoxLayout(panel);
    block->setContentsMargins(12,12,12,12);
    auto caption=new QLabel("Secure Boot   •   NVIDIA driver key");
    caption->setAlignment(Qt::AlignCenter);
    block->addWidget(caption);
    auto digits=new QLabel(pin);
    digits->setStyleSheet("font-size:34px;font-weight:600;letter-spacing:6px");
    digits->setMinimumHeight(56);
    digits->setAlignment(Qt::AlignCenter);
    block->addWidget(digits);
    v->addWidget(panel);
    auto text=[&](QString s){
        auto l=new QLabel(s);
        l->setWordWrap(true);
        v->addWidget(l);
    };
    text("Keep these eight digits private. You’ll need them once to approve this PC’s NVIDIA signing key after restarting.");
    text("<b>1 &nbsp; Press any key</b> on the blue MOK screen. sysVoid OS requests 30 seconds. Press right away if the countdown is shorter.");
    text("<b>2 &nbsp; Use the arrow keys and Enter</b> to select <b>Enroll MOK → Continue → Yes</b>.");
    text("<b>3 &nbsp; At Password</b>, enter all eight digits, including any leading zeros. Nothing appears while you type. Press <b>Enter</b>.");
    text("<b>4 &nbsp; Choose Reboot.</b> If you miss the prompt, check Settings → Gaming → Graphics and devices for enrollment status and another code.");
    auto saved=new QCheckBox("I saved my enrollment code");
    v->addWidget(saved);
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Cancel);
    auto ok=buttons->addButton(request?"Request enrollment":"Continue",QDialogButtonBox::AcceptRole);
    ok->setObjectName("go");
    ok->setStyleSheet("QPushButton#go:disabled{background:#647481;color:#e1e8ec}");
    ok->setEnabled(false);
    QObject::connect(saved,&QCheckBox::toggled,ok,&QWidget::setEnabled);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    v->addWidget(buttons);
    d.resize(550,580);
    return d.exec()==QDialog::Accepted;
}
inline void controls(QVBoxLayout *page,QWidget *owner) {
    if (!relevant()) return;
    if (enrolled()) {
        page->addWidget(new QLabel("Secure Boot  ·  Local driver key enrolled"));
        return;
    }
    auto button=new QPushButton("Driver key unconfirmed  ·  Review or request enrollment");
    page->addWidget(button);
    QObject::connect(button,&QPushButton::clicked,owner,[owner]{
        const auto pin=generate();
        if (!instructions(owner,pin,true)) return;
        QProgressDialog wait("Requesting enrollment…",QString(),0,0,owner);
        wait.setWindowModality(Qt::WindowModal);
        wait.setCancelButton(nullptr);
        wait.setMinimumDuration(0);
        wait.show();
        QProcess p;
        p.start("/usr/bin/pkexec",{"/usr/local/sbin/sysvoid-enroll"});
        p.write(pin.toLatin1()+"\n");
        p.closeWriteChannel();
        while (p.state()!=QProcess::NotRunning) {p.waitForFinished(100);QCoreApplication::processEvents();}
        wait.close();
        auto output=p.readAllStandardOutput();
        if (p.exitStatus()==QProcess::NormalExit && !p.exitCode() && output.contains("SYSVOID_QUEUED"))
            QMessageBox::information(owner,"Secure Boot",output.contains("SYSVOID_SHORT_MOK")?
                "Enrollment queued. The 30-second timeout was not accepted. Press a key immediately on the blue screen and enter your saved code.":
                "Enrollment queued. Restart and press any key within 30 seconds on the blue screen. Enter your saved code when asked.");
        else if (p.exitCode()==31)
            QMessageBox::warning(owner,"Secure Boot","Another request is pending. Use its original code or resolve it in MOK Manager first. This new code is inactive.");
        else QMessageBox::warning(owner,"Secure Boot","Enrollment could not be confirmed. Do not use this new code. Check administrator access and firmware settings.");
    });
}
}
