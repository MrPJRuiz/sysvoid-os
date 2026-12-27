#!/bin/bash
# Build a private migration candidate in a fresh directory in the Linux builder.
# Never install the SDK or override Qt for the host session.
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
mkdir "$1"
cd "$1"
dest=$PWD
mkdir sdk stage
origin=https://download.qt.io
sdkurl=$origin/online/qtsdkrepository/linux_x64/desktop/qt6_6121/qt6_6121
cache=${QT_ARCHIVES:-}
seven=$(command -v 7z)
while read -r hash file; do
    component=$(cut -d- -f1 <<<"$file")
    if [[ "$file" == qtwayland-compositor-* ]]; then component=qtwaylandcompositor; fi
    case "$component" in
        qtlocation) url=$origin/official_releases/qt/6.12/6.12.1/submodules/$file ;;
        *)
            case "$component" in
                qtbase|qtwayland|qttools|qtsvg|qtdeclarative|icu) addon= ;;
                *) addon=.addons.$component ;;
            esac
            url=$sdkurl/qt.qt6.6121$addon.linux_gcc_64/6.12.1-0-202611180427$file ;;
    esac
    if [[ -n "$cache" && -f "$cache/$file" ]]; then
        cp "$cache/$file" .
    else
        curl -fsSL --proto '=https' --retry 3 "$url" -o "$file"
    fi
    echo "$hash  $file" | sha256sum -c -
    case "$component" in
        qtlocation) tar xf "$file" ;;
        icu) "$seven" x -y -osdk/lib "$file" >/dev/null ;;
        *) "$seven" x -y -osdk '-x!lib/libQt6*.so' "$file" >/dev/null ;;
    esac
done < "$repo/build/qt612.sha256"
# Recreate unversioned linker names. 7z rejects chained links on some hosts.
for real in sdk/lib/libQt6*.so.6; do
    test -s "$real"
    ln -sf "$(basename "$real")" "$(dirname "$real")/$(basename "$real" .6)"
done
export LANG=C.UTF-8 LD_LIBRARY_PATH=$dest/sdk/lib
common=(-G Ninja -DCMAKE_PREFIX_PATH="$dest/sdk" -DCMAKE_BUILD_TYPE=Release)
cmake -S qtlocation-everywhere-src-6.12.1 -B location "${common[@]}" \
    -DCMAKE_INSTALL_PREFIX="$dest/sdk" -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF
cmake --build location -j10
cmake --install location
cmake -S "$repo" -B sysvoid "${common[@]}" -DCMAKE_INSTALL_PREFIX=/opt/qt36 \
    -DCMAKE_INSTALL_RPATH='$ORIGIN/../lib' -DCMAKE_EXE_LINKER_FLAGS=-Wl,--disable-new-dtags
cmake --build sysvoid -j10
export QT_QPA_PLATFORM=offscreen HOME=$dest/home
mkdir "$HOME"
ctest --test-dir sysvoid --output-on-failure
sysvoid/sysvoid-settings --test-pages
DESTDIR="$dest/stage" cmake --install sysvoid --strip
d=$dest/stage/opt/qt36
mkdir "$d/lib"
cp -L sdk/lib/libQt6*.so.6 sdk/lib/libicu{data,i18n,uc}.so.73 "$d/lib/"
cp -a sdk/{plugins,qml} "$d/"
printf '[Paths]\nPrefix=..\nPlugins=/usr/lib/x86_64-linux-gnu/qt6/plugins\n' >"$d/bin/qt.conf"
unset LD_LIBRARY_PATH
for exe in "$d"/{bin,libexec,sbin}/sysvoid-*; do
    deps=$(ldd -r "$exe")
    if grep -E 'not found|undefined symbol|libQt6.*=> /usr/' <<<"$deps"; then
        echo "Unresolved or mixed libraries in $exe" >&2
        exit 1
    fi
done
QT_PLUGIN_PATH="$d/plugins" "$d/bin/sysvoid-settings" --test-pages
echo "Staged for isolated testing in $d"
