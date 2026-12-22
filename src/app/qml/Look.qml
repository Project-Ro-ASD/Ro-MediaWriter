// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

// Colours, fonts and sizes of the application. It draws all of its controls itself and looks the
// same on every system; only light or dark follows the desktop.
QtObject {
    required property bool dark

    readonly property color background: dark ? "#1E1F21" : "#F3F3F5"
    readonly property color field: dark ? "#37393C" : "#E7E8EB"
    readonly property color surface: dark ? "#2B2D2F" : "#FFFFFF"
    readonly property color text: dark ? "#EDEEF0" : "#2B2D2F"
    readonly property color text2: dark ? "#B4B5B9" : "#5D5F65"
    readonly property color disabled: dark ? "#707276" : "#9E9FA4"
    readonly property color accent: dark ? "#7DA2E8" : "#3059A6"
    readonly property color accentHover: dark ? "#A7C1F1" : "#2B4B88"
    readonly property color accentInk: dark ? "#0F1A33" : "#FFFFFF"
    readonly property color negative: dark ? "#FF8A80" : "#B3261E"
    readonly property color negativeInk: dark ? "#2B0B08" : "#FFFFFF"
    readonly property color positive: dark ? "#6CCB8A" : "#1E7643"
    // on the picture
    readonly property color imageInk: dark ? "#EDEEF0" : "#2B2D2F"
    readonly property color imageInk2: dark ? "#D3D5DA" : "#3A3D42"
    // the waving edge
    readonly property color waveWork: dark ? "#7DA2E8" : "#4870BE"
    readonly property color waveCheck: dark ? "#6CCB8A" : "#2E8C56"
    readonly property color waveVeil: dark ? Qt.rgba(24 / 255, 25 / 255, 27 / 255, 0.42) : Qt.rgba(243 / 255, 243 / 255, 245 / 255, 0.34)

    readonly property string family: pick("Noto Sans")
    readonly property string titleFamily: pick("Inter")

    // Sizes are pixels; they grow for people who set a clearly larger font in their system.
    readonly property real fontScale: Application.font.pointSize * 96 / 72 / 14
    readonly property real scale: fontScale > 1.15 ? fontScale : 1
    function px(size) {
        return Math.round(size * scale)
    }

    function pick(name) {
        return Qt.fontFamilies().includes(name) ? name : Application.font.family
    }
    // `amount` of `color` mixed into `base`
    function mix(color, amount, base) {
        return Qt.tint(base, Qt.alpha(color, amount))
    }
}
