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
shortcut("sysvoid-overview");
const taskbar = bar.addWidget("org.kde.plasma.icontasks");
taskbar.currentConfigGroup = ["General"];
taskbar.writeConfig("launchers", ["applications:org.kde.dolphin.desktop", "applications:chromium.desktop",
                                  "applications:org.kde.discover.desktop", "applications:sysvoid-settings.desktop"]);
bar.addWidget("org.kde.plasma.panelspacer");
bar.addWidget("org.kde.plasma.systemtray");
bar.addWidget("org.kde.plasma.digitalclock");
bar.addWidget("org.kde.plasma.showdesktop");
