#!/bin/bash
# Flatpak needs only the client library, with no web or timer service.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
cd /build
apt-get install -y --no-install-recommends --no-remove libglib-testing-dev libaccountsservice-dev gi-docgen libgirepository1.0-dev dbus-daemon libdbus-1-dev libpolkit-gobject-1-dev
mkdir malcontent
cd malcontent
curl -fsSL --retry 3 https://gitlab.freedesktop.org/pwithnall/malcontent/-/archive/0.14.0/malcontent-0.14.0.tar.gz -o upstream
echo 'e581a0a1859cfd38ebb1aade3adce2592f53771560b1ab704dcd6e2afda8be24  upstream' | sha256sum -c -
tar xf upstream --strip-components=1
sed -i '/^libgsystemservice_dep =/,$d' meson.build
echo "subdir('libmalcontent')" >>meson.build
meson setup out --prefix=/usr --wrap-mode=nodownload --buildtype=release
ninja -C out
meson test -C out --print-errorlogs
apt-get download libmalcontent-0-0=0.13.1-5+b1
echo 'a0612e64ba7cd96626546f97e17b56340b46056ffca0007e7eb7305aacb5de44  libmalcontent-0-0_0.13.1-5+b1_amd64.deb' | sha256sum -c -
dpkg-deb -R libmalcontent-0-0_0.13*.deb tree
lib=tree/usr/lib/x86_64-linux-gnu
old=$lib/libmalcontent-0.so.0
new=out/libmalcontent/libmalcontent-0.so.0.14.0
readelf -d "$new" |grep -F '[libmalcontent-0.so.0]'
symbols(){ nm -D --defined-only "$1" | awk '{print $NF}' | LC_ALL=C sort -u; }
LC_ALL=C comm -23 <(symbols "$old") <(symbols "$new") >lost
test ! -s lost
rm "$old" "$old".13.*
install -m644 "$new" "$lib/"
ln -s "$(basename "$new")" "$old"
sed -i 's/^Source:.*/Source: malcontent/;s/^Version:.*/Version: 0.14.0-0sysvoid1/;s/^Maintainer:.*/Maintainer: sysVoid OS <packages@localhost>/;/^Installed-Size:/d' tree/DEBIAN/control
mkdir -p debian
touch debian/control
deps=$(dpkg-shlibdeps -O "$new")
[[ $deps == shlibs:Depends=libaccountsservice1* ]]
sed -i "s/^Depends:.*/Depends: ${deps#*=}/" tree/DEBIAN/control
install -m644 COPYING tree/usr/share/doc/libmalcontent-0-0/COPYING
(cd tree;find usr -type f -print0|sort -z|xargs -0 md5sum >DEBIAN/md5sums)
dpkg-deb --root-owner-group -b tree .
