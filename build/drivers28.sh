#!/bin/bash
set -euo pipefail
cd /build
chroot root bash -eu <<'EOF'
mkdir -p /opt/sysvoid/mesa
cd /opt/sysvoid/mesa
for name in libgbm1 libegl-mesa0 libgl1-mesa-dri libglx-mesa0 mesa-libgallium mesa-vulkan-drivers; do
    apt-get download "$name:amd64=$(dpkg-query -W -f='${Version}' "$name:amd64")"
done
sha256sum *.deb > SHA256SUMS
EOF
