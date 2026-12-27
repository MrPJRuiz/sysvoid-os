#pragma once
#include <QtCore>

namespace changes {
// QSettings and KDE replace files by rename. Watch the parent until the
// file exists, and reattach after replacement. Coalesce bursts of writes.
inline void observe(QObject *owner, QString path, std::function<void()> fn) {
    auto watch=new QFileSystemWatcher(owner);
    auto debounce=new QTimer(watch);
    debounce->setSingleShot(true);
    auto arm=[watch,path]{
        if(watch->files().contains(path)) return;
        if(watch->addPath(path)) {
            if(!watch->directories().isEmpty()) watch->removePaths(watch->directories());
        } else if(watch->directories().isEmpty()) {
            watch->addPath(QFileInfo(path).absolutePath());
        }
    };
    arm();
    QObject::connect(watch,&QFileSystemWatcher::fileChanged,debounce,[=]{debounce->start(80);});
    QObject::connect(watch,&QFileSystemWatcher::directoryChanged,debounce,[=]{
        if(QFile::exists(path)) debounce->start(80);
    });
    QObject::connect(debounce,&QTimer::timeout,watch,[=]{arm();fn();});
}

inline void appearance(QObject *owner,std::function<void()> fn) {
    auto path=QSettings("sysvoid-os","sysvoid-os").fileName();
    QDir().mkpath(QFileInfo(path).absolutePath());
    observe(owner,path,fn);
    // Time-of-day transitions, resume and filesystems without notifications.
    auto clock=new QTimer(owner);
    clock->setTimerType(Qt::VeryCoarseTimer);
    QObject::connect(clock,&QTimer::timeout,owner,fn);
    clock->start(60000);
}
}
