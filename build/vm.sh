#!/bin/bash
set -eu
cd /build
id=${1:-trial}
[[ "$id" =~ ^[a-z0-9]+$ ]]
test -f "$id.qcow2" || qemu-img create -f qcow2 "$id.qcow2" 80G
test -f "$id.fd" || cp /usr/share/OVMF/OVMF_VARS_4M.ms.fd "$id.fd"
case ${2:-cd} in
  cd) media=(-cdrom preview.iso -boot d) ;;
  usb) media=(-drive file=preview.iso,if=none,id=stick,format=raw,readonly=on -device usb-storage,drive=stick,bootindex=1) ;;
  installed) media=(-boot c) ;;
  selector)
    # Only an isolated, regular test image, never a host block device.
    test -f windows-test.img && test ! -L windows-test.img || exit 2
    media=(-boot c -drive file=windows-test.img,format=raw,if=virtio,readonly=on)
    ;;
  *) exit 2;;
esac
qemu-system-x86_64 -machine q35,accel=kvm,smm=on -global driver=cfi.pflash01,property=secure,value=on -cpu host -smp 6 -m 8192 -vga virtio -device qemu-xhci -device usb-tablet -nic none -display none -qmp unix:qmp,server,nowait -monitor unix:monitor,server,nowait -serial file:serial.log -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.secboot.fd -drive if=pflash,format=raw,file="$id.fd" -drive file="$id.qcow2",format=qcow2,if=virtio "${media[@]}" -daemonize
