#!/bin/bash
# Run after Debian has resolved the baseline offline and multiarch dependencies.
set -euo pipefail
cd /build
mkdir graphics
cd graphics
fetch() {
    curl -fSL --retry 3 "$1" -o "$2"
    echo "$3  $2" | sha256sum -c -
    if [[ $2 == *.tgz ]]; then tar xf "$2"; fi
}
github=https://codeload.github.com
fetch "$github/KhronosGroup/Vulkan-Headers/tar.gz/refs/tags/v1.4.372" Vulkan-Headers.tgz 836b7b577972bbc7b263a0f42471dae3763f73b1c9936c07995abf53daaaa182
fetch "$github/KhronosGroup/Vulkan-Loader/tar.gz/refs/tags/v1.4.372" Vulkan-Loader.tgz 0a400b745d61499acf28d91094ecd6123bbc893df5dcee835284d9a9eea17880
fetch "$github/lcp/mokutil/tar.gz/refs/tags/0.7.3" mokutil.tgz c741db1ffe48f59ce31ce49186886422957c57bef69b5b0e2c18a80406d946da
fetch "$github/NVIDIA/open-gpu-kernel-modules/tar.gz/refs/tags/620.85.02" kernel.tgz afdbd06c129d83834caee49d9764ac8fe0afb2dd07e6030db776ef18befaad58
fetch https://download.nvidia.com/XFree86/Linux-x86_64/620.85.02/NVIDIA-Linux-x86_64-620.85.02.run nv.run 7e4d8a1e690ca3d4b9bd5650d19450b864ef970eb4d0a8b3a74dfcb84395e534
fetch "$github/NVIDIA/nvidia-settings/tar.gz/refs/tags/620.85.02" settings.tgz f5b392befec663259d840920b2bf8d09c715a0d227245b03f1215227ec97cb77
sh nv.run -x
python3 /work/build/nvidia-packages.py
(cd mokutil-0.7.3 && autoreconf -fi && ./configure --prefix=/usr && make -j6)
cmake -S Vulkan-Headers-1.4.372 -B headers -DCMAKE_INSTALL_PREFIX="$PWD/prefix" -DVULKAN_HEADERS_ENABLE_TESTS=OFF
cmake --install headers
for bits in 64 32; do
    cmake -S Vulkan-Loader-1.4.372 -B vk$bits -DCMAKE_PREFIX_PATH="$PWD/prefix" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-m$bits -DCMAKE_CXX_FLAGS=-m$bits
    cmake --build vk$bits -j8
done

# Assemble packages so APT tracks versions and can upgrade them later.
root=/build/root
cache=$root/opt/sysvoid
control() {
    mkdir -p "$1/DEBIAN"
    cat >"$1/DEBIAN/control" <<EOF
Package: $2
Version: $3-0sysvoid1
Architecture: $4
Maintainer: sysVoid OS <packages@localhost>
Depends: $5
Description: $6
EOF
}
control xnv libxnvctrl0 620.85.02 amd64 'libc6, libxext6, libx11-6' 'NVIDIA NV-CONTROL X extension'
echo 'Multi-Arch: same' >>xnv/DEBIAN/control
echo 'activate-noawait ldconfig' >xnv/DEBIAN/triggers
echo 'libXNVCtrl 0 libxnvctrl0 (>= 620.85.02)' >xnv/DEBIAN/shlibs
lib=xnv/usr/lib/x86_64-linux-gnu
mkdir -p "$lib"
src=nvidia-settings-620.85.02/src/libXNVCtrl/NVCtrl.c
gcc -O2 -fPIC -shared -Wl,-soname,libXNVCtrl.so.0 -o "$lib/libXNVCtrl.so.0.0.0" "$src" -lXext -lX11
ln -s libXNVCtrl.so.0.0.0 "$lib/libXNVCtrl.so.0"
install -Dm644 "$src" xnv/usr/share/doc/libxnvctrl0/copyright
dpkg-deb --build xnv "$root/tmp/xnv.deb"
chroot "$root" dpkg -i /tmp/xnv.deb
rm "$root/tmp/xnv.deb"
control mok mokutil 0.7.3 amd64 'libc6 (>= 2.34), libcrypt1, libefivar1t64 (>= 39), libkeyutils1, libssl3t64' 'Machine Owner Key management'
make -C mokutil-0.7.3 DESTDIR="$PWD/mok" install
strip mok/usr/bin/mokutil
install -Dm644 mokutil-0.7.3/COPYING mok/usr/share/doc/mokutil/copyright
dpkg-deb --build mok mok.deb
for arch in amd64 i386; do
    bits=64
    [[ $arch == amd64 ]] || bits=32
    dir=loader-$arch
    control "$dir" libvulkan1 1.4.372.0 "$arch" 'libc6 (>= 2.38)' 'Vulkan loader'
    echo 'Multi-Arch: same' >>"$dir/DEBIAN/control"
    echo 'activate-noawait ldconfig' >"$dir/DEBIAN/triggers"
    echo 'libvulkan 1 libvulkan1 (>= 1.4.372.0)' >"$dir/DEBIAN/shlibs"
    lib=$dir/usr/lib/$(dpkg-architecture -a"$arch" -qDEB_HOST_MULTIARCH)
    mkdir -p "$lib" "$dir"/etc/vulkan/{explicit_layer.d,icd.d,implicit_layer.d}
    cp -a vk$bits/loader/libvulkan.so.1* "$lib/"
    strip --strip-unneeded "$lib/libvulkan.so.1.4.372"
    install -Dm644 Vulkan-Loader-1.4.372/LICENSE.txt "$dir/usr/share/doc/libvulkan1/copyright"
    cp -r Vulkan-Loader-1.4.372/LICENSES "$dir/usr/share/doc/libvulkan1/"
    dpkg-deb --build "$dir" "libvulkan1_1.4.372.0-0sysvoid1_$arch.deb"
done
cp mok.deb libvulkan1_*amd64.deb "$root/tmp/"
chroot "$root" dpkg -i /tmp/mok.deb /tmp/libvulkan1_1.4.372.0-0sysvoid1_amd64.deb
rm "$root/tmp/mok.deb" "$root/tmp/libvulkan1_1.4.372.0-0sysvoid1_amd64.deb"
mv "$cache"/compat32/libvulkan1_*i386.deb .
cp libvulkan1_1.4.372.0-*i386.deb "$cache/compat32/"
for bundle in nvidia nv32; do
    mv "$cache/$bundle" "baseline-$bundle"
    mv "$bundle" "$cache/"
done
for bundle in nvidia nv32 compat32; do
    (cd "$cache/$bundle" && sha256sum *.deb >SHA256SUMS)
done
chroot "$root" mokutil --version
