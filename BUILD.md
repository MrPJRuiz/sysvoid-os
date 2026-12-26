# Build and test sysVoid OS Beta 3

Use a dedicated disposable x86-64 Linux builder with Docker. The build mounts virtual filesystems in a chroot and needs a privileged container. Reserve at least 60 GiB for staging and another 16 GiB per test VM. This run used Debian under WSL2 and KVM.

From the repository root in Bash, run the following commands.

```sh
docker run --name sysvoid-builder --privileged \
  -v "$PWD":/work -w /work debian:sid bash /work/build/all.sh
cd out
sha256sum -c sysvoid-os-0.3.0-beta.3-amd64.iso.sha256
```

Start each build with an empty container. Debian sid and experimental move over time. The [manifest](docs/debian-packages.tsv) records the installed versions. The NVIDIA cache is listed [separately](docs/nvidia-bundle.sha256). Recheck upstream package availability, compatibility and redistribution requirements before publishing any binaries.

## Image contents

The builder bootstraps a new Debian root and installs Plasma, the signed kernel and headers, firmware, apps and Calamares. CMake builds the sysVoid OS session, Start, Settings, setup and provisioning tools. CTest checks wallpaper transitions and storage policy. The live system creates its temporary account and scoped sudo permissions during startup. The installed system is unpacked from the original read-only filesystem.

The NVIDIA repository key is fingerprint-checked. APT downloads the driver and dependencies into the image. A DKMS override for 620.70.10 on 7.4-amd64 adapts the VM flags, hugetlb predicate and display helper header paths in the temporary driver build. Recheck this override before updating either version. No machine signing key is distributed.

The installer checks the GPU and Secure Boot state. A root-only directory under /run/udev carries the disk path, driver selection and optional enrollment password hash into the target. The helper validates the EFI partition's parent, checks cached package hashes, installs local packages with repository inputs disabled, builds the driver and checks module signer metadata. It installs signed shim and GRUB at the fallback EFI path and requests enrollment of the newly generated public key when needed. Enrollment must be completed at the firmware console.

## Disposable VM

With the build container still running and /dev/kvm available, use `bash /work/build/vm.sh trial usb` inside it to attach the raw USB image and a fresh 80 GiB virtual drive. This headless harness uses OVMF Secure Boot, a local QEMU monitor at /build/monitor, QMP at /build/qmp and no network. Use the monitor to inspect the display and send input. Stop the VM after Calamares finishes and run `bash /work/build/vm.sh trial installed` to reuse the disk and firmware variables without the USB. Never attach host drives.

For an interactive test, use a desktop hypervisor with UEFI, Microsoft third-party UEFI trust, 8 GiB RAM, a blank SATA or VirtIO disk and the image as removable media. Test the live desktop first. Follow the [installation guide](INSTALL.md).

### OS selector test

After completing the installation, shut down the VM. Place a disposable raw GPT disk image with a Windows EFI partition in /build/windows-test.img. Use only a test image you are authorized to run. Never pass a host device. Run `bash /work/build/vm.sh trial selector` to attach the second disk read-only. Verify that Windows Boot Manager appears, starts when selected and vanishes when the VM is restarted in `installed` mode. Check that the default still starts sysVoid OS after ten seconds. Compare hashes of the test image before and after the run. A loader with a dummy BCD can only verify handoff. Test Windows sign-in separately on real hardware.
