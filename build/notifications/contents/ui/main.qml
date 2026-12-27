import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC
import org.kde.plasma.plasmoid
import org.kde.plasma.components as PC
import org.kde.kirigami as K
import org.kde.notificationmanager as NM

PlasmoidItem {
    id: root
    Plasmoid.icon: "notifications"
    toolTipMainText: qsTr("Notification Center")
    toolTipSubText: qsTr("%1 unread").arg(history.unreadNotificationsCount)
    NM.Notifications {
        id: history
        showExpired: true
        showDismissed: true
        showNotifications: true
        showJobs: false
        groupMode: NM.Notifications.GroupDisabled
        sortMode: NM.Notifications.SortByDate
        sortOrder: Qt.DescendingOrder
        limit: 60
    }
    onExpandedChanged: if (!expanded) history.lastRead = new Date()
    compactRepresentation: PC.ToolButton {
        icon.name: "notifications"
        Accessible.name: root.toolTipMainText
        onClicked: root.expanded = !root.expanded
        Rectangle {
            anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 5
            width: 9; height: 9; radius: 5; color: K.Theme.highlightColor
            visible: history.unreadNotificationsCount > 0
        }
    }
    fullRepresentation: ColumnLayout {
        Layout.preferredWidth: 390
        Layout.preferredHeight: 470
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            K.Heading { level: 2; text: qsTr("Notifications"); Layout.fillWidth: true }
            PC.Button {
                text: qsTr("Clear history")
                enabled: history.expiredNotificationsCount > 0
                onClicked: history.clear(NM.Notifications.ClearExpired)
            }
        }
        ListView {
            id: inbox
            Layout.fillWidth: true; Layout.fillHeight: true
            clip: true; spacing: 8
            model: history
            QQC.ScrollBar.vertical: PC.ScrollBar {}
            K.PlaceholderMessage {
                anchors.centerIn: parent
                width: parent.width - 36
                icon.name: "notifications"
                text: qsTr("You’re all caught up")
                visible: inbox.count === 0
            }
            delegate: Rectangle {
                id: card
                required property var model
                required property int index
                width: inbox.width - 12; height: content.implicitHeight + 28; radius: 14
                color: Qt.rgba(K.Theme.textColor.r,K.Theme.textColor.g,K.Theme.textColor.b,0.065)
                ColumnLayout {
                    id: content
                    anchors { top: parent.top; left: parent.left; right: parent.right; margins: 14 }
                    RowLayout {
                        K.Icon {source: card.model.applicationIconName || "notifications"; implicitWidth: 22; implicitHeight: 22}
                        PC.Label {text: card.model.applicationName || "sysVoid OS"; textFormat: Text.PlainText; elide: Text.ElideRight; Layout.fillWidth: true; opacity: 0.85}
                        PC.Label {text: Qt.formatTime(card.model.created, "h:mm AP"); opacity: 0.75}
                        PC.ToolButton {
                            icon.name: "window-close"; Accessible.name: qsTr("Dismiss")
                            visible: !!card.model.closable
                            onClicked: history.close(history.index(card.index,0))
                        }
                    }
                    PC.Label {text: card.model.summary || ""; textFormat: Text.PlainText; font.bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true}
                    PC.Label {text: (card.model.body || "").replace(/<[^>]+>/g,""); textFormat: Text.PlainText; maximumLineCount: 5; elide: Text.ElideRight; wrapMode: Text.Wrap; Layout.fillWidth: true; visible: text.length > 0}
                    PC.Button {
                        visible: !!card.model.hasDefaultAction
                        text: qsTr("Open")
                        onClicked: {history.invokeDefaultAction(history.index(card.index,0));root.expanded=false}
                    }
                }
            }
        }
    }
}
