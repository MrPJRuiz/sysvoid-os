#!/bin/bash
# Separate development roots keep GTK's tests and the Qt toolchain independent.
set -euo pipefail
test -e /.dockerenv
export DEBIAN_FRONTEND=noninteractive
cd /build
mkdir packages27
stage() {
    local base=$1
    shift
    debootstrap --variant=minbase --include=ca-certificates,build-essential,fakeroot,dpkg-dev,curl sid "$base" http://deb.debian.org/debian
    echo 'deb-src http://deb.debian.org/debian sid main' >"$base/etc/apt/sources.list.d/src.list"
    printf '#!/bin/sh\nexit 101\n' >"$base/usr/sbin/policy-rc.d"
    chmod +x "$base/usr/sbin/policy-rc.d"
    mkdir -p "$base/work" "$base/build"
    mount -t proc proc "$base/proc"
    mount -t sysfs sys "$base/sys"
    mount --rbind /dev "$base/dev"
    mount --make-rslave "$base/dev"
    mount --bind /work "$base/work"
    chroot "$base" apt-get update
    chroot "$base" apt-get -y --no-install-recommends build-dep "$@"
}
build() {
    local base=$1 name=$2
    chroot "$base" bash /work/build/port27.sh "$name"
    mkdir "packages27/$name"
    cp "$base/build/$name/"*.deb "packages27/$name/"
}
stage gtk27 gtk4
build gtk27 gtk4
chroot gtk27 bash /work/build/malcontent27.sh
mkdir packages27/malcontent
cp gtk27/build/malcontent/libmalcontent-0-0_0.14.0-*.deb packages27/malcontent/
chroot gtk27 bash /work/build/jbig27.sh
mkdir packages27/image27
cp gtk27/build/image27/{libsysvoid-jbig1,libtiff6}_*.deb packages27/image27/
solver=(coinutils coinor-osi clp coinor-cgl coinor-cbc coinmp)
chroot gtk27 apt-get -y --no-install-recommends --no-remove build-dep "${solver[@]}"
chroot gtk27 bash /work/build/solver27.sh
for n in "${solver[@]}"; do
    mkdir "packages27/$n"
    cp "gtk27/build/$n/"*.deb "packages27/$n/"
done
stage side27 cfitsio simdutf vte2.91 kpmcore calamares highway libtirpc xserver-xorg-video-fbdev shared-mime-info
chroot side27 apt-get install -y --no-install-recommends xmlto docbook-xsl
for n in cfitsio simdutf kpmcore libtirpc shared-mime-info xserver-xorg-video-fbdev highway; do
    build side27 "$n"
done
chroot side27 bash -ec '
    apt-get -y --no-remove install /build/simdutf/libsimdutf{40,-dev}_*.deb
    opts=(install /build/kpmcore/libkpmcore{14,-dev}_*.deb)
    apt-get -s "${opts[@]}" >/tmp/kpm-plan
    test "$(awk "/^Remv /{print \$2}" /tmp/kpm-plan)" = libkpmcore13
    apt-get -y "${opts[@]}"
'
build side27 vte2.91
build side27 calamares
