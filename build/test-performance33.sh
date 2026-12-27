#!/bin/bash
set -euo pipefail
cd /build
units=root/etc/systemd/user
test -x root/usr/libexec/sysvoid-warm
test -x root/usr/libexec/sysvoid-notifier-start
sh -n root/usr/libexec/sysvoid-notifier-start
test -L "$units/sysvoid-idle.target.wants/kde-baloo.service"
test ! -L "$units/graphical-session.target.wants/kde-baloo.service"
grep -Fxq CPUQuota=15% "$units/background-sysvoidindex.slice"
grep -Fxq Slice=background-sysvoidindex.slice "$units/kde-baloo.service.d/idle.conf"
grep -Fxq 'Name=My Computer' root/etc/skel/Desktop/01-computer.desktop
grep -Fxq 'Exec=sysvoid-files /' root/etc/skel/Desktop/01-computer.desktop
grep -Fq '"desktop:/01-computer.desktop", "0", "0"' root/usr/share/plasma/look-and-feel/org.kde.breeze.desktop/contents/layouts/org.kde.plasma.desktop-layout.js
# Verify that a missing desktop session simply skips the cache hint.
unshare -n chroot root env LANG=C.UTF-8 DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent /usr/libexec/sysvoid-warm
grep -Fxq 'zram-size = min(8192, max(ram / 2, min(4096, ram * 0.75)))' root/etc/systemd/zram-generator.conf.d/sysvoid.conf
grep -Fxq 'compression-algorithm = lz4' root/etc/systemd/zram-generator.conf.d/sysvoid.conf
