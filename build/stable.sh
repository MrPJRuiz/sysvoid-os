#!/bin/bash
# Run only inside the dedicated sysVoid builder.
set -euo pipefail
test -f /.dockerenv
export DEBIAN_FRONTEND=noninteractive
cd /build
mkdir -p up25
cd up25
fetch() {
    curl -fsSL --retry 3 "$1" -o "$2"
    echo "$3  $2" | sha256sum -c -
    tar xf "$2"
}
fetch https://codeload.github.com/dell/dkms/tar.gz/refs/tags/v3.5.2 dkms.tgz 55803fa27acaaf512fddfa207b39dc59e022d4f5d830cc1495205513bb085bb9
fetch https://codeload.github.com/NVIDIA/egl-wayland2/tar.gz/refs/tags/v1.0.3 wayland.tgz 099ee51bc3aa255671a2de6e607a7911047e13aaf16237bb31fbf62c3b43e685
fetch https://codeload.github.com/NVIDIA/egl-x11/tar.gz/refs/tags/v1.0.7 x11.tgz eea8a2ecac5fc6b4b45fef37680b6087a87ea9b8a6a3b43f31d81dc5e9ce46ea
fetch https://download.qemu.org/qemu-11.2.0.tar.xz qemu.tar.xz baae6eac4a6dbeffaff194e23f0fe7f72514480071bb2d0f0e9b70c3b4aaded5
fetch https://deb.debian.org/debian/pool/main/q/qemu/qemu_11.2.0~rc2+ds-1.debian.tar.xz debian.tar.xz 95f14922af4a9a039bbad9e0c4411f40b5ccb10cf8c246330ca031139197b472
fetch https://cdn.kernel.org/pub/linux/kernel/firmware/linux-firmware-20261224.tar.xz fw.tar.xz c87e3991a53c78308c1eaa96d2ccf546980593eb09831fdba0a100acde37500c
apt-get install --no-install-recommends -y meson ninja-build libglib2.0-dev libpixman-1-dev libslirp-dev libfdt-dev liburing-dev libcap-ng-dev libaio-dev libseccomp-dev libusb-1.0-0-dev libvdeplug-dev libepoxy-dev libvirglrenderer-dev libgtk-3-dev libspice-server-dev libpulse-dev libpipewire-0.3-dev libzstd-dev liblzma-dev libnuma-dev libgnutls28-dev libssh-dev libusbredirparser-dev libfuse3-dev libcurl4-openssl-dev libpng-dev libjpeg-dev libvte-2.91-dev libdrm-dev eglexternalplatform-dev libxcb-present-dev libxcb-dri3-dev libxcb-sync-dev libx11-xcb-dev libxcb-randr0-dev libxcb-xfixes0-dev libwayland-dev libgbm-dev libegl-dev libxext-dev wayland-protocols libxcb1-dev libx11-dev libxshmfence-dev libxcb-shm0-dev libxcb-dri2-0-dev
apt-get install -y --no-install-recommends python3-qemu-qmp python3-wheel python3-pycotap libwayland-egl-backend-dev
DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends libattr1-dev libcap-dev libbrlapi-dev libcacard-dev libasound2-dev libncurses-dev python3-venv libbpf-dev libz-dev libsnappy-dev libcapstone-dev
cd qemu-11.2.0
patch -p1 <../debian/patches/qemu-bridge-helper-path.patch
patch -p1 <../debian/patches/microvm-default-machine-type.patch
mkdir regular && cd regular
../configure --prefix=/usr --libdir=/usr/lib/x86_64-linux-gnu --libexecdir=/usr/lib/qemu --target-list=x86_64-softmmu,i386-softmmu --disable-docs --disable-werror --disable-guest-agent --disable-xen --disable-debug-info --disable-gtk --disable-sdl --disable-opengl --disable-spice --disable-rust --disable-download --enable-kvm --enable-slirp --enable-virtfs --enable-modules --enable-module-upgrades --enable-tools --audio-drv-list=oss,alsa
ninja -j18 >../../ninja.log 2>&1
cd /build
cd up25/qemu-11.2.0
mkdir micro
cp ../debian/microvm-devices.mak configs/devices/x86_64-softmmu/microvm.mak
cd micro
../configure --prefix=/usr --disable-docs --disable-werror --disable-debug-info --disable-download --extra-cflags=-DCONFIG_MICROVM_DEFAULT=1 --without-default-features --target-list=x86_64-softmmu --enable-kvm --disable-tcg --enable-pixman --enable-vnc --enable-virtfs --enable-linux-aio --enable-linux-io-uring --enable-numa --enable-attr --enable-coroutine-pool --audio-drv-list="" --without-default-devices --with-devices-x86_64=microvm --enable-vhost-kernel --enable-vhost-net --enable-vhost-vdpa --enable-vhost-user --enable-vhost-user-blk-server --enable-vhost-crypto --enable-seccomp
ninja -j14 qemu-system-x86_64 >../../micro.log
cd /build
cd up25
for p in egl-wayland2-1.0.3 egl-x11-1.0.7; do meson setup --buildtype=release --prefix=/usr "$p-64" "$p" && ninja -C "$p-64";done
dpkg --add-architecture i386
apt-get update
mkdir -p i386
cd i386
apt-get download libwayland-egl-backend-dev:i386 libdrm-dev:i386 libgbm-dev:i386 libwayland-dev:i386 libx11-dev:i386 libx11-xcb-dev:i386 libxcb1-dev:i386 libxcb-dri3-dev:i386 libxcb-present-dev:i386 libxcb-randr0-dev:i386 libxcb-xfixes0-dev:i386 libxcb-sync-dev:i386 libxcb-render0-dev:i386 libxcb-shape0-dev:i386 libxau-dev:i386 libxdmcp-dev:i386 libegl-dev:i386 libgl-dev:i386 libglx-dev:i386
for p in *.deb /build/root/opt/sysvoid/{compat32,nv32,steam}/*_i386.deb;do dpkg-deb -x "$p" .; done
cd ..
export PKG_CONFIG_PATH=$PWD/i386/usr/lib/i386-linux-gnu/pkgconfig
export CC="gcc -m32" CFLAGS="-I$PWD/i386/usr/include" LDFLAGS="-L$PWD/i386/usr/lib/i386-linux-gnu -Wl,-rpath-link,$PWD/i386/usr/lib/i386-linux-gnu"
for p in egl-wayland2-1.0.3 egl-x11-1.0.7;do meson setup --buildtype=release --prefix=/usr "$p-32" "$p"; ninja -C "$p-32";done
unset CC PKG_CONFIG_PATH CFLAGS LDFLAGS
cd /build
python3 /work/build/refresh-packages.py
for g in nvidia nv32; do (cd root/opt/sysvoid/$g; sha256sum *.deb >SHA256SUMS); done
chroot root apt-get -y --no-remove --no-install-recommends install dash/experimental ntfs-3g/experimental runit-helper/experimental
chroot root bash -ec "apt-get -y --no-remove --no-install-recommends install /tmp/sysvoid-updates/*.deb"
chroot root flatpak install -y --noninteractive --system flathub org.chromium.Chromium
chroot root apt-get purge -y chromium chromium-common
chroot root bash -ec 'dpkg-query -W -f="\${Package} \${source:Package}\n" | awk "\$2==\"libreoffice\" {print \$1\"/sid\"}"|xargs apt-get -y --no-remove --no-install-recommends --allow-downgrades install'
