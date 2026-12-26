#!/bin/bash
set -eu
cd /build/upstream/packages
apps=(games voice lighting link remote backup office)
mkdir -p /build/suite
dirs=()
for a in "${apps[@]}"; do
  dirs+=("./wildos-$a")
  cp -a wildos-$a /build/suite/
done
apt-get -y --no-install-recommends build-dep "${dirs[@]}"
cd /build/suite
find . -name '*.qml' -exec sed -i '/qsTr(/s/Wild OS/sysVoid OS/g' {} +
sed -i '/^find_package(Qt6 6.8 /a find_package(Qt6GuiPrivate REQUIRED)' wildos-games/CMakeLists.txt
sed -i '/^ wildos-branding /d' wildos-office/debian/control
cp -r /build/upstream/packages/wildos-rdp .
sed -i '/^find_package(Qt6 6.8 /a find_package(Qt6GuiPrivate REQUIRED)' wildos-remote/CMakeLists.txt
chown -R nobody /build/suite
for a in "${apps[@]}"; do
  echo "$a"
  (cd wildos-$a; runuser -u nobody -- env HOME=/build/suite DEB_BUILD_OPTIONS="parallel=10 nocheck nostrip" dpkg-buildpackage -us -uc -b) >$a.log 2>&1 || { tail -40 "$a.log"; exit 1; }
done
