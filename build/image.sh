#!/bin/bash
set -eu
cd /build
mkdir -p iso/{boot/grub,live} /work/out
cp root/boot/vmlinuz-7.4-amd64 iso/live/vmlinuz
cp root/boot/initrd.img-7.4-amd64 iso/live/initrd
cp -r root/boot/grub/themes/sysvoid-os/. iso/boot/grub/
cat >iso/boot/grub/grub.cfg <<'END'
insmod gfxterm
insmod gfxmenu
insmod png
set gfxmode=3840x2160,2560x1440,1920x1080,1280x720,auto
terminal_output gfxterm
set theme=/boot/grub/theme.txt
export theme
set timeout=10
set default=0
set gfxpayload=keep
set menu_color_normal=black/light-gray
set menu_color_highlight=white/blue
menuentry "Try sysVoid OS   /   Beta 34" --class sysvoid {
 linux /live/vmlinuz boot=live quiet splash
 initrd /live/initrd
}
menuentry "Install sysVoid OS   /   Choose disk space" {
 linux /live/vmlinuz boot=live sysvoid.install quiet splash
 initrd /live/initrd
}
menuentry "Diagnostics" {
 linux /live/vmlinuz boot=live console=ttyS0,115200 console=tty0
 initrd /live/initrd
}
menuentry "Restart" { reboot }
END
grub-script-check iso/boot/grub/grub.cfg
: >root/etc/machine-id
: >root/etc/resolv.conf
rm -f root/usr/sbin/policy-rc.d root/var/lib/dbus/machine-id root/var/lib/systemd/random-seed
ln -s /etc/machine-id root/var/lib/dbus/machine-id
chroot root dpkg-query -W >iso/live/packages.txt
cp iso/live/packages.txt /work/out/
mksquashfs root iso/live/filesystem.squashfs -noappend -no-progress -comp zstd -Xcompression-level 4 -b 256K -one-file-system -wildcards -e 'core.[0-9]*' 'dev/*' 'proc/*' 'sys/*' 'run/*' 'tmp/*' 'var/cache/apt/*' 'var/lib/apt/lists/partial/*' 'var/log/*'
bash /work/build/media.sh
ls -lh preview.iso
