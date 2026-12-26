"""Create matching Plasma schemes and icon themes in the image staging tree."""
from configparser import ConfigParser
from pathlib import Path
import colorsys
import re

share = Path("usr/share")
aliases = {
    "start": "sysvoid-start", "settings": "sysvoid-settings systemsettings",
    "bin-open": "user-trash folder-trash", "bin-closed": "user-trash-full",
    "files": "org.kde.dolphin dolphin folder",
    "photos": "gwenview", "mail": "kmail", "music": "elisa", "calendar": "korganizer",
    "terminal": "utilities-terminal konsole", "notes": "kate", "store": "plasmadiscover",
    "archive": "ark", "calculator": "accessories-calculator", "pdf": "okular",
    "videos": "haruna", "write": "libreoffice-writer", "slides": "libreoffice-impress",
    "tables": "libreoffice-calc", "remote": "virt-manager", "report": "utilities-system-monitor",
    "computer": "sysvoid-computer", "taskview": "sysvoid-taskview",
}


def tint(match):
    rgb = bytes.fromhex(match[1])
    light = (max(rgb) + min(rgb)) / 510
    hue = .57 if dark else .50
    saturation = .24 if dark else .64
    if dark:
        light = .12 + .88 * light
    elif max(rgb) - min(rgb) < 24 or name in ("files", "photos", "start"):
        return match[0]
    return "#" + bytes(round(c * 255) for c in colorsys.hls_to_rgb(hue, light, saturation)).hex()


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
        svg = re.sub(r"#([a-fA-F0-9]{6})\b", tint, source.read_text())
        if dark and name == "start":
            svg = re.sub('stop-color="[^"]+"', 'stop-color="#e0eef9"', svg)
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
            elif group != "Colors:Tooltip":
                section.update(BackgroundNormal=window if group in ("Colors:Window", "Colors:Header") else card,
                               BackgroundAlternate="50,66,82" if dark else "221,236,244", ForegroundNormal=ink)
    if "WM" in config:
        config["WM"].update(activeBackground=window, activeForeground=ink, inactiveBackground=window)
    with (schemes / (theme + ".colors")).open("w") as f:
        config.write(f, space_around_delimiters=False)
