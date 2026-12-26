#!/bin/bash
# Exercise the actual Plasma tools in a disposable home in the staged image.
set -eu
cd /build
home=$(chroot root mktemp -d)
export QT_QPA_PLATFORM=offscreen HOME="$home" LANG=C.UTF-8
for theme in SysVoidDay SysVoidNight SysVoidDay; do
    chroot root kwriteconfig6 --file kdeglobals --group Icons --key Theme --notify "$theme"
    chroot root plasma-apply-colorscheme "$theme"
    config="root$home/.config/kdeglobals"
    grep -Fxq "Theme=$theme" "$config"
    grep -Fxq "ColorScheme=$theme" "$config"
    if [[ $theme == SysVoidDay ]]; then accent=0,119,122; else accent=125,197,234; fi
    grep -Fxq "DecorationFocus=$accent" "$config"
    for app in sysvoid-start user-trash user-trash-full org.kde.dolphin kmail korganizer sysvoid-settings elisa gwenview utilities-terminal; do
        test -s "root/usr/share/icons/$theme/scalable/apps/$app.svg"
    done
done
