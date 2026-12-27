import QtQuick
Item {
    function onActivate() {}
    function onLeave() {}
    Image {
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        smooth: true
        mipmap: true
        property int hour: new Date().getHours()
        source: "file:///usr/share/sysvoid-os/" + (hour < 5 || hour >= 19 ? "night" : hour < 7 ? "dawn" : hour < 17 ? "day" : "sunset") + ".png"
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {position: 0; color: "#50132030"}
            GradientStop {position: 0.6; color: "#10132030"}
            GradientStop {position: 1; color: "#dc102034"}
        }
    }
    Column {
        x: 26; anchors.bottom: parent.bottom; anchors.bottomMargin: 28; spacing: 6
        Text {text: qsTr("Installing sysVoid OS"); color: "white"; font.pixelSize: 25; font.bold: true}
        Text {text: qsTr("Please keep the computer connected to power."); color: "#d3e9fa"; font.pixelSize: 14}
    }
}
