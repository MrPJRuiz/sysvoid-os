#!/bin/bash
set -euo pipefail
cd /build/u26
n=$1
mkdir -p "$n/i386"
cd "$n/i386"
tar xf ../upstream --strip-components=1
export CC='gcc -m32' CFLAGS='-O2 -fPIC -fstack-protector-strong -D_FORTIFY_SOURCE=2' LDFLAGS='-m32 -Wl,-z,relro,-z,now'
case "$n" in
  libunistring) options=() ;;
  pcre2) options=(--enable-jit --enable-unicode --enable-pcre2-16 --enable-pcre2-32) ;;
esac
./configure --prefix=/usr --libdir=/usr/lib/i386-linux-gnu --disable-static "${options[@]}"
make -j4
make check -j4
make install-strip DESTDIR="$PWD/installed"
touch ../ready32
