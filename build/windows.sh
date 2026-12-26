#!/bin/bash
set -eu
cd /build/upstream/packages
apt-get -y --no-install-recommends build-dep ./wildos-winmode ./wildos-rdp
mkdir -p /build/windows
cp -r wildos-{winmode,rdp} /build/windows/
cd /build/windows
find wildos-winmode/setup -name '*.qml' -exec sed -i '/qsTr(/s/Wild OS/sysVoid OS/g' {} +
sed -i '/^find_package(Qt6 /a find_package(Qt6GuiPrivate REQUIRED)' wildos-rdp/CMakeLists.txt
chown -R nobody /build/windows
for p in rdp winmode; do
  (cd wildos-$p; runuser -u nobody -- env HOME=/build/windows DEB_BUILD_OPTIONS="parallel=8 nocheck nostrip" dpkg-buildpackage -us -uc -b)
done
