#!/bin/bash
set -eu
export DEBIAN_FRONTEND=noninteractive
chroot root apt-get -y -t experimental --no-install-recommends install \
  hunspell-en-us sonnet6-plugins zstd grub-pc-bin dosfstools rsync ntfs-3g/sid mtools gdisk file e2fsprogs console-setup pciutils usbutils xdg-utils \
  cryptsetup-initramfs squashfs-tools pkexec xdg-user-dirs libglib2.0-bin qt6-svg-plugins sddm-theme-breeze \
  firmware-linux firmware-iwlwifi firmware-realtek firmware-atheros firmware-mediatek firmware-brcm80211 \
  firmware-sof-signed firmware-nvidia-graphics firmware-intel-graphics amd64-microcode intel-microcode \
  linux-headers-7.4-amd64 dkms build-essential openssl sbsigntool kio-extras \
  plasma-discover plasma-systemmonitor plasma-browser-integration bluedevil bluez \
  korganizer kmail accountwizard kdepim-addons gnupg pinentry-qt kaddressbook akonadi-backend-sqlite haruna elisa okular ark gwenview kate kcalc kdialog chromium \
  libreoffice-writer libreoffice-calc libreoffice-impress libreoffice-kf6 \
  virt-manager libvirt-daemon-system qemu-system-x86 qemu-utils ovmf swtpm swtpm-tools \
  kde-config-gtk-style breeze-gtk-theme xdg-desktop-portal-kde xsettingsd librsvg2-common fonts-manrope fonts-inter gamemode mangohud kde-config-screenlocker liblayershellqtinterface6
