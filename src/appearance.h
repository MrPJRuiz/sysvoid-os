#pragma once
#include "dashboard.h"

namespace appearance {
inline QString muted(){return lake::dark()?"#b3c7da":"#496377";}
inline QString card(){return lake::dark()?"#304254":"#ffffff";}
inline QString edge(){return lake::dark()?"#455b6e":"#d6e4ee";}
inline QLabel *label(QString text,int size=13,bool bold=false){
    auto l=new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    l->setStyleSheet(QString("background:transparent; font-size:%1px;").arg(size)+(bold?"font-weight:600;":"color:"+muted()+";"));
    return l;
}
inline QVBoxLayout *panel(QVBoxLayout *rows){
    auto frame=new QFrame;
    frame->setObjectName("sheet");
    frame->setStyleSheet("QFrame#sheet{background:"+card()+";border:1px solid "+edge()+";border-radius:17px}");
    rows->addWidget(frame);
    auto body=new QVBoxLayout(frame);
    body->setSpacing(12);body->setContentsMargins(20,16,20,16);
    return body;
}
inline QString guidance(const QString &section){
    static const QHash<QString,QString> help{
        {"Home","Check your PC at a glance or jump straight to a common task."},
        {"System","Adjust your display, sound and power use, or see what’s inside your PC."},
        {"Devices","Pair accessories and choose how your keyboard, mouse and other devices work."},
        {"Gaming","Set up Steam, tune game performance and check compatibility before you play."},
        {"Network","Connect to the internet, manage a VPN or set up secure access to this PC."},
        {"Apps","Install or remove software and choose which apps open your files."},
        {"Accounts & security","Manage sign-in, review permissions and protect your PC."},
        {"Accessibility","Make text easier to read and tailor the keyboard, pointer and sound to your needs."},
        {"Updates & recovery","Check for updates and prepare a way to recover your system."}
    };
    return help.value(section);
}
inline void style(QWidget &w){
    lake::style(w);
    const bool d=lake::dark();
    w.setStyleSheet(w.styleSheet()+QString(R"(
        QWidget#base {background:%1}
        QLabel#card {background:%2;border:1px solid %3;border-radius:15px;padding:16px}
        QGroupBox {background:%2;border:1px solid %3;border-radius:15px;padding:16px 12px 12px;margin-top:14px;font-weight:600}
        QGroupBox::title {subcontrol-origin:margin;left:14px;padding:0 6px}
        QCheckBox,QRadioButton {spacing:9px;padding:4px 0}
        QPushButton#route {background:%2;border:1px solid %3;border-radius:13px;text-align:left;padding:12px 15px}
        QPushButton#route:hover,QPushButton#route:focus {background:%6;border-color:%5}
        QPushButton#subtle:checked {background:%4;border-color:%5}
        QProgressBar {border:none;border-radius:5px;background:%3}
        QProgressBar::chunk {background:%5;border-radius:5px}
        QFrame#navigation {background:%2; border-right:1px solid %3}
        QListWidget::item {padding:10px 12px;border:0px;border-radius:11px}
        QListWidget::item:selected {background:%4;color:%5}
        QListWidget::item:hover:!selected {background:%6}
        QPushButton#destination {background:%2;border:1px solid %3;border-radius:15px;padding:0;text-align:left}
        QPushButton#destination:hover {background:%6;border-color:%5}
        QPushButton#destination:focus {border:2px solid %5}
        QPushButton#destination:pressed {background:%4}
        QTimeEdit,QDoubleSpinBox,QComboBox {background:%1;border:1px solid %3;border-radius:9px;padding:8px 12px}
        QTimeEdit:focus,QDoubleSpinBox:focus,QComboBox:focus {border:1px solid %5}
        QTimeEdit {font-size:16px;font-weight:600}
        QLineEdit#find {background:%1;border:1px solid %3;border-radius:11px;padding:11px}
        QLineEdit#find:focus {border-color:%5}
        QPushButton#go {padding:9px 16px;border:none;font-weight:600}
        QScrollBar:vertical {background:transparent;width:6px}
        QPushButton#subtle {text-align:left;padding:11px 15px;border-radius:10px;background:%2;border:1px solid %3}
        QPushButton#subtle:hover,QPushButton#subtle:focus {background:%6;border-color:%5}
    )").arg(d?"#1e2b39":"#edf4f8",d?"#283949":"#ffffff",edge(),d?"#294f65":"#d4f0f0",lake::accent(),d?"#374e60":"#e2f2fa"));
}
inline void destination(QVBoxLayout *rows,QString title,QString hint,QString icon,QString target,dashboard::Action act){
    auto b=new QPushButton;
    b->setObjectName("destination");
    b->setMinimumHeight(77);b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Minimum);
    b->setAccessibleName(title);b->setAccessibleDescription(hint);
    b->setCursor(Qt::PointingHandCursor);
    auto line=new QHBoxLayout(b);
    line->setContentsMargins(18,13,18,13);line->setSpacing(15);
    line->addWidget(new lake::IconLabel(lake::icon(icon),32));
    auto desc=new QVBoxLayout;
    desc->setSpacing(2);
    desc->addWidget(label(title,16,true));
    desc->addWidget(label(hint));
    line->addLayout(desc,1);
    line->addWidget(label("›",23));
    for(auto l:b->findChildren<QLabel*>())l->setAttribute(Qt::WA_TransparentForMouseEvents);
    QObject::connect(b,&QPushButton::clicked,b,[=]{act(target);});
    rows->addWidget(b);
}
inline QPixmap picture(int mode,QSize size){
    QImageReader reader("/usr/share/sysvoid-os/previews/"+lake::wallpaper(mode));
    auto photo=reader.read().scaled(size*2,Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
    QPixmap px(size*2);px.fill(Qt::transparent);
    QPainter g(&px);g.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;clip.addRoundedRect(px.rect(),22,22);g.setClipPath(clip);
    g.drawImage(px.rect().center()-photo.rect().center(),photo);g.end();
    px.setDevicePixelRatio(2);
    return px;
}
inline QString clockText(int minute){return QTime(0,0).addSecs(60*minute).toString("h:mm AP");}
inline void chooseLocation(QWidget *parent){
    QDialog dialog(parent);dialog.setWindowTitle("Choose your location");
    dialog.resize(455,310);
    auto layout=new QVBoxLayout(&dialog);layout->setContentsMargins(24,20,24,20);layout->setSpacing(14);
    layout->addWidget(label("Local sunrise and sunset",20,true));
    layout->addWidget(label("Choose a nearby city or enter coordinates. Calculations stay on this device and use your system time zone."));
    auto city=new QComboBox;
    city->addItem("Custom coordinates");
    QMap<QString,solar::Place> names;
    for(const auto &place:solar::cities())names.insert(place.name,place);
    city->addItems(names.keys());
    city->setAccessibleName("Nearby city");
    auto saved=solar::saved();
    city->setCurrentIndex(qMax(0,city->findText(saved.name)));
    auto lat=new QDoubleSpinBox,lon=new QDoubleSpinBox;
    for(auto field:{lat,lon})field->setDecimals(4);
    lat->setRange(-90,90);lon->setRange(-180,180);
    auto form=new QFormLayout;
    layout->addLayout(form);
    form->addRow("Location",city);form->addRow("Latitude",lat);form->addRow("Longitude",lon);
    auto status=label("");layout->addWidget(status);
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    auto refresh=[=]{
        auto t=solar::today({"",lat->value(),lon->value()});
        status->setText(t.isEmpty()?"No usable sunrise and sunset today. Saved clock times will be used.":"Today    "+clockText(t[0])+" sunrise     ·     "+clockText(t[2])+" sunset");
    };
    auto fill=[=](solar::Place p){
        lat->setValue(p.valid()?p.lat:0);lon->setValue(p.valid()?p.lon:0);
        lat->setEnabled(!city->currentIndex());lon->setEnabled(!city->currentIndex());refresh();
    };
    fill(saved);
    QObject::connect(city,&QComboBox::currentIndexChanged,city,[=](int i){
        if(i)fill(names.value(city->currentText()));
        else{lat->setEnabled(true);lon->setEnabled(true);}
    });
    for(auto f:{lat,lon})QObject::connect(f,&QDoubleSpinBox::valueChanged,f,refresh);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    if(dialog.exec()!=QDialog::Accepted)return;
    QSettings s("sysvoid-os","sysvoid-os");
    s.setValue("latitude",lat->value());s.setValue("longitude",lon->value());
    s.setValue("location",city->currentText());s.setValue("sunSchedule",true);
    s.setValue("scene",lake::automatic);s.sync();
    if(s.status()!=QSettings::NoError)QMessageBox::warning(parent,"Location","Could not save this location.");
}
inline void scenes(QVBoxLayout *rows,dashboard::Action act){
    auto box=panel(rows);
    auto head=new QHBoxLayout;box->addLayout(head);
    auto caption=new QVBoxLayout;
    caption->addWidget(label("Desktop theme",18,true));
    caption->addWidget(label("Follow the daily schedule or select a scene to keep it all day."));
    head->addLayout(caption,1);
    auto automatic=new QPushButton(lake::choice()==lake::automatic?"✓   Automatic":"Use automatic");
    if(lake::choice()==lake::automatic)automatic->setObjectName("go");
    QObject::connect(automatic,&QPushButton::clicked,automatic,[]{lake::select(lake::automatic);});
    head->addWidget(automatic);
    auto strip=new QHBoxLayout;strip->setSpacing(12);box->addLayout(strip);
    for(auto mode:{lake::sunrise,lake::day,lake::sunset,lake::night}){
        auto b=new QPushButton;
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(137);b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Minimum);
        auto name=QStringList{"Night","Sunrise","Day","Sunset"}[mode];
        b->setAccessibleName(name);
        auto line=new QVBoxLayout(b);line->setContentsMargins(5,5,5,7);
        auto preview=new QLabel;
        preview->setPixmap(picture(mode,{182,89}));preview->setScaledContents(true);
        preview->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);preview->setFixedHeight(89);
        line->addWidget(preview);
        auto text=label((mode==lake::currentScene()?"✓  ":"")+name,14,true);
        text->setAlignment(Qt::AlignCenter);line->addWidget(text);
        for(auto l:{preview,text})l->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto border=mode==lake::currentScene()?lake::accent():QString("transparent");
        b->setStyleSheet("QPushButton{background:transparent;padding:0;border:2px solid "+border+";border-radius:14px}QPushButton:hover,QPushButton:focus{background:"+edge()+";border-color:"+lake::accent()+"}");
        QObject::connect(b,&QPushButton::clicked,b,[mode]{lake::select(mode);});
        strip->addWidget(b,1);
    }
    auto accent=new QHBoxLayout;accent->addWidget(label("Accent color",14,true));accent->addSpacing(10);
    auto palette=new QVBoxLayout;dashboard::swatches(palette,act);accent->addLayout(palette,1);box->addLayout(accent);
}
}
