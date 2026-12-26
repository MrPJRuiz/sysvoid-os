# Build sysVoid OS

Use a dedicated disposable x86-64 Linux builder with Docker. The build needs root mounts for debootstrap. The test environment has 24 threads and 23 GiB of RAM. Reserve 45 GiB free for the build and extra space for virtual disks. Windows hosts can use Debian under WSL2 with Docker Engine.

Run from a clean checkout of the beta branch in Bash.

```sh
docker run --name sysvoid-builder --privileged \
  -v "$PWD":/work -w /work debian:sid bash /work/build/all.sh
cd out
sha256sum -c sysvoid-os-0.1.0-beta.1-amd64.iso.sha256
```

Use a new container each time. Keep the build container if you need the logs, the unpacked root or the source checkout. The build uses moving Debian sid and experimental repositories. The recorded package manifest describes a particular run. Later builds can differ or require adjustments.

## What gets built

- CMake builds the C++20 Qt launcher and session helper in `src/`. CTest exercises all 24 hours of the wallpaper schedule.
- The scripts under `build/` prepare the live root, build third-party apps, configure Calamares and generate GRUB media. Run them only in the isolated builder. They assume a fresh `/build` and the checkout mounted at `/work`.
- [WildOS](https://github.com/wildorigins/wildos/tree/4e0fa089c672c68bf5f96ad5050094055692c648) is an external GPL-3.0-or-later dependency. The builder fetches that revision, adjusts Qt identifiers and display text, and keeps upstream package and D-Bus identifiers for interoperability. The Mail and Calendar build uses Debian 13. Its compatible libraries and providers live under `/usr/lib/sysvoid-mail`.
- The four 4K backgrounds, boot artwork and selected icons are existing project artwork. The previous project's source, bootloader, signing keys and binary packages are excluded.
- Debian packages provide the kernel, KDE, Qt, Python and installer. The default system interpreter follows Debian's ABI. Python 3.15 is available explicitly as `python3.15`.

## VM testing

Create a fresh QEMU x86-64 VM with OVMF UEFI, Secure Boot off, 6 CPUs, 8 GiB RAM, VirtIO graphics, USB tablet and one blank 64 GiB VirtIO disk. Attach only the ISO and that disposable disk. Keep the VM offline for initial testing. Do not attach physical drives, shared folders or real credentials.

The boot menu starts **Try** after three seconds. Choose **Install** to start Calamares in the live session. The installer uses the entire selected virtual disk. Verify its model and capacity before clicking Install. Eject the ISO before starting the installed VM. This build uses the UEFI fallback path on the virtual disk. The live session creates its temporary account only when booting the live medium.

For local automated testing with KVM available, use an interactive builder with KVM exposed and run `bash /work/build/vm.sh` from a running builder. The script creates a disk in `/build` if absent and starts a headless VM with local Unix monitor sockets. Repeated runs reuse its virtual disk.

## Secure Boot

This preview has no sysVoid OS enrollment flow or verified boot chain. Do not import any key for it. The intended installed flow will show a one-time enrollment code and identify the certificate and signed components. Firmware enrollment, module loading and an independent fallback boot must all pass before hardware testing.
