// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Templates as T

T.MenuItem {
    id: entry

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: look.px(36)
    leftPadding: 12
    rightPadding: 12
    hoverEnabled: true
    Accessible.name: text

    contentItem: Txt {
        text: entry.text
        color: entry.enabled ? look.text : look.disabled
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: 8
        color: entry.enabled && entry.highlighted ? Qt.alpha(look.text, 0.08) : "transparent"
    }
}
