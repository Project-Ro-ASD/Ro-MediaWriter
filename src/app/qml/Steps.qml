// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

// The way from this window to an installed Ro-ASD. The first step happens here; when the drive is
// ready it is ticked off and the second one is next.
RowLayout {
    id: steps

    property bool written: false
    spacing: 28

    Repeater {
        model: [
            {
                title: qsTr("Write the drive"),
                text: steps.written ? qsTr("Ro-ASD was written to the drive and checked from start to end.") : qsTr("Ro-ASD is downloaded, verified and written to your USB drive.")
            },
            {
                title: qsTr("Start from the drive"),
                text: qsTr("Plug it into the computer you want to install on and choose it in the boot menu at startup.")
            },
            {
                title: qsTr("Try it, then install"),
                text: qsTr("Ro-ASD runs from the drive and leaves your disk alone. If you like it, start the installation there.")
            }
        ]

        ColumnLayout {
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
            spacing: 2

            Rectangle {
                Layout.fillWidth: true
                Layout.bottomMargin: 9
                implicitHeight: 2
                color: step.done ? roTheme.positive : step.current ? palette.highlight : Qt.alpha(palette.windowText, 0.26)
            }
            RowLayout {
                spacing: 8
                QQC2.Label {
                    Layout.alignment: Qt.AlignBaseline
                    text: step.done ? "✓" : step.index + 1
                    font.pointSize: title.font.pointSize
                    font.bold: step.done || step.current
                    color: step.done ? roTheme.positive : step.current ? palette.highlight : palette.windowText
                }
                QQC2.Label {
                    id: title
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignBaseline
                    text: step.modelData.title
                    font.pointSize: units.basePointSize * 1.15
                    font.bold: true
                    elide: Text.ElideRight
                }
            }
            QQC2.Label {
                Layout.fillWidth: true
                text: step.modelData.text
                wrapMode: Text.WordWrap
                maximumLineCount: 5
                elide: Text.ElideRight
            }
        }
    }
}
