#!/bin/bash
set -euo pipefail
cd /build
test -f /.dockerenv
test -d root/usr/share/sddm/themes/sysvoid
tmp=$(mktemp -d root/tmp/control43.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
cp root/usr/share/sddm/themes/sysvoid/theme.conf "$tmp/"
unshare -mn bash -eu -c '
    mount --make-rprivate /
    mount --bind "$1" root/usr/share/sddm/themes/sysvoid
    chroot root /usr/local/sbin/sysvoid-login-weather false
    grep -Fxq Weather=false "$1/theme.conf"
    ! chroot root /usr/local/sbin/sysvoid-login-weather invalid || exit 1
    chroot root /usr/local/sbin/sysvoid-login-weather true
    grep -Fxq Weather=true "$1/theme.conf"
' bash "$tmp"
unshare -n chroot root env HOME="/tmp/$(basename "$tmp")" QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software LANG=C.UTF-8 bash -eu <<'TEST'
for bin in /opt/sysvoid-qt/bin/sysvoid-{settings,os,files,saver,welcome,remote,appimage,tasks} /usr/libexec/sysvoid-{warm,steam};do
    libs=$(ldd -r "$bin" 2>&1)
    if grep -E 'not found|undefined symbol' <<<"$libs";then exit 1;fi
done
mkdir -p "$HOME/.config/sysvoid-os"
printf '[General]\nanimate=false\n' > "$HOME/.config/sysvoid-os/motion.ini"
timeout 10 sysvoid-saver --test-motion
timeout 60 sysvoid-settings --test-icons
timeout 90 sysvoid-settings --test-pages
cd "$HOME"
mkdir -p .steam/root/{config,userdata/123/config,steamapps}
cd .steam/root
echo '"users" { "76561197960265851" { "MostRecent" "1" } }' >config/loginusers.vdf
echo '"libraryfolders" {}' >steamapps/libraryfolders.vdf
echo '"AppState" {"appid" "42" "name" "Test"}' >steamapps/appmanifest_42.acf
file=userdata/123/config/localconfig.vdf
echo '"UserLocalConfigStore" { "Software" { "Valve" { "Steam" { "Apps" { "42" { "LaunchOptions" "-arg" } } } } } }' >"$file"
helper=/usr/libexec/sysvoid-steam
"$helper" &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
for i in {1..50};do grep -q SYSVOID_GAME "$file" && break;sleep .1;done
grep -q SYSVOID_GAME "$file"
preview=$("$helper" --review)
token=$(head -1 <<<"$preview")
echo ' ' >>"$file"
if "$helper" --restore "$token"; then exit 1; fi
preview=$("$helper" --review)
"$helper" --restore "$(head -1 <<<"$preview")"
grep -q '"LaunchOptions" "-arg"' "$file"
grep -q syncPaused=true "$HOME/.config/sysvoid-os/gaming.conf"
echo ' PASS weather, desktop linkage, motion, navigation, icons, Steam review and restore'
TEST
