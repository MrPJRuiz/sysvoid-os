#!/bin/bash
# JBIG-KIT 2.2 extends jbg_dec_state. Never provide libjbig.so.0 with the new layout.
set -euo pipefail
cd /build
export DEBIAN_FRONTEND=noninteractive
apt-get -y --no-remove --no-install-recommends build-dep tiff
mkdir image27
cd image27
curl -fsSL --retry 3 https://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.2.tar.gz -o jbig.tar.gz
apt-get source --download-only tiff
sha256sum -c - <<'PINS'
3302109c93b7befbffa3cfe8bceb4355f19dea0ee7dcb5f33710b1648bf6645c  jbig.tar.gz
26ce045ca8ffdb562ff2978834f79f067a552e95276deba1dc686aaffd580ad3  tiff_4.7.2-1.dsc
PINS
tar xf jbig.tar.gz
dpkg-source -x tiff_4.7.2-1.dsc tiff
pkg=libsysvoid-jbig1
lib=tree/usr/lib/x86_64-linux-gnu
mkdir -p tree/DEBIAN "$lib"
src=$PWD/jbigkit-2.2/libjbig
make -C "$src" -j3
make -C "$src" test
echo 'SYSVOID_JBIG_2.2 { global: jbg_*; local: *; };' >exports
gcc -shared -O2 -fPIC -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wl,-z,relro,-z,now,--version-script=exports,-soname,libsysvoid-jbig.so.1 \
    "$src"/{jbig,jbig_ar}.c -o "$lib/libsysvoid-jbig.so.1"
install -Dm644 jbigkit-2.2/COPYING "tree/usr/share/doc/$pkg/copyright"
install -Dm644 jbigkit-2.2/ANNOUNCE "tree/usr/share/doc/$pkg/ANNOUNCE"
cat >tree/DEBIAN/control <<'CONTROL'
Package: libsysvoid-jbig1
Source: jbigkit
Version: 2.2-0sysvoid1
Architecture: amd64
Maintainer: sysVoid OS <packages@localhost>
Depends: libc6 (>= 2.34)
Description: Private JBIG-KIT decoder ABI for sysVoid TIFF
CONTROL
echo 'libsysvoid-jbig 1 libsysvoid-jbig1 (>= 2.2-0sysvoid1)' >tree/DEBIAN/shlibs
echo 'activate-noawait ldconfig' >tree/DEBIAN/triggers
(cd tree && find usr -type f -print0 | sort -z | xargs -0 md5sum >DEBIAN/md5sums)
dpkg-deb --root-owner-group -b tree .
dpkg -i libsysvoid-jbig1_*.deb
ln -s /usr/lib/x86_64-linux-gnu/libsysvoid-jbig.so.1 "$src/libjbig.so"
cd tiff
sed -i '1s/4.7.2-1/4.7.2-1+sysvoid1/' debian/changelog
export DEB_CPPFLAGS_MAINT_PREPEND="-I$src"
export DEB_LDFLAGS_MAINT_PREPEND="-L$src"
DEB_BUILD_OPTIONS=parallel=4 dpkg-buildpackage -us -uc -B
dpkg-deb -f ../libtiff6_*.deb Depends | grep -F libsysvoid-jbig1
