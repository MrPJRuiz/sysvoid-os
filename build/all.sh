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
apt-get install -y --no-install-recommends libxcb-cursor-dev libxcb-image0-dev libxcb-render-util0-dev libxcb-keysyms1-dev libxcb-icccm4-dev libxcb-xkb-dev libxcb-xinerama0-dev libxcb-xinput-dev libxcb-xfixes0-dev libxcb-randr0-dev libxcb-shape0-dev libxcb-glx0-dev libxkbcommon-x11-dev libxcb-sync-dev libx11-xcb-dev libxkbcommon-dev libxcb-util-dev libegl-dev libgl-dev libvulkan-dev 7zip chrpath ninja-build gdisk fdisk ntfs-3g imagemagick wget git ca-certificates curl build-essential pkg-config cmake qt6-base-dev qt6-shadertools-dev qt6-shader-baker qt6-svg-dev liblayershellqtinterface-dev libkf6service-dev libkf6iconthemes-dev libkf6kio-dev squashfs-tools xorriso grub-efi-amd64-bin grub-pc-bin mtools dosfstools qemu-system-x86 ovmf seabios qemu-utils debootstrap python3-apt rsync zstd cpio python3 gnupg sbsigntool gettext kirigami-addons-dev libappstreamqt-dev libkf6crash-dev libkf6idletime-dev libkf6kcmutils-dev libkf6sonnet-dev libkf6purpose-dev libkf6statusnotifieritem-dev libkirigami-dev libmarkdown2-dev qcoro-qt6-dev qt6-declarative-dev qml6-module-org-kde-kitemmodels libkf6userfeedback-dev libkf6xmlgui-dev qt6-webview-dev libefivar-dev libefiboot-dev libkeyutils-dev libcrypt-dev libssl-dev gcc-multilib g++-multilib autoconf automake libtool libwayland-dev libxcb1-dev libxrandr-dev libxext-dev
for step in bootstrap install runtime store nvidia graphics openssh stable base-refresh xorg-refresh ports27 kde-refresh refresh26 integrate27 performance28 settings30 compile display31 profiles desktop theme tune28 style28 responsive32 store-frontend store-desktop performance33 upgrade36 qt37 update39 update40 update41 update42 update43 test-settings43 test-updates39 test-updates40 test-updates41 test-updates42 test-store test-theme test-files test-graphics test-offline test-stable test-ports27 test-speed28 test-firstboot29 test-settings30 test-watch test-display31 test-responsive32 test-performance33 image test-media-graphics; do
    if [[ $step == test-updates40 ]]; then
        bash /work/build/$step.sh /work/build/beta41.sha256 /work/build/beta42.sha256
    elif [[ $step == test-updates41 ]]; then
        bash /work/build/$step.sh /work/build/beta42.sha256
    else
        bash /work/build/$step.sh
    fi
    if [[ $step == nvidia ]]; then chroot root /bin/bash </work/build/cache-games.sh; fi
done
bash /work/build/export.sh
