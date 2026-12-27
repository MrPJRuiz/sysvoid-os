// Initial Plasma layout. Application behavior lives in the C++ Start menu.
const bar = new Panel;
bar.location = "bottom";
bar.floating = false;
bar.height = 52;
bar.addWidget("org.kde.plasma.panelspacer");
function shortcut(id) {
    const app = bar.addWidget("org.kde.plasma.icon");
    app.currentConfigGroup = ["General"];
    app.writeConfig("url", "file:///usr/share/applications/" + id + ".desktop");
    return app;
}
const start = shortcut("sysvoid-os");
start.globalShortcut = "Meta+Space";

const taskbar = bar.addWidget("org.kde.plasma.icontasks");
taskbar.currentConfigGroup = ["General"];
taskbar.writeConfig("launchers", ["applications:sysvoid-files.desktop", "applications:org.chromium.Chromium.desktop",
                                  "applications:org.kde.kmail2.desktop", "applications:sysvoid-settings.desktop"]);
bar.addWidget("org.kde.plasma.panelspacer");
bar.addWidget("org.kde.plasma.systemtray");
bar.addWidget("org.sysvoid.notifications");
const clock = bar.addWidget("org.kde.plasma.digitalclock");
clock.currentConfigGroup = ["Appearance"];
clock.writeConfig("autoFontAndSize", false);
clock.writeConfig("fontFamily", "Inter Display");
clock.writeConfig("fontWeight", 400);
clock.writeConfig("fontSize", 12);
clock.writeConfig("showDate", true);
clock.writeConfig("dateDisplayFormat", 2);
clock.writeConfig("dateFormat", "custom");
clock.writeConfig("customDateFormat", "M/d/yyyy");
clock.writeConfig("use24hFormat", 0);
bar.addWidget("org.kde.plasma.showdesktop");
