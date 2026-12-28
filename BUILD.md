# Build and test sysVoid OS Beta 45

The Beta 45 ISO was staged from the verified Beta 44 filesystem. The fresh bootstrap recipe includes the same upgrade stages. A full bootstrap from the rolling repositories has not been verified for this release.

The Qt stage requires the pinned SDK and source archives, the Debian development packages listed in `build/all.sh` and the experimental source index. It builds Qt Base with relocation reduction disabled and skips early theme changes until a platform theme exists. Plasma Shell, KWin and the application menu are built with the matching SDK. The local runtime package registers the system library path, diverts the selected binaries and retains the distribution files. Regenerate the package after Qt, Plasma or Haruna updates. Run `build/test-qt37.sh` and `python3 /work/build/test-qt-loader37.py` from the builder's staging directory with proc mounted in the root. Boot the ISO through SDDM and verify the Plasma session even when all command-line checks pass.

Use a dedicated disposable x86-64 Linux builder with Docker. The build mounts virtual filesystems in a chroot and needs a privileged container. Reserve at least 160 GiB for staging and another 16 GiB per test VM. This run used Debian under WSL2 and KVM.

## Beta 45 desktop

On a verified Beta 44 staging tree, compile this checkout with the CMake commands in `build/compile.sh` and run CTest. Skip its final install command for this incremental build. Apply `build/update43.sh` to install the packaged binaries against the pinned Qt runtime. Check the new package with `build/test-settings43.sh` in a private mount and network namespace. It exercises the real greeter helper on a temporary configuration and Steam recovery on a synthetic account. Run `bash /work/build/test-selector45.sh` and the other suites below, then `build/image.sh`, `build/test-media-graphics.sh` and `build/export.sh`. See [Beta 45 results](docs/beta45.md).

## Beta 42 inputs

Keep all previous input pools. Copy the 57 files listed in [the Beta 42 manifest](build/beta42.sha256) to `out/Beta42-packages/`. The update stage verifies the hashes, simulates the package changes without networking, checks removals against an explicit list and refreshes the Mesa and Steam bundles. The i386 packages stay in the offline bundles until requested.

Use the test order in `build/all.sh`. Pass the Beta 41 and 42 manifests to `test-updates40.sh` and the Beta 42 manifest to `test-updates41.sh`. The [release notes](docs/beta42.md) describe the ICU migration and test coverage. The local Beta42-inputs.tar.zst contains additional build scripts and logs, not a standalone source distribution.

## Beta 41 inputs

In addition to the earlier pools, keep the 51 packages in `out/Beta41-packages/` and check them against [the manifest](build/beta41.sha256). The offline upgrade simulates the transaction, rejects unexpected removals, retires nine obsolete libraries and checks package consistency. When running tests manually after this stage, pass `/work/build/beta41.sha256` to `test-updates40.sh` so that it checks the superseding versions. Run `test-updates41.sh` too.

The [release notes](docs/beta41.md) identify the remaining compatibility libraries. The local Beta41-inputs.tar.zst preserves selected sources, patches and packaging scripts for investigation. These scripts were run in a disposable builder and depend on its layout and previously prepared dependencies. The versioned binary pools are the inputs to the image recipe.

## Beta 40 inputs

Keep both the Beta 39 package folder below and the 50 files in `out/Beta40-packages/`. These are local build inputs outside Git. Use `build/beta40.sha256` to check the second folder. The local `out/Beta40-inputs.tar.zst` contains selected sources and packaging records for reference. The lab scripts expect an isolated builder with previous development trees. They are not an automated source bootstrap.

The Beta 40 stage checks the transaction against an explicit list of seven retired packages. It replaces the i386 Z3 package in the gaming cache and regenerates its checksums. The separate `test-updates40.sh` covers library loading, Python, device-mapper boot rules, local authentication, and the offline bundle. See the [release report](docs/beta40.md) for limitations.

## Beta 39 inputs

Keep the local `out/Beta39-packages/` folder with this build. Its 54 Debian packages are required by `build/update39.sh`. They are outside Git. The accompanying local archive `out/Beta39-inputs.tar.zst` preserves selected build inputs, packaging and lab scripts for reference. It is not an automated rebuild recipe. In the builder, run `(cd /work/out/Beta39-packages && sha256sum -c /work/build/beta39.sha256)`. The [source receipts](docs/beta39-sources.tsv) identify inputs for the local rebuilds. A checkout by itself cannot regenerate this binary set.

The GL plugin uses the libcaca event queue. The local libcaca build exports `_push_event` with default visibility in caca/caca_internals.h. It uses Debian's plugin configuration, omitting documentation from the architecture build. Package the kcmshell6 and kcmdesktopfilegenerator tools from the same 6.33.0 kcmutils build as the libraries. Keep the generator in /usr/libexec/kf6 for compatibility.

Run `bash /work/build/test-updates39.sh` after applying the updates. The test checks the installed versions, ELF relocations, Python extensions, settings discovery, Vulkan, boot archive and package consistency. The graphics test requires both 32-bit and 64-bit linker inputs in /build/graphics. The [release report](docs/beta39.md) distinguishes checks on the finished image from source build tests.

## Before each build

Refresh signed Debian and NVIDIA indexes, check Flathub for updates, and compare system and offline packages with current stable upstream releases. Recheck the source archives, firmware and driver bundles pinned under `build/` as well. Use the newest stable versions that pass dependency and compatibility checks. Record holds and unavailable version data alongside the ISO. Update and verify the hashes, package manifest, dependency checks and version assertions together when changing pins. Repeating a pinned build alone does not refresh upstream sources.

From the repository root in Bash, run the following commands.

```sh
docker run --name sysvoid-builder --privileged \
  -v "$PWD":/work -w /work debian:sid bash /work/build/all.sh
cd out
sha256sum -c sysvoid-os-0.5.0-beta.42-amd64.iso.sha256
```

Beta 42 builds the desktop and base updates inside the disposable container. The KDE stage installs its own development files in the builder. Keep these steps isolated from any workstation. The source digests in build/ pin the archives used by this build. If the Debian packaging templates or upstream inputs change, review them and rerun all tests. The version tests expect Chromium 159.0.8154.112 from Flathub. The system copy includes its offline runtime. Verify the [Flatpak manifest](docs/flatpak-packages.tsv) before using newer refs.

The performance stage runs after store integration. It installs the user indexing slice, the deferred startup target, the Software Store notifier launcher and the ZRAM sizing rule. The new desktop layout lives in build/theme.sh. To test it, use a new profile with no saved Plasma positions. See [Beta 33](docs/beta33.md) for the runtime checks.

The responsiveness stage changes new users’ Plasma animation speed and keeps the CUPS socket, pending-job trigger and printer target enabled. The corresponding offline test checks those triggers and exercises the Steam helper with a temporary user profile, including two atomic settings replacements.

The display stage resamples the four approved source PNGs onto centered 3840 × 2160 canvases with Lanczos filtering. Run this stage after CMake installation so the packaged images replace the lower-resolution source copies. The display test uses Qt inside the staged root to render both icon sets at five device scale factors and all four scenes at five aspect and resolution combinations.

The Settings stage adds KDE control modules, printing and scanning tools, and Kup file backup support. The staged tests check the Settings links, icon uniqueness, required modules, helper binaries and local print server configuration. To test interactively, start `sysvoid-settings --hardware` from a live session, expand a device, refresh the report and export it. Search for “drive health” to check the SMART module.

The Beta 26 stage reads build/refresh26.sources. Each row pins a source name, target version, upstream SHA-256, Debian source descriptor SHA-256 (where applicable) and upstream URL. The PCI database URL changes in place. Use a matching archived copy if the checksum changes. The stage builds native packages, checks shared libraries for removed exports and pairs PCRE2 and libunistring with i386 builds. Its comparison baseline is docs/beta25-versions.tsv. Beta 27 starts from a clean root. The test build ran the stages in parallel across three disposable builders and resumed individual stages after fixes. The single-command sequence above still needs an independent run.

The [Beta 27 sources](build/ports27.sources) pin additional upstream archives and Debian source descriptors. A dash selects the original Debian source for a consumer rebuild. The JBIG-KIT, TIFF and malcontent inputs are in build/jbig27.sh and build/malcontent27.sh. The two extra development roots under /build isolate build dependencies. Keep them on Linux storage. The final package checks reject unexpected removals and retired library dependencies.

For the two Calamares tests requiring a booted system, run `bash /work/build/cal-tests27.sh` in the builder. Attach /build/cal-tests27.iso as a second, read-only drive to the disposable VM booted from the virtual USB. From a root console on the live system, mount that CD at /mnt and run `bash /mnt/run`. Use synthetic disks only. The test CD is separate from the release ISO.

The Software Store build uses the KDE Discover 6.8.4 source archive from Debian, verifies its SHA-256 and adapts the frontend and notifier with build/store-ui.py. The local binaries use the distribution libraries and backends. Check library compatibility and update the version and digest in build/store-frontend.sh when moving to a new KDE release. The image includes the matching source archive and build scripts in /usr/share/doc/sysvoid-store.

The store stage fetches the Flathub repository descriptor over HTTPS, checks its pinned SHA-256 and loads the signed catalog. Review upstream signing key changes before updating the pin. The offline store checks cover both catalogs, file associations, Discover backends, the update preference and a synthetic AppImage import and removal.

The steam-options test uses a temporary Steam account and library files. It covers multiple libraries, conflicts, backup creation, malformed files, repeated updates and removal of generated options. To verify with the bundled client, sign in with a test account, install a game, then select both performance options while Steam is running. Close Settings, exit Steam completely and reopen Steam. Check the game’s launch options and start the game. Clear both boxes and exit Steam again to verify that the previous options return.

The File Explorer smoke test checks the default folder association, taskbar and Recycle Bin shortcuts, then launches Home, a local directory and the trash in a headless session. The build checks Plasma color and icon switching with an isolated profile in the staged system. For a visual check, boot the USB, open Start, then select Settings → Appearance → Night. Confirm the panel icons, wallpaper, Settings and Files update. Enable Automatic theme in Personalization and confirm the current local time determines the theme again.

Start each build with an empty container. Debian sid and experimental move over time. The [manifest](docs/debian-packages.tsv) records the installed versions. The NVIDIA cache is listed [separately](docs/nvidia-bundle.sha256). Recheck upstream package availability, compatibility and redistribution requirements before publishing any binaries.

## Image contents

The builder bootstraps a new Debian root and installs Plasma, the signed kernel and headers, firmware, apps and Calamares. CMake builds the sysVoid OS session, Start, File Explorer, Settings, setup and provisioning tools. CTest checks wallpaper transitions and storage policy. The live system creates its temporary account and scoped sudo permissions during startup. The installed system is unpacked from the original read-only filesystem.

The builder downloads the optional Steam launcher and i386 libraries into separate bundles at image creation. It removes the temporary i386 architecture from the build system image. The offline test checks the manifests and simulates both options with and without NVIDIA. The first-login helper enables i386 only when the user approves installation and runs APT in a separate network namespace.

After installation, the desktop user downloads the Steam launcher archive from Valve. The build checks the pinned version and SHA-256 in `build/prepare-steam` against the bundled Debian launcher. Update both pins together when Debian changes them. The helper verifies the archive, extracts it into a staging directory and leaves existing installations alone. Steam handles its own client updates, account authentication and the runtime installation request.

The build checks the NVIDIA candidate version before downloading. If a newer release appears, validate its kernel compatibility and update the version, DKMS overrides and package manifest together. The offline build test rechecks the SHA-256 manifest and simulates installation from the packaged files in a new network namespace. This test does not exercise physical hardware.

The build verifies the NVIDIA repository key and uses the signed Debian 13 packages as packaging templates. The 620.70.10 packages are intermediate build inputs. [graphics.sh](build/graphics.sh) verifies pinned SHA-256 digests for [NVIDIA 620.85.02](https://download.nvidia.com/XFree86/Linux-x86_64/620.85.02/), its matching [open kernel modules](https://github.com/NVIDIA/open-gpu-kernel-modules/tree/620.85.02) and [NV-CONTROL library](https://github.com/NVIDIA/nvidia-settings/tree/620.85.02). The sysVoid packages replace the executables, libraries, firmware and module sources, including 32-bit libraries. The old kernel patch is no longer needed. DKMS creates the signing key on the destination machine.

The same stage builds [mokutil 0.7.3](https://github.com/lcp/mokutil/tree/0.7.3) and the [Vulkan loader](https://github.com/KhronosGroup/Vulkan-Loader/tree/v1.4.372) with matching headers. The loader version does not determine which Vulkan features a GPU supports. The graphics test runs both loaders against Mesa lavapipe in separate offline roots. Test physical graphics output separately using the [PC test guide](INSTALL.md).

The installer checks the GPU and Secure Boot state. A root-only directory under /run/udev carries the disk path, driver selection and optional enrollment password hash into the target. The helper validates the EFI partition's parent, checks cached package hashes, installs local packages with repository inputs disabled, builds the driver and checks module signer metadata. It installs signed shim and GRUB at the fallback EFI path and requests enrollment of the newly generated public key when needed. Enrollment must be completed at the firmware console.

## Disposable VM

With the build container still running and /dev/kvm available, use `bash /work/build/vm.sh trial usb` inside it to attach the raw USB image and a fresh 80 GiB virtual drive. This headless harness uses OVMF Secure Boot, a local QEMU monitor at /build/monitor, QMP at /build/qmp and no network. Use the monitor to inspect the display and send input. Stop the VM after Calamares finishes and run `bash /work/build/vm.sh trial installed` to reuse the disk and firmware variables without the USB. Never attach host drives.

For an interactive test, use a desktop hypervisor with UEFI, Microsoft third-party UEFI trust, 8 GiB RAM, a blank SATA or VirtIO disk and the image as removable media. Test the live desktop first. Follow the [installation guide](INSTALL.md).

### Verify the default storage format

After shutting down a blank-disk installation, run these commands in the builder from /build with a fresh output filename.

```sh
qemu-img convert -f qcow2 -O raw trial.qcow2 trial-check.raw
python3 /work/build/plain_root.py trial-check.raw
```

The check reads the new root partition directly and requires an ext4 filesystem labeled sysVoid. The shared-drive and shrink verifiers run the same check.

### OS selector test

After completing the installation, shut down the VM. Place a disposable raw GPT disk image with a Windows EFI partition in /build/windows-test.img. Use only a test image you are authorized to run. Never pass a host device. Run `bash /work/build/vm.sh trial selector` to attach the second disk read-only. Verify that Windows Boot Manager appears, starts when selected and vanishes when the VM is restarted in `installed` mode. Check that the default still starts sysVoid OS after ten seconds. Compare hashes of the test image before and after the run. A loader with a dummy BCD can only verify handoff. Test Windows sign-in separately on real hardware.

## Storage policy

The live user can request a read-only inventory. The privileged C++ helper accepts a fingerprint of a plan it can independently reproduce. This covers disk sequence, path, model, size, serial suffix, GPT entries, sector size and selected gap. The disk is locked and checked again after Calamares confirmation. Any mismatch stops allocation. The disk must stay connected and must not be modified by any other tool throughout setup.

The storage job appends two GPT entries with new GUIDs. It re-reads the partition table and checks each old entry, then verifies both new entries against the kernel's sector boundaries and partition UUIDs before creating filesystems. Only these two new devices are passed to Calamares. The EFI loader lives on the new EFI partition. The installer registers a new firmware boot entry and may change boot priority. There is no automatic rollback of newly allocated space if installation fails.

## Storage test fixtures

Use a disposable Debian builder with ntfs-3g, gdisk, fdisk, mtools, QEMU and Python 3. Supply an authorized Microsoft EFI boot manager at /build/test-loader.efi solely for local testing. Never include it in the ISO or source tree. From /build run:

```sh
bash /work/build/test-windows.sh
qemu-img create -f qcow2 -F raw -b /build/test-layout/disk.raw share.qcow2
bash /work/build/vm.sh share usb
```

Use the Unallocated space choice. After shutdown run `python3 /work/build/check-windows.py share.qcow2 shared` before reboot. The verifier compares all original GPT entries and hashes all original partition bytes, including the EFI, reserved, NTFS and recovery partitions. It requires a new EFI and root inside the test gap. Use a new qcow2 overlay for every test. For the two-drive case, attach a fresh overlay as a second writable VirtIO disk alongside a blank primary. Select the blank primary. After shutdown run the verifier on the Windows overlay with the final argument `separate`. This also compares every byte of the whole Windows drive. Keep Python assertions enabled.

### NTFS resizing

The UI submits an inventory fingerprint, selected whole GiB count and explicit mode. The helper recomputes the plan and bounds, checks the NTFS flags, read-write eligibility, system files and boot sector copies, then runs sfdisk and ntfsresize simulations. The actual resize uses ntfsresize without force or bad-sector overrides. Only after checking the resulting NTFS geometry does it shorten the GPT entry with sfdisk. It verifies the resulting table and block device before creating the new partitions. Sleep and shutdown are inhibited during the storage job. The temporary GPT snapshot in the live session is removed on exit and does not replace a backup. Power loss or an I/O error can leave a partially resized disk.

### Reproduce the resize test

In a fresh disposable builder with FUSE, ntfs-3g, Python 3, util-linux, gdisk, QEMU and the test loader described above, run the following from /build. Use a filesystem that supports sparse files. Keep the synthetic disk outside the image tree.

```sh
bash /work/build/test-resize.sh
qemu-img create -f qcow2 -F raw -b /build/shrinktest/disk.raw shrink.qcow2
bash /work/build/vm.sh shrink usb
```

Select Shrink Windows, choose 40 GiB and finish the install. Power off. Run `python3 /work/build/check-resize.py shrink.qcow2 40`. The verifier extracts a disposable NTFS copy. It reads files with ntfscat's read-only force option on the copy because ntfsresize schedules a Windows consistency check. That option is never used to change the filesystem. Compare all six files, the three other partitions, original GPT properties and new ranges. Start the installed system with `bash /work/build/vm.sh shrink installed`. A real Windows startup and disk check are separate release tests.

## Settings checks

Run `build/test-settings30.sh` in the builder to check the module catalog and `build/test-watch.sh` to exercise Settings links, Back, search, pictures and the screensaver. For an additional launch check on a disposable desktop with a test user, put the module list on the test machine. Generate it from the repository with the first command and run the loop inside the test session.

```bash
grep -hoE 'kcm_[A-Za-z0-9_-]+' src/{settings_pages.h,detail_pages.h,dashboard.h,panels35.h,settings.cpp} | sort -u > modules.txt
while read -r module; do
  timeout 15 sysvoid-settings --probe-module "$module" || exit 1
done < modules.txt
```

Verify a change by opening the page again. In Mouse, change a button assignment, use Back and check Cancel, Discard and Apply separately. In Personalization, toggle the floating taskbar and change it back. In Accounts, select a different picture, return to Accounts, then sign out to check the greeter. A successful module launch alone cannot verify device behavior.

## Remote access checks

The build pins the Debian OpenSSH packages together. Review the [upstream portable release](https://www.openssh.org/releasenotes.html) and Debian versions before changing the pin. The image masks the distribution's SSH service and socket and removes build-time host keys. The setup tool generates its own host key locally on first enablement and checks the configuration with sshd before starting the dedicated service.

Use an isolated virtual network. Verify the listener is absent on a fresh install. Configure a disposable test account with a public key, check the displayed fingerprint, then test an SFTP round trip. Verify file-only mode rejects shell commands. Turn access off and check that new connections fail. Test reconnecting the network and restarting the VM separately for session and startup settings.

## Beta 42 WebEngine regression check

The ICU 79 rebuild of Debian qt6-webengine 6.140.1+dfsg-2 uses [this patch](build/icu79-regexp.patch) applied with `patch -p1` at the source root. Keep the generated V8 startup snapshot with the corresponding engine and driver. An older snapshot can crash a renderer even when the dynamic linker resolves every symbol.

In the isolated builder with the matching Qt WebEngine development headers, run `bash /work/build/test-webengine42.sh` against the staged root before imaging. It runs an unprivileged, offline page with Unicode and legacy regular expressions. It requires both the page load and the JavaScript checks to succeed.
