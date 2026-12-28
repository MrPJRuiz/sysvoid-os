# sysVoid OS 0.5.0 Beta 44

This test image uses the verified Beta 43 filesystem with the rebuilt desktop, installer, provisioning tools and Windows menu entry. See the [installation guide](../INSTALL.md) and [test log](beta44-tests.txt).

## Shared drive installation

Windows preparation ends immediately after shrinking the filesystem and updating its partition boundary. Setup flushes the disk and returns control to Windows. A pending NTFS check blocks installation. Start Windows, finish the required check, verify files and shut down fully. Return to setup and select **Unallocated space**. Never select a different disk as a workaround for a failed check.

The Windows menu searches for the Windows EFI loader and checks for BCD, then explicitly selects that EFI partition before launching the loader. This addresses a boot failure seen in the first candidate during the same-drive test.

## Appearance

Open **Personalization → Appearance → Automatic theme schedule**. Use a representative city or enter coordinates. The desktop uses the system time zone, so check it before comparing the preview to local sunrise. The [solar approximation](https://gml.noaa.gov/grad/solcalc/solareqns.PDF) runs offline. Day and Night normally follow sunrise and sunset by an hour. Fixed times remain the default and fallback when no usable sunrise and sunset occur. Login and Night Light retain their separate schedules.

## Validation scope

The offline Windows 11 Enterprise LTSC evaluation VM used QEMU/KVM, UEFI Secure Boot, a virtual TPM and a 121 GiB GPT disk. A 40 GiB reduction moved only the end of the Windows partition. Windows required a scheduled disk check. Three files including a 128 MiB test file matched their original SHA-256 values after the check. The previous EFI, reserved and recovery partitions were unchanged. A separate copy exercised the resize again.

These tests cover one unencrypted virtual Windows installation. They cannot establish zero risk on physical hardware. Keep a verified external backup and recovery media. No physical NVIDIA, MOK or separate physical SSD test was performed for this build.

The final offline install used only the new gap. The four Windows partitions compared byte-for-byte equal against the post-check snapshot, and the GPT verification passed. Windows started through the updated selector, reported a clean system volume, showed the same three file hashes, and confirmed Secure Boot. On the next startup Windows booted first. The VM still had both firmware entries. Restoring sysVoid OS to first place restored the boot selector. See [Dual boot instructions](../INSTALL.md).
The installed sysVoid OS booted from that selector and reached the desktop and first-run Gaming Setup after sign-in.
