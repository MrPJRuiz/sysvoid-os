#!/bin/bash
set -eu
cd /build/root
# DKMS 3.5 defaults to skipping signatures in Calamares' target chroot.
# The installer creates the key on the destination, never in the image.
mkdir -p etc/dkms/framework.conf.d
echo 'try_sign_modules="true"' >etc/dkms/framework.conf.d/sysvoid-signing.conf
mkdir -p etc/{sddm.conf.d,xdg/autostart,calamares/modules,calamares/branding/sysvoid-os,sysvoid-os} usr/local/sbin
cat >etc/os-release.new <<'END'
NAME=sysvoid-os
PRETTY_NAME="sysvoid-os 0.5.0 Beta"
ID=sysvoid-os
ID_LIKE=debian
VERSION_ID=0.5.0
HOME_URL="https://github.com/MrPJRuiz/sysvoid-os"
END
mv -fT etc/os-release.new etc/os-release
mkdir -p etc/skel/.config etc/network
cat >etc/skel/.config/mimeapps.list <<'END'
[Default Applications]
application/vnd.debian.binary-package=org.kde.discover.desktop;
application/x-deb=org.kde.discover.desktop;
application/vnd.flatpak=org.kde.discover.desktop;
application/vnd.flatpak.ref=org.kde.discover.desktop;
application/vnd.flatpak.repo=org.kde.discover.desktop;
application/vnd.appimage=sysvoid-appimage.desktop;
application/x-iso9660-appimage=sysvoid-appimage.desktop;
text/html=org.chromium.Chromium.desktop;
application/xhtml+xml=org.chromium.Chromium.desktop;
inode/directory=sysvoid-files.desktop;
x-scheme-handler/trash=sysvoid-files.desktop;
application/pdf=org.kde.okular.desktop;
x-scheme-handler/mailto=org.kde.kmail2.desktop;
x-scheme-handler/https=org.chromium.Chromium.desktop;
x-scheme-handler/http=org.chromium.Chromium.desktop;
END
cat >etc/skel/.config/kdeglobals <<'END'
[General]
BrowserApplication=org.chromium.Chromium.desktop

[KDE]
SingleClick=false
END
echo beta >etc/sysvoid-os/channel
echo sysvoid-os >etc/hostname
grep -q sysvoid-os etc/hosts || echo '127.0.1.1 sysvoid-os' >>etc/hosts
sed -i 's/^# en_US.UTF-8 UTF-8/en_US.UTF-8 UTF-8/' etc/locale.gen
chroot . locale-gen
ln -snf /usr/share/zoneinfo/America/New_York etc/localtime
sed -i 's/^XKBLAYOUT=.*/XKBLAYOUT="us"/' etc/default/keyboard
echo 'LANG=en_US.UTF-8' >etc/default/locale
echo 'GRUB_TIMEOUT=10
GRUB_DISTRIBUTOR=sysvoid-os
GRUB_CMDLINE_LINUX_DEFAULT="quiet"' >etc/default/grub
cat >usr/share/applications/sysvoid-os.desktop <<'END'
[Desktop Entry]
Name=sysvoid-os
Type=Application
Icon=start-here-kde
Exec=sysvoid-os
Categories=System;
END
sed 's/^Exec=.*/Exec=sysvoid-os --session/' usr/share/applications/sysvoid-os.desktop >etc/xdg/autostart/sysvoid-os.desktop
# sysvoid-live owns live login. The Debian tty generator otherwise calls
# init-config.sh from the optional live-config package on every boot.
mkdir -p etc/systemd/system-generators
ln -sfn /dev/null etc/systemd/system-generators/live-config-getty-generator
cat >etc/systemd/system/sysvoid-live.service <<'END'
[Unit]
Description=Prepare the temporary sysvoid-os account
ConditionKernelCommandLine=boot=live
ConditionPathExists=/run/live/medium/live/filesystem.squashfs
Before=display-manager.service
After=local-fs.target
[Service]
Type=oneshot
ExecStart=/usr/local/sbin/sysvoid-live
RemainAfterExit=yes
[Install]
WantedBy=graphical.target
END
cat >usr/local/sbin/sysvoid-live <<'END'
#!/bin/sh
set -eu
useradd -m -s /bin/bash -G video,audio,kvm live
echo '[Autologin]
User=live
Session=plasma.desktop' > /etc/sddm.conf.d/90-live.conf
if test -d /sys/firmware/efi; then
  echo 'Defaults:live env_keep += "DISPLAY XAUTHORITY"
live ALL=(root) NOPASSWD: /usr/sbin/sysvoid-provision --inspect, /usr/sbin/sysvoid-provision --standard, /usr/sbin/sysvoid-provision --nvidia' > /etc/sudoers.d/live
  chmod 440 /etc/sudoers.d/live
fi
END
chmod 755 usr/local/sbin/sysvoid-live
mkdir -p etc/systemd/system/graphical.target.wants
ln -sf ../sysvoid-live.service etc/systemd/system/graphical.target.wants/
ln -sf /usr/lib/systemd/system/graphical.target etc/systemd/system/default.target
cat >etc/calamares/settings.conf <<'END'
modules-search: [ local, /usr/lib/x86_64-linux-gnu/calamares/modules ]
branding: sysvoid-os
sequence:
  - show: [welcome, locale, keyboard, users, summary]
  - exec: [sysvoidstorage, mount, unpackfs, machineid, fstab, locale, keyboard, localecfg, users, displaymanager, networkcfg, hwclock, initramfs, grubcfg, bootloader, umount]
  - show: [finished]
END
cd etc/calamares
cat >modules/welcome.conf <<'END'
showSupportUrl: false
showKnownIssuesUrl: false
showReleaseNotesUrl: false
requirements:
  check: [ storage, ram, power, root ]
  required: [ root ]
END
echo 'region: America
zone: New_York
geoip:
  style: none' >modules/locale.conf

cat >branding/sysvoid-os/branding.desc <<'END'
componentName: sysvoid-os
slideshow: show.qml
slideshowAPI: 2
windowSize: 880px,580px
windowPlacement: center
sidebar: widget
navigation: widget
strings:
    productName: sysvoid-os
    shortProductName: sysvoid-os
    version: "0.5.0 Beta"
    shortVersion: "0.5.0"
    versionedName: sysvoid-os 0.5.0 Beta
    shortVersionedName: sysvoid-os Beta
    bootloaderEntryName: sysVoid OS
    productUrl: https://github.com/MrPJRuiz/sysvoid-os
    supportUrl: https://github.com/MrPJRuiz/sysvoid-os/issues
images:
    productLogo: mark.svg
    productIcon: mark.svg
    productWelcome: mark.svg
style:
    SidebarBackground: "#e7f1f8"
    SidebarText: "#152a38"
    SidebarBackgroundCurrent: "#cce8ee"
    SidebarTextCurrent: "#005861"
END
echo 'import QtQuick
Item {
    function onActivate() {}
    function onLeave() {}
    Text { anchors.centerIn: parent; text: "Installing sysvoid-os"; font.pixelSize: 24; color: "#00777a" }
}' >branding/sysvoid-os/show.qml
echo '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect width="100" height="100" rx="23" fill="#cce8ee"/><path d="M75 26H35a12 12 0 0 0 0 24h30a12 12 0 0 1 0 24H25" fill="none" stroke="white" stroke-width="12"/></svg>' >branding/sysvoid-os/mark.svg
echo 'unpack:
  - source: /run/live/medium/live/filesystem.squashfs
    sourcefs: squashfs
    destination: ""' >modules/unpackfs.conf
echo 'displaymanagers: [sddm]' >modules/displaymanager.conf
echo 'defaultGroups: [sudo, audio, video, kvm, netdev, libvirt]
sudoersGroup: sudo
setRootPassword: false
passwordRequirements:
    nonempty: true
    minLength: 8' >modules/users.conf
cat >modules/mount.conf <<'END'
extraMounts:
  - {device: proc, fs: proc, mountPoint: /proc}
  - {device: sysfs, fs: sysfs, mountPoint: /sys}
  - {device: /dev, mountPoint: /dev, options: [bind]}
  - {device: tmpfs, fs: tmpfs, mountPoint: /run}
  - {device: /run/udev, mountPoint: /run/udev, options: [bind]}
  - {device: /dev/pts, mountPoint: /dev/pts, options: [bind]}
  - {device: efivarfs, fs: efivarfs, mountPoint: /sys/firmware/efi/efivars, efi: true}
END
echo 'efiBootLoader: grub
efiBootloaderId: sysvoid-os
grubInstall: /usr/sbin/sysvoid-provision
grubMkconfig: grub-mkconfig
grubCfg: /boot/grub/grub.cfg
grubProbe: grub-probe
efiBootMgr: efibootmgr
installEFIFallback: false' >modules/bootloader.conf
rm -f modules/partition.conf
echo 'backend: initramfs-tools' >modules/initramfs.conf
module=/build/root/usr/lib/x86_64-linux-gnu/calamares/modules/sysvoidstorage
mkdir -p "$module"
printf 'type: job\nname: sysvoidstorage\ninterface: python\nscript: main.py\n' >"$module/module.desc"
cp /work/build/storage.py "$module/main.py"
# The custom storage job supplies firmwareType and the verified mount list.
sed -i 's/^requiredModules: .*/requiredModules: [ "sysvoidstorage" ]/' "$module/../bootloader/module.desc"
