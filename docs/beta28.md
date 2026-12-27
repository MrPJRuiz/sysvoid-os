# sysVoid OS 0.5.0 Beta 28

[ISO SHA-256](sysvoid-os-0.5.0-beta.28-amd64.iso.sha256) · [PC test guide](../INSTALL.md) · [Package versions](debian-packages.tsv)

## Performance

The signed Linux 7.4 kernel remains the default. LZ4 ZRAM uses half of usable memory up to 8 GiB of logical capacity and allocates memory as needed. The image enables weekly TRIM, selects supported nonrotating drive schedulers, uses socket activation for VM services and sets a 2 GiB Mesa shader cache limit. GameMode requests higher CPU and I/O priority for games. Hardware and permission limits still apply.

Open **Settings → Gaming → Graphics and devices → Performance** for compressed memory, Task Manager and a local CPU and timer test. Task Manager can sort by CPU or resident memory, filter processes and request a graceful exit from a process owned by your account.

## GameBoost

![GameBoost settings](gaming28.png)

Leave **Enable GameBoost for Steam games** selected. Exit native Steam fully after signing in to let sysVoid update supported launch options. Existing unrecognized options are preserved. For other desktop launches, use `sysvoid-boost command [arguments]`. Sandboxed launchers and games that detach from their launcher can behave differently.

| Profile | Behavior |
| --- | --- |
| Automatic | Gaming on AC power and Eco on battery |
| Eco | Requests power saving without GameMode |
| Balanced | Keeps the desktop power policy without GameMode |
| Gaming | Starts GameMode and requests performance power if available |
| Competitive | Adds low-latency driver hints for compatible NVIDIA and Mesa Vulkan titles |
| Custom | Pick GameMode, indexing pause, quiet notifications, sleep blocking and Store deferral separately |

The first game controls the session until the last tracked process exits. Power requests follow changes in battery state. Launch wrappers and GPU selection take effect on the next launch. Automatic Store installations wait before starting. Active downloads and manual updates continue. Plasma may still display critical alerts. Only indexing that GameBoost froze is resumed. The overlay defaults off. The optional FPS cap requires MangoHud support.

## Graphics and devices

![Graphics controls](graphics28.png)

* **Graphics** shows adapters, driver information, Secure Boot status and available GPU sensors. Use Software Store for available updates. Check rollback validates bundled drivers and simulates restoring newer installed packages to the ISO versions. Review the changes before authorizing a downgrade. This cannot recover unrelated packages or guarantee that a later kernel supports an older driver.
* **Displays** links to per-monitor scaling, HDR and adaptive sync. The optional highest-refresh trial keeps the resolution and asks for confirmation within 15 seconds. An unconfirmed change requests restoration of the prior mode. The automatic trial is off by default.
* **Devices** opens controller and wheel tests, Bluetooth, keyboard settings, Piper and OpenRGB. Cooling presets appear when the firmware advertises them. Raw fan curves stay under firmware control.
* **Audio** links to output and input profiles, surround routing and EasyEffects for microphone processing and EQ. Effects require user selection. Support depends on the hardware and installed effects.

## Desktop

The wolf splash covers startup, restart and shutdown. The installer uses the time-based lake scenes. The lock screen follows the desktop scene. Plasma handles wallpaper transitions. Use **Settings → Accessibility** for reduced motion and the optional sign-in sound. The desktop ships with short interface sounds and a notification history panel in the taskbar.

## Verification

This image was remastered from the Beta 27 realistic edition. Native programs and the Store notifier were rebuilt. The project build scripts also describe the full build from a fresh container.

* All four CTest suites and the eight staged system checks passed. The dependency scan covered 5,942 ELF files. Both Vulkan loader architectures ran against the CPU renderer.
* A separate mount namespace simulated newer versions of all six Mesa packages and verified the offline downgrade plan. No physical GPU drivers were downgraded.
* GameBoost held update deferral across overlapping processes and released it after the last process was killed. In the live desktop a wrapped test process activated GameMode and a sleep inhibitor. The session released them after exit. A test notification appeared in the new history panel.
* The ISO checker validated the signed boot files and verified the NVIDIA, Mesa, Steam and 32-bit package caches inside the image. The exported file passed an independent Windows SHA-256 check.

A no-network Calamares installation completed on a blank 80 GiB virtual disk with Secure Boot on. With the USB removed, GRUB, Plymouth, login, the desktop and the first-run Gaming Setup all loaded. The installed machine used a 512 MiB EFI partition and plain ext4. TRIM was enabled, LZ4 ZRAM was active, and both system and user failed-unit lists were empty. The installed system reported 5.331 seconds in systemd. GameMode started and stopped with the test process under the new account.

### Virtual machine measurements

KVM with six virtual CPUs, 8 GiB RAM, virtual USB, UEFI Secure Boot and no network adapter. The startup totals below measure kernel plus userspace through systemd, excluding firmware and login. Each row is one sample.

| Live boot | Startup | 99th percentile wake delay | Integer loop |
| --- | ---: | ---: | ---: |
| Beta 27 realistic | 8.420 s | — | — |
| Beta 28 candidate, default scheduling | 9.056 s | 302 µs | 332 ms |
| Beta 28, one-time full preemption test | 8.703 s | 146 µs | 337 ms |

The candidate had 1,054 MiB in use versus 1,046 MiB for Beta 27. ZRAM showed 3,926 MiB of swap capacity and no failed system units. VM scheduling, caching and background load affect these results. The lower wake delay alone does not justify changing the kernel default. Game frame rates and input latency require real hardware measurements.

### Physical testing still needed

Test a signed-in Steam title, AMD, Intel and NVIDIA acceleration, MOK enrollment, multi-monitor changes, HDR, VRR, laptop power transitions, Bluetooth and USB peripherals on spare hardware. Windows coexistence and shrinking were not rerun for this build. Keep backups and recovery keys before disk testing.
