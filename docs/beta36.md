# sysVoid OS 0.5.0 Beta 36

For testing on a spare x86-64 UEFI PC. Read the [installation guide](../INSTALL.md) and verify the [SHA-256](sysvoid-os-0.5.0-beta.36-amd64.iso.sha256) before writing the 4,797,722,624-byte ISO to USB. Keep a verified backup and recovery media. No physical Windows or NVIDIA system was available for validation.

## Settings

- Arrange two displays above, below, left or right of each other with timed rollback. More complex layouts still use KScreen.
- Schedule daily quiet hours, including periods spanning midnight. The desktop handles schedule changes. App overrides open inside Settings.
- Search, refresh and copy PCI, USB, network and firmware security information. Firmware reports depend on device support.
- Fixed editor teardown and rebuilt the mouse, firewall and account editors with targeted changes to upstream KDE 6.8.4. A package update can replace those three plugins. Retest them after upgrades.

The [comparison checklist](beta36-settings.md) tracks remaining checks against Prism build 1695. Four diagnostic routes have sysVoid views and 55 routes use embedded KDE controls. Per-app alerts, display mirroring and drag placement, wallpaper and lock screen, input, DNS, power, file associations, window rules, language and time, accessibility and permissions still need paired visual and persistence tests. Route startup alone cannot establish exact parity. The boot selector and [excluded features](beta34.md#differences) remain outside the comparison. No Prism implementation was imported.

## Software

Rebuilt sysVoid from source on a fresh extraction of the verified Beta 35 system. Refreshed the Debian and NVIDIA indexes and checked Flathub. The configured feeds offered no general upgrade. Added fwupd 2.1.10 and six dependencies. See the [package inventory](debian-packages.tsv). Linux 7.4, Plasma 6.8.4, NVIDIA 620.85.02, Vulkan loader 1.4.372 and mokutil 0.7.3 remain in this build. Repository availability does not establish that every component matches the latest upstream release.

Ten sysVoid programs use a private [Qt 6.12.1](https://download.qt.io/official_releases/qt/6.12/6.12.1/) runtime under /opt/sysvoid-qt, including a matching build of Qt Location. Plasma and distribution helpers retain Qt 6.11.2. The [earlier migration trial](beta36-qt.md) exposed crashes in kscreen-doctor and fontinst with a global override. System migration requires coordinated packages for the private Qt dependencies and another full test pass. The package inventory omits the private runtime and local plugin replacements. The full fresh bootstrap in [BUILD.md](../BUILD.md) was not rerun end to end.

## Validation

See the [recorded checks](beta36-tests.txt). Six CTest cases, 14 integration suites, 13 sections and 70 pages passed. All 59 editor probes exited successfully. Some headless KDE warnings remain. The dependency scan checked 6,233 ELF files. The ISO graphics check covered NVIDIA, 32-bit support, Steam dependencies and Mesa.

Three network-disabled Secure Boot VMs installed to unencrypted ext4, then booted the installed system without the ISO. Each selector listed Windows Boot Manager. The Windows layouts used synthetic EFI and NTFS fixtures. Actual Windows startup, BitLocker recovery and physical firmware behavior remain unverified.

| Layout | Result |
| --- | --- |
| Separate 80 GiB target | The entire simulated Windows disk matched byte for byte. |
| Unallocated space on the same drive | EFI, MSR, Windows and recovery partition hashes matched. |
| Same-drive resize | NTFS shrank from 112 to 72 GiB. All six file hashes and the other three partitions matched. The volume was flagged for checking. Validation used forced read-only access to the disposable copy. Run Windows disk checks before relying on a resized volume. |

In the separate installation the offline driver test built signed modules without a GPU. Enrollment went through the blue firmware menu. After reboot mokutil confirmed Secure Boot and enrollment of the DKMS key. The NVIDIA module reported the correct version and signer. GPU detection, module loading on a card, Vulkan rendering and game performance require physical hardware.

In the shared installation the tester opened Settings, enabled daily quiet hours, navigated back, verified the saved state, restored the setting, opened per-app notifications and read the live PCI list.
