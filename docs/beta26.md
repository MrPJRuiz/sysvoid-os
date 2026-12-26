# sysVoid OS 0.5.0 Beta 26

December 26, 2026. This ISO is a candidate for a supervised test on spare hardware. [PC test guide](../INSTALL.md) and [SHA-256](sysvoid-os-0.5.0-beta.26-amd64.iso.sha256).

## Source review

Of the 113 projects flagged in the [Beta 25 audit](beta25-versions.tsv), 46 advanced and 67 stayed at their previous versions. The [review](beta26-review.tsv) records each decision. Some candidates failed builds or tests. Others were held after dependency or risk review without a full build. In particular, the Qt private ABI needs a coordinated migration and Calamares still links to libkpmcore13.

The [source pins](../build/refresh26.sources) cover upgrades including HarfBuzz 15.2.0, libarchive 3.8.12, libjpeg-turbo 3.2.2, PCRE2 10.50 and xdg-desktop-portal 1.22.2. The JPEG update only includes libjpeg62-turbo. Its native tests passed, while the separate JNI package failed symbol checks and was excluded. These local builds need continued maintenance. The ISO was assembled from the existing Beta 25 staging system. The combined recipe still needs a clean-container run.

## Offline gaming regression

The initial install test exposed a conflict between the 32-bit and 64-bit changelogs for PCRE2 and libunistring. Package resolution had passed, but dpkg rejected the differing files during unpacking. The build now copies the native documentation into both i386 packages. The new comparison in build/test-offline.sh failed on both original packages and passed on their replacements. All three installation scenarios were repeated from the corrected ISO.

On the installed shrink-test system, the offline installer configured steam-installer, libvulkan1:i386, nvidia-driver-libs:i386, libpcre2-8-0:i386 and libunistring5:i386. Both dpkg --audit and apt-get check were clean. The Steam client download, GE-Proton and online services were outside this offline test.

## Verification

- Compared 1,810 package entries with Beta 25. Exactly 60 of 1,647 [system packages](debian-packages.tsv) and three of 163 offline packages changed. The latter were libnice10 for amd64 and libpcre2-8-0 and libunistring5 for i386.
- All three CTest cases passed. Software Store, appearance switching, Files, graphics, offline provisioning, application versions and library checks passed. Checked 72 updated ELF files for missing dependencies.
- Matched the exported ISO hash to the builder image. Extracted the package status database and compared it with staging. Verified checksums for the Steam, compat32, NVIDIA and nv32 pools inside the ISO.
- Ran three QEMU/KVM installs from virtual USB under OVMF Secure Boot with no network adapter. All reached the installer completion screen.

| Disk test | Result after shutdown |
| --- | --- |
| Blank 80 GiB target with a second Windows-like disk | Byte comparison of the entire second disk passed. |
| 46 GiB free on a shared disk | GPT verified. The four existing partition entries and content hashes matched. |
| Allocate 40 GiB by shrinking NTFS from 112 to 72 GiB | GPT verified. EFI, MSR and Recovery matched. Only the Windows partition size changed among its properties. All six NTFS test files matched byte for byte. |

The [selector](selector26.png) reached Microsoft's signed Windows Boot Manager on both the separate-drive and free-space tests. The fixtures have placeholder boot configuration data, so Boot Manager stopped there. Full Windows startup, encrypted volumes and recovery remain untested.

The shrink test used a simulated NVIDIA vendor ID with a virtual GPU. After [MOK enrollment](mok26.png), the installed OS booted with Secure Boot enabled, the DKMS certificate enrolled, NVIDIA 620.85.02 installed and signed for 7.4-amd64, and zero failed system units. The module probe reported no NVIDIA device, as expected in this VM. Physical graphics, Vulkan rendering and real GPU workloads require hardware testing.
