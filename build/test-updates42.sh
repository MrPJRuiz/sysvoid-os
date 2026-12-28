#!/bin/bash
set -euo pipefail
test -f /.dockerenv
cd /build
unshare -n python3 /work/build/test-pool39.py /work/build/beta42.sha256
while read -r digest file; do
    case "$file" in
        libgnutls30t64_*_i386.deb|libnettle9_*_i386.deb|libhogweed7_*_i386.deb) dir=steam ;;
        *_i386.deb) dir=compat32 ;;
        mesa-vulkan-drivers_*_amd64.deb) dir=mesa ;;
        *) continue ;;
    esac
    printf '%s  %s\n' "$digest" "root/opt/sysvoid/$dir/$file" | sha256sum -c -
done </work/build/beta42.sha256
unshare -n chroot root bash -euo pipefail <<'TEST'
export LC_ALL=C.UTF-8 SAL_USE_VCLPLUGIN=svp
test -z "$(dpkg --audit)"
apt-get check
for pkg in libicu78 libnettle8t64 libhogweed6t64 libboost-locale1.92.0 libboost-thread1.92.0 libxmlsec1-10312 libxmlsec1-openssl10312 libxmlsec1-nss10312 libbox2d2 libpoppler166 libdisplay-info3;do
    if dpkg-query -W -f='${db:Status-Status}' "$pkg" 2>/dev/null | grep -qx installed;then exit 1;fi
done
for lib in /opt/sysvoid-qt/lib/libQt6Core.so.6 /usr/lib/x86_64-linux-gnu/libQt{5Core.so.5,6Core.so.6,6Pdf.so.6,6WebEngineCore.so.6} /usr/lib/qt6/libexec/webenginedriver;do
    ldd "$lib" | grep -F 'libicuuc.so.79 => /'
done
timeout 15 /usr/lib/qt6/libexec/webenginedriver --version
cd /usr/lib/libreoffice/program
ldd ./xpdfimport | grep -F 'libpoppler.so.167 => /'
LD_LIBRARY_PATH=$PWD ldd ./libslideshowlo.so | grep -F 'libbox2d.so.3 => /'
for f in /opt/sysvoid-qt/lib/libkwin.so.6 /usr/lib/x86_64-linux-gnu/{libkwin.so.6,libvulkan_*.so};do
    ldd "$f" | grep -F 'libdisplay-info.so.4 => /'
done
export HOME=$(mktemp -d)
trap 'rm -rf -- "$HOME"' EXIT
cd "$HOME"
printf 'sysVoid PDF import 42\n' >sample.txt
office() { timeout 60 libreoffice -env:UserInstallation=file://$HOME/profile --headless --convert-to "$@"; }
office docx sample.txt
test -s sample.docx
office pdf sample.docx
printf 'Beta,42\n' >sheet.csv
office xlsx sheet.csv
test -s sheet.xlsx
mkdir calc
office csv --outdir calc sheet.xlsx
grep -F 'Beta,42' calc/sheet.csv
office odg sample.pdf
test -s sample.odg
timeout 60 libreoffice -env:UserInstallation=file://$HOME/profile --headless --infilter=impress_pdf_import --convert-to odp sample.pdf
test -s sample.odp
mkdir roundtrip
office pdf --outdir roundtrip sample.odp
pdftotext roundtrip/sample.pdf - | grep -F 'sysVoid PDF import 42'
TEST
# Run inside a separate network namespace with only loopback available.
unshare -n bash -euo pipefail <<'NET'
python3 - <<'PY'
import fcntl, socket, struct
with socket.socket() as sock:
    fcntl.ioctl(sock, 0x8914, struct.pack('16sH14x', b'lo', 1))
PY
chroot root bash -euo pipefail <<'TLS'
scratch=$(mktemp -d)
cd "$scratch"
openssl req -x509 -newkey rsa:2048 -nodes -keyout server.key -out server.crt \
    -days 1 -subj /CN=localhost -addext 'subjectAltName=IP:127.0.0.1' 2>key.log
gnutls-serv --http --port 5443 --x509keyfile server.key --x509certfile server.crt >server.log 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; rm -rf -- "$scratch"' EXIT
sleep 1
timeout 10 gnutls-cli --x509cafile server.crt --port 5443 127.0.0.1 </dev/null >client.log
grep 'Handshake was completed' client.log
TLS
NET
