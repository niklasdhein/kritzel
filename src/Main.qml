import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import Kritzel

// A pad floating above the windows: write on the left, and after a short pause
// the words are typed into the focused text field. The pad has no keyboard
// focus, so everything here is driven by pen or touch. Drag it by the bar on
// top, and resize it from the bottom right corner.
ApplicationWindow {
    id: win
    width: 900
    height: 300
    visible: false
    title: "Kritzel"
    color: "transparent"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    // The pad itself. While it is being made smaller the window keeps its
    // size around it, and the space it leaves stays see-through.
    Item {
        id: pad
        width: placement.geometry.width
        height: placement.geometry.height

        Rectangle {
            id: frame
            anchors.fill: parent
            radius: theme.radius
            color: "#0e0e10"
            border.color: Qt.alpha(theme.accent, 0.6)
        }

        // Drag bar: the pad follows the pen or finger that holds it.
        Item {
            id: grip
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: 30

            Rectangle {
                anchors.centerIn: parent
                width: 56
                height: 5
                radius: 2.5
                color: gripArea.pressed ? theme.accent : "#45454d"
            }
            MouseArea {
                id: gripArea
                anchors.fill: parent
                preventStealing: true
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                onPressed: mouse => {
                    const p = mapToItem(null, mouse.x, mouse.y)
                    placement.beginMove(p.x, p.y)
                }
                onPositionChanged: mouse => {
                    const p = mapToItem(null, mouse.x, mouse.y)
                    placement.moveTo(p.x, p.y)
                }
                onReleased: placement.save()
            }

            ToolButton {
                anchors { right: parent.right; top: parent.top; bottom: parent.bottom; rightMargin: 4 }
                width: 44
                padding: 0
                focusPolicy: Qt.NoFocus
                text: "✕"
                font.pixelSize: 16
                ToolTip.text: qsTr("Close")
                ToolTip.visible: hovered
                ToolTip.delay: 600
                onClicked: Qt.quit()
            }
        }

        // Resize corner, large enough for a fingertip.
        Item {
            z: 1
            anchors { right: parent.right; bottom: parent.bottom }
            width: 34
            height: 34

            Canvas {
                anchors { right: parent.right; bottom: parent.bottom; margins: 5 }
                width: 16
                height: 16
                property color stroke: cornerArea.pressed ? theme.accent : "#55555f"
                onStrokeChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    ctx.strokeStyle = stroke
                    ctx.lineWidth = 2
                    ctx.lineCap = "round"
                    for (const d of [4, 10, 16]) {
                        ctx.beginPath()
                        ctx.moveTo(width - 1, height - d)
                        ctx.lineTo(width - d, height - 1)
                        ctx.stroke()
                    }
                }
            }
            MouseArea {
                id: cornerArea
                anchors.fill: parent
                preventStealing: true
                cursorShape: Qt.SizeFDiagCursor
                onPressed: mouse => {
                    const p = mapToItem(null, mouse.x, mouse.y)
                    placement.beginResize(p.x, p.y)
                }
                onPositionChanged: mouse => {
                    const p = mapToItem(null, mouse.x, mouse.y)
                    placement.resizeTo(p.x, p.y)
                }
                onReleased: placement.endResize()
                onCanceled: placement.endResize()
            }
        }

        Item {
            anchors.fill: parent
            anchors { leftMargin: 12; rightMargin: 12; topMargin: grip.height; bottomMargin: 26 }
            LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
            LayoutMirroring.childrenInherit: true

            RowLayout {
                anchors.fill: parent
                spacing: 12

                Rectangle {
                    id: paper
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: theme.radius
                    color: "#17171b"
                    border.color: canvas.empty ? "#26262c" : Qt.alpha(theme.accent, 0.5)
                    clip: true

                    // Baseline guide, so words stay on one line.
                    Rectangle {
                        x: 24
                        width: parent.width - 48
                        y: parent.height * 0.68
                        height: 1
                        color: "#2e2e36"
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: canvas.empty && !backend.busy && backend.lastText === "" && backend.error === ""
                        text: qsTr("Write here")
                        color: "#55555f"
                        font.pixelSize: 26
                    }

                    InkCanvas {
                        id: canvas
                        anchors.fill: parent
                        inkColor: "#ececf1"
                        inkWidth: 3.2
                        Component.onCompleted: backend.attach(canvas)
                    }

                    // What was just typed, or what went wrong.
                    Row {
                        anchors { left: parent.left; top: parent.top; margins: 10 }
                        spacing: 8

                        BusyIndicator {
                            width: 22; height: 22
                            running: backend.busy
                            visible: running
                            padding: 0
                        }
                        Label {
                            visible: backend.error !== ""
                            text: backend.error
                            color: "#ff6b6b"
                            font.pixelSize: 14
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Label {
                            visible: backend.error === "" && backend.lastText !== ""
                            text: qsTr("Typed: %1").arg(backend.lastText.trim())
                            color: "#8a8a96"
                            font.pixelSize: 14
                            elide: Text.ElideRight
                            width: Math.min(implicitWidth, paper.width - 60)
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                }

                GridLayout {
                    Layout.fillHeight: true
                    columns: 2
                    rowSpacing: 6
                    columnSpacing: 6

                    component KeyButton: Button {
                        Layout.fillHeight: true
                        Layout.preferredWidth: 84
                        focusPolicy: Qt.NoFocus
                        font.pixelSize: 26
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered && ToolTip.text !== ""
                        ToolTip.delay: 600

                        // Drawn by hand: Material's raised buttons look different
                        // enabled and disabled on this dark strip, and these
                        // should read as one row of keys.
                        background: Rectangle {
                            radius: Math.min(4, theme.radius)
                            color: parent.down ? Qt.alpha(theme.accent, 0.35)
                                 : parent.highlighted ? Qt.alpha(theme.accent, 0.18)
                                 : "#1c1c21"
                            border.color: parent.highlighted ? Qt.alpha(theme.accent, 0.6) : "#26262c"
                        }
                        contentItem: Label {
                            text: parent.text
                            font: parent.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: !parent.enabled ? "#45454d" : parent.highlighted ? theme.accent : "#e6e6ea"
                        }
                    }

                    KeyButton {
                        text: "⌫"
                        ToolTip.text: qsTr("Backspace")
                        onClicked: backend.backspace()
                        autoRepeat: true
                    }
                    KeyButton {
                        text: "↶"
                        enabled: backend.canUndo
                        ToolTip.text: qsTr("Undo last word")
                        onClicked: backend.undo()
                    }
                    KeyButton {
                        text: "␣"
                        ToolTip.text: qsTr("Space")
                        onClicked: backend.space()
                    }
                    KeyButton {
                        text: "⏎"
                        ToolTip.text: qsTr("Enter")
                        onClicked: backend.enter()
                    }
                    KeyButton {
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        text: "✓"
                        enabled: !canvas.empty
                        highlighted: !canvas.empty
                        ToolTip.text: qsTr("Insert now")
                        onClicked: backend.recognizeNow()
                    }
                }
            }
        }
    }
}
