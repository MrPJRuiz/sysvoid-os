# sysVoid OS 0.5.0 Beta 25

December 26, 2026. This is a hardware test candidate. Use a spare PC or a restorable disk.

## Package review

The [system manifest](debian-packages.tsv) contains 1,647 packages. The four offline pools contain 163 packages, including 51 NVIDIA x86-64 and 19 NVIDIA i386 packages. The [Flatpak list](flatpak-packages.tsv) records the browser and its runtime separately. Compared with Beta 24, 378 system entries and 13 offline entries were added or changed.

| Area | Version in the image |
| --- | --- |
| Desktop | Plasma 6.8.4, KDE Frameworks 6.33.0, Qt 6.11.2 |
| Applications | Gear 26.12.0 including Dolphin, Kate, KMail, KOrganizer and Elisa |
| Browser and office | Chromium 159.0.8154.112, LibreOffice 26.8.4.1 |
| Boot and installer | Linux 7.4, Calamares 3.4.3, NTFS-3G 2026.12.17, mokutil 0.7.3 |
| Graphics | NVIDIA 620.85.02, EGL X11 1.0.7, EGL Wayland 2 1.0.3, Vulkan loader 1.4.372 |
| System | DKMS 3.5.2, QEMU 11.2.0, zlib 1.4, coreutils 9.13, iproute2 7.4.0, sed 4.10, gzip 1.15, file 5.48 |

The December 24 firmware refresh updates files in the Debian firmware packages and retains older Intel Wi-Fi files for compatibility. It does not install every file in the upstream archive.

### Limits of the version audit

The comparison used Debian sid, Debian experimental, the NVIDIA repository and upstream release reports. APT offered no pending distribution upgrades. The experimental LibreOffice 27.2 preview was deliberately replaced with the current stable series. The upstream comparison still flagged 113 source projects with potentially newer versions and 53 without a verified match. Reported versions may refer to a different branch or packaging convention. The audit counts exclude code embedded in third-party binaries.

Qt 6.12.1 requires a coordinated rebuild of components using Qt private interfaces. Calamares depends on libkpmcore.so.13, so this build retains KPMcore 26.04.0. The newer source produces ABI 14. Local packages reuse Debian packaging metadata. Some source fields retain the original packaging version. Check the installed binary version and build inputs when reviewing the [audit](beta25-versions.tsv).

The candidate was staged from the existing builder and tested as an ISO. A clean build of the consolidated scripts in a second empty container remains unverified. The local builds require ongoing maintenance until distribution packages supersede them.

## Verification on the final ISO

The signed boot components, DKMS configuration, mokutil and offline graphics packages were checked in the exported build. The installed package database matched staging. All four offline package pools passed their checksum checks. Scene boundaries, storage policy and Steam option tests passed, as did Store, theme, Files and login greeter tests. Both Vulkan loaders enumerated a Mesa software device.

Three KVM installs ran under UEFI Secure Boot with no network adapter. All three reached Calamares completion.

| Test | Result |
| --- | --- |
| Separate SSD | Installed to the blank 80 GiB target. The attached 48 GiB synthetic Windows disk compared byte-for-byte identical. |
| Existing free space | Installed into a 46 GiB gap. Original GPT entries and full EFI, MSR, Windows and Recovery partition hashes matched. |
| NTFS shrink | Allocated 40 GiB, reducing 112 GiB to 72 GiB. Verified the new boundaries, GPT, original EFI, MSR and Recovery partitions and six NTFS files, including a high-cluster file. |
| [Boot selector](selector25.png) | Offered sysVoid OS and Windows Boot Manager. Tested the Microsoft EFI handoff on both the separate and shared layouts. Boot Manager reported the expected invalid placeholder BCD. No real Windows session was tested. |
| [MOK enrollment](mok25.png) | Used a simulated NVIDIA vendor ID for installer detection. DKMS compiled and signed the actual driver offline. Enrolled the new key through MokManager, rebooted, confirmed Secure Boot and key enrollment, and signed in to Plasma. No failed system units were reported. |
| Offline gaming dependencies | Installed the Steam launcher package, 32-bit Vulkan and NVIDIA libraries. APT dependency checks and dpkg audit passed. The Steam client, GE-Proton and online game services still require internet access. |

The first test exposed DKMS skipping signing in a chroot. The image now explicitly enables signing and contains no pre-generated MOK pair. An earlier attempt also encountered a busy disk before making any changes. The current installer retries contention for up to five seconds and still requires exclusive access and a matching plan.

The synthetic fixtures used test files and placeholder boot data. The initial EFI stand-in was a copy of shim. The actual Microsoft boot manager was used only in private QA disk images. The NVIDIA module reached hardware detection and reported no GPU in the VM. Verify real graphics, Windows startup, BitLocker recovery and Windows filesystem health on backed-up test hardware before promotion.
