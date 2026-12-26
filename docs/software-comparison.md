# Software comparison for Beta 25

Compared the [Prism OS Flow 3 list](https://www.sysvoid.com/prism-os/#versions) with the [sysVoid OS package manifest](debian-packages.tsv) on December 26, 2026. Version numbers below omit distribution revisions. The NVIDIA packages and gaming setup downloads are separate from the live package manifest.

| Component | Prism OS | sysVoid OS Beta 25 |
| --- | --- | --- |
| Plasma, KDE Frameworks, Qt, Wayland | 6.8.4, 6.32.0, 6.11.2, 1.26.0 | 6.8.4, 6.33.0, 6.11.2, 1.26.0 |
| Chromium | 156.0.8078.159 | 159.0.8154.112 via Flatpak |
| LibreOffice | 26.8.4.1 | 26.8.4.1 |
| OpenSSH | 10.6p2 | Same, with SFTP |
| BlueZ, PipeWire, WirePlumber | 5.88, 1.6.12, 0.5.21 | Same |
| Mesa | 26.3.3 | Same |
| Vulkan loader | 1.4.372.0 | 1.4.372.0 |
| NVIDIA driver | 620.85.02 | 620.85.02 offline bundle |
| Steam | Gaming setup | Gaming Setup |
| GE-Proton | 11-19 | 11-20 for x86-64 through Gaming Setup |
| Steam Linux Runtime | 4 | 4.0 managed by Steam on demand |
| Debian | 13.8 | sid with selected experimental packages |
| Kernel | 7.4 installed, 7.3.10 live fallback | 7.4 live and installed |
| Calamares, SQLite, systemd | 3.4.3, 3.55.0, 263 | Same |
| Python | 3.14.11 and 3.15.3 | Same interpreter versions |
| MokManager and mokutil | 16.1 and 0.7.3 | 16.1 and 0.7.3 |
| GRUB | UEFI 2.14, USB BIOS 2.16 | 2.14 for both |
| Plymouth | 26.134.222 | Not included |
| dracut | 113 | initramfs-tools 0.151 with dracut-install 113 as a helper |

## Recommendations

Use [GE-Proton 11-20](https://github.com/GloriousEggroll/proton-ge-custom/releases/tag/GE-Proton11-20) as an optional compatibility tool for Windows games that have trouble with Valve Proton. Leave working games on their existing settings. The release archive declares Steam application 4183110 as a requirement, so [Steam Linux Runtime 4](https://github.com/ValveSoftware/steam-runtime) is handled by Steam. The Easy Anti-Cheat runtime is a separate component.

Keep the current boot chain for this release. Plymouth is a graphical splash, and replacing the initramfs generator changes early boot and recovery. Neither is required for the gaming tools. Keep the tested NVIDIA bundle and paired 32-bit graphics packages together until a driver change passes kernel module, Secure Boot and offline installation tests. A comparison with Prism alone does not establish that a newer boot component or driver is compatible.
