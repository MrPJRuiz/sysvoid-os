#!/bin/bash
set -euo pipefail
cd /build
modules=root/usr/lib/x86_64-linux-gnu/qt6/plugins/plasma/kcms
while read -r module; do
    if ! compgen -G "$modules/*/$module.so" >/dev/null; then
        echo "Missing Settings module $module" >&2
        exit 1
    fi
done < <(grep -hoE 'kcm_[A-Za-z0-9_-]+' /work/src/{settings_pages.h,detail_pages.h,dashboard.h,settings.cpp} | sort -u)
for app in kcmshell6 systemsettings kinfocenter skanpage filelight kup-filedigger efibootmgr lsblk lscpu lspci lsusb nmcli; do
    test -x "root/usr/bin/$app"
done
test ! -e root/etc/ssl/private/ssl-cert-snakeoil.key
grep -Fxq 'Listen localhost:631' root/etc/cups/cupsd.conf
