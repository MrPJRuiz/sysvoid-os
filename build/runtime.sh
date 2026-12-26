set -ex
export DEBIAN_FRONTEND=noninteractive
chroot root apt-get install -y -t experimental --no-install-recommends zstd grub-pc-bin qml6-module-qtcore qml6-module-qtmultimedia qml6-module-qtquick-pdf qml6-module-qtquick-effects qml6-module-qtquick-dialogs qml6-module-qtquick-shapes qml6-module-org-kde-bluezqt qml6-module-org-kde-kitemmodels qt6-image-formats-plugins qt6-svg-plugins libmpv2 libtag2 libqtermwidget6-2 libpoppler-qt6-3t64 libspeechd2 libutf8proc3 libsane1 kio-extras bubblewrap evolution-data-server dconf-gsettings-backend sonnet6-plugins libflatpak0 libappstreamqt3 libpackagekitqt6-2 libkf6purpose6 libkf6statusnotifieritem6 libkf6sonnetcore6 libkf6sonnetui6 libkf6archive6 gpg-agent pinentry-qt pst-utils libkf6filemetadata3 qml6-module-qt5compat-graphicaleffects squashfs-tools pkexec xdg-user-dirs
chroot root apt-get install -y --no-install-recommends dosfstools rsync mtools gdisk file cryptsetup-initramfs
chroot root apt-get install -y --no-install-recommends e2fsprogs console-setup pciutils usbutils xdg-utils xterm
chroot root apt-get -y -t experimental --no-install-recommends install sddm-theme-breeze libglib2.0-bin chromium kcalc
