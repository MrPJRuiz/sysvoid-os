#!/bin/bash
# Optional add-on for existing sysVoid OS Beta 33 desktops.
set -euo pipefail
cd /work
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
cmake -S . -B "$stage/build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$stage/build" --target northern-watch sysvoid-saver
pkg=$stage/pkg
DESTDIR="$pkg" cmake --install "$stage/build" --component NorthernWatch
mkdir -p "$pkg/DEBIAN" "$pkg/usr/share/applications" out
cat >"$pkg/DEBIAN/control" <<'CONTROL'
Package: sysvoid-northern-watch
Version: 1.1-2
Architecture: amd64
Maintainer: sysVoid OS <noreply@sysvoid.com>
Depends: plasma-workspace, libqt6quick6 (>= 6.11), qml6-module-qtquick, qml6-module-qtquick-window
Description: Northern Watch animated lock screen for sysVoid OS Beta 33
 Requires the sysVoid OS lake wallpaper. Select Northern Watch in
 Screen Locking after installation. Includes a full-screen preview.
CONTROL
cat >"$pkg/usr/share/applications/com.sysvoid.northernwatch.desktop" <<'ENTRY'
[Desktop Entry]
Type=Application
Name=Northern Watch Preview
Comment=Preview the sysVoid OS screen saver. Press any key to exit.
Exec=sysvoid-saver
Icon=preferences-desktop-wallpaper
Categories=Utility;
ENTRY
dpkg-deb --root-owner-group --build "$pkg" out/sysvoid-northern-watch_1.1-2_amd64.deb
