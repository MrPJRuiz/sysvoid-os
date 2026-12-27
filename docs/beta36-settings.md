# Beta 36 settings comparison and acceptance plan

See the [Beta 36 release report](beta36.md) for the subsequent ISO and validation results. This document describes the earlier baseline.

Baseline is sysVoid Beta 35 and Prism build 1695 (revision 63639927be078731ee3bec47e26c4258e93f7285). The scope is visual and behavioral comparison only. Use original sysVoid C++ and the existing day and night theme. Leave the OS selector alone and retain the [feature exclusions](beta34.md#differences).

**Known differences.** The sysVoid header and navigation wrap native KDE editors. The clearest remaining gaps are monitor placement and mirroring, per-app alerts, recurring quiet hours, wallpaper and lock-screen editing, advanced input devices, DNS, power actions, file associations, window rules, locale and manual time, accessibility and app privacy. Beta 35 already has a timed display rollback, inline Night light strength and schedule, timed Do Not Disturb and basic lock controls. Preserve those working paths.

**Verification scope.** The following checklist covers every KDE route found in the source. Each identifier omits the common `kcm_` prefix. A route means an editor still depends on KDE. It does not establish that every detail differs. For each item, compare the same state on the reference and sysVoid before changing it. Where the reference delegates to KDE too, verify the destination, framing, navigation and apply behavior. Keep sysVoid-only functions separate.

| Area | KDE editors to compare | Work and acceptance checks |
| --- | --- | --- |
| Display | kscreen, nighttime | Drag screens, align edges, mirror, set primary and recover from hot unplug. Confirm or revert the complete layout. Check sunset and manual schedules across midnight. |
| Sound and alerts | pulseaudio, soundtheme, notifications | Match device and per-app routing, sample playback and alert overrides. Add recurring quiet hours with a visible end time and restore prior state. |
| Power and session | powerdevilprofilesconfig, smserver | Separate AC, battery and low charge. Verify lid, sleep, timeout and session restore after login. |
| Windows | kwinoptions, kwinrules, kwin_virtualdesktops, kwin_effects, kwinscreenedges, kwintouchscreen, kwinxwayland | Compare focus, edge actions, rule order, desktops, animations and X11 compatibility. Test on Wayland with both native and XWayland windows. |
| Personalization | wallpaper, screenlocker, colors, cursortheme, desktoptheme, icons, lookandfeel, style, kwindecoration, fonts, fontinst | Match previews, selection, restore defaults and cancel. Verify per-monitor wallpaper, lock and unlock, scaling and the four time-of-day scenes. |
| Input | mouse, touchpad, keyboard, keys, touchscreen, tablet, virtualkeyboard, gamecontroller | Match per-device rows and live tests. Check shortcut conflicts, gestures, stylus mapping, hotplug and missing hardware. |
| Devices | bluetooth, bolt, printer_manager, device_automounter, solid_actions | Pair and forget, authorize devices, check print queues and per-media actions. Verify cancellation and revoked access. |
| Storage and backup | disks, kup | Compare drive information, backup plan, status and restore to a temporary folder. Preserve file backup semantics. |
| Connectivity | networkmanagement, network, proxy | Compare network details, Wi-Fi, VPN, DNS, IPv4/IPv6, proxy and reconnect behavior. Check offline state and failed credentials. |
| Applications | componentchooser, filetypes, autostart, plasmasearch, baloofile | Match default selection, associations, startup toggles, search providers, indexing exclusions and reset. Verify with a real file and a fresh login. |
| Privacy and security | app-permissions, recentFiles, firewall, firmware_security | Compare Flatpak permissions, history retention and exceptions, firewall and read-only firmware status. Confirm changes via each backend. Handle denied authorization and missing services. |
| Accounts and accessibility | users, access | Compare avatars, account editing, keyboard assistance and visual alerts. Check non-admin sessions, keyboard navigation and screen reader labels. |
| Language and clock | regionandlang, clock, spellchecking | Validate manual and network time, zone map, keyboard and spelling settings, US formats and 12-hour display. |
| Hardware | pci, usb | Compare bus hierarchy, hardware details, refresh, unplug and empty states. |

## Release checks

1. Record paired screenshots and control inventories on the same hardware at 1080p, 1440p and 4K. Include light, dark, fractional scale, empty and error states. Track intentional branding differences separately.
2. Replace only confirmed mismatches with sysVoid controls. Keep KScreen, KWin, PowerDevil, NetworkManager, KConfig, PipeWire and authorization services responsible for system changes. Preserve search, Back, Apply, Cancel and Defaults.
3. Write each setting, read it independently, reopen the page, sign out and verify persistence. Restore the test account between cases. Exercise hardware-specific changes on matching devices.
4. Re-run the 59 launch checks and investigate QML errors before the offline install, Secure Boot, NVIDIA, MOK and dual-boot regression suite. Passing launch checks alone cannot establish visual or functional parity.
