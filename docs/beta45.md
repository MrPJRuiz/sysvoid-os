# sysVoid OS 0.5.0 Beta 45

[Installation guide](../INSTALL.md) · [Test results](beta45-tests.txt) · [Image checksum](sysvoid-os-0.5.0-beta.45-amd64.iso.sha256)

## Boot selector

The virtual firmware removed the Windows boot option when the virtual USB took priority. A path-only replacement let Windows start, but Windows registered another copy ahead of sysVoid. Setup now recognizes an existing option, or recreates a missing one from a single internal Microsoft EFI partition with a loader and BCD. It supplies the [standard Windows Boot Manager identifier](https://learn.microsoft.com/en-gb/windows-hardware/drivers/devtest/boot-options-identifiers) and puts any recreated Windows option after sysVoid. Existing entries are left in place. It leaves the Windows files alone.

The selector starts Windows directly through its Microsoft EFI loader. No extra reboot or ongoing Windows task is needed. The installer supports one Windows installation. Firmware allocates entry numbers, so recreating an option cannot guarantee the same slot on every machine.

This is a fresh-install change. It does not alter a PC by downloading the image. External firmware resets, user changes and [Windows upgrades that promote Boot Manager](https://learn.microsoft.com/en-us/windows-hardware/manufacture/desktop/bcdboot-command-line-options-techref-di?view=windows-11) can still change persistent priority. There is no Windows agent or replacement Microsoft loader.

## Settings

Home, Gaming, category lists and detail pages now share the Appearance styling. Section summaries, page descriptions, focus states and consistently aligned controls make navigation easier. Embedded KDE modules retain their own internal layouts.

## Testing

Built from the Beta 44 image with recompiled sysVoid applications. Tested with QEMU/KVM, Secure Boot, a virtual TPM and an offline Windows 11 Enterprise LTSC evaluation installation on a shared 135 GiB virtual disk. Windows device encryption initially blocked shared-drive installation. After full decryption in Windows, setup used 46 GiB of pre-existing free space. This run did not repeat the live Windows resize from Beta 44. No physical GPU, MOK enrollment or second physical SSD was exercised.

After a USB boot removed the original Windows Boot Manager (Boot0004), setup registered sysVoid (Boot0003) first and placed the missing Windows option second. The recreated Boot0004 matched the original binary entry. The existing EFI, reserved and NTFS partitions matched their pre-install SHA-256 values. Windows started twice through the selector and reported Secure Boot enabled and a clean C: drive. The selector returned automatically on a Windows restart and after a full Windows shutdown and cold start. No firmware changes were made by the tester between installation and those boots.

All nine native tests and 20 system suites passed in the final run. The first GameBoost run needed a test harness correction. When running inside a PID namespace, mount a corresponding proc filesystem in the staging root and bind a temporary test machine ID for D-Bus without writing one to the ISO. Additional checks covered 59 KDE modules, Qt WebEngine, 1,239 Qt consumers, the direct EFI selector, synthetic storage fixtures and offline graphics package integrity.

The default selector timeout started sysVoid. On the first installed boot, the display manager log showed a 60-second wait for Xorg. Switching consoles revealed the sign-in screen. A subsequent restart and another cold boot both reached sign-in unattended without the long wait. Desktop sign-in and first-run Gaming Setup were verified. The initial delay remains unexplained.
