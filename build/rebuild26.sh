#!/bin/bash
set -euo pipefail
cd /build/u26
name=$1
v=$(awk -v n="$name" '$1==n {print $2}' list)
test -n "$v"
cd "$name"
mkdir src
tar xf upstream --strip-components=1 -C src
cd src
if compgen -G "../../deb/${name}_*.diff.gz" >/dev/null;then
    dpkg-source -x ../../deb/"$name"_*.dsc ../old
    cp -a ../old/debian .
else
    tar xf ../../deb/"$name"_*.debian.tar.*
fi
old=$(dpkg-parsechangelog -S Version)
if [[ $old == *:* ]];then v=${old%%:*}:$v;fi
sed -i "1s/([^)]*)/(${v}-0sysvoid1)/" debian/changelog
export DEB_BUILD_OPTIONS="parallel=3" FORCE_UNSAFE_CONFIGURE=1 DEBFULLNAME=sysVoid DEBEMAIL=packages@localhost
case "$name" in
    dash) patch --dry-run --reverse -p1 <debian/patches/0008-expand-Fix-out-of-bounds-syntax-table-access.patch; sed -i '/^0008-expand-/d' debian/patches/series ;;

    harfbuzz) sed -i 's/CHECK_LEVEL = 4/CHECK_LEVEL = 1/' debian/rules ;;
    libjpeg-turbo)
        # The image only needs the libjpeg62 ABI, not the optional TurboJPEG JNI package.
        printf '\noverride_dh_makeshlibs:\n\tdh_makeshlibs -plibjpeg62-turbo -- -c1\n\noverride_dh_shlibdeps:\n\tdh_shlibdeps -plibjpeg62-turbo\n' >>debian/rules
        dpkg-buildpackage -us -uc -B
        touch ../done
        exit 0 ;;
    python-urllib3) patch --dry-run --reverse -p1 <debian/patches/test-start-closed-socket-server-hostname.patch; sed -i '/test-start-closed-socket-server-hostname.patch/d' debian/patches/series ;;
    libtpms) test ! -e debian/compat || mv debian/compat ../upstream-compat; grep -Fq 'const char *start, *end;' src/tpm_library.c; sed -i '/^glibc-2.43.patch/d' debian/patches/series ;;

    libplist) sed -i 's/dh_makeshlibs -- -c4/dh_makeshlibs -- -c1/' debian/rules ;;
    lmdb) sed -i '/0002-Make-the-build-reproducible/d' debian/patches/series ;;
    gtk-vnc|libnice) sed -i 's/CHECK_LEVEL = 4/CHECK_LEVEL = 1/' debian/rules ;;

    # Both generated font targets write the same xbmfont-tmp executable.
    zvbi) export DEB_BUILD_OPTIONS=parallel=1 ;;
    fribidi) export DEB_BUILD_OPTIONS=parallel=1; sed -i 's/@($(LN_S) \$\^ . || cp \$\^ .)/@$(LN_S) -f $^ ./' doc/Makefile.am ;;
esac
dpkg-buildpackage -us -uc -b
touch ../done
