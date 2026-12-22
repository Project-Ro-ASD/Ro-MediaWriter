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
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Templates as T

// One window for everything: the dock at the bottom asks for the release and the drive, confirms the
// erasing and then shows the progress, while the picture behind it gains its colours. The window has
// no system frame; its title bar is part of the picture.
T.ApplicationWindow {
    id: mainWindow
    visible: true
    flags: Qt.Window | Qt.FramelessWindowHint
    color: backdrop.canWave ? "transparent" : look.background
    title: qsTr("Media Writer")
    font.family: look.family

    readonly property bool filling: visibility === Window.Maximized || visibility === Window.FullScreen
    readonly property real corner: filling || !backdrop.canWave ? 0 : 12

    // Small screens and large fonts leave less room than the design has.
    width: Math.min(look.px(900), Screen.desktopAvailableWidth - 40)
    height: Math.min(look.px(580), Screen.desktopAvailableHeight - 40)
    minimumWidth: Math.min(760, width)
    minimumHeight: Math.min(470, height)

    Look {
        id: look
        dark: appearance.dark
    }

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
    // An image of something else than Ro-ASD
    readonly property bool other: local && !releases.localFileIsRoAsd
    onChoiceChanged: if (!running) applyChoice()

    function applyChoice() {
        if (!choice)
            return
        // not `local`: this runs while the bindings follow the new choice
        if (choice.kind === "local") {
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
    // The drive the user confirmed. It becomes null when the drive is unplugged.
    property QtObject target: null
    property bool restoring: false
    // Windows may keep unknown programs from writing to drives, and the user goes on without allowing it.
    property bool withoutPermission: false
    readonly property bool permissionMissing: writePermission.missing && !withoutPermission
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
            return permissionMissing ? "permission" : "restoreAsk"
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
            return permissionMissing ? "permission" : "ask"
        if (local && !releases.localFileStartsFromUsb)
            return "unusable"
        if (!choice)
            return releases.beingUpdated ? "loading" : releases.catalogError ? "offline" : "empty"
        return drives.length ? "choose" : "nodrive"
    }
    readonly property bool choosing: ["loading", "offline", "empty", "unusable", "nodrive", "choose"].includes(phase)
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
        if (phase !== "choose" && phase !== "failed")
            return
        applyChoice()
        checkPermission()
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
        backdrop.begin()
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

    function checkPermission() {
        withoutPermission = false
        writePermission.refresh()
    }

    function askRestore(drive) {
        checkPermission()
        target = drive
        restoring = true
    }

    Connections {
        target: mainWindow.variant
        function onStatusChanged() {
            if (mainWindow.status === Units.DownloadStatus.Finished && mainWindow.running) {
                mainWindow.cancelling = false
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

    // The names of drives end with their size: "Kingston DataTraveler 3.0 (62.0 GB)"
    function tidy(name) {
        return String(name).replace(/ \(([\d.]+) (\w+)\)$/, (all, size, unit) => " · " + Number(size).toLocaleString(Qt.locale(), "f", Number(size) % 1 ? 1 : 0) + " " + unit)
    }
    function bare(name) {
        return String(name).replace(/ \([\d.]+ \w+\)$/, "")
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
    // the drive that "Restore" in the menu means
    readonly property var restorable: drives.restoreableDrives.includes(drives.selected) ? drives.selected : drives.restoreableDrives[0] ?? null
    readonly property string error: variant ? String(variant.errorString).split("\n")[0] : ""

    readonly property var heading: {
        if (fileDrop.containsDrag)
            return [qsTr("Drop the file here."), qsTr("It will be written instead of a Ro-ASD release.")]
        switch (phase) {
        case "unusable":
            return releases.localFileIsWindows ? [qsTr("This is a Windows installation file."), qsTr("Media Writer cannot prepare a drive for Windows. Microsoft's Media Creation Tool does that for you.")]
                                               : [qsTr("This file does not start from a USB drive."), qsTr("Computers cannot start from a drive that is prepared with it. You can choose another file.")]
        case "nodrive":
            return [qsTr("Plug in a USB drive."), qsTr("It needs at least 4 GB, and nothing on it that you want to keep.")]
        case "offline":
            return [qsTr("The list of releases is missing."), releases.catalogError]
        case "empty":
            return [qsTr("Nothing to download yet."), qsTr("No Ro-ASD release has been published yet. Try again later.")]
        case "permission":
            return [qsTr("Windows needs your permission."), qsTr("Allow Media Writer once, so that it can write to the USB drive.")]
        case "ask":
        case "restoreAsk":
            return [qsTr("The drive will be erased."), target && target.size > 160e9 ? qsTr("This drive is unusually large. Make sure that it is not your external hard disk.") : qsTr("Before it starts, make sure that you have copies of the files on it.")]
        case "download":
            return [qsTr("%1 is on its way.").arg(releaseTitle), qsTr("You can go on using your computer in the meantime.")]
        case "verify":
            return [qsTr("%1 is on its way.").arg(releaseTitle), qsTr("The signature of the download is being checked.")]
        case "paused":
            return [qsTr("Waiting where you left off."), qsTr("The downloaded part is kept.")]
        case "write":
        case "check":
            return [other ? qsTr("The USB drive that installs the distribution is being prepared.") : qsTr("%1 is on its way.").arg(local ? "Ro-ASD" : releaseTitle), qsTr("Leave the drive plugged in until this is finished.")]
        case "done":
            return [qsTr("Your drive is ready."), qsTr("Now go to the computer you want to install on.")]
        case "failed":
            return [qsTr("Writing did not finish."), qsTr("The drive may be faulty. Try again with another one.")]
        case "downloadFailed":
            return [qsTr("The download did not finish."), error]
        case "restoring":
            return [qsTr("The drive is being restored."), qsTr("Leave the drive plugged in until this is finished.")]
        case "restored":
            return [qsTr("The drive is back to normal."), qsTr("You can use it for your files again.")]
        case "restoreFailed":
            return [qsTr("Restoring did not work."), qsTr("Try restoring the drive with the tools of your system.")]
        }
        return [qsTr("Installing begins with a USB drive."), other ? qsTr("The file you chose is written to it. With this drive you install the distribution on any computer.") : qsTr("Prepare it here, then try Ro-ASD on any computer and install it when you like it.")]
    }

    readonly property var message: {
        if (cancelling)
            return [qsTr("Stop now?"), qsTr("The drive cannot be used until you restore it or write to it again.")]
        switch (phase) {
        case "permission":
            return [qsTr("Add an allowed app → Browse all apps"), qsTr("Paste the address there. It is copied when you open the page.")]
        case "ask":
            return [tidy(driveName), qsTr("Everything on it will be deleted. This cannot be undone.")]
        case "restoreAsk":
            return [tidy(driveName), qsTr("Everything on it will be deleted, and the full capacity becomes available again.")]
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
            return [qsTr("Restoring"), tidy(driveName)]
        case "done":
            return [releaseTitle, qsTr("Written to %1.").arg(bare(driveName))]
        case "failed":
            return [bare(driveName) || qsTr("The drive was unplugged."), error || releaseTitle]
        case "downloadFailed":
            return [releaseTitle, qsTr("The downloaded part is kept.")]
        }
        return [driveName, ""]
    }

    // [text, kind, action]; kinds as in Btn. Changes only with the phase, so that
    // the buttons keep their focus while the numbers next to them change.
    readonly property var actions: {
        if (cancelling)
            return [[qsTr("Stop"), "text", cancel], [qsTr("Continue"), "primary", () => { cancelling = false }]]
        switch (phase) {
        case "permission":
            return [[qsTr("Skip"), "text", () => { withoutPermission = true }], [qsTr("Open the permission page"), "primary", () => writePermission.openSettings()]]
        case "ask":
            return [[qsTr("Do not erase"), "", () => { asking = false }], [qsTr("Erase and write"), "negative", start]]
        case "restoreAsk":
            return [[qsTr("Do not erase"), "", () => { restoring = false }], [qsTr("Erase and restore"), "negative", () => target.restore()]]
        case "download":
            return [[qsTr("Cancel"), "text", cancel], [qsTr("Pause"), "", () => variant.pause()]]
        case "paused":
            return [[qsTr("Cancel"), "text", cancel], [qsTr("Resume"), "primary", () => variant.resume()]]
        case "verify":
            return [[qsTr("Cancel"), "text", cancel]]
        case "write":
        case "check":
            return [[qsTr("Cancel"), "text", () => { cancelling = true }]]
        case "done":
            return [[qsTr("Write another drive"), "", leave], [qsTr("Finish"), "primary", leave]]
        case "failed":
            return [[qsTr("Back"), "text", leave], [qsTr("Try again"), "primary", () => { leave(); ask() }]]
        case "downloadFailed":
            return [[qsTr("Back"), "text", leave], [qsTr("Try again"), "primary", () => { target && target === drives.selected ? start() : leave() }]]
        case "restored":
            return [[qsTr("Finish"), "primary", leave]]
        case "restoreFailed":
            return [[qsTr("Back"), "text", leave], [qsTr("Try again"), "primary", () => { const drive = target; leave(); askRestore(drive) }]]
        }
        return []
    }

    // ---- The window ----------------------------------------------------------------------------

    WaveBackdrop {
        id: backdrop
        anchors.fill: parent
        animated: appearance.animated
        corner: mainWindow.corner
        progress: mainWindow.progress
        moving: mainWindow.working && !mainWindow.cancelling
        checked: ["check", "done", "restoring", "restored"].includes(mainWindow.phase)
        finished: mainWindow.phase === "done"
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

    // ---- Title bar

    Item {
        id: titleBar
        width: parent.width
        height: look.px(36)

        DragHandler {
            target: null
            onActiveChanged: if (active) mainWindow.startSystemMove()
        }

        Txt {
            anchors.centerIn: parent
            text: mainWindow.title
            size: 13
            font.family: look.titleFamily
            font.weight: Font.DemiBold
            color: look.imageInk
        }

        TitleButton {
            id: moreButton
            objectName: "moreButton"
            anchors.verticalCenter: parent.verticalCenter
            x: 8
            text: qsTr("More")
            onClicked: moreMenu.visible ? moreMenu.close() : moreMenu.open()

            T.Menu {
                id: moreMenu
                objectName: "moreMenu"
                y: look.px(32)
                width: Math.max(look.px(230), restoreEntry.implicitWidth + 12, fileEntry.implicitWidth + 12, aboutEntry.implicitWidth + 12)
                height: contentItem.implicitHeight + 12
                padding: 6
                closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent
                background: Panel {}
                contentItem: ListView {
                    implicitHeight: contentHeight
                    model: moreMenu.contentModel
                    currentIndex: moreMenu.currentIndex
                    interactive: false
                }

                MenuEntry {
                    id: restoreEntry
                    text: qsTr("Restore the drive…")
                    enabled: mainWindow.choosing && !!mainWindow.restorable
                    onTriggered: mainWindow.askRestore(mainWindow.restorable)
                }
                MenuEntry {
                    id: fileEntry
                    text: qsTr("Choose a file from your computer…")
                    enabled: mainWindow.choosing
                    onTriggered: mainWindow.openFile()
                }
                MenuEntry {
                    id: aboutEntry
                    text: qsTr("About")
                    onTriggered: aboutDialog.open()
                }
            }
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 7
            anchors.verticalCenter: parent.verticalCenter
            TitleButton {
                text: "–"
                symbol: true
                Accessible.name: qsTr("Minimize")
                onClicked: mainWindow.showMinimized()
            }
            TitleButton {
                text: "×"
                symbol: true
                Accessible.name: qsTr("Close")
                onClicked: mainWindow.close()
            }
        }
    }

    // ---- What it says and asks

    Column {
        id: headingColumn
        objectName: "heading"
        x: 36
        y: titleBar.height + 22
        width: parent.width - 72
        spacing: 10

        Headline {
            width: parent.width
            compact: mainWindow.height < 540 * look.scale || text.length > 64
            text: mainWindow.heading[0]
        }
        Txt {
            TextMetrics {
                id: leadDigit
                font.family: look.family
                font.pointSize: lead.font.pointSize
                text: "0"
            }
            id: lead
            width: Math.min(parent.width, leadDigit.advanceWidth * 54)
            text: mainWindow.heading[1]
            size: 16
            color: look.imageInk
            wrapMode: Text.WordWrap
            maximumLineCount: 3
        }
    }

    Steps {
        objectName: "steps"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: dock.top
        anchors.leftMargin: 36
        anchors.rightMargin: 36
        anchors.bottomMargin: 24
        written: mainWindow.phase === "done"
        other: mainWindow.other
        // They tell how to install: not of interest while a drive is restored.
        visible: !mainWindow.restoring && mainWindow.phase !== "unusable"
    }

    Rectangle {
        id: dock
        objectName: "dock"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 24
        height: Math.max(look.px(96), (mainWindow.choosing ? choiceRow : messageRow).implicitHeight + 32)
        radius: 12
        color: look.surface

        RowLayout {
            id: choiceRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 16
            visible: mainWindow.choosing
            spacing: 12

            Field {
                label: qsTr("Release")
                Select {
                    id: sourceBox
                    objectName: "sourceBox"
                    width: parent.width
                    model: mainWindow.choices
                    textRole: "text"
                    currentIndex: mainWindow.choiceIndex
                    displayText: mainWindow.choice ? mainWindow.choice.text : releases.beingUpdated ? qsTr("Loading…") : releases.catalogError ? qsTr("List not available") : qsTr("Choose a file…")
                    Accessible.name: qsTr("Release")
                    // the box goes back to its first entry when the list changes
                    onCurrentIndexChanged: Qt.callLater(follow)
                    onModelChanged: Qt.callLater(follow)
                    function follow() {
                        if (currentIndex !== mainWindow.choiceIndex)
                            currentIndex = Qt.binding(() => mainWindow.choiceIndex)
                    }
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

            Field {
                label: qsTr("USB drive")
                Select {
                    id: driveBox
                    objectName: "driveBox"
                    width: parent.width
                    model: drives
                    textRole: "display"
                    tidy: mainWindow.tidy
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

            Btn {
                objectName: "startButton"
                Layout.alignment: Qt.AlignBottom
                readonly property bool retry: mainWindow.phase === "offline" || mainWindow.phase === "empty"
                kind: "primary"
                text: retry ? qsTr("Try again") : mainWindow.local || (mainWindow.variant && downloadManager.isDownloaded(mainWindow.variant.url)) ? qsTr("Write") : qsTr("Download and write")
                enabled: retry || (mainWindow.phase === "choose" && !!drives.selected)
                focus: true
                onClicked: retry ? releases.fetchReleases() : mainWindow.ask()
            }
        }

        RowLayout {
            id: messageRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 24
            anchors.rightMargin: 16
            visible: !mainWindow.choosing
            spacing: 20

            Txt {
                objectName: "percent"
                visible: (mainWindow.working || mainWindow.phase === "paused") && !mainWindow.cancelling
                Layout.preferredWidth: look.px(104)
                text: qsTr("%1%").arg(Math.round(mainWindow.progress * 100))
                size: 40
                leading: 1
                font.weight: Font.Light
                font.letterSpacing: -0.03 * size * look.scale
                font.features: { "tnum": 1 }
                elide: Text.ElideNone
            }
            Column {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Txt {
                    width: parent.width
                    text: mainWindow.message[0]
                    font.weight: Font.DemiBold
                }
                Txt {
                    width: parent.width
                    visible: text !== ""
                    text: mainWindow.message[1]
                    color: look.text2
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                }
            }
            RowLayout {
                spacing: 8
                Repeater {
                    model: mainWindow.actions
                    Btn {
                        required property var modelData
                        text: modelData[0]
                        kind: modelData[1]
                        onClicked: modelData[2]()
                    }
                }
            }
        }
    }

    // ---- The edges change the size of the window

    Repeater {
        model: mainWindow.filling ? [] : [Qt.LeftEdge, Qt.RightEdge, Qt.TopEdge, Qt.BottomEdge, Qt.TopEdge | Qt.LeftEdge, Qt.TopEdge | Qt.RightEdge, Qt.BottomEdge | Qt.LeftEdge, Qt.BottomEdge | Qt.RightEdge]
        MouseArea {
            required property int modelData
            readonly property bool atLeft: modelData & Qt.LeftEdge
            readonly property bool atRight: modelData & Qt.RightEdge
            readonly property bool atTop: modelData & Qt.TopEdge
            readonly property bool atBottom: modelData & Qt.BottomEdge
            readonly property bool isCorner: (atLeft || atRight) && (atTop || atBottom)
            readonly property int thickness: isCorner ? 10 : 4
            width: atLeft || atRight ? thickness : mainWindow.width
            height: atTop || atBottom ? thickness : mainWindow.height
            x: atRight ? mainWindow.width - width : 0
            y: atBottom ? mainWindow.height - height : 0
            cursorShape: isCorner ? (atLeft === atTop ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor) : atLeft || atRight ? Qt.SizeHorCursor : Qt.SizeVerCursor
            onPressed: mainWindow.startSystemResize(modelData)
        }
    }

    component Field: Column {
        property alias label: caption.text
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        // equal widths whatever the texts are
        Layout.preferredWidth: 1
        spacing: 5
        Txt {
            id: caption
            width: parent.width
            size: 13
            color: look.text2
        }
    }

    component TitleButton: T.Button {
        id: titleButton
        property bool symbol: false
        implicitWidth: implicitContentWidth + leftPadding + rightPadding
        implicitHeight: look.px(28)
        leftPadding: symbol ? 5 : 10
        rightPadding: leftPadding
        hoverEnabled: true
        Accessible.name: text
        contentItem: Txt {
            text: titleButton.text
            size: 13
            font.family: look.titleFamily
            font.weight: titleButton.symbol ? Font.DemiBold : Font.Normal
            color: look.imageInk
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideNone
        }
        background: Rectangle {
            radius: 8
            color: titleButton.hovered ? Qt.alpha(look.imageInk, 0.1) : "transparent"
            FocusRing {
                visible: titleButton.visualFocus
            }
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
