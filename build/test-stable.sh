#!/bin/bash
# Verify the upgraded desktop without exposing package tests to the network.
set -euo pipefail
cd /build
unshare -n chroot root bash -euo pipefail <<'TEST'
apt-get check
test -z "$(dpkg --audit)"
dkms --version | grep -F '3.5.2'
qemu-img --version | grep -F '11.2.0'
qemu-system-x86_64 --version | grep -F '11.2.0'
libreoffice --version | grep -F '26.8.4'
ntfsresize --version 2>&1 | grep -F '2026.12.17'
export LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen
for program in dolphin kate gwenview okular elisa ark kmail korganizer kaddressbook; do
    timeout 12 "$program" --version | grep -F '26.12.0'
done
for lib in /usr/lib/x86_64-linux-gnu/{libKF6*.so.6,libKPim6*.so.6.9,libDragonMediaBackend.so.0,libkpmcore.so.13} /usr/bin/{calamares,plasmashell,kwin_wayland}; do
    deps=$(ldd "$lib")
    if grep -F 'not found' <<<"$deps"; then echo "Broken dependency for $lib" >&2; exit 1; fi
done
TEST
