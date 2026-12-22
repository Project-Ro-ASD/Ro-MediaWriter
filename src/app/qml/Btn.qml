// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Templates as T

// kind: "" (tinted), "primary", "negative" or "text"
T.Button {
    id: button

    property string kind: ""
    readonly property bool strong: kind === "primary" || kind === "negative"
    readonly property bool lit: hovered || down

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: look.px(40)
    leftPadding: look.px(kind === "text" ? 12 : 20)
    rightPadding: leftPadding
    hoverEnabled: true
    Accessible.name: text

    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }

    contentItem: Txt {
        text: button.text
        font.weight: button.strong ? Font.DemiBold : Font.Normal
        color: !button.enabled ? look.disabled
             : button.kind === "primary" ? look.accentInk
             : button.kind === "negative" ? look.negativeInk
             : button.kind === "text" && !button.lit ? look.text2 : look.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 8
        color: button.kind === "text" ? "transparent"
             : !button.enabled ? look.field
             : button.kind === "primary" ? (button.lit ? look.accentHover : look.accent)
             : button.kind === "negative" ? look.negative
             : look.mix(look.accent, button.lit ? 0.32 : 0.22, look.field)
        FocusRing {
            visible: button.visualFocus
        }
    }
}
