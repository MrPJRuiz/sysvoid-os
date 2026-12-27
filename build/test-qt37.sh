#!/bin/bash
set -euo pipefail
ulimit -c 0
test -f root/opt/sysvoid-qt/lib/libQt6Core.so.6
chroot root /bin/bash -eu <<'EOF'
unset LD_LIBRARY_PATH QT_PLUGIN_PATH QML_IMPORT_PATH
export LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen
test "$(qtpaths6 --qt-version)" = 6.12.1
for exe in /usr/bin/{kscreen-doctor,kded6,kwin_wayland,plasmashell,systemsettings,calamares,haruna} /usr/lib/kf6/kauth/libexec/fontinst /opt/sysvoid-qt/bin/sysvoid-*;do
    libs=$(ldd -r "$exe")
    grep -q 'libQt6Core.so.6 => /opt/sysvoid-qt/' <<<"$libs"
    if grep -E 'not found|undefined symbol' <<<"$libs";then exit 1;fi
done
kscreen-doctor --help >/dev/null
# Without system D-Bus the KAuth service declines to run. Reject signal exits.
code=0
timeout 3 /usr/lib/kf6/kauth/libexec/fontinst --version || code=$?
case "$code" in 0|255) ;; *) exit "$code";; esac
kwin_wayland --version
kded6 --version
plasmashell --version
systemsettings --version
sysvoid-settings --test-pages
EOF
