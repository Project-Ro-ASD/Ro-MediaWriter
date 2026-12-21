/*
 * Fedora Media Writer
 * Copyright (C) 2024 Jan Grulich <jgrulich@redhat.com>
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
import QtQuick.Layouts

// The start page: one list of the Ro-ASD releases from the signed catalog. Writing a local
// image file and restoring a USB drive are secondary actions below it.
Page {
    id: mainPage

    text: qsTr("Choose a Ro-ASD release")
    imageSource: "qrc:/brandLogo"
    imageMaximumHeight: units.gridUnit * 3
    layoutSpacing: units.gridUnit / 2

    // The team test image replaces the list only when the app was started with --team-test.
    property bool showTesting: false
    readonly property var group: showTesting ? releases.testing : releases.official
    readonly property int groupRow: showTesting ? 2 : 0
    readonly property bool hasReleases: !!group && group.versions.length > 0

    function formatSize(bytes) {
        if (bytes >= 1024 * 1024 * 1024)
            return qsTr("%1 GB").arg((bytes / (1024 * 1024 * 1024)).toLocaleString(Qt.locale(), "f", 1))
        return qsTr("%1 MB").arg((bytes / (1024 * 1024)).toLocaleString(Qt.locale(), "f", 0))
    }

    function chooseRelease(index) {
        group.versionIndex = index
        releases.selectedIndex = groupRow
    }

    Component.onCompleted: releases.selectedIndex = groupRow

    QQC2.Frame {
        Layout.fillWidth: true
        Layout.fillHeight: true
        padding: 1

        ListView {
            id: releaseList
            anchors.fill: parent
            clip: true
            visible: mainPage.hasReleases && !releases.beingUpdated
            model: mainPage.group ? mainPage.group.versions : null
            currentIndex: mainPage.group ? mainPage.group.versionIndex : -1
            keyNavigationEnabled: true
            activeFocusOnTab: true
            QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

            delegate: QQC2.ItemDelegate {
                required property var modelData
                required property int index

                width: ListView.view.width
                highlighted: ListView.isCurrentItem
                onClicked: mainPage.chooseRelease(index)
                onDoubleClicked: {
                    mainPage.chooseRelease(index)
                    mainPage.nextButtonClicked()
                }

                contentItem: ColumnLayout {
                    spacing: 0
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: modelData.title
                        font.bold: true
                        elide: Text.ElideRight
                        color: highlighted ? palette.highlightedText : palette.windowText
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: [modelData.channelName, modelData.dateText, modelData.variant ? mainPage.formatSize(modelData.variant.size) : ""].filter(Boolean).join(" · ")
                        elide: Text.ElideRight
                        color: highlighted ? palette.highlightedText : palette.placeholderText
                    }
                }
            }
        }

        // Loading, empty and error states share the place of the list.
        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width - units.gridUnit * 2
            visible: !releaseList.visible
            spacing: units.gridUnit / 2

            QQC2.BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                running: releases.beingUpdated
                visible: running
            }

            QQC2.Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: {
                    if (releases.beingUpdated)
                        return qsTr("Loading Ro-ASD releases…")
                    if (releases.catalogError)
                        return releases.catalogError
                    if (mainPage.showTesting)
                        return qsTr("There is no team test image at the moment.")
                    return qsTr("No Ro-ASD release has been published yet. Try again later.")
                }
            }

            QQC2.Button {
                Layout.alignment: Qt.AlignHCenter
                visible: !releases.beingUpdated
                text: qsTr("Try again")
                onClicked: mainPage.showTesting ? releases.fetchTestImage() : releases.fetchReleases()
            }
        }
    }

    QQC2.CheckBox {
        visible: releases.teamTesting
        text: qsTr("Show the current team test image")
        checked: mainPage.showTesting
        enabled: !releases.beingUpdated
        onToggled: {
            mainPage.showTesting = checked
            releases.selectedIndex = mainPage.groupRow
            if (checked)
                releases.fetchTestImage()
            else
                releases.fetchReleases()
        }
    }

    RowLayout {
        Layout.fillWidth: true

        QQC2.Button {
            flat: true
            icon.name: "document-open"
            text: qsTr("Write an image file…")
            onClicked: {
                selectedOption = Units.MainSelect.Write
                releases.selectLocalFile("")
                selectedPage = Units.Page.DrivePage
            }
        }

        Item {
            Layout.fillWidth: true
        }

        QQC2.Button {
            flat: true
            icon.name: "edit-undo"
            visible: drives.restoreableDrives.length > 0
            // Drive names can be longer than the window: the next page shows the name.
            text: qsTr("Restore a USB drive")
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: 500
            QQC2.ToolTip.text: drives.restoreableDrives.map(drive => drive.name).join("\n")
            onClicked: {
                selectedOption = Units.MainSelect.Restore
                selectedPage = Units.Page.RestorePage
            }
        }
    }

    previousButtonText: qsTr("About")
    onPreviousButtonClicked: aboutDialog.open()

    nextButtonEnabled: hasReleases && !releases.beingUpdated && !!releases.variant
    onNextButtonClicked: {
        selectedOption = Units.MainSelect.Download
        releases.selectedIndex = groupRow
        selectedPage = Units.Page.DrivePage
    }
}
