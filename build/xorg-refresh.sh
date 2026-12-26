#!/bin/bash
set -euo pipefail
test -f /.dockerenv
export DEBIAN_FRONTEND=noninteractive
cd /build/up25
mkdir xorg
cd xorg
cp /work/build/xorg.list list
cut -d' ' -f4 list | sort -u | xargs -P4 -n1 bash -ec 'curl --retry 3 -fLsSO "https://www.x.org/releases/individual/lib/$0"'
sha256sum -c /work/build/xorg.sha256
apt-get install -y --no-install-recommends libxt-dev libxrender-dev libxext-dev libxrandr-dev libfontconfig-dev libfreetype-dev libxfixes-dev libx11-dev xutils-dev libxkbfile-dev libice-dev
cd ../i386
apt-get download libxext-dev:i386 libxfixes-dev:i386 libx11-dev:i386 zlib1g-dev:i386
for f in libxext-dev* libxfixes-dev* libx11-dev* zlib1g-dev*;do dpkg-deb -x "$f" .;done
cd ../xorg
for f in *.tar.xz;do tar xf "$f";done
awk '{print $2,$4}' list|sort -u|xargs -n2 -P5 bash -ec '
  d=${1%.tar.xz}
  mkdir "$d/$0"
  cd "$d/$0"
  if [[ $0 == i386 ]];then
    lib=/build/up25/i386/usr/lib/i386-linux-gnu
    export CC="gcc -m32" PKG_CONFIG_PATH="$lib/pkgconfig" LDFLAGS="-L$lib -Wl,-rpath-link,$lib" CPPFLAGS="-I/build/up25/i386/usr/include"
  fi
  if [ -f ../configure ];then
  (../configure --prefix=/usr --disable-static && make -j3 && make install-strip DESTDIR="$PWD/out") >build.log 2>&1 || { tail -6 build.log;echo failed "$d $0";exit 1; }
  else
    meson setup --buildtype=release --prefix=/usr --libdir=lib . ..
    meson install --strip --destdir="$PWD/out"
  fi
'
python3 /work/build/xorg-packages.py
cd /build
for group in steam compat32;do (cd root/opt/sysvoid/$group && sha256sum *.deb >SHA256SUMS);done
chroot root bash -ec 'apt-get install -y --no-remove --no-install-recommends /tmp/update-xorg/*.deb'
chroot root apt-get check
chroot root update-initramfs -u -k 7.4-amd64
