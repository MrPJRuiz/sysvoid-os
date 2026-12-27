#!/bin/bash
set -euo pipefail
cd /build
lib=/build/root/usr/lib/x86_64-linux-gnu
work=$(mktemp -d root/tmp/sysvoid-qa.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
gcc -O2 /work/tests/ports27.c -o "$work/check" -L"$lib" -Wl,-rpath-link,"$lib:$lib/lapack:$lib/blas" -l:libtiff.so.6 -l:libCoinMP.so.0
unshare -n chroot root /bin/bash -eu -s "/tmp/${work##*/}" <<'TEST'
cd "$1"
./check
lib=/usr/lib/x86_64-linux-gnu
check() {
    local dependencies
    dependencies=$(ldd "$1")
    if grep -F 'not found' <<<"$dependencies"; then exit 1; fi
    grep -F "$2 => /" <<<"$dependencies"
}
check /usr/bin/gwenview libcfitsio.so.11
check "$lib/libvte-2.91.so.0" libsimdutf.so.40
check /usr/bin/calamares libkpmcore.so.14
check "$lib/libtiff.so.6" libsysvoid-jbig.so.1
check "$lib/libmalcontent-0.so.0" libaccountsservice.so.1
check "$lib/libCoinMP.so.0" libCoinUtils.so.3
for old in libcfitsio.so.10 libkpmcore.so.13 libsimdutf.so.39; do test ! -e "$lib/$old";done
for path in "$lib"/calamares/modules/*/*.so; do
    deps=$(ldd "$path")
    if grep -F 'not found' <<<"$deps";then echo "$path" >&2;exit 1;fi
done
test "$(dpkg-deb -f /opt/sysvoid/steam/libgtk-4-1_*.deb Version)" = "$(dpkg-query -W -f='${Version}' gtk-update-icon-cache)"
apt-get check
test -z "$(dpkg --audit)"
TEST
LC_ALL=C python3 /work/build/check-abis27.py
