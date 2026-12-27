# sysVoid OS 0.5.0 Beta 30

[PC testing guide](../INSTALL.md) · [Verify the ISO](sysvoid-os-0.5.0-beta.30-amd64.iso.sha256) · [Installed packages](debian-packages.tsv)

## Finding a setting

Beta 30 uses the navigation of Prism OS build 1695 as a reference. The 13 sidebar categories and 21 subpages use sysVoid’s own C++ and Qt implementation, with US English labels, day and night icons, and the existing inline Gaming controls. Search includes nested settings. Select a parent in the heading or press Alt+Left to go back.

![System page in the live session](system30.png)

## Hardware Center

Open **Settings → System → Hardware Center** or run `sysvoid-settings --hardware`. Expand each card for details. Refresh takes a new snapshot. Copy specifications puts a text report on the clipboard. Export report saves it to a local file. Review hardware names and identifiers before sharing either version.

![Hardware Center in a virtual machine](hardware30.png)

| Where to look | What you can do |
| --- | --- |
| System → Display | Change resolution and scaling, check the graphics driver or turn on Night light |
| System → Devices | Inspect USB and PCI devices and open KDE Info Center |
| System → Storage | Check SMART status on supported disks and locate large files |
| System → Backup and Rewind | Configure Kup file backups and browse saved versions |
| Bluetooth and devices | Manage controllers, keyboards, printers, scanners and Thunderbolt devices |
| Network and internet → Advanced network settings | Open connection profiles, proxy preferences or the SSH and SFTP wizard |
| Privacy and security | Review Flatpak permissions, firewall rules and firmware security |
| Gaming | Set up Steam, choose GameBoost profiles and manage the performance overlay |

## Scope

Some entries launch KDE tools. Startup disk displays UEFI entries and boot order. Flight mode and panel customization provide instructions. File history depends on configuring backups first. Whole-system rollback, a built-in network speed test and a Remote Desktop sign-in wizard are outside this release. SSH and SFTP remain available under both Network and Privacy. Hardware data depends on the devices, drivers, permissions and sensors available to the current user.

## Verification

The test ISO was staged from the verified Beta 29 filesystem with 48 additional packages, rebuilt sysVoid binaries and regenerated icon themes. The full build script also includes these changes. Five native tests passed. The staged checks covered Settings routes and modules, 135 distinct icons in each theme, Software Store, File Explorer, graphics, offline packages, package compatibility, power and gaming tools, and first-login helpers. The dependency scan covered 6,208 ELF files. The packaged-media check compared embedded components and verified the offline bundle checksums.

Hardware-specific functions still need tests on physical machines. The Beta 29 [dual-boot and NVIDIA enrollment tests](beta29.md) are historical results.

In an offline UEFI Secure Boot virtual machine, Settings showed the guest hardware, found drive health by search and opened the SMART panel. The virtual disk exposed no SMART telemetry. The final image passed the Hardware Center refresh and text export checks. The exported file opened with the guest’s processor information. Gaming showed Steam and GameBoost together. Calamares completed installation on a blank 80 GiB virtual disk with networking disconnected. With the USB image detached, the installed system booted through the OS selector to the sign-in screen.
