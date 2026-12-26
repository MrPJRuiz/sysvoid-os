#!/bin/bash
set -eu
cd /build/u26/pci.ids
mkdir -p tree
dpkg-deb -R /build/root/var/cache/apt/archives/pci.ids_0.0~2026.12.06-1_all.deb tree
grep -q 'Version: 2026.12.25' upstream
test "$(wc -l <upstream)" -gt 30000
cp upstream tree/usr/share/misc/pci.ids
sed -i 's/0.0~2026.12.06-1/0.0~2026.12.25-0sysvoid1/g;s/^Maintainer:.*/Maintainer: sysVoid OS <packages@localhost>/;/^Installed-Size:/d' tree/DEBIAN/control
(cd tree;find usr -type f -print0 | sort -z |xargs -0 md5sum >DEBIAN/md5sums)
dpkg-deb --root-owner-group -b tree pci.ids_0.0~2026.12.25-0sysvoid1_all.deb
touch done
