// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

// The picture behind the window: the Ro Kumul wallpaper. While an image is downloaded and written
// it gains its colours from left to right behind a waving edge (shaders/wave.frag). A fully coloured
// picture is a plain image: nothing is animated then.
Item {
    id: backdrop

    // 0-1, how much of the picture is coloured
    property real progress: 1
    // The edge waves only while work is going on; it comes to rest when this turns false.
    property bool moving: false
    property bool dark: false
    property bool animated: true
    property color edgeColor: "#3059A6"
    // the window colour, laid over the part that is still grey
    property color baseColor: "#F3F3F5"

    property url picture: "qrc:/backdrop/" + (dark ? "dark" : "light") + ".jpg"
    readonly property bool partial: shown < 0.9995
    // The software renderer has no shaders: it gets a straight edge.
    readonly property bool canWave: GraphicsInfo.api !== GraphicsInfo.Software

    property real shown: 1
    property real phase: 0
    property real speed: 0

    Behavior on edgeColor {
        enabled: backdrop.animated
        ColorAnimation { duration: 900 }
    }

    onProgressChanged: if (!animated) settle()
    onAnimatedChanged: if (!animated) settle()
    Component.onCompleted: settle()

    // Jumps to the current progress without animation.
    function settle() {
        shown = progress
        speed = 0
    }

    // A slow wave needs no more than 30 steps per second; an animation driven by the screen would
    // redraw the window at its full rate.
    Timer {
        interval: 33
        repeat: true
        running: backdrop.animated && backdrop.visible
                 && (backdrop.moving || backdrop.speed > 0.004 || Math.abs(backdrop.progress - backdrop.shown) > 0.0005)
        onTriggered: {
            const dt = interval / 1000
            const distance = backdrop.progress - backdrop.shown
            backdrop.speed += ((backdrop.moving ? 1 : 0) - backdrop.speed) * Math.min(1, dt * 2.2)
            backdrop.phase += dt * backdrop.speed
            backdrop.shown = Math.abs(distance) < 0.0006 ? backdrop.progress
                                                          : backdrop.shown + distance * Math.min(1, dt * (backdrop.progress === 1 ? 1.7 : 3.2))
        }
    }

    Image {
        id: image
        anchors.fill: parent
        source: backdrop.picture
        fillMode: Image.PreserveAspectCrop
    }

    ShaderEffectSource {
        id: texture
        visible: false
        sourceItem: backdrop.partial && backdrop.canWave ? image : null
        hideSource: true
    }

    ShaderEffect {
        anchors.fill: parent
        visible: backdrop.partial && backdrop.canWave
        blending: false
        property variant source: texture
        property real shown: backdrop.shown
        property real phase: backdrop.phase
        property real shine: backdrop.dark ? 0.09 : 0.3
        property size size: Qt.size(width, height)
        property color edgeColor: backdrop.edgeColor
        property color greyTint: Qt.alpha(backdrop.baseColor, backdrop.dark ? 0.42 : 0.34)
        fragmentShader: "qrc:/shaders/wave.frag.qsb"
    }

    // Straight edge for the software renderer: the rest of the picture is veiled.
    Rectangle {
        visible: backdrop.partial && !backdrop.canWave
        anchors.right: parent.right
        width: parent.width * (1 - backdrop.shown)
        height: parent.height
        color: Qt.alpha(backdrop.baseColor, 0.6)
        Rectangle {
            width: 2
            height: parent.height
            color: backdrop.edgeColor
        }
    }
}
