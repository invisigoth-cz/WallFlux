// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

import QtQuick
import QtTest
import "../qml/contrast.js" as Contrast

/// Text the window draws must be readable on what it is drawn on: WCAG's
/// 4.5 to 1 for text, measured on the colours, not guessed from them.
TestCase {
    name: "contrast"

    function test_ratio_is_wcag() {
        fuzzyCompare(Contrast.ratio("#000000", "#ffffff"), 21, 0.01);
        fuzzyCompare(Contrast.ratio("#ffffff", "#ffffff"), 1, 0.01);
    }

    // Breeze's blue reads with black, not white (8.4 against 2.5).
    function test_ink_on_breeze_blue_is_black() {
        compare(Contrast.ink("#3daee9"), "#000000");
        compare(Contrast.ink("#66c0f4"), "#000000");
        compare(Contrast.ink("#0040c0"), "#ffffff");
        compare(Contrast.ink("#ffd400"), "#000000");
    }

    // Muted text is faded only as far as it stays readable on every
    // background it is drawn on.
    function test_muted_text_keeps_4_5_to_1() {
        const themes = [
            ["#232629", "#fcfcfc", "#eff0f1"],   // light: text, base, window
            ["#fcfcfc", "#232629", "#1b1e20"],   // dark
            ["#c7d5e0", "#1b2838", "#171a21"],   // steam
            ["#000000", "#ffffff", "#ffffff"],   // hard light
            ["#ffffff", "#000000", "#000000"]    // hard dark
        ];
        for (const [text, base, window] of themes) {
            const muted = Contrast.muted(text, [base, window]);
            verify(Contrast.ratio(muted, base) >= 4.5, `${text} on ${base}: ${Contrast.ratio(muted, base)}`);
            verify(Contrast.ratio(muted, window) >= 4.5, `${text} on ${window}`);
        }
    }

    // Where half the text's strength is already readable, it stays at half.
    function test_muted_text_is_still_faded_where_it_can_be() {
        compare(Contrast.muted("#ffffff", ["#000000"]), "#80ffffff");
    }
}
