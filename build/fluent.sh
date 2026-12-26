#!/bin/bash
set -eu
cd /build
mkdir -p fluent
cp -a upstream/packages/wildos-fluent-icons fluent/
chown -R nobody fluent
(cd fluent/wildos-fluent-icons; runuser -u nobody -- env HOME=/build/fluent dpkg-buildpackage -us -uc -b)
cp fluent/*.deb root/tmp/
chroot root bash -ec 'dpkg -i /tmp/wildos-fluent-icons*.deb; rm -f /tmp/wildos-fluent-icons*.deb'
