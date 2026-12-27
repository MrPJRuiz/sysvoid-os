#!/bin/bash
# Run against the staged Linux root, never the host.
set -euo pipefail
cd /build
test -f /.dockerenv
cmp /work/build/install-games root/usr/libexec/sysvoid-install-games
cmp /work/build/restore-graphics root/usr/local/sbin/sysvoid-restore-graphics
unshare -n chroot root bash -euo pipefail <<'TEST'
export LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
export XDG_RUNTIME_DIR=$scratch HOME=$scratch
for py in python3.14 python3.15;do
    "$py" -B -c 'import hid,usb; assert usb.__version__=="1.3.1";print(usb.__version__,hid.__file__)'
done
for file in /opt/sysvoid/steam/{libgstreamer*,libgtk-4-*,libnice10_*}.deb;do
    package=$(dpkg-deb -f "$file" Package)
    version=$(dpkg-deb -f "$file" Version)
    echo "$package $version"
    test "$version" = "$(dpkg-query -W -f='${Version}' "$package")"
done
for package in libgstreamer1.0-0 gstreamer1.0-plugins-base gstreamer1.0-plugins-good;do
    dpkg-query -W -f='${Version}\n' "$package"|grep -E '^1\.28\.10-'
done
for exe in /usr/bin/{skanpage,pavucontrol,vulkaninfo,3cpio,bc} /usr/lib/x86_64-linux-gnu/lib{wacom.so.9,raqm.so.0,mbedtls.so.21,nice.so.10,sbc.so.1};do
    libs=$(ldd -r "$exe")
    if grep -E 'undefined symbol|not found' <<<"$libs";then exit 1;fi
done
test "$(echo '6*7' | bc)" = 42
kcmshell6 --list >"$scratch/kcms"
grep -q kcm_ "$scratch/kcms"
skanpage --version 2>&1 |grep 26.12.0
VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json vulkaninfo --summary >"$scratch/vk"
grep 'Vulkan Instance Version: 1.4.372' "$scratch/vk"
grep 'deviceName' "$scratch/vk"
dpkg -V sysvoid-qt-runtime >"$scratch/verify"
test ! -s "$scratch/verify"
lsinitramfs /boot/initrd.img-7.4-amd64 >"$scratch/init"
grep -Fx init "$scratch/init"
grep -q 'scripts/live' "$scratch/init"
test -z "$(dpkg --audit)"
apt-get check
TEST
unshare -n python3 /work/build/test-pool39.py
