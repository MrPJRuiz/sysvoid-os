# sysVoid OS Beta 43

This [UEFI test image](sysvoid-os-0.5.0-beta.43-amd64.iso.sha256) is 4,866,088,960 bytes. Read the [PC test guide](../INSTALL.md) before writing a USB. Use a spare drive and a verified backup for testing.

## Where settings live

The 10 sidebar sections contain 41 detail pages. Home and Gaming include controls directly. Search recognizes older names such as Hardware Center and Gaming Center. Shortcuts open a shared destination so a change only needs to be made in one place.

| Section | Contents |
| --- | --- |
| Home | PC, connection and update status, shortcuts to common tasks |
| Gaming | Setup, Steam launch options, GameBoost, overlay and compatibility |
| System | Display, graphics drivers, sound, power and performance, storage, notifications, date and region, About this PC |
| Devices | Bluetooth, mouse and touchpad, keyboard and typing, touch and pen, controllers and lighting, printers and scanners, USB |
| Network | Connections, advanced networking, SSH and SFTP |
| Personalization | Appearance, wallpaper, desktop and panels, windows and multitasking, lock screen and screen saver |
| Apps | Installed apps, defaults, startup, Windows Mode and legacy Linux apps |
| Accounts & security | Users, sign-in and locking, device security, firewall, permissions, search and history |
| Accessibility | Vision, hearing, typing and movement |
| Updates & recovery | Software updates, backup and restore, recovery |

## Ten additions

| Where to look | What users can do |
| --- | --- |
| Gaming → Launch option recovery | Close Steam, review changes for the most recent account and restore managed launch options from the last backup. Manually changed options are preserved. Choose Resume automatic changes to restart syncing. |
| Accounts & security → Search & history | Stop File Explorer from remembering up to 30 recent paths, or clear the list without deleting files. |
| Accounts & security → Search & history | Limit indexing to 5% of one CPU core during use and 25% when idle. Automatic budgets are 15% and 80%. |
| Personalization → Appearance | Set four increasing desktop scene times or reset to 5 AM, 7 AM, 5 PM and 7 PM. Applies in Automatic mode. The login screen keeps its system schedule. |
| Personalization → Lock screen & screen saver | Turn login weather on or off for the device. When enabled the request to wttr.in exposes the public IP for location estimation. |
| Personalization → Lock screen & screen saver | Reduce Northern Watch motion or use a still image on battery. Lock security is unchanged. |
| System → Power & performance | Turn off automatic launch preloading at sign-in. |
| System → Power & performance | Inspect compressed memory capacity, stored data and physical usage. Sizing stays automatic. |
| System → Storage | Inspect Mesa shader cache usage and set 1, 2, 4 or 8 GB, or reset to 2 GB. Sign out and back in to apply. NVIDIA caches are separate. |
| System → Storage | Check the last SSD TRIM trigger, available service result and next scheduled run. The timer stays automatic. |

## Build and validation

The build uses the verified Beta 42 filesystem and its pinned Qt 6.12.1 runtime. The new desktop package replaces the session, applications and helpers. See the [package inventory](debian-packages.tsv) and [test results](beta43-tests.txt).

The 8 native tests and 20 staged suites passed, including navigation, both icon palettes, interaction tests for desktop preferences, Steam recovery using disposable data and offline package checks. The KDE probes exercised 59 module entry points. These are load checks, not exhaustive interaction tests for every device. The Qt loader checked 1,239 consumers. The retired dependency scan covered 6,599 ELF files. The update pool checks account for the older runtime no longer owning eight desktop binaries. All ten new executables were checked separately.

The first libRIST test harness linked against the builder’s older Nettle library. After correcting the harness and using the packaged libRIST, two compression cases failed and four cases lacked test dependencies. Two isolated compression repeats passed. With the missing tools installed only in the test environment, all 125 cases ran again across six network namespaces. The results were 114 passes and 11 expected failures, with no skips or unexpected failures.

The Calamares tests used a separate test guest. Component checks included five libarchive suites, curl, NFS loopback and simulated persistent memory. PMDK recorded 55 passes and 24 skips. Physical persistent memory, DAX and CXL hardware were unavailable.

## Installed system checks

All three installations completed with networking disabled under QEMU/KVM with UEFI Secure Boot. Each boot menu listed Windows Boot Manager and reached the sysVoid login screen after removing the ISO. Every sysVoid root was unencrypted ext4.

- The separate Windows fixture matched byte for byte.
- On the shared drive, the hashes of the existing EFI, reserved, Windows and recovery partitions matched.
- The 40 GiB resize preserved partition metadata apart from the requested size change. All six sampled files matched. **NTFS was flagged dirty and verification required forced reads.** No repair was attempted. The fixtures use a stand-in EFI loader. Actual Windows startup, Windows filesystem health and physical disk safety remain unverified.

A fresh account exposed a file watcher issue in the first candidate. The final image creates the preferences directory before watching it and reapplies the budget at indexer startup. The live session switched from 150 ms of CPU time per second to 50 ms in quiet mode and returned to 150 ms when disabled. Login weather required administrator approval. The screen saver, automatic scene schedule, memory, storage and gaming pages were inspected on the installed desktop.

The shared VM installed the Steam installer and i386 dependencies from the offline bundle. The separate VM built NVIDIA 620.85.02 in driver test mode and enrolled its DKMS key through MOK Manager. After reboot, Secure Boot was enabled, mokutil confirmed enrollment and the module showed the DKMS signer. Both tested sessions reported zero failed units.

No physical NVIDIA acceleration, real Steam game, online game service, live weather provider, physical peripherals or battery discharge cycle was tested. Use a spare machine for the next round.
