#!/bin/bash
set -euo pipefail
cd /build
for helper in install-games prepare-steam prepare-proton; do
    cmp "/work/build/$helper" "root/usr/libexec/sysvoid-$helper"
done
cmp /work/build/enroll root/usr/local/sbin/sysvoid-enroll
test ! -e root/usr/local/bin/easyanticheat_eos
test ! -e root/var/lib/easyanticheat_eos/authorizedusers
# Only an authenticated desktop user's own UID may be authorized.
for uid in '' 0 65534 invalid 1234567890; do
    rc=0
    unshare -n chroot root env PKEXEC_UID="$uid" /usr/libexec/sysvoid-install-games gaming || rc=$?
    test "$rc" = 2
done
# Reject arguments that could replace the fixed DKMS certificate.
if unshare -n chroot root /usr/local/sbin/sysvoid-enroll /tmp/other; then exit 1; fi
test -x root/usr/bin/setpriv
test -x root/usr/bin/notify-send
test -x root/usr/bin/pkexec
test -f root/opt/sysvoid/steam/curl_*_amd64.deb
grep -Eq '^digest=[0-9a-f]{64}$' root/usr/libexec/sysvoid-install-games
echo "Verified first-login helpers and enrollment restrictions"
