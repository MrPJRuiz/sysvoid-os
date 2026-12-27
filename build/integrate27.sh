#!/bin/bash
# Bind every ABI change to the consumer built against it.
set -euo pipefail
cd /build
dest=root/tmp/upgrade27
mkdir "$dest"
for pair in \
    malcontent/libmalcontent-0-0 image27/{libsysvoid-jbig1,libtiff6} kpmcore/libkpmcore14 calamares/calamares simdutf/libsimdutf40 \
    vte2.91/{libvte-2.91-0,libvte-2.91-common,gir1.2-vte-2.91} \
    libtirpc/{libtirpc3t64,libtirpc-common} shared-mime-info/shared-mime-info \
    xserver-xorg-video-fbdev/xserver-xorg-video-fbdev gtk4/gtk-update-icon-cache \
    highway/libhwy1t64 coinutils/coinor-libcoinutils3v5 coinor-osi/coinor-libosi1v5 \
    clp/coinor-libclp1 coinor-cgl/coinor-libcgl1 coinor-cbc/coinor-libcbc3.1 coinmp/coinor-libcoinmp0; do
    files=(packages27/"${pair}"_*.deb)
    test "${#files[@]}" = 1
    cp "${files[0]}" "$dest/"
done
chroot root bash -eu <<'INSTALL'
export DEBIAN_FRONTEND=noninteractive
opts=(--no-install-recommends install /tmp/upgrade27/*.deb libjbig0- libkpmcore13- libsimdutf39- libcfitsio10t64-)
apt-get -s "${opts[@]}" >/tmp/transition27
diff -u <(printf '%s\n' libcfitsio10t64 libjbig0 libkpmcore13 libsimdutf39) <(awk '/^Remv /{print $2}' /tmp/transition27 | LC_ALL=C sort)
apt-get -y "${opts[@]}"
apt-get check
INSTALL
pool=root/opt/sysvoid/steam
mkdir baseline-gtk27
for n in libgtk-4-1 libgtk-4-common; do
    mv "$pool/${n}"_*.deb baseline-gtk27/
    cp packages27/gtk4/"${n}"_*.deb "$pool/"
done
(cd "$pool" && sha256sum *.deb >SHA256SUMS)
