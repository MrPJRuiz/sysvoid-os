#pragma once
#include <QSettings>

struct GamingOptions {
    bool mode, hud;
    explicit GamingOptions(const QSettings &prefs)
        : mode(prefs.value("autoMode",true).toBool()),
          hud(prefs.value("autoHud",false).toBool()) {}
};
