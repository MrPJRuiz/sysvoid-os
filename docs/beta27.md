# sysVoid OS 0.5.0 Beta 27

December 26, 2026. [PC test guide](../INSTALL.md) · [ISO checksum](sysvoid-os-0.5.0-beta.27-amd64.iso.sha256)

## Review of the 67 outstanding projects

[Project decisions](beta27-review.tsv) · [Package changes](beta27-changes.tsv) · [Source pins](../build/ports27.sources)

Thirteen projects advanced to the stable versions identified in the prior audit. Fifty-four stayed on their existing versions. The review includes dependency and integration assessments. It does not imply that every rejected upgrade was compiled. For example, 90 staged packages declared a dependency on the exact Qt base private interface and 57 on the declarative interface at 6.11.2. Those groups overlap. The 16 Qt projects need to move with their consumers. The zlib entry refers to the remaining minizip component. Core zlib is already at 1.4.

| Upgrade | Compatibility work |
| --- | --- |
| KPMcore 26.12.0 | Rebuilt Calamares 3.4.3 against ABI 14. Use the explicit untranslated filesystem API for stable partition identifiers. |
| CFITSIO 4.8.0 and simdutf 9.6.0 | Linked Gwenview with CFITSIO 11 and rebuilt VTE with simdutf 40. |
| CoinUtils 2.11.13, Osi 0.108.12 and Clp 1.17.11 | Rebuilt Cgl, Cbc and CoinMP together. An integer problem returned the expected optimum of 6. |
| JBIG-KIT 2.2 | Used a separate library name and rebuilt TIFF to isolate the decoder layout change. Verified a lossless compressed TIFF round trip. |
| GTK 4.24.2 and malcontent 0.14.0 | Matched the icon cache tool to the offline Steam GTK packages. Checked the malcontent library exports and AccountsService dependency. |
| Highway 1.4.0, libtirpc 1.3.8, shared-mime-info 2.5.1 and fbdev 0.5.1 | Adjusted optimization for Highway, retained RPC symbol versions, pinned the MIME test input and preserved the framebuffer driver's Debian epoch. |

## Build and test coverage

- Discarded an initial build after storage errors. Rebuilt from a fresh Debian root on Linux storage, including the previous 46 updates, KDE, the Software Store and sysVoid executables. Used three disposable builders, reused verified input archives and retried individual stages after fixes. The combined single-container recipe still needs an independent run.
- Compared 1,647 installed and 163 offline package records against Beta 26. The 28 changed rows include four removed and four added package names. The only two offline changes were GTK packages for Steam.
- All three native sysVoid tests passed. Software Store, theme switching, Files, 32/64-bit software Vulkan, offline provisioning, application version and dependency tests passed. The new dependency scan detected eight old links before replacement and zero across 5,630 ELF files afterward. Checked all 37 Calamares modules for missing libraries.
- simdutf passed 95 tests. Highway passed 2,072 tests. JPEG passed 664. The two GTK runs had zero failures and 23 and 24 skips. Desktop portal passed 26 tests with its upstream document FUSE test skipped for a known race. The i386 libunistring run passed 647 with 35 skips. PCRE2 passed its three i386 test suites.
- Calamares passed 133 builder tests. The two additional device and hostname suites passed in the live Secure Boot VM. Debian's network and paste test exclusions remained in effect.
- Matched the packaged dpkg database to staging and verified the Steam, compat32, NVIDIA and nv32 checksums inside the ISO. The exported 4,453,888,000-byte file matched the builder's SHA-256, independently confirmed in Windows after resuming an interrupted transfer.


## Offline installation

All three installations booted from virtual USB under QEMU/KVM with OVMF Secure Boot enabled and no network adapter. They reached the Calamares completion screen.

| Test | Verification after shutdown |
| --- | --- |
| Separate 80 GiB target | A full comparison found the second Windows-like disk byte-identical. The new virtual disk passed qemu-img check. |
| Use 46 GiB of unallocated space | Verified GPT, the original partition entries and all four content hashes. The new partitions fit inside the free region. |
| Take 40 GiB from a 112 GiB NTFS volume | Verified GPT, the new 72 GiB size and unchanged remaining Windows partition properties. EFI, MSR, Recovery and six NTFS test files matched byte for byte. |

The [boot selector](selector27.png) launched the signed Microsoft Windows Boot Manager from both the separate and shared disks. The synthetic fixtures intentionally have placeholder BCD data. Boot Manager stopped with 0xc00000bb in both cases. A complete Windows boot, BitLocker, hardware firmware behavior and recovery from interrupted resizing remain unverified. Back up before repartitioning.

The shrink VM used a simulated NVIDIA vendor ID on a virtual GPU. After enrolling the one-time code in MOK Manager, the installed OS booted with Secure Boot enabled. [Installed-system checks](mok27.png) confirmed the enrolled key, the signed NVIDIA 620.85.02 DKMS module for 7.4-amd64 and zero failed units. Loading the module reported no NVIDIA device, as expected. Real GPU output, acceleration and performance still need hardware tests.

The offline gaming installer configured steam-installer, GTK 4.24.2, i386 Vulkan 1.4.372 and i386 NVIDIA libraries. Both dpkg --audit and apt-get check were clean. Downloading the Steam client and testing online services were outside the offline run.

Graphical sign-in reached the installed Plasma desktop and first-run Gaming Setup.
