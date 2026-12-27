#!/bin/bash
# Reapply the reviewed binary set to the disposable image. Never install on the host.
set -euo pipefail
test -f /.dockerenv
cd /build
test -s root/var/lib/dpkg/status
pool=${1:-/work/out/Beta39-packages}
list=/work/build/beta39.sha256
(cd "$pool";sha256sum --strict -c "$list")
if awk '{split($2, a, "_");print a[1]}' "$list" | sort | uniq -d | grep .;then echo "Duplicate package in manifest" >&2;exit 1;fi
work=$(mktemp -d root/tmp/packages39.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
while read -r digest file;do
    [[ $file =~ ^[a-z0-9.+-]+_[^/]+_(amd64|all)\.deb$ ]]
    install -m644 "$pool/$file" "$work/$file"
done <"$list"
(cd "$work";sha256sum --strict --quiet -c "$list")
# Only this specific development-to-stable transition permits a version decrease.
unshare -n chroot root bash -euo pipefail -s -- "${work#root}" <<'INNER'
export LC_ALL=C DEBIAN_FRONTEND=noninteractive
apt_options=(--no-remove --no-install-recommends -o Dir::Etc::sourcelist=/opt/sysvoid/offline/sources.list -o Dir::Etc::sourceparts=/opt/sysvoid/offline/sources.list.d)
for file in "$1"/*.deb;do
    name=$(dpkg-deb -f "$file" Package)
    version=$(dpkg-deb -f "$file" Version)
    current=$(dpkg-query -W -f='${Version}' "$name" 2>/dev/null || true)
    if [[ $current ]] && dpkg --compare-versions "$version" lt "$current";then
        case "$name:$current:$version" in
            gstreamer1.0-plugins-*:1.29.2-*:1.28.10-*|libgstreamer*:1.29.2-*:1.28.10-*) ;;
            *) echo "Review required for $name $current -> $version" >&2;exit 1;;
        esac
    fi
done
apt-get -y --allow-downgrades "${apt_options[@]}" install "$1"/*.deb
apt-get check
test -z "$(dpkg --audit)"
INNER
for p in libgtk-4-1 libgtk-4-common libnice10 libgstreamer-gl1.0-0 libgstreamer-plugins-bad1.0-0;do
    old=(root/opt/sysvoid/steam/"${p}"_*.deb)
    test "${#old[@]}" = 1
    test -f "${old[0]}"
    new=("$work/${p}"_*.deb)
    test "${#new[@]}" = 1
    install -m644 "${new[0]}" root/opt/sysvoid/steam/
    if [[ ${old[0]##*/} != ${new[0]##*/} ]];then rm -- "${old[0]}";fi
done
(cd root/opt/sysvoid/steam && sha256sum *.deb >SHA256SUMS)
unshare -n chroot root update-initramfs -u -k 7.4-amd64
