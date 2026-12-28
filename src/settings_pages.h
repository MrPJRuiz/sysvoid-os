#pragma once
#include <QtCore>

struct Row { QString title, detail, action, icon; };
// Each destination owns its controls. Parts are also aliases for older links.
struct Page {
    QString name, icon;
    QList<Row> rows;
    QString parent;
    QStringList parts;
    QString keywords;
};

inline QList<Page> settingsPages(QString branch) {
    const QString channel="sysVoid OS  ·  "+branch+"  ·  Release notes";
    return {
        {"Home", "home", {
        }, "", {"Home"}, ""},
        {"Gaming", "games", {
            {"Compatibility", "Anti-cheat readiness, TPM and IOMMU status. Check readiness before installing a game.", "@Compatibility", "pref-anti"},
        }, "", {"Gaming", "Gaming Center", "Steam and games"}, "GameBoost launch options recovery restore FPS stats overlay MangoHud 32-bit Steam Gaming Setup GE-Proton Steam Linux Runtime 4 Proton Easy Anti-Cheat game library gaming center graphics profiles"},
        {"System", "computer", {
            {"Display", "Refresh rate, scaling, multiple monitors and Night Light", "@Display", "pref-display"},
            {"Graphics drivers", "GPU, driver updates and rollback", "@Graphics drivers", "pref-driver"},
            {"Sound", "Speakers, headphones, microphone and audio effects", "@Sound", "pref-sound"},
            {"Power & performance", "Power profiles, battery, cooling, sleep, benchmark and Task Manager", "@Power & performance", "pref-power"},
            {"Storage", "Drive health, cleanup, shader cache and SSD maintenance", "@Storage", "pref-storage"},
            {"Notifications", "Per-app alerts, sounds, badges, Do Not Disturb and quiet hours.", "@Notifications", "pref-bell"},
            {"Date, time & region", "Clock, time zone, language and regional formats", "@Date, time & region", "pref-time"},
            {"About this PC", "System information, hardware report, sensors and warnings", "@About this PC", "pref-about"},
        }, "", {}, ""},
        {"Devices", "pref-devices", {
            {"Bluetooth", "Pair, remove and manage wireless devices.", "@Bluetooth", "pref-bluetooth"},
            {"Mouse & touchpad", "Pointer speed, clicks, scrolling, gestures and supported mouse profiles in Piper.", "@Mouse & touchpad", "pref-mouse"},
            {"Keyboard & typing", "Languages, shortcuts, spelling and on-screen keyboard", "@Keyboard & typing", "pref-keyboard"},
            {"Touch & pen", "Touchscreen mapping, screen gestures, tablet area, stylus buttons and calibration.", "@Touch & pen", "pref-pen"},
            {"Controllers & lighting", "Game controllers, wheel input tests and OpenRGB.", "@Controllers & lighting", "pref-trophy"},
            {"Printers & scanners", "Printer setup, queues and document scanning.", "@Printers & scanners", "pref-print"},
            {"USB & external devices", "AutoPlay, removable storage and Thunderbolt authorization.", "@USB & external devices", "pref-usb"},
        }, "", {}, ""},
        {"Network", "pref-network", {
            {"Connections", "Wi-Fi, Ethernet, flight mode and adapter status", "@Connections", "pref-wifi"},
            {"Advanced connections", "VPN, IP, DNS, routing and proxy", "@Advanced connections", "pref-advanced"},
            {"SSH & SFTP", "Guided setup, trusted networks, access, file transfers and service status.", "@SSH & SFTP", "pref-ssh"},
        }, "", {}, ""},
        {"Personalization", "pref-personal", {
            {"Appearance", "Choose a theme, set your accent color and follow local daylight.", "@Appearance", "pref-themes"},
            {"Wallpaper", "Use a lake scene, pick your own photo or rotate a folder of pictures.", "@Wallpaper", "photos"},
            {"Desktop & panels", "Choose which icons and widgets appear on your desktop and taskbar.", "@Desktop & panels", "pref-desk"},
            {"Windows & multitasking", "Organize windows, switch between desktops and adjust animations.", "@Windows & multitasking", "pref-multi"},
            {"Lock screen & screen saver", "Choose a lock screen photo, show local weather or reduce screen saver motion.", "@Lock screen & screen saver", "pref-screen"},
        }, "", {}, ""},
        {"Apps", "pref-apps", {
            {"Installed apps", "Manage apps, Software Store and AppImages", "@Installed apps", "report"},
            {"Default apps", "Default programs and file associations.", "@Default apps", "pref-defaults"},
            {"Startup apps", "Applications and scripts that start at sign-in.", "@Startup apps", "pref-startup"},
            {"Windows Mode", "Windows virtual machines and KVM status", "@Windows Mode", "pref-vm"},
            {"Legacy Linux apps", "X11 compatibility on Wayland", "@Legacy Linux apps", "pref-windows"},
        }, "", {}, ""},
        {"Accounts & security", "pref-accounts", {
            {"Users & profile", "Profile photo, account details, other users and account management.", "@Users & profile", "pref-profile"},
            {"Sign-in & locking", "Password, automatic locking and session restore", "@Sign-in & locking", "pref-signin"},
            {"Device security", "Secure Boot, driver keys and firmware", "@Device security", "pref-protect"},
            {"Firewall", "Incoming and outgoing rules. Link to SSH & SFTP for remote access setup.", "@Firewall", "pref-wall"},
            {"App permissions", "Application access to files, devices and other resources.", "@App permissions", "pref-perm"},
            {"Search & history", "Indexing, activity history and recent files", "@Search & history", "pref-search"},
        }, "", {}, ""},
        {"Accessibility", "pref-accessibility", {
            {"Vision", "Screen reader, pointer, text size and contrast", "@Vision", "pref-text"},
            {"Hearing", "Visual alerts and accessibility sounds", "@Hearing", "pref-eye"},
            {"Typing & movement", "Sticky, slow and bounce keys, shortcuts and motion", "@Typing & movement", "pref-osk"},
        }, "", {}, ""},
        {"Updates & recovery", "updates", {
            {"Software updates", "Check for updates, automate installation and view history", "@Software updates", "pref-upgrade"},
            {"Backup & restore", "Backup schedules and previous file versions", "@Backup & restore", "pref-rewind"},
            {"Recovery", "Boot information, file and session recovery", "@Recovery", "pref-recovery"},
        }, "", {}, ""},
        {"Compatibility", "", {
        }, "Gaming", {"Anti-cheat"}, ""},
        {"Display", "", {
            {"Advanced display", "Resolution, scaling and refresh rate", "kcm_kscreen", "pref-resolution"},
        }, "System", {"Display", "Night light"}, ""},
        {"Graphics drivers", "", {
        }, "System", {"Graphics driver"}, ""},
        {"Sound", "", {
        }, "System", {"Sound"}, "Voice Audio routing equalizer"},
        {"Power & performance", "", {
            {"More power settings", "Screen dimming, sleep, lid and power button", "kcm_powerdevilprofilesconfig", "pref-battery"},
        }, "System", {"Power and battery"}, "performance and cooling preloading launch cache zram compressed memory fans"},
        {"Storage", "", {
            {"Drive health and maintenance", "SMART information for supported disks", "kcmshell6 kcm_disks", "pref-health"},
            {"Browse storage", "Open the system volume", "sysvoid-files /", "files"},
        }, "System", {"Storage", "Free up space"}, "TRIM Mesa"},
        {"Notifications", "", {
            {"Notifications from apps", "Alerts, sounds and Do Not Disturb", "kcm_notifications", "pref-alert"},
        }, "System", {"Notifications"}, ""},
        {"Date, time & region", "", {
            {"More format options", "Language, money, measurements and dates", "kcm_regionandlang", "pref-format"},
        }, "System", {"Date and time", "Language and region"}, "Time and language currency money timezone"},
        {"About this PC", "", {
            {"System information", "Open KDE Info Center", "kinfocenter", "pref-deviceinfo"},
            {"USB devices", "Connected controllers and peripherals", "kcmshell6 kcm_usb", "pref-usb-list"},
            {"PCI devices", "Internal cards and adapters", "kcmshell6 kcm_pci", "pref-pci"},
            {"All settings", "Open KDE System Settings", "systemsettings", "settings"},
        }, "System", {"About", "Hardware Center", "History"}, ""},
        {"Bluetooth", "", {
        }, "Devices", {"Bluetooth"}, ""},
        {"Mouse & touchpad", "", {
            {"Touchpad settings", "Tapping, sensitivity and scrolling", "kcm_touchpad", "pref-pad"},
        }, "Devices", {"Mouse", "Touchpad"}, ""},
        {"Keyboard & typing", "", {
            {"Keyboard shortcuts", "Customize keyboard commands", "kcm_keys", "pref-shortcuts"},
            {"Keyboard layouts", "Input languages and layout switching", "kcm_keyboard", "pref-layouts"},
            {"Virtual keyboard", "Select an on-screen input method", "kcm_virtualkeyboard", "pref-virtual"},
        }, "Devices", {"Keyboard", "Typing", "On-screen keyboard"}, ""},
        {"Touch & pen", "", {
            {"Touchscreen", "Map touch input to a display", "kcm_touchscreen", "pref-touch"},
            {"Gestures", "Configure touchscreen edge gestures", "kcm_kwintouchscreen", "pref-gestures"},
            {"Pen buttons and calibration","Stylus actions","kcm_tablet","pref-calibrate"},
        }, "Devices", {"Pen and tablet"}, ""},
        {"Controllers & lighting", "", {
            {"Game controllers", "View connected controllers and test input", "kcm_gamecontroller", "pref-controller"},
        }, "Devices", {}, ""},
        {"Printers & scanners", "", {
            {"More printer settings", "Add printers and manage print queues", "kcm_printer_manager", "pref-queue"},
            {"Scan documents", "Open Skanpage", "skanpage", "pref-scan"},
        }, "Devices", {"Printers and scanners"}, ""},
        {"USB & external devices", "", {
            {"Thunderbolt", "Review connected devices and authorize access", "kcm_bolt", "pref-bolt"},
        }, "Devices", {"AutoPlay"}, ""},
        {"Connections", "", {
            {"Adapter and link speed", "Inspect network interfaces and link information", "kcmshell6 kcm_network", "pref-adapter"},
            {"Flight mode", "Wi-Fi and mobile network radios", "flight", "pref-flight"},
        }, "Network", {"Wi-Fi", "Ethernet"}, ""},
        {"Advanced connections", "", {
            {"All connection settings", "Wi-Fi, Ethernet and VPN", "kcm_networkmanagement", "pref-connections"},
            {"Proxy", "Configure network proxy", "kcm_proxy", "pref-proxy"},
        }, "Network", {"Advanced network settings"}, ""},
        {"SSH & SFTP", "", {
        }, "Network", {"SSH and SFTP"}, "remote access wizard"},
        {"Appearance", "", {
        }, "Personalization", {"Themes", "Colors", "Fonts"}, "Text size high contrast sunrise sunset location solar latitude longitude city schedule"},
        {"Wallpaper", "", {
        }, "Personalization", {"Background"}, ""},
        {"Desktop & panels", "", {
        }, "Personalization", {"Desktop icons", "Taskbar", "Top bar"}, ""},
        {"Windows & multitasking", "", {
            {"Windows", "Focus and window behavior", "kcm_kwinoptions", "pref-focus"},
            {"Arrange windows", "Screen edges and snapping", "kcm_kwinscreenedges", "pref-arrange"},
            {"Desktops", "Manage virtual desktops", "kcm_kwin_virtualdesktops", "pref-desktops"},
            {"Window rules", "Set behavior for individual windows", "kcm_kwinrules", "pref-rules"},
            {"Window rules and effects", "Magnification, animations and desktop effects", "kcm_kwin_effects", "pref-effects"},
        }, "Personalization", {"Multitasking"}, ""},
        {"Lock screen & screen saver", "", {
        }, "Personalization", {"Lock screen", "Screen saver"}, "reduced motion battery"},
        {"Installed apps", "", {
            {"Software Store", "Search Debian and Flathub for apps", "/usr/local/bin/plasma-discover", "store"},
            {"AppImages", "Add portable apps to Start or remove them", "sysvoid-appimage", "archive"},
        }, "Apps", {"Installed apps"}, ""},
        {"Default apps", "", {
            {"Choose default applications", "Browser, email and file manager", "kcm_componentchooser", "pref-choose"},
            {"Choose defaults by file type", "Manage file associations", "kcm_filetypes", "pref-types"},
        }, "Apps", {"Default apps"}, ""},
        {"Startup apps", "", {
        }, "Apps", {"Startup"}, ""},
        {"Windows Mode", "", {
        }, "Apps", {"Windows Mode"}, "Windows apps Virtualization"},
        {"Legacy Linux apps", "", {
            {"Old app compatibility", "Legacy X11 apps running under Wayland", "kcm_kwinxwayland", "pref-legacy"},
        }, "Apps", {}, ""},
        {"Users & profile", "", {
        }, "Accounts & security", {"Your info", "Other users"}, ""},
        {"Sign-in & locking", "", {
            {"Session", "Restore applications after sign-in", "kcm_smserver", "taskview"},
        }, "Accounts & security", {"Sign-in options", "Screen lock"}, "session"},
        {"Device security", "", {
            {"Firmware security", "Inspect hardware security features", "kcmshell6 kcm_firmware_security", "pref-firmware"},
        }, "Accounts & security", {"Secure Boot"}, "Advanced protection MOK enrollment firmware"},
        {"Firewall", "", {
            {"Firewall rules", "Review incoming and outgoing connections", "kcm_firewall", "pref-fire"},
        }, "Accounts & security", {"Firewall"}, ""},
        {"App permissions", "", {
            {"Everything an app can reach", "Manage individual Flatpak permissions", "kcm_app-permissions", "pref-reach"},
        }, "Accounts & security", {"App permissions"}, ""},
        {"Search & history", "", {
            {"Activity history", "Manage file and application history", "kcm_recentFiles", "pref-history"},
        }, "Accounts & security", {"Searching files"}, "quiet background indexing privacy"},
        {"Vision", "", {
            {"Screen reader", "Review screen reader settings", "kcm_access", "pref-assist"},
            {"Pointer", "Cursor size and theme", "kcm_cursortheme", "pref-pointer"},
        }, "Accessibility", {}, "high contrast"},
        {"Hearing", "", {
        }, "Accessibility", {}, ""},
        {"Typing & movement", "", {
        }, "Accessibility", {}, ""},
        {"Software updates", "", {
            {"Automatic updates", "Let the store install app and system updates in the background", "auto-updates", "backup"},
            {"What's new", channel, "repo", "pref-release"},
        }, "Updates & recovery", {"Updates", "Update history"}, ""},
        {"Backup & restore", "", {
            {"Backup plans", "Choose folders, destinations and schedules", "kcm_kup", "pref-plans"},
            {"Restore files", "Browse versions from a Kup backup", "kup-filedigger", "pref-restore"},
        }, "Updates & recovery", {"Backup and Rewind"}, ""},
        {"Recovery", "", {
            {"Startup disk", "View UEFI boot order and available boot entries", "boot", "pref-boot"},
        }, "Updates & recovery", {"Recovery"}, ""},
    };
}
