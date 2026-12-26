# sysVoid OS

A Linux gaming desktop built around a familiar Start menu, local accounts and a full-width taskbar. This repository rebuilds the [reference desktop](https://www.sysvoid.com/prism-os/) with new C++20 and Qt integration, KDE Plasma, and apps built directly from [WildOS upstream](https://github.com/wildorigins/wildos/tree/4e0fa089c672c68bf5f96ad5050094055692c648).

**0.1.0 Beta 1 is a development image for disposable QEMU VMs.** The installer erases the selected disk. Never attach a physical disk or a disk with data you need. No stable image has been released.

[Build and test](BUILD.md) · [Beta source](https://github.com/MrPJRuiz/sysvoid-os/tree/beta) · [Stable channel](https://github.com/MrPJRuiz/sysvoid-os/tree/stable) · [Package manifest](docs/debian-packages.tsv)

![The six-column Start menu on the sysVoid OS live desktop](docs/start.png)

## What the first build includes

- A three-second boot menu with Try, Install, Diagnostics and Restart. Calamares creates a UEFI system partition and an ext4 root on a blank virtual disk.
- A C++ Start menu with 18 pinned items, application search, top-level home-folder search, All apps and power controls. The centered taskbar sits below four 4K backgrounds that change at fixed local hours.
- Files, Mail, Calendar, Notes, Music, Videos, PDF, Terminal, Store, Settings, Task Manager, Capture, Archive, Games, Voice, Backup, Remote, Link, Lighting, Office, Windows Mode and its RDP client. Some are service or integration components. Inclusion does not establish feature parity.
- Linux 7.4, Plasma 6.8.4, Calamares 3.4.3, Qt 6.11.2 and Python 3.15.3. Debian retains Python 3.14 as its system interpreter. Qt 6.12.1 is still a porting target.

| Desktop | File Explorer |
| --- | --- |
| ![sysVoid OS desktop](docs/desktop.png) | ![Files](docs/files.png) |
| Boot menu | Installer |
| ![Boot choices](docs/boot.png) | ![Calamares](docs/installer.png) |

## VM test on December 26, 2026

[Beta 1 checksum](docs/sysvoid-os-0.1.0-beta.1-amd64.iso.sha256) · [Installation result](docs/install-result.png) · [Installed desktop](docs/installed.png) · [Mail](docs/installed-mail.png) · [Windows Mode](docs/windows-mode.png) · [Settings](docs/settings.png)

The image booted under OVMF with Secure Boot off, installed on a blank 64 GiB VirtIO disk and started from disk with the ISO removed. A new local user signed in to Plasma. Start search opened Mail and Windows Mode. The VM was offline. Mail reached account setup and Windows Mode reached its hardware checks. No real account, Windows guest, network update or physical machine was tested. Settings could not read security status.

## Vision and remaining work

Keep the reference desktop's appearance and behavior while replacing project-specific implementation from scratch. Keep external software separately attributable and reuse the project's artwork. Measure boot time, idle memory, input latency and game frame pacing before making performance claims.

Next milestones include a graphical multi-OS selector with a saved default, a guided driver and MOK enrollment flow, matching sign-in and first-run screens, full Settings services, Windows guest testing, Steam and Proton provisioning, recovery and signed updates. Steam currently opens its download page. Do not rely on the Settings security or update indicators in this preview.

The `beta` branch carries development builds. The `stable` branch is reserved for builds that pass installation, upgrade, recovery, hardware and security checks. The branches exist now. Signed update feeds and promotion automation are pending.
