#pragma once
#include <QtCore>

struct Row { QString title, detail, action, icon; };
struct Page { QString name, icon; QList<Row> rows; QString parent; };

inline QList<Page> settingsPages(QString system, QString gpu, QString secureBoot, QString branch) {
    if (gpu.isEmpty()) gpu="Check graphics adapters";
    const QString disk=QString("%1 GiB available on the system volume").arg(QStorageInfo::root().bytesAvailable()>>30);
    const QString sb="Firmware status: "+secureBoot+"  ·  View machine owner key status";
    const QString channel="sysVoid OS  ·  "+branch+"  ·  View builds and installation notes";
    const QString kvm=QFile::exists("/dev/kvm")?"KVM device present":"KVM unavailable. Check firmware virtualization support.";
    return {
        {"Home", "home", {
            {"About", system, "@About", "pref-about"},
            {"Network and internet", "Wi-Fi, Ethernet and connection settings", "@Network and internet", "pref-net-home"},
            {"Personalization", "Change the look of your desktop", "@Personalization", "pref-style-home"},
            {"Storage", disk, "@Storage", "pref-storage"},
            {"Bluetooth", "Pair and manage wireless devices", "kcm_bluetooth", "pref-bluetooth"},
            {"Windows Mode", "Create or open a virtual machine with your Windows ISO and license", "virt-manager --connect qemu:///system", "pref-vm"},
            {"Power and battery", "Power profiles, cooling, screen timeout and sleep", "@Power and battery", "pref-power"},
            {"Secure Boot", sb, "secure", "pref-secure"},
            {"Software updates", "Review available Debian and Flatpak updates", "/usr/local/bin/plasma-discover --mode update", "pref-upgrade"}
        }, ""},
        {"System", "computer", {
            {"Display", "Resolution, scaling, graphics and night light", "@Display", "pref-display"},
            {"Sound", "Input, output and volume", "kcm_pulseaudio", "pref-sound"},
            {"Notifications", "App alerts and Do Not Disturb", "@Notifications", "pref-bell"},
            {"Power and battery", "Power profiles, cooling, screen timeout and sleep", "@Power and battery", "pref-power"},
            {"Performance", "Performance profiles and resource use", "@Performance", "pref-speed"},
            {"Storage", disk, "@Storage", "pref-storage"},
            {"Hardware Center", "Processor, graphics, memory, motherboard, drives, temperatures and hardware report", "@Hardware Center", "pref-chip"},
            {"Devices", "Browse USB and PCI devices and system information", "@Devices", "pref-ports"},
            {"Multitasking", "Windows, desktops and effects", "@Multitasking", "pref-multi"},
            {"Startup disk", "View UEFI boot order and available boot entries", "boot", "pref-boot"},
            {"Backup and Rewind", "Schedule file backups and browse earlier versions", "@Backup and Rewind", "pref-rewind"},
            {"Recovery", "Sign-in session and file recovery options", "@Recovery", "pref-recovery"},
            {"History", "View recent system warnings from this boot", "log", "pref-log"},
            {"About", system, "@About", "pref-about"}
        }, ""},
        {"Bluetooth and devices", "pref-devices", {
            {"Bluetooth", "Pair and manage wireless devices", "kcm_bluetooth", "pref-bluetooth"},
            {"Mouse", "Pointer speed and buttons", "kcm_mouse", "pref-mouse"},
            {"Touchpad", "Gestures, tapping and scrolling", "@Touchpad", "pref-touchpad"},
            {"Touchscreen", "Map touch input to a display", "kcm_touchscreen", "pref-touch"},
            {"Pen and tablet", "Stylus buttons and drawing area", "kcm_tablet", "pref-pen"},
            {"Keyboard", "Shortcuts and input options", "@Keyboard", "pref-keyboard"},
            {"Printers and scanners", "Print queues, scanners and printer setup", "@Printers and scanners", "pref-print"},
            {"Game controllers", "View connected controllers and test input", "kcm_gamecontroller", "pref-controller"},
            {"AutoPlay", "Mount removable storage automatically", "kcm_device_automounter", "pref-usb"},
            {"Thunderbolt", "Review connected devices and authorize access", "kcm_bolt", "pref-bolt"}
        }, ""},
        {"Network and internet", "pref-network", {
            {"Wi-Fi", "Wireless networks and saved passwords", "kcm_networkmanagement", "pref-wifi"},
            {"Flight mode", "Manage wireless radios in the system tray", "flight", "pref-flight"},
            {"Ethernet", "Wired connection profiles", "kcm_networkmanagement", "pref-ether"},
            {"Adapter and link speed", "Inspect network interfaces and link information", "kcmshell6 kcm_network", "pref-adapter"},
            {"Advanced network settings", "All connections, VPN, proxy and remote access", "@Advanced network settings", "pref-advanced"}
        }, ""},
        {"Personalization", "pref-personal", {
            {"Automatic theme", "Sunrise at 5 AM, day at 7 AM, sunset at 5 PM and night at 7 PM", "automatic", "pref-auto"},
            {"Themes", "Desktop appearance", "kcm_lookandfeel", "pref-themes"},
            {"Background", "Choose a lake scene or follow the time of day", "scene", "photos"},
            {"Colors", "Light, dark and accent colors", "kcm_colors", "pref-colors"},
            {"Lock screen", "Wallpaper and sign-in protection", "kcm_screenlocker", "pref-screen"},
            {"Screen saver", "Screen timeout and sleep settings", "kcm_powerdevilprofilesconfig", "pref-sleep"},
            {"Taskbar", "Customize the panel and pinned apps", "panel", "pref-panel"},
            {"Top bar", "Add a panel along the top edge", "top", "pref-top"},
            {"Widgets", "Add widgets to your desktop", "widgets", "pref-widgets"},
            {"Desktop icons", "Choose an icon theme", "kcm_icons", "pref-desk"},
            {"Fonts", "Size and rendering", "kcm_fonts", "pref-fonts"},
            {"Night light", "Warm display colors after dark", "kcm_nightlight", "pref-night"}
        }, ""},
        {"Apps", "pref-apps", {
            {"Installed apps", "Browse or remove Debian packages and Flatpaks", "/usr/local/bin/plasma-discover --mode installed", "report"},
            {"Default apps", "Browser, email, file manager and file types", "@Default apps", "pref-defaults"},
            {"Startup", "Choose what starts at sign-in", "kcm_autostart", "pref-startup"},
            {"Old app compatibility", "Legacy X11 apps running under Wayland", "kcm_kwinxwayland", "pref-legacy"},
            {"Software Store", "Search Debian and Flathub for apps", "/usr/local/bin/plasma-discover", "store"},
            {"AppImages", "Add portable apps to Start or remove them", "sysvoid-appimage", "archive"}
        }, ""},
        {"Windows apps", "pref-windows", {
            {"Windows Mode", "Create or open a virtual machine with your Windows ISO and license", "virt-manager --connect qemu:///system", "pref-vm"},
            {"Virtualization", kvm, "kvm", "info"}
        }, ""},
        {"Accounts", "pref-accounts", {
            {"Your info", "Profile photo and account name", "kcm_users", "pref-profile"},
            {"Sign-in options", "Change your account password", "kcm_users", "pref-signin"},
            {"Other users", "Add or manage local accounts", "kcm_users", "pref-users"},
            {"Session", "Restore applications after sign-in", "kcm_smserver", "taskview"}
        }, ""},
        {"Time and language", "pref-time", {
            {"Date and time", "Clock, time zone and synchronization", "kcm_clock", "calendar"},
            {"Language and region", "Display language and formats", "@Language and region", "pref-region"},
            {"Typing", "Spelling and dictionaries", "kcm_spellchecking", "pref-spell"},
            {"Typing methods", "Set up a virtual input method", "kcm_virtualkeyboard", "pref-type"},
            {"Keyboard layouts", "Input languages and layout switching", "kcm_keyboard", "pref-layouts"}
        }, ""},
        {"Gaming", "games", {
            {"Gaming Center", "Steam setup, game library, GameMode and performance overlay", "gaming", "pref-trophy"},
            {"Graphics and devices", gpu, "graphics", "pref-gpu"},
            {"Game controllers", "View connected controllers and test input", "kcm_gamecontroller", "pref-controller"},
            {"Power and battery", "Power profiles, cooling, screen timeout and sleep", "@Power and battery", "pref-power"},
            {"Anti-cheat", "Check support before installing a game", "anti", "pref-anti"}
        }, ""},
        {"Accessibility", "pref-accessibility", {
            {"Text size", "Change font sizes", "kcm_fonts", "pref-text"},
            {"Pointer", "Cursor size and theme", "kcm_cursortheme", "pref-pointer"},
            {"Screen reader", "Review screen reader settings", "kcm_access", "pref-assist"},
            {"High contrast", "Choose a high contrast color scheme", "kcm_colors", "pref-contrast"},
            {"Visual cues", "Visual bell and accessibility alerts", "kcm_access", "pref-eye"},
            {"Voice", "Microphone and audio devices", "kcm_pulseaudio", "pref-mic"},
            {"On-screen keyboard", "Input method and keyboard languages", "@On-screen keyboard", "pref-osk"},
            {"Slow and bounce keys", "Keyboard filters and modifier keys", "kcm_access", "pref-slow"},
            {"Keyboard shortcuts", "Customize keyboard commands", "kcm_keys", "pref-shortcuts"},
            {"Window rules and effects", "Magnification, animations and desktop effects", "kcm_kwin_effects", "pref-effects"}
        }, ""},
        {"Privacy and security", "pref-privacy", {
            {"Advanced protection", "Secure Boot and firmware security", "@Advanced protection", "pref-protect"},
            {"Screen lock", "Automatic locking and password protection", "kcm_screenlocker", "pref-lock"},
            {"App permissions", "Camera, microphone, location, files and internet for Flatpak apps", "@App permissions", "pref-perm"},
            {"Firewall", "Network rules and remote sign-in", "@Firewall", "pref-wall"},
            {"SSH and SFTP", "Set up remote access, trusted networks and file transfers", "sysvoid-remote", "pref-ssh"},
            {"Searching files", "Choose indexed folders", "kcm_baloofile", "pref-search"},
            {"Activity history", "Manage file and application history", "kcm_recentFiles", "pref-history"}
        }, ""},
        {"Updates", "updates", {
            {"Software updates", "Review available Debian and Flatpak updates", "/usr/local/bin/plasma-discover --mode update", "pref-upgrade"},
            {"Automatic updates", "Let the store install app and system updates in the background", "auto-updates", "backup"},
            {"Update history", "Recent package changes", "updates", "pref-changes"},
            {"What's new", channel, "repo", "pref-release"}
        }, ""},
        {"Display", "", {
            {"Advanced display", "Resolution, scaling and refresh rate", "kcm_kscreen", "pref-resolution"},
            {"Graphics driver", gpu, "graphics", "pref-driver"},
            {"Night light", "Warm display colors after dark", "kcm_nightlight", "pref-night"}
        }, "System"},
        {"Notifications", "", {
            {"Notifications from apps", "Alerts, sounds and Do Not Disturb", "kcm_notifications", "pref-alert"}
        }, "System"},
        {"Power and battery", "", {
            {"Performance and cooling", "Power profiles and hardware monitoring", "performance", "pref-fan"},
            {"More power settings", "Screen timeout, sleep and battery", "kcm_powerdevilprofilesconfig", "pref-battery"}
        }, "System"},
        {"Performance", "", {
            {"Performance and cooling", "Power profiles and hardware monitoring", "performance", "pref-fan"},
            {"Task Manager", "Processes and resource use", "sysvoid-tasks", "monitor"},
            {"GameBoost", "Open gaming profiles and launch options", "@Gaming", "pref-boost"}
        }, "System"},
        {"Storage", "", {
            {"Drive health and maintenance", "SMART information for supported disks", "kcmshell6 kcm_disks", "pref-health"},
            {"Free up space", "Find large files with Filelight", "filelight", "pref-space"},
            {"Browse storage", "Open the system volume", "sysvoid-files /", "files"}
        }, "System"},
        {"Hardware Center", "", {
            {"Devices", "Browse USB and PCI devices and system information", "@Devices", "pref-ports"},
            {"Graphics and devices", gpu, "graphics", "pref-gpu"}
        }, "System"},
        {"Devices", "", {
            {"System information", "Open KDE Info Center", "kinfocenter", "pref-deviceinfo"},
            {"USB devices", "Connected controllers and peripherals", "kcmshell6 kcm_usb", "pref-usb-list"},
            {"PCI devices", "Internal cards and adapters", "kcmshell6 kcm_pci", "pref-pci"},
            {"Graphics and devices", gpu, "graphics", "pref-gpu"}
        }, "System"},
        {"Multitasking", "", {
            {"Windows", "Focus and window behavior", "kcm_kwinoptions", "pref-focus"},
            {"Arrange windows", "Screen edges and snapping", "kcm_kwinscreenedges", "pref-arrange"},
            {"Desktops", "Manage virtual desktops", "kcm_kwin_virtualdesktops", "pref-desktops"},
            {"Window rules", "Set behavior for individual windows", "kcm_kwinrules", "pref-rules"},
            {"Window rules and effects", "Magnification, animations and desktop effects", "kcm_kwin_effects", "pref-effects"}
        }, "System"},
        {"Backup and Rewind", "", {
            {"Backup plans", "Choose folders, destinations and schedules", "kcm_kup", "pref-plans"},
            {"Restore files", "Browse versions from a Kup backup", "kup-filedigger", "pref-restore"}
        }, "System"},
        {"Recovery", "", {
            {"Restore files", "Browse versions from a Kup backup", "kup-filedigger", "pref-restore"},
            {"Session", "Restore applications after sign-in", "kcm_smserver", "taskview"},
            {"Startup disk", "View UEFI boot order and available boot entries", "boot", "pref-boot"}
        }, "System"},
        {"About", "", {
            {"Hardware Center", "Processor, graphics, memory, motherboard, drives, temperatures and hardware report", "@Hardware Center", "pref-chip"},
            {"System information", "Open KDE Info Center", "kinfocenter", "pref-deviceinfo"},
            {"Secure Boot", sb, "secure", "pref-secure"},
            {"All settings", "Open KDE System Settings", "systemsettings", "settings"}
        }, "System"},
        {"Touchpad", "", {
            {"Touchpad settings", "Tapping, sensitivity and scrolling", "kcm_touchpad", "pref-pad"},
            {"Gestures", "Configure touchscreen edge gestures", "kcm_kwintouchscreen", "pref-gestures"}
        }, "Bluetooth and devices"},
        {"Keyboard", "", {
            {"Keyboard shortcuts", "Customize keyboard commands", "kcm_keys", "pref-shortcuts"},
            {"More keyboard options", "Repeat rate and layout", "kcm_keyboard", "pref-repeat"}
        }, "Bluetooth and devices"},
        {"Printers and scanners", "", {
            {"More printer settings", "Add printers and manage print queues", "kcm_printer_manager", "pref-queue"},
            {"Scan documents", "Open Skanpage", "skanpage", "pref-scan"}
        }, "Bluetooth and devices"},
        {"Advanced network settings", "", {
            {"All connection settings", "Wi-Fi, Ethernet and VPN", "kcm_networkmanagement", "pref-connections"},
            {"Proxy", "Configure network proxy", "kcm_proxy", "pref-proxy"},
            {"SSH and SFTP", "Set up remote access, trusted networks and file transfers", "sysvoid-remote", "pref-ssh"}
        }, "Network and internet"},
        {"Default apps", "", {
            {"Choose default applications", "Browser, email and file manager", "kcm_componentchooser", "pref-choose"},
            {"Choose defaults by file type", "Manage file associations", "kcm_filetypes", "pref-types"}
        }, "Apps"},
        {"Language and region", "", {
            {"More format options", "Language, money, measurements and dates", "kcm_regionandlang", "pref-format"}
        }, "Time and language"},
        {"On-screen keyboard", "", {
            {"Virtual keyboard", "Select an on-screen input method", "kcm_virtualkeyboard", "pref-virtual"},
            {"Keyboard languages", "Choose input layouts", "kcm_keyboard", "pref-langs"}
        }, "Accessibility"},
        {"Advanced protection", "", {
            {"Secure Boot", sb, "secure", "pref-secure"},
            {"Firmware security", "Inspect hardware security features", "kcmshell6 kcm_firmware_security", "pref-firmware"}
        }, "Privacy and security"},
        {"App permissions", "", {
            {"Everything an app can reach", "Manage individual Flatpak permissions", "kcm_app-permissions", "pref-reach"}
        }, "Privacy and security"},
        {"Firewall", "", {
            {"Firewall rules", "Review incoming and outgoing connections", "kcm_firewall", "pref-fire"},
            {"SSH and SFTP", "Set up remote access, trusted networks and file transfers", "sysvoid-remote", "pref-ssh"}
        }, "Privacy and security"}
    };
}
