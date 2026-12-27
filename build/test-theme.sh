#!/bin/bash
# Exercise the actual Plasma tools in a disposable home in the staged image.
set -eu
cd /build
for scene in dawn day sunset night; do
    test "$(identify -ping -format %wx%h "root/usr/share/sysvoid-os/$scene.png")" = 3840x2160
done
cmp root/usr/share/sysvoid-os/night.png root/boot/grub/themes/sysvoid-os/selector.png
cmp /work/build/greeter/Main.qml root/usr/share/sddm/themes/sysvoid/Main.qml
chroot root sysvoid-os --test
home=$(chroot root mktemp -d)
export QT_QPA_PLATFORM=offscreen HOME="$home" LANG=C.UTF-8
chroot root sysvoid-settings --test-icons
for theme in SysVoidDay SysVoidNight SysVoidDay; do
    chroot root kwriteconfig6 --file kdeglobals --group Icons --key Theme --notify "$theme"
    chroot root plasma-apply-colorscheme "$theme"
    config="root$home/.config/kdeglobals"
    grep -Fxq "Theme=$theme" "$config"
    grep -Fxq "ColorScheme=$theme" "$config"
    if [[ $theme == SysVoidDay ]]; then accent=0,119,122; else accent=125,197,234; fi
    grep -Fxq "DecorationFocus=$accent" "$config"
    apps="root/usr/share/icons/$theme/scalable/apps"
    cmp "$apps/sysvoid-start.svg" "$apps/sysvoid-app-start.svg"
    test -s root/boot/grub/themes/sysvoid-os/icons/sysvoid.png
    cmp /work/artwork/icons/start.svg root/etc/calamares/branding/sysvoid-os/mark.svg
    cmp "$apps/folder.svg" "$apps/org.kde.dolphin.svg"
    cmp "$apps/folder.svg" "$apps/inode-directory.svg"
    if cmp -s "$apps/user-trash.svg" "$apps/user-trash-full.svg"; then exit 1; fi
    if [[ $theme == SysVoidDay ]]; then
        for id in computer files home bin-open bin-closed chromium mail store settings; do
            cmp "/work/artwork/icons/$id.svg" "$apps/sysvoid-app-$id.svg"
        done
    fi
    for app in sysvoid-start sysvoid-computer user-home folder folder-documents folder-download chromium input-gaming user-trash user-trash-full org.kde.dolphin kmail korganizer sysvoid-settings elisa gwenview utilities-terminal; do
        test -s "root/usr/share/icons/$theme/scalable/apps/$app.svg"
    done
done
