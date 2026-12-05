import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import Kritzel

// A strip along the bottom of the screen: write on the left, and after a short
// pause the words are typed into the focused text field. The strip has no
// keyboard focus, so everything here is driven by pen or touch.
ApplicationWindow {
    id: win
    width: 1200
    height: 220
    visible: false
    title: "Kritzel"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 1
        color: theme.accent
        opacity: 0.6
    }

    Item {
        anchors.fill: parent
        anchors.margins: 12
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
                    text: "✓"
                    enabled: !canvas.empty
                    highlighted: !canvas.empty
                    ToolTip.text: qsTr("Insert now")
                    onClicked: backend.recognizeNow()
                }
                KeyButton {
                    text: "✕"
                    ToolTip.text: qsTr("Close")
                    onClicked: Qt.quit()
                }
            }
        }
    }
}
