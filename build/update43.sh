#!/bin/bash
# Install the new interactive desktop after the pinned Beta 42 Qt package.
set -euo pipefail
cd /build
test -f /.dockerenv
test -f root/var/lib/dpkg/status
install -m755 /work/build/11_sysvoid_windows root/etc/grub.d/11_sysvoid_windows
stage=$(mktemp -d /build/desktop43.XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
mkdir -p "$stage/DEBIAN"
cat >"$stage/DEBIAN/control" <<'PKG'
Package: sysvoid-desktop-settings
Version: 0.5.0~beta45
Architecture: amd64
Maintainer: sysVoid OS <build@sysvoid.com>
Depends: sysvoid-qt-runtime (= 6.12.1-1sysvoid42+icu79), pkexec
Replaces: sysvoid-qt-runtime (= 6.12.1-1sysvoid42+icu79)
Description: sysVoid desktop session, settings, file history and gaming tools
PKG
for name in settings files os saver welcome remote appimage tasks;do
    dest="$stage/opt/sysvoid-qt/bin/sysvoid-$name"
    install -Ds "native/sysvoid-$name" "$dest"
    patchelf --set-rpath '$ORIGIN/../lib' "$dest"
done
install -Ds native/sysvoid-setup "$stage/usr/bin/sysvoid-setup"
install -Ds native/sysvoid-provision "$stage/usr/sbin/sysvoid-provision"
for name in steam warm;do
    install -Ds "native/sysvoid-$name" "$stage/usr/libexec/sysvoid-$name"
done
install -Dm755 /work/build/login-weather "$stage/usr/local/sbin/sysvoid-login-weather"
install -Dm644 /work/src/northern/contents/ui/NorthernWatch.qml "$stage/usr/share/plasma/wallpapers/com.sysvoid.northernwatch/contents/ui/NorthernWatch.qml"
(cd "$stage";find usr opt -type f -print0 |sort -z|xargs -0 md5sum >DEBIAN/md5sums)
dpkg-deb --build --root-owner-group "$stage" root/tmp/desktop43.deb
unshare -n chroot root dpkg -i /tmp/desktop43.deb
rm root/tmp/desktop43.deb
unshare -n chroot root dpkg -V sysvoid-desktop-settings
