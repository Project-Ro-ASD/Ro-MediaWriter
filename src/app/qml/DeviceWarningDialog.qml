/*
 * Fedora Media Writer
 * Copyright (C) 2024 Jan Grulich <jgrulich@redhat.com>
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

ModalDialog {
    id: deviceWarningDialog

    property var targetDrive
    onAboutToShow: targetDrive = drives.selected

    width: Math.max(360, units.gridUnit * 20)
    height: Math.max(180, units.gridUnit * 10)

    contentItem: ColumnLayout {
        id: mainColumn
        spacing: units.gridUnit

        Heading {
            level: 2
            Layout.fillWidth: true
            text: qsTr("Erase confirmation")
        }

        QQC2.Label {
            Layout.fillWidth: true
            text: targetDrive ? qsTr("%1 (%2) will be erased to write %3.").arg(targetDrive.name).arg(formatSize(targetDrive.size)).arg((selectedOption === Units.MainSelect.Write ? releases.variant.iso.split("/").pop() : releases.selected.version.title)) : qsTr("The selected drive was disconnected.")
            wrapMode: QQC2.Label.Wrap
        }

        RowLayout {
            Layout.alignment: Qt.AlignBottom
            Layout.fillHeight: true

            Item {
                Layout.fillWidth: true
            }

            QQC2.Button {
                id: cancelButton
                onClicked: deviceWarningDialog.close()
                text: qsTr("Cancel")
            }

            QQC2.Button {
                id: continueButton
                enabled: !!targetDrive && targetDrive === drives.selected
                onClicked: {
                    const drive = targetDrive
                    if (selectedOption != Units.MainSelect.Write)
                        releases.variant.download()
                    deviceWarningDialog.close()
                    selectedPage = Units.Page.DownloadPage
                    if (drive) {
                        drive.setImage(releases.variant)
                        drive.write(releases.variant)
                    }
                }
                text: {
                    const variant = releases.selected && releases.selected.version ? releases.selected.version.variant : null
                    if (selectedOption === Units.MainSelect.Write || (variant && downloadManager.isDownloaded(variant.url)))
                        return qsTr("Write")
                    if (!drives.length)
                        return qsTr("Download")
                    return qsTr("Download && Write")
                }
            }
        }
    }

    function formatSize(bytes) {
        const kb = 1024;
        const mb = kb * 1024;
        const gb = mb * 1024;

        if (bytes >= gb) {
            return (bytes / gb).toLocaleString(Qt.locale(), "f", 2) + " " + qsTr("GB");
        } else if (bytes >= mb) {
            return (bytes / mb).toLocaleString(Qt.locale(), "f", 2) + " " + qsTr("MB");
        } else if (bytes >= kb) {
            return (bytes / kb).toLocaleString(Qt.locale(), "f", 2) + " " + qsTr("KB");
        } else {
            return bytes + " " + qsTr("Bytes");
        }
    }
}
