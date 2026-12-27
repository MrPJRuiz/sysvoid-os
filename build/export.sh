#!/bin/bash
set -euo pipefail
cd /build
name=sysvoid-os-0.5.0-beta.27-realistic-amd64.iso
mkdir -p /work/out
digest=$(sha256sum preview.iso | cut -d' ' -f1)
# Resume interrupted transfers across the builder/host filesystem boundary.
rsync --append-verify --bwlimit=128000 preview.iso "/work/out/$name.partial"
cd /work/out
printf '%s  %s\n' "$digest" "$name.partial" | sha256sum -c -
mv -f "$name.partial" "$name"
printf '%s  %s\n' "$digest" "$name" >"$name.sha256"
