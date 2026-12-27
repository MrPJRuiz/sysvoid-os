# sysVoid OS Beta 40

UEFI x86-64 test image, 4,857,679,872 bytes. Check the [SHA-256](sysvoid-os-0.5.0-beta.40-amd64.iso.sha256) before using a spare PC. Review the [installation guide](../INSTALL.md) first.

## Review of the 45 upstream alerts

The [decision table](beta40-review.tsv) records the previous versions, reported releases, installed versions and remaining work. Twenty-two source projects were updated, including the device-mapper binaries produced by LVM2 2.03.44. Five alerts describe other libraries or development series. Python 3.15.3 is installed alongside the default Debian Python 3.14.11 interpreter. **Seventeen projects remain on older builds.** Several would require rebuilding large sets of applications, and others failed tests or packaging. Upstream currency is incomplete.

The [upstream survey](beta40-upstream.tsv) flags 18 projects for review, including the default Python. Replaying the same alerts with corrected LVM and Xorg comparisons and development release classifications changed exactly six decisions. It records no alert for 644 projects, which gives no guarantee of freshness. The [distribution comparison](beta40-versions.tsv) covers 1,849 installed and 169 offline records. Of these, 27 local records have no matching candidate. None of the comparable package versions fell behind the Debian sid and NVIDIA indexes used here.

## Coordinated changes

- Updated Linux-PAM 1.7.4, Kerberos 1.22.5, [OpenLDAP 2.7.2](https://www.openldap.org/software/download/), sqv 1.6.0, libplist 2.9.1 and rdma-core 66.0. The [PAM release](https://github.com/linux-pam/linux-pam/releases/tag/v1.7.4) uses new upstream defaults. Older distribution patches that no longer applied need separate policy review before production use.
- Rebuilt libfido2 against libcbor 0.15.2 and Kup against libgit2 2.0.0 with llhttp 9.5.0. Rebuilt KDE OpenEXR image and thumbnail plugins for 3.5.5 and Akonadi Search consumers for Xapian 2.2.1.
- Rebuilt the FFmpeg device library and VLC camera plugin for libdc1394 2.2.7. Rebuilt libcdio-paranoia, mpv and Dragon Media Backend for libcdio 2.4.0. Corrected CUE first-track handling and verified a non-one first track. The test fixtures now reference their actual audio files.
- Updated Fontconfig 2.19.0, LuaJIT, libldac, libyuv, chardet 7.8.0 and Underscore 1.13.9. The LDAC and YUV revisions are dated snapshots from the distribution watch files. Z3 5.5.0 is matched across amd64 and the i386 gaming bundle.
- Updated ndctl runtime libraries to 86. Two CXL tests failed because the test kernel lacked the cxl_test mock module. The packaging rerun excluded the CXL suite. CXL behavior remains unverified.
- Repaired device-mapper initramfs generation and added a regression check for all four boot rules. Seven obsolete runtime packages were removed in the coordinated APT transaction.

## Test scope

See [test results](beta40-tests.txt), [installed packages](debian-packages.tsv) and the [50-package manifest](../build/beta40.sha256). This was a fresh extraction of the verified Beta 39 image with a local offline upgrade. A full source bootstrap of the distribution was not run. The system retains the prior sysVoid theme and Settings layout.

All 17 staged checks passed, including 1,239 Qt consumers, 532 updated ELF objects and the retired-library scan of 6,286 files. Both Vulkan loader architectures found a device. A separate extraction from the finished ISO passed the disconnected Steam launcher and 32-bit dependency test.

Three disconnected QEMU installations booted from unencrypted ext4 roots with Windows Boot Manager in the selector. The Windows fixtures are synthetic. The separate drive was byte-identical. Installation into free space preserved EFI, MSR, Windows and Recovery hashes. A 40 GiB shrink preserved the six fixture files and GPT checks passed. The resized NTFS volume was flagged dirty. Verification used read-only ntfscat with -f. A Windows disk check and real boot are still needed. No actual Windows installation, BitLocker volume or physical GPU was exercised.

The [source input hashes](beta40-inputs.sha256) include attempted upgrades that were rejected. Use the package manifest for what shipped. Local Beta40-inputs.tar.zst contains selected packaging records and build inputs.

All three VMs reached graphical login. Two displays initially appeared black and came up after switching consoles and waking the session. The cause is unconfirmed. Settings opened on the shared disk with Qt 6.12.1. The disconnected guest installed the Steam launcher and i386 Vulkan and Z3 libraries. The separate-disk guest built and signed the NVIDIA 620.85.02 module offline in driver test mode. After interactive MOK enrollment and reboot, Secure Boot remained enabled and mokutil confirmed enrollment. This checks signing and enrollment only.
