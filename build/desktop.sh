#!/bin/bash
set -eu
cd /build/root
mkdir -p etc/{sddm.conf.d,xdg/autostart,calamares/modules,calamares/branding/sysvoid-os,sysvoid-os} usr/local/sbin
cat >etc/os-release.new <<'END'
NAME=sysvoid-os
PRETTY_NAME="sysvoid-os 0.1.0 Beta"
ID=sysvoid-os
ID_LIKE=debian
VERSION_ID=0.1.0
HOME_URL="https://github.com/MrPJRuiz/sysvoid-os"
END
mv -fT etc/os-release.new etc/os-release
mkdir -p etc/skel/.config
cat >etc/skel/.config/mimeapps.list <<'END'
[Default Applications]
inode/directory=org.wildos.files.desktop;
application/pdf=org.wildos.pdf.desktop;
x-scheme-handler/mailto=org.wildos.mail.desktop;
x-scheme-handler/https=firefox-esr.desktop;
x-scheme-handler/http=firefox-esr.desktop;
END
cat >etc/skel/.config/kdeglobals <<'END'
[General]
BrowserApplication=firefox-esr.desktop
AccentColor=34,88,205
[KDE]
SingleClick=false
END
echo beta >etc/sysvoid-os/channel
echo sysvoid-os >etc/hostname
grep -q sysvoid-os etc/hosts || echo '127.0.1.1 sysvoid-os' >>etc/hosts
echo 'LANG=C.UTF-8' >etc/default/locale
echo 'GRUB_TIMEOUT=3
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
if grep -q QEMU /sys/class/dmi/id/sys_vendor; then
  echo 'Defaults:live env_keep += "DISPLAY XAUTHORITY"
live ALL=(root) NOPASSWD: /usr/bin/calamares ""' > /etc/sudoers.d/live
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
  - show: [welcome, locale, keyboard, partition, users, summary]
  - exec: [partition, mount, unpackfs, machineid, fstab, locale, keyboard, localecfg, users, displaymanager, networkcfg, hwclock, initramfs, grubcfg, bootloader, umount]
  - show: [finished]
END
cd etc/calamares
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
    version: "0.1.0 Beta"
    shortVersion: "0.1.0"
    versionedName: sysvoid-os 0.1.0 Beta
    shortVersionedName: sysvoid-os Beta
    bootloaderEntryName: sysvoid-os
    productUrl: https://github.com/MrPJRuiz/sysvoid-os
    supportUrl: https://github.com/MrPJRuiz/sysvoid-os/issues
images:
    productLogo: mark.svg
    productIcon: mark.svg
    productWelcome: mark.svg
style:
    SidebarBackground: "#163365"
    SidebarText: "#ffffff"
    SidebarBackgroundCurrent: "#2258cd"
    SidebarTextCurrent: "#ffffff"
END
echo 'import QtQuick
Item {
    function onActivate() {}
    function onLeave() {}
    Text { anchors.centerIn: parent; text: "Installing sysvoid-os"; font.pixelSize: 24; color: "#2258cd" }
}' >branding/sysvoid-os/show.qml
echo '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect width="100" height="100" rx="23" fill="#2258cd"/><path d="M75 26H35a12 12 0 0 0 0 24h30a12 12 0 0 1 0 24H25" fill="none" stroke="white" stroke-width="12"/></svg>' >branding/sysvoid-os/mark.svg
echo 'unpack:
  - source: /run/live/medium/live/filesystem.squashfs
    sourcefs: squashfs
    destination: ""' >modules/unpackfs.conf
echo 'displaymanagers: [sddm]' >modules/displaymanager.conf
echo 'defaultGroups: [sudo, audio, video, kvm, netdev]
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
cat >../../usr/local/sbin/sysvoid-grub <<'END'
#!/bin/sh
set -eu
case " $* " in
  *" --target=x86_64-efi "*)
    exec /usr/sbin/grub-install "$@" --no-nvram --force-extra-removable --no-uefi-secure-boot ;;
  *) exec /usr/sbin/grub-install "$@" ;;
esac
END
chmod 755 ../../usr/local/sbin/sysvoid-grub
echo 'efiBootLoader: grub
efiBootloaderId: sysvoid-os
grubInstall: /usr/local/sbin/sysvoid-grub
grubMkconfig: grub-mkconfig
grubCfg: /boot/grub/grub.cfg
grubProbe: grub-probe
efiBootMgr: efibootmgr
installEFIFallback: false' >modules/bootloader.conf
echo 'efiSystemPartition: /boot/efi
defaultFileSystemType: ext4
availableFileSystemTypes: [ext4]
allowManualPartitioning: false
initialPartitioningChoice: erase
userSwapChoices: [none]' >modules/partition.conf
echo 'backend: initramfs-tools' >modules/initramfs.conf
