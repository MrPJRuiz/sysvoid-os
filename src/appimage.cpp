#include "theme.h"

// Only a generated identifier enters Exec. File names never become commands.
namespace {
QString base() { return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation); }
QString directory() { return base()+"/sysvoid-os/appimages"; }
QString image(QString id) { return directory()+"/"+id+".AppImage"; }
QString shortcut(QString id) { return base()+"/applications/sysvoid-image-"+id+".desktop"; }
QString identity(QString name) {
    return QCryptographicHash::hash(name.toUtf8(),QCryptographicHash::Sha256).toHex();
}
bool valid(QFile &file) {
    const auto h=file.peek(64);
    return h.size()==64 && h.startsWith("\177ELF") && h[4]==2 && h[5]==1
        && h.mid(8,3)=="AI\002" && h[18]==62 && h[19]==0;
}
QString title(QString path) {
    return QFileInfo(path).completeBaseName().simplified()
        .remove(QRegularExpression("[\\p{Cc}\\p{Cf}\\\\]")).left(100).trimmed();
}
QString launcher(QString name) {
    return "[Desktop Entry]\nType=Application\nName="+name+
        "\nIcon=sysvoid-app-archive\nExec=/usr/bin/sysvoid-appimage --run "+identity(name)+
        "\nCategories=Utility;\n";
}
bool add(QFile &input,QString name) {
    if (!valid(input) || name.isEmpty() || !QDir().mkpath(directory()) ||
        !QDir().mkpath(base()+"/applications")) return false;
    auto id=identity(name);
    QSaveFile binary(image(id)),entry(shortcut(id));
    if (QFileInfo(image(id)).isSymLink() || QFileInfo(shortcut(id)).isSymLink()
        || !binary.open(QIODevice::WriteOnly) || !entry.open(QIODevice::WriteOnly)) return false;
    while (!input.atEnd()) {
        auto block=input.read(1024*1024);
        if (block.isEmpty() || binary.write(block)!=block.size()) return false;
    }
    auto bytes=launcher(name).toUtf8();
    if (input.error()!=QFile::NoError || binary.size()!=input.size()
        || entry.write(bytes)!=bytes.size()
        || !binary.setPermissions(QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner)) return false;
    bool existed=QFileInfo::exists(image(id));
    if (!binary.commit()) return false;
    if (entry.commit()) return true;
    if (!existed) QFile::remove(image(id));
    return false;
}
bool drop(QString id) {
    return QFile::remove(image(id)) && (!QFileInfo::exists(shortcut(id)) || QFile::remove(shortcut(id)));
}
void refresh() {
    QProcess::startDetached("/usr/bin/kbuildsycoca6",{"--noincremental"});
}
void importImage(QWidget *parent,QString path) {
    QFile file(path);
    QString name=title(path);
    if (name.isEmpty() || !QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly) || !valid(file)) {
        QMessageBox::warning(parent,"AppImage","Choose a readable 64-bit x86 Type 2 AppImage.");
        return;
    }
    QMessageBox prompt(QMessageBox::Question,"AppImage",{},QMessageBox::Cancel,parent);
    prompt.setTextFormat(Qt::PlainText);
    bool replace=QFileInfo::exists(image(identity(name)));
    prompt.setText((replace?"Replace ":"Add ")+name+(replace?"?":" to Start?"));
    prompt.setInformativeText("Only add apps you trust. This file will be copied to your account. It can access your files when you open it.\n\n"+path);
    auto yes=prompt.addButton(replace?"Replace":"Add to Start",QMessageBox::AcceptRole);
    prompt.setDefaultButton(QMessageBox::Cancel);
    prompt.exec();
    if (prompt.clickedButton()!=yes) return;
    if (!add(file,name)) {
        QMessageBox::warning(parent,"AppImage","Could not save the app. Check your free space and permissions.");
        return;
    }
    refresh();
    QMessageBox::information(parent,"AppImage","Added to Start. Manage your AppImages in Settings under Apps.");
}
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    auto args=app.arguments();
    if (args.size()==3 && args[1]=="--run") {
        if (!QRegularExpression("^[a-f0-9]{64}$").match(args[2]).hasMatch()) return 1;
        auto path=image(args[2]);
        if (!QFileInfo(path).isSymLink() && QProcess::startDetached(path,{},QDir::homePath())) return 0;
        QMessageBox::warning(nullptr,"AppImage","Could not open this app. Try adding it again.");
        return 1;
    }
    if (args.size()==3 && args[1]=="--test-import") {
        QTemporaryDir test;
        if (!test.isValid()) return 1;
        qputenv("XDG_DATA_HOME",test.path().toUtf8());
        QFile input(args[2]);
        auto name=title(args[2]);
        auto id=identity(name);
        if (!input.open(QIODevice::ReadOnly) || !add(input,name)) return 1;
        QFile saved(image(id)),entry(shortcut(id));
        if (!saved.open(QIODevice::ReadOnly) || !entry.open(QIODevice::ReadOnly) ||
            !input.seek(0) || saved.readAll()!=input.readAll() ||
            entry.readAll()!=launcher(name).toUtf8() || !QFileInfo(saved).isExecutable()) return 2;
        return drop(id)?0:3;
    }
    QWidget win;
    win.setObjectName("base");
    lake::style(win);
    win.setWindowTitle("AppImages");
    win.setWindowIcon(lake::icon("archive"));
    if (args.size()==2) { importImage(&win,args[1]); return 0; }
    auto layout=new QVBoxLayout(&win);
    auto note=new QLabel("Add a trusted AppImage to Start. To update one, add a newer file with the same name.");
    note->setWordWrap(true);
    layout->addWidget(note);
    auto list=new QListWidget;
    layout->addWidget(list);
    auto buttons=new QHBoxLayout;
    auto choose=new QPushButton("Add AppImage");
    choose->setObjectName("go");
    auto remove=new QPushButton("Remove");
    buttons->addWidget(choose);
    buttons->addStretch();
    buttons->addWidget(remove);
    layout->addLayout(buttons);
    auto reload=[&]{
        list->clear();
        for (auto file:QDir(directory()).entryInfoList({"*.AppImage"},QDir::Files|QDir::NoSymLinks)) {
            auto id=file.completeBaseName();
            QFile entry(shortcut(id));
            if (!entry.open(QIODevice::ReadOnly)) continue;
            for (auto line:entry.readAll().split('\n')) if (line.startsWith("Name=")) {
                auto name=QString::fromUtf8(line.mid(5));
                if (identity(name)!=id) continue;
                auto item=new QListWidgetItem(lake::icon("archive"),name,list);
                item->setData(Qt::UserRole,id);
            }
        }
        list->sortItems();
        remove->setEnabled(false);
    };
    QObject::connect(list,&QListWidget::currentRowChanged,[=](int index){remove->setEnabled(index>=0);});
    QObject::connect(choose,&QPushButton::clicked,[&]{
        auto path=QFileDialog::getOpenFileName(&win,"Add AppImage",{},"AppImages (*.AppImage *.appimage)");
        if (!path.isEmpty()) { importImage(&win,path); reload(); }
    });
    QObject::connect(remove,&QPushButton::clicked,[&]{
        auto item=list->currentItem();
        if (!item || QMessageBox::question(&win,"Remove AppImage","Remove the selected app and its Start shortcut?")!=QMessageBox::Yes) return;
        if (!drop(item->data(Qt::UserRole).toString())) QMessageBox::warning(&win,"Remove AppImage","Could not remove the app or shortcut.");
        refresh();
        reload();
    });
    reload();
    win.resize(530,350);
    win.show();
    return app.exec();
}
