"""Original 32-unit SVG artwork for the sysVoid Settings interface."""
from pathlib import Path

colors = {
    "blue": ("#68dcff", "#228ff9", "#154ed0"),
    "teal": ("#5ceddf", "#0cb5bb", "#006689"),
    "green": ("#80f6bd", "#25c584", "#087760"),
    "purple": ("#d39bff", "#9954f3", "#5624bc"),
    "pink": ("#ffa3c4", "#fa5088", "#bd174d"),
    "gold": ("#ffe783", "#ffac31", "#e86411"),
    "steel": ("#c6e4ff", "#8caad2", "#44638e"),
    "ink": ("#536d94", "#2b4263", "#12223b"),
    "ice": ("#ffffff", "#edfaff", "#b4d7f7"),
}


def paint(c):
    return f"url(#{c})" if c in colors else c


def box(x,y,w,h,r,c):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{paint(c)}"/>'


def dot(x,y,r,c):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{paint(c)}"/>'


def path(d,c):
    return f'<path d="{d}" fill="{paint(c)}"/>'


def line(d,c="#fff",w=2.2):
    return f'<path d="{d}" fill="none" stroke="{paint(c)}" stroke-width="{w}"/>'


def tile(c):
    return box(2,2,28,28,8,c)


def grid(cols):
    return "".join(box(3+14*(i%2),3+14*(i//2),12,12,3,c) for i,c in enumerate(cols))


def person(x,y,c):
    return dot(x,y,5,c)+path(f"M{x-9} {y+16}q0 -9 9 -9t9 9q-9 4 -18 0",c)


def shield(c):
    return path("M16 1L29 6V14Q29 25 16 31Q3 25 3 14V6Z",c)


def star(x,y,r,c):
    return path(f"M{x} {y-r}q1 {r-1} {r} {r}q-{r-1} 1 -{r} {r}q-1 -{r-1} -{r} -{r}q{r-1} -1 {r} -{r}",c)


check = line("M10 16L14 20L23 11","#fff",3)
moon = path("M22 3A14 14 0 1 0 29 22A14 14 0 0 1 22 3","purple")
icons = {
    # Sections
    "devices": box(1,5,20,16,3,"blue")+box(3,7,16,12,2,"ice")+box(6,24,12,3,1,"steel")
        +box(18,10,12,19,5,"ink")+line("M24 13V17","#73eaff"),
    "network": dot(16,16,14,"blue")+line("M3 16H29M16 3C7 9 7 23 16 29C25 23 25 9 16 3M6 8Q16 13 26 8M6 24Q16 19 26 24","#e3fcff",1.6),
    "personal": path("M3 23L18 5L27 14L10 29L2 30Z","purple")+path("M18 5L21 2Q23 0 26 3L30 7Q32 9 29 12L27 14Z","pink")
        +path("M2 30L3 22L11 29Z","gold")+line("M17 7L25 15","#fff",2.6),
    "apps": grid(["blue","green","gold","purple"]),
    "windows": path("M2 6L14 4V15H2ZM17 3.6L30 2V15H17ZM2 17H14V28L2 26ZM17 17H30V30L17 28.4Z","blue"),
    "accounts": person(21,9,"purple")+person(11,11,"blue"),
    "time": dot(13,14,12,"blue")+line("M13 6V14L18 16")+dot(23,22,8,"teal")
        +line("M19 26L23 17L27 26M21 23H25","#fff",1.8),
    "accessibility": dot(16,16,14,"teal")+dot(16,8,2.8,"#fff")+line("M7 12L16 14L25 12M16 14V19L11 26M16 19L21 26","#fff",2.8),
    "privacy": shield("blue")+path("M16 4L26 8V14Q26 23 16 28Z","#2763ce")+check,
    # Home and System
    "about": dot(16,16,14,"blue")+dot(16,9,2,"#fff")+line("M13 14H16V24M12 24H20","#fff",3),
    "gpu": box(3,7,28,18,3,"ink")+box(1,4,3,23,1,"steel")+box(8,25,15,2,1,"gold")
        +dot(13,16,7,"teal")+dot(13,16,3,"ink")+line("M23 12H27M23 16H27M23 20H27","#a4e9ff",1.8),
    "secure": shield("green")+dot(16,13,4,"#ffffff")+path("M15 15H17L19 22H13Z","#ffffff"),
    "upgrade": box(2,17,28,12,4,"ink")+box(6,22,5,2,1,"#65ffcb")+path("M16 1L27 12H20V21H12V12H5Z","blue"),
    "display": box(12,21,8,6,1,"steel")+box(7,26,18,3,1.5,"steel")+box(1,3,30,21,3,"ink")
        +box(3,5,26,16,1.5,"blue")+path("M3 20Q9 9 18 14T29 10V21H3Z","teal"),
    "sound": path("M2 11H8L15 5Q17 3 17 6V26Q17 29 15 27L8 21H2Z","blue")
        +line("M21 11Q26 16 21 21M25 6Q34 16 25 26","#238be7",2.7),
    "bell": dot(16,26,4,"ink")+path("M5 24Q2 24 5 20L7 17V13Q7 5 14 5V4Q16 0 18 4V5Q25 5 25 13V17L28 20Q30 24 27 24Z","gold")
        +line("M11 14Q11 10 14 9","#fff2c4"),
    "power": box(1,7,27,18,4,"green")+box(29,12,2,8,1,"steel")+path("M17 8L8 18H14L12 24L21 14H15Z","#fff"),
    "storage": path("M6 5H26L30 20H2Z","steel")+box(2,17,28,10,3,"ink")+dot(24,22,1.7,"#5cf4ce")+box(6,21,10,2,1,"#c6deff"),
    # Devices and networking
    "bluetooth": tile("blue")+line("M10 10L21 21L15 26V6L21 11L10 22"),
    "mouse": box(6,1,20,30,10,"steel")+path("M6 14V11A10 10 0 0 1 26 11V14Z","blue")+box(14.5,6,3,6,1.5,"#fff"),
    "touchpad": box(1,5,30,22,4,"steel")+box(3,7,26,13,2,"ice")+line("M16 21V26","#5376a4",1.5)
        +line("M11 13H21L18 10M21 13L18 16","#228be6"),
    "usb": box(10,1,12,10,1,"steel")+line("M14 4V6M18 4V6","#344c76",2)+box(7,9,18,22,4,"teal")+dot(16,25,2.5,"#105478"),
    "connections": line("M3 10Q16 -1 29 10M7 15Q16 7 25 15M11 20Q16 15 21 20","#188fec",3.4)+dot(16,26,3,"teal"),
    "proxy": line("M8 24L16 8L24 24Z","#688ab7",3)+dot(16,7,5.5,"blue")+dot(7,24,5.5,"teal")+dot(25,24,5.5,"purple"),
    "ssh": box(1,4,28,22,4,"ink")+line("M6 10L11 15L6 20M13 20H17","#7cf7eb")
        +line("M21 20V17A4 4 0 0 1 29 17V20","#8cafd6",2.5)+box(19,19,12,11,3,"gold")+dot(25,24,1.6,"#77430c"),
    # Personalization
    "auto": dot(16,16,14,"gold")+path("M16 2A14 14 0 0 1 16 30Z","ink")+dot(12,16,6,"#fff4c4")+star(22,12,4,"#ffffff")+star(20,22,2,"#74e3ff"),
    "colors": path("M16 2C35 2 34 23 23 21Q16 19 18 26Q20 32 11 29C-4 24 0 2 16 2","purple")
        +dot(8,17,3,"#60eddf")+dot(12,9,3,"#fff")+dot(20,8,3,"#ffe762")+dot(25,14,3,"#ff92b0"),
    "themes": box(2,7,24,21,4,"teal")+box(6,3,24,21,4,"purple")+box(9,6,18,4,1,"#fff")+box(9,13,5,8,1,"#ccbbff")+box(16,13,11,8,1,"#ffe4fe"),
    "fonts": tile("ink")+line("M6 23L12 9L18 23M8 19H16M22 13V23M19 13H25","#fff",2.3),
    "night": moon+star(23,9,5,"gold")+star(27,16,2.5,"gold"),
    # Applications, accounts and time
    "defaults": box(2,3,24,24,6,"blue")+path("M9 8L22 14L15 16L13 22Z","#fff")+dot(23,23,8,"green")+line("M19 23L22 26L27 20"),
    "startup": path("M11 18L4 19L8 13L15 11M14 21L13 28L19 24L21 17","purple")
        +path("M9 18Q16 2 30 2Q30 16 14 23Z","blue")+dot(21,11,3,"#fff")+path("M10 22Q3 22 2 30Q10 29 10 22","gold"),
    "vm": box(2,6,28,22,4,"ink")+box(5,9,22,16,1,"blue")+path("M8 12H15V16H8ZM17 12H24V16H17ZM8 18H15V22H8ZM17 18H24V22H17Z","#fff"),
    "profile": dot(16,16,14,"purple")+person(16,10,"ice"),
    "region": path("M16 31Q4 19 4 13A12 12 0 1 1 28 13Q28 19 16 31","pink")+dot(16,13,6,"ice")+dot(16,13,3,"blue"),
    "keyboard": box(1,6,30,20,4,"ink")+"".join(box(x,y,3,3,.6,"ice") for x in range(5,28,5) for y in (10,15))+box(9,20,14,2,1,"#62dbea"),
    # Gaming
    "trophy": line("M9 7H3Q3 17 13 17M23 7H29Q29 17 19 17","#ed9024",2.5)
        +path("M7 3H25Q25 20 18 20V25H14V20Q7 20 7 3","gold")+box(8,24,16,5,2,"ink")+star(16,10,5,"#fff"),
    "game-setup": path("M3 10L16 3L29 10V24L16 31L3 24Z","purple")+path("M3 10L16 17L29 10L16 3Z","#c298ff")
        +line("M16 5V20M10 14L16 20L22 14","#fff",2.8),
    "steam": dot(16,16,14,"ink")+line("M3 17L12 21L21 11","#fff",4)+dot(21,11,6,"#fff")+dot(21,11,4,"#2064a1")
        +dot(12,21,4.5,"#fff")+dot(12,21,2.5,"#2064a1"),
    "controller": box(3,19,26,10,3,"purple")+line("M16 20L13 9","#556c97",4)+dot(12,8,6,"pink")+dot(10,6,1.6,"#fff")+box(21,16,6,4,2,"gold"),
    "anti": shield("purple")+path("M16 7L25 16L16 25L7 16Z","#ffffff")+dot(16,16,4,"#8551df"),
    # Accessibility, security and releases
    "assist": path("M4 23Q1 23 1 17Q16 -2 31 17Q31 23 16 26Z","blue")+dot(16,17,8,"#fff")+dot(16,17,5,"ink")+dot(18,15,1.5,"#fff"),
    "shortcuts": tile("purple")+line("M12 12H8A3 3 0 1 1 12 8V24A3 3 0 1 1 8 20H24A3 3 0 1 1 20 24V8A3 3 0 1 1 24 12Z"),
    "effects": star(13,18,13,"purple")+star(24,7,6,"gold")+star(25,24,5,"teal"),
    "lock": line("M8 15V11A8 8 0 1 1 24 11V15","#668ab7",4)+box(4,13,24,17,4,"gold")+dot(16,20,3,"ink")+line("M16 21V25","#263c5b",3),
    "history": path("M4 4L11 11L1 13Z","#167fb8")+line("M6 10A12 12 0 1 1 5 21","#1799c3",3.5)+line("M16 10V17L21 20","#5998ca",2.6),
    "search": line("M20 20L28 28","#486795",5)+dot(13,13,11,"blue")+dot(13,13,8,"ice")+line("M9 13Q9 9 13 9","#fff"),
    "release": box(4,2,24,28,4,"teal")+line("M10 10H22M10 16H22M10 22H17"),
}


def write_icons(folder: Path):
    for name, body in icons.items():
        gradients = []
        for color, stops in colors.items():
            if f"url(#{color})" in body:
                nodes = "".join(f'<stop offset="{i/2}" stop-color="{value}"/>' for i,value in enumerate(stops))
                gradients.append(f'<linearGradient id="{color}" x1=".25" y1="0" x2=".7" y2="1">{nodes}</linearGradient>')
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 32 32" '
               'stroke-linecap="round" stroke-linejoin="round"><defs>'+''.join(gradients)+'</defs>'+body+'</svg>')
        (folder / f"pref-{name}.svg").write_text(svg)

# Secondary settings and shortcuts use the same enamel tiles as the sidebar.
icons.update({
    "net-home": tile("blue") + line("M7 15Q16 6 25 15M10 19Q16 13 22 19M15 23h2"),
    "style-home": tile("teal") + line("M9 20L20 7l5 4-12 12-6 2z"),
    "speed": tile("green") + line("M7 22A10 10 0 1 1 25 22M16 19l6-7"),
    "chip": tile("purple") + line("M10 10H22V22H10ZM13 7v3m6-3v3M13 22v3m6-3v3M7 13h3m-3 6h3m12-6h3m-3 6h3M15 15h2v2h-2z"),
    "ports": tile("steel") + line("M7 10H25V22H7ZM11 14v4m5-4v4m5-4v4"),
    "multi": tile("pink") + line("M7 8h13v10H7zM12 22v2h13V14h-2"),
    "boot": tile("gold") + line("M7 21h18v4H7zM16 17V7m-5 5 5-5 5 5"),
    "rewind": tile("blue") + line("M16 10l-9 6 9 6zM24 10l-8 6 8 6z"),
    "recovery": tile("teal") + line("M8 11h6V7m0 4a8 8 0 1 1-6 7"),
    "log": tile("green") + line("M11 7h13v18H9V7zM13 12h7m-7 4h7m-7 4h4"),
    "touch": tile("purple") + line("M10 14a6 6 0 1 1 12 0M16 12v8l-5-3 4 8h7l2-8-8-2"),
    "pen": tile("steel") + line("M8 24l3-8L20 7l5 5-9 9zM17 10l5 5"),
    "calibrate": tile("teal") + line("M16 9a7 7 0 1 0 .1 0M16 6v6m0 8v6M6 16h6m8 0h6"),
    "print": tile("pink") + line("M11 13V7h10v6M11 20H7v-7h18v7h-4M11 18h10v7H11z"),
    "bolt": tile("gold") + line("M19 6 9 18h7l-2 8 10-13h-7z"),
    "wifi": tile("blue") + line("M6 13Q16 4 26 13M10 17q6-6 12 0M14 21q2-2 4 0M16 24h.1"),
    "flight": tile("teal") + line("M16 7v17M7 19l9-7 9 7M12 25l4-3 4 3"),
    "ether": tile("green") + line("M9 8h14v11h-4v5h-6v-5H9zM13 11v4m6-4v4"),
    "adapter": tile("purple") + line("M7 24v-5m6 5V15m6 9V11m6 13V7"),
    "advanced": tile("steel") + line("M7 11h18M7 21h18M12 8v6m8 4v6"),
    "screen": tile("pink") + line("M8 9h16v12H8zM13 25h6M16 21v4"),
    "sleep": tile("gold") + line("M8 11h8l-8 10h8M19 7h6l-6 8h6"),
    "panel": tile("blue") + line("M7 9h18v14H7zM7 18h18M11 21h2"),
    "top": tile("teal") + line("M7 9h18v14H7zM7 14h18M10 11h2"),
    "widgets": tile("green") + line("M8 8h6v6H8zM18 8h6v6h-6zM8 18h6v6H8zM21 18v6m-3-3h6"),
    "desk": tile("purple") + line("M7 8h7v7H7zM18 8h6v7h-6zM7 18h7v6H7zM18 18h6v6h-6z"),
    "legacy": tile("steel") + line("M7 9h18v14H7zM11 13l4 3-4 3m7 0h3"),
    "signin": tile("pink") + line("M16 17a5 5 0 1 1 0-10 5 5 0 0 1 0 10M16 17v8m0-3h4"),
    "users": tile("gold") + line("M12 16a4 4 0 1 1 .1 0M6 24q6-12 12 0M20 9q7 3 0 7m1 3 4 5"),
    "spell": tile("blue") + line("M7 18l4-10 4 10M9 15h4m1 6 3 3 8-10"),
    "type": tile("teal") + line("M8 10h16M16 10v13M12 23h8"),
    "layouts": tile("green") + line("M6 10h20v13H6zM10 14h1m4 0h1m4 0h1M12 19h8"),
    "text": tile("purple") + line("M7 23l6-15 6 15M9 18h8m3-3h5m-2 0v8"),
    "pointer": tile("steel") + line("M9 7l15 11-7 1-3 6z"),
    "contrast": tile("pink") + line("M16 7a9 9 0 1 1-.1 0M16 7v18m3-15v12m3-9v6"),
    "eye": tile("gold") + line("M6 16Q16 3 26 16Q16 29 6 16M16 13a3 3 0 1 1-.1 0"),
    "mic": tile("blue") + line("M13 10a3 3 0 1 1 6 0v5a3 3 0 0 1-6 0zM9 15a7 7 0 0 0 14 0M16 22v3"),
    "osk": tile("teal") + line("M7 8h18v13H7zM11 13h1m4 0h1m4 0h1M13 17h6M13 25h6"),
    "slow": tile("green") + line("M18 9a8 8 0 1 1-.1 0M18 13v5h4M6 11h3m-4 5h3"),
    "protect": tile("purple") + line("M16 7l8 3v6q0 5-8 9-8-4-8-9v-6zM12 16l3 3 5-6"),
    "perm": tile("steel") + line("M8 14h16v10H8zM12 14v-3a4 4 0 1 1 8 0v3M16 18v2"),
    "wall": tile("pink") + line("M7 9h18v14H7zM7 14h18M7 19h18M16 9v5m0 5v4m-5-9v5m10-5v5"),
    "changes": tile("gold") + line("M8 12h16l-5-5m5 13H8l5 5"),
    "resolution": tile("blue") + line("M8 14V8h6m4 0h6v6m0 4v6h-6m-4 0H8v-6"),
    "driver": tile("teal") + line("M7 10h18v11H7zM15 15a2 2 0 1 1-.1 0M20 14v3M11 21v3h9"),
    "alert": tile("green") + line("M9 20h14l-2-4v-3a5 5 0 0 0-10 0v3zM15 24h2M23 8l2 3"),
    "fan": tile("purple") + line("M16 16Q8 8 16 7q6 0 0 9Q24 8 25 16q0 6-9 0Q24 24 16 25q-6 0 0-9Q8 24 7 16q0-6 9 0"),
    "battery": tile("steel") + line("M7 11h16v10H7zM26 15v2M11 15v2m4-2v2"),
    "boost": tile("pink") + line("M8 20l8-8 8 8M8 14l8-8 8 8M16 15v10"),
    "health": tile("gold") + line("M6 17h5l3-8 4 14 3-6h5"),
    "space": tile("blue") + line("M14 8a9 9 0 1 0 10 10H14zM18 7v7h7q-1-6-7-7"),
    "deviceinfo": tile("teal") + line("M16 7a9 9 0 1 0 .1 0M16 15v6m0-11v1"),
    "usb-list": tile("green") + line("M16 25V7m-3 3 3-3 3 3M16 21l-6-5v-3m6 5 6-4v-2"),
    "pci": tile("purple") + line("M7 10h18v10H7zM10 20v4m4-4v4m4-4v4M11 14h5"),
    "focus": tile("steel") + line("M7 9h18v14H7zM7 13h18M11 13v10"),
    "arrange": tile("pink") + line("M7 9h8v14H7zM18 9h7v14h-7z"),
    "desktops": tile("gold") + line("M7 11h12v12H7zM12 8h12v12"),
    "rules": tile("blue") + line("M8 10h16M8 16h16M8 22h16M11 8v4m10 2v4m-7 2v4"),
    "plans": tile("teal") + line("M8 9h16v15H8zM12 7v5m8-5v5M12 18l3 3 5-6"),
    "restore": tile("green") + line("M7 8v7h7M8 15a8 8 0 1 1 3 8M16 12v5l3 2"),
    "pad": tile("purple") + line("M7 9h18v14H7zM7 19h18M16 19v4"),
    "gestures": tile("steel") + line("M8 12l-2 4 2 4m16-8 2 4-2 4M11 16h10M15 12l-4 4 4 4"),
    "repeat": tile("pink") + line("M8 16v-5h16l-4-4m4 9v5H8l4 4"),
    "queue": tile("gold") + line("M9 8h14v16H9zM13 13h6m-6 4h6m-6 4h3"),
    "scan": tile("blue") + line("M8 12V8h16v4M6 16h20M8 20v4h16v-4"),
    "choose": tile("teal") + line("M8 8h16v16H8zM11 16l4 4 6-8"),
    "types": tile("green") + line("M10 7h9l5 5v13H10zM18 7v6h6M14 17h6m-6 4h4"),
    "format": tile("purple") + line("M8 10h16M8 16h12M8 22h8"),
    "virtual": tile("steel") + line("M7 12h18v12H7zM12 8l4-2 4 2M11 16h1m4 0h1m4 0h1M13 20h6"),
    "langs": tile("pink") + line("M16 7a9 9 0 1 1-.1 0M7 16h18M16 7q-8 9 0 18 8-9 0-18"),
    "firmware": tile("gold") + line("M9 9h14v14H9zM13 16l2 2 4-5M13 6v3m6-3v3m-6 14v3m6-3v3"),
    "reach": tile("blue") + line("M7 9h18v14H7zM11 16l3 3 7-7"),
    "fire": tile("teal") + line("M16 6q10 10 7 15-7 9-14 0-2-5 3-10l2 5z"),
})
