// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

// Estimates the rest of the current stage from how fast its progress moved lately.
QtObject {
    id: timeLeft

    property real ratio: 0
    property bool running: false
    // Changing it starts the measurement anew: writing is not as fast as downloading.
    property string stage

    property real seconds: -1
    property real speed: 0
    property real last: 0
    property int samples: 0

    readonly property string text: {
        if (seconds < 0)
            return qsTr("Calculating the remaining time…")
        const minutes = Math.ceil(seconds / 60)
        return minutes <= 1 ? qsTr("Less than a minute left") : minutes < 120 ? qsTr("About %1 minutes left").arg(minutes) : qsTr("About %1 hours left").arg(Math.round(minutes / 60))
    }

    onStageChanged: restart()
    onRunningChanged: restart()

    function restart() {
        seconds = -1
        speed = 0
        samples = 0
        last = ratio
    }

    function sample(elapsed) {
        const step = (ratio - last) / elapsed
        last = ratio
        if (step < 0 || isNaN(step)) {
            restart()
            return
        }
        ++samples
        speed = samples === 1 ? step : speed * 0.9 + step * 0.1
        // The first seconds say little about the rest.
        if (samples >= 5 && speed > 0)
            seconds = (1 - ratio) / speed
        else if (speed <= 0)
            seconds = -1
    }

    property Timer timer: Timer {
        interval: 1000
        repeat: true
        running: timeLeft.running
        onTriggered: timeLeft.sample(1)
    }
}
