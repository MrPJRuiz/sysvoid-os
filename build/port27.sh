#!/bin/bash
# Run in an isolated Debian sid build root. Never change host packages.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive DEBFULLNAME=sysVoid DEBEMAIL=packages@localhost
cd /build
name=${1:?source required}
read -r n version hash dsc url < <(awk -v name="$name" '$1==name' /work/build/ports27.sources)
test "$n" = "$name"
mkdir "$n"
cd "$n"
apt-get source --download-only --only-source "$n"
echo "$dsc  $(echo "$n"_*.dsc)" | sha256sum -c -
if [[ $url = - ]]; then
    dpkg-source -x "$n"_*.dsc src
    cd src
    version="$(dpkg-parsechangelog -S Version)+sysvoid1"
else
    curl -fsSL --retry 3 "$url" -o upstream
    echo "$hash  upstream" | sha256sum -c -
    mkdir src
    tar xf upstream --strip-components=1 -C src
    if [[ $n = xserver-xorg-video-fbdev ]]; then
        dpkg-source -x "$n"_*.dsc orig
        cp -a orig/debian src/
    else
        tar xf "$n"_*.debian.tar.* -C src
    fi
    cd src
    version="$version-0sysvoid1"
    prior=$(dpkg-parsechangelog -S Version)
    if [[ $prior == *:* ]]; then version=${prior%%:*}:$version; fi
fi
sed -i "1s/([^)]*)/($version)/" debian/changelog
export DEB_BUILD_OPTIONS=parallel=4 FORCE_UNSAFE_CONFIGURE=1
case "$n" in
    cfitsio)
        sed -i '19,21d;s/libcfitsio10t64/libcfitsio11/g' debian/control
        mv debian/libcfitsio10t64.install debian/libcfitsio11.install
        mv debian/libcfitsio10t64.symbols ../symbols10
        mv debian/libcfitsio10t64.lintian-overrides ../lint10
        ;;
    kpmcore)
        sed -i 's/libkpmcore13/libkpmcore14/g;s/^Breaks: libkpmcore10,/Breaks: libkpmcore13, libkpmcore10,/;s/^Replaces: libkpmcore10,/Replaces: libkpmcore13, libkpmcore10,/' debian/control
        mv debian/libkpmcore13.install debian/libkpmcore14.install
        mv debian/libkpmcore13.symbols ../symbols13
        export QT_QPA_PLATFORM=offscreen
        ;;
    simdutf)
        sed -i 's/libsimdutf39/libsimdutf40/g' debian/control
        sed 's/\.39/.40/g' debian/libsimdutf39.install >debian/libsimdutf40.install
        rm debian/libsimdutf39.install
        ;;
    libtirpc)
        sed -i '/^@@ -1,4 /,/^ AC_CONFIG_SRCDIR/d' debian/patches/00-fix-missing-symbols-gen.diff
        ;;
    shared-mime-info)
        curl -fsSL --retry 3 https://gitlab.freedesktop.org/xdg/xdgmime/-/archive/e9c3527e30295b66624ebabbbbeb0a24413afd8e/xdgmime-e9c3527e30295b66624ebabbbbeb0a24413afd8e.tar.gz -o ../xdgmime.tar.gz
        echo '693c8788393ab7d51b07d7dc804ce74f18c138bf3f0597861ac609bc11a157e4  ../xdgmime.tar.gz' | sha256sum -c -
        mkdir -p subprojects/xdgmime
        tar xf ../xdgmime.tar.gz -C subprojects/xdgmime --strip-components=1
        ;;
    xserver-xorg-video-fbdev)
        sed -i 's/^ #if XV$/ #ifdef XV/' debian/patches/02*patch
        ;;
    highway)
        mv debian/compat ../compat
        sed -i 's/CHECK_LEVEL = 4/CHECK_LEVEL = 1/;s/optimize=+lto/optimize=-lto/;s/-DHWY_BROKEN_EMU128=0/-DHWY_BROKEN_EMU128=0 -g0 -O1/' debian/rules
        ;;
    calamares)
        # KPMcore 14 ignores the language list in the deprecated overload.
        sed -i 's/FileSystem::nameForType( t, { QStringLiteral( "C" ) } )/FileSystem::untranslatedNameForType( t )/' src/libcalamares/partition/FileSystem.cpp
        sed -i 's/FileSystem::nameForType( t, { "C" } )/FileSystem::untranslatedNameForType( t )/' src/libcalamares/partition/KPMTests.cpp
        sed -i 's/FileSystem::nameForType( t, fsLanguage )/FileSystem::untranslatedNameForType( t )/g' src/modules/partition/core/PartUtils.cpp
        # These require a system D-Bus and real block devices. Run in the disposable VM.
        printf '\npartitiondevicestest\nusershostnametest\n' >>debian/excluded-tests
        export QT_QPA_PLATFORM=offscreen
        ;;
esac
dpkg-buildpackage -us -uc -b
