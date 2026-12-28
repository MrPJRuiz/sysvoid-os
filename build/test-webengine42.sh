#!/bin/bash
# Requires the builder's Qt WebEngine development package.
set -euo pipefail
test -f /.dockerenv
cd /build
test -f root/var/lib/dpkg/status
dir=$(mktemp -d root/tmp/webengine42.XXXXXXXX)
trap 'rm -rf -- "$dir"' EXIT
g++ -std=c++20 /work/build/test-webengine42.cpp -o "$dir/test" $(pkg-config --libs --cflags Qt6WebEngineCore)
chown -R 65534:65534 "$dir"
unshare -n timeout 45 chroot root setpriv --reuid=65534 --regid=65534 --clear-groups \
    env HOME="/${dir#root/}" LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
    QTWEBENGINE_CHROMIUM_FLAGS="--disable-gpu --disable-dev-shm-usage" "/${dir#root/}/test"
