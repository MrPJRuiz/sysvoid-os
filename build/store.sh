#!/bin/bash
# Only the image builder downloads catalogs. Installation copies the staged data.
set -euo pipefail
cd /build
export DEBIAN_FRONTEND=noninteractive LANG=C.UTF-8
chroot root apt-get -y --no-install-recommends install flatpak plasma-discover-backend-flatpak/experimental libfuse2t64 desktop-file-utils
curl -fsSL https://dl.flathub.org/repo/flathub.flatpakrepo -o root/tmp/flathub.flatpakrepo
echo '3371dd250e61d9e1633630073fefda153cd4426f72f4afa0c3373ae2e8fea03a  root/tmp/flathub.flatpakrepo' | sha256sum -c -
chroot root flatpak remote-add --system --if-not-exists --from flathub /tmp/flathub.flatpakrepo
chroot root flatpak update --system --appstream flathub
chroot root appstreamcli refresh-cache --force
