import QtQuick 2.9
import org.asteroid.controls 1.0
import org.asteroid.power 1.0

Application {
    id: app
    centerColor: "#15324A"
    outerColor: "#05080F"

    PowerMonitor {
        id: pm
        onUpdated: graphCanvas.requestPaint()
    }

    property int selectedGraphIdx: -1
    property int currentPage: 0

    Flickable {
        id: pager
        anchors.fill: parent
        contentWidth: app.width * 4
        contentHeight: app.height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: true

        NumberAnimation on contentX {
            id: snapAnim
            duration: 200
            easing.type: Easing.OutCubic
        }

        function snapToNearest() {
            var idx = Math.max(0, Math.min(3, Math.round(contentX / app.width)))
            app.currentPage = idx
            snapAnim.to = idx * app.width
            snapAnim.restart()
        }

        onMovementEnded: snapToNearest()
        onDragEnded: if (!flicking) snapToNearest()

        Row {
            width: app.width * 4
            height: app.height

        // ============================================================
        // PAGE 1: MUNINN OVERVIEW (2x2 Forecast Grid + Live Micro Strip)
        // ============================================================
        Item {
            width: app.width
            height: app.height
            Column {
                anchors.centerIn: parent
                width: parent.width * 0.78
                spacing: Dims.h(2.2)

                Column {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 2
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "POWER INTELLIGENCE"
                        color: "#7DD3FC"
                        font.pixelSize: Dims.h(3.0)
                        font.bold: true
                        font.letterSpacing: 1.4
                    }
                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: Dims.w(2.5)
                        Text {
                            text: pm.capacity + "%"
                            color: "#FFFFFF"
                            font.pixelSize: Dims.h(9.5)
                            font.bold: true
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Rectangle {
                            height: Dims.h(5.2)
                            width: statusLbl.implicitWidth + Dims.w(4.5)
                            radius: height / 2
                            anchors.verticalCenter: parent.verticalCenter
                            color: pm.status === "Charging" ? "#2E34D399" : "#2238BDF8"
                            border.width: 1
                            border.color: pm.status === "Charging" ? "#6634D399" : "#5538BDF8"
                            Text {
                                id: statusLbl
                                anchors.centerIn: parent
                                text: pm.status
                                color: pm.status === "Charging" ? "#34D399" : "#7DD3FC"
                                font.pixelSize: Dims.h(3.0)
                                font.bold: true
                            }
                        }
                    }
                }

                // Muninn 2x2 Grid
                Grid {
                    columns: 2
                    spacing: Dims.w(2.5)
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width

                    // 1. Time Left
                    Rectangle {
                        width: (parent.width - parent.spacing) / 2
                        height: Dims.h(16.5)
                        radius: Dims.h(4.0)
                        color: "#B8121E2E"
                        border.width: 1
                        border.color: "#287DD3FC"
                        Column {
                            anchors.centerIn: parent
                            spacing: 1
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: pm.timeLeftText
                                color: "#38BDF8"
                                font.pixelSize: Dims.h(6.0)
                                font.bold: true
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: pm.status === "Charging" ? "To full" : "Time left"
                                color: "#99FFFFFF"
                                font.pixelSize: Dims.h(3.0)
                            }
                        }
                    }

                    // 2. Drain Rate % / hr
                    Rectangle {
                        width: (parent.width - parent.spacing) / 2
                        height: Dims.h(16.5)
                        radius: Dims.h(4.0)
                        color: "#B8121E2E"
                        border.width: 1
                        border.color: "#287DD3FC"
                        Column {
                            anchors.centerIn: parent
                            spacing: 1
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: pm.drainRateText
                                color: "#FBBF24"
                                font.pixelSize: Dims.h(6.0)
                                font.bold: true
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "Per hour"
                                color: "#99FFFFFF"
                                font.pixelSize: Dims.h(3.0)
                            }
                        }
                    }

                    // 3. Last Charge
                    Rectangle {
                        width: (parent.width - parent.spacing) / 2
                        height: Dims.h(15.5)
                        radius: Dims.h(4.0)
                        color: "#B8121E2E"
                        border.width: 1
                        border.color: "#287DD3FC"
                        Column {
                            anchors.centerIn: parent
                            spacing: 1
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: pm.lastChargeText
                                color: "#F1F5F9"
                                font.pixelSize: Dims.h(4.8)
                                font.bold: true
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "Last charge"
                                color: "#99FFFFFF"
                                font.pixelSize: Dims.h(3.0)
                            }
                        }
                    }

                    // 4. Next Charge
                    Rectangle {
                        width: (parent.width - parent.spacing) / 2
                        height: Dims.h(15.5)
                        radius: Dims.h(4.0)
                        color: "#B8121E2E"
                        border.width: 1
                        border.color: "#287DD3FC"
                        Column {
                            anchors.centerIn: parent
                            spacing: 1
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: pm.nextChargeText
                                color: "#F1F5F9"
                                font.pixelSize: Dims.h(4.8)
                                font.bold: true
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "Next charge"
                                color: "#99FFFFFF"
                                font.pixelSize: Dims.h(3.0)
                            }
                        }
                    }
                }

                // Live hardware micro strip
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: pm.powerMw + " mW  •  " + pm.tempC.toFixed(1) + "°C  •  " + pm.voltageV.toFixed(2) + "V"
                    color: "#B0FFFFFF"
                    font.pixelSize: Dims.h(3.3)
                }
            }
        }

        // ============================================================
        // PAGE 2: 24H BATTERY HISTORY GRAPH (Muninn Graph)
        // ============================================================
        Item {
            width: app.width
            height: app.height
            Column {
                anchors.centerIn: parent
                width: parent.width * 0.80
                spacing: Dims.h(2.5)

                Column {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 2
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "24H BATTERY CURVE"
                        color: "#7DD3FC"
                        font.pixelSize: Dims.h(3.0)
                        font.bold: true
                        font.letterSpacing: 1.4
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: {
                            var pts = pm.historyPoints
                            if (!pts || pts.length === 0) return "Collecting samples..."
                            var idx = (app.selectedGraphIdx >= 0 && app.selectedGraphIdx < pts.length) ? app.selectedGraphIdx : (pts.length - 1)
                            var p = pts[idx]
                            return p.time + "  •  " + p.cap + "%  •  " + p.mw + " mW"
                        }
                        color: "#FFFFFF"
                        font.pixelSize: Dims.h(3.6)
                        font.bold: true
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Dims.h(38)
                    radius: Dims.h(4.5)
                    color: "#B8121E2E"
                    border.width: 1
                    border.color: "#287DD3FC"

                    Canvas {
                        id: graphCanvas
                        anchors.fill: parent
                        anchors.margins: Dims.w(3.5)
                        onPaint: {
                            var ctx = getContext("2d")
                            ctx.clearRect(0, 0, width, height)
                            var pts = pm.historyPoints
                            if (!pts || pts.length === 0) return

                            // Horizontal 100% / 50% / 0% guide lines
                            ctx.strokeStyle = "rgba(255,255,255,0.12)"
                            ctx.lineWidth = 1
                            for (var g = 0; g <= 2; g++) {
                                var gy = 6 + (height - 12) * (g / 2.0)
                                ctx.beginPath()
                                ctx.moveTo(0, gy)
                                ctx.lineTo(width, gy)
                                ctx.stroke()
                            }

                            var n = pts.length
                            var stepX = n > 1 ? (width - 12) / (n - 1) : 0

                            // Area fill
                            if (n > 1) {
                                var grad = ctx.createLinearGradient(0, 0, 0, height)
                                grad.addColorStop(0, "rgba(56,189,248,0.34)")
                                grad.addColorStop(1, "rgba(56,189,248,0.0)")
                                ctx.fillStyle = grad
                                ctx.beginPath()
                                for (var i = 0; i < n; i++) {
                                    var x = 6 + i * stepX
                                    var y = height - 6 - ((pts[i].cap / 100.0) * (height - 12))
                                    if (i === 0) ctx.moveTo(x, y)
                                    else ctx.lineTo(x, y)
                                }
                                ctx.lineTo(6 + (n - 1) * stepX, height - 6)
                                ctx.lineTo(6, height - 6)
                                ctx.closePath()
                                ctx.fill()
                            }

                            // Curve stroke
                            ctx.strokeStyle = "#38BDF8"
                            ctx.lineWidth = 2.5
                            ctx.beginPath()
                            for (var j = 0; j < n; j++) {
                                var x2 = n > 1 ? (6 + j * stepX) : (width / 2)
                                var y2 = height - 6 - ((pts[j].cap / 100.0) * (height - 12))
                                if (j === 0) ctx.moveTo(x2, y2)
                                else ctx.lineTo(x2, y2)
                            }
                            ctx.stroke()

                            // Dots
                            var sel = (app.selectedGraphIdx >= 0 && app.selectedGraphIdx < n) ? app.selectedGraphIdx : (n - 1)
                            for (var k = 0; k < n; k++) {
                                var x3 = n > 1 ? (6 + k * stepX) : (width / 2)
                                var y3 = height - 6 - ((pts[k].cap / 100.0) * (height - 12))
                                ctx.fillStyle = (k === sel) ? "#FBBF24" : (pts[k].charging ? "#34D399" : "#38BDF8")
                                ctx.beginPath()
                                ctx.arc(x3, y3, (k === sel) ? 4.5 : 2.5, 0, Math.PI * 2)
                                ctx.fill()
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            var pts = pm.historyPoints
                            if (!pts || pts.length < 2) return
                            var frac = Math.max(0, Math.min(1, mouse.x / width))
                            app.selectedGraphIdx = Math.round(frac * (pts.length - 1))
                            graphCanvas.requestPaint()
                        }
                    }
                }

                Column {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 2
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: pm.drainedSinceChargeText
                        color: "#E2E8F0"
                        font.pixelSize: Dims.h(3.6)
                        font.bold: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Tap chart to inspect • 30m logger"
                        color: "#77FFFFFF"
                        font.pixelSize: Dims.h(2.8)
                    }
                }
            }
        }

        // ============================================================
        // PAGE 3: LONG-TERM STATS + LIVE PROCESSES
        // ============================================================
        Item {
            width: app.width
            height: app.height
            Column {
                anchors.centerIn: parent
                width: parent.width * 0.78
                spacing: Dims.h(1.8)

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "LONG-TERM & LIVE"
                    color: "#7DD3FC"
                    font.pixelSize: Dims.h(3.0)
                    font.bold: true
                    font.letterSpacing: 1.4
                }

                // Stat rows
                Repeater {
                    model: [
                        { lbl: "Avg Drain (7d)", val: pm.avgDrain7dText, col: "#38BDF8" },
                        { lbl: "Est. Full Life", val: pm.estFullLifeText, col: "#FFFFFF" },
                        { lbl: "Between Charges", val: pm.mtbcText, col: "#FFFFFF" }
                    ]
                    delegate: Rectangle {
                        width: parent.width
                        height: Dims.h(8.5)
                        radius: Dims.h(2.8)
                        color: "#B8121E2E"
                        border.width: 1
                        border.color: "#227DD3FC"
                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: Dims.w(3.5)
                            anchors.rightMargin: Dims.w(3.5)
                            Text {
                                text: modelData.lbl
                                color: "#99FFFFFF"
                                font.pixelSize: Dims.h(3.2)
                                anchors.verticalCenter: parent.verticalCenter
                                width: parent.width * 0.56
                            }
                            Text {
                                text: modelData.val
                                color: modelData.col
                                font.pixelSize: Dims.h(3.4)
                                font.bold: true
                                horizontalAlignment: Text.AlignRight
                                anchors.verticalCenter: parent.verticalCenter
                                width: parent.width * 0.44
                            }
                        }
                    }
                }

                // Compact Live CPU / RAM / Top 3 Processes
                Rectangle {
                    width: parent.width
                    height: Dims.h(26)
                    radius: Dims.h(3.5)
                    color: "#B8121E2E"
                    border.width: 1
                    border.color: "#227DD3FC"
                    Column {
                        anchors.fill: parent
                        anchors.margins: Dims.w(3.0)
                        spacing: Dims.h(1.0)
                        Row {
                            width: parent.width
                            Text {
                                text: "LIVE CPU " + pm.cpuPercent + "%"
                                color: "#7DD3FC"
                                font.pixelSize: Dims.h(2.8)
                                font.bold: true
                                width: parent.width * 0.5
                            }
                            Text {
                                text: "RAM " + pm.ramUsedMb + "/" + pm.ramTotalMb + "M"
                                color: "#99FFFFFF"
                                font.pixelSize: Dims.h(2.8)
                                horizontalAlignment: Text.AlignRight
                                width: parent.width * 0.5
                            }
                        }
                        Repeater {
                            model: pm.topProcesses.slice(0, 3)
                            delegate: Row {
                                width: parent.width
                                Text {
                                    text: modelData.name
                                    color: "#E2E8F0"
                                    font.pixelSize: Dims.h(3.0)
                                    elide: Text.ElideRight
                                    width: parent.width * 0.65
                                }
                                Text {
                                    text: modelData.cpu
                                    color: "#34D399"
                                    font.pixelSize: Dims.h(3.0)
                                    font.bold: true
                                    horizontalAlignment: Text.AlignRight
                                    width: parent.width * 0.35
                                }
                            }
                        }
                    }
                }
            }
        }

        // ============================================================
        // PAGE 4: SMART BATTERY ALERTS (Muninn Settings)
        // ============================================================
        Item {
            width: app.width
            height: app.height
            Column {
                anchors.centerIn: parent
                width: parent.width * 0.78
                spacing: Dims.h(2.2)

                Column {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 2
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "SMART ALERTS"
                        color: "#7DD3FC"
                        font.pixelSize: Dims.h(3.0)
                        font.bold: true
                        font.letterSpacing: 1.4
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "30m background logger active"
                        color: "#88FFFFFF"
                        font.pixelSize: Dims.h(2.8)
                    }
                }

                // Low Battery Threshold
                Rectangle {
                    width: parent.width
                    height: Dims.h(13.5)
                    radius: Dims.h(3.8)
                    color: "#B8121E2E"
                    border.width: 1
                    border.color: "#287DD3FC"
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: Dims.w(4)
                        anchors.rightMargin: Dims.w(4)
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width * 0.72
                            Text { text: "Low Battery Alert"; color: "#FFFFFF"; font.pixelSize: Dims.h(3.5); font.bold: true }
                            Text { text: "Tap to cycle 50/20/10/Off"; color: "#88FFFFFF"; font.pixelSize: Dims.h(2.6) }
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width * 0.28
                            horizontalAlignment: Text.AlignRight
                            text: pm.lowBatteryThreshold > 0 ? (pm.lowBatteryThreshold + "%") : "Off"
                            color: pm.lowBatteryThreshold > 0 ? "#38BDF8" : "#66FFFFFF"
                            font.pixelSize: Dims.h(3.8)
                            font.bold: true
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: pm.cycleLowBatteryThreshold() }
                }

                // High Drain Alert
                Rectangle {
                    width: parent.width
                    height: Dims.h(13.5)
                    radius: Dims.h(3.8)
                    color: "#B8121E2E"
                    border.width: 1
                    border.color: "#287DD3FC"
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: Dims.w(4)
                        anchors.rightMargin: Dims.w(4)
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width * 0.75
                            Text { text: "High Drain Alert"; color: "#FFFFFF"; font.pixelSize: Dims.h(3.5); font.bold: true }
                            Text { text: "Warn on >15%/hr spike"; color: "#88FFFFFF"; font.pixelSize: Dims.h(2.6) }
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width * 0.25
                            horizontalAlignment: Text.AlignRight
                            text: pm.highDrainAlert ? "On" : "Off"
                            color: pm.highDrainAlert ? "#34D399" : "#66FFFFFF"
                            font.pixelSize: Dims.h(3.8)
                            font.bold: true
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: pm.toggleHighDrainAlert() }
                }

                // 2 Hours Left Alert
                Rectangle {
                    width: parent.width
                    height: Dims.h(13.5)
                    radius: Dims.h(3.8)
                    color: "#B8121E2E"
                    border.width: 1
                    border.color: "#287DD3FC"
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: Dims.w(4)
                        anchors.rightMargin: Dims.w(4)
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width * 0.75
                            Text { text: "2 Hours Left Alert"; color: "#FFFFFF"; font.pixelSize: Dims.h(3.5); font.bold: true }
                            Text { text: "Notify before watch dies"; color: "#88FFFFFF"; font.pixelSize: Dims.h(2.6) }
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width * 0.25
                            horizontalAlignment: Text.AlignRight
                            text: pm.twoHourAlert ? "On" : "Off"
                            color: pm.twoHourAlert ? "#34D399" : "#66FFFFFF"
                            font.pixelSize: Dims.h(3.8)
                            font.bold: true
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: pm.toggleTwoHourAlert() }
                }
            }
        }
        }
    }

    // Bottom Page Indicator Dots
    Row {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Dims.h(4.0)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Dims.w(2.0)
        Repeater {
            model: 4
            Rectangle {
                width: app.currentPage === index ? Dims.w(5.5) : Dims.w(2.0)
                height: Dims.w(2.0)
                radius: height / 2
                color: app.currentPage === index ? "#38BDF8" : "#44FFFFFF"
                Behavior on width { NumberAnimation { duration: 160 } }
            }
        }
    }
}
