import QtQuick
import QtQuick.Window
import QtCore

Rectangle {
    id: scene
    color: "#09182c"
    clip: true
    property url lake: "file:///usr/share/sysvoid-os/night.png"
    property int frame: 0
    property bool playing: true
    Settings {
        id: motion
        location: StandardPaths.writableLocation(StandardPaths.GenericConfigLocation) + "/sysvoid-os/motion.ini"
    }
    property bool animateMotion: true
    Component.onCompleted: animateMotion = motion.value("animate", true).toString() === "true"
    Timer {
        interval: 5000
        repeat: true
        running: true
        onTriggered: { motion.sync(); scene.animateMotion = motion.value("animate", true).toString() === "true" }
    }
    readonly property bool accelerated: GraphicsInfo.api !== GraphicsInfo.Software
    Timer {
        // Keep phase through dropped frames without rendering at monitor refresh rate.
        interval: 33
        repeat: true
        // The locker can hide its source item while sampling it in the wallpaper fader.
        running: scene.playing && scene.animateMotion && scene.accelerated && background.status === Image.Ready
        onTriggered: scene.frame = Math.floor((Date.now() % 30000) * 0.024)
    }
    Item {
        // Keep the wolf in the right third on narrow displays.
        x: (scene.width - width) * 0.90
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(scene.width, scene.height * 16 / 9)
        height: width * 9 / 16
        Image {
            id: background
            anchors.fill: parent
            source: scene.lake
            sourceSize.width: Math.min(3840, Math.ceil(width * Screen.devicePixelRatio))
        }
        ShaderEffect {
            anchors.fill: parent
            visible: scene.animateMotion && scene.accelerated && background.status === Image.Ready
            property real phase: scene.frame / 720
            fragmentShader: "aurora.frag.qsb"
        }
    }
}
