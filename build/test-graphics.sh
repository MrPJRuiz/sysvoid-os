#!/bin/bash
set -euo pipefail
cd /build
test "$(chroot root mokutil --version)" = 0.7.3
grep -Fxq 'try_sign_modules="true"' root/etc/dkms/framework.conf.d/sysvoid-signing.conf
chroot root test -x /lib/modules/7.4-amd64/build/scripts/sign-file
test ! -e root/var/lib/dkms/mok.key
test ! -e root/var/lib/dkms/mok.pub
for arch in nvidia nv32; do
    test "$(dpkg-deb -f root/opt/sysvoid/$arch/nvidia-vulkan-icd_*.deb Version)" = 620.85.02-0sysvoid1
done

# Exercise the actual packaged loaders through Mesa's CPU Vulkan driver.
work=$(mktemp -d)
trap 'rm -rf "$work"; rm -f root/tmp/sysvoid-vk-test' EXIT
mkdir "$work/tmp"
ln -s usr/lib "$work/lib"
for deb in root/opt/sysvoid/compat32/*_i386.deb; do
    dpkg-deb -x "$deb" "$work"
done
for bits in 64 32; do
    target=root
    [[ $bits == 64 ]] || target=$work
    gcc -m$bits -Igraphics/prefix/include /work/tests/vulkan.c -L"$target/usr/lib/$(gcc -m$bits -print-multiarch)" \
        -l:libvulkan.so.1 -o "$target/tmp/sysvoid-vk-test"
    VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json unshare -n chroot "$target" /tmp/sysvoid-vk-test
done
