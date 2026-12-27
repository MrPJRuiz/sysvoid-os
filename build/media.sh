#!/bin/bash
# Build a UEFI optical image and a USB-readable GPT with the same EFI partition.
set -euo pipefail
cd /build
for file in root/usr/lib/shim/{shimx64,mmx64}.efi.signed root/usr/lib/grub/x86_64-efi-signed/gcdx64.efi.signed iso/live/vmlinuz; do
  sbverify --list "$file" |grep -q 'signature 1'
done
truncate -s 32M efi.img
mkfs.fat -n SYSVOID_EFI efi.img
mmd -i efi.img ::EFI ::EFI/BOOT
mcopy -i efi.img root/usr/lib/shim/shimx64.efi.signed ::EFI/BOOT/BOOTX64.EFI
mcopy -i efi.img root/usr/lib/shim/mmx64.efi.signed ::EFI/BOOT/mmx64.efi
mcopy -i efi.img root/usr/lib/grub/x86_64-efi-signed/gcdx64.efi.signed ::EFI/BOOT/grubx64.efi
mmd -i efi.img ::boot ::boot/grub
echo "search --no-floppy --file --set=root /.disk/sysvoid-beta32
configfile /boot/grub/grub.cfg" >usb.cfg
mcopy -i efi.img usb.cfg ::boot/grub/grub.cfg
mkdir -p iso/.disk
touch iso/.disk/sysvoid-beta32
echo "sysVoid OS Beta 32" >iso/.disk/info
xorriso -as mkisofs -partition_offset 16 -iso-level 3 -r -J -V SYSVOID_OS -o preview.iso \
 -append_partition 2 0xef efi.img -appended_part_as_gpt \
 -e '--interval:appended_partition_2:all::' -no-emul-boot iso
xorriso -indev preview.iso -report_el_torito plain -report_system_area plain
