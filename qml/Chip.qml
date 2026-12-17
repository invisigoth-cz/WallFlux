// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

import QtQuick
import QtQuick.Controls.Fusion
import QtQuick.Layouts
import WallFlux

/// One value, on or off.
///
/// A Control with a rectangle behind it rather than a CheckBox: a checkable
/// Controls item that is told what to be and also clicked ends up fighting
/// its own binding, and a chip is what was asked for anyway.
Control {
    id: chip

    required property string label
    required property bool on
    /// How many wallpapers the value would find, in a ring at the right; none
    /// while it is below nought.
    property int count: -1

    signal asked()

    implicitHeight: 28
    leftPadding: 12
    rightPadding: 12
    // Inherited, so a section with nothing behind it can switch this off
    // and the mouse area inside goes with it.
    opacity: chip.enabled ? 1 : 0.4

    contentItem: RowLayout {
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: chip.label
            textFormat: Text.PlainText   // off the workshop: never HTML
            font.pixelSize: 12
            verticalAlignment: Text.AlignVCenter
            // A chip is as wide as the panel now, so a long name has room --
            // but the resolutions and one of the genres are long enough to
            // want this on a narrow window.
            elide: Text.ElideRight
            color: chip.on ? Look.ink(chip.palette.highlight) : chip.palette.windowText
        }

        // The same ring as a folded section's count, its colours turned
        // round while the chip is lit, or it would vanish into it.
        Rectangle {
            visible: chip.count >= 0
            Layout.rightMargin: -6
            implicitWidth: Math.max(20, number.implicitWidth + 12)
            implicitHeight: 20
            radius: 10
            color: chip.on ? Look.ink(chip.palette.highlight) : chip.palette.highlight

            Label {
                id: number

                anchors.centerIn: parent
                text: chip.count
                font.pixelSize: 11
                font.weight: Font.Bold
                font.variableAxes: ({ "wght": 700 })
                // Black or white by the accent's brightness: the palette's
                // highlighted text was black on Hard Light's dark blue.
                color: chip.on ? chip.palette.highlight : Look.ink(chip.palette.highlight)
            }
        }
    }

    background: Rectangle {
        radius: height / 2
        color: chip.on ? chip.palette.highlight : "transparent"
        border.width: 1
        border.color: chip.on ? chip.palette.highlight : chip.palette.mid
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: chip.asked()
    }
}
