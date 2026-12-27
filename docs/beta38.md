# sysVoid OS 0.5.0 Beta 38

UEFI x86-64 test image, 4,849,410,048 bytes. Read the [PC guide](../INSTALL.md) and verify the [checksum](sysvoid-os-0.5.0-beta.38-amd64.iso.sha256) before writing to USB in raw mode. Back up your data and recovery keys first.

## Settings

Compared the running Prism build 1695 at revision 63639927be078731ee3bec47e26c4258e93f7285 with sysVoid. The C++ implementation and artwork changes are original to sysVoid. The sysVoid day and night themes, OS selector and [existing exclusions](beta34.md#differences) remain.

| Area | New controls | Limits |
| --- | --- | --- |
| Display | Drag an active monitor in a direction to choose a side or select mirror mode, then preview with a 15-second confirmation | Two displays. Use the KDE editor for free placement, primary display and larger groups. |
| Sound and notifications | Per-stream volume and mute with Refresh, per-app banners, quiet mode exceptions, history and badges | Output routing, speaker testing and sound events remain in KDE. |
| Multitasking | Four hot corners, overview, grid, all windows, launcher, search and lock. Pin existing rules above other windows or hide them from the taskbar | Use KDE for rule creation, effect conflicts, gestures and edge modifiers. |
| Power and battery | Lid and power button actions for AC, battery and low battery | Availability depends on hardware and PowerDevil. |
| Input | Touchpad tapping, dragging, typing suppression, scrolling direction, speed, middle click and left-handed use. Pen display mapping and relative mode | KWin exposes controls by device. Use KDE for detailed button mappings and calibration. |
| Personalization | Rotate photos from a folder every minute to daily. Choose a separate lock picture or restore Northern Watch | A static lock photo replaces the animated lock background. |
| Apps | Search default handlers by extension, toggle personal startup entries and change per-user Flatpak network and audio access | Network and audio access are broad permissions. Use KDE for individual files and other permissions. |
| Network | Edit simple saved IPv4, gateway and DNS settings for next connection. Connect and disconnect existing VPN profiles | Advanced routes, IPv6, VPN creation, authentication and proxy settings use NetworkManager's KDE editor. |
| Accessibility | Slow and bounce key timing and sound feedback | Additional vision, assistive input and hearing controls remain in KDE. |

The [advanced checklist](beta36-settings.md) covers the underlying modules. This build still uses embedded KDE editors. Exact visual and behavioral parity across every page and hardware state is incomplete.

## Package review

Staged from the verified Beta 37 image. Rebuilt sysvoid-settings and sysvoid-os against Qt 6.12.1 and installed sysvoid-qt-runtime 6.12.1-1sysvoid38. The [package manifest](debian-packages.tsv) differs from Beta 37 by that one package version. The application update also adds a calibration icon.

Refreshed signed Debian sid, experimental and NVIDIA metadata and queried Flathub. The resolver offered zero upgrades and Flathub listed no updates. The [catalog](beta38-versions.tsv) compares every installed package with available versions for its architecture. 1,265 matched the highest sid or NVIDIA entry, 561 carried higher version numbers and 20 had no matching entry. A higher package revision can reflect local packaging. The experimental column is informational. The separate i386 index check also covered the offline payload. Of 169 bundled packages, 89 matched and 80 carried higher versions. Run `python3 build/catalog38.py /path/to/root /path/to/i386-lists` in the builder with refreshed lists for a new comparison.

[Qt 6.12.1](https://download.qt.io/official_releases/qt/6.12/) and [Plasma 6.8.4](https://download.kde.org/stable/plasma/) were the latest releases listed in those series during review. The existing Linux 7.4 package comes from Debian experimental. No claim of upstream currency for every library or bundled application follows from the package check. See [build notes](../BUILD.md) for runtime maintenance.

## Compatibility

[Recorded results](beta38-tests.txt) include seven CTest tests, all 15 staged suites, 59 module launch probes, 1,269 Qt dependency checks, 6,275 ELF dependency checks, 136 distinct Settings icons in each theme and ISO bundle verification. The new isolated test writes hot corners, power profiles and a window rule to a temporary home and reads the settings back. Navigation exercised 13 sections and 71 pages. Launch checks do not establish full functionality. Both Vulkan loader tests used software rendering.

### Offline installation

Three QEMU/KVM VMs used OVMF Secure Boot with no network adapters. Each completed installation to a plain ext4 root and showed sysVoid and Windows Boot Manager after the USB image was detached.

- On a separate 80 GiB destination the simulated Windows drive matched byte for byte.
- On a shared disk using unallocated space all four existing partitions retained their hashes and layout.
- On the resize fixture a 112 GiB Windows volume became 72 GiB. All six test files retained their hashes. EFI, MSR and recovery were unchanged. NTFS flagged the resized volume for a check. The verifier used forced read-only access to the disposable copy. Let Windows complete its filesystem check after resizing.

These tests used synthetic partitions. No physical disk, Windows startup, BitLocker unlock, monitor pair, Wi-Fi, physical tablet, lid, suspend or real GPU rendering has been validated. Use a spare PC with backups. The tests cannot guarantee data preservation.

All three guests reached SDDM. The shared guest reached Plasma, showed the gaming setup dialog and reported Qt 6.12.1. Settings retained a test hot corner and an Ark banner preference after navigation. Both were restored. A silent pw-cat stream appeared in the volume mixer and read back as muted at 90% after refresh. An inactive test Ethernet profile saved DNS 192.0.2.53. nmcli independently returned that address before the profile was deleted. The guest reported zero failed system units. No segfault or KCrash entries were found in its boot journal.

The separate guest ran the offline NVIDIA driver test. APT warned about the disabled source list at /dev/null. DKMS built and signed the module, and the helper queued MOK enrollment. The blue screen displayed 29 seconds remaining. After entering the disposable password and rebooting, mokutil reported Secure Boot enabled and /var/lib/dkms/mok.pub enrolled. modinfo reported 620.85.02 and the DKMS module signing key. dpkg --audit printed no issues and the system had zero failed units. This verifies the signing and enrollment path in OVMF. There was no physical NVIDIA card in the guest.

The first ISO transfer to Windows stopped on a memory allocation error. The resumed transfer passed the builder hash check and an independent Windows Get-FileHash read of the final file.
