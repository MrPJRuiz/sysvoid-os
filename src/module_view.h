#pragma once
#include <QtWidgets>
#include <KCModuleLoader>
#include <KAbstractConfigModule>
#include <KPluginMetaData>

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
        page->deleteLater();
        page=nullptr;
        module=nullptr;
    }
    bool enter(const QString &id) {
        auto data=metadata(id);
        if(!data.isValid())return false;
        page=new QWidget;
        column->addWidget(page);
        auto box=new QVBoxLayout(page);
        box->setContentsMargins(0,0,0,0);
        auto cfg=KCModuleLoader::loadModule(data,page);
        if(!cfg || !cfg->widget()) { clear(); return false; }
        if(!cfg->parent())cfg->setParent(page);
        module=cfg;
        box->addWidget(cfg->widget(),1);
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
