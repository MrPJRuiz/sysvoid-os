# sysVoid OS 0.5.0 Beta 29

[PC testing guide](../INSTALL.md) · [ISO SHA-256](sysvoid-os-0.5.0-beta.29-amd64.iso.sha256) · [Package manifest](debian-packages.tsv)

## Secure Boot and NVIDIA

When installing the optional offline NVIDIA driver with Secure Boot enabled, select **Review Secure Boot**. The installer generates a one-time eight-digit code. The example below uses sample digits. Save the code shown on your own machine before continuing.

![Enrollment dialog with a sample code](mok-dialog29.png)

Press a key immediately when MOK Manager appears. The installer requests a 30-second window. Confirm the local signing key, enter the code even though the digits stay invisible, and select Reboot. The code authorizes enrollment of the local driver key. Standard installations use the signed kernel without this step.

At login, sysVoid checks the DKMS key against the system’s enrollment state. **Settings → Gaming → Graphics and devices** shows the result. If needed, request another code there. The helper accepts only the local DKMS certificate. It leaves existing pending requests alone. A code generated during a failed or canceled request is inactive.

![Enrolled key in Graphics settings](key-status29.png)

## Gaming Setup

![Installation progress in the first-login window](gaming-progress29.png)

* **Easy Anti-Cheat** installs Epic’s native EOS service for the requesting account. The download runs under an unprivileged account and must match the SHA-256 pinned in the release before installation. Setup checks user authorization and the systemd socket. A changed upstream binary requires review and a new pin. The OS leaves process tracing restrictions unchanged.
* **Steam and 32-bit support** uses the local graphics and Steam package caches. The Steam bootstrap is downloaded and verified after sign-in. Deselect Steam to install only 32-bit libraries offline.
* **GE-Proton 11-20** adds a verified compatibility tool for this user. Existing installations are preserved.

Installation requests one administrator approval. Hide minimizes the window while work continues. Epic’s service, the separate Proton runtime request and a publisher enabling support for a game are distinct steps. Steam can ask for sign-in and confirmation. See [Valve’s Proton guidance](https://partner.steamgames.com/doc/steamhardware/proton).

## Compatibility checks

The ISO is a remaster of the verified Beta 28 image with rebuilt sysVoid programs and new helpers. The Debian package manifest is unchanged. The five native suites passed, covering scene boundaries, storage policy, Steam options, GameBoost and display selection, and enrollment UI. Nine staged checks passed for the theme, Store, Files, graphics, offline packages, stable components, library compatibility, performance and first-boot helpers. The scan covered 5,942 ELF files. Both Vulkan loader architectures ran against a software renderer. Media verification compared shipped programs, artwork and offline bundles against staging. The Windows export hash matched the builder. The final USB image booted to Plasma with Secure Boot enabled and zero failed system units.

Three offline virtual USB installations completed under QEMU/KVM with UEFI Secure Boot. Disk checks used disposable synthetic Windows layouts.

| Installation | Result |
| --- | --- |
| Separate 80 GiB target | Original second disk compared byte-for-byte identical |
| Shared disk with free space | Four original GPT entries and their full partition hashes matched. Two new partitions fit inside the available region |
| Shrink a 112 GiB NTFS volume by 40 GiB | Final size 72 GiB. Six NTFS files matched, including data that required relocation. EFI, reserved and recovery partition contents matched |

An initial selector fixture used a Linux shim as a placeholder. With a real signed Microsoft loader on disposable copies, both the separate and shared selectors reached Windows Boot Manager. It stopped at the placeholder BCD, as expected. No Windows system files are distributed in the ISO.

The shrink VM simulated an NVIDIA PCI vendor ID. MOK Manager accepted the displayed code. On the installed system Secure Boot remained enabled, mokutil returned success for the enrolled certificate, and DKMS reported signed NVIDIA 620.85.02 modules for 7.4-amd64. The offline Steam and NVIDIA 32-bit package helper completed successfully.

The first-boot trial used networking only after OS installation. Epic’s 0.1.7 verifier confirmed authorization for the test user, the service socket was active, GE-Proton was present, and Steam opened its sign-in screen. The progress window kept working while minimized. This trial preceded the final MOK dialog layout adjustment. Gaming Setup was unchanged.

With an empty virtual firmware database, login flagged the missing key. The Settings recovery helper queued a new request, and MOK Manager accepted the replacement code. The final Settings build opens its progress window before requesting authorization. The three disk tests preceded this focus adjustment. The final Settings executable was retested on an installed snapshot with a fresh firmware database. The prompt remained visible and authorization successfully queued enrollment.

![Epic verifier output and active service socket](eos29.png)

Real GPU acceleration, signed-in Steam runtime completion, multiplayer games, full Windows startup, BitLocker and recovery from interrupted resizing still require physical or account-specific testing. Always back up before repartitioning.
