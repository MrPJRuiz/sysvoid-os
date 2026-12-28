#!/bin/bash
# Only the staged Linux image is changed. Refuse unexpected package removals.
set -euo pipefail
test -f /.dockerenv
cd /build
test -f root/var/lib/dpkg/status
pool=${1:-/work/out/Beta42-packages}
list=/work/build/beta42.sha256
work=$(mktemp -d root/tmp/beta42.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
while read -r digest file;do
    [[ $file =~ ^[a-z0-9.+-]+_[^/]+_(amd64|i386)\.deb$ ]]
    install -m644 "$pool/$file" "$work/$file"
done <"$list"
(cd "$work";sha256sum --strict -c "$list")
unshare -n chroot root bash -euo pipefail -s -- "${work#root}" <<'INNER'
export LC_ALL=C DEBIAN_FRONTEND=noninteractive
cd "$1"
declare -A seen
for file in *.deb;do
    package=$(dpkg-deb -f "$file" Package)
    arch=$(dpkg-deb -f "$file" Architecture)
    key=$package:$arch
    [[ ! -v seen[$key] ]]
    seen[$key]=1
    [[ $file == "${package}_"*"_$arch.deb" ]]
    if [[ $arch == i386 ]];then continue;fi
    [[ $arch == amd64 ]]
    current=$(dpkg-query -W -f='${Version}' "$package" 2>/dev/null || true)
    if [[ $current ]];then
        dpkg --compare-versions "$(dpkg-deb -f "$file" Version)" ge "$current"
    fi
done
opts=(--no-install-recommends -o Dir::Etc::sourcelist=/opt/sysvoid/offline/sources.list -o Dir::Etc::sourceparts=/opt/sysvoid/offline/sources.list.d)
retired=(libicu78 libnettle8t64 libhogweed6t64 libboost-locale1.92.0 libboost-thread1.92.0 libxmlsec1-10312 libxmlsec1-nss10312 libxmlsec1-openssl10312 libpoppler166 libbox2d2 libdisplay-info3)
plan=(./*_amd64.deb)
for name in "${retired[@]}";do
    if dpkg-query -W -f='${db:Status-Status}' "$name" 2>/dev/null | grep -qx installed;then
        plan+=("$name-")
    fi
done
apt-get -s "${opts[@]}" install "${plan[@]}" >plan.txt
while read -r action name rest;do
    if [[ $action == Remv || $action == Purg ]];then
        [[ " ${retired[*]} " == *" $name "* ]] || { echo "Unexpected removal: $name";exit 1; }
    fi
done <plan.txt
apt-get -y "${opts[@]}" install "${plan[@]}"
test -z "$(dpkg --audit)"
apt-get check
for name in "${retired[@]}";do
    if dpkg-query -W -f='${db:Status-Status}' "$name" 2>/dev/null | grep -qx installed;then exit 1;fi
done
for bundle in mesa compat32 steam;do
    dest=/opt/sysvoid/$bundle
    if [[ $bundle == mesa ]];then
        rm -f "$dest"/mesa-vulkan-drivers_*.deb
        cp mesa-vulkan-drivers_*_amd64.deb "$dest/"
    elif [[ $bundle == compat32 ]];then
        rm -f "$dest"/{mesa-vulkan-drivers,libdisplay-info3}_*.deb
        cp ./{mesa-vulkan-drivers,libdisplay-info4,libxcb-keysyms1}_*_i386.deb "$dest/"
    else
        rm -f "$dest"/{libnettle8t64,libhogweed6t64,libgnutls30t64}_*.deb
        cp ./{libgnutls30t64,libnettle9,libhogweed7}_*_i386.deb "$dest/"
    fi
    (cd "$dest"; sha256sum *.deb >SHA256SUMS)
done
update-initramfs -u -k 7.4-amd64
INNER
