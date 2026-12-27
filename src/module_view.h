#pragma once
#include <QtWidgets>
#include <KCModuleLoader>
#include <KAbstractConfigModule>
#include <KPluginMetaData>
#include "theme.h"
#include "inspect36.h"
#include <QQuickWidget>
#include <QDBusConnection>

// Only IDs from the installed settings catalog are routed here.
class ModuleView final : public QWidget {
    QPointer<KCModule> module;
    QVBoxLayout *column=new QVBoxLayout(this);
    QWidget *page=nullptr;
public:
    explicit ModuleView(QWidget *owner):QWidget(owner) {
        column->setContentsMargins(0,0,0,0);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    }
    static KPluginMetaData metadata(QString id) {
        if(!QRegularExpression("^kcm_[A-Za-z0-9_-]+$").match(id).hasMatch()) return {};
        for(QString group:{"systemsettings","systemsettings_qwidgets","kinfocenter","desktop"}) {
            auto path=QLibraryInfo::path(QLibraryInfo::PluginsPath)+"/plasma/kcms/"+group+"/"+id+".so";
            if(QFileInfo::exists(path)) return KPluginMetaData(path);
        }
        return {};
    }
    bool active() const {return page!=nullptr;}
    bool canLeave() {
        if(!module || !module->needsSave()) return true;
        auto answer=QMessageBox::question(this,"Unsaved settings","Apply your changes before leaving this page?",
                         QMessageBox::Apply|QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel);
        if(answer==QMessageBox::Discard) return true;
        if(answer!=QMessageBox::Apply)return false;
        module->save();
        return !module || !module->needsSave();
    }
    void clear() {
        if(!page)return;
        column->removeWidget(page);
        page->hide();
        // Release the view while its configuration model is still available.
        if(auto view=page->findChild<QQuickWidget*>())view->setSource(QUrl());
        page->deleteLater();
        page=nullptr;
        module=nullptr;
    }
    void appearance(){
        if(!page)return;
        auto colors=qApp->palette();
        const bool dark=lake::dark();
        colors.setColor(QPalette::Window,QColor(dark?"#394a5b":"#f8fcff"));
        colors.setColor(QPalette::Base,QColor(dark?"#2c3a49":"#ffffff"));
        colors.setColor(QPalette::Button,colors.window().color());
        for(auto role:{QPalette::ButtonText,QPalette::WindowText,QPalette::Text})
            colors.setColor(QPalette::Active,role,QColor(dark?"#f1f7fc":"#152a38"));
        colors.setColor(QPalette::Highlight,QColor(lake::accent()));
        colors.setColor(QPalette::HighlightedText,QColor(dark?"#152a38":"white"));
        page->setPalette(colors);
        page->setStyleSheet(QString("QFrame#moduleBody{background:%1;border-radius:12px} QGroupBox{border:1px solid %2;border-radius:10px;margin-top:15px;padding:12px} QGroupBox::title{subcontrol-origin:margin;left:12px}")
                            .arg(colors.window().color().name(),dark?"#586e81":"#c0d5e1"));
    }
    bool enter(const QString &id,QString detail={},QString icon={}) {
        auto data=metadata(id);
        if(!data.isValid())return false;
        page=new QWidget;
        column->addWidget(page);
        auto box=new QVBoxLayout(page);
        box->setContentsMargins(0,0,0,0);
        if(!detail.isEmpty()){
            auto intro=new QHBoxLayout;
            intro->setContentsMargins(8,0,8,6);
            intro->addWidget(new lake::IconLabel(lake::icon(icon),24));
            auto label=new QLabel(detail);
            label->setTextFormat(Qt::PlainText);
            label->setWordWrap(true);
            intro->addWidget(label,1);
            box->addLayout(intro);
        }
        auto body=new QFrame;
        body->setObjectName("moduleBody");
        box->addWidget(body,1);
        appearance();
        if(inspect36::enter(id,body))return true;
        // The wallpaper KCM calls qFatal if it cannot register its session bus listener.
        if(id=="kcm_wallpaper" && !QDBusConnection::sessionBus().isConnected()){
            auto layout=new QVBoxLayout(body);
            auto warning=new QLabel("Wallpaper options need a desktop session. Sign in to Plasma and try again.");
            warning->setWordWrap(true);
            layout->addWidget(warning);
            return true;
        }
        auto cfg=KCModuleLoader::loadModule(data,body);
        if(!cfg || !cfg->widget()) { clear(); return false; }
        if(!cfg->parent())cfg->setParent(page);
        module=cfg;
        // Some widget-based modules install a layout on their host during loading.
        auto bodyLayout=body->layout();
        if(!bodyLayout)bodyLayout=new QVBoxLayout(body);
        bodyLayout->setContentsMargins(10,8,10,8);
        if(cfg->widget()!=body && bodyLayout->indexOf(cfg->widget())<0)
            bodyLayout->addWidget(cfg->widget());
        auto buttons=new QDialogButtonBox(QDialogButtonBox::RestoreDefaults|QDialogButtonBox::Reset|QDialogButtonBox::Apply);
        auto apply=buttons->button(QDialogButtonBox::Apply);
        auto reset=buttons->button(QDialogButtonBox::Reset);
        auto defaults=buttons->button(QDialogButtonBox::RestoreDefaults);
        apply->setObjectName("go");
        auto sync=[=]{
            bool manual=cfg->buttons().testFlag(KAbstractConfigModule::Apply);
            defaults->setVisible(cfg->buttons().testFlag(KAbstractConfigModule::Default));
            reset->setVisible(manual);
            apply->setVisible(manual);
            reset->setEnabled(cfg->needsSave());
            apply->setEnabled(cfg->needsSave());
        };
        connect(cfg,&KAbstractConfigModule::needsSaveChanged,buttons,sync);
        connect(cfg,&KAbstractConfigModule::buttonsChanged,buttons,sync);
        connect(defaults,&QPushButton::clicked,cfg,&KCModule::defaults);
        connect(reset,&QPushButton::clicked,cfg,&KCModule::load);
        connect(apply,&QPushButton::clicked,cfg,&KCModule::save);
        box->addWidget(buttons);
        cfg->load();
        sync();
        return true;
    }
};

class SettingsWindow final : public QWidget {
public:
    ModuleView *details=nullptr;
    void closeEvent(QCloseEvent *e) override {
        if(details && !details->canLeave())e->ignore();
        else QWidget::closeEvent(e);
    }
};
