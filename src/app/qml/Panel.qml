// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Effects

// The surface of menus and lists that float above the window.
Item {
    RectangularShadow {
        anchors.fill: parent
        offset.y: 8
        blur: 28
        radius: 12
        color: Qt.rgba(0, 0, 0, 0.2)
    }
    Rectangle {
        anchors.fill: parent
        radius: 12
        color: look.surface
    }
}
