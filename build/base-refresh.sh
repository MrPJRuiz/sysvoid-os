#!/bin/bash
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
test -f /.dockerenv
echo 'deb-src http://deb.debian.org/debian sid main' >/etc/apt/sources.list.d/ksrc.list
apt-get update
cd /build/up25
mkdir base
cd base
apt-get build-dep -y --no-install-recommends --no-remove gzip sed file iproute2 coreutils zlib
apt-get install -y --no-install-recommends fakeroot
apt-get source --download-only gzip sed file iproute2 coreutils zlib
for url in https://ftp.gnu.org/gnu/gzip/gzip-1.15.tar.xz https://ftp.gnu.org/gnu/sed/sed-4.10.tar.xz https://ftp.gnu.org/gnu/coreutils/coreutils-9.13.tar.xz https://zlib.net/zlib-1.4.tar.gz https://astron.com/pub/file/file-5.48.tar.gz https://cdn.kernel.org/pub/linux/utils/net/iproute2/iproute2-7.4.0.tar.xz; do
    curl --retry 3 -fsSLO "$url"
done
sha256sum -c /work/build/base.sha256
mkdir packages
while read -r hash file; do
    [[ $file == *_* ]] || tar xf "$file" -C packages
done </work/build/base.sha256
for d in packages/{sed,iproute2,gzip,coreutils,file}-*; do
    (
        cd "$d"
        name=$(basename "$d")
        name=${name%-*}
        version=${d##*-}
        tar xf ../../${name}_*.debian.tar.xz
        case $name in
            gzip) echo gzip_reproducible_build.diff >debian/patches/series ;;
            coreutils) sed -i '/^env-printenv/d' debian/patches/series ;;
            sed) printf '\noverride_dh_autoreconf:\n' >>debian/rules ;;
            file)
                sed -i '/^cherry-pick/d' debian/patches/series
                sed -i 's|/acorn |/a2ml |;s|/adi |/acorn |;s|/adventure |/adi |' debian/patches/local/extra-magic.patch
                version=1:$version ;;
        esac
        sed -i "1s/([^)]*)/(${version}-0sysvoid1)/" debian/changelog
        export DEB_BUILD_OPTIONS='parallel=5 nocheck' FORCE_UNSAFE_CONFIGURE=1
        dpkg-buildpackage -us -uc -b
    )
done
for bits in 64 32; do
    mkdir z$bits
    (cd z$bits; CFLAGS="-O2 -fPIC -m$bits" LDFLAGS="-m$bits" ../packages/zlib-1.4/configure --prefix=/usr
    make -j4
    make check)
done
python3 /work/build/zlib-packages.py
cd /build
(cd root/opt/sysvoid/compat32 && sha256sum *.deb >SHA256SUMS)
cp up25/base/packages/{coreutils,file,gzip,iproute2,libmagic-mgc,libmagic1t64,sed}_*.deb root/tmp/
chroot root bash -ec 'apt-get install -y --no-remove --no-install-recommends /tmp/{coreutils,file,gzip,iproute2,libmagic-mgc,libmagic1t64,sed}_*.deb /tmp/zlib1g.deb'
chroot root apt-get check
