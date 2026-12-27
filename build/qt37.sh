#!/bin/bash
# Run after upgrade36 in the builder. Rebuild Qt Base libraries for Debian PIE consumers.
set -euo pipefail
test -f /.dockerenv
cd "${1:-/build}"
# Invalidate earlier native builds when the patch list or recipe changes.
recipe=$(sha256sum /work/build/qt{37,39}.sh)
if [[ ! -f nativeqt/lib/libQt6Widgets.so.6.12.1 || "$(cat nativeqt/.sysvoid-recipe 2>/dev/null || true)" != "$recipe" ]]; then
    curl -fsSL --retry 3 https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz -o qtbase.tar.xz
    echo "cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53  qtbase.tar.xz" | sha256sum -c -
    # Extract into a fresh tree so a previous patch cannot leak into the build.
    source_dir=$(mktemp -d "$PWD/qtbase39.XXXXXXXX")
    tar xf qtbase.tar.xz -C "$source_dir"
    pushd "$source_dir" >/dev/null
    bash /work/build/qt39.sh
    # A theme event can precede KWin platform theme construction. The next
    # notification updates all style hints once the theme is available.
    file=qtbase-everywhere-src-6.12.1/src/gui/kernel/qguiapplication.cpp
    sed -i '/^void QGuiApplicationPrivate::processThemeChanged(/,+6 s/if (!qGuiApp)/if (!qGuiApp || !platformTheme())/' "$file"
    grep -Fq 'if (!qGuiApp || !platformTheme())' "$file"
    popd >/dev/null
    if [[ -e nativeqt ]];then mv -T nativeqt "$source_dir/previous-build";fi
    cmake -G Ninja -S "$source_dir/qtbase-everywhere-src-6.12.1" -B nativeqt -DFEATURE_xcb=ON -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" -DFEATURE_reduce_relocations=OFF \
        -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX=/opt/sysvoid-qt \
        -DQT_FEATURE_icu=ON -DFEATURE_openssl_linked=ON -DQT_FEATURE_dbus=ON
    ninja -C nativeqt -j16 Gui Widgets DBus Network
    printf '%s\n' "$recipe" >nativeqt/.sysvoid-recipe
fi
sdk=${2:-sdkbuild}
sdk=$(realpath "$sdk")
stage=$sdk/stage/opt/qt36
if ! test -f "$stage/bin/kwin_wayland";then
    bash /work/build/qt612-plasma.sh "$sdk"
fi
name=sysvoid-qt-runtime
pkg=$(mktemp -d)
trap 'rm -rf -- "$pkg"' EXIT
mkdir -p "$pkg"/{DEBIAN,opt,etc/ld.so.conf.d}
mkdir -p "$pkg/etc/sddm.conf.d"
printf '[General]\nInputMethod=\n' >"$pkg/etc/sddm.conf.d/30-physical-keyboard.conf"
cp -a root/opt/sysvoid-qt "$pkg/opt/"
qt=$pkg/opt/sysvoid-qt
# The other SDK database drivers depend on vendor libraries absent from the image.
find "$qt/plugins/sqldrivers" -type f -name 'libqsql*.so' ! -name libqsqlite.so -delete
# The first bootstrap stages the SDK as unpackaged files.
find root/opt/sysvoid-qt/plugins/sqldrivers -type f -name 'libqsql*.so' ! -name libqsqlite.so -delete
for bin in "$qt"/bin/sysvoid-*;do cp "$stage/bin/${bin##*/}" "$bin";done
find "$qt" -type f -name "*.debug" -delete
for part in Core Gui Widgets DBus Network;do
    cp "nativeqt/lib/libQt6$part.so.6.12.1" "$qt/lib/libQt6$part.so.6"
    chrpath -d "$qt/lib/libQt6$part.so.6"
done
cp "$stage/lib/libkwin.so.6" "$qt/lib/"
ln -sfn /usr/lib/qt6/libexec "$qt/libexec"
ln -sfn /usr/share/qt6/resources "$qt/resources"
ln -sfn /usr/share/qt6/translations "$qt/translations"
echo '/opt/sysvoid-qt/lib' >"$pkg/etc/ld.so.conf.d/00-sysvoid-qt.conf"
# Preserve native KDE plugins alongside the matching Qt modules.
q=/usr/lib/x86_64-linux-gnu/qt6
for group in plugins qml; do
    for file in root$q/$group/*; do
        dest=$qt/$group/${file##*/}
        if [[ -L $dest ]];then continue;fi
        if [[ ! -e $dest ]];then
            ln -s "${file#root}" "$dest"
        elif [[ -d $dest ]];then
            for child in "$file"/*;do
                [[ -e $child && ! -e $dest/${child##*/} && ! -L $dest/${child##*/} ]] || continue
                ln -s "${child#root}" "$dest/"
            done
        fi
    done
done
cat >"$pkg/DEBIAN/control" <<EOF
Package: $name
Version: 6.12.1-1sysvoid39
Architecture: amd64
Maintainer: sysVoid OS <build@sysvoid.com>
Depends: libc6, libicu78, liburing2, libqt6core6t64, kwin-wayland, plasma-workspace
Description: sysVoid desktop runtime with Qt 6.12.1 and matching Plasma components
EOF
for script in preinst postrm;do
    printf '#!/bin/sh\nset -e\n' >"$pkg/DEBIAN/$script"
    chmod 755 "$pkg/DEBIAN/$script"
done
echo 'case "$1" in remove|abort-install) ;; *) exit 0;; esac' >>"$pkg/DEBIAN/postrm"
replace(){
    test -f "root$1"
    install -D -m "$3" "$stage/$2" "$pkg$1"
    echo "dpkg-divert --package $name --rename --divert $1.sysvoid-original --add $1" >>"$pkg/DEBIAN/preinst"
    echo "dpkg-divert --package $name --rename --divert $1.sysvoid-original --remove $1" >>"$pkg/DEBIAN/postrm"
}
replace /usr/bin/plasmashell bin/plasmashell 755
# Haruna's upstream RUNPATH forces a mix of distribution Qt and the new runtime.
cp root/usr/bin/haruna "$stage/bin/haruna"
chrpath -d "$stage/bin/haruna"
replace /usr/bin/haruna bin/haruna 755
replace /usr/bin/kwin_wayland bin/kwin_wayland 755
replace /usr/lib/qt6/bin/qtpaths6 bin/qtpaths6 755
replace "$q/plugins/kf6/kded/appmenu.so" plugins/kf6/kded/appmenu.so 644
echo 'activate-noawait ldconfig' >"$pkg/DEBIAN/triggers"
dpkg-deb -Zzstd -z3 --build "$pkg" root/tmp/qt37.deb
chroot root dpkg -i /tmp/qt37.deb
rm root/tmp/qt37.deb
chroot root ldconfig
bash /work/build/test-qt37.sh
unshare -n python3 /work/build/test-qt-loader37.py
