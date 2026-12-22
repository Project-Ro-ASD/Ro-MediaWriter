// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

// The large heading. Its lines are about equally long: it is made as narrow as the number of its
// lines allows.
Item {
    id: headline

    property string text
    property bool compact: false
    // the longest line, in digits
    readonly property real limit: Math.min(width, digit.advanceWidth * (compact ? 30 : 17))

    implicitHeight: shown.lineCount * shown.lineHeight

    onLimitChanged: balance()
    onTextChanged: balance()
    Component.onCompleted: balance()

    function balance() {
        probe.text = shown.text = text
        probe.width = limit
        const lines = probe.lineCount
        let low = limit / 3
        let high = limit
        while (high - low > 3) {
            const middle = (low + high) / 2
            probe.width = middle
            if (probe.lineCount > lines || probe.contentWidth > middle)
                low = middle
            else
                high = middle
        }
        shown.width = Math.ceil(high)
    }

    TextMetrics {
        id: digit
        font.family: look.family
        font.pointSize: shown.font.pointSize
        font.weight: Font.DemiBold
        text: "0"
    }

    component Line: Txt {
        size: headline.compact ? 30 : 40
        leading: 1.12
        font.weight: Font.DemiBold
        font.letterSpacing: -0.025 * size * look.scale
        color: look.imageInk
        wrapMode: Text.WordWrap
        elide: Text.ElideNone
    }
    Line {
        id: probe
        visible: false
        onFontChanged: headline.balance()
    }
    FontMetrics {
        id: metrics
        font: shown.font
    }
    Line {
        id: shown
        // The line is lower than the font: share the difference between its top and its bottom.
        y: (lineHeight - metrics.height) / 2
        Accessible.role: Accessible.Heading
    }
}
