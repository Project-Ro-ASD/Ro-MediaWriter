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

Page {
    id: versionPage
    text: qsTr("Ro-ASD releases")

    QQC2.CheckBox {
        id: testing
        text: qsTr("Show the current team test image")
        enabled: !releases.beingUpdated
        onToggled: {
            releases.selectedIndex = checked ? 2 : 0
            if (checked)
                releases.fetchTestImage()
            else
                releases.fetchReleases()
        }
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: {
            if (releases.beingUpdated)
                return qsTr("Loading releases…")
            if (releases.catalogError)
                return releases.catalogError
            if (!releases.variant)
                return qsTr("No downloadable release is available.")
            if (testing.checked)
                return qsTr("This image is intended for team testing.")
            return qsTr("Choose a Ro-ASD version on the next screen.")
        }
    }

    QQC2.Button {
        text: qsTr("Refresh")
        enabled: !releases.beingUpdated
        onClicked: testing.checked ? releases.fetchTestImage() : releases.fetchReleases()
    }

    Component.onCompleted: releases.selectedIndex = 0
    nextButtonEnabled: !releases.beingUpdated && !!releases.variant

    onPreviousButtonClicked: selectedPage = Units.Page.MainPage
    onNextButtonClicked: selectedPage = Units.Page.DrivePage
}
