// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Templates as T

// The one filled button of a state: the next step, or the red one that erases a drive. Everything
// else is a normal button drawn by the system style, which has no filled or dangerous variant.
T.Button {
    id: button

    property bool dangerous: false
    readonly property color fill: dangerous ? roTheme.negative : palette.highlight
    readonly property color ink: dangerous ? (roTheme.dark ? palette.window : "white") : palette.highlightedText

    implicitWidth: Math.max(implicitContentWidth + leftPadding + rightPadding, 96)
    implicitHeight: Math.max(implicitContentHeight + topPadding + bottomPadding, 40)
    leftPadding: 20
    rightPadding: 20
    topPadding: 8
    bottomPadding: 8
    font.bold: true
    hoverEnabled: true
    Accessible.name: text

    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    contentItem: Text {
        text: button.text
        font: button.font
        color: button.enabled ? button.ink : button.palette.disabled.buttonText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: 8
        color: !button.enabled ? button.palette.button : button.down ? Qt.darker(button.fill, 1.25) : button.hovered ? Qt.darker(button.fill, 1.12) : button.fill
        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: 11
            color: "transparent"
            border.width: 2
            border.color: button.palette.windowText
            visible: button.visualFocus
        }
    }
}
