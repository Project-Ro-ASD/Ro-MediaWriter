// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Shapes

Shape {
    width: 14
    height: 14
    preferredRendererType: Shape.CurveRenderer
    ShapePath {
        strokeColor: look.positive
        strokeWidth: 2.6 * 14 / 16
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
        scale: Qt.size(14 / 16, 14 / 16)
        PathSvg { path: "M2.5 8.5l3.8 3.8 7.2-8.3" }
    }
}
