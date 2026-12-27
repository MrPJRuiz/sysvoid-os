#!/bin/bash
set -euo pipefail
cd /build/root
dir=usr/share/plymouth/themes/sysvoid
mkdir -p "$dir" usr/share/sounds/sysvoid/stereo usr/share/plasma/plasmoids/org.sysvoid.notifications
cp -r /work/build/notifications/. usr/share/plasma/plasmoids/org.sysvoid.notifications/
cp /work/build/panel.js usr/share/plasma/layout-templates/org.kde.plasma.desktop.defaultPanel/contents/layout.js
install -Dm644 /work/build/installer28.qml etc/calamares/branding/sysvoid-os/show.qml
cp usr/share/sysvoid-os/night.png "$dir/lake.png"
cp /work/build/lake.script "$dir/sysvoid.script"
cat >"$dir/sysvoid.plymouth" <<'END'
[Plymouth Theme]
Name=sysVoid Lake
Description=Moonlight over the lake
ModuleName=script

[script]
ImageDir=/usr/share/plymouth/themes/sysvoid
ScriptFile=/usr/share/plymouth/themes/sysvoid/sysvoid.script
END
g++ -std=c++20 /work/build/lake-art.cpp $(pkg-config --cflags --libs Qt6Gui Qt6Svg) -o ../lake-art
QT_QPA_PLATFORM=offscreen ../lake-art
cat >usr/share/sounds/sysvoid/index.theme <<'END'
[Sound Theme]
Name=sysVoid Lake
Directories=stereo
Inherits=ocean,freedesktop
Example=dialog-information
[stereo]
OutputProfile=stereo
END
mkdir -p etc/skel/.config
cat >>etc/skel/.config/kdeglobals <<'END'
[Sounds]
Theme=sysvoid
END
cat >etc/skel/.config/kscreenlockerrc <<'END'
[Daemon]
Autolock=true
Timeout=5

[Greeter]
WallpaperPlugin=com.sysvoid.northernwatch

[Greeter][Wallpaper][org.kde.image][General]
Image=file:///usr/share/sysvoid-os/night.png
ImagePreview=file:///usr/share/sysvoid-os/night.png
END
cat >etc/skel/.config/kwinrc <<'END'
[Plugins]
blurEnabled=true
translucencyEnabled=true
[Effect-translucency]
Dialogs=97
Menus=97
Inactive=100
END
chroot . plymouth-set-default-theme sysvoid
sed -i 's/GRUB_CMDLINE_LINUX_DEFAULT="quiet"/GRUB_CMDLINE_LINUX_DEFAULT="quiet splash"/' etc/default/grub
chroot . update-initramfs -u -k 7.4-amd64
# The animated wolf is already displayed by Plymouth.
printf '[KSplash]\nEngine=none\nTheme=None\n' >etc/skel/.config/ksplashrc
