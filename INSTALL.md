# sysVoid OS Beta 45 PC test guide

This is an experimental x86-64 UEFI image. Use a spare machine and an expendable disk. Physical hardware, GPU acceleration, Wi-Fi and suspend still need testing. Keep a recovery drive and backups of important files and any disk-encryption recovery keys available.

**Windows resize is a separate first step.** The installer stops after preparing space. Boot Windows to complete the filesystem check and verify your files, then return to the USB. Never bypass a pending check. A successful VM test cannot guarantee recovery on another machine.

**Disk encryption is off by default.** Beta 45 creates a plain ext4 system partition on both separate and shared drives. Setup offers no encryption option. Your login password does not encrypt your files. Secure Boot and NVIDIA key enrollment are independent of disk encryption. Setup does not turn off Windows BitLocker.

## Prepare Windows first

Back up your files and make a recovery drive. Verify that Windows starts in UEFI mode and uses basic GPT storage. Save the [BitLocker recovery key](https://learn.microsoft.com/en-us/windows/security/operating-system-security/data-protection/bitlocker/recovery-overview) offline before boot changes. Test on spare hardware. Partitioning carries risk, including power loss. If you cannot recover Windows from backup, do not continue.

### One SSD

1. Verify your backup on another device. Connect AC power. Finish Windows updates, disable Fast Startup and fully shut down Windows. Do not suspend or hibernate it. No advance partition resizing in Windows is necessary for eligible disks.
2. Start setup and let the disk scan finish. Select **Unallocated space** if there is enough room. Otherwise choose **Shrink Windows** on the correct disk. Compare the device name, size, model and serial suffix when available.
3. Set the space for sysVoid OS with the slider or the GiB field. The total includes 512 MiB for its own EFI partition. Review the old and new Windows sizes. The installer uses any adjacent gap after Windows before taking space from NTFS. For example, a 40 GiB allocation with no gap leaves 72 GiB on a 112 GiB Windows volume.
4. If using existing unallocated space, continue directly to installation. For a shrink, verify the displayed sizes, check both acknowledgments and select **Prepare space**. **Confirming the warning starts the resize immediately.** Keep the machine powered on until setup says that the space is prepared. No Linux partitions are created in this step.
5. Shut down, remove the USB and boot Windows Boot Manager. Do not skip any disk check. If Windows goes straight to the desktop, open Command Prompt as administrator and run `fsutil dirty query %SystemDrive%`. If the volume is dirty, run `chkdsk %SystemDrive% /f`, accept scheduling at restart and choose **Restart**. Allow the check and any further restarts to complete. See [Microsoft's disk check instructions](https://learn.microsoft.com/en-us/windows-server/administration/windows-commands/chkdsk).
6. Verify that Windows signs in, your files are intact and the volume is no longer dirty. Stop if any checks fail. Hold Shift while choosing Shut down in Windows. Start the USB again and choose **Unallocated space** on the same drive. Verify the size before continuing. If the drive is still blocked, investigate in Windows and do not resize again.
7. After installing and completing any MOK enrollment, select **Windows Boot Manager** from the boot menu and verify sign-in and your files again.

**Eligibility.** This beta resizes one recognized Windows system volume on a healthy basic GPT with a single Microsoft EFI partition. It requires clean, unmounted, unencrypted NTFS, 512-byte logical sectors, 4 KiB clusters and MiB-aligned boundaries. It checks the Windows system hive and EFI loader. The minimum sysVoid OS allocation is 32 GiB. Windows keeps at least 64 GiB and at least 20 GiB or 20% above the NTFS minimum, whichever safety margin is larger. A final read-only rehearsal can still reject a proposed size.

If the option is missing, do not delete or format anything to unlock it. BitLocker or Device Encryption, multiple basic data volumes, hibernation, filesystem issues and insufficient capacity can prevent automatic resizing. Use a separate blank disk or, where appropriate, [prepare unallocated space in Windows](https://learn.microsoft.com/en-us/windows-server/storage/disk-management/shrink-a-basic-volume). Encrypted layouts are excluded from both shared-drive options.

### Two SSDs

Choose **Blank drive** for a spare internal disk with at least 32 GiB of usable space. Check its model, size, device path and serial suffix where shown. Setup creates a new GPT and filesystems there. A disk without recognizable signatures can still contain data. Use only an expendable empty drive. For maximum isolation, disconnect the Windows drive while powered off and reconnect it after the first successful installation and shutdown. The selector discovers it on the next boot.

### After installation

Remove the installer USB after shutdown. Setup registers **sysVoid OS** first. In the selector, use the arrow keys and Enter to start Windows or wait ten seconds for sysVoid OS.

Choosing Windows launches its own boot manager directly. The next normal startup should show the selector again. Setup can register a missing Windows firmware option from a single recognized internal Microsoft EFI partition. Neither operating system needs to replace the other’s EFI files.

A firmware reset or later Windows upgrade can still change startup priority. If the selector disappears, use the firmware boot menu to start **sysVoid OS** and check its position in the boot order. Keep the Windows Boot Manager entry intact.

The selector looks for the standard Microsoft EFI loader and its BCD store each boot. It supports a single Windows installation. If Windows is missing, remove any external media, check that the firmware sees both disks, then try Windows Boot Manager directly. Do not format partitions or reset firmware keys.

## Start with a live test

1. Compare the SHA-256 of the ISO with its [checksum](docs/sysvoid-os-0.5.0-beta.45-amd64.iso.sha256). In PowerShell use `Get-FileHash .\sysvoid-os-0.5.0-beta.45-amd64.iso -Algorithm SHA256`. Stop if the values differ.
2. Write the image to a spare USB stick of 8 GB or more using a raw image writer. In Rufus choose DD mode if prompted. Verify the stick's size and model before writing. This erases the stick.
3. Use the PC's one-time UEFI boot menu. Leave Secure Boot on for the signed-boot test. If the firmware rejects the image, record the error and stop. Do not delete or replace firmware keys.
4. Choose **Try sysVoid OS**. Check the display, keyboard, mouse, audio and network. Open Settings → System → Graphics drivers. Stop if the live environment fails to work reliably.

## Install

Setup needs no internet connection. It uses a local filesystem image and an isolated network namespace. Choose your region manually. The optional NVIDIA 620.85.02 package set is frozen on the USB. A failed bundle check blocks that driver installation before storage changes. Recheck the ISO and recreate the USB if necessary.

1. Open **Install sysVoid OS** on the desktop or select Install from the USB boot menu. Check the graphics and Secure Boot status. Select and confirm the storage plan. Check the target model, size and device name. Do not connect or remove storage during setup.
2. Standard graphics is the default. On a supported Turing or newer NVIDIA GPU, the optional driver uses cached packages and builds local kernel modules. Leave it unchecked for older or unknown GPUs. With Secure Boot enabled, write down the one-time eight-digit code, including any leading zeros. Acknowledge it before continuing. Do not share the code.
3. Check the US English, New York time zone and US keyboard defaults. Adjust them to your location. There is no Erase disk page in this build. Create a local account. Review the summary carefully. Cancel if the target is unexpected. Keep power connected. The NVIDIA build can take several minutes during the bootloader step.
4. Wait for **All done**. Close the installer, shut down, remove the USB, and boot the internal disk using its UEFI entry. If setup failed, capture the error before shutting down. Do not assume a partially installed disk is bootable.
5. Only if you requested enrollment, press a key immediately at the blue MOK prompt. Verify the key you requested and choose **Enroll MOK → Continue → Yes**. At **Password**, type the eight digits even though they stay invisible. Press **Enter** and choose **Reboot**. Do not enroll an unfamiliar key.
6. At sign-in, check **Settings → System → Graphics drivers**. If the key is unconfirmed, resolve any pending request first. You can request a new code there if needed. Use the new code only if the OS confirms that the request succeeded.

## Verify after login

Run `uname -r`, `mokutil --sb-state`, `lsblk` and `systemctl --failed` in Terminal. Expect 7.4-amd64, the intended Secure Boot state, the internal root and EFI partitions, and no failed units. For the optional driver run `dkms status`, `mokutil --test-key /var/lib/dkms/mok.pub` and `nvidia-smi`. With Secure Boot on, confirm the local key is enrolled and that the GPU is listed. Test display outputs and acceleration before relying on the installation.

Check Settings, Files, Mail, sleep and resume, then restart again without the USB. Record your PC model, GPU, firmware mode, selected driver, ISO hash and any error. Keep the enrollment code, passwords, serial numbers and private keys out of screenshots and reports.

## Test software installation

Open Software Store from Start and search for an app. Select its source, install and launch it, then remove it from Installed apps. Test a trusted local Debian package in File Explorer. Confirm that adding a Type 2 AppImage creates a shortcut in Start and that removing it from Settings leaves the downloaded file in place. In Settings under Updates, check that automatic updates are off unless you choose to enable them. Use a test machine for unattended upgrades as the system tracks Debian sid and experimental packages.

## Optional gaming software

All three options start checked. Click **Install** and approve the administrator prompt. For offline use, clear Steam to keep just the 32-bit libraries. Epic, Steam and GE-Proton downloads need internet. Use **Hide** to minimize setup. Steam and GE-Proton retry a failed download up to three times at one-minute intervals. Epic retries twice with shorter delays. If verification fails, use **Change options** to continue without that component.

To verify native Easy Anti-Cheat, run `easyanticheat_eos verify-installation standalone` from the account that selected the option. Check that `systemctl is-active easyanticheat_eos.socket` reports active.

Steam may ask you to sign in or confirm the runtime installation. If Steam does not show the request after sign-in, reopen **Settings → Gaming → Gaming Setup** and click **Install** again. The runtime works only with supported games.

GE-Proton 11-20 is a separate 572 MiB download after installation. If desired, select it in Steam under the game’s **Properties → Compatibility**. Restart Steam if it was already open. Steam manages Linux Runtime 4. Check that your chosen game launches and that existing compatibility tools still work. If the download fails, retry from Gaming Setup or uncheck GE-Proton to continue without it.
