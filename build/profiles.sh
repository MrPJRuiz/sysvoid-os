#!/bin/bash
set -eu
cd "${1:-/build/root}"
avatars=/usr/share/plasma/avatars
mkdir -p ".$avatars" usr/share/sysvoid-os/profiles
cp /work/artwork/profiles/*.svg usr/share/sysvoid-os/profiles/
for source in usr/share/sysvoid-os/profiles/*.svg;do
    name=$(basename "$source" .svg)
    chroot . env LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen ksvgtopng 512 512 "/$source" "$avatars/sysVoid-$name.png"
    convert ".$avatars/sysVoid-$name.png" \( -size 512x512 xc:none -fill white -draw "circle 256,256 256,0" \) -alpha set -compose DstIn -composite ".$avatars/sysVoid-$name.png"
    test -s ".$avatars/sysVoid-$name.png"
done
# Small local thumbnails keep Settings from decoding four 4K wallpapers on every visit.
mkdir -p usr/share/sysvoid-os/previews
for scene in day dawn night sunset; do
    convert "usr/share/sysvoid-os/$scene.png" -thumbnail 456x256 "usr/share/sysvoid-os/previews/$scene.png"
done
