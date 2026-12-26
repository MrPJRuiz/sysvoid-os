#!/bin/bash
set -euo pipefail
cd /build
export DEBIAN_FRONTEND=noninteractive
version=1:10.6p2-2
chroot root apt-get install --no-install-recommends -y openssh-client="$version" openssh-server="$version" openssh-sftp-server="$version"
# Only the opt-in sysVoid unit should listen. Never clone a host identity.
systemctl --root=/build/root disable ssh.service ssh.socket
systemctl --root=/build/root mask ssh.service ssh.socket
rm -f root/etc/ssh/ssh_host_*_key root/etc/ssh/ssh_host_*_key.pub
