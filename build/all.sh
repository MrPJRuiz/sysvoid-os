#!/bin/bash
# Run only inside a fresh, dedicated Debian build container.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
test -e /.dockerenv
mkdir -p /build
cd /build
test ! -e root
echo 'deb http://deb.debian.org/debian experimental main' >/etc/apt/sources.list.d/exp.list
apt-get update
apt-get install -y --no-install-recommends wget git ca-certificates curl build-essential pkg-config cmake qt6-base-dev qt6-svg-dev liblayershellqtinterface-dev libkf6service-dev libkf6iconthemes-dev libkf6kio-dev squashfs-tools xorriso grub-efi-amd64-bin grub-pc-bin mtools dosfstools qemu-system-x86 ovmf seabios qemu-utils debootstrap rsync zstd cpio python3 gnupg sbsigntool
for step in bootstrap install runtime store nvidia openssh compile desktop theme store-desktop test-store test-theme test-files test-offline image; do
    bash /work/build/$step.sh
    if [[ $step == nvidia ]]; then chroot root /bin/bash </work/build/cache-games.sh; fi
done
bash /work/build/export.sh
