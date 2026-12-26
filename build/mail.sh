#!/bin/bash
set -eu
cd /build
rsync -a --exclude=systemd/ mailroot/tmp/dist/usr/ root/usr/
lib=usr/lib/x86_64-linux-gnu
dest=usr/lib/sysvoid-mail
mkdir -p root/$dest
cp -a mailroot/$lib/lib{camel-,ebook-,edata*,ecal-,ebackend-,litehtml,gumbo,gpgme,icuuc,icui18n,icudata,xml2}*.so.* root/$dest/
cp -a mailroot/tmp/providers/usr/lib/evolution-data-server/camel-providers root/$dest/
for name in wildos-mail wildos-calendar; do
  mv root/usr/bin/$name root/$dest/
  echo "#!/bin/sh
export EDS_CAMEL_PROVIDER_DIR=/$dest/camel-providers
exec /lib64/ld-linux-x86-64.so.2 --library-path /$dest /$dest/$name \"\$@\"" >root/usr/bin/$name
  chmod +x root/usr/bin/$name
  chroot root /lib64/ld-linux-x86-64.so.2 --library-path /$dest --list /$dest/$name >/dev/null
done
