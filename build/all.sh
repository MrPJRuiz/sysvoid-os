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
apt-get install -y --no-install-recommends wget git ca-certificates curl build-essential cmake qt6-base-dev liblayershellqtinterface-dev libkf6service-dev squashfs-tools xorriso grub-efi-amd64-bin grub-pc-bin mtools dosfstools qemu-system-x86 ovmf seabios qemu-utils debootstrap rsync zstd cpio python3
bash /work/build/apps.sh deps
for step in bootstrap install runtime apps mailbase mail stage windows win-install suite suite-install fluent compile desktop theme image; do
    bash /work/build/$step.sh
done
bash /work/build/export.sh
