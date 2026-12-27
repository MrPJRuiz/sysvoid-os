#!/bin/bash
# Rasterize the approved lake scenes once at build time. Keep a common 16:9
# canvas so Plasma can use the same file on mixed-resolution displays.
set -euo pipefail
cd /build/root
assets=usr/share/sysvoid-os
for scene in dawn day sunset night; do
    convert "/work/artwork/$scene.png" -filter Lanczos -resize '3840x2160^' \
        -gravity center -extent 3840x2160 -strip -depth 8 -define png:compression-level=3 \
        "PNG24:$assets/$scene.png"
done
cp "$assets/night.png" "$assets/selector.png"
