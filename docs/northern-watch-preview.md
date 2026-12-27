# Northern Watch preview for sysVoid OS Beta 33

This offline test image uses the Beta 33 filesystem with the new components rebuilt from the sysVoid tree. The EFI boot selector and underlying package set are unchanged. It is a preview, not a stable release.

## Settings coverage

The visual reference was the Plasma 6.8.4 build of Prism Settings 306. Its 43 Settings translation catalogs matched the copies in the build 1695 release package (305). The catalogs include 102 page contexts, including individual wizard steps. That count is not a count of sidebar entries. No Prism executable, QML, artwork or translations are installed by this change.

| Section | sysVoid implementation | Differences or further work |
| --- | --- | --- |
| Home | Machine, network and update shortcuts above six cards | Power, security and Bluetooth details use the available local probes. No one-click security scan |
| System | Grouped device, display, power, performance, storage, recovery and about links | Several controls open KDE modules. No Prism boot-selection UI |
| Bluetooth and devices | Peripheral categories and device setup | Per-device actions open platform modules |
| Network and internet | Connection status, link information, wireless radio controls, advanced networking | Bluetooth remains separate from NetworkManager |
| Personalization | Lake preview, appearance modes, accent choices, photo picker, panel editor, lock screen and Northern Watch | Panel positioning uses Plasma edit mode. No separate Prism top bar engine |
| Apps | Installed apps, defaults, startup, X11 compatibility, store and AppImages | Package management runs in Software Store |
| Windows apps | Windows Mode with Virtual Machine Manager | No per-app sandbox permission editor or mirrored folders |
| Accounts | Current picture, profile, sign-in and user management | Uses KDE user management for additional accounts |
| Time and language | Clock and region summary followed by locale and typing controls | Detailed changes use the local KDE modules |
| Gaming | Gaming Center, Steam and games, graphics driver, controllers, power and anti-cheat | Uses sysVoid GameBoost and Steam tools. No per-title compatibility database |
| Accessibility | Seeing, hearing and keyboard groups | Most adjustments use the platform dialogs |
| Privacy and security | Firmware and security settings, firewall, remote access, permissions and history | No Prism protection-level wizard. Flatpak permissions use KDE |
| Updates | Store updates, automatic updates, update history and channel link | No Prism release service, active-hours scheduler or channel switcher |

## Verification

- Booted the preview as USB in offline QEMU with OVMF Secure Boot. Installed to a blank virtual SSD. Chose Scout and verified the AccountsService icon. Retested sign-in and unlock with the corrected greeter and complementary palette on that VM.
- Verified an actual 30-second MokManager prompt on the Beta 33 boot stack using a disposable VM key. Tested the prompt separately from GPU hardware.
- Captured changing sky, tree-line and lake pixels after more than one cycle on the installed lock screen. Opened and dismissed the preview from Personalization on the final USB image. The exported video has 720 frames at 24 fps.
- Exercised the 13 sidebar sections, 36 internal pages, in-app links and back navigation. Verified the presence of the referenced settings modules and checked 135 distinct icons in each theme. This does not exercise every external action or physical peripheral.
- Checked eight profile assignments in disposable account fixtures. Also checked invalid picture names and ambiguous user accounts.
- Passed staged theme, store, file manager, offline packages, Vulkan (32 and 64 bit), stable dependencies, ABI, performance, first boot, display and Steam watcher tests. Verified the packaged graphics and screensaver files in the final image.

Repeated the offline installation from the final ISO on a second blank 80 GiB virtual disk. Booted without the USB, verified the selected Summit picture at sign-in, logged in and confirmed animation on the default lock screen. Physical NVIDIA hardware and real Windows dual boot still need testing.
