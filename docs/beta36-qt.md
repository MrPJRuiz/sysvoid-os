# Qt migration lab for Beta 36

See the [Beta 36 release report](beta36.md) for the subsequent ISO and validation results. This document describes the earlier baseline.

This is a test build, not installation media. The starting point was the local [Beta 35 ISO](beta35.md). Its system libraries and SHA-256 remain unchanged. The experimental archive is in `out/sysvoid-qt-6.12.1-lab-amd64.tar.zst`. It contains an isolated /opt/qt36 tree and no bootloader. Do not install it over a desktop or export its library paths system-wide.

## What changed

- Built the sysVoid targets against [Qt 6.12.1](https://download.qt.io/official_releases/qt/6.12/6.12.1/) using upstream Linux SDK modules. Built Qt Location from source after the 6.11 plugin failed to load in the time-zone selector. WebEngine and PDF remain on the distribution's independent 6.140.1 release line.
- Rebuilt KWin 6.8.4, libkwin and the Plasma Workspace 6.8.4 application menu plugin with the matching private headers. Included the matching qtpaths6 tool and Qt plugins.
- Changed the sysVoid module host to reuse a layout installed by the editor. Twelve duplicate-layout warnings disappeared. Both the distribution Qt build and the new Qt build passed the five CTest cases and 13-section, 70-page navigation test.
- The [module results](beta36-module-probes.tsv) compare unloaded test sessions in the extracted OS. All 59 modules launched on each build. Eight logged QML errors on both builds. Inspect the Flatpak permission editor, firewall, firmware security, mouse, network information, PCI, recent history and accounts in a logged-in session. Some warnings may occur during teardown. No settings were saved by these probes.

## Virtual machine

The [final Wayland run](beta36-wayland.txt) used QEMU/KVM, Linux 7.4, a disposable ext4 copy of Beta 35, a VirtIO GPU with software rendering and no network. A test user ran the rebuilt KWin with its DRM backend. Settings cleared LD_LIBRARY_PATH before launch. All 70 pages and 59 module probes returned success, KWin exited normally and the guest log showed no segmentation faults. The module report counts lines matching TypeError, ReferenceError, undefined symbol or Cannot load library. Eight modules still had diagnostics. An earlier virtual-output run had layer rendering failures. The DRM run did not reproduce them.

The VM booted a dedicated test service directly. This did not exercise installation, the login manager, a complete Plasma session or physical hardware.

The local archive SHA-256 is `59a0ef45dd1892d58f3474530c80d2eef23609da2c873a84a5eaf3e2bc26ac23`.

## Package review

The refreshed signed Debian sid, experimental and NVIDIA indexes matched the [Beta 35 inventory](beta35-versions.tsv) totals across 1,974 system and offline entries. 1,441 matched the highest repository version, 503 sorted higher, 26 had newer experimental builds and four had no exact name match. The configured package resolver offered zero upgrades. Flathub returned no updates. The newer experimental LibreOffice, GStreamer and lxml branches were left out. A repository comparison does not certify every upstream project.

[120 installed packages](beta36-qt-dependencies.tsv) depend on private Qt interfaces. Of those, 95 name Qt Base and 63 name Qt Declarative, with 38 in both sets. Replacing only the shared libraries produced unresolved symbols in 27 of 566 selected ELF files. The [changed paths and results](beta36-qt-loader.tsv) record how those paths resolved after rebuilding and selecting matching plugins. All 566 passed the second relocation check. The check covers selected packaged applications, shared objects and plugins, excluding libraries replaced directly by the SDK. It does not test every lazy-loaded dependency or hardware path.

## Reproduction and release boundary

In the disposable Debian builder use the existing project dependencies, Ninja, 7zip, chrpath and the sid and experimental source indexes. Use a fresh directory for every run.

```sh
bash build/qt612.sh /build/qt612-test
bash build/qt612-plasma.sh /build/qt612-test
```

The first script verifies the pinned [download hashes](../build/qt612.sha256). Set QT_ARCHIVES to an absolute local download cache to reuse verified archives. The second assembles the compositor components using the builder's package indexes. Its individual build commands were tested in the lab. Package availability may change as the repositories roll forward.

Run the staged components only in a disposable copy of the image. Keep the private library path scoped to the compositor. Clear LD_LIBRARY_PATH before starting clients. The sysVoid binaries have a relative library search path. Passing the compositor's environment through to system utilities caused kscreen-doctor and fontinst crashes in the VM.

Before promotion, package the runtime and rebuilt dependents as a coordinated upgrade with correct package metadata, test all QML imports and protocol plugins, verify the complete desktop and login path, and run the [settings checklist](beta36-settings.md). Rebuild the offline bundles and repeat Secure Boot, MOK, NVIDIA, same-disk, separate-disk and NTFS resize tests on the final ISO. No Beta 36 ISO was produced in this run.
