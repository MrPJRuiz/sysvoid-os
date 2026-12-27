# sysVoid OS 0.5.0 Beta 31

[PC testing guide](../INSTALL.md) · [ISO checksum](sysvoid-os-0.5.0-beta.31-amd64.iso.sha256)

## Display support

The ISO packages sunrise, day, sunset and night at 3840 × 2160. They use the approved 1671–1672 × 941 artwork with Lanczos upscaling and a centered crop. This preserves the composition but cannot add native photographic detail. The desktop, lock screen, login screen, installer, splash and boot selector use these assets. Wider or taller displays may crop the edges to preserve proportions.

The login layout uses logical screen size so a 4K screen at 200% scaling gets the same proportions as 1080p at 100%. Settings, Start, File Explorer and Gaming Setup paint icons at the current display scale. The boot splash uses a larger wolf rendered from SVG.

## Checks

- Booted the ISO in three offline UEFI Secure Boot virtual machines. Verified the splash and live desktop at 1920 × 1080, 2560 × 1440 and 3840 × 2160. Selected each of the four scenes at every resolution and checked the desktop icons and taskbar.
- Rendered the SDDM login theme in test mode and Settings under virtual X displays, including fractional scaling and 4K at 100% and 200%.
- Exercised 253 SVG files in each theme at three icon sizes and five scale factors from 100% to 200%. The wallpaper loader also passed centered crop checks at 1920 × 1200 and 3440 × 1440.
- Rebuilt from the verified Beta 30 filesystem. The native, theme, app, graphics, compatibility, offline package, first-login and packaged-media checks passed.

The firmware menu tries 4K, 1440p, 1080p, 720p and automatic selection. The virtual firmware used 1080p on all three displays and Secure Boot restricted custom fonts. The desktop uses its own resolution after startup. Physical monitors, hot-plugging, mixed-DPI setups and native 4K firmware menus still need hardware testing.

## Desktop previews

These previews are scaled down from the 4K live VM.

![Day](day31.jpg)

![Night](night31.jpg)
