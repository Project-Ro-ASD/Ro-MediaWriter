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
import QtQuick.Controls

ApplicationWindow {
    id: mainWindow
    visible: true
    background: Rectangle {
        color: Qt.platform.os === "windows" && stackView.currentItem
            ? stackView.currentItem.palette.window
            : mainWindow.palette.window
    }
    minimumWidth: Math.max(640, units.gridUnit * 32)
    maximumWidth: Math.max(640, units.gridUnit * 32)
    minimumHeight: Math.max(480, units.gridUnit * 25)
    maximumHeight: Math.max(480, units.gridUnit * 25)

    property int selectedPage: Units.Page.MainPage
    property int selectedOption: Units.MainSelect.Download
    property bool eraseVariant: false

    // The window palette comes from roTheme: the Ro palette outside Ro-ASD (Qt Quick's Fusion
    // style does not take the application palette), the system palette as is on Ro-ASD.
    palette.window: roTheme.colors.window
    palette.windowText: roTheme.colors.windowText
    palette.base: roTheme.colors.base
    palette.alternateBase: roTheme.colors.alternateBase
    palette.text: roTheme.colors.text
    palette.button: roTheme.colors.button
    palette.buttonText: roTheme.colors.buttonText
    palette.brightText: roTheme.colors.brightText
    palette.placeholderText: roTheme.colors.placeholderText
    palette.toolTipBase: roTheme.colors.toolTipBase
    palette.toolTipText: roTheme.colors.toolTipText
    palette.highlight: roTheme.colors.highlight
    palette.highlightedText: roTheme.colors.highlightedText
    palette.accent: roTheme.colors.accent
    palette.link: roTheme.colors.link
    palette.linkVisited: roTheme.colors.linkVisited
    palette.light: roTheme.colors.light
    palette.midlight: roTheme.colors.midlight
    palette.mid: roTheme.colors.mid
    palette.dark: roTheme.colors.dark
    palette.shadow: roTheme.colors.shadow
    palette.disabled.windowText: roTheme.disabledColors.windowText
    palette.disabled.text: roTheme.disabledColors.text
    palette.disabled.buttonText: roTheme.disabledColors.buttonText
    palette.disabled.placeholderText: roTheme.disabledColors.placeholderText
    palette.disabled.highlight: roTheme.disabledColors.highlight
    
    StackView {
        id: stackView
        initialItem: "MainPage.qml"

        anchors {
            fill: parent
            margins: units.gridUnit * 2
        }

        pushEnter: Transition {
            XAnimator {
                from: mainWindow.width
                to: 0
                duration: 250
            }
        }
        pushExit: Transition {
            XAnimator {
                from: 0
                to: -mainWindow.width
                duration: 250
            }
        }
        popEnter: Transition {
            XAnimator {
                from: -mainWindow.width
                to: 0
                duration: 250
            }
        }
        popExit: Transition {
            XAnimator {
                from: 0
                to: mainWindow.width
                duration: 250
            }
        }
        
        states: [
            State {
                name: "mainPage"
                when: selectedPage == Units.Page.MainPage
                PropertyChanges { 
                    target: mainWindow
                    title: qsTr("Ro-ASD MediaWriter")
                }

                StateChangeScript {
                    script: {
                        selectedOption = Units.MainSelect.Download
                        if (stackView.depth > 1)  {
                            while (stackView.depth != 1) {
                                stackView.pop()
                            }
                        }
                    }
                }
            },
            State {
                name: "drivePage"
                when: selectedPage == Units.Page.DrivePage
                PropertyChanges { 
                    target: mainWindow
                    title: qsTr("Select Drive") 
                }
                StateChangeScript { 
                    script: { 
                        // coming back from the download page (retry after the drive was
                        // removed): return to the drive page already on the stack
                        const existing = stackView.find(function(item) { return item.objectName === "drivePage" })
                        if (existing)
                            stackView.pop(existing)
                        else
                            stackView.push("DrivePage.qml")
                        eraseVariant = false
                    }
                }
            },
            State {
                name: "downloadPage"
                when: selectedPage == Units.Page.DownloadPage
                PropertyChanges {
                    target: mainWindow
                    title: releases.variant ? releases.variant.statusString : qsTr("Ro-ASD MediaWriter")
                }
                StateChangeScript {
                    script: { stackView.push("DownloadPage.qml") }
                }
            },
            State {
                name: "restorePage"
                when: selectedPage == Units.Page.RestorePage
                PropertyChanges {
                    target: mainWindow
                    title: qsTr("Restore")
                }
                StateChangeScript {
                    script: { stackView.push("RestorePage.qml") }
                }
            }
        ]
    }

    Units {
        id: units
    }
    
    AboutDialog {
        id: aboutDialog
    }
    
    CancelDialog {
        id: cancelDialog
    }

    DeviceWarningDialog {
        id: deviceWarningDialog
    }
}
