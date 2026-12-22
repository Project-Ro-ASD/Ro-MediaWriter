// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Templates as T

T.Popup {
    id: about

    parent: T.Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(look.px(420), parent ? parent.width - 48 : 420)
    height: implicitContentHeight + 48
    padding: 24
    modal: true
    focus: true
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside

    T.Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.35)
        radius: mainWindow.corner
    }
    background: Panel {}

    contentItem: Column {
        spacing: 14
        Image {
            source: "qrc:/brandLogo"
            sourceSize.height: 128
            height: 64
            fillMode: Image.PreserveAspectFit
        }
        Txt {
            width: parent.width
            text: qsTr("About Media Writer")
            size: 16
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        Txt {
            width: parent.width
            text: qsTr("Version %1").arg(mediawriterVersion)
            color: look.text2
        }
        Txt {
            width: parent.width
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            textFormat: Text.StyledText
            elide: Text.ElideNone
            linkColor: look.accent
            text: qsTr("Please report bugs or your suggestions on %1").arg("<a href=\"https://github.com/Project-Ro-ASD/Ro-MediaWriter/issues\">https://github.com/Project-Ro-ASD/Ro-MediaWriter/</a>")
            onLinkActivated: link => Qt.openUrlExternally(link)
            HoverHandler {
                cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor
            }
        }
        Btn {
            anchors.right: parent.right
            text: qsTr("Close")
            focus: true
            onClicked: about.close()
        }
    }
}
