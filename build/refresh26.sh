#!/bin/bash
# Build from upstream archives using Debian's packaging and native tests.
set -euo pipefail
test -f /.dockerenv
cd /build
mkdir -p u26
cd u26
export DEBIAN_FRONTEND=noninteractive
echo 'deb-src http://deb.debian.org/debian experimental main' >/etc/apt/sources.list.d/expsrc.list
apt-get update
mkdir deb
while read -r n v digest metadata url;do
    echo "$n $v" >>selected
    mkdir "$n"
    curl -fsSL --retry 3 "$url" -o "$n/upstream"
    echo "$digest  $n/upstream" | sha256sum -c -
    if [[ $n != pci.ids ]];then echo "$n" >>names;fi
done < /work/build/refresh26.sources
cp selected list
(cd deb; sed 's|^dash$|dash/experimental|' ../names | xargs apt-get source --download-only)
while read -r n v digest metadata url;do
    [[ $n != pci.ids ]] || continue
    echo "$metadata  $(echo deb/"$n"_*.dsc)" | sha256sum -c -
done </work/build/refresh26.sources
# OpenMPT conflicts with autoconf-archive. Build it last in the disposable builder.
grep -vx libopenmpt names | xargs apt-get build-dep -y --no-install-recommends
apt-get install -y --no-install-recommends nasm gi-docgen libtool-bin gcc-multilib libflac-dev libmpg123-dev libsndfile1-dev libvorbis-dev portaudio19-dev
grep -vx libopenmpt names | xargs -n1 -P4 bash /work/build/rebuild26.sh
if grep -qx libopenmpt names;then
    apt-get build-dep -y --no-install-recommends libopenmpt
    bash /work/build/rebuild26.sh libopenmpt
    apt-get install -y --no-install-recommends autoconf-archive
fi
for n in libunistring pcre2; do
    if grep -qx "$n" names;then bash /work/build/paired26.sh "$n";fi
done
bash /work/build/pci26.sh
python3 /work/build/check-refresh.py --apply
cd /build
(cd root/opt/sysvoid/steam && sha256sum *.deb >SHA256SUMS)
chroot root bash -ec 'apt-get -y --no-install-recommends --no-remove install /tmp/refresh26/*.deb'
chroot root apt-get check
chroot root update-initramfs -u -k 7.4-amd64
