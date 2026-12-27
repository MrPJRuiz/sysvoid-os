"""Adapt the KDE 6.8.4 store frontend. Run only against a clean source tree."""
from pathlib import Path

qml = Path("discover/qml")


def change(path, old, new):
    path = Path(path)
    data = path.read_text()
    if old not in data:
        raise ValueError(f"Unexpected upstream source in {path}: {old}")
    path.write_text(data.replace(old, new))


for file in ("discover/main.cpp", "discover/DiscoverObject.cpp"):
    change(file, 'i18n("Discover")', 'i18n("Software Store")')
change("discover/main.cpp", "An application explorer", "Find, install and update apps on sysVoid OS")
change("discover/main.cpp", "Open Discover in", "Open Software Store in")
change("discover/DiscoverObject.cpp", "Discover was closed before certain tasks were done, waiting for it to finish.", "Software Store is finishing tasks in the background.")
change("discover/DiscoverObject.cpp", "through Discover", "through Software Store")
change("notifier/main.cpp", '"Discover Notifier"', '"Software Store Notifications"')
change("notifier/NotifierItem.cpp", '"Open Discover…"', '"Open Software Store…"')
change(qml/"Feedback.qml", "improve Discover", "improve Software Store")
change(qml/"UpdatesPage.qml", '"Quit Discover"', '"Quit Software Store"')

win = qml/"DiscoverWindow.qml"
change(win, 'gridUnit * 52', 'gridUnit * 59')
change(win, '    property string currentTopLevel', '''    readonly property bool night: Kirigami.Theme.backgroundColor.hslLightness < 0.5
    readonly property color accent: night ? "#9ad8f6" : "#00777a"
    readonly property color cardColor: night ? "#394a5b" : "#f8fcff"
    readonly property color edge: night ? "#596e82" : "#c0d5e1"
    readonly property bool noNetwork: NetworkInformation.reachability === NetworkInformation.Reachability.Disconnected
    property string currentTopLevel''')
change(win, '''        if (NetworkInformation.reachability !== NetworkInformation.Reachability.Online) {
            connectionDialog.open();
        }''', '')
change(win, '"Discover is Offline"', '"Software Store is offline"')
for old, new in [('go-home','home'), ('view-list-details','pref-apps'), ('help-feedback','info'),
                 ('configure','settings'), ('search','pref-search'), ('update-none','updates')]:
    change(win, '"'+old+'"' if old=='update-none' else 'icon.name: "'+old+'"',
           (' ' if old=='update-none' else 'icon.name: ')+'"sysvoid-app-'+new+'"')
change(win, '"&Installed"', '"&My apps"')
change(win, '"S&ettings"', '"Software sour&ces"')
change(qml/"SourcesPage.qml", 'title: i18n("Settings")', 'title: i18n("Software sources")')
change(qml/"SearchField.qml", 'i18n("Search…")', 'i18n("Search apps…")')
change(qml/"DiscoverDrawer.qml", '    topContent: [', '''    topContent: [
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 12
            spacing: 10
            visible: drawer.wideScreen
            Kirigami.Icon {
                source: "sysvoid-start"
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
            }
            ColumnLayout {
                spacing: 1
                QQC2.Label {
                    text: "Software Store"
                    font.family: "Inter Display"
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                }
                QQC2.Label {
                    text: window.noNetwork ? "Browsing offline" : "sysVoid OS"
                    color: window.accent
                    font.pixelSize: 13
                }
            }
        },''')
change(qml/"BasicAbstractCard.qml", '    property Item content', '''    property Item content
    background: Rectangle {
        radius: 14
        color: root.hovered || root.highlighted
            ? (applicationWindow().night ? "#43596e" : "#e2f3f6") : applicationWindow().cardColor
        border.color: root.activeFocus || root.hovered ? applicationWindow().accent : applicationWindow().edge
        border.width: root.activeFocus ? 2 : 1
    }''')
delegate = qml/"ApplicationDelegate.qml"
change(delegate,'active: root.showRating && ratingsSupported','active: root.showRating && ratingsSupported && hasRatings')
change(delegate,'            // App Name', '''            QQC2.Label {
                Layout.fillWidth: true
                color: applicationWindow().accent
                font.pixelSize: 12
                font.weight: Font.DemiBold
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: {
                    const backend = root.application.backend.name.toLowerCase()
                    if (backend.includes("packagekit")) return "Debian"
                    if (backend.includes("flatpak"))
                        return root.application.origin.toLowerCase() === "flathub" ? "Flathub" : root.application.displayOrigin
                    return root.application.backend.displayName
                }
            }
            // App Name''')
change(delegate,'installOrRemoveButtonDisplayStyle: QQC2.AbstractButton.IconOnly',
       'installOrRemoveButtonDisplayStyle: root.width > 520 ? QQC2.AbstractButton.TextBesideIcon : QQC2.AbstractButton.IconOnly')
change(delegate, 'readonly property bool appIsFromNonDefaultBackend: Discover.ResourcesModel.currentApplicationBackend !== application.backend && application.backend.hasApplications','readonly property bool appIsFromNonDefaultBackend: false')
home=qml/"BrowsingPage.qml"
change(home, '        id: apps', '''        id: apps

        Rectangle {
            Layout.columnSpan: apps.columns
            Layout.fillWidth: true
            implicitHeight: banner.implicitHeight + 40
            radius: 18
            color: window.night ? "#344e63" : "#d0e9ed"
            RowLayout {
                id: banner
                anchors.fill: parent
                anchors.margins: 20
                spacing: 18
                Kirigami.Icon {
                    source: "sysvoid-app-store"
                    visible: banner.width > 400
                    Layout.preferredWidth: 58
                    Layout.preferredHeight: 58
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5
                    QQC2.Label {
                        text: "Find your next app"
                        font.family: "Inter Display"
                        font.pixelSize: 26
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: window.noNetwork ? "Browse saved listings. Connect to install or update apps."
                            : "Search Debian and Flathub together, or browse by category."
                    }
                }
            }
        }''')
change(home,'anchors.centerIn: parent\n        width: parent.width', 'anchors.horizontalCenter: parent.horizontalCenter\n        y: 240\n        width: parent.width')
change(home,'text: i18nc("@title:group", "Most Popular")','text: i18nc("@title:group", "Popular apps")')

change("discover/DiscoverObject.cpp","use Discover","use Software Store")
change("discover/DiscoverObject.cpp","packaging for Discover","packaging for Software Store")
change(qml/"InstalledPage.qml",'name: i18n("Installed")','name: i18n("My apps")')
change(home, '"Highest-Rated Games"', '"Games"')
change(home, '"Highest-Rated Developer Tools"', '"Developer tools"')
change(home, '        maximumColumns: 4', '''        Flow {
            Layout.fillWidth: true
            Layout.columnSpan: apps.columns
            spacing: 8
            Repeater {
                model: [
                    {label: "Browsers", term: "web browser", icon: "browser"},
                    {label: "Photo editors", term: "photo editor", icon: "photos"},
                    {label: "Music", term: "music player", icon: "music"},
                    {label: "Video", term: "video player", icon: "videos"}
                ]
                delegate: QQC2.Button {
                    required property var modelData
                    text: modelData.label
                    icon.name: "sysvoid-app-" + modelData.icon
                    onClicked: {
                        const term = modelData.term
                        Navigation.clearStack()
                        Navigation.openApplicationList({ search: term })
                    }
                }
            }
        }
        maximumColumns: 4''')

# PackageKit also reports this on startup without a network. The drawer
# already shows the same status. Preserve all transaction errors.
change(win, '''        function onPassiveMessage(message) {
            messagesSheet.addMessage(message);''', '''        function onPassiveMessage(message) {
            if (window.noNetwork && message.trim() === "Cannot refresh cache whilst offline") return;
            messagesSheet.addMessage(message);''')
change(qml/"InstallApplicationButton.qml", 'return i18nc("State being fetched", "Loading…")',
       'return applicationWindow().noNetwork ? "Offline" : i18nc("State being fetched", "Loading…")')
change(qml/"ApplicationsListPage.qml", 'i18np("Search: %2 - %3 item", "Search: %2 - %3 items", count.number, stripHtml(search), count.string)',
       'i18n("Results for “%1” (%2)", stripHtml(search), count.string)')

# Keep a pending update eligible if the idle timeout expires during a game.
change("notifier/UnattendedUpdates.cpp", "#include <KIdleTime>",
       "#include <KIdleTime>\n#include <QDBusConnectionInterface>\n#include <QTimer>")
change("notifier/UnattendedUpdates.cpp", "    m_notifier->startUnattendedUpdates();", """
    auto bus = QDBusConnection::sessionBus();
    if (bus.interface() && bus.interface()->isServiceRegistered(QStringLiteral("org.sysvoid.DeferUpdates"))) {
        QTimer::singleShot(60000, this, &UnattendedUpdates::checkNewState);
        return;
    }
    m_notifier->startUnattendedUpdates();""")
