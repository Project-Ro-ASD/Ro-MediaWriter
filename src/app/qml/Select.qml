// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Templates as T

T.ComboBox {
    id: select

    // how the text of an entry is shown
    property var tidy: text => text

    implicitWidth: 120
    implicitHeight: look.px(40)
    leftPadding: 12
    rightPadding: 34
    hoverEnabled: true

    HoverHandler {
        cursorShape: select.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }

    contentItem: Txt {
        text: select.tidy(select.displayText)
        font.weight: Font.DemiBold
        color: select.enabled ? look.text : look.text2
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 8
        color: look.field
        FocusRing {
            visible: select.visualFocus
        }
    }

    // two sides of a small turned square
    indicator: Item {
        x: select.width - width - 14
        y: 14 + (select.height - 40) / 2
        width: 8.6
        height: 8.6
        rotation: 45
        Rectangle {
            anchors.right: parent.right
            width: 1.6
            height: parent.height
            color: look.text2
            antialiasing: true
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1.6
            color: look.text2
            antialiasing: true
        }
    }

    delegate: T.ItemDelegate {
        id: row
        required property var model
        required property int index
        width: ListView.view.width
        implicitHeight: look.px(36)
        leftPadding: 12
        rightPadding: 12
        highlighted: select.highlightedIndex === index
        Accessible.name: contentItem.text
        contentItem: Txt {
            text: select.tidy(row.model[select.textRole] ?? row.model.modelData?.[select.textRole] ?? "")
            font.weight: select.currentIndex === row.index ? Font.DemiBold : Font.Normal
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 8
            color: row.highlighted ? Qt.alpha(look.text, 0.08) : "transparent"
        }
    }

    popup: T.Popup {
        y: -height - 6
        width: select.width
        height: Math.min(contentItem.implicitHeight + 12, look.px(36) * 7 + 12)
        padding: 6
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: select.delegateModel
            currentIndex: select.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds
        }
        background: Panel {}
    }
}
