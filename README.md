# sysVoid OS

A Linux desktop for gaming, work and local control. The goal is a fast, familiar desktop with one place to manage graphics, games, applications and Windows virtualization. The session, Start menu, setup checks, provisioning and Settings are new C++20 and Qt code. The earlier desktop supplied visual references and artwork only. Beta 2 contains no Prism OS or WildOS application code.

**0.2.0 Beta 2 is a hardware test candidate.** Start with a live USB on a spare x86-64 UEFI machine. Installation erases a single blank internal drive. Disconnect all other storage first. No stable image is available.

[PC test guide](INSTALL.md) · [Build instructions](BUILD.md) · [Installed packages](docs/debian-packages.tsv) · [ISO checksum](docs/sysvoid-os-0.2.0-beta.2-amd64.iso.sha256)

![Start on the installed desktop](docs/start.png)

## What's in the image

- The boot selector offers Try, Install, Diagnostics and Restart. Setup checks UEFI, the live medium, storage and display adapters. Calamares installs a local account, an EFI system partition and an ext4 root.
- Setup offers an offline NVIDIA 620.70.10 open kernel module build on NVIDIA hardware. With Secure Boot enabled it presents a one-time code for local key enrollment. The standard graphics path uses the signed distribution kernel without requesting a user key.
- The desktop has a centered taskbar, Start search and four backgrounds that follow local time. Settings includes thirteen categories, search, display and sound controls, Bluetooth, network connections, wallpaper selection, graphics and Secure Boot status, gaming tools and software updates. Many detailed controls open their KDE modules.
- Gaming Center reads the default Steam library and generates GameMode and MangoHud launch options. Steam is a download link until installed. Windows Mode opens Virtual Machine Manager. Supply your own Windows installation media and license.
- Applications include Dolphin, KMail, KOrganizer, Chromium, Konsole, Kate, LibreOffice, Elisa and Haruna. These are upstream apps. Custom equivalents, integrated Windows app installation, performance history and automated game compatibility checks remain open work.
- The build uses Debian sid and experimental, Linux 7.4-1~exp1, Plasma 6.8.4, Calamares 3.4.3, Qt 6.11.2 and Python 3.15.3. Debian's system Python is separate. The kernel and NVIDIA compatibility changes are experimental.

| Boot selector | Graphics and boot |
| --- | --- |
| ![Boot selector](docs/boot.png) | ![Setup](docs/setup.png) |
| Settings | Gaming |
| ![Settings home](docs/settings.png) | ![Gaming](docs/gaming.png) |
| Installer | Completed installation |
| ![Calamares](docs/installer.png) | ![All done](docs/install-result.png) |

## Verification on December 26, 2026

The test environment used QEMU/KVM, OVMF Secure Boot, an emulated USB stick, a blank 80 GiB VirtIO disk and no network. The test covered installation, boot without the USB, local sign-in and desktop launch. [Installed system checks](docs/verified.png) show the kernel, Secure Boot, mounted filesystems and service status.

A separate test image simulated NVIDIA detection in the two setup executables. The driver packages, DKMS compilation, signing, firmware request, one-time code, MOK Manager enrollment and reboot used the actual software. [The guest reported the installed module and enrolled key](docs/mok.png). Module insertion reached hardware detection and returned no device. Graphics acceleration and physical firmware behavior have not been verified. The simulated adapter is absent from the candidate ISO.

The final image also opened [Mail account setup](docs/installed-mail.png) and [blocked a previously partitioned disk](docs/guard.png). No email account was connected. The VM tests did not exercise network services.

## Channels

[Beta](https://github.com/MrPJRuiz/sysvoid-os/tree/beta) tracks test builds. Main mirrors the current beta source. [Stable](https://github.com/MrPJRuiz/sysvoid-os/tree/stable) is reserved for validated releases. These are Git branches. Discover manages distribution packages. There is no signed sysVoid OS channel upgrade service yet.

Before promotion, test multiple real PCs, display outputs, Wi-Fi, audio, suspend, GPU workloads and kernel updates. Measure performance on the intended hardware before making speed claims.
