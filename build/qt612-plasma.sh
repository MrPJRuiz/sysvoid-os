#!/bin/bash
# Run after qt612.sh in the disposable builder with sid and experimental deb-src.
# This only creates files in the staging directory. Do not change system packages.
set -euo pipefail
cd "$1"
dest=$PWD
test -f sdk/lib/libQt6Core.so.6.12.1
mkdir packages deps
for component in kwin plasma-workspace; do
    file=$component-6.8.4.tar.xz
    curl -fsSL --proto '=https' --retry 3 "https://download.kde.org/stable/plasma/6.8.4/$file" -o "$file"
    case $component in
        kwin) hash=f5aab060c861f0961b747585da631d7bd781052d5096335af2afbec535daad2b ;;
        plasma-workspace) hash=3e2038802b7317ffdd11d43282e92447dd8586bb564561b95e3273879d27f918 ;;
    esac
    echo "$hash  $file" | sha256sum -c -
    tar xf "$file"
    LC_ALL=C apt-get -s -t experimental --no-install-recommends build-dep "$component/experimental" >"$component.plan"
done
awk '/^Inst /{v=($3~/^\(/?$3:$4);print $2"="substr(v,2)}' *.plan | sort -u >packages.list
if test -s packages.list; then
    (cd packages && xargs -r apt-get download <../packages.list)
    for pkg in packages/*.deb; do dpkg-deb -x "$pkg" deps; done
fi
p=$dest/deps/usr
arch=x86_64-linux-gnu
mkdir -p "$p/include/xcb"
cp -an /usr/include/xcb/*.h "$p/include/xcb/"
export LANG=C.UTF-8 LD_LIBRARY_PATH=$dest/sdk/lib:$p/lib/$arch
export PKG_CONFIG_PATH=$p/lib/$arch/pkgconfig:$p/share/pkgconfig
export CPLUS_INCLUDE_PATH=$p/include:$p/include/$arch LIBRARY_PATH=$p/lib/$arch
common=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$dest/sdk;$p" -DBUILD_TESTING=OFF)
cmake -S kwin-6.8.4 -B kbuild "${common[@]}" -DCMAKE_INSTALL_PREFIX=/usr
cmake --build kbuild --target kwin_wayland -j12
cmake -S plasma-workspace-6.8.4 -B pbuild "${common[@]}" -DCMAKE_INSTALL_PREFIX=/usr \
    -DKF6QuickCharts_DIR="/usr/lib/$arch/cmake/KF6QuickCharts"
cmake --build pbuild --target appmenu plasmashell -j6
d=$dest/stage/opt/qt36
mkdir -p "$d/plugins/kf6/kded"
cp -L kbuild/bin/libkwin.so.6 "$d/lib/"
cp pbuild/bin/kf6/kded/appmenu.so "$d/plugins/kf6/kded/"
cp pbuild/bin/plasmashell kbuild/bin/kwin_wayland sdk/bin/qtpaths6 "$d/bin/"
chrpath -d "$d/bin/plasmashell" "$d/bin/kwin_wayland" "$d/lib/libkwin.so.6" "$d/plugins/kf6/kded/appmenu.so"
LD_LIBRARY_PATH="$d/lib:$p/lib/$arch" "$d/bin/kwin_wayland" --version
