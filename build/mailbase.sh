set -ex
export DEBIAN_FRONTEND=noninteractive
debootstrap --variant=minbase trixie mailroot http://deb.debian.org/debian
cp root/usr/sbin/policy-rc.d mailroot/usr/sbin/
cp -r upstream/packages/wildos-mail mailroot/tmp/
mount -t proc proc mailroot/proc
mount --rbind /dev mailroot/dev
mount --make-rslave mailroot/dev
chroot mailroot apt-get -y --no-install-recommends build-dep /tmp/wildos-mail
chroot mailroot apt-get install -y --no-install-recommends build-essential
chroot mailroot cmake -S /tmp/wildos-mail -B /tmp/obj -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DBUILD_TESTING=OFF
chroot mailroot cmake --build /tmp/obj -j12
DESTDIR=/tmp/dist chroot mailroot cmake --install /tmp/obj --strip
set -ex
export DEBIAN_FRONTEND=noninteractive
cd mailroot/tmp
chroot /build/mailroot bash -c 'cd /tmp; apt-get download evolution-data-server'
dpkg-deb -x evolution-data-server_*.deb providers
ls providers/usr/lib/evolution-data-server/camel-providers
