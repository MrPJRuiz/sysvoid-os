#!/bin/bash
set -euo pipefail
cd /build
cmp root/usr/share/sysvoid-os/night.png root/usr/share/plymouth/themes/sysvoid/lake.png
cmp root/usr/share/sysvoid-os/night.png root/usr/share/sysvoid-os/selector.png
cmp /work/build/boot.theme root/boot/grub/themes/sysvoid-os/theme.txt
cmp /work/build/installer28.qml root/etc/calamares/branding/sysvoid-os/show.qml
check=$(mktemp root/tmp/display31.XXXXXXXX)
trap 'rm -f "$check"' EXIT
g++ -std=c++20 -O2 /work/tests/display31.cpp $(pkg-config --cflags --libs Qt6Gui) -o "$check"
chroot root env LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen "${check#root}"
