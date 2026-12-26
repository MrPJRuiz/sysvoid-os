#!/bin/bash
set -eu
cd /build
test -f disk.qcow2 || qemu-img create -f qcow2 disk.qcow2 64G
test -f vars.fd || cp /usr/share/OVMF/OVMF_VARS_4M.fd vars.fd
qemu-system-x86_64 -machine q35,accel=kvm -cpu host -smp 6 -m 8192 -vga virtio -device qemu-xhci -device usb-tablet -nic none -display none -qmp unix:qmp,server,nowait -monitor unix:monitor,server,nowait -serial file:serial.log -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd -drive if=pflash,format=raw,file=vars.fd -drive file=disk.qcow2,format=qcow2,if=virtio -cdrom preview.iso -boot d -daemonize
