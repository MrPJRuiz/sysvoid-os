# sysVoid OS Beta 4 PC test guide

This is an experimental x86-64 UEFI image. Use a spare machine and an expendable disk. Physical hardware, GPU acceleration, Wi-Fi and suspend still need testing. Keep a recovery drive and backups of important files and any disk-encryption recovery keys available.

## Prepare Windows first

Back up your files and make a recovery drive. Verify that Windows starts in UEFI mode and uses basic GPT storage. Save the [BitLocker recovery key](https://learn.microsoft.com/en-us/windows/security/operating-system-security/data-protection/bitlocker/recovery-overview) offline before boot changes. Test on spare hardware. Partitioning carries risk, including power loss. If you cannot recover Windows from backup, do not continue.

### One SSD

1. Open Windows Disk Management. If the Windows SSD already has a single unallocated region of at least 32 GiB after alignment, no shrinking is necessary. Space shown as free inside C: is still part of Windows.
2. If more room is needed, use Microsoft's [Shrink Volume instructions](https://learn.microsoft.com/en-us/windows-server/storage/disk-management/shrink-a-basic-volume) on the Windows data volume. Aim for 64 GiB (65536 MiB) of **unallocated** space. Leave it unallocated. Do not create a new volume or delete, format or move any existing partition. If Windows cannot shrink safely, stop or use a second SSD.
3. Fully shut down Windows. In sysVoid setup select **Alongside Windows** for the intended drive. Check the device, capacity and proposed range. Setup uses the largest eligible gap for a separate 512 MiB EFI partition and an ext4 root. It adds partition entries to the disk's GPT. It leaves the Microsoft EFI partition in place.
4. Shared storage requires one recognized Windows EFI partition, unmounted NTFS basic data, and a healthy GPT. Reserved and recovery partitions may remain. BitLocker-encrypted data, dynamic disks, RAID and other unsupported layouts are excluded from this path. Use a second blank drive if the disk is ineligible. Never delete an existing volume to bypass a refusal.

### Two SSDs

Choose **Blank drive** for a spare internal disk with at least 32 GiB of usable space. Check its model, size, device path and serial suffix where shown. Setup creates a new GPT and filesystems there. A disk without recognizable signatures can still contain data. Use only an expendable empty drive. For maximum isolation, disconnect the Windows drive while powered off and reconnect it after the first successful installation and shutdown. The selector discovers it on the next boot.

### After installation

Start the **sysVoid OS** UEFI entry first. Select Windows Boot Manager with the arrow keys and Enter, or wait ten seconds for sysVoid OS. Setup registers the new entry in firmware and may change boot order. Test both choices. The original Windows Boot Manager firmware entry can still be selected directly if available.

The selector looks for the standard Microsoft EFI loader and its BCD store each boot. It supports a single Windows installation. If Windows is missing, remove any external media, check that the firmware sees both disks, then try Windows Boot Manager directly. Do not format partitions or reset firmware keys.

## Start with a live test

1. Compare the SHA-256 of the ISO with its [checksum](docs/sysvoid-os-0.4.0-beta.4-amd64.iso.sha256). In PowerShell use `Get-FileHash .\sysvoid-os-0.4.0-beta.4-amd64.iso -Algorithm SHA256`. Stop if the values differ.
2. Write the image to a spare USB stick of 8 GB or more using a raw image writer. In Rufus choose DD mode if prompted. Verify the stick's size and model before writing. This erases the stick.
3. Use the PC's one-time UEFI boot menu. Leave Secure Boot on for the signed-boot test. If the firmware rejects the image, record the error and stop. Do not delete or replace firmware keys.
4. Choose **Try sysVoid OS**. Check the display, keyboard, mouse, audio and network. Open Settings → Gaming → Graphics driver. Stop if the live environment fails to work reliably.

## Install

1. Open **Install sysVoid OS** on the desktop or select Install from the USB boot menu. Check the graphics and Secure Boot status. Select and confirm the storage plan. Check the target model, size and device name. Do not connect or remove storage during setup.
2. Standard graphics is the default. On a supported Turing or newer NVIDIA GPU, the optional driver uses cached packages and builds local kernel modules. Leave it unchecked for older or unknown GPUs. With Secure Boot enabled, write down the one-time eight-digit code, including any leading zeros. Acknowledge it before continuing. Do not share the code.
3. Choose language, location and keyboard. There is no Erase disk page in this build. Create a local account. Review the summary carefully. Cancel if the target is unexpected. Keep power connected. The NVIDIA build can take several minutes during the bootloader step.
4. Wait for **All done**. Close the installer, shut down, remove the USB, and boot the internal disk using its UEFI entry. If setup failed, capture the error before shutting down. Do not assume a partially installed disk is bootable.
5. Only if you requested enrollment, press a key at the blue MOK prompt. Choose **Enroll MOK → Continue → Yes**, type the saved digits and select **Reboot**. Verify the key is the one you requested. If in doubt, skip enrollment and investigate. Do not enroll an unfamiliar key.

## Verify after login

Run `uname -r`, `mokutil --sb-state`, `lsblk` and `systemctl --failed` in Terminal. Expect 7.4-amd64, the intended Secure Boot state, the internal root and EFI partitions, and no failed units. For the optional driver run `dkms status`, `mokutil --test-key /var/lib/dkms/mok.pub` and `nvidia-smi`. With Secure Boot on, confirm the local key is enrolled and that the GPU is listed. Test display outputs and acceleration before relying on the installation.

Check Settings, Files, Mail, sleep and resume, then restart again without the USB. Record your PC model, GPU, firmware mode, selected driver, ISO hash and any error. Keep the enrollment code, passwords, serial numbers and private keys out of screenshots and reports.
