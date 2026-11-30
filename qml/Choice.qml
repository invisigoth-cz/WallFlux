pragma ComponentBehavior: Bound
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

import QtQuick
import QtQuick.Layouts

/// One of a few choices, as a segmented control: the chosen one lit in the
/// theme's accent. Settings and the playlist's settings both use it, so a
/// choice looks the same wherever it is made.
///
/// It holds nothing itself: `current` is told what is chosen and a click
/// says `chosen`, so whoever owns the value keeps it.
RowLayout {
    id: choice

    /// Each `{ name, value }`.
    property var options: []
    property var current
    signal chosen(var value)

    /// Black or white, whichever reads on the accent.
    function ink(c) {
        return (0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b) > 0.7 ? "#000000" : "#ffffff";
    }

    spacing: 6

    Repeater {
        model: choice.options

        delegate: RoundedButton {
            id: option

            required property var modelData
            readonly property bool lit: option.modelData.value === choice.current

            text: option.modelData.name
            accent: option.lit ? choice.palette.highlight : "transparent"
            palette.buttonText: option.lit ? choice.ink(choice.palette.highlight) : choice.palette.buttonText
            onClicked: choice.chosen(option.modelData.value)
        }
    }
}
