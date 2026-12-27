#!/bin/bash
set -euo pipefail
cd /build
chroot root env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends --no-remove print-manager/experimental plasma-firewall/experimental kde-config-flatpak/experimental plasma-thunderbolt/experimental kinfocenter/experimental filelight ufw smartmontools cups-daemon cups-client cups-filters cups-server-common plasma-disks/experimental kup-backup skanpage
# Don't distribute the build machine's temporary TLS identity.
find root/etc/ssl/certs -type l -lname ssl-cert-snakeoil.pem -delete
rm -f root/etc/ssl/private/ssl-cert-snakeoil.key root/etc/ssl/certs/ssl-cert-snakeoil.pem
systemctl --root="$PWD/root" disable smartmontools.service
