set -ex
export DEBIAN_FRONTEND=noninteractive
cmake -S /work -B native -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build native
ctest --test-dir native
DESTDIR=/build/root cmake --install native
