#!/bin/bash
set -euo pipefail
cd /build
export LANG=C.UTF-8
version=6.8.4
archive=plasma-discover_${version}.orig.tar.xz
test "$(chroot root dpkg-query -W -f='${Version}' plasma-discover | cut -d- -f1)" = "$version"
mkdir -p store-source store-build
curl -fsSL "https://deb.debian.org/debian/pool/main/p/plasma-discover/$archive" -o "$archive"
echo "b6be40330dcdc09e84ff2597c443801a90f80c2a6ace0d23f7e1b6a7bc16c106  $archive" | sha256sum -c -
tar xf "$archive" -C store-source --strip-components=1
(cd store-source && python3 /work/build/store-ui.py)
cmake -S store-source -B store-build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON -DBUILD_TESTING=OFF -DWITH_KCM=OFF -DWITH_NOTIFIER=ON
cmake --build store-build -j"${JOBS:-4}" --target plasma-discover DiscoverNotifier
install -Dm755 store-build/bin/plasma-discover root/usr/local/bin/plasma-discover
install -Dm755 store-build/bin/DiscoverNotifier root/usr/local/libexec/DiscoverNotifier
# Bundle matching KDE source with the adaptation and build instructions.
docs=root/usr/share/doc/sysvoid-store
mkdir -p "$docs"
cp "$archive" /work/build/{store-ui.py,store-frontend.sh,all.sh} "$docs/"
cp root/usr/share/doc/plasma-discover/copyright "$docs/"
