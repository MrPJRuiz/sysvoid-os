# sysVoid OS 0.5.0 Beta 37

This x86-64 UEFI test image is 4,849,360,896 bytes. Use the [checksum](sysvoid-os-0.5.0-beta.37-amd64.iso.sha256) and [PC guide](../INSTALL.md). Back up before changing partitions. Test on a spare PC.

## Desktop runtime

- Installed [Qt 6.12.1](https://download.qt.io/official_releases/qt/6.12/6.12.1/) as the default Qt 6 runtime for dynamically linked system applications. Debian Qt 6.11.2 packages remain installed to satisfy dependencies. Isolated Flatpak runtimes, WebEngine, PDF and bundled application libraries have their own release cycles.
- Reproduced the kscreen-doctor and fontinst faults in the extracted system. Rebuilt Core, Gui, Widgets, Network and DBus from verified Qt source without reduced relocations to support executables using ELF copy relocations.
- A first boot exposed a separate fault when a theme change arrived before the platform theme was available. The Qt GUI change ignores the premature event. Rebuilt KWin, Plasma Shell and the application menu for [Plasma 6.8.4](https://download.kde.org/stable/plasma/6.8.4/). Fixed Haruna's library lookup and excluded unused SQL plugins with missing vendor libraries.
- The local Debian package sysvoid-qt-runtime owns the runtime. The default loader configuration and package diversions require coordinated maintenance. Repeat the library audit, offline tests and graphical boot tests after updates. See [build notes](../BUILD.md).
- Refreshed the Debian and NVIDIA indexes and queried Flathub. The distribution resolver offered zero general upgrades and Flathub listed no updates. Added Orca, speech synthesis and their dependencies. See the [1,846-entry inventory](debian-packages.tsv). This review does not establish that every upstream source has a newer compatible release or that every component is at upstream latest.

## Settings comparison

The reference was the running Settings application from Prism build 1695, revision 63639927be078731ee3bec47e26c4258e93f7285. The sysVoid theme, original implementation, boot selector and [feature exclusions](beta34.md#differences) remain in place.

| Page | Beta 37 change |
| --- | --- |
| Default apps | Eight inline selectors for the browser, email, pictures, music, video, PDF, text and folders. Related file types only change when the selected application supports them. |
| Power and battery | Display and sleep timers for AC, battery and low battery. Confirmation before replacing a custom sleep action. |
| Keyboard and mouse | Key repeat, delay and rate, test field and double-click speed. |
| Notifications and multitasking | Mirrored-screen suppression, urgent notifications during quiet hours and title-bar double-click actions. |
| Date and time, language and region | Time zone list, authenticated manual clock dialog and measurement system. |
| Accessibility | Shake pointer, visual alert, sticky, slow and bounce key controls. Orca is available for screen reading. |
| Wallpaper | Handle a missing desktop bus without starting the KDE editor that aborts in that state. |

**Remaining differences.** The [advanced route checklist](beta36-settings.md) is still relevant. In particular, monitor dragging and mirroring, the sound mixer, app notification overrides, wallpaper slideshows, advanced touchpad and tablet settings, hot corners, individual window rules, custom power actions, per-connection IP/DNS and VPN, individual file associations, accessibility details and app permission editors still use KDE controls. The comparison VM had no physical touchpad, Bluetooth adapter, battery or connected network. Exact visual and functional parity across those states remains unverified.

## Validation

See [test evidence](beta37-tests.txt). Six CTest cases passed, 15 integration suites passed, and 1,269 Qt consumers passed the relocation audit. The navigation checks covered 13 sections and 70 pages. All 59 module probes exited successfully with a session bus. Launch checks do not exercise every setting or physical device. The default text editor selection was independently read back from the test user's MIME configuration. The ISO graphics verification compared the offline NVIDIA, NVIDIA 32-bit, compatibility, Steam and Mesa bundles with their manifests.

## Offline VM checks

All three QEMU/KVM guests had Secure Boot enabled and no network adapter. Each reached installer completion, rebooted with the ISO detached, listed Windows Boot Manager in GRUB and reached SDDM. Root filesystems were plain ext4.

- Separate 80 GiB target. The simulated Windows disk matched its original byte for byte.
- Shared disk with unallocated space. EFI, MSR, Windows and recovery partition hashes matched.
- Same-disk resize. The Windows NTFS volume went from 112 GiB to 72 GiB. The remaining partition metadata and all six test files matched. NTFS was marked for checking. The verification script read the disposable copy using forced read-only access. This is a reason to run the Windows volume check after a resize.

In the installed shared system, Plasma and KWin were running and qtpaths6 returned 6.12.1. The system reported zero failed system units. Journal checks found no segfault or KCrash entries during the session. Settings showed Chromium as the default browser and read the virtual monitor via KScreen. Keyboard repeat stayed off after navigating back and reopening Keyboard. It was then re-enabled.

These are synthetic disk fixtures. There was no Windows operating system or BitLocker volume to boot. Use real hardware to test Windows startup, recovery keys, wireless, multi-monitor layouts, suspend, NVIDIA detection and rendering. No physical disk was modified.

The separate guest ran the offline NVIDIA driver test without a physical GPU. It built signed modules and regenerated the initramfs. The helper queued enrollment, the blue screen showed 29 seconds remaining and the one-time password was accepted. After the second reboot, mokutil showed Secure Boot enabled and the DKMS key enrolled. The NVIDIA module identified itself as 620.85.02 with the DKMS signer. Both 32-bit and 64-bit Vulkan loader tests used Mesa software rendering.
