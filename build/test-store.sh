#!/bin/bash
set -euo pipefail
cd /build
export LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen
home=$(chroot root mktemp -d)
export HOME="$home"
mkdir -p "root$home/.config"
cp root/etc/skel/.config/mimeapps.list "root$home/.config/"
offline() { unshare -n chroot root "$@"; }
test "$(offline xdg-mime query default application/vnd.debian.binary-package)" = org.kde.discover.desktop
test "$(offline xdg-mime query default application/vnd.appimage)" = sysvoid-appimage.desktop
test "$(offline xdg-mime query default application/vnd.flatpak.ref)" = org.kde.discover.desktop
offline desktop-file-validate /usr/share/applications/sysvoid-appimage.desktop
grep -Fxq 'Name=Software Store' root/usr/local/share/applications/org.kde.discover.desktop
test -x root/usr/local/libexec/DiscoverNotifier
test -x root/usr/libexec/sysvoid-notifier-start
grep -q "^Exec=/usr/libexec/sysvoid-notifier-start " root/etc/xdg/autostart/org.kde.discover.notifier.desktop
offline /usr/local/bin/plasma-discover --help | grep -F 'Find, install and update apps'
backends=$(offline dbus-run-session /usr/local/bin/plasma-discover --listbackends 2>&1)
grep -Fq 'packagekit-backend' <<<"$backends"
grep -Fq 'flatpak-backend' <<<"$backends"
grep -Fxq 'gpg-verify=true' root/var/lib/flatpak/repo/config
grep -Fxq 'gpg-verify-summary=true' root/var/lib/flatpak/repo/config
test -s root/var/lib/flatpak/repo/flathub.trustedkeys.gpg
offline flatpak search --columns=application firefox | grep -Fx 'org.mozilla.firefox'
offline appstreamcli search firefox | grep -Fx 'Package: firefox-esr'
test -s root/usr/lib/x86_64-linux-gnu/libfuse.so.2
test -s root/usr/lib/x86_64-linux-gnu/packagekit-backend/libpk_backend_apt.so
grep -Fq 'key="UseUnattendedUpdates"' root/usr/share/config.kcfg/discover-updates.kcfg
key=(--file PlasmaDiscoverUpdates --group Global --key UseUnattendedUpdates)
for value in true false; do
    offline kwriteconfig6 "${key[@]}" --notify --type bool "$value"
    test "$(offline kreadconfig6 "${key[@]}")" = "$value"
done
# Synthetic ELF header, no executable payload. Import must never execute it.
file="$home/Example App %u.AppImage"
printf '\177ELF\002\001\001\000AI\002\000\000\000\000\000\002\000\076\000%064d' 0 >"root$file"
offline sysvoid-appimage --test-import "$file"
if offline sysvoid-appimage --test-import /bin/true; then exit 1; fi
echo 'Software Store checks passed'
