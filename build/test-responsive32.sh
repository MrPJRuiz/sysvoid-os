#!/bin/bash
set -euo pipefail
cd /build
wants=root/etc/systemd/system
test ! -L "$wants/multi-user.target.wants/cups.service"
test -L "$wants/sockets.target.wants/cups.socket"
test -L "$wants/multi-user.target.wants/cups.path"
test -L "$wants/printer.target.wants/cups.service"
grep -Fxq 'AnimationDurationFactor=0.5' root/etc/skel/.config/kdeglobals
unshare -n chroot root env LANG=C.UTF-8 bash -eu <<'TEST'
export HOME=$(mktemp -d)
trap 'rm -rf -- "$HOME"' EXIT
# No installed launcher or account should leave a permanent helper.
timeout 4 /usr/libexec/sysvoid-steam
config=$HOME/.config/sysvoid-os/gaming.conf
grep -q 'Sign in' "$config"
# A fake profile lets the watcher run without any client or network access.
mkdir -p "$HOME/.steam/root/config"
echo invalid > "$HOME/.steam/root/config/loginusers.vdf"
/usr/libexec/sysvoid-steam &
helper=$!
trap 'kill "$helper" 2>/dev/null || true; rm -rf -- "$HOME"' EXIT
wait_status() {
    for round in {1..40}; do
        if grep -q "$1" "$config"; then return 0; fi
        sleep .1
    done
    return 1
}
wait_status 'Could not read'
for rev in 1 2; do
    printf '[General]\nrevision=%s\nstatus=Checking\n' "$rev" > "$config.new"
    mv "$config.new" "$config"
    wait_status 'Could not read'
done
kill -0 "$helper"
# The helper must defer work while the client process is active.
cp /usr/bin/sleep "$HOME/steam"
"$HOME/steam" 12 &
client=$!
touch "$HOME/.steam/steam.pid"
wait_status "Exit Steam fully"
kill "$client"
wait "$client" || true
wait_status "Could not read"
echo 'Steam helper exits when unused and responds to atomic preference changes'
TEST
