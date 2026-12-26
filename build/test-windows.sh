#!/bin/bash
# Make a synthetic Windows-like GPT on an ordinary file only.
set -euo pipefail
test -d /build
cd /build
test -f test-loader.efi
mkdir test-layout
cd test-layout
truncate -s 48G disk.raw
sgdisk -n 1:2048:+128M -t 1:ef00 -c 1:EFI -n 2:0:+16M -t 2:0c01 -c 2:MSR \
  -n 3:0:+512M -t 3:0700 -c 3:Windows -n 4:98566144:+512M -t 4:2700 -c 4:Recovery disk.raw
truncate -s 128M esp
mkfs.fat -F32 esp
mmd -i esp ::EFI ::EFI/Microsoft ::EFI/Microsoft/Boot
mcopy -i esp ../test-loader.efi ::EFI/Microsoft/Boot/bootmgfw.efi
echo 'Test boot configuration placeholder' >sentinel
mcopy -i esp sentinel ::EFI/Microsoft/Boot/BCD
dd if=esp of=disk.raw bs=1M seek=1 conv=notrunc status=none
truncate -s 512M data
mkntfs -F -Q -L Windows data
ntfscp data sentinel /keep.txt
dd if=data of=disk.raw bs=1M seek=145 conv=sparse,notrunc status=none
dd if=sentinel of=disk.raw bs=1M seek=129 conv=notrunc status=none
dd if=sentinel of=disk.raw bs=1M seek=48128 conv=notrunc status=none
sfdisk --json disk.raw >before.json
sgdisk -v disk.raw
sha256sum esp data sentinel >references.sha256
