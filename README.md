# sysVoid OS

A Linux desktop for gaming, work and local control. The goal is a fast, familiar desktop with one place to manage graphics, games, applications and Windows virtualization. The session, Start menu, setup checks, provisioning and Settings are new C++20 and Qt code. The earlier desktop supplied visual references and artwork only. Beta 4 contains no Prism OS or WildOS application code.

**0.4.0 Beta 4 is a hardware test candidate.** Start with a live USB on a spare x86-64 UEFI machine. Back up your files and keep recovery media available. No stable image is available.

[PC test guide](INSTALL.md) · [Build instructions](BUILD.md) · [Installed packages](docs/debian-packages.tsv) · [ISO checksum](docs/sysvoid-os-0.4.0-beta.4-amd64.iso.sha256)

## Dual boot with Windows

Beta 4 supports two UEFI storage plans. Read the [installation guide](INSTALL.md#prepare-windows-first) before changing a disk.

* **Alongside Windows** uses the largest contiguous unallocated region of at least 32 GiB on a supported Windows GPT drive. Prepare that space in Windows. Existing partitions stay in place, including Windows Recovery and the original EFI partition. Encrypted or unsupported layouts require a separate drive.
* **Blank drive** creates a new GPT on an empty internal disk. Windows may remain connected or be reconnected after installation.

![Same-drive storage plan](docs/setup.png)

Setup creates a dedicated EFI partition and Linux root, then registers a sysVoid OS firmware entry. The themed selector checks for Windows Boot Manager and its boot configuration store at every startup. Select Windows with the arrow keys and Enter, or wait ten seconds for sysVoid OS.

![Installed OS selector with Windows Boot Manager selected](docs/selector.png)

![Start on the installed desktop](docs/start.png)

## What's in the image

- The boot selector offers Try, Install, Diagnostics and Restart. Setup checks UEFI, the live medium, storage and display adapters. Calamares installs a local account, an EFI system partition and an ext4 root.
- Setup offers an offline NVIDIA 620.70.10 open kernel module build on NVIDIA hardware. With Secure Boot enabled it presents a one-time code for local key enrollment. The standard graphics path uses the signed distribution kernel without requesting a user key.
- The desktop has a centered taskbar, Start search and four backgrounds that follow local time. Settings includes thirteen categories, search, display and sound controls, Bluetooth, network connections, wallpaper selection, graphics and Secure Boot status, gaming tools and software updates. Many detailed controls open their KDE modules.
- Gaming Center reads the default Steam library and generates GameMode and MangoHud launch options. Steam is a download link until installed. Windows Mode opens Virtual Machine Manager. Supply your own Windows installation media and license.
- Applications include Dolphin, KMail, KOrganizer, Chromium, Konsole, Kate, LibreOffice, Elisa and Haruna. These are upstream apps. Custom equivalents, integrated Windows app installation, performance history and automated game compatibility checks remain open work.
- The build uses Debian sid and experimental, Linux 7.4-1~exp1, Plasma 6.8.4, Calamares 3.4.3, Qt 6.11.2 and Python 3.15.3. Debian's system Python is separate. The kernel and NVIDIA compatibility changes are experimental.

| Boot selector | Storage and graphics |
| --- | --- |
| ![Boot selector](docs/boot.png) | ![Setup](docs/setup.png) |
| Settings | Gaming |
| ![Settings home](docs/settings.png) | ![Gaming](docs/gaming.png) |
| Installer | Completed installation |
| ![Calamares](docs/installer.png) | ![All done](docs/install-result.png) |

## Verification on December 26, 2026

Beta 4 was installed under OVMF Secure Boot with a synthetic 48 GiB Windows-style disk. It contained Microsoft's signed EFI loader, a placeholder BCD, an MSR, an NTFS volume and a recovery partition. The installer created separate sysVoid OS partitions in the gap before recovery. [The installed system](docs/shared-boot.png) mounted its own EFI and root partitions. The original GPT entries and all four partition hashes matched. Selecting Windows reached Microsoft's loader, which reported the expected invalid placeholder BCD. The test did not include a working Windows installation.

With [two writable drives](docs/two-drives.png), installation on the [blank SSD](docs/blank.png) left the entire Windows disk byte-for-byte unchanged. Both layouts booted to sysVoid OS sign-in without the USB. Setup [refused a disk with too little unallocated space](docs/no-room.png), and the refused disk matched its original image. See [storage comparisons](docs/storage-tests.txt) and [test procedure](BUILD.md#storage-test-fixtures). Real Windows startup, BitLocker recovery behavior and physical firmware compatibility remain unverified.

### Earlier Beta 3 checks

Beta 3 was installed on a fresh virtual disk. A second read-only GPT test disk contained a signed Microsoft EFI boot manager and a placeholder BCD file. The menu appeared with both OS choices. Selecting Windows launched Microsoft's loader, which stopped at the expected invalid BCD error. The test disk checksum was unchanged. With the second disk removed the [Windows entry disappeared](docs/single-os.png). Full Windows startup and physical hardware remain unverified.

### Earlier Beta 2 checks

The test environment used QEMU/KVM, OVMF Secure Boot, an emulated USB stick, a blank 80 GiB VirtIO disk and no network. The test covered installation, boot without the USB, local sign-in and desktop launch. [Installed system checks](docs/verified.png) show the kernel, Secure Boot, mounted filesystems and service status.

A separate test image simulated NVIDIA detection in the two setup executables. The driver packages, DKMS compilation, signing, firmware request, one-time code, MOK Manager enrollment and reboot used the actual software. [The guest reported the installed module and enrolled key](docs/mok.png). Module insertion reached hardware detection and returned no device. Graphics acceleration and physical firmware behavior have not been verified. The simulated adapter is absent from the candidate ISO.

The final image also opened [Mail account setup](docs/installed-mail.png) and [blocked a previously partitioned disk](docs/guard.png). No email account was connected. The VM tests did not exercise network services.

## Channels

[Beta](https://github.com/MrPJRuiz/sysvoid-os/tree/beta) tracks test builds. Main mirrors the current beta source. [Stable](https://github.com/MrPJRuiz/sysvoid-os/tree/stable) is reserved for validated releases. These are Git branches. Discover manages distribution packages. There is no signed sysVoid OS channel upgrade service yet.

Before promotion, test multiple real PCs, display outputs, Wi-Fi, audio, suspend, GPU workloads and kernel updates. Measure performance on the intended hardware before making speed claims.
