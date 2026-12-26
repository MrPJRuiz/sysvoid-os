#!/bin/bash
set -eu
cd /build/root
icons=/usr/share/sysvoid-os/icons
cp ".$icons/start.svg" ".$icons/sysvoid-start.svg"
cp ".$icons/start.svg" usr/share/icons/hicolor/scalable/apps/sysvoid-start.svg
cp /work/build/panel.js usr/share/plasma/layout-templates/org.kde.plasma.desktop.defaultPanel/contents/layout.js
echo '[Theme]
Current=breeze' >etc/sddm.conf.d/10-sysvoid.conf
echo '[General]
background=/usr/share/sysvoid-os/day.png
showClock=true
showlogo=hidden' >usr/share/sddm/themes/breeze/theme.conf.user
for file in usr/share/applications/org.wildos.*.desktop; do
    name=${file##*/org.wildos.}
    name=${name%.desktop}
    if test -f ".$icons/$name.svg"; then
        sed -i "0,/^Icon=.*/s|^Icon=.*|Icon=$icons/$name.svg|" "$file"
    fi
done
entry() {
    printf '[Desktop Entry]\nType=Application\nName=%s\nIcon=%s\nExec=%s\nCategories=System;\n' "$2" "$3" "$4" >"$1"
}
entry usr/share/applications/sysvoid-os.desktop "sysVoid OS" "sysvoid-start" sysvoid-os
entry usr/share/applications/sysvoid-overview.desktop "Task view" "$icons/taskview.svg" "qdbus6 org.kde.kglobalaccel /component/kwin invokeShortcut Overview"
entry usr/share/applications/sysvoid-guide.desktop "sysVoid OS Guide" "$icons/start.svg" "sysvoid-os --guide"
for name in write tables slides; do
    entry usr/share/applications/sysvoid-$name.desktop "${name^}" "$icons/$name.svg" "wildos-$name"
done
mkdir -p etc/skel/Desktop
entry etc/skel/Desktop/01-computer.desktop "This computer" "$icons/computer.svg" "wildos-files /"
entry etc/skel/Desktop/02-home.desktop "Home" user-home "wildos-files"
entry etc/skel/Desktop/03-trash.desktop "Recycle Bin" user-trash "wildos-files trash:/"
cp usr/share/applications/sysvoid-guide.desktop etc/skel/Desktop/05-guide.desktop
chmod 755 etc/skel/Desktop/*.desktop
cat >>usr/local/sbin/sysvoid-live <<'END'
sed -i 's/^Name=Home$/Name=Live’s files/' /home/live/Desktop/02-home.desktop
cat >/home/live/Desktop/04-install.desktop <<'ENTRY'
[Desktop Entry]
Type=Application
Name=Install sysVoid OS
Icon=/usr/share/sysvoid-os/icons/start.svg
Exec=sysvoid-os --install
ENTRY
chmod 755 /home/live/Desktop/04-install.desktop
chown live:live /home/live/Desktop/04-install.desktop
END
sed -i 's/firefox-esr.desktop/chromium.desktop/g' etc/skel/.config/{kdeglobals,mimeapps.list}
cp usr/share/sysvoid-os/icons/start.svg etc/calamares/branding/sysvoid-os/mark.svg
sed -i 's/^Name=sysvoid-os$/Name=sysVoid OS/' etc/xdg/autostart/sysvoid-os.desktop
sed -i 's/^GRUB_DISTRIBUTOR=.*/GRUB_DISTRIBUTOR="sysVoid OS"/' etc/default/grub
sed -i 's/^NAME=sysvoid-os/NAME="sysVoid OS"/;s/PRETTY_NAME="sysvoid-os/PRETTY_NAME="sysVoid OS/' etc/os-release
sed -i -E '/^    (productName|shortProductName|versionedName|shortVersionedName):/s/sysvoid-os/sysVoid OS/' etc/calamares/branding/sysvoid-os/branding.desc
sed -i 's/Installing sysvoid-os/Installing sysVoid OS/' etc/calamares/branding/sysvoid-os/show.qml
echo '[Icons]
Theme=Fluent-yellow' >>etc/skel/.config/kdeglobals
sed -i '/^for (const board of desktops())/,$d' usr/share/plasma/look-and-feel/org.kde.breeze.desktop/contents/layouts/org.kde.plasma.desktop-layout.js
cat >>usr/share/plasma/look-and-feel/org.kde.breeze.desktop/contents/layouts/org.kde.plasma.desktop-layout.js <<'END'
for (const board of desktops()) {
    board.currentConfigGroup = ["General"];
    board.writeConfig("arrangement", 1);
    board.writeConfig("iconSize", 3);
    board.writeConfig("sortMode", 0);
}
END
mkdir -p boot/grub/themes/sysvoid-os
cp /work/artwork/selector.png boot/grub/themes/sysvoid-os/
cp /work/build/boot.theme boot/grub/themes/sysvoid-os/theme.txt
for size in 19 32; do
    grub-mkfont -s "$size" -o "boot/grub/themes/sysvoid-os/font$size.pf2" usr/share/fonts/truetype/noto/NotoSans-Regular.ttf
done
echo 'GRUB_THEME="/boot/grub/themes/sysvoid-os/theme.txt"
GRUB_GFXMODE=1280x720,auto' >>etc/default/grub
