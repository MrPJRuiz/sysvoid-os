#!/bin/bash
# No network devices in this mount tree's test process.
set -euo pipefail
cd /build
test -f root/opt/sysvoid/offline/sources.list
test ! -s root/opt/sysvoid/offline/sources.list
test -d root/opt/sysvoid/offline/sources.list.d
test -z "$(ls -A root/opt/sysvoid/offline/sources.list.d)"
for bundle in compat32 nv32 steam; do
    (cd root/opt/sysvoid/$bundle && sha256sum --quiet -c SHA256SUMS)
done
test -x root/usr/libexec/sysvoid-steam
test -x root/usr/games/gamemoderun
test -x root/usr/bin/mangohud
test -x root/usr/libexec/sysvoid-install-games
test -x root/usr/bin/sysvoid-welcome
test -x root/usr/libexec/sysvoid-prepare-steam
test -x root/usr/bin/xz
# The user bootstrap must match Debian's trusted archive before shipping.
launcher=$(dpkg-deb --fsys-tarfile root/opt/sysvoid/steam/steam-installer_*.deb | tar -xOf - ./usr/games/steam)
for key in version digest; do
    expected=$(sed -n "s/^$key=//p" root/usr/libexec/sysvoid-prepare-steam)
    test -n "$expected"
    grep -Fq "$expected" <<<"$launcher"
done
grep -Fxq 'LANG=en_US.UTF-8' root/etc/locale.conf
grep -Fxq 'XKBLAYOUT="us"' root/etc/default/keyboard
chroot root env LC_ALL=en_US.UTF-8 locale -k t_fmt | grep -Fxq 't_fmt="%r"'
chroot root env LC_ALL=en_US.UTF-8 locale -k currency_symbol | grep -Fxq 'currency_symbol="$"'
grep -Fq 'clock.writeConfig("use24hFormat", 0)' root/usr/share/plasma/layout-templates/org.kde.plasma.desktop.defaultPanel/contents/layout.js
test ! -e root/usr/bin/firefox-esr
test ! -e root/usr/bin/chromium
unshare -n chroot root flatpak info org.chromium.Chromium | grep -F 159.0.8154.112
test -s root/var/lib/flatpak/exports/share/applications/org.chromium.Chromium.desktop
grep -Fxq 'BrowserApplication=org.chromium.Chromium.desktop' root/etc/skel/.config/kdeglobals
cmp /work/docs/nvidia-bundle.sha256 root/opt/sysvoid/nvidia/SHA256SUMS
cmp /work/docs/nvidia-i386.sha256 root/opt/sysvoid/nv32/SHA256SUMS
unshare -n chroot root /bin/bash -ec '
    cd /opt/sysvoid/nvidia
    sha256sum --quiet -c SHA256SUMS
    test -f nvidia-open_620.85.02-0sysvoid1_amd64.deb
    test -d /lib/modules/7.4-amd64/build
    apt-get -s --no-remove --no-install-recommends -o Dir::Etc::sourcelist=/opt/sysvoid/offline/sources.list -o Dir::Etc::sourceparts=/opt/sysvoid/offline/sources.list.d install /opt/sysvoid/nvidia/*.deb
'

# Load the real SDDM theme, including both fonts, without a network or a display.
for family in "Manrope" "Inter Display"; do
    chroot root fc-match -f '%{family}\n' "$family" | grep -F "$family"
done
log=$(mktemp)
trap 'rm -f "$log"' EXIT
status=0
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software LANG=C.UTF-8 \
    timeout 3 unshare -n chroot root sddm-greeter-qt6 --test-mode \
    --theme /usr/share/sddm/themes/sysvoid >"$log" 2>&1 || status=$?
if [[ $status != 124 ]] || ! grep -q 'Adding view' "$log" || grep -Eq 'qml:[0-9]+:|[Ee]rror loading|[Ff]allback theme' "$log"; then
    cat "$log" >&2
    exit 1
fi

unshare -n chroot root bash -ec '
cd /opt/sysvoid
check() {
  apt-get -s -o APT::Architectures::=amd64 -o APT::Architectures::=i386 --no-install-recommends --no-remove -o Dir::Etc::sourcelist=/opt/sysvoid/offline/sources.list -o Dir::Etc::sourceparts=/opt/sysvoid/offline/sources.list.d install "$@"
}
check ./compat32/*.deb
check ./compat32/*.deb ./steam/*.deb
check ./compat32/*.deb ./nvidia/*.deb ./nv32/*.deb
check ./compat32/*.deb ./steam/*.deb ./nvidia/*.deb ./nv32/*.deb
'

# A failed download must leave no partial client or overwrite existing data.
test_home=$(chroot root mktemp -d)
trap 'rm -f "$log"; rm -rf -- "root$test_home"' EXIT
chown 65534:65534 "root$test_home"
prepare() {
    unshare -n chroot --userspec=65534:65534 root env HOME="$test_home" /usr/libexec/sysvoid-prepare-steam
}
# curl is part of the optional bundle, so simulate a missing downloader too.
result=0
prepare || result=$?
test "$result" = 10
test -z "$(ls -A "root$test_home/.steam")"
client="root$test_home/.steam/debian-installation"
mkdir -p "$client/ubuntu12_32"
result=0
prepare || result=$?
test "$result" = 12
touch "$client/steam.sh" "$client/ubuntu12_32/steam"
chmod 755 "$client/steam.sh" "$client/ubuntu12_32/steam"
prepare

# GE-Proton is a per-user post-install download. Never leave a partial
# installation or replace an existing compatibility tool.
ge=/usr/libexec/sysvoid-prepare-proton
test -x "root$ge"
chown -R 65534:65534 "$client"
prepare_ge() {
    unshare -n chroot --userspec=65534:65534 root env HOME="$test_home" "$ge"
}
result=0
prepare_ge || result=$?
test "$result" = 10
tools="$client/compatibilitytools.d"
test -z "$(ls -A "$tools")"
dest="$tools/GE-Proton11-20-x86_64"
mkdir -p "$dest/files/bin"
echo keep >"$dest/proton"
result=0
prepare_ge || result=$?
test "$result" = 12
grep -qx keep "$dest/proton"
touch "$dest/files/bin/wine"
chmod 755 "$dest/proton" "$dest/files/bin/wine"
echo '"GE-Proton11-20-x86_64"' >"$dest/compatibilitytool.vdf"
echo '"require_tool_appid" "4183110"' >"$dest/toolmanifest.vdf"
prepare_ge
grep -qx keep "$dest/proton"

# SSH is opt-in. Host identities must never be baked into the image.
for pkg in openssh-client openssh-server openssh-sftp-server; do
    test "$(chroot root dpkg-query -W -f='${Version}' "$pkg")" = 1:10.6p2-2
done
test "$(readlink root/etc/systemd/system/ssh.service)" = /dev/null
test "$(readlink root/etc/systemd/system/ssh.socket)" = /dev/null
test ! -e root/etc/sysvoid-os/access.json
test ! -e root/etc/sysvoid-os/host_ed25519
if compgen -G 'root/etc/ssh/ssh_host_*_key' >/dev/null; then exit 1; fi
test -x root/usr/bin/sysvoid-remote
test -x root/usr/libexec/sysvoid-access
test -x root/etc/NetworkManager/dispatcher.d/90-sysvoid-access
test -e root/usr/lib/systemd/system/sysvoid-access.service

# APT simulation cannot detect dpkg conflicts between Multi-Arch: same files.
for name in libpcre2-8-0 libunistring5; do
    (
        scratch=$(mktemp -d)
        trap 'rm -rf -- "$scratch"' EXIT
        dpkg-deb -x root/opt/sysvoid/steam/"${name}"_*_i386.deb "$scratch"
        diff -r "root/usr/share/doc/$name" "$scratch/usr/share/doc/$name"
    )
done
