#!/bin/bash
# Start the actual executable with Home, an ordinary directory and the trash.
set -eu
cd /build
test -x root/usr/bin/sysvoid-files
grep -Fxq 'Exec=sysvoid-files %U' root/usr/share/applications/sysvoid-files.desktop
grep -Fxq 'Exec=sysvoid-files trash:/' root/etc/skel/Desktop/03-trash.desktop
grep -Fq 'applications:sysvoid-files.desktop' root/usr/share/plasma/layout-templates/org.kde.plasma.desktop.defaultPanel/contents/layout.js
home=$(chroot root mktemp -d)
export HOME="$home" QT_QPA_PLATFORM=offscreen LANG=en_US.UTF-8
mkdir -p "root$home/.config"
cp root/etc/skel/.config/mimeapps.list "root$home/.config/"
test "$(chroot root xdg-mime query default inode/directory)" = sysvoid-files.desktop
rc=0
timeout 3 unshare -n chroot root dbus-run-session sysvoid-files sysvoid:/home /tmp trash:/ || rc=$?
test "$rc" = 124
