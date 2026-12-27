#!/bin/bash
set -eu
cd /build/root
mkdir -p opt/sysvoid/offline/sources.list.d
: >opt/sysvoid/offline/sources.list
python3 -B /work/build/palette.py
icons=/usr/share/sysvoid-os/icons
cp ".$icons/start.svg" ".$icons/sysvoid-start.svg"
cp ".$icons/start.svg" usr/share/icons/hicolor/scalable/apps/sysvoid-start.svg
cp /work/build/panel.js usr/share/plasma/layout-templates/org.kde.plasma.desktop.defaultPanel/contents/layout.js
greeter=usr/share/sddm/themes/sysvoid
mkdir -p "$greeter"
cp /work/build/greeter/* "$greeter/"
echo '[Theme]
Current=sysvoid' >etc/sddm.conf.d/10-sysvoid.conf
entry() {
    printf '[Desktop Entry]\nType=Application\nName=%s\nIcon=%s\nExec=%s\nCategories=System;\n' "$2" "$3" "$4" >"$1"
}
install -Dm755 /work/build/prepare-proton usr/libexec/sysvoid-prepare-proton
install -Dm755 /work/build/prepare-steam usr/libexec/sysvoid-prepare-steam
install -Dm755 /work/build/install-games usr/libexec/sysvoid-install-games
install -Dm755 /work/build/enroll usr/local/sbin/sysvoid-enroll
cat >usr/share/applications/sysvoid-files.desktop <<'END'
[Desktop Entry]
Type=Application
Name=File Explorer
GenericName=File Manager
Keywords=Files;Folders;Explorer;
Icon=sysvoid-app-files
Exec=sysvoid-files %U
Categories=System;FileTools;FileManager;
MimeType=inode/directory;x-scheme-handler/trash;
END
entry usr/share/applications/sysvoid-welcome.desktop "Gaming Setup" input-gaming sysvoid-welcome
entry usr/share/applications/sysvoid-os.desktop "sysVoid OS" "sysvoid-start" sysvoid-os
entry usr/share/applications/sysvoid-overview.desktop "Task view" sysvoid-taskview "qdbus6 org.kde.kglobalaccel /component/kwin invokeShortcut Overview"
entry usr/share/applications/sysvoid-settings.desktop "Settings" sysvoid-settings sysvoid-settings
entry usr/share/applications/sysvoid-guide.desktop "sysVoid OS Guide" sysvoid-start "sysvoid-os --guide"
mkdir -p etc/skel/.config/gtk-3.0
printf '[Settings]\ngtk-theme-name=Breeze\n' >etc/skel/.config/gtk-3.0/settings.ini
mkdir -p etc/skel/Desktop
entry etc/skel/Desktop/01-computer.desktop "My Computer" sysvoid-computer "sysvoid-files /"
entry etc/skel/Desktop/02-home.desktop "Home" user-home "sysvoid-files"
echo '[Desktop Entry]
Type=Application
Name=Recycle Bin
Icon=user-trash
Exec=sysvoid-files trash:/' >etc/skel/Desktop/03-trash.desktop
cp usr/share/applications/sysvoid-guide.desktop etc/skel/Desktop/05-guide.desktop
chmod 755 etc/skel/Desktop/*.desktop
cat >>usr/local/sbin/sysvoid-live <<'END'
sed -i 's/^Name=Home$/Name=Live’s files/' /home/live/Desktop/02-home.desktop
cat >/home/live/Desktop/04-install.desktop <<'ENTRY'
[Desktop Entry]
Type=Application
Name=Install sysVoid OS
Icon=sysvoid-start
Exec=sysvoid-os --install
ENTRY
chmod 755 /home/live/Desktop/04-install.desktop
chown live:live /home/live/Desktop/04-install.desktop
END
cp usr/share/sysvoid-os/icons/start.svg etc/calamares/branding/sysvoid-os/mark.svg
sed -i 's/^Name=sysvoid-os$/Name=sysVoid OS/' etc/xdg/autostart/sysvoid-os.desktop
sed -i 's/^GRUB_DISTRIBUTOR=.*/GRUB_DISTRIBUTOR="sysVoid OS"/' etc/default/grub
sed -i 's/^NAME=sysvoid-os/NAME="sysVoid OS"/;s/PRETTY_NAME="sysvoid-os/PRETTY_NAME="sysVoid OS/' etc/os-release
sed -i -E '/^    (productName|shortProductName|versionedName|shortVersionedName):/s/sysvoid-os/sysVoid OS/' etc/calamares/branding/sysvoid-os/branding.desc
sed -i 's/Installing sysvoid-os/Installing sysVoid OS/' etc/calamares/branding/sysvoid-os/show.qml
echo '[Icons]
Theme=SysVoidDay' >>etc/skel/.config/kdeglobals
sed -i '/^for (const board of desktops())/,$d' usr/share/plasma/look-and-feel/org.kde.breeze.desktop/contents/layouts/org.kde.plasma.desktop-layout.js
cat >>usr/share/plasma/look-and-feel/org.kde.breeze.desktop/contents/layouts/org.kde.plasma.desktop-layout.js <<'END'
for (const board of desktops()) {
    board.currentConfigGroup = ["General"];
    board.writeConfig("arrangement", 1);
    board.writeConfig("iconSize", 3);
    // Seed one movable column. Plasma adapts the last layout to other screen sizes.
    board.writeConfig("sortMode", -1);
    const cells = ["1", "5", "desktop:/01-computer.desktop", "0", "0", "desktop:/02-home.desktop", "0", "1",
        "desktop:/03-trash.desktop", "0", "2", "desktop:/05-guide.desktop", "0", "3", "desktop:/04-install.desktop", "0", "4"];
    board.writeConfig("lastResolution", "1920x1080");
    board.writeConfig("positions", JSON.stringify({"1920x1080": cells}));
    // Initialize the same scene before the session service takes over.
    const hour = new Date().getHours();
    const scene = hour < 5 || hour >= 19 ? "night" : hour < 7 ? "dawn" : hour < 17 ? "day" : "sunset";
    board.currentConfigGroup = ["Wallpaper", "org.kde.image", "General"];
    board.writeConfig("Image", "file:///usr/share/sysvoid-os/" + scene + ".png");
    board.writeConfig("FillMode", 2);
}
END
mkdir -p boot/grub/themes/sysvoid-os
cp usr/share/sysvoid-os/night.png boot/grub/themes/sysvoid-os/selector.png
g++ -std=c++20 /work/build/boot-art.cpp $(pkg-config --cflags --libs Qt6Gui Qt6Svg) -o /build/boot-art
(cd boot/grub/themes/sysvoid-os && QT_QPA_PLATFORM=offscreen /build/boot-art)
cp /work/build/boot.theme boot/grub/themes/sysvoid-os/theme.txt
for size in 28 32; do
    grub-mkfont -s "$size" -o "boot/grub/themes/sysvoid-os/font$size.pf2" usr/share/fonts/truetype/noto/NotoSans-Regular.ttf
done
echo 'GRUB_THEME="/boot/grub/themes/sysvoid-os/theme.txt"
GRUB_GFXMODE=3840x2160,2560x1440,1920x1080,1280x720,auto' >>etc/default/grub
install -m 755 /work/build/11_sysvoid_windows etc/grub.d/11_sysvoid_windows
mkdir -p etc/default/grub.d
echo 'GRUB_TIMEOUT_STYLE=menu
GRUB_TIMEOUT=10
GRUB_DEFAULT=0
GRUB_DISABLE_OS_PROBER=true' >etc/default/grub.d/90-sysvoid.cfg
etc/grub.d/11_sysvoid_windows | grub-script-check
install -Dm644 /work/build/sysvoid-access.service usr/lib/systemd/system/sysvoid-access.service
install -Dm755 /work/build/remote-network etc/NetworkManager/dispatcher.d/90-sysvoid-access
install -Dm644 /work/build/org.sysvoid.access.policy usr/share/polkit-1/actions/org.sysvoid.access.policy
