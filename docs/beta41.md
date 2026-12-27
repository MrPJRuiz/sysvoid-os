# sysVoid OS Beta 41

The x86-64 UEFI test image is 4,868,075,520 bytes. Verify the [SHA-256](sysvoid-os-0.5.0-beta.41-amd64.iso.sha256) and read the [PC test guide](../INSTALL.md) before testing on a spare machine.

## The remaining 17 projects

The [decision table](beta41-review.tsv) covers every project held in Beta 40. The image includes the newer versions of 16 projects. Seven still need an older runtime for an existing application. The seventeenth alert compares a Debian subset to the entire firmware repository. All files shipped by firmware-linux-free were compared with the Linux firmware 20261224 payloads. The prebuilt xircom_pgs file differed, so it was rebuilt from that tree's source. The result matched the installed file. The Debian split package keeps its original version.

- Arrow and Parquet 27 use simdjson 5.5.0. Rebuilt liborcus loads both libraries.
- FFmpeg uses Codec2 1.3.0, PipeWire uses WebRTC audio processing 2.1, VLC uses libnfs 8.1.0 and mpv uses libdisplay-info 0.4.0. Updated dav1d to 1.6.0.
- CalendarCore uses libical 4.0.9. Itinerary and the Evolution address book load libphonenumber 9.0.46. Poppler 26.12.0 supplies the updated PDF utilities and wrappers. The Software Store, KMail and Okular now load Discount 3.
- The new phone library loads ICU 79 and Boost Thread 1.93. libRIST uses Nettle 4.0 and libpskc uses XMLSec 1.3.13. The Debian experimental archive supplied the selected ICU, libdisplay-info, Nettle and XMLSec runtime packages. No experimental repository was enabled on the installed PC by this upgrade.
- Box2D 3.2.0 is available to new consumers. LibreOffice's slideshow engine still uses 2.4.1. LibreOffice also requires older Boost, Poppler and XMLSec libraries. KWin and Mesa require the previous display library. Older ICU and Nettle libraries remain for Qt and other consumers. The Python 3.15.3 interpreter remains available alongside Debian's 3.14 default.
- Five Qt 6.12.1 libraries contained build paths with empty search entries. Launching from the distribution library directory could load an incompatible Qt DBus library. Removed the paths and three debug files. Directory-specific loader checks now run as part of the package tests.

## Version evidence

The [installed list](debian-packages.tsv) and [distribution comparison](beta41-versions.tsv) cover 1,860 installed packages and 169 offline package records. 1,251 matched and 733 were ahead of the comparable sid and NVIDIA versions. The other 45 had no comparable version in those indexes.

The [upstream scan](beta41-upstream.tsv) retains ten raw review signals. Seven cover the compatibility libraries listed above, including the separate boost1.93 and nettle4 source names. The other three concern the firmware subset, an unrelated libical timestamp and Debian's Python default. Repository comparisons cannot establish that every component is the newest upstream release.

This image was built by applying a [51-package transaction](../build/beta41.sha256) to a fresh extraction of the verified Beta 40 image. Nine superseded runtime packages were removed. The [build input hashes](beta41-inputs.sha256) cover selected source archives and packaging metadata. A complete bootstrap from rolling repositories remains unverified.

## Validation and limits

See the [test record](beta41-tests.txt). All 18 staged checks passed, including 939 updated objects, 1,239 Qt consumers and the retired-library scan of 6,303 files. All 59 KDE module probes succeeded. The 32-bit and 64-bit Vulkan tests used CPU rendering. A disconnected copy of the ISO installed the Steam launcher and 32-bit dependencies. Downloading the Steam client, Proton and games still requires internet access.

The configured Poppler suite passed 65 tests with upstream fixtures and CJK fonts. CalendarCore passed 510 tests with offscreen Qt. All 314 phone-number tests passed using upstream generated metadata. The Box2D tests and a 60-step simulation passed.

libRIST reported two packet-loss failures in the initial isolated network suite. Each subsequently passed three repetitions. The failures may be intermittent. PMDK passed 55 checks on ordinary storage with 24 skips. Three deep persistence tests failed when simulating persistent memory. An ordinary file mapping passed the sync and readback test. No DAX hardware was available. The NFS client initialized and closed but no server was available for share tests. Beta 40's CXL hardware and PAM policy review limitations still apply.

## Installation checks

Three disconnected QEMU guests used Secure Boot and synthetic Windows disks. One live USB guest initially reported a firmware boot error and reached the live desktop after a VM reset. All three installs completed, created unencrypted ext4 roots and displayed Windows Boot Manager in the boot selector. The separate disk compared byte for byte. Installing into free space preserved EFI, MSR, Windows and Recovery partition hashes. Shrinking NTFS by 40 GiB preserved all six test files and passed the partition table checks.

The resized NTFS volume was marked dirty. The verification tool read the files using ntfscat with the force flag. Real Windows startup and a Windows filesystem check are still required. The fixtures do not test BitLocker or establish safety on a physical Windows PC.

All three installed guests reached the login screen. Settings opened on the shared drive and the Steam launcher installed without networking. The separate drive VM built and signed the NVIDIA 620.85.02 module in offline driver test mode. After interactive MOK enrollment and reboot, Secure Boot remained enabled and mokutil confirmed enrollment. Both checked sessions had zero failed services. The virtual GPU cannot establish physical NVIDIA rendering or performance.
