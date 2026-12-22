/*
 * Fedora Media Writer
 * Copyright (C) 2021-2022 Evžen Gasta <evzen.ml@seznam.cz>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts

// One window for everything: the dock at the bottom asks for the release and the drive, confirms the
// erasing and then shows the progress, while the picture behind it gains its colours.
QQC2.ApplicationWindow {
    id: mainWindow
    visible: true
    color: palette.window
    title: qsTr("Media Writer")

    // Small screens and large scales leave less room than the design has.
    width: Math.min(Math.max(900, units.gridUnit * 46), Screen.desktopAvailableWidth - 40)
    height: Math.min(Math.max(560, units.gridUnit * 29), Screen.desktopAvailableHeight - 60)
    minimumWidth: Math.min(760, width)
    minimumHeight: Math.min(470, height)

    // The window palette comes from roTheme: the Ro palette outside Ro-ASD (Qt Quick's Fusion
    // style does not take the application palette), the system palette as is on Ro-ASD.
    // Only the active and inactive groups: a plain `palette.role` binding sets all three
    // groups and, evaluated after `palette.disabled.*`, would erase the disabled colours.
    palette.active.window: roTheme.colors.window
    palette.inactive.window: roTheme.colors.window
    palette.active.windowText: roTheme.colors.windowText
    palette.inactive.windowText: roTheme.colors.windowText
    palette.active.base: roTheme.colors.base
    palette.inactive.base: roTheme.colors.base
    palette.active.alternateBase: roTheme.colors.alternateBase
    palette.inactive.alternateBase: roTheme.colors.alternateBase
    palette.active.text: roTheme.colors.text
    palette.inactive.text: roTheme.colors.text
    palette.active.button: roTheme.colors.button
    palette.inactive.button: roTheme.colors.button
    palette.active.buttonText: roTheme.colors.buttonText
    palette.inactive.buttonText: roTheme.colors.buttonText
    palette.active.brightText: roTheme.colors.brightText
    palette.inactive.brightText: roTheme.colors.brightText
    palette.active.placeholderText: roTheme.colors.placeholderText
    palette.inactive.placeholderText: roTheme.colors.placeholderText
    palette.active.toolTipBase: roTheme.colors.toolTipBase
    palette.inactive.toolTipBase: roTheme.colors.toolTipBase
    palette.active.toolTipText: roTheme.colors.toolTipText
    palette.inactive.toolTipText: roTheme.colors.toolTipText
    palette.active.highlight: roTheme.colors.highlight
    palette.inactive.highlight: roTheme.colors.highlight
    palette.active.highlightedText: roTheme.colors.highlightedText
    palette.inactive.highlightedText: roTheme.colors.highlightedText
    palette.active.accent: roTheme.colors.accent
    palette.inactive.accent: roTheme.colors.accent
    palette.active.link: roTheme.colors.link
    palette.inactive.link: roTheme.colors.link
    palette.active.linkVisited: roTheme.colors.linkVisited
    palette.inactive.linkVisited: roTheme.colors.linkVisited
    palette.active.light: roTheme.colors.light
    palette.inactive.light: roTheme.colors.light
    palette.active.midlight: roTheme.colors.midlight
    palette.inactive.midlight: roTheme.colors.midlight
    palette.active.mid: roTheme.colors.mid
    palette.inactive.mid: roTheme.colors.mid
    palette.active.dark: roTheme.colors.dark
    palette.inactive.dark: roTheme.colors.dark
    palette.active.shadow: roTheme.colors.shadow
    palette.inactive.shadow: roTheme.colors.shadow
    palette.disabled.window: roTheme.colors.window
    palette.disabled.base: roTheme.colors.base
    palette.disabled.button: roTheme.colors.button
    palette.disabled.windowText: roTheme.disabledColors.windowText
    palette.disabled.text: roTheme.disabledColors.text
    palette.disabled.buttonText: roTheme.disabledColors.buttonText
    palette.disabled.placeholderText: roTheme.disabledColors.placeholderText
    palette.disabled.highlight: roTheme.disabledColors.highlight

    // ---- What to write -------------------------------------------------------------------------

    // The team test image is offered next to the releases only with --team-test.
    property string choiceKey
    readonly property string localPath: releases.localFile ? String(releases.localFile.iso) : ""
    readonly property var choices: {
        const list = []
        const add = (group, kind, row) => {
            for (let i = 0; group && i < group.versions.length; ++i) {
                const version = group.versions[i]
                list.push({
                    key: kind + i,
                    kind: kind,
                    row: row,
                    index: i,
                    title: version.title,
                    text: [version.title, kind === "official" ? "" : version.channelName, version.variant ? formatSize(version.variant.size) : ""].filter(Boolean).join(" · ")
                })
            }
        }
        if (!releases.beingUpdated)
            add(releases.official, "official", 0)
        if (releases.teamTesting)
            add(releases.testing, "testing", 2)
        const file = localPath.split("/").pop()
        list.push({ key: "local", kind: "local", title: file, text: file || qsTr("Choose a file from your computer…") })
        return list
    }
    readonly property int choiceIndex: {
        const index = choices.findIndex(choice => choice.key === choiceKey)
        return index >= 0 && (choices[index].kind !== "local" || localPath) ? index : choices[0].kind === "local" ? -1 : 0
    }
    readonly property var choice: choiceIndex >= 0 ? choices[choiceIndex] : null
    readonly property bool local: !!choice && choice.kind === "local"
    onChoiceChanged: if (!running) applyChoice()

    function applyChoice() {
        if (!choice)
            return
        if (local) {
            releases.selectedIndex = 1
        } else {
            const group = choice.kind === "testing" ? releases.testing : releases.official
            group.versionIndex = choice.index
            releases.selectedIndex = choice.row
        }
    }

    function formatSize(bytes) {
        return qsTr("%1 GB").arg((bytes / 1e9).toLocaleString(Qt.locale(), "f", 1))
    }

    function openFile() {
        if (portalFileDialog.isAvailable)
            portalFileDialog.open()
        else
            fileDialog.open()
    }

    function useFile(url) {
        releases.selectLocalFile(url)
        choiceKey = "local"
    }

    Connections {
        target: portalFileDialog
        function onFileSelected(fileName) {
            mainWindow.useFile(fileName)
        }
    }

    FileDialog {
        id: fileDialog
        nameFilters: [qsTr("Image files") + " (*.iso *.raw *.xz)", qsTr("All files (*)")]
        onAccepted: mainWindow.useFile(selectedFile)
    }

    // The list of releases comes first; the test image is fetched once it is there.
    property bool testingFetched: false
    Connections {
        target: releases
        function onBeingUpdatedChanged() {
            if (releases.teamTesting && !releases.beingUpdated && !mainWindow.testingFetched) {
                mainWindow.testingFetched = true
                Qt.callLater(releases.fetchTestImage)
            }
        }
    }

    // ---- What is going on ----------------------------------------------------------------------

    property bool asking: false
    property bool running: false
    property bool cancelling: false
    property bool withDownload: false
    property bool eraseAfter: false
    // The drive the user confirmed. It becomes null when the drive is unplugged.
    property QtObject target: null
    property bool restoring: false
    // How far the picture was coloured when the work stopped
    property real reached: 0

    readonly property var variant: releases.variant
    readonly property int status: variant ? variant.status : Units.DownloadStatus.Preparing

    readonly property string phase: {
        if (restoring && target) {
            switch (target.restoreStatus) {
            case Units.RestoreStatus.Restoring:
                return "restoring"
            case Units.RestoreStatus.Restored:
                return "restored"
            case Units.RestoreStatus.Restore_Error:
                return "restoreFailed"
            }
            return "restoreAsk"
        }
        if (running) {
            switch (status) {
            case Units.DownloadStatus.Paused:
                return "paused"
            case Units.DownloadStatus.Download_Verifying:
            case Units.DownloadStatus.Ready:
                return "verify"
            case Units.DownloadStatus.Writing:
                return "write"
            case Units.DownloadStatus.Write_Verifying:
                return "check"
            case Units.DownloadStatus.Finished:
                return "done"
            case Units.DownloadStatus.Failed_Download:
                return "downloadFailed"
            case Units.DownloadStatus.Failed:
            case Units.DownloadStatus.Failed_Verification:
            case Units.DownloadStatus.Writing_Not_Possible:
                return "failed"
            }
            return "download"
        }
        if (asking)
            return "ask"
        if (!choice)
            return releases.beingUpdated ? "loading" : releases.catalogError ? "offline" : "empty"
        return drives.length ? "choose" : "nodrive"
    }
    readonly property bool choosing: ["loading", "offline", "empty", "nodrive", "choose"].includes(phase)
    readonly property bool working: ["download", "verify", "write", "check", "restoring"].includes(phase)

    readonly property real ratio: {
        const progress = phase === "write" || phase === "check" || phase === "restoring" ? (target ? target.progress : null) : variant ? variant.progress : null
        const value = progress ? progress.ratio : 0
        return isNaN(value) ? 0 : Math.max(0, Math.min(1, value))
    }
    // Downloading, writing and checking share the way from grey to coloured.
    readonly property real progress: {
        switch (phase) {
        case "download":
        case "paused":
            return ratio * 0.4
        case "verify":
            return withDownload ? 0.4 : 0
        case "write":
            return withDownload ? 0.4 + ratio * 0.4 : ratio * 0.7
        case "check":
            return withDownload ? 0.8 + ratio * 0.2 : 0.7 + ratio * 0.3
        case "restoring":
            return ratio
        case "failed":
        case "downloadFailed":
            return reached
        }
        return 1
    }
    onProgressChanged: if (working) reached = progress

    function ask() {
        applyChoice()
        target = drives.selected
        asking = !!target
    }

    function start() {
        if (!target || target !== drives.selected) {
            asking = false
            return
        }
        applyChoice()
        const drive = target
        const image = releases.variant
        withDownload = !local && !downloadManager.isDownloaded(image.url)
        reached = 0
        asking = false
        cancelling = false
        running = true
        if (!local)
            image.download()
        drive.setImage(image)
        drive.write(image)
    }

    // Back to the choice; a drive that was written to can be restored from the menu.
    function leave() {
        const image = releases.variant
        if (target && ["write", "check", "failed", "done", "restoreFailed"].includes(phase))
            target.setRestoreStatus(Units.RestoreStatus.Contains_Live)
        running = false
        cancelling = false
        restoring = false
        if (image)
            image.resetStatus()
        downloadManager.cancel()
    }

    function cancel() {
        const drive = target
        if (drive) {
            const before = drive.restoreStatus
            const touched = phase === "write" || phase === "check"
            drive.cancel()
            drive.setRestoreStatus(touched ? Units.RestoreStatus.Contains_Live : before)
        }
        leave()
    }

    function askRestore(drive) {
        target = drive
        restoring = true
    }

    Connections {
        target: mainWindow.variant
        function onStatusChanged() {
            if (mainWindow.status === Units.DownloadStatus.Finished && mainWindow.running) {
                mainWindow.cancelling = false
                if (mainWindow.eraseAfter && !mainWindow.local)
                    mainWindow.variant.erase()
            }
            // Ready lasts only a moment, then the drive starts writing. When the drive was unplugged
            // during the download nobody does, and the choice of a drive is open again.
            Qt.callLater(mainWindow.checkReady)
        }
    }
    function checkReady() {
        if (running && status === Units.DownloadStatus.Ready && !target)
            running = false
    }

    Connections {
        target: drives
        function onSelectedChanged() {
            if (mainWindow.asking && drives.selected !== mainWindow.target)
                mainWindow.asking = false
        }
        function onDrivesChanged() {
            Qt.callLater(() => {
                if (mainWindow.restoring && !mainWindow.target)
                    mainWindow.restoring = false
            })
        }
    }

    // Closing the window would leave a half-written drive behind: ask first.
    onClosing: close => {
        if (phase === "write" || phase === "check") {
            close.accepted = false
            cancelling = true
        }
    }

    TimeLeft {
        id: timeLeft
        ratio: mainWindow.ratio
        stage: mainWindow.phase
        running: mainWindow.working && mainWindow.phase !== "verify"
    }

    // ---- What it says --------------------------------------------------------------------------

    readonly property string releaseTitle: choice ? choice.title : ""
    readonly property string driveName: target ? target.name : ""
    readonly property string error: variant ? String(variant.errorString).split("\n")[0] : ""

    readonly property var heading: {
        if (fileDrop.containsDrag)
            return [qsTr("Drop the file here."), qsTr("It will be written instead of a Ro-ASD release.")]
        switch (phase) {
        case "nodrive":
            return [qsTr("Plug in a USB drive."), qsTr("It needs at least 4 GB, and nothing on it that you want to keep.")]
        case "offline":
            return [qsTr("The list of releases is missing."), releases.catalogError]
        case "empty":
            return [qsTr("Nothing to download yet."), qsTr("No Ro-ASD release has been published yet. Try again later.")]
        case "ask":
        case "restoreAsk":
            return [qsTr("The drive will be erased."), target && target.size > 160e9 ? qsTr("This drive is unusually large. Make sure that it is not your external hard disk.") : qsTr("Make sure that you have copies of the files on it.")]
        case "download":
            return [qsTr("%1 is on its way.").arg(releaseTitle), qsTr("You can go on using your computer in the meantime.")]
        case "verify":
            return [qsTr("%1 is on its way.").arg(releaseTitle), qsTr("The signature of the download is being checked.")]
        case "paused":
            return [qsTr("Waiting where you left off."), qsTr("The downloaded part is kept.")]
        case "write":
        case "check":
            return [qsTr("%1 is on its way.").arg(releaseTitle), qsTr("Leave the drive plugged in until this is finished.")]
        case "done":
            return [qsTr("Your drive is ready."), local ? qsTr("The file was written and checked from start to end.") : qsTr("Now go to the computer you want to install on.")]
        case "failed":
            return [qsTr("Writing did not finish."), error || qsTr("Try again with another drive.")]
        case "downloadFailed":
            return [qsTr("The download did not finish."), error]
        case "restoring":
            return [qsTr("The drive is being restored."), qsTr("Leave the drive plugged in until this is finished.")]
        case "restored":
            return [qsTr("The drive is back to normal."), qsTr("You can use it for your files again.")]
        case "restoreFailed":
            return [qsTr("Restoring did not work."), qsTr("Try restoring the drive with the tools of your system.")]
        }
        return [qsTr("Installing begins with a USB drive."), qsTr("Prepare it here, then try Ro-ASD on any computer and install it when you like it.")]
    }

    readonly property var message: {
        if (cancelling)
            return [qsTr("Stop now?"), qsTr("The drive cannot be used until you restore it or write to it again.")]
        switch (phase) {
        case "ask":
            return [driveName, qsTr("Everything on it will be deleted. This cannot be undone.")]
        case "restoreAsk":
            return [driveName, qsTr("Ro-ASD and all other data on it will be deleted, and the full capacity becomes available again.")]
        case "download":
            return variant && variant.reconnecting ? [qsTr("Reconnecting"), qsTr("The connection was lost. The download goes on by itself.")] : [qsTr("Downloading"), timeLeft.text]
        case "paused":
            return [qsTr("Download paused"), releaseTitle]
        case "verify":
            return [qsTr("Checking the download"), releaseTitle]
        case "write":
            return [qsTr("Writing to the drive"), timeLeft.text]
        case "check":
            return [qsTr("Checking the written data"), timeLeft.text]
        case "restoring":
            return [qsTr("Restoring"), driveName]
        case "done":
            return [releaseTitle, driveName]
        case "failed":
            return [driveName || qsTr("The drive was unplugged."), releaseTitle]
        case "downloadFailed":
            return [releaseTitle, qsTr("The downloaded part is kept.")]
        }
        return [driveName, ""]
    }

    // [text, kind, action]; kinds: plain, normal, solid, danger. Changes only with the phase, so that
    // the buttons keep their focus while the numbers next to them change.
    readonly property var actions: {
        if (cancelling)
            return [[qsTr("Stop"), "plain", cancel], [qsTr("Continue"), "solid", () => { cancelling = false }]]
        switch (phase) {
        case "ask":
            return [[qsTr("Cancel"), "normal", () => { asking = false }], [qsTr("Erase and write"), "danger", start]]
        case "restoreAsk":
            return [[qsTr("Cancel"), "normal", () => { restoring = false }], [qsTr("Erase and restore"), "danger", () => target.restore()]]
        case "download":
            return [[qsTr("Cancel"), "plain", cancel], [qsTr("Pause"), "normal", () => variant.pause()]]
        case "paused":
            return [[qsTr("Cancel"), "plain", cancel], [qsTr("Resume"), "solid", () => variant.resume()]]
        case "verify":
            return [[qsTr("Cancel"), "plain", cancel]]
        case "write":
        case "check":
            return [[qsTr("Cancel"), "plain", () => { cancelling = true }]]
        case "done":
            return [[qsTr("Write another drive"), "normal", leave], [qsTr("Finish"), "solid", leave]]
        case "failed":
            return [[qsTr("Back"), "plain", leave], [qsTr("Try again"), "solid", () => { leave(); ask() }]]
        case "downloadFailed":
            return [[qsTr("Back"), "plain", leave], [qsTr("Try again"), "solid", () => { target && target === drives.selected ? start() : leave() }]]
        case "restored":
            return [[qsTr("Finish"), "solid", leave]]
        case "restoreFailed":
            return [[qsTr("Back"), "plain", leave], [qsTr("Try again"), "solid", () => { const drive = target; leave(); askRestore(drive) }]]
        }
        return []
    }

    // ---- The window ----------------------------------------------------------------------------

    WaveBackdrop {
        anchors.fill: parent
        dark: roTheme.dark
        animated: roTheme.animated
        progress: mainWindow.progress
        moving: mainWindow.working && !mainWindow.cancelling
        edgeColor: ["check", "done", "restoring"].includes(mainWindow.phase) ? roTheme.positive : palette.highlight
        baseColor: palette.window
    }

    // An image file can be dropped anywhere from the file manager (local files only, the same types
    // as in the file dialog).
    DropArea {
        id: fileDrop
        anchors.fill: parent
        enabled: mainWindow.choosing

        function imageUrl(drop) {
            if (!drop.hasUrls || drop.urls.length !== 1)
                return ""
            const url = drop.urls[0].toString()
            return /^file:\/\/.+\.(iso|raw|xz)$/i.test(url) ? url : ""
        }
        onEntered: drag => { drag.accepted = imageUrl(drag) !== "" }
        onDropped: drop => {
            const url = imageUrl(drop)
            if (url !== "") {
                mainWindow.useFile(url)
                drop.acceptProposedAction()
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.leftMargin: 12
            Layout.fillWidth: true
            spacing: 24

            ColumnLayout {
                objectName: "heading"
                Layout.fillWidth: true
                Layout.maximumWidth: Infinity
                Layout.minimumWidth: 0
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 6
                spacing: 8

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: units.basePointSize * (mainWindow.height < 540 ? 60 : 44)
                    text: mainWindow.heading[0]
                    font.pointSize: units.basePointSize * (mainWindow.height < 540 ? 2.3 : 2.9)
                    font.bold: true
                    font.letterSpacing: -0.6
                    lineHeight: 0.95
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    Accessible.role: Accessible.Heading
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: units.basePointSize * 50
                    text: mainWindow.heading[1]
                    font.pointSize: units.basePointSize * 1.15
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }
            }

            QQC2.Button {
                id: moreButton
                objectName: "moreButton"
                Layout.alignment: Qt.AlignTop
                flat: true
                text: qsTr("More")
                onClicked: moreMenu.popup(moreButton, moreButton.width - moreMenu.width, moreButton.height)
            }
        }

        Item {
            Layout.fillHeight: true
        }

        Steps {
            objectName: "steps"
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.bottomMargin: 6
            written: mainWindow.phase === "done"
            // They tell how to install Ro-ASD: not of interest while a drive is restored.
            opacity: mainWindow.restoring ? 0 : 1
        }

        Rectangle {
            id: dock
            objectName: "dock"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(96, choiceRow.implicitHeight + 32, messageRow.implicitHeight + 32)
            radius: 12
            color: palette.base

            RowLayout {
                id: choiceRow
                anchors.fill: parent
                anchors.margins: 16
                visible: mainWindow.choosing
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.minimumWidth: 0
                    spacing: 5
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("Release")
                        color: palette.placeholderText
                        elide: Text.ElideRight
                    }
                    QQC2.ComboBox {
                        id: sourceBox
                        objectName: "sourceBox"
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.preferredHeight: 40
                        model: mainWindow.choices
                        textRole: "text"
                        currentIndex: mainWindow.choiceIndex
                        displayText: currentIndex >= 0 ? currentText : releases.beingUpdated ? qsTr("Loading…") : qsTr("Choose a file…")
                        Accessible.name: qsTr("Release")
                        onActivated: index => {
                            const picked = mainWindow.choices[index]
                            if (picked.kind === "local")
                                mainWindow.openFile()
                            else
                                mainWindow.choiceKey = picked.key
                            currentIndex = Qt.binding(() => mainWindow.choiceIndex)
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.minimumWidth: 0
                    spacing: 5
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("USB drive")
                        color: palette.placeholderText
                        elide: Text.ElideRight
                    }
                    QQC2.ComboBox {
                        id: driveBox
                        objectName: "driveBox"
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.preferredHeight: 40
                        model: drives
                        textRole: "display"
                        enabled: count > 0
                        currentIndex: drives.selectedIndex
                        displayText: count === 0 ? qsTr("Waiting for a drive") : currentIndex === -1 ? qsTr("Select a drive") : currentText
                        Accessible.name: qsTr("USB drive")
                        onActivated: index => {
                            drives.selectedIndex = index
                            currentIndex = Qt.binding(() => drives.selectedIndex)
                        }
                    }
                }

                SolidButton {
                    objectName: "startButton"
                    Layout.alignment: Qt.AlignBottom
                    Layout.preferredHeight: 40
                    readonly property bool retry: mainWindow.phase === "offline" || mainWindow.phase === "empty"
                    text: retry ? qsTr("Try again") : mainWindow.local || (mainWindow.variant && downloadManager.isDownloaded(mainWindow.variant.url)) ? qsTr("Write") : qsTr("Download and write")
                    enabled: retry || (!!mainWindow.choice && !!drives.selected)
                    focus: true
                    onClicked: retry ? releases.fetchReleases() : mainWindow.ask()
                }
            }

            RowLayout {
                id: messageRow
                anchors.fill: parent
                anchors.margins: 16
                anchors.leftMargin: 24
                visible: !mainWindow.choosing
                spacing: 8

                QQC2.Label {
                    objectName: "percent"
                    visible: (mainWindow.working || mainWindow.phase === "paused") && !mainWindow.cancelling
                    Layout.preferredWidth: percentSize.width + 20
                    text: qsTr("%1%").arg(Math.floor(mainWindow.progress * 100))
                    font.pointSize: units.basePointSize * 2.7
                    font.weight: Font.Light
                    TextMetrics {
                        id: percentSize
                        font.pointSize: units.basePointSize * 2.7
                        font.weight: Font.Light
                        text: "%100"
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    spacing: 2
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: mainWindow.message[0]
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        visible: text !== ""
                        text: mainWindow.message[1]
                        color: palette.placeholderText
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                }
                Repeater {
                    model: mainWindow.actions
                    Loader {
                        required property var modelData
                        objectName: "action"
                        Layout.preferredHeight: 40
                        Layout.preferredWidth: item ? item.implicitWidth + (modelData[1] === "normal" ? 20 : 0) : 0
                        sourceComponent: modelData[1] === "solid" || modelData[1] === "danger" ? solidAction : systemAction
                    }
                }
            }
        }
    }

    Component {
        id: solidAction
        SolidButton {
            text: parent.modelData[0]
            dangerous: parent.modelData[1] === "danger"
            onClicked: parent.modelData[2]()
        }
    }
    Component {
        id: systemAction
        QQC2.Button {
            text: parent.modelData[0]
            flat: parent.modelData[1] === "plain"
            onClicked: parent.modelData[2]()
        }
    }

    QQC2.Menu {
        id: moreMenu
        objectName: "moreMenu"
        QQC2.MenuItem {
            text: qsTr("Choose a file from your computer…")
            enabled: mainWindow.choosing
            onTriggered: mainWindow.openFile()
        }
        QQC2.MenuItem {
            text: qsTr("Delete download after writing")
            checkable: true
            checked: mainWindow.eraseAfter
            onToggled: mainWindow.eraseAfter = checked
        }
        Instantiator {
            model: drives.restoreableDrives
            delegate: QQC2.MenuItem {
                required property var modelData
                text: qsTr("Restore %1…").arg(modelData.name)
                enabled: mainWindow.choosing
                onTriggered: mainWindow.askRestore(modelData)
            }
            onObjectAdded: (index, object) => moreMenu.insertItem(2 + index, object)
            onObjectRemoved: (index, object) => moreMenu.removeItem(object)
        }
        QQC2.MenuSeparator {}
        QQC2.MenuItem {
            text: qsTr("About")
            onTriggered: aboutDialog.open()
        }
    }

    Units {
        id: units
    }

    AboutDialog {
        id: aboutDialog
        objectName: "aboutDialog"
    }
}
