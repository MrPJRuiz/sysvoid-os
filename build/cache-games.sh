#!/bin/bash
# Run in the image chroot at build time only.
set -euo pipefail
export LC_ALL=C.UTF-8
cd /opt/sysvoid
dpkg --add-architecture i386
trap 'dpkg --remove-architecture i386' EXIT
apt-get -o APT::Update::Error-Mode=any update
fetch() {
    local group=$1
    shift
    mkdir -p "$group/partial"
    apt-get -y -t experimental --download-only --no-install-recommends --no-remove \
        -o Dir::Cache::archives="/opt/sysvoid/$group" install "$@"
}
fetch compat32 libgl1:i386 libgl1-mesa-dri:i386 mesa-vulkan-drivers:i386 libvulkan1:i386 libstdc++6:i386
fetch steam steam-installer curl:amd64
# Keep the GPU libraries matched to the offline driver. Prefer NVIDIA's
# multiarch builds over Debian experimental only for this transaction.
printf 'Package: *:any\nPin: origin developer.download.nvidia.com\nPin-Priority: 999\n' >/tmp/sysvoid-gpu.pref
fetch nv32 -o Dir::Etc::preferences=/tmp/sysvoid-gpu.pref nvidia-driver-libs:i386=620.70.10-1 nvidia-vulkan-icd:i386=620.70.10-1
for bundle in steam nv32; do
    for deb in "$bundle"/*.deb; do
        base=${deb##*/}
        if [[ -f compat32/$base ]] || [[ $bundle == nv32 && -f nvidia/$base ]]; then
            rm "$deb"
        fi
    done
done
for bundle in compat32 steam nv32; do
    (cd "$bundle" && sha256sum *.deb >SHA256SUMS)
done
