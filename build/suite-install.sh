#!/bin/bash
set -eu
cd /build
mkdir -p root/tmp/suite
cp suite/*.deb root/tmp/suite/
chroot root bash -ec 'apt-get -y --no-install-recommends install /tmp/suite/*.deb; rm -f /tmp/suite/*.deb'
