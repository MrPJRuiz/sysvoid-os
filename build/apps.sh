#!/bin/bash
set -eu
cd /build
ref=4e0fa089c672c68bf5f96ad5050094055692c648
if [[ ! -d upstream ]]; then
  git init upstream
  git -C upstream fetch --depth=1 https://github.com/wildorigins/wildos.git "$ref"
  git -C upstream checkout --detach FETCH_HEAD
fi
test "$(git -C upstream rev-parse HEAD)" = "$ref"
apps=(ui files notes archive music videos pdf terminal taskmanager capture store settings)
if [[ ${1:-} == deps ]]; then
  dirs=()
  for app in "${apps[@]}"; do dirs+=("./upstream/packages/wildos-$app"); done
  apt-get -y --no-install-recommends build-dep "${dirs[@]}"
  exit
fi
bash /work/build/port.sh
mkdir -p obj
chown nobody obj
for app in "${apps[@]}"; do
  echo "Building $app"
  if runuser -u nobody -- env HOME=/build/obj bash -ec '
    cmake -S upstream/packages/wildos-$1 -B obj/$1 -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBEXECDIR=libexec -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"
    cmake --build obj/$1 -j16
    DESTDIR=/build/obj/$1.dist cmake --install obj/$1 --strip
  ' _ "$app" >obj/$app.log 2>&1; then
    touch obj/$app.ok
  else
    echo "Failed $app, see obj/$app.log"
  fi
done
for app in "${apps[@]}"; do test -f obj/$app.ok || exit 1; done
