# sysVoid OS 0.5.0 Beta 35

[PC test guide](../INSTALL.md) · [SHA-256](sysvoid-os-0.5.0-beta.35-amd64.iso.sha256) · [Version inventory](beta35-versions.tsv)

## Settings

The reference was Prism build 1695, with the same upstream Git revision as the Beta 34 comparison. This pass used screenshots, labels and the documented behavior of installed KDE services. The implementation uses sysVoid C++ and Qt. No Prism code was imported. The installed boot menu and selector settings were left alone.

The 13 sections now contain 70 sysVoid pages. They use the sysVoid day and night palette, navigation history and search. Native configuration modules share a themed frame and descriptive header. The module interiors still use KDE for some controls. This is not a claim of identical layouts or behavior.

| Area | Changes | Remaining differences |
| --- | --- | --- |
| Display | Select an active screen, detect displays, choose resolution, orientation, scale and refresh rate. Preview changes with a 15-second rollback. | Drag arrangement, mirror groups and hardware-specific controls use the display module. |
| Night light | Strength, manual hours, sunrise and sunset, daytime warmth and exact color temperatures | Plasma provides the shared geographic schedule. |
| Notifications | Timed Do Not Disturb, screen sharing and full-screen behavior, taskbar badges, duration and position | Per-application settings use KDE. There is no custom recurring quiet-hours scheduler. |
| Personalization and privacy | Lock delay, password grace period, lock on resume, picture preview, colors, application and file history links | The wallpaper editor, Flatpak permission editor and activity-history controls use KDE. |
| Devices | Bluetooth power and pairing, printer status, keyboard input test and Num Lock at sign-in | Device-specific mouse, pen, touch, printer and controller editors use platform modules. |
| Time and language | Network time, local time and zone, locale examples, spelling preferences and personal ignore list | Sonnet-aware apps use the spelling settings. Manual time, time zone and input methods use KDE. |
| Windows and applications | Edge snapping, maximize on drag, hot-corner delay, startup apps and common defaults | App selection, detailed rules and desktops use KDE. No Prism window-layout engine. |
| Power | Profiles offered by the running power service | PowerDevil handles detailed power actions. |

The [Beta 34 exclusions](beta34.md#differences) still apply. The original history editor remains in use so its retention and application exclusions use the installed service's actual configuration.

## Version review

The image started with the verified Beta 34 filesystem. All sysVoid CMake targets were rebuilt in a fresh build directory, then the desktop artwork and installation media were regenerated. This was not a source rebuild of every external dependency.

Signed Debian and NVIDIA indexes and the Flathub update list were refreshed. The inventory covers 1,974 system and offline package entries from 964 source names. Of those entries, 1,441 matched the highest indexed version, 503 sorted above it, 26 had higher experimental versions and four local packages had no exact binary name match. Debian version ordering includes local packaging revisions. The upstream column records discovery data from Debian UDD. For 108 source names that lookup did not provide a usable result. This does not certify every package as current upstream.

- Updated linux-cpupower and libcpupower1 to 7.4-1~exp1, CFITSIO to 4.8.0-2 and SRT to 1.5.7-2.
- Added the US English dictionary, spelling dependencies and Sonnet plugins built for KDE Frameworks 6.33.0.
- Retained the stable LibreOffice and GStreamer branches and lxml instead of adopting experimental preview builds. Flathub reported no updates to installed refs.
- Qt 6.11.2 remains coupled to the installed private Qt and Plasma interfaces. Qt 6.12.1 would require rebuilding and validating the dependent stack. Python 3.15.3 is present alongside the distribution's default Python 3.14.8.
- The existing Linux 7.4, Plasma 6.8.4, NVIDIA 620.85.02, Vulkan loader 1.4.372 and mokutil 0.7.3 stayed in the image. Both NVIDIA architectures remain on the ISO.

## Verification

Five native tests and fourteen staged suites passed. Checks included 135 different icons per theme, navigation and links, all eight account pictures, 32-bit and 64-bit software Vulkan, 37 Calamares modules, and 6,228 ELF files. The 59 remaining embedded configuration modules passed isolated launch probes. Opening a module does not exercise every action. The media check verified selected binaries and all five offline package bundles inside the ISO. The exported ISO was independently hashed on Windows.

In the first Beta 35 VM, changing scale to 125% reverted to 100% after 15 seconds. Manual night hours persisted and KWin confirmed that Night light was enabled. A separate KDE temperature editor showed a stale value, so the final build uses inline Kelvin controls. The earlier VM installed NVIDIA modules from the offline bundle using the lab entry point on VirtIO graphics. The key was enrolled in shim MOK Manager and confirmed with Secure Boot enabled after a restart. The final image has byte-identical kernel, initrd, installer and provisioning binaries, NVIDIA packages, DKMS settings, mokutil and enrollment helper. Physical acceleration, real Windows boot, suspend and peripherals still need hardware testing.

### Final image

The final ISO installed without a network adapter in three QEMU Secure Boot VMs. All three booted to the login screen with the USB removed. On the shared-disk desktop, the inline Night light temperature changed from 4500 K to 4600 K. Both the reopened control and kreadconfig6 returned 4600 K.

| Synthetic Windows layout | Verification before the first installed boot |
| --- | --- |
| Separate 80 GiB install disk | The entire second disk compared byte-for-byte equal to the original fixture. |
| Unallocated space on a shared disk | Existing partition records and the EFI, MSR, Windows and Recovery contents matched. The new root was unencrypted ext4. |
| Shrink 112 GiB NTFS by 40 GiB | The NTFS partition retained its other properties. EFI, MSR, Recovery and six test files matched. The new root was unencrypted ext4. |

The Windows entry used a signed shim placeholder with no second stage. On the first build, selecting it reached shim and stopped there. This is a detection and handoff test only. It does not test Microsoft Windows or BitLocker. Earlier upstream source test suites and physical hardware tests were outside this run. The final package and disk verification output is in the [compatibility log](beta35-tests.txt).

The NTFS resize left the consistency-check flag set. The warnings in the test log came from ntfscat reading a disposable extracted copy with its force flag. No Windows consistency check was run. Test on a spare drive with verified backups.
