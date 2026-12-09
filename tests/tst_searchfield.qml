// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

import QtQuick
import QtTest
import "../qml"

/// Escape empties the search as the cross does, and with nothing typed
/// leaves the key to whatever else wants it.
Item {
    id: window

    width: 300
    height: 100

    property int passedOn: 0

    Keys.onEscapePressed: window.passedOn++

    SearchField {
        id: field
    }

    SignalSpy {
        id: cleared

        target: field
        signalName: "cleared"
    }

    TestCase {
        name: "searchfield"
        when: windowShown

        function test_escape_empties_then_passes_on() {
            field.forceActiveFocus();
            field.text = "doom";
            keyClick(Qt.Key_Escape);
            compare(field.text, "");
            compare(cleared.count, 1);
            compare(window.passedOn, 0);

            keyClick(Qt.Key_Escape);
            compare(cleared.count, 1);
            compare(window.passedOn, 1);
        }
    }
}
