# sysVoid OS 0.5.0 Beta 34

[PC test guide](../INSTALL.md) · [SHA-256](sysvoid-os-0.5.0-beta.34-amd64.iso.sha256)

This is an incremental build from the verified Beta 33 Northern Watch filesystem. Settings and SSH were rebuilt from sysVoid sources. The image was repacked and the boot media rebuilt. The base packages, signed boot chain and installed OS selector remain unchanged.

## Settings coverage

The reference was Prism build 1695. The comparison used rendered screens and user-facing labels. The 43 Settings translation catalogs matched those in the Plasma preview. The sysVoid implementation uses C++ and Qt, existing sysVoid services and KDE configuration modules. It includes no Prism implementation. Module interiors follow KDE, so counts below measure sysVoid coverage, not an exact visual or functional match to every reference control.

| Section | Available in Beta 34 |
| --- | --- |
| Home | PC, network, updates, appearance, security, storage, Bluetooth, Windows Mode and power shortcuts |
| System | Display, graphics and driver enrollment, audio, notifications, power, cooling, performance, volumes, cleanup, hardware, devices, multitasking, Kup backups, recovery, logs and PC details |
| Bluetooth and devices | Pairing, mouse and click behavior, touchpad, touch, pen, keyboard, printing, scanning, AutoPlay and Thunderbolt |
| Network and internet | Wi-Fi radio, Ethernet, adapters, addresses, connection profiles, flight mode, proxy and SSH/SFTP |
| Personalization | Automatic appearance, desktop icons, panels, widgets, themes, scene and photo selection, colors, screen locking, Northern Watch, fonts and night light |
| Apps | Application list, defaults, file types, startup, X11 compatibility, Software Store and AppImages |
| Windows apps | KVM availability and Windows Mode through Virtual Machine Manager |
| Accounts | Pictures, password, screen lock, local accounts and session restore |
| Time and language | Date, time zone, region, formatting, dictionaries, typing and keyboard layouts |
| Gaming | Game library, GameBoost, setup, graphics, controllers, power and local anti-cheat prerequisites |
| Accessibility | Text, pointer, contrast, screen reader, audio, visual alerts, virtual keyboard, key filters and effects |
| Privacy and security | Secure Boot, firmware, screen lock, Flatpak permissions, firewall, remote access, search and history |
| Updates | Software Store, automatic updates, package history and project link |

### Where to find the detailed controls

| Reference area | Route in sysVoid Settings | Limits |
| --- | --- | --- |
| Display, graphics and night light | System → Display | Resolution, scaling and multi-screen layout use the display module. HDR and refresh modes depend on the driver and display. |
| Sound and notifications | System → Sound or Notifications | Volume and mute target the current default devices. The mixer and notification module handle individual apps. |
| Power, advanced power and cooling | System → Power and battery | PowerDevil handles display dimming, the power button, lid and sleep actions. The PC determines available profiles. |
| Window arrangement, desktops and hot corners | System → Multitasking | Uses KWin rules and screen edges. |
| Storage and free space | System → Storage → Free up space | Reviews files in Filelight and File Explorer. No automatic bulk removal. |
| Device details | System → Hardware Center or Devices | Hardware reports and USB and PCI views depend on the devices present. |
| Mouse, pen, touch and gestures | Bluetooth and devices → device category | The touchpad gesture link configures screen edges. It does not remap arbitrary trackpad gestures. |
| Printers and AutoPlay | Bluetooth and devices → Printers and scanners or AutoPlay | The print module manages queues. Skanpage launches separately. Device actions and automatic mounting have separate controls. |
| Search, recent files and permissions | Privacy and security → Searching files, Activity history or App permissions | Per-app permissions cover Flatpaks. Native apps have no equivalent general permission editor here. |
| Key filters, voice and on-screen keyboard | Accessibility | Slow and bounce keys use the accessibility module. Voice opens microphone settings. No dedicated speech voice library. |
| Languages, formats and typing | Time and language | Regional formats share one editor. Typing uses the installed spell checker. |
| Lock screen and sign-in | Personalization → Lock screen or Accounts → Sign-in options | Password changes and lock timing use separate modules. No custom biometric setup wizard. |
| Update history and release notes | Updates → Update history or What's new | Reads local APT and Flatpak history. Release information opens the project repository. |

## Differences

- No Prism OS selector settings. Recovery can show firmware boot entries read-only.
- No Prism phone link, Start menu engine, edge widgets, dedicated top bar service or additional screensaver collection. Panel and widget editing uses Plasma.
- No Prism Windows app sandbox, mirrored folders, conflict handling or per-app USB and permission broker. Windows Mode uses a VM.
- No Prism protection wizard, custom sign-in PIN, security-key workflow, encryption setup or lockdown profiles. Driver key enrollment is separate.
- No Prism system snapshots, build rollback or factory reset. Kup handles file backups.
- No Prism-specific driver channels, Wi-Fi repair packages, Xbox adapter installer, custom Proton distribution or game-by-game anti-cheat database. The anti-cheat page reports local prerequisites rather than guiding firmware changes.
- No Prism update service, channel switcher, pause schedule, active hours or integrated release feed.
- Some matching features have different controls. For example, DNS uses the network connection editor, accessibility uses KDE modules and package changes use Software Store. No built-in speed test.

## Verification

The navigation check visited 62 pages across 13 sections and exercised links, Back and search. The icon check rendered 135 distinct icons per theme. All 59 embedded KDE module probes opened and exited in separate X11 sessions. These launch checks do not validate every setting. The isolated environment lacked a full desktop bus, PipeWire and portal mounts.

Thirteen staged suites passed, including checks of 6,210 ELF files, both Vulkan architectures, display scaling, first boot, power and offline dependencies. Separate checks covered all eight account pictures, the lock screen and the MOK timeout configuration. The packaged-media test compared selected files with staging and verified the NVIDIA, 32-bit NVIDIA, compatibility, Steam and Mesa bundles in the ISO. The exported ISO passed SHA-256 verification.

All five native tests passed. Two offline installations ran in QEMU with Secure Boot and blank 80 GiB virtual disks. The first exposed a stale account photo and a duplicate Mouse breadcrumb. After fixing both, the revised ISO installed, booted from disk without the USB and reached the desktop. The new picture remained visible in Accounts, the logout dialog and the login screen. Back prompted before discarding a mouse change. The earlier run also verified that the floating taskbar setting persisted when reopened.

No physical PC, Windows partition resize, live NVIDIA card or actual MOK enrollment was tested in this pass. The VM used VirtIO graphics. Treat this as test media for a spare disk.
