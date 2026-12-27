#!/bin/bash
# Only for the disposable build container. Later modules link against earlier ones.
set -euo pipefail
test -f /.dockerenv
export DEBIAN_FRONTEND=noninteractive
cd /build/up25
get_source() {
    mkdir "$1-src"
    (
        cd "$1-src"
        while read -r hash file; do
            curl -fsSLO --retry 3 "https://download.kde.org/stable/$2/$file"
            echo "$hash  $file" | sha256sum -c -
            tar xf "$file"
        done <"/work/build/$1.sha256"
    )
}
get_source kf frameworks/6.33
get_source gear release-service/26.12.0/src
sed -E 's/^.*  (.*)-6\.33\.0.tar.xz$/kf6-\1/; /extra-cmake-modules/d' /work/build/kf.sha256 >kf-deps
sed -E 's/^.*  (.*)-26\.12\.0.tar.xz$/\1/; s/^elisa$/elisa-player/' /work/build/gear.sha256 >gear-deps
xargs apt-get build-dep --no-remove --no-install-recommends -y <kf-deps
xargs apt-get build-dep --no-remove --no-install-recommends -y <gear-deps
apt-get install -y --no-install-recommends libfl-dev qt6-base-private-dev qt6-declarative-private-dev qt6-wayland-private-dev libkissfft-dev libavcodec-dev libavformat-dev libavutil-dev libswresample-dev libswscale-dev libcdio-dev libsdl3-dev
# Some optional features become available as sibling projects finish.
# Retry failed configuration only while the set of built projects grows.
build_series() {
    local count
    while true; do
        count=$(find kde-build -name done | wc -l)
        if python3 /work/build/kde-build.py "$1"; then return 0; fi
        (( $(find kde-build -name done | wc -l) > count )) || return 1
    done
}
mkdir -p kde-build
build_series kf-src
curl -fsSL --retry 3 https://invent.kde.org/libraries/dragon-media-backend/-/archive/v0.90.0/dragon-media-backend-v0.90.0.tar.gz -o dragon.tar.gz
echo '023436aaca935a570a825bb2981f79c0c03cfa35402728f46210c5c0de6dfc31  dragon.tar.gz' | sha256sum -c -
tar xf dragon.tar.gz
cmake -GNinja -S dragon-media-backend-v0.90.0 -B dragon -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=OFF
ninja -C dragon -j4
DESTDIR=/build/up25/dstage cmake --install dragon --strip
cp -a dstage/usr/. /usr/
# Build Gwenview against the same CFITSIO ABI that will ship in the image.
apt-get install -y --no-remove --no-install-recommends /build/packages27/cfitsio/libcfitsio{11,-dev}_*.deb
build_series gear-src
python3 /work/build/kde-packages.py kf
chroot /build/root bash -ec 'apt-get install -y --no-install-recommends --no-remove /tmp/update-kf/*.deb'
cp /build/packages27/cfitsio/libcfitsio11_*.deb /build/root/tmp/
python3 /work/build/kde-packages.py gear
cd /build
export DEBIAN_FRONTEND=noninteractive
chroot root bash -eu <<'GEAR'
set -o pipefail
opts=(--no-install-recommends install libepub0 libdjvulibre21 /tmp/libcfitsio11_*.deb /tmp/update-gear/*.deb libkpim6calendarutils6- libkcalendarutils-data- libokular6core4- libntfs-3g92-)
apt-get -s "${opts[@]}" >/tmp/gear-plan
diff -u <(printf '%s\n' libkcalendarutils-data libkpim6calendarutils6 libntfs-3g92 libokular6core4) <(awk '/^Remv /{print $2}' /tmp/gear-plan | LC_ALL=C sort)
apt-get -y "${opts[@]}"
apt-get check
GEAR
