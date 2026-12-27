#!/bin/bash
set -euo pipefail
test -f /.dockerenv
cd /build
unshare -n python3 /work/build/test-pool39.py /work/build/beta40.sha256 "$@"
unshare -n chroot root bash -euo pipefail <<'TEST'
export LC_ALL=C.UTF-8
for old in libcbor0.10 libgit2-1.9 libllhttp9.4 libopenexr-3-4-33 libxapian30 libcdio19t64 libdc1394-25; do
    if dpkg-query -W -f='${db:Status-Status}' "$old" 2>/dev/null|grep -qx installed;then exit 1;fi
done
test -z "$(dpkg --audit)"
apt-get check
files=$(lsinitramfs /boot/initrd.img-7.4-amd64)
for rule in 10-dm.rules 11-dm-lvm.rules 13-dm-disk.rules 95-dm-notify.rules;do grep -Fxq "usr/lib/udev/rules.d/$rule" <<<"$files";done
for p in python3.14 python3.15;do
    "$p" -B -c 'import chardet; assert chardet.__version__=="7.8.0"; print(chardet.detect(b"hello"))'
done
python3 -B -Werror -c 'import requests'
fc-match sans
sqv --version
test -r /etc/security/limits.conf
test -r /etc/security/pam_env.conf
runuser -u nobody -- id -u |grep -x 65534
for pair in libfido2.so.1:libcbor.so.0.15 libgit2.so.2.0:libllhttp.so.9.5 qt6/plugins/imageformats/kimg_exr.so:libOpenEXR-3_5.so.34 qt6/plugins/kf6/thumbcreator/exrthumbnail.so:libOpenEXR-3_5.so.34;do
    ldd /usr/lib/x86_64-linux-gnu/"${pair%:*}" |grep -F "${pair#*:} => /"
done
ldd /usr/bin/akonadi_indexing_agent |grep -F 'libxapian.so.45 => /'
cd /opt/sysvoid/compat32
sha256sum --strict --quiet -c SHA256SUMS
test "$(dpkg-query -W -f='${Version}' libz3-4)" = "$(dpkg-deb -f libz3-4_*_i386.deb Version)"
TEST
