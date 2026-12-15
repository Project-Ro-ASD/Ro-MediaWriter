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
import QtQuick.Dialogs
import QtQuick.Layouts

Page {
    id: drivePage
    objectName: "drivePage"
    
    layoutSpacing: units.gridUnit
    text: qsTr("Write Options")
        
    ColumnLayout {
        id: releaseCol
        visible: selectedOption != Units.MainSelect.Write

        Heading {
            text: qsTr("Release")
        }

        QQC2.Label {
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: releases.selected && releases.selected.version
                ? [releases.selected.version.title, releases.selected.version.channelName, releases.selected.version.dateText].filter(Boolean).join(" · ")
                : ""
        }
    }

    ColumnLayout {
        id: selectFileColumn
        visible: selectedOption == Units.MainSelect.Write

        Heading {
            text: qsTr("Selected file")
        }

        // An image file can also be dropped here from the file manager (local files only,
        // the same types as the file dialog).
        DropArea {
            id: fileDrop
            Layout.fillWidth: true
            Layout.preferredHeight: fileCol.implicitHeight + units.gridUnit

            function imageUrl(drop) {
                if (!drop.hasUrls || drop.urls.length !== 1)
                    return ""
                const url = drop.urls[0].toString()
                return /^file:\/\/.+\.(iso|raw|xz)$/i.test(url) ? url : ""
            }

            onEntered: function(drag) {
                drag.accepted = imageUrl(drag) !== ""
            }
            onDropped: function(drop) {
                const url = imageUrl(drop)
                if (url !== "") {
                    releases.selectLocalFile(url)
                    drop.acceptProposedAction()
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: units.gridUnit / 3
                color: "transparent"
                border.width: fileDrop.containsDrag ? 2 : 0
                border.color: palette.highlight
            }

            RowLayout {
                id: fileCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: units.gridUnit / 2
                anchors.rightMargin: units.gridUnit / 2
                anchors.verticalCenter: parent.verticalCenter

                QQC2.Label {
                    text: {
                        if (fileDrop.containsDrag)
                            return qsTr("Drop to select this file")
                        if (releases.localFile.iso)
                            return (String)(releases.localFile.iso).split("/").slice(-1)[0]
                        return "<font color=\"" + palette.placeholderText + "\">" + qsTr("None – select a file or drop it here") + "</font>"
                    }
                    Layout.fillWidth: true
                    elide: QQC2.Label.ElideRight
                }

                QQC2.Button {
                    id: selectFileButton
                    Layout.alignment: Qt.AlignRight
                    text: qsTr("Select...")
                    onClicked: {
                        if (portalFileDialog.isAvailable)
                            portalFileDialog.open()
                        else
                            fileDialog.open()
                    }

                    Connections {
                        target: portalFileDialog
                        function onFileSelected(fileName) {
                            releases.selectLocalFile(fileName)
                        }
                    }

                    FileDialog {
                        id: fileDialog
                        nameFilters: [ qsTr("Image files") + " (*.iso *.raw *.xz)", qsTr("All files (*)")]
                        onAccepted: {
                            releases.selectLocalFile(currentFile)
                        }
                    }
                }
            }
        }
    }

    ColumnLayout {
        Heading {
            text: qsTr("USB Drive")
        }

        QQC2.ComboBox {
            id: driveCombo
            Layout.fillWidth: true
            model: drives
            enabled: count > 0
            displayText: count === 0 ? qsTr("There are no portable drives connected") : (currentIndex === -1 ? qsTr("Select a drive") : currentText)
            textRole: "display"

            Binding on currentIndex {
                when: drives
                value: drives.selectedIndex
            }
            Binding {
                target: drives
                property: "selectedIndex"
                value: driveCombo.currentIndex
            }
        }
    }

    ColumnLayout {
        visible: selectedOption != Units.MainSelect.Write

        Heading {
            text: qsTr("Download")
            level: 1
        }

        QQC2.CheckBox {
            text: qsTr("Delete download after writing")
            onCheckedChanged: mainWindow.eraseVariant = !mainWindow.eraseVariant
        }
    }
    
    nextButtonEnabled: (selectedOption != Units.MainSelect.Write || releases.localFile.iso !== "") && (!drives.length || !!drives.selected)

    nextButtonText: {
        if (selectedOption == Units.MainSelect.Write || downloadManager.isDownloaded(releases.selected.version.variant.url))
            return qsTr("Write")
        if (!drives.length)
            return qsTr("Download")
        return qsTr("Download && Write")
    }

    onPreviousButtonClicked: {
        selectedPage = Units.Page.MainPage
    }

    onNextButtonClicked: {
        if (!drives.length) {
            if (selectedOption != Units.MainSelect.Write)
                releases.variant.download()
            selectedPage = Units.Page.DownloadPage
            return;
        }

        deviceWarningDialog.open();
    }
}
