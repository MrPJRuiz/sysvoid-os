#!/bin/bash
# Build a separate data CD for the two tests that require a running machine.
set -euo pipefail
source_dir=${1:-/build/side27/build/calamares/src/obj-x86_64-linux-gnu}
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
for t in partitiondevicestest usershostnametest;do
    install -m755 "$source_dir/$t" "$work/$t"
done
cat >"$work/run" <<'GUEST'
#!/bin/bash
set -euo pipefail
test "$(systemd-detect-virt --vm)" = qemu || test "$(systemd-detect-virt --vm)" = kvm
test -e /run/live/medium/live/filesystem.squashfs
export QT_QPA_PLATFORM=offscreen
for test in partitiondevicestest usershostnametest; do
    cp "$(dirname "$0")/$test" "/tmp/$test"
    chmod 755 "/tmp/$test"
    "/tmp/$test" >"/tmp/$test.log" 2>&1 || { tail -20 "/tmp/$test.log"; exit 1; }
    grep 'Totals:' "/tmp/$test.log"
done
echo 'Calamares VM tests passed'
GUEST
xorriso -as mkisofs -quiet -r -V SVTEST27 -o /build/cal-tests27.iso "$work"
