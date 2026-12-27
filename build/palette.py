"""Create matching Plasma schemes and icon themes in the image staging tree."""
from configparser import ConfigParser
from pathlib import Path
import re

from settings_icons import write_icons

share = Path("usr/share")
write_icons(share / "sysvoid-os/icons")
aliases = {
    "start": "sysvoid-start", "settings": "sysvoid-settings systemsettings org.kde.systemsettings preferences-system",
    "bin-open": "user-trash folder-trash trash-empty", "bin-closed": "user-trash-full trash-full",
    "files": "org.kde.dolphin dolphin folder folder-open inode-directory folder-development folder-projects folder-publicshare folder-templates system-file-manager",
    "home": "user-home folder-home", "documents": "folder-documents",
    "downloads": "folder-download folder-downloads", "games": "input-gaming applications-games folder-games",
    "photos": "gwenview org.kde.gwenview folder-pictures folder-images multimedia-photo-viewer",
    "mail": "kmail org.kde.kmail2 internet-mail", "music": "elisa org.kde.elisa folder-music multimedia-audio-player",
    "calendar": "korganizer org.kde.korganizer office-calendar x-office-calendar",
    "terminal": "utilities-terminal konsole org.kde.konsole", "notes": "kate org.kde.kate accessories-text-editor kwrite text-editor",
    "store": "plasmadiscover org.kde.discover system-software-install",
    "updates": "system-software-update", "browser": "web-browser internet-web-browser", "chromium": "chromium chromium-browser org.chromium.Chromium",
    "archive": "ark org.kde.ark utilities-file-archiver", "calculator": "accessories-calculator kcalc org.kde.kcalc",
    "pdf": "okular org.kde.okular", "capture": "spectacle org.kde.spectacle accessories-screenshot",
    "videos": "haruna org.kde.haruna folder-videos multimedia-video-player",
    "write": "libreoffice-writer", "slides": "libreoffice-impress", "tables": "libreoffice-calc",
    "remote": "virt-manager", "monitor": "utilities-system-monitor org.kde.plasma-systemmonitor ksysguard",
    "info": "kinfocenter org.kde.kinfocenter hwinfo", "partition": "partitionmanager org.kde.partitionmanager",
    "computer": "sysvoid-computer computer user-desktop", "computer-laptop": "computer-laptop", "taskview": "sysvoid-taskview",
    "backup": "system-backup", "voice": "audio-recorder",
}


def night_color(match):
    # Preserve the original hues. Brighten midtones against the dark wallpaper.
    rgb = bytes.fromhex(match[1])
    return "#" + bytes(round(c + .32 * c * (1 - c / 255)) for c in rgb).hex()


for dark in (False, True):
    theme = "SysVoidNight" if dark else "SysVoidDay"
    icons = share / "icons" / theme
    apps = icons / "scalable/apps"
    apps.mkdir(parents=True, exist_ok=True)
    (icons / "index.theme").write_text(f"""[Icon Theme]
Name={theme}
Inherits={"breeze-dark" if dark else "breeze"},hicolor
Directories=scalable/apps

[scalable/apps]
Size=48
MinSize=16
MaxSize=512
Type=Scalable
Context=Applications
""")
    for source in (share / "sysvoid-os/icons").glob("*.svg"):
        name = source.stem
        svg = source.read_text()
        if dark and name == "start":
            # Lighten the outer coat for contrast without washing out the muzzle.
            svg = svg.replace("#558ec2", "#a0ddff").replace("#294e7b", "#5087bc").replace("#142844", "#345782")
        if dark:
            svg = re.sub(r"#([a-fA-F0-9]{6})\b", night_color, svg)
        for alias in [f"sysvoid-app-{name}", *aliases.get(name, "").split()]:
            (apps / (alias + ".svg")).write_text(svg)

    schemes = share / "color-schemes"
    config = ConfigParser(interpolation=None)
    config.optionxform = str
    with (schemes / ("BreezeDark.colors" if dark else "BreezeLight.colors")).open() as f:
        config.read_file(f)
    accent = "125,197,234" if dark else "0,119,122"
    window = "44,58,73" if dark else "231,241,248"
    card = "57,74,91" if dark else "248,252,255"
    ink = "241,247,252" if dark else "21,42,56"
    for key in list(config["General"]):
        if key.startswith("Name["):
            del config["General"][key]
    config["General"]["Name"] = theme
    for group in config.sections():
        if group.startswith("Colors:"):
            section = config[group]
            for key in ("DecorationFocus", "DecorationHover", "ForegroundActive", "ForegroundLink"):
                section[key] = accent
            if group == "Colors:Selection":
                section.update(BackgroundNormal=accent, ForegroundNormal="15,34,50" if dark else "255,255,255")
            elif group == "Colors:Complementary":
                # Plasma draws the lock clock over Northern Watch even during daylight.
                section.update(BackgroundNormal="44,58,73", BackgroundAlternate="50,66,82",
                               ForegroundNormal="241,247,252", ForegroundActive="125,197,234",
                               ForegroundLink="125,197,234")
            elif group != "Colors:Tooltip":
                section.update(BackgroundNormal=window if group in ("Colors:Window", "Colors:Header") else card,
                               BackgroundAlternate="50,66,82" if dark else "221,236,244", ForegroundNormal=ink)
    if "WM" in config:
        config["WM"].update(activeBackground=window, activeForeground=ink, inactiveBackground=window)
    with (schemes / (theme + ".colors")).open("w") as f:
        config.write(f, space_around_delimiters=False)
