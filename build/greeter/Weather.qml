import QtQuick

// Independent of the login form. Only request a fixed public weather URL.
Item {
    id: panel
    required property color ink
    required property color accent
    required property bool night
    required property real availableWidth
    property var conditions: null
    property var request: null
    width: Math.min(availableWidth, row.width)
    height: 48
    visible: enabled && conditions !== null && availableWidth >= 260

    function lookup() {
        if (!enabled || request) return
        const xhr = new XMLHttpRequest()
        request = xhr
        xhr.onreadystatechange = function() {
            if (xhr.readyState !== XMLHttpRequest.DONE || request !== xhr) return
            timeout.stop()
            request = null
            conditions = null
            if (xhr.status === 200 && xhr.responseText.length < 262144) {
                try {
                    const data = JSON.parse(xhr.responseText)
                    const current = data.current_condition[0]
                    const area = data.nearest_area[0]
                    const city = area.areaName[0].value
                    const description = current.weatherDesc[0].value
                    const fahrenheit = area.country[0].value === "United States of America" ||
                                       area.country[0].value === "United States"
                    const degrees = fahrenheit ? current.temp_F : current.temp_C
                    if (typeof city === "string" && city.trim() && typeof description === "string" &&
                        description.trim() && /^-?[0-9]{1,3}$/.test(String(degrees))) {
                        conditions = { city: city.trim().slice(0,48), summary: description.trim().slice(0,60),
                                       temperature: degrees + (fahrenheit ? "°F" : "°C") }
                    }
                } catch (e) { conditions = null }
            }
            refresh.interval = conditions ? 900000 : 120000
            refresh.restart()
        }
        xhr.open("GET", "https://wttr.in/?format=j1", true)
        timeout.restart()
        xhr.send()
    }
    Timer {
        id: timeout
        interval: 6000
        onTriggered: {
            const expired = panel.request
            panel.request = null
            if (expired) expired.abort()
            panel.conditions = null
            refresh.interval = 120000
            refresh.restart()
        }
    }
    Timer { id: refresh; interval: 800; running: panel.enabled; onTriggered: panel.lookup() }

    Row {
        id: row
        spacing: 14
        Canvas {
            id: glyph
            width: visible ? 44 : 0
            height: 48
            visible: panel.availableWidth >= 370
            property string summary: panel.conditions ? panel.conditions.summary.toLowerCase() : ""
            property bool dark: panel.night
            onSummaryChanged: requestPaint()
            onDarkChanged: requestPaint()
            onPaint: {
                const c = getContext("2d")
                c.clearRect(0,0,width,height)
                const clear = /sunny|clear/.test(summary)
                const wet = /rain|shower|drizzle|sleet|thunder/.test(summary)
                const snow = /snow|ice|blizzard/.test(summary)
                c.lineWidth = 2
                c.lineCap = "round"
                c.strokeStyle = dark ? "#e5f6ff" : "#855415"
                if (clear || /partly/.test(summary)) {
                    c.save()
                    c.translate(clear ? 22 : 28, clear ? 24 : 16)
                    c.fillStyle = dark ? "#eefaff" : "#ffcc65"
                    c.beginPath()
                    if (dark) {
                        c.arc(0,0,13,-1.15,2.85)
                        c.arc(-6,-7,12,1.98,-0.42,true)
                    } else {
                        c.arc(0,0,9,0,2*Math.PI)
                        c.stroke()
                        for (let i=0; i<8; ++i) {
                            c.rotate(Math.PI/4)
                            c.moveTo(12,0); c.lineTo(15,0)
                        }
                        c.stroke()
                    }
                    c.fill()
                    c.restore()
                }
                if (!clear) {
                    c.strokeStyle = panel.accent
                    c.fillStyle = dark ? "#accddd" : "#f4fcff"
                    c.beginPath()
                    c.moveTo(10,32)
                    c.bezierCurveTo(0,32,0,18,11,18)
                    c.bezierCurveTo(14,5,32,7,33,19)
                    c.bezierCurveTo(44,18,45,32,34,32)
                    c.closePath(); c.fill(); c.stroke()
                    for (let x=15; x<=31 && (wet || snow); x+=8) {
                        c.beginPath(); c.moveTo(x,37); c.lineTo(x-(wet ? 2 : 0),wet ? 41 : 38); c.stroke()
                    }
                }
            }
        }
        Text {
            height: 48; verticalAlignment: Text.AlignVCenter
            font.family: "Inter Display"; font.pixelSize: 33; font.weight: Font.Medium
            color: panel.ink; text: panel.conditions ? panel.conditions.temperature : ""
        }
        Rectangle { y: 6; height: 36; width: 1; color: panel.accent; opacity: 0.7 }
        Column {
            y: 2
            Text {
                textFormat: Text.PlainText; elide: Text.ElideRight
                width: Math.max(0, Math.min(190, implicitWidth, panel.availableWidth - (glyph.visible ? 210 : 150)))
                font.family: "Inter Display"; font.pixelSize: 19; font.weight: Font.DemiBold
                color: panel.ink; text: panel.conditions ? panel.conditions.city : ""
            }
            Text {
                textFormat: Text.PlainText; elide: Text.ElideRight
                width: Math.max(0, Math.min(190, implicitWidth, panel.availableWidth - (glyph.visible ? 210 : 150)))
                font.family: "Inter Display"; font.pixelSize: 15
                color: panel.accent; text: !panel.conditions ? "" : panel.night && /^sunny$/i.test(panel.conditions.summary) ? qsTr("Clear") : panel.conditions.summary
            }
        }
    }
}
