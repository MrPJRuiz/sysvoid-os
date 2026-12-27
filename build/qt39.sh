#!/bin/bash
# Apply only runtime sources from the official 6.12 series patches.
set -euo pipefail
cd qtbase-everywhere-src-6.12.1
while read -r hash patch;do
    curl -fsSL --retry 3 --proto '=https' "https://download.qt.io/official_releases/qt/6.12/$patch" -o "../$patch"
    echo "$hash  ../$patch" | sha256sum -c -
    git apply --include='src/*' "../$patch"
done <<'PATCHES'
812f1e21def071abf5289fb6a117c055bafcbece00c1b7a16426d5a32cae1e40 CVE-2026-124650-qtbase-6.12.diff
a15984e72363a52334c0c15965e61dc7bc1c33e53a752b2365cdef247b62caf8 CVE-2026-134946-qtbase-6.12-0002.diff
PATCHES
