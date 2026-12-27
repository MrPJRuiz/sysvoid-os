# sysVoid OS Beta 42

The [UEFI test image](sysvoid-os-0.5.0-beta.42-amd64.iso.sha256) is 4,877,635,584 bytes. Follow the [PC test guide](../INSTALL.md) on a spare machine. The [package list](debian-packages.tsv) shows what is installed.

## Six library migrations

| Removed | What changed |
| --- | --- |
| Box2D 2.4 | LibreOffice Impress uses the Box2D 3.2 chain point count and updated mass calculation API. |
| Poppler 166 | LibreOffice's PDF importer uses Poppler 167. |
| Boost 1.92 | LibreOffice core uses Boost Locale 1.93. The old locale and thread libraries are gone. |
| XML Security 10312 | LibreOffice core uses XML Security 10313 with NSS. The obsolete core, NSS and OpenSSL packages are gone. |
| libdisplay-info 3 | Rebuilt KWin and the Mesa Vulkan drivers for libdisplay-info 4, including the i386 drivers in the offline bundle. |
| Nettle 8 and Hogweed 6 | Rebuilt GnuTLS for both architectures, plus libarchive, curl, OpenConnect, dnsmasq, SRT and Xorg. The package verifier uses Sequoia's OpenSSL backend. The old Rust Nettle bindings failed to compile with Nettle 4. Updated QEMU dependency metadata after checking its binaries for direct references. |

The image retains ICU 78 alongside 79. The [consumer inventory](beta42-icu.tsv) identifies 35 binaries in 30 packages still using ICU 78, including the Qt runtime, Qt WebEngine, installer modules and office filters. Removing it would break startup for dependent programs.

## Tests

The [test report](beta42-tests.txt) covers the staged image and virtual installations. The PDF test writes a document, imports the PDF with both Draw and Impress, exports the slides and checks the resulting text. The TLS check uses a temporary certificate in a network namespace with loopback only. The package verifier accepted a signed Debian release file and rejected the same file after a change to its Origin field.

The libRIST network tests recorded 110 passes, 11 expected failures, four skips and zero unexpected failures. The five libarchive suites passed after making Nettle 4 available to the unprivileged test helpers. The GnuTLS curl build reported 1,826 successful tests. The NFS client mounted an isolated memory-backed NFSv4 share, created and removed a directory, and unmounted it.

PMDK recorded 55 passes and 24 skips. The tmpfs simulator lacks a hardware shutdown counter. Tests 5, 6 and 7 of pmem_deep_persist passed in both debug and release builds with shutdown tracking disabled for the simulation only. This setting is absent from the shipped runtime. DAX and CXL hardware remain unverified.

## Installation and recovery

The installation tests used three disconnected QEMU guests with Secure Boot and synthetic Windows layouts. All reached the boot selector and login screen with an unencrypted ext4 root. The separate Windows disk matched byte for byte. Installing into existing free space preserved the Windows partition hashes. Shrinking the synthetic Windows partition to allocate 40 GiB preserved the six test file hashes. The resized NTFS volume was dirty and the check required forced reads with ntfscat. These tests do not establish that a real Windows installation boots or passes its filesystem checks after resizing.

Settings opened in the shared-drive guest. The Steam launcher and 32-bit libraries installed offline. The separate-drive guest built the NVIDIA 620.85.02 module in test mode, displayed the MOK countdown and enrolled the key. After reboot, Secure Boot remained enabled and mokutil confirmed enrollment. Actual NVIDIA acceleration, game launches and Windows startup require physical testing.
