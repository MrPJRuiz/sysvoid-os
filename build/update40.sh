#!/bin/bash
# Only the staged Linux image is changed. Refuse unexpected package removals.
set -euo pipefail
test -f /.dockerenv
cd /build
test -f root/var/lib/dpkg/status
pool=${1:-/work/out/Beta40-packages}
list=/work/build/beta40.sha256
work=$(mktemp -d root/tmp/beta40.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
while read -r digest file;do
    [[ $file =~ ^[a-z0-9.+-]+_[^/]+_(amd64|i386|all)\.deb$ ]]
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
    if [[ $arch == i386 ]];then
        [[ $package == libz3-4 ]]
        continue
    fi
    current=$(dpkg-query -W -f='${Version}' "$package" 2>/dev/null || true)
    if [[ $current ]];then
        dpkg --compare-versions "$(dpkg-deb -f "$file" Version)" ge "$current"
    fi
done
opts=(--no-install-recommends -o Dir::Etc::sourcelist=/opt/sysvoid/offline/sources.list -o Dir::Etc::sourceparts=/opt/sysvoid/offline/sources.list.d)
retired=(libcbor0.10 libgit2-1.9 libllhttp9.4 libopenexr-3-4-33 libxapian30 libcdio19t64 libdc1394-25)
plan=(./*_amd64.deb ./*_all.deb)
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
bundle=/opt/sysvoid/compat32
old=("$bundle"/libz3-4_*_i386.deb)
new=(libz3-4_*_i386.deb)
test "${#old[@]}" = 1;test -f "${old[0]}"
test "${#new[@]}" = 1
test "$(dpkg-deb -f "$new" Version)" = "$(dpkg-query -W -f='${Version}' libz3-4)"
install -m644 "$new" "$bundle/"
if [[ ${old##*/} != "$new" ]];then rm -- "$old";fi
(cd "$bundle" && sha256sum *.deb >SHA256SUMS)
update-initramfs -u -k 7.4-amd64
INNER
