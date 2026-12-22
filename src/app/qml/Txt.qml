// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Text {
    property real size: 14
    property real leading: 1.45

    color: look.text
    font.family: look.family
    // not pixelSize, which takes whole numbers only
    font.pointSize: size * look.scale * 72 / (Screen.logicalPixelDensity * 25.4)
    lineHeightMode: Text.FixedHeight
    lineHeight: size * leading * look.scale
    textFormat: Text.PlainText
    elide: Text.ElideRight
}
