# sysVoid OS Beta 3 PC test guide

This is an experimental x86-64 UEFI image. Use a spare machine and an expendable disk. Physical hardware, GPU acceleration, Wi-Fi and suspend still need testing. Keep a recovery drive and backups of important files and any disk-encryption recovery keys available.

**Installation erases the destination.** Disconnect all drives except the installation USB and one blank internal SATA or NVMe drive of at least 32 GiB. A device can contain data even if no filesystem signature is present. Dual boot requires two separate drives. Same-disk installation, in-place upgrades and encrypted sysVoid OS installation are unsupported.

## Windows and sysVoid OS on separate drives

1. Check that Windows boots in UEFI mode. Back up important files. If Windows uses BitLocker or Device Encryption, save the [recovery key](https://learn.microsoft.com/en-us/windows/security/operating-system-security/data-protection/bitlocker/recovery-overview) where you can access it without starting Windows. Boot changes can trigger a recovery prompt.
2. Fully shut down and disconnect the Windows drive before installation. Follow the live test and installation instructions below with only the spare blank drive attached. If you have one disk or cannot isolate Windows, stop here. Never choose Erase disk on the Windows drive.
3. Complete the first sysVoid OS sign-in and any MOK enrollment before reconnecting Windows. Shut down, reconnect the Windows drive, remove external media and start the computer using the sysVoid OS drive's UEFI entry. For the selector on every startup, put that drive first in the firmware boot order.
4. Use the arrow keys and Enter to choose **sysVoid OS** or **Windows Boot Manager**. The default starts sysVoid OS after ten seconds. Test both choices. You can still select Windows Boot Manager directly from the firmware's one-time menu.

The selector looks for the standard Microsoft EFI loader and its BCD store each boot. It supports a single Windows installation. If Windows is missing, remove any external media, check that the firmware sees both disks, then try Windows Boot Manager directly. Do not format partitions or reset firmware keys.

## Start with a live test

1. Compare the SHA-256 of the ISO with its [checksum](docs/sysvoid-os-0.3.0-beta.3-amd64.iso.sha256). In PowerShell use `Get-FileHash .\sysvoid-os-0.3.0-beta.3-amd64.iso -Algorithm SHA256`. Stop if the values differ.
2. Write the image to a spare USB stick of 8 GB or more using a raw image writer. In Rufus choose DD mode if prompted. Verify the stick's size and model before writing. This erases the stick.
3. Use the PC's one-time UEFI boot menu. Leave Secure Boot on for the signed-boot test. If the firmware rejects the image, record the error and stop. Do not delete or replace firmware keys.
4. Choose **Try sysVoid OS**. Check the display, keyboard, mouse, audio and network. Open Settings → Gaming → Graphics driver. Stop if the live environment fails to work reliably.

## Install

1. Open **Install sysVoid OS** on the desktop or select Install from the USB boot menu. Check the graphics and Secure Boot status. Confirm the target model, size and device name. Do not connect or remove storage during setup.
2. Standard graphics is the default. On a supported Turing or newer NVIDIA GPU, the optional driver uses cached packages and builds local kernel modules. Leave it unchecked for older or unknown GPUs. With Secure Boot enabled, write down the one-time eight-digit code, including any leading zeros. Acknowledge it before continuing. Do not share the code.
3. Choose language, location, keyboard and **Erase disk**. Create a local account. Review the summary carefully. Cancel if the target is unexpected. Keep power connected. The NVIDIA build can take several minutes during the bootloader step.
4. Wait for **All done**. Close the installer, shut down, remove the USB, and boot the internal disk using its UEFI entry. If setup failed, capture the error before shutting down. Do not assume a partially installed disk is bootable.
5. Only if you requested enrollment, press a key at the blue MOK prompt. Choose **Enroll MOK → Continue → Yes**, type the saved digits and select **Reboot**. Verify the key is the one you requested. If in doubt, skip enrollment and investigate. Do not enroll an unfamiliar key.

## Verify after login

Run `uname -r`, `mokutil --sb-state`, `lsblk` and `systemctl --failed` in Terminal. Expect 7.4-amd64, the intended Secure Boot state, the internal root and EFI partitions, and no failed units. For the optional driver run `dkms status`, `mokutil --test-key /var/lib/dkms/mok.pub` and `nvidia-smi`. With Secure Boot on, confirm the local key is enrolled and that the GPU is listed. Test display outputs and acceleration before relying on the installation.

Check Settings, Files, Mail, sleep and resume, then restart again without the USB. Record your PC model, GPU, firmware mode, selected driver, ISO hash and any error. Keep the enrollment code, passwords, serial numbers and private keys out of screenshots and reports.
