#!/bin/bash
set -euo pipefail
cd /build
url=https://developer.download.nvidia.com/compute/cuda/repos/debian13/x86_64
key=/usr/share/keyrings/sysvoid-nvidia.asc
curl -fsSL "$url/8793F200.pub" >root$key
test "$(gpg --show-keys --with-colons root$key | awk -F: '$1=="fpr"{print $10;exit}')" = 02182E60104FCDC26EAE1B8597A5D4CB8793F200
echo "deb [arch=amd64 signed-by=$key] $url/ /" > root/etc/apt/sources.list.d/sysvoid-nvidia.list
echo 'Package: *
Pin: origin developer.download.nvidia.com
Pin-Priority: 100

Package: libnv* libxnvctrl* libegl-* libgl* firmware-nvidia-gsp nvidia-* libnvidia-* libcuda* libglx-nvidia* libegl-nvidia* libgl*-nvidia* xserver-xorg-video-nvidia*
Pin: origin developer.download.nvidia.com
Pin-Priority: 600' >root/etc/apt/preferences.d/sysvoid-nvidia
chroot root apt-get update
# Never silently ship a stale driver or an untested newer DKMS combination.
candidate=$(chroot root apt-cache policy nvidia-open | awk '/Candidate:/ {print $2}')
test "$candidate" = 620.70.10-1 || { echo "Validate NVIDIA $candidate against the kernel before building" >&2; exit 1; }
mkdir -p root/opt/sysvoid/nvidia/partial
chroot root apt-get --download-only -y --no-install-recommends -o Dir::Cache::archives=/opt/sysvoid/nvidia install nvidia-open=620.70.10-1
(cd root/opt/sysvoid/nvidia && sha256sum *.deb >SHA256SUMS)
cp /work/build/nvidia-*.conf root/etc/dkms/
