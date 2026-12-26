#!/bin/bash
# No network devices in this mount tree's test process.
set -euo pipefail
cd /build
test ! -e root/usr/bin/firefox-esr
test -x root/usr/bin/chromium
test -s root/usr/share/applications/chromium.desktop
grep -Fxq 'BrowserApplication=chromium.desktop' root/etc/skel/.config/kdeglobals
cmp /work/docs/nvidia-bundle.sha256 root/opt/sysvoid/nvidia/SHA256SUMS
unshare -n chroot root /bin/bash -ec '
    cd /opt/sysvoid/nvidia
    sha256sum --quiet -c SHA256SUMS
    test -f nvidia-open_620.70.10-1_amd64.deb
    test -d /lib/modules/7.4-amd64/build
    apt-get -s --no-remove --no-install-recommends -o Dir::Etc::sourcelist=/dev/null -o Dir::Etc::sourceparts=- install /opt/sysvoid/nvidia/*.deb
'
