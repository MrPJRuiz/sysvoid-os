set -ex
export DEBIAN_FRONTEND=noninteractive
debootstrap --variant=minbase --include=ca-certificates,dbus,systemd-sysv,udev sid root http://deb.debian.org/debian
cp /etc/apt/sources.list.d/exp.list root/etc/apt/sources.list.d/
echo '#!/bin/sh
exit 101' >root/usr/sbin/policy-rc.d
chmod +x root/usr/sbin/policy-rc.d
mount -t proc proc root/proc
mount --rbind /dev root/dev
mount --make-rslave root/dev
mount -t sysfs sys root/sys
chroot root apt-get update
sed -i 's/ main$/ main contrib non-free non-free-firmware/' root/etc/apt/sources.list root/etc/apt/sources.list.d/exp.list
chroot root apt-get update
