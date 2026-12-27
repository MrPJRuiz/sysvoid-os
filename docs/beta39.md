# sysVoid OS 0.5.0 Beta 39

UEFI x86-64 test image, 4,851,429,376 bytes. Verify the [SHA-256](sysvoid-os-0.5.0-beta.39-amd64.iso.sha256) and review the [PC test guide](../INSTALL.md) before using a spare machine. Keep a verified backup and Windows recovery keys.

## Update scope

Staged from the verified Beta 38 filesystem on December 27, 2026. The [54-package update set](../build/beta39.sha256) includes dependencies and replacements. The sysVoid Qt runtime was rebuilt separately. The [installed inventory](debian-packages.tsv) and [package comparison](beta39-versions.tsv) give individual versions.

- Rebuilt Qt Base 6.12.1 with the [Qt project patches](https://download.qt.io/official_releases/qt/6.12/) for CVE-2026-124650 and CVE-2026-134946, retaining the platform theme startup guard. The desktop uses [Plasma 6.8.4](https://download.kde.org/stable/plasma/). Both KDE control module tools now match Frameworks 6.33.0. KTextAddons is at 2.3.1, Skanpage and KSaneCore at 26.12.0.
- Aligned [GStreamer](https://gstreamer.freedesktop.org/) libraries and plugins with stable 1.28.10, replacing development packages. Synchronized bundled Steam dependencies with the desktop. Added missing GL dependencies and exported the event helper needed by the libcaca GL plugin.
- Updated NSS to 3.135, Mbed TLS to 3.6.8, oneTBB to 2023.3.0, Vulkan tools to 1.4.372, OpenRGB to 1.1, libwacom to 2.20.1 and 3cpio to 0.14.1. [Source receipts](beta39-sources.tsv) cover selected archives and Debian packaging inputs. KDE archive hashes are recorded separately in [kf.sha256](../build/kf.sha256).
- Offline APT transactions read local packages with empty source lists. Removing the download prohibition lets APT stage local files. First-run Steam client and Proton downloads still need internet. The offline OS installation includes NVIDIA 620.85.02.
- Retained Linux 7.4 (Debian experimental build), mokutil 0.7.3, Calamares 3.4.3, Chromium Flatpak 159.0.8154.112 and [LibreOffice 26.8.4](https://www.libreoffice.org/download/download-libreoffice/). [Python 3.15.3](https://www.python.org/downloads/) is installed alongside Debian's default 3.14.11 interpreter.

## Outstanding version differences

The snapshot compares 1,849 system and 169 bundled records with Debian sid and NVIDIA. No comparable record fell behind those indexes. Twenty system records have no corresponding candidate. Debian experimental is shown separately. Newer packaging revisions and pre-release builds can sort higher than a stable version.

The [upstream survey](beta39-upstream.tsv) covers 977 source names. It found 259 at or above the reported version, 644 with no alert, 11 prerelease signals, 18 Qt comparisons requiring separate review and 45 review signals. A missing alert does not prove currency. Some reported versions refer to a different project or a dated snapshot, including the 86vm signals for libxi and libpciaccess. Distribution Qt packages and the private runtime coexist.

Two upgrade trials were rejected. ndctl 86 could not complete the CXL mock-device tests in this builder. xmlsec1 1.3.13 changed the shared library name and needs coordinated consumer rebuilds, including LibreOffice and libpskc. Other candidates including Boost, ICU, PAM, Kerberos, Poppler and fontconfig remain on the tested stack. This build does not establish universal upstream currency or security coverage.

## Validation

[Recorded results](beta39-tests.txt) include 7 C++ tests, 13 Settings sections, 71 pages, 59 module probes, 1,268 Qt loader checks, 240 changed ELF targets, 6,285 checks for retired library dependencies and 16 compatibility suites. The suites ran again on the extracted SquashFS. A missing 32-bit linker input on the test host was restored before that full rerun. Application launches and module discovery alone cannot establish visual or behavioral parity on every advanced KDE page.

Source testing included 177 oneTBB and 140 Mbed TLS cases. The 3cpio LZ4 assertion compared decompressed contents to allow differences in compression output. libwacom used generated device metadata and skipped a Git-only test. NSS read a disposable profile created by the previous version. The previous version could also read the updated profile.

Three isolated QEMU/KVM guests with Secure Boot and no network completed installation. Each booted from disk to the sysVoid login screen with a Windows option in GRUB. The separate Windows fixture matched byte for byte. On the shared disk, EFI, MSR, Windows and Recovery hashes matched. The resize test assigned 40 GiB to sysVoid. GPT verified and six sampled files matched. NTFS was marked dirty after shrinking and required forced read-only extraction for verification. Windows startup, filesystem repair, BitLocker and real data recovery were not exercised. Do not use the shrink path on irreplaceable data.

The shared-disk guest opened Settings, showed zero failed system units and produced no segfault or KCrash matches in the boot journal. Steam launcher and i386 dependencies installed from local files both in an extracted image and in the running guest. The Steam client, Proton downloads and game sessions were not tested.

The separate-drive guest used the lab driver path with no network. DKMS built and signed NVIDIA 620.85.02. The firmware manager showed the extended countdown, accepted the test enrollment and rebooted. With Secure Boot enabled, mokutil recognized the enrolled DKMS certificate, modinfo showed the signed module, dpkg reported no pending repairs and systemd listed no failed system units. The VM had virtio graphics. Physical NVIDIA acceleration, display outputs and game performance remain untested.

The release used a staged rebuild. The local package replay passed after the Steam installation. The new Qt build cache invalidation logic was syntax checked only. A clean bootstrap of the entire distribution remains unverified.
