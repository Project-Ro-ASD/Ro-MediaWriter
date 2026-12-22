// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

// The picture behind the window. While an image is downloaded and written it gains its colours from
// left to right behind a waving edge (shaders/wave.frag). It is redrawn only while that moves.
Item {
    id: backdrop

    // 0-1, how much of the picture is coloured
    property real progress: 1
    // The edge waves only while work is going on; it comes to rest when this turns false.
    property bool moving: false
    // The edge changes from the colour of the work to that of the check.
    property bool checked: false
    property bool finished: false
    property bool animated: true
    property real corner: 0
    // The software renderer has no shaders: it gets a straight edge.
    readonly property bool canWave: GraphicsInfo.api !== GraphicsInfo.Software

    property real shown: 1
    property real phase: 0
    property real speed: 0
    property real green: 0

    onProgressChanged: if (!animated) settle()
    onCheckedChanged: if (!animated) settle()
    onAnimatedChanged: if (!animated) settle()
    Component.onCompleted: settle()

    // Jumps to the current state without animation.
    function settle() {
        shown = progress
        green = checked ? 1 : 0
        speed = 0
    }

    // The work begins: the picture loses its colours at once.
    function begin() {
        if (animated)
            shown = 0
    }

    Timer {
        id: clock
        property double last: 0
        interval: 16
        repeat: true
        running: backdrop.animated && backdrop.visible
                 && (backdrop.moving || backdrop.speed > 0.004 || backdrop.shown !== backdrop.progress
                     || (backdrop.shown < 0.999 && Math.abs((backdrop.checked ? 1 : 0) - backdrop.green) > 0.004))
        onRunningChanged: last = 0
        onTriggered: {
            const now = Date.now()
            const dt = last ? Math.min(0.05, (now - last) / 1000) : interval / 1000
            last = now
            const distance = backdrop.progress - backdrop.shown
            backdrop.speed += ((backdrop.moving ? 1 : 0) - backdrop.speed) * Math.min(1, dt * 2.2)
            backdrop.phase += dt * backdrop.speed
            backdrop.shown = Math.abs(distance) < 0.0004 ? backdrop.progress
                                                          : backdrop.shown + distance * Math.min(1, dt * (backdrop.finished ? 1.7 : 3.2))
            backdrop.green += ((backdrop.checked ? 1 : 0) - backdrop.green) * Math.min(1, dt * 2)
        }
    }

    Image {
        id: image
        anchors.fill: parent
        source: "qrc:/backdrop/" + (look.dark ? "dark" : "light") + ".jpg"
        fillMode: Image.PreserveAspectCrop
    }

    ShaderEffectSource {
        id: texture
        visible: false
        sourceItem: backdrop.canWave ? image : null
        hideSource: true
    }

    ShaderEffect {
        anchors.fill: parent
        visible: backdrop.canWave
        property variant source: texture
        property real shown: backdrop.shown
        property real phase: backdrop.phase
        property real shine: look.dark ? 0.3 : 1
        property real corner: backdrop.corner
        property size size: Qt.size(width, height)
        property color edgeColor: look.mix(look.waveCheck, backdrop.green, look.waveWork)
        property color greyTint: look.waveVeil
        fragmentShader: "qrc:/shaders/wave.frag.qsb"
    }

    // Straight edge for the software renderer: the rest of the picture is veiled.
    Rectangle {
        visible: !backdrop.canWave && backdrop.shown < 0.9995
        anchors.right: parent.right
        width: parent.width * (1 - backdrop.shown)
        height: parent.height
        color: Qt.alpha(look.background, 0.6)
        Rectangle {
            width: 2.5
            height: parent.height
            color: look.mix(look.waveCheck, backdrop.green, look.waveWork)
        }
    }
}
