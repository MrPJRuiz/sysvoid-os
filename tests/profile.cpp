#include "../src/profile.h"
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QTemporaryDir temp;
    if(!temp.isValid())return 1;
    const QString base=temp.path();
    if(!QDir().mkpath(base+"/etc") || !QDir().mkpath(base+"/usr/share/plasma/avatars"))return 2;
    QFile file(base+"/etc/passwd");
    if(!file.open(QIODevice::WriteOnly))return 3;
    file.write("root:x:0:0::/root:/bin/bash\nplayer:x:1000:1000::/home/player:/bin/bash\n");
    file.close();
    if(profile::install("../test",base))return 4;
    for(auto id:profile::names) {
        auto path=profile::path(id);
        if(!QFile::copy(path,base+path)||!profile::install(id,base))return 5;
        QSettings cfg(base+"/var/lib/AccountsService/users/player",QSettings::IniFormat);
        auto icon=cfg.value("User/Icon").toString();
        QFile src(path),dest(base+icon);
        if(icon!="/var/lib/AccountsService/icons/player" || !src.open(QIODevice::ReadOnly) ||
           !dest.open(QIODevice::ReadOnly)||src.readAll()!=dest.readAll())return 6;
    }
    if(!file.open(QIODevice::Append)) return 7;
    file.write("second:x:1001:1001::/home/second:/bin/bash\n");
    file.close();
    if(profile::install("Luna",base))return 8;
    qInfo()<<"Passed all eight picture assignments, invalid name and ambiguous user checks";
}
