import QtQuick
import QtQuick.Controls

Item {
    id: root
    implicitWidth: 1280
    implicitHeight: 720
    property date now: new Date()
    readonly property int hour: now.getHours()
    readonly property bool night: hour < 7 || hour >= 19
    readonly property string wallpaper: hour < 5 || hour >= 19 ? "night.png"
                                     : hour < 7 ? "dawn.png" : hour < 17 ? "day.png" : "sunset.png"
    readonly property color ink: night ? "#f1f7fc" : "#152a38"
    readonly property color accent: night ? "#9ad8f6" : "#00777a"
    readonly property color glass: night ? "#ed25394d" : "#edf1f9ff"
    property bool large: false
    property bool waiting: false
    property int selected: Math.max(0, userModel.lastIndex)
    property string selectedName: ""
    readonly property int session: Math.max(0, sessionModel.lastIndex)
    function submit() {
        if (waiting || !account.text.trim()) return
        waiting = true
        message.text = qsTr("Signing in…")
        sddm.login(account.text.trim(), password.text, session)
    }
    Timer { interval: 1000; running: true; repeat: true; onTriggered: root.now = new Date() }
    Connections {
        target: sddm
        function onLoginFailed() {
            root.waiting = false
            password.clear()
            message.text = qsTr("Sign-in failed. Try again.")
            password.forceActiveFocus()
        }
    }
    Image {
        anchors.fill: parent
        source: "file:///usr/share/sysvoid-os/" + root.wallpaper
        fillMode: Image.PreserveAspectCrop
        smooth: true
        mipmap: true
    }
    Rectangle {
        width: parent.width
        height: parent.height * 0.56
        gradient: Gradient {
            GradientStop { position: 0; color: "#85132639" }
            GradientStop { position: 0.42; color: root.wallpaper === "night.png" ? "#32203550" : "#75182c40" }
            GradientStop { position: 1; color: "transparent" }
        }
    }
    component LabelText: Text {
        color: root.ink
        font.family: "Inter Display"
        font.pixelSize: root.large ? 21 : 17
        verticalAlignment: Text.AlignVCenter
    }
    component Action: Button {
        id: btn
        height: 46
        width: Math.max(46, contentItem.implicitWidth + 26)
        background: Rectangle {
            color: btn.hovered || btn.activeFocus ? root.accent : root.glass
            radius: height / 2
            border.color: root.accent
        }
        contentItem: LabelText {
            text: btn.text
            horizontalAlignment: Text.AlignHCenter
            color: btn.hovered || btn.activeFocus ? (root.night ? "#152a38" : "white") : root.ink
        }
    }
    // Size from logical dimensions so Qt's own HiDPI factor isn't applied twice.
    Item {
        id: controls
        transformOrigin: Item.TopLeft
        scale: Math.max(1, Math.min(root.width / 1920, root.height / 1080, 2))
        width: root.width / scale
        height: root.height / scale
        Row {
            x: 30; y: 24; spacing: 10
            Image {
                width: 40; height: 40
                sourceSize: Qt.size(Math.ceil(width * controls.scale), Math.ceil(height * controls.scale))
                source: "file:///usr/share/icons/" + (root.night ? "SysVoidNight" : "SysVoidDay") + "/scalable/apps/sysvoid-start.svg"
            }
            Row {
                height: 40
                LabelText {
                    height: 40; text: "sys"; color: "white"; font.family: "Manrope"; font.weight: Font.Medium
                    font.pixelSize: 31; font.letterSpacing: -1.3
                }
                LabelText {
                    height: 40; text: "Void"; color: "white"; font.family: "Manrope"; font.weight: Font.ExtraBold
                    font.pixelSize: 31; font.letterSpacing: -1.3
                }
                LabelText {
                    leftPadding: 9; height: 40; topPadding: 4; text: "OS"; color: "#cbf1ff"
                    font.family: "Manrope"; font.weight: Font.Bold; font.pixelSize: 16; font.letterSpacing: 2
                }
            }
        }
        Weather {
            anchors.right: parent.right
            anchors.rightMargin: 30
            y: 20
            availableWidth: controls.width - 300
            ink: "white"
            accent: "#cbf1ff"
            night: root.night
            enabled: String(config.Weather).toLowerCase() !== "false"
        }
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(72, controls.height * 0.135)
            spacing: 0
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                LabelText {
                    id: clock
                    text: (root.now.getHours() % 12 || 12) + ":" + Qt.formatTime(root.now, "mm")
                    font.pixelSize: Math.round(Math.min(controls.width * 0.14, controls.height * 0.14, 116))
                    font.weight: Font.DemiBold
                    font.letterSpacing: -3
                    font.features: { "tnum": 1 }
                    color: "white"
                    style: Text.Raised
                    styleColor: "#5530445b"
                }
                LabelText {
                    anchors.baseline: clock.baseline
                    text: root.now.getHours() < 12 ? "AM" : "PM"
                    font.pixelSize: Math.round(clock.font.pixelSize * 0.24)
                    font.weight: Font.Medium
                    color: "white"
                    style: Text.Raised
                    styleColor: "#5530445b"
                }
            }
            LabelText {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Qt.formatDate(root.now, "dddd, MMMM d")
                font.pixelSize: Math.max(18, Math.round(clock.font.pixelSize * (root.large ? 0.30 : 0.23)))
                font.weight: Font.Medium
                color: "white"
                style: Text.Raised
                styleColor: "#7730445b"
            }
        }
        Rectangle {
            id: card
            x: Math.max(12, (controls.width - width) * 0.20)
            y: controls.height - height - (controls.width < 1100 ? 102 : 60)
            width: Math.min(controls.width - 24, root.large ? 655 : 565)
            height: 78; radius: 39; color: root.glass
            border.color: root.night ? "#839ab1" : "#ffffff"
            Image {
                x: 20; y: 19; width: 40; height: 40
                sourceSize: Qt.size(Math.ceil(width * controls.scale), Math.ceil(height * controls.scale))
                source: "file:///usr/share/icons/" + (root.night ? "SysVoidNight" : "SysVoidDay") + "/scalable/apps/sysvoid-start.svg"
                visible: portrait.status !== Image.Ready
            }
            Image {
                id: portrait
                x: 20; y: 19; width: 40; height: 40
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                source: account.text === root.selectedName && /^[a-zA-Z_][a-zA-Z0-9_.-]*$/.test(root.selectedName)
                    ? "file:///var/lib/AccountsService/icons/" + root.selectedName : ""
            }
            Repeater {
                model: userModel
                delegate: Item {
                    id: localUser
                    required property string name
                    required property int index
                    visible: false
                    function choose() {
                        if (index === root.selected) {
                            root.selectedName = name
                            account.text = name
                        }
                    }
                    Component.onCompleted: choose()
                    Connections {
                        target: root
                        function onSelectedChanged() { localUser.choose() }
                    }
                }
            }
            TextField {
                id: account
                x: 68; y: 14; height: 50; width: card.width * 0.24
                placeholderText: qsTr("Username")
                Accessible.name: placeholderText
                color: root.ink; placeholderTextColor: root.ink
                font.family: "Inter Display"
                font.pixelSize: root.large ? 21 : 17
                background: Rectangle { color: "transparent"; radius: 16; border.color: account.activeFocus ? root.accent : "transparent" }
                onAccepted: password.forceActiveFocus()
                onTextChanged: password.clear()
            }
            Action {
                id: next
                visible: userModel.count > 1
                x: account.x + account.width; y: 16
                text: "⌄"; Accessible.name: qsTr("Next account")
                onClicked: { root.selected = (root.selected + 1) % userModel.count; password.forceActiveFocus() }
            }
            TextField {
                id: password
                anchors.left: next.right; anchors.right: login.left
                anchors.rightMargin: 8
                y: 14; height: 50; leftPadding: 16
                focus: true
                enabled: !root.waiting
                echoMode: TextInput.Password
                placeholderText: qsTr("Password"); Accessible.name: placeholderText
                color: root.ink; placeholderTextColor: root.night ? "#c3d3df" : "#486474"
                font.family: "Inter Display"
                font.pixelSize: root.large ? 21 : 17
                background: Rectangle {
                    color: root.night ? "#1a2c3d" : "#ffffff"
                    radius: 25; border.color: password.activeFocus ? root.accent : "transparent"
                }
                onAccepted: root.submit()
            }
            Action {
                id: login
                x: card.width - width - 16; y: 16
                text: "→"; Accessible.name: qsTr("Sign in")
                enabled: !root.waiting
                onClicked: root.submit()
            }
            LabelText {
                id: message
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top; anchors.bottomMargin: 10
                color: "white"; style: Text.Outline; styleColor: "#233544"
            }
        }
        Row {
            anchors.bottom: parent.bottom; anchors.right: parent.right; anchors.margins: 24
            spacing: 10
            Action { text: "Aa"; Accessible.name: qsTr("Toggle large text"); onClicked: root.large = !root.large }
            Action { text: qsTr("Restart"); visible: sddm.canReboot; onClicked: sddm.reboot() }
            Action { text: qsTr("Shut down"); visible: sddm.canPowerOff; onClicked: sddm.powerOff() }
        }
    }
}
