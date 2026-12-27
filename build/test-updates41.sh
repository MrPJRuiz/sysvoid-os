#!/bin/bash
set -euo pipefail
test -f /.dockerenv
cd /build
unshare -n python3 /work/build/test-pool39.py /work/build/beta41.sha256 "$@"
unshare -n chroot root bash -euo pipefail <<'TEST'
export LC_ALL=C LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu/plasma-discover
test -z "$(dpkg --audit)"
apt-get check
cd /usr/lib/x86_64-linux-gnu
while read -r file required;do
    deps=$(ldd -r "./$file")
    grep -Fq "$required => /" <<<"$deps" || { echo "$file missing $required"; exit 1; }
    if grep -E 'undefined symbol|not found' <<<"$deps";then exit 1;fi
    echo "$file loaded $required"
done <<'LINKS'
liborcus-0.22.so.0 libarrow.so.2700
liborcus-0.22.so.0 libparquet.so.2700
libarrow.so.2700 libsimdjson.so.40
libavcodec.so.63 libcodec2.so.1.3
libmpv.so.2 libdisplay-info.so.4
vlc/plugins/access/libnfs_plugin.so libnfs.so.18
spa-0.2/aec/libspa-aec-webrtc.so libwebrtc-audio-processing-2.so.1
libKF6CalendarCore.so.6 libical.so.4.0
libKPim6Itinerary.so.6.9 libpoppler.so.167
libKPim6Itinerary.so.6.9 libphonenumber.so.9
libebook-contacts-1.2.so.5 libphonenumber.so.9
libphonenumber.so.9 libicuuc.so.79
libphonenumber.so.9 libboost_thread.so.1.93.0
libpskc.so.0 libxmlsec1.so.10313
librist.so.4 libnettle.so.9
librist.so.4 libhogweed.so.7
qt6/plugins/okular_generators/okularGenerator_md.so libmarkdown.so.3
libkmailmarkdown.so.6 libmarkdown.so.3
qt6/plugins/discover/packagekit-backend.so libmarkdown.so.3
LINKS
pdfinfo -v
TEST
unshare -n chroot root bash -euo pipefail <<'TEST'
export SAL_USE_VCLPLUGIN=svp LC_ALL=C.UTF-8
export HOME=$(mktemp -d)
trap 'rm -rf -- "$HOME"' EXIT
cd "$HOME"
echo 'sysVoid compatibility 41' >hello.txt
timeout 60 libreoffice -env:UserInstallation=file://$HOME/office --headless --convert-to pdf hello.txt
pdfinfo hello.pdf | grep Pages
pdftotext hello.pdf - | grep -F 'sysVoid compatibility 41'
TEST
