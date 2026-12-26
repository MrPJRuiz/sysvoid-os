#!/bin/bash
# Disposable sparse files only, inside a fresh dedicated QA container.
set -euo pipefail
test -f /.dockerenv
cd /build
test -f test-loader.efi
mkdir shrinktest
cd shrinktest
truncate -s 114G disk.raw
sgdisk -n 1:2048:+128M -t 1:ef00 -c 1:EFI -n 2:0:+16M -t 2:0c01 -c 2:MSR \
  -n 3:0:+112G -t 3:0700 -c 3:Windows -n 4:0:+512M -t 4:2700 -c 4:Recovery disk.raw
truncate -s 128M esp
mkfs.fat -F32 esp
mmd -i esp ::EFI ::EFI/Microsoft ::EFI/Microsoft/Boot
mcopy -i esp ../test-loader.efi ::EFI/Microsoft/Boot/bootmgfw.efi
echo test >bcd
mcopy -i esp bcd ::EFI/Microsoft/Boot/BCD
dd if=esp of=disk.raw bs=1M seek=1 conv=notrunc status=none
dd if=bcd of=disk.raw bs=1M seek=129 conv=notrunc status=none
dd if=bcd of=disk.raw bs=1M seek=114833 conv=notrunc status=none
truncate -s 112G data
mkntfs -FQ -p 296960 -L Windows data
mkdir mnt
ntfs-3g data mnt
trap 'mountpoint -q mnt && umount mnt || true' EXIT
mountpoint -q mnt
mkdir -p mnt/Windows/System32/config
echo fixture >mnt/Windows/System32/config/SYSTEM
echo fixture >mnt/Windows/System32/winload.efi
dd if=/dev/urandom of=mnt/sentinel bs=1M count=8 status=none
umount mnt
ntfscat data /sentinel >sample
ntfscp data sample /far
ntfscp data sample /tailfile
ntfscp data bcd /filler
ntfsfallocate -l 90000000000 data /filler
truncate -s 256M payload
dd if=sample of=payload bs=1M seek=248 conv=notrunc status=none
ntfscp data payload /high
ntfs-3g data mnt
mountpoint -q mnt
rm mnt/filler
umount mnt
ntfscluster -F /high data
ntfsresize -Pn -s 77309411328 data | tee rehearsal.log
grep -Eq 'Needed relocations *: [1-9]' rehearsal.log
# Copy allocated extents into the third partition of the synthetic disk.
python3 - <<'PY'
import errno, os
with open("data","rb") as src, open("disk.raw","r+b") as disk:
    pos = 0
    while pos < os.fstat(src.fileno()).st_size:
        try:
            pos = src.seek(pos, os.SEEK_DATA)
        except OSError as e:
            if e.errno == errno.ENXIO:
                break
            raise
        end = src.seek(pos, os.SEEK_HOLE)
        src.seek(pos)
        disk.seek(pos + 145*1024**2)
        while pos < end:
            chunk = src.read(min(end-pos,1048576))
            assert chunk
            disk.write(chunk)
            pos += len(chunk)
PY
sgdisk -v disk.raw
