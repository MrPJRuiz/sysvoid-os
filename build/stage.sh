#!/bin/bash
set -eu
cd /build
for name in ui files archive notes pdf music videos terminal taskmanager capture settings store; do
  test -f obj/$name.ok
  rsync -a --chown=root:root --exclude='systemd/' --exclude='polkit-1/' --exclude='dbus-1/system-services/' obj/$name.dist/usr/ root/usr/
done
for bin in root/usr/bin/wildos-* root/usr/lib/*/qt6/qml/WildOS/UI/*.so; do
  echo "$bin"
  chroot root ldd "${bin#root}" | grep 'not found' || true
done
