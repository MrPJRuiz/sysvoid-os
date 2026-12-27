#!/bin/bash
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
cd /build
for n in coinutils coinor-osi clp coinor-cgl coinor-cbc coinmp; do
    bash /work/build/port27.sh "$n" >"$n.log" 2>&1
    mapfile -t libs < <(find "./$n" -maxdepth 1 -name "coinor-lib*_*.deb" ! -name "*-dbgsym_*" ! -name "*-doc_*")
    test "${#libs[@]}" -gt 0
    apt-get install -y --no-remove --no-install-recommends "${libs[@]}"
done
