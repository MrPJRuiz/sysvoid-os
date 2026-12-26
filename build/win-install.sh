#!/bin/bash
set -eu
cd /build
mkdir -p ui-package/DEBIAN
cp -a obj/ui.dist/usr ui-package/
cat >ui-package/DEBIAN/control <<'END'
Package: wildos-ui
Version: 0.1.98+sysvoid1
Architecture: amd64
Maintainer: sysvoid-os <build@localhost>
Depends: qml6-module-qtquick, qml6-module-qtquick-templates, qml6-module-qtquick-layouts, qml6-module-qtquick-shapes, qml6-module-qtquick-effects, qml6-module-qtquick-window, libkf6crash6
Description: WildOS UI compiled for sysvoid-os
END
dpkg-deb --root-owner-group --build ui-package windows/wildos-ui.deb
cp windows/*.deb root/tmp/
chroot root bash -ec 'apt-get -y --no-install-recommends install /tmp/wildos-*.deb libsecret-tools kdialog libhivex-bin libwin-hivex-perl libnotify-bin; rm -f /tmp/wildos-*.deb'
