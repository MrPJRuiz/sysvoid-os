#!/bin/bash
set -euo pipefail
cd /build
chroot root apt-get check
chroot root lsinitramfs /boot/initrd.img-7.4-amd64 | grep -F 'plymouth/themes/sysvoid/wolf.png'
grep '^defaultGroups:.*gamemode' root/etc/calamares/modules/users.conf
for cmd in sysvoid-{tasks,refresh,benchmark,boost} piper openrgb liquidctl jstest jscal easyeffects powerprofilesctl switcherooctl;do
    test -x "root/usr/bin/$cmd"
done
unshare -n chroot root /usr/local/sbin/sysvoid-restore-graphics --check
unshare -n chroot root bash -eu <<'EOF'
export HOME=$(mktemp -d)
trap 'rm -rf -- "$HOME"' EXIT
export XDG_RUNTIME_DIR=$HOME
mkdir -p "$HOME/.config/sysvoid-os"
printf '[General]\nprofile=5\nboostCpu=false\nboostQuiet=false\n' >"$HOME/.config/sysvoid-os/gaming.conf"
dbus-run-session -- bash -eu <<'BUS'
sysvoid-boost --service &
server=$!
sleep .4
sysvoid-boost sleep 2 &
first=$!
sysvoid-boost sleep 8 &
second=$!
wait "$first"
busctl --user list | grep org.sysvoid.DeferUpdates
kill -KILL "$second"
wait "$second" || :
timeout 4 tail --pid="$server" -f /dev/null
wait "$server"
BUS
EOF
