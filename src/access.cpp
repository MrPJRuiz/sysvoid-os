#include "access.h"
#include <sys/stat.h>
using namespace accessSetup;

static bool save(const QString &path,const QByteArray &bytes){
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) &&
           file.setPermissions(QFile::ReadOwner|QFile::WriteOwner|QFile::ReadGroup|QFile::ReadOther) &&
           file.write(bytes)==bytes.size() && file.commit();
}
static bool control(QString action){
    return run("/usr/bin/systemctl",{action,unit});
}
static int fail(const char *message){
    fprintf(stderr,"%s\n",message);
    return 1;
}
int main(int argc,char **argv){
    umask(0022);
    QCoreApplication app(argc,argv);
    auto args=app.arguments().mid(1);
    if(geteuid()!=0 || args.isEmpty() || QFile::exists("/run/live/medium/live/filesystem.squashfs")) return 1;
    QLockFile lock("/run/sysvoid-access.lock");
    if(!lock.tryLock(5000)) return fail("Another change is in progress.");
    auto previous=state();
    const bool refresh=args.first()=="network";
    if(refresh && previous.isEmpty()) return 0;
    if(args.first()=="off"){
        if(!control("stop")) return fail("Could not stop the SSH service.");
        for(auto path:{persistent,session,config,QString("/etc/sysvoid-os/authorized_key")})
            if(QFile::exists(path) && !QFile::remove(path)) return fail("Unable to clear the saved configuration.");
        return 0;
    }
    QJsonObject data;
    if(refresh) data=previous;
    else {
        if(args.first()!="apply" || args.size()!=2 || args[1].size()>4096) return 1;
        data=QJsonDocument::fromJson(args[1].toUtf8()).object();
        bool ok=false;
        auto uid=qEnvironmentVariable("PKEXEC_UID").toUInt(&ok);
        if(!ok || account(uid).isEmpty()) return fail("Sign in with a local account.");
        data["uid"]=int(uid);
        data["user"]=account(uid);
    }
    auto name=data["user"].toString();
    int port=data["port"].toInt();
    auto mode=data["mode"].toString();
    auto pub=publicKey(data["key"].toString());
    bool password=data["password"].toBool();
    if(name.isEmpty() || account(data["uid"].toInt())!=name || port<1 || port>65535 ||
       !(mode=="both" || mode=="files" || mode=="shell") || (!password && pub.isEmpty()))
        return fail("Invalid account, key, port or access mode.");
    data["key"]=password?QString():pub;
    Network selected;
    for(const auto &n:networks())
        if(n.uuid==data["uuid"].toString() && n.subnet==data["subnet"].toString()) selected=n;
    if(selected.ip.isEmpty()){
        if(refresh) return control("stop")?0:1;
        return fail("The selected network is no longer connected.");
    }
    data["ip"]=selected.ip;
    if(refresh && data==previous && control("is-active")) return 0;
    QDir().mkpath("/run/sshd");
    if(!QFile::exists(key) && !run("/usr/bin/ssh-keygen",{"-q","-t","ed25519","-N","","-f",key}))
        return fail("Could not generate the local host key.");
    QString text="AddressFamily inet\nListenAddress "+selected.ip+"\nPort "+QString::number(port)+
        "\nHostKey "+key+"\nPidFile /run/sysvoid-sshd.pid\nPermitRootLogin no\nUsePAM yes\n"
        "PermitEmptyPasswords no\nKbdInteractiveAuthentication no\nDisableForwarding yes\n"
        "PermitUserEnvironment no\nPermitUserRC no\nMaxAuthTries 3\nLoginGraceTime 30\n"
        "AllowUsers "+name+"@"+selected.subnet+"\nAuthorizedKeysFile /etc/sysvoid-os/authorized_key\n";
    text+=password?"PasswordAuthentication yes\nPubkeyAuthentication no\nAuthenticationMethods password\n":
        "PasswordAuthentication no\nPubkeyAuthentication yes\nAuthenticationMethods publickey\n";
    if(mode!="shell") text+="Subsystem sftp internal-sftp\n";
    if(mode=="files") text+="ForceCommand internal-sftp\nPermitTTY no\n";
    if(!save(config+".new",text.toUtf8()) || !run("/usr/sbin/sshd",{"-t","-f",config+".new"}))
        return fail("OpenSSH rejected this configuration.");
    if(!control("stop")) return fail("Unable to stop the previous listener.");
    const auto target=data["startup"].toBool()?persistent:session;
    for(const auto &path:{persistent,session})
        if(QFile::exists(path) && !QFile::remove(path)) return fail("Unable to replace the saved configuration.");
    if(!save("/etc/sysvoid-os/authorized_key",data["key"].toString().toUtf8()+"\n") ||
       !save(config,text.toUtf8()) || !control("start") || !control("is-active") ||
       !save(target,QJsonDocument(data).toJson())){
        control("stop");
        return fail("SSH is off. Check whether the selected port is available.");
    }
    return 0;
}
