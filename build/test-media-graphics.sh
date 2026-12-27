#!/bin/bash
# Inspect the image that will be copied to the USB, not just the staging tree.
set -euo pipefail
cd /build
lba=$(xorriso -indev preview.iso -find /live/filesystem.squashfs -exec report_lba -- 2>/dev/null |
    awk -F, '/File data lba:/ { if (!first) first=$2+0; else if ($2+0 != expected) exit 1; expected=$2+$3 } END {print first}')
[[ $lba =~ ^[1-9][0-9]*$ ]]
offset=$((lba * 2048))
for path in usr/bin/sysvoid-{welcome,settings,remote,setup,os,saver} etc/skel/.config/kscreenlockerrc usr/share/plasma/wallpapers/com.sysvoid.northernwatch/contents/ui/{main.qml,NorthernWatch.qml,aurora.frag.qsb} usr/share/plasma/avatars/sysVoid-{Luna,Summit,Scout,Grove,Tide,Nova,Orbit,Ember}.png usr/local/sbin/sysvoid-enroll usr/libexec/sysvoid-{install-games,prepare-steam,prepare-proton} etc/dkms/framework.conf.d/sysvoid-signing.conf usr/sbin/dkms usr/bin/mokutil usr/sbin/sysvoid-provision usr/lib/x86_64-linux-gnu/libvulkan.so.1.4.372 \
            usr/share/sysvoid-os/{dawn,day,sunset,night}.png usr/share/sddm/themes/sysvoid/Main.qml usr/share/plymouth/themes/sysvoid/{lake.png,wolf.png,sysvoid.script} boot/grub/themes/sysvoid-os/{selector.png,theme.txt,wolf.png,icons/sysvoid.png,icons/windows.png} \
            opt/sysvoid/{nvidia,nv32,compat32,steam,mesa}/SHA256SUMS; do
    member=$(realpath --relative-to=root "root/$path")
    [[ "$member" != ../* ]]
    unsquashfs -offset "$offset" -cat preview.iso "$member" | cmp - "root/$path"
done
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
unsquashfs -offset "$offset" -d "$tmp/image" -no-progress preview.iso \
    opt/sysvoid var/lib/dpkg/status
cmp "$tmp/image/var/lib/dpkg/status" root/var/lib/dpkg/status
for group in nvidia nv32 compat32 steam mesa; do
    (cd "$tmp/image/opt/sysvoid/$group" && sha256sum --strict --quiet -c SHA256SUMS)
done
echo "Verified offline graphics packages in preview.iso"
