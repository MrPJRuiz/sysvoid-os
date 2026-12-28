#!/bin/bash
# Check the installed selector without touching the builder's firmware.
set -euo pipefail
cd /build
cmp /work/build/11_sysvoid_windows root/etc/grub.d/11_sysvoid_windows
entry=$(sh root/etc/grub.d/11_sysvoid_windows)
grub-script-check <<<"$entry"
grep -Fq '/EFI/Microsoft/Boot/BCD' <<<"$entry"
grep -Fq 'set root="$2"' <<<"$entry"
grep -Fq 'chainloader /EFI/Microsoft/Boot/bootmgfw.efi' <<<"$entry"
chroot root efibootmgr --help 2>&1 | grep -F -- '--index number'
echo 'PASS direct Windows selector and firmware insertion support'
