#!/bin/bash
# Run in the disposable builder after the desktop and theme stages.
set -euo pipefail
test -f /.dockerenv
cd "${1:-/build}"
base=$PWD
test -s root/var/lib/dpkg/status
test ! -d root/opt/sysvoid-qt
chroot root env DEBIAN_FRONTEND=noninteractive apt-get -y --no-remove --no-install-recommends install fwupd orca speech-dispatcher-espeak-ng
bash /work/build/qt612.sh "$base/sdkbuild"
d=root/opt/sysvoid-qt
mkdir -p "$d/bin"
cp -a sdkbuild/stage/opt/qt36/{lib,plugins,qml} "$d/"
q=/usr/lib/x86_64-linux-gnu/qt6
for plugin in kf6 plasma kstyle_config styles ksysguard ksystemstats powerdevil;do
    ln -s "$q/plugins/$plugin" "$d/plugins/"
done
for group in org com;do
    if test -d "root$q/qml/$group";then ln -s "$q/qml/$group" "$d/qml/";fi
done
printf '[Paths]\nPrefix=..\nPlugins=plugins\nQmlImports=qml, /usr/lib/x86_64-linux-gnu/qt6/qml\n' >"$d/bin/qt.conf"
for app in settings welcome os remote tasks files refresh appimage saver boost;do
    cp "sdkbuild/stage/opt/qt36/bin/sysvoid-$app" "$d/bin/"
    ln -sfn "../../opt/sysvoid-qt/bin/sysvoid-$app" "root/usr/bin/sysvoid-$app"
done
mkdir upstream
cd upstream
mkdir packages deps
for c in plasma-firewall plasma-desktop plasma-workspace;do
    apt-get source --only-source "$c"/experimental
    LC_ALL=C apt-get -s -t experimental --no-install-recommends build-dep "$c"/experimental >"$c.plan"
done
awk '/^Inst /{v=($3~/^\(/?$3:$4);print $2"="substr(v,2)}' *.plan | sort -u >packages.list
(cd packages && xargs -r apt-get download <../packages.list)
for pkg in packages/*.deb;do dpkg-deb -x "$pkg" deps;done
python3 /work/build/editors36.py
d=$PWD/deps/usr
a=x86_64-linux-gnu
cp -a "$base/root/usr/lib/$a"/libQt6Location.so.6* "$d/lib/$a/"
export LANG=C.UTF-8 CPLUS_INCLUDE_PATH=$d/include:$d/include/$a LIBRARY_PATH=$d/lib/$a
export LD_LIBRARY_PATH=$d/lib/$a PKG_CONFIG_PATH=$d/lib/$a/pkgconfig:$d/share/pkgconfig
for pair in desktop:mouse firewall:firewall workspace:users;do
    component=${pair%:*}
    target=kcm_${pair#*:}
    cmake -G Ninja -S "plasma-$component-6.8.4" -B "$component" \
        -DQt6Location_DIR="$d/lib/$a/cmake/Qt6Location" -DCMAKE_PREFIX_PATH="$d" \
        -DCMAKE_INSTALL_PREFIX=/usr -DKF6QuickCharts_DIR=/usr/lib/$a/cmake/KF6QuickCharts \
        -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release
    ninja -C "$component" -j5 "$target"
    path=plasma/kcms/systemsettings/$target.so
    install -m644 "$component/bin/$path" "$base/root$q/plugins/$path"
    chrpath -d "$base/root$q/plugins/$path"
done
