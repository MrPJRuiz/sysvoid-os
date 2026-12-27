#!/bin/bash
set -euo pipefail
cd "${1:-/build}"
test -x root/usr/bin/sysvoid-saver
test -s root/usr/share/plasma/wallpapers/com.sysvoid.northernwatch/contents/ui/aurora.frag.qsb
grep -Fxq WallpaperPlugin=com.sysvoid.northernwatch root/etc/skel/.config/kscreenlockerrc
grep -Fq "repeat: true" root/usr/share/plasma/wallpapers/com.sysvoid.northernwatch/contents/ui/NorthernWatch.qml
grep -Fq 'mokutil --timeout 30' root/usr/local/sbin/sysvoid-enroll
tmp=$(mktemp -d root/tmp/watch.XXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
g++ -std=c++20 /work/tests/profile.cpp $(pkg-config --cflags --libs Qt6Core) -o "$tmp/profile"
unshare -n chroot root env HOME="${tmp#root}" LANG=C.UTF-8 "${tmp#root}/profile"
unshare -n chroot root env HOME="${tmp#root}" LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen sysvoid-settings --test-pages
