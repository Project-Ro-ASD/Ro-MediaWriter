// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts

// The way from this window to an installed system. The first step happens here; when the drive is
// ready it is ticked off and the second one is next.
RowLayout {
    id: steps

    property bool written: false
    // An image from somewhere else is written: nothing here may promise what only Ro-ASD does.
    property bool other: false
    spacing: 28

    Repeater {
        model: [
            {
                title: qsTr("Write the drive"),
                text: steps.other ? (steps.written ? qsTr("The file was written to the drive and checked from start to end.") : qsTr("The file you chose is written to your USB drive and checked."))
                                  : (steps.written ? qsTr("Ro-ASD was written to the drive and checked from start to end.") : qsTr("Ro-ASD is downloaded, verified and written to your USB drive."))
            },
            {
                title: qsTr("Start from the drive"),
                text: qsTr("Plug it into the computer you want to install on and choose it in the boot menu at startup.")
            },
            {
                title: steps.other ? qsTr("Follow the installation") : qsTr("Try it, then install"),
                text: steps.other ? qsTr("The distribution's own installer appears on the screen. Some let you try the system first.")
                                  : qsTr("Ro-ASD runs from the drive and leaves your disk alone. If you like it, start the installation there.")
            }
        ]

        Item {
            id: step
            required property var modelData
            required property int index
            readonly property bool done: steps.written && index === 0
            readonly property bool current: index === (steps.written ? 1 : 0)

            Layout.fillWidth: true
            Layout.minimumWidth: 0
            // equal columns whatever the texts are
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            implicitHeight: small.y + small.height

            Rectangle {
                width: parent.width
                height: 2
                color: step.done ? look.positive : step.current ? look.accent : Qt.alpha(look.imageInk, 0.26)
                Behavior on color {
                    enabled: appearance.animated
                    ColorAnimation { duration: 400; easing.type: Easing.InOutQuad }
                }
            }
            Txt {
                id: number
                y: 14
                visible: !step.done
                text: step.index + 1
                size: 16
                font.weight: step.current ? Font.DemiBold : Font.Normal
                color: step.current ? look.accent : look.imageInk2
            }
            Tick {
                id: tick
                y: number.y + (number.height - height) / 2
                visible: step.done
            }
            Txt {
                id: title
                anchors.left: step.done ? tick.right : number.right
                anchors.leftMargin: 8
                anchors.right: parent.right
                y: 14
                text: step.modelData.title
                size: 16
                font.weight: Font.DemiBold
                color: look.imageInk
            }
            Txt {
                id: small
                y: title.y + title.height + 2
                width: parent.width - rightInset
                // A last line with a single short word looks lost: then the lines get a bit shorter.
                property real rightInset: 0
                property var lines: []
                readonly property string layoutKey: text + step.width + font.pointSize
                onLineLaidOut: line => {
                    if (line.number === 0)
                        lines = []
                    lines.push(line.implicitWidth)
                }
                onLayoutKeyChanged: settle()
                Component.onCompleted: settle()
                function settle() {
                    rightInset = 0
                    const count = lineCount
                    if (count < 2 || lines[count - 1] >= step.width / 4)
                        return
                    // Among the widths with as many lines take the one that fills the lines best.
                    let best = 0
                    let least = Infinity
                    for (let inset = 4; inset < step.width / 3; inset += 4) {
                        rightInset = inset
                        if (lineCount > count)
                            break
                        const gaps = lines.slice(0, -1).reduce((sum, w) => sum + (step.width - w) ** 2, 0)
                        if (lines[count - 1] >= step.width / 4 && gaps < least) {
                            least = gaps
                            best = inset
                        }
                    }
                    rightInset = best
                }
                text: step.modelData.text
                // 13.5 pixels: fonts are drawn in whole sizes only
                size: 14
                leading: 1.4
                font.letterSpacing: -0.25 * look.scale
                color: look.imageInk2
                wrapMode: Text.WordWrap
                maximumLineCount: 5
            }
        }
    }
}
