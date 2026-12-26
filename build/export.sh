#!/bin/bash
set -eu
cd /build
name=sysvoid-os-0.5.0-beta.24-amd64.iso
mkdir -p /work/out
cp preview.iso /work/out/$name
cd /work/out
sha256sum "$name" >"$name.sha256"
