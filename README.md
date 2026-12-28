# sysVoid OS

A Linux desktop for gaming, work and local control. The goal is a fast, familiar desktop with one place to manage graphics, games, applications and Windows virtualization. The session, Start menu, setup checks, provisioning and Settings are new C++20 and Qt code. The earlier desktop supplied visual and navigation references and artwork only. Beta 44 contains no Prism OS or WildOS application code.

**0.5.0 Beta 44 includes NVIDIA 620.85.02 for offline setup, Vulkan loader 1.4.372 for 64-bit and 32-bit apps, and mokutil 0.7.3.** Start with a live USB on a spare x86-64 UEFI machine. Back up your files and keep recovery media available. No stable image is available.

[PC test guide](INSTALL.md) · [Build instructions](BUILD.md) · [Installed packages](docs/debian-packages.tsv) · [ISO checksum](docs/sysvoid-os-0.5.0-beta.44-amd64.iso.sha256)

[Beta 44 release and validation](docs/beta44.md) · [Advanced Settings checklist](docs/beta36-settings.md)

[Beta 35 Settings and test results](docs/beta35.md) cover display previews, device controls, personalization, package updates and offline installations.

[Beta 34 Settings and test results](docs/beta34.md) describe embedded controls, page coverage and differences from the reference desktop.

[Beta 33 performance and desktop defaults](docs/beta33.md) cover adaptive caching, compressed swap, indexing, GameBoost and the My Computer shortcut.

[Beta 32 performance results](docs/beta32.md) cover app startup, idle activity and the low-memory VM trial.

[Beta 31 display tests](docs/beta31.md) cover 1080p, 1440p, 4K and fractional icon scaling.

[Beta 30 Settings and test results](docs/beta30.md) cover navigation, Hardware Center and device controls.

[Beta 29 setup and test results](docs/beta29.md) cover first sign-in, NVIDIA driver key enrollment and Windows coexistence.

[Beta 28 features and test results](docs/beta28.md) cover GameBoost, graphics recovery, performance tuning, devices and desktop changes.

[Compare the software and versions with Prism OS](docs/software-comparison.md)

## Settings

In **Personalization → Appearance**, choose **Local sunrise & sunset** and select a nearby city or enter latitude and longitude. The calculation runs offline using the system time zone. **Fixed times** restores manual scheduling. See [Beta 44 changes](docs/beta44.md).


Open **Settings → System → About this PC** to view hardware, refresh readings and export a report. Scroll down on **About this PC** for the USB and PCI lists.

## Software Store

Open **Start → Software Store** or type an app name in Start and choose **Search Store**. Software Store uses a customized KDE Discover frontend. It searches Debian and Flathub together. Each result shows its source. You can browse saved listings offline, see My apps or change Software sources. Check the source and permissions before installing. The live image contains both catalogs. Refresh them online for current versions and availability. Downloads and missing dependencies generally require internet access.

- Double-click a trusted .deb file in File Explorer. Review the package in Software Store and choose Install. PackageKit asks for authorization and uses APT to resolve available dependencies. Packages for other distributions or incompatible releases may fail.
- Open a trusted x86-64 Type 2 .AppImage and choose Add to Start. This copies it into your account and creates a launcher without executing it. AppImages run with your user permissions. Manage copies under **Settings → Apps → Installed apps → AppImages**. Add a newer file with the same name to replace it.
- Use **Settings → Updates & recovery → Software updates** to review updates or enable automatic updates. Automatic updates start off and cover supported system packages as well as apps. Some changes may require authorization or a restart. Standalone AppImages need manual replacement.

[Software Store home](docs/store.png) · [Start menu](docs/start.png) · [Store search](docs/store-search.png) · [Night theme](docs/store-night.png) · [Apps settings](docs/apps.png) · [Add an AppImage](docs/add-appimage.png)

## First sign-in

US English, a US keyboard, US dollar amounts and a 12-hour clock are the defaults. The installer starts in America/New_York. Choose a different location or keyboard during setup if needed.

Gaming Setup defaults to Easy Anti-Cheat, Steam with 32-bit support, and GE-Proton 11-20. Click **Install** and approve one administrator prompt. Select **Hide** to minimize the progress window. Uncheck Steam to keep only the local 32-bit libraries.

The OS installer stays offline. After sign-in, Gaming Setup installs local packages, downloads Epic’s Linux installer, verifies its pinned SHA-256 and checks service access for the account that launched setup. Steam and GE-Proton downloads run as the desktop user. The [Proton runtime request](https://steamdb.info/app/1826330/) goes to Steam separately. Steam may require sign-in and confirmation. [Each game publisher must enable Proton support](https://partner.steamgames.com/doc/steamhardware/proton).

GE-Proton is optional. Setup verifies the 572 MiB archive before adding it to your Steam account’s local compatibility tools. If Steam was already running, exit it and reopen it. In a game’s **Properties → Compatibility**, choose **GE-Proton11-20-x86_64** if you need it. Steam supplies Linux Runtime 4 on demand. Setup preserves existing per-game compatibility choices.

Select **Remind me later** to ask again at the next login, or **Skip setup** to dismiss it. Reopen it from **Settings → Gaming → Gaming Setup**.

Under **Settings → Gaming**, select a GameBoost profile or enable MangoHud. GameBoost starts on in Automatic mode and MangoHud starts off. Saved choices take precedence. If Steam is open, choose **Steam → Exit**. The changes apply automatically, even after you close Settings. They take effect the next time you launch a game. Clear both boxes to remove the options added by sysVoid OS.

This feature targets the last signed-in account in the bundled Linux Steam client. It scans installed game manifests across Steam libraries after Steam exits and at sign-in. Custom launchers and conflicting manual settings are skipped. Before each change, the helper saves the previous localconfig.vdf as localconfig.vdf.sysvoid-backup in the same directory. Keep Steam closed if restoring a backup. Separate Flatpak installations are outside its scope.

![Gaming Setup with GE-Proton selected](docs/welcome.png)

## Dual boot with Windows

Setup lets you choose space in GiB using a slider or numeric field. Read the [installation guide](INSTALL.md#prepare-windows-first) before changing a disk.

* **Unallocated space** uses a contiguous gap of at least 32 GiB. Existing partitions keep their sizes.
* **Shrink Windows** uses any adjacent gap first and takes the remaining space from the end of an eligible NTFS system volume. Review the before and after sizes and [confirm the change](docs/resize-confirm.png). Resizing carries a risk of data loss. Only proceed with a verified backup. BitLocker, hibernation and unsupported layouts block this operation.
* **Blank drive** creates a new GPT on an empty internal disk. Windows may remain connected or be reconnected after installation.

![Same-drive storage plan](docs/resize.png)

Setup creates a dedicated EFI partition and Linux root, then registers a sysVoid OS firmware entry. The themed selector checks for Windows Boot Manager and its boot configuration store at every startup. Select Windows with the arrow keys and Enter, or wait ten seconds for sysVoid OS.

![Live USB boot selector](docs/lake-menu.png)

## Sign-in and desktop

The login screen follows the four local wallpaper times independently of personal desktop overrides and includes a local clock, account and password fields, larger text and power controls. The boot selector uses the moonlit lake at all hours and keeps GRUB’s vertical keyboard navigation.

The sign-in screen uses the Manrope wordmark and an Inter Display clock. A large white time sits above the weekday and date. New Plasma panels use a compact 12-hour clock over the US date. Click it to open the [calendar](docs/clock.png). Existing panel customizations are preserved. When a connection is available before sign-in, the greeter requests local conditions from [wttr.in](https://github.com/chubin/wttr.in) over HTTPS. The service sees the public IP and estimates the city. VPNs can change the result. The greeter sends no account names, passwords or GPS coordinates. US locations use °F and other locations use °C.

The lookup runs independently of authentication. It times out after six seconds, hides unavailable weather, retries after two minutes and refreshes successful results every 15 minutes. To turn it off, set `Weather=false` under `[General]` in `/usr/share/sddm/themes/sysvoid/theme.conf.user` before the next sign-in screen. The installer stays offline.

| Day | Night |
| --- | --- |
| ![Daytime login in SDDM test mode](docs/login.png) | ![Nighttime login in SDDM test mode](docs/login-night.png) |

Chromium 159 is bundled as a system Flatpak with its runtime and handles HTTP, HTTPS and HTML files. The Recycle Bin switches between the empty and full designs from the [desktop icon set](artwork/icons/SOURCES.md).

## Remote access

[View the SSH and SFTP setup wizard](docs/ssh-setup.png)

Open **Settings → Network → SSH & SFTP** or use **Network and internet**. OpenSSH 10.6p2 and its SFTP client and server ship on the image. Incoming access is off by default and unavailable on the live USB.

1. Choose shell and file transfers, SFTP only or shell only. Import an Ed25519 public key from the connecting device or select your existing account password. Never move the private key.
2. Confirm a trusted private IPv4 network and port. Access is limited to the current local account and the selected profile and subnet. Leave startup off to stop at reboot. Disable access before changing locations, particularly with reusable wired profiles.
3. Review the settings and approve the administrator prompt. Copy the command for the other device and compare the host fingerprint before accepting the connection.

File-only access disables shell commands and forwarding, but uses the account's normal filesystem permissions. It does not restrict files to the home folder. Shell users can transfer data even when SFTP is disabled. Reconfiguring replaces the previous account and key. Disable access to stop listening and remove the saved authorization.

## File Explorer

Open Files from Start or the taskbar for Quick access and recent files. The sidebar links to your home folder, common locations, mounted drives and the Recycle Bin. Use Ctrl+T to add a tab, Ctrl+W to close it and Ctrl+L to enter a path. Search filters the current listing. Dolphin remains available for advanced file operations.

The Explorer interface is new C++ and Qt code built on KDE's KIO file widgets. The Prism Files screenshot served as a visual reference.

| Day | Night |
| --- | --- |
| ![Explorer in daylight](docs/explorer-day.png) | ![Explorer at night](docs/explorer-night.png) |

## Appearance

![sysVoid wolf in day and night colors](docs/wolf.png)

The boot selector, installer, sign-in screen and Start menu share the same [wolf artwork](artwork/icons/start.svg). Night mode lightens the outer fur for contrast.

The realistic alpine lake is the default. The desktop and login screen use fixed local times. Open **Settings → Personalization → Appearance** to choose any one scene or return to Automatic. Turning off **Automatic theme** keeps the current desktop scene.

| Sunrise · 5 AM | Day · 7 AM | Sunset · 5 PM | Night · 7 PM |
| --- | --- | --- | --- |
| ![Sunrise](artwork/dawn.png) | ![Day](artwork/day.png) | ![Sunset](artwork/sunset.png) | ![Night](artwork/night.png) |

The wolf Start icon, pinned apps, Settings and Plasma colors switch to Day at 7 AM and Night at 7 PM. Day uses the original desktop and app icon colors. Night brightens the midtones while retaining each icon’s hue. KDE apps inherit the desktop palette. GTK apps can use Breeze and the system preference. Apps with custom interfaces, web pages and document colors can differ.

![Daytime Start menu](docs/start.png)

![Nighttime desktop](docs/night.png)



## What's in the image

- The boot selector offers Try, Install, Diagnostics and Restart. Setup checks UEFI, the live medium, storage and display adapters. Calamares installs a local account, an EFI system partition and an ext4 root.
- Setup offers an offline NVIDIA 620.85.02 open kernel module build on NVIDIA hardware. With Secure Boot enabled it presents a one-time code for local key enrollment. The standard graphics path uses the signed distribution kernel without requesting a user key.
- The desktop has a centered taskbar, Start search and two coordinated themes that follow local time. Settings includes thirteen categories, search, display and sound controls, Bluetooth, network connections, wallpaper selection, graphics and Secure Boot status, gaming tools and software updates. Many detailed controls open their KDE modules.
- The [Gaming page](docs/gaming28.png) opens Gaming Setup or launches Steam when installed. It reads the default Steam library and automatically applies selected performance options. Windows Mode opens Virtual Machine Manager. Supply your own Windows installation media and license.
- Applications include Dolphin, KMail, KOrganizer, Chromium, Konsole, Kate, LibreOffice, Elisa and Haruna. These are upstream apps. Custom equivalents, integrated Windows app installation, performance history and automated game compatibility checks remain open work.
- The build uses Debian sid and experimental, Linux 7.4-1~exp1, Plasma 6.8.4, Calamares 3.4.3, Qt 6.12.1 (distribution libraries 6.11.2) and Python 3.15.3. Debian's system Python is separate. The kernel and NVIDIA compatibility changes are experimental.

| Boot selector | Storage and graphics |
| --- | --- |
| ![Boot selector](docs/boot.png) | ![Setup](docs/target.png) |
| Settings | Gaming |
| ![Settings home](docs/settings.png) | ![Gaming](docs/gaming28.png) |
| Installer | Completed installation |
| ![Calamares](docs/installer.png) | ![All done](docs/install-result.png) |

[View Personalization and the automatic theme switch](docs/personalization.png)

## Verification on December 26, 2026

The [realistic wallpaper edition](docs/sysvoid-os-0.5.0-beta.27-realistic-amd64.iso.sha256) repackages Beta 27 with rebuilt desktop applications, new artwork and an updated greeter. The package list matched Beta 27. All three native tests and the theme, Files, Store and media checks passed. A Secure Boot live VM displayed the moonlit menu and all four desktop scenes when its clock changed. SDDM test mode displayed each matching background. The installation tests below used the original Beta 27 image.

[Beta 27 test results](docs/beta27.md) cover the [remaining 67 source projects](docs/beta27-review.tsv), coordinated library changes and installer tests.

[Beta 26 test results](docs/beta26.md) cover the 46 source updates and the [review of all 113 candidates](docs/beta26-review.tsv).

[Beta 25 results and known version gaps](docs/beta25.md) cover three offline Secure Boot installations, MOK enrollment, the Windows boot selector and NTFS preservation checks. The test environment simulated NVIDIA detection and Windows partitions. Real hardware and Windows sign-in are still pending.

Beta 24 installed offline on a blank 80 GiB QEMU disk with Secure Boot enabled and no network device. The test temporarily simulated an NVIDIA PCI vendor ID inside the live guest. The installer built and signed the driver on Linux 7.4. MokManager accepted the one-time code and [mokutil confirmed enrollment after reboot](docs/mok24.png). The signed module reached hardware detection and reported no GPU. The installed system also accepted the 32-bit NVIDIA libraries offline. Both Vulkan loader architectures enumerated a Mesa software device in isolated tests.

The Beta 24 ISO shortens the enrollment instructions and disables an unused live-console generator. It was boot-tested and its provisioning executable, mokutil, Vulkan loader and offline package manifests were checked against the installation test. Physical NVIDIA acceleration, monitor outputs and motherboard firmware remain unverified.

Beta 23 booted from virtual USB in a Secure Boot VM. The GE-Proton installer downloaded the official x86-64 release as a non-root test user, verified its checksum, extracted the tool and checked the runtime requirement. Offline tests checked interrupted setup and existing files. A signed-in Steam game launch and runtime download remain untested.

Beta 22 booted from virtual USB in a Secure Boot VM. Software Store opened from Start without blocking offline browsing. A Firefox search returned Debian and Flathub listings. The open store changed from Day to Night. The compact clock opened the Plasma calendar. SDDM test mode rendered both sign-in themes. A complete online app installation and physical hardware were not tested for this build.

Beta 21 booted from virtual USB in a Secure Boot VM. A Start search returned Debian and Flathub results offline. Double-clicking a local Debian package reached the administrator prompt. The automatic update preference persisted. A Type 2 test AppImage launched KCalc from Start and disappeared from search after removal. A disposable overlay installed a test Debian package and its missing dependency through APT and installed a signed Flathub theme extension. A complete graphical installation with administrator credentials and a scheduled unattended upgrade remain untested.

Beta 20 booted from virtual USB in a Secure Boot VM. A fresh profile showed GameMode on and MangoHud off. Changing both and reopening Gaming retained the new choices. The packaged helper applied GameMode alone in a simulated Steam library without a preexisting settings file. A signed-in game launch remains untested.

Beta 19 booted from virtual USB in a Secure Boot VM. Both checkboxes saved their state and displayed sign-in guidance without Steam. A separate temporary profile with simulated Steam files and a stand-in client process verified deferred updates, switching tools and restoring the original arguments. A signed-in client and actual game launch remain untested.

Beta 18 booted from virtual USB in a Secure Boot VM. The Gaming page fit at 1280 x 800. Tab and Space toggled both performance options and activated Copy launch options. An offscreen Qt test used stand-in launchers and sample Steam manifests to verify setup, installed controls, library deduplication and all four launch option combinations. Starting a real Steam game remains untested.

Beta 17 booted from virtual USB with Secure Boot enabled. Searching for Gaming Setup returned a single Gaming Center entry. Opening setup displayed the live session reminder. An offscreen Qt test used stand-in launchers to check both Steam states and copied launch options. Launching the actual Steam client was not tested in this build.

Beta 16 booted from a virtual USB drive in a Secure Boot VM. All 13 sidebar sections fit at 1280 x 800. Switching from Day to Night refreshed the icons in Settings. The build checks rendered [58 distinct icons in each theme](docs/settings-icons.png).

Beta 15 installed offline in a Secure Boot VM. The installed session showed the smaller Start menu and the working Personalization switch. Testing found a public-key file permission issue. The corrected helper and wizard were installed in the test VM and included in the rebuilt ISO. Key login, SFTP upload and download with byte comparison, startup after reboot, rejection of shell commands in file-only mode and disabling access were checked on an isolated virtual network. Password sign-in and physical network changes remain untested.

Beta 13 live USB tests covered launching Explorer from the taskbar, navigating Quick access, creating a folder, moving it to the Recycle Bin and restoring it. The build also checks the default directory handler and starts Explorer with multiple locations offline.

Beta 12 live USB testing in a Secure Boot VM covered both icon themes, the Start menu, new folders in Dolphin and the Recycle Bin switching from empty to full.

Beta 11 installed offline in a Secure Boot VM. With networking enabled after installation, all three choices appeared selected. One administrator prompt installed the libraries and launcher. Steam downloaded its client with the runtime request on its command line. The final Steam menu label was tested separately, then included in the rebuilt ISO. Runtime completion and gameplay remain unverified.

Beta 10 installed from virtual USB on a blank 80 GiB disk with UEFI Secure Boot and networking disabled. The login and taskbar clocks displayed PM. Gaming Setup appeared on first sign-in, installed 32-bit libraries and then opened the Steam installer on a second run. Separate offline package tests covered both standard and NVIDIA configurations. Physical GPU operation, Steam sign-in and game compatibility remain untested.

Beta 9 booted from virtual USB to the live desktop in a Secure Boot VM. The SDDM test greeter displayed the correct 12-hour time and AM/PM marker in 72 cases across all 24 hours, including noon and midnight.

Beta 8 completed an offline installation and signed in from the installed disk in a Secure Boot VM. One virtual USB boot returned an unsupported image error before GRUB. Five fresh VMs reached GRUB using the same ISO. The cause remains unknown. SDDM test mode showed live weather over HTTPS and hid it with network access or weather disabled.

Beta 7 installed from virtual USB to a blank 80 GiB disk in a UEFI Secure Boot VM with no network adapter. The installed system booted and accepted login in both themes. A read-only synthetic second disk populated the Windows entry and its SHA-256 stayed unchanged. This checks menu detection only. The placeholder loader cannot test Windows sign-in. Chromium launched and the Recycle Bin switched icons after moving and emptying a test file.

Beta 7 uses a separate network namespace for Calamares and its child processes. A disposable offline target installed all 51 NVIDIA packages, built and signed the 7.4 modules and generated an initramfs. GPU output and physical MOK enrollment remain unverified.

Beta 6 was built and tested as a live USB in a UEFI virtual machine. Switching to Night updated the panel, launcher and Settings. Re-enabling Automatic at 18:32 switched the open Files window from [Night](docs/files-night.png) to [Day](docs/files-day.png) without restarting it. The build checks all 24 hours of the theme schedule, the storage policy and the Plasma Day → Night → Day settings. This theme build has not been through another full installation test. The storage results below apply to Beta 5.

[Beta 5 booted](docs/resize-boot.png) under UEFI Secure Boot on a synthetic GPT disk with a real NTFS filesystem and placeholder Windows files. A 40 GiB allocation reduced NTFS from 112 to 72 GiB. The rehearsal identified 63,485 clusters requiring relocation. After installation the [hashes of all six test files matched](docs/resize-tests.txt), including a file spanning the removed region. Other existing partitions were unchanged. Setup [blocked a volume scheduled for checking](docs/dirty.png) without changing the disk image. Real Windows login, post-resize disk checking and physical hardware remain unverified.

### Earlier Beta 4 checks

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
