#!/bin/bash
set -eu
cd /build
mkdir -p iso/{boot/grub,live} /work/out
cp root/boot/vmlinuz-7.4-amd64 iso/live/vmlinuz
cp root/boot/initrd.img-7.4-amd64 iso/live/initrd
cp /work/artwork/selector.png iso/boot/grub/
cp /work/build/boot.theme iso/boot/grub/theme.txt
for size in 19 32; do
  grub-mkfont -s "$size" -o "iso/boot/grub/font$size.pf2" root/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf
done
cat >iso/boot/grub/grub.cfg <<'END'
insmod all_video
insmod gfxterm
insmod gfxmenu
insmod png
set gfxmode=1280x720,auto
loadfont /boot/grub/font19.pf2
loadfont /boot/grub/font32.pf2
terminal_output gfxterm
set theme=/boot/grub/theme.txt
export theme
set timeout=3
set default=0
set menu_color_normal=black/light-gray
set menu_color_highlight=white/blue
menuentry "Try sysVoid OS   /   Beta 1" {
 linux /live/vmlinuz boot=live quiet
 initrd /live/initrd
}
menuentry "Install sysVoid OS   /   QEMU only" {
 linux /live/vmlinuz boot=live sysvoid.install quiet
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
cp upstream/LICENSE root/usr/share/sysvoid-os/WildOS-LICENSE
chroot root dpkg-query -W >iso/live/packages.txt
cp iso/live/packages.txt /work/out/
mksquashfs root iso/live/filesystem.squashfs -noappend -no-progress -comp zstd -Xcompression-level 4 -b 256K -one-file-system -wildcards -e 'dev/*' 'proc/*' 'sys/*' 'run/*' 'tmp/*' 'var/cache/apt/*' 'var/lib/apt/lists/*' 'var/log/*'
grub-mkrescue -o preview.iso iso -- -volid SYSVOID_OS
ls -lh preview.iso
