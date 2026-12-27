#pragma once
#include "hardware.h"
#include "theme.h"
#include <QtConcurrent>
#include <QScreen>

namespace inventory {
struct Group { QString title, detail; };
using Report=QList<Group>;
inline QString field(QString data,QString key) {
    for (auto line:data.split('\n'))
        if(line.section(':',0,0).trimmed()==key) return line.section(':',1).trimmed();
    return {};
}
inline QString gib(qint64 bytes) {
    return QString::number(double(bytes)/(1024*1024*1024),'f',1)+" GiB";
}
inline QString memory() {
    auto kib=field(sysvoid::read("/proc/meminfo"),"MemTotal").section(' ',0,0).toLongLong();
    return kib>0?gib(kib*1024):"Unavailable";
}
inline QStringList sensors() {
    QStringList out;
    const QDir hw("/sys/class/hwmon");
    for(auto h:hw.entryList({"hwmon*"},QDir::Dirs)) {
        QDir chip(hw.filePath(h));
        for(auto file:chip.entryList({"temp*_input","fan*_input"},QDir::Files)) {
            bool temp=file.startsWith("temp");
            bool ok=false;
            auto val=sysvoid::read(chip.filePath(file)).toLongLong(&ok);
            if(!ok || (temp && (val < -50000 || val>180000))) continue;
            auto id=file.section('_',0,0);
            auto desc=sysvoid::read(chip.filePath(id+"_label"));
            out<<sysvoid::read(chip.filePath("name"))+"   ·   "+(desc.isEmpty()?id:desc)+"   "+
                (temp?QString::number(val/1000.,'f',1)+" °C":QString::number(val)+" RPM");
        }
    }
    return out;
}
inline QStringList powers() {
    QStringList out;
    QDir supplies("/sys/class/power_supply");
    for (auto name:supplies.entryList(QDir::Dirs|QDir::NoDotAndDotDot)) {
        auto val=[&](QString key){return sysvoid::read(supplies.filePath(name)+"/"+key);};
        if (val("type")!="Battery") continue;
        QStringList part{name,val("status")};
        if (!val("capacity").isEmpty()) part<<val("capacity")+"% charged";
        for(auto key:QStringList{"energy_full","charge_full"}) {
            double full=val(key).toDouble(),design=val(key+"_design").toDouble();
            if(full>0 && design>0) {part<<QString::number(full*100/design,'f',1)+"% of design capacity";break;}
        }
        out<<part.join("   ·   ");
    }
    return out;
}
inline QString board() {
    QStringList out;
    for(auto key:QStringList{"sys_vendor","product_name","board_vendor","board_name","bios_vendor","bios_version","bios_date"}) {
        auto value=sysvoid::read("/sys/class/dmi/id/"+key);
        if(!value.isEmpty() && !out.contains(value)) out<<value;
    }
    return out.join("   ·   ");
}
inline Report collect(QStringList displays) {
    using sysvoid::probe;
    Report report;
    auto add=[&](QString label,QString text){
        report.append(Group{label,text.trimmed().isEmpty()?QString("No details reported"):text.trimmed()});
    };
    auto cpu=probe("/usr/bin/lscpu",{});
    QStringList cpuInfo;
    for (auto key:QStringList{"Model name","Architecture","Socket(s)","Core(s) per socket","CPU(s)","CPU max MHz","Virtualization"}) {
        auto value=field(cpu,key);
        if(!value.isEmpty())cpuInfo<<key+"    "+value;
    }
    add("Processor",cpuInfo.join("\n"));
    add("Memory",memory()+" usable   ·   "+gib(field(sysvoid::read("/proc/meminfo"),"MemAvailable").section(' ',0,0).toLongLong()*1024)+" available");
    QStringList gpu;
    for (const auto &a:sysvoid::adapters()) gpu<<a.name+"\n"+a.slot+"   ·   "+a.driver;
    for (auto dir:QDir("/sys/class/drm").entryList({"card[0-9]","card[0-9][0-9]"},QDir::Dirs)) {
        auto mem=sysvoid::read("/sys/class/drm/"+dir+"/device/mem_info_vram_total").toLongLong();
        if(mem>0)gpu<<dir+"   ·   "+gib(mem)+" VRAM";
    }
    if (QFile::exists("/usr/bin/nvidia-smi"))
        gpu<<probe("/usr/bin/nvidia-smi",{"--query-gpu=name,driver_version,memory.total","--format=csv,noheader"},1800);
    add("Graphics",gpu.join("\n"));
    add("Displays",displays.join("\n"));
    add("Motherboard and BIOS",board());
    add("Firmware","Linux "+QSysInfo::kernelVersion()+"   ·   Secure Boot "+sysvoid::secureBoot()+
        (QFile::exists("/sys/class/tpm/tpm0")?"   ·   TPM detected":"   ·   No TPM reported"));
    auto drives=QJsonDocument::fromJson(probe("/usr/bin/lsblk",{"-J","-b","-d","-o","NAME,TYPE,MODEL,SIZE,TRAN,ROTA"}).toUtf8());
    QStringList disks;
    for(auto entry:drives["blockdevices"].toArray()) {
        auto d=entry.toObject();
        if(d["type"]!="disk" || d["name"].toString().startsWith("zram")) continue;
        disks<<QStringList{d["name"].toString(),d["model"].toString().trimmed(),d["tran"].toString().toUpper(),
                           gib(d["size"].toVariant().toLongLong())}.filter(QRegularExpression(".+")).join("   ·   ");
    }
    add("Drives",disks.join("\n"));
    add("Network adapters",probe("/usr/bin/nmcli",{"-f","DEVICE,TYPE,STATE","device","status"}));
    add("Audio",sysvoid::read("/proc/asound/cards"));
    add("Cooling and temperatures",sensors().join("\n"));
    add("Batteries",powers().join("\n"));
    add("USB devices",probe("/usr/bin/lsusb",{}));
    add("PCI devices and drivers",probe("/usr/bin/lspci",{"-nnk"}));
    return report;
}
inline void show(QVBoxLayout *rows) {
    auto owner=rows->parentWidget();
    auto actions=new QHBoxLayout;
    auto refresh=new QPushButton("Refresh");
    auto copy=new QPushButton("Copy specifications");
    auto save=new QPushButton("Export report");
    save->setObjectName("go");
    actions->addWidget(refresh);actions->addStretch();
    actions->addWidget(copy);actions->addWidget(save);
    rows->addLayout(actions);
    auto summary=new QLabel("Reading hardware…");
    summary->setFocusPolicy(Qt::ClickFocus);
    summary->setWordWrap(true);
    summary->setTextFormat(Qt::PlainText);
    rows->addWidget(summary);
    auto groups=new QVBoxLayout;
    rows->addLayout(groups);
    auto watch=new QFutureWatcher<Report>(owner);
    auto exportText=[watch]{
        QString text="sysVoid OS  •  Hardware report\n";
        for (const auto &g:watch->result())text+="\n"+g.title+"\n"+g.detail+"\n";
        return text;
    };
    QObject::connect(copy,&QPushButton::clicked,owner,[exportText,summary]{
        QApplication::clipboard()->setText(exportText());
        summary->setText("Hardware report copied to the clipboard.");
    });
    QObject::connect(save,&QPushButton::clicked,owner,[owner,exportText]{
        auto path=QFileDialog::getSaveFileName(owner,"Export hardware report",QDir::homePath()+"/sysVoid-hardware.txt","Text files (*.txt)");
        if(path.isEmpty())return;
        QSaveFile file(path);
        auto bytes=exportText().toUtf8();
        if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit())
            QMessageBox::warning(owner,"Hardware Center","The report could not be saved.");
    });
    QObject::connect(watch,&QFutureWatcher<Report>::finished,owner,[=]{
        while(auto item=groups->takeAt(0)){delete item->widget();delete item;}
        for (const auto &g:watch->result()) {
            auto box=new QFrame;
            box->setObjectName("card");
            auto col=new QVBoxLayout(box);
            col->setContentsMargins(16,10,16,12);
            auto toggle=new QPushButton(g.title);
            toggle->setStyleSheet("text-align:left;font-weight:600");
            toggle->setCheckable(true);
            auto value=new QLabel(g.detail);
            value->setTextFormat(Qt::PlainText);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);
            value->setWordWrap(true);
            auto expand=[=](bool open){
                toggle->setText((open?"⌄    ":"›    ")+g.title);
                value->setVisible(open);
            };
            QObject::connect(toggle,&QPushButton::toggled,box,expand);
            col->addWidget(toggle);col->addWidget(value);
            toggle->setChecked(groups->count()<4);expand(toggle->isChecked());
            groups->addWidget(box);
        }
        summary->setText("Updated "+QTime::currentTime().toString("h:mm:ss AP")+"   ·   Review device names before sharing a report.");
        for(auto b:{refresh,save,copy})b->setEnabled(true);
    });
    QObject::connect(refresh,&QPushButton::clicked,owner,[=]{
        QStringList displays;
        for(auto screen:QGuiApplication::screens()) {
            auto size=screen->size()*screen->devicePixelRatio();
            displays<<QString("%1 %2   ·   %3 × %4   ·   %5 Hz").arg(screen->name(),screen->model())
                .arg(size.width()).arg(size.height()).arg(screen->refreshRate(),0,'f',1);
        }
        // Keep focus above the report while its expandable rows are replaced.
        if(refresh->hasFocus()) summary->setFocus(Qt::OtherFocusReason);
        for(auto b:{refresh,copy,save})b->setEnabled(false);
        watch->setFuture(QtConcurrent::run(collect,displays));
    });
    refresh->click();
}
}
