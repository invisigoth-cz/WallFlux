// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

.pragma library

/// Contrast as WCAG measures it, for colours given as "#rrggbb", "#aarrggbb"
/// or a QML colour. A translucent colour is laid over the background first.

function channels(c) {
    if (typeof c === "object")
        return { r: c.r, g: c.g, b: c.b, a: c.a };
    const hex = String(c).replace("#", "");
    const byte = i => parseInt(hex.substr(i, 2), 16) / 255;
    return hex.length === 8 ? { a: byte(0), r: byte(2), g: byte(4), b: byte(6) }
                            : { a: 1, r: byte(0), g: byte(2), b: byte(4) };
}

function luminance(c) {
    const lin = v => v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
    return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b);
}

/// The contrast ratio of `fg` drawn on `bg`, from 1 to 21.
function ratio(fg, bg) {
    const f = channels(fg), b = channels(bg);
    const over = { r: f.r * f.a + b.r * (1 - f.a), g: f.g * f.a + b.g * (1 - f.a),
                   b: f.b * f.a + b.b * (1 - f.a) };
    const x = luminance(over), y = luminance(b);
    return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05);
}

/// Black or white, whichever has more contrast on `c`.
function ink(c) {
    return luminance(channels(c)) > 0.179 ? "#000000" : "#ffffff";
}

/// `text` faded to half, or less faded where half would fall below 4.5 to 1 on
/// any of `backgrounds`; fully opaque if nothing less reads.
function muted(text, backgrounds) {
    const t = channels(text);
    const hex = v => Math.round(v * 255).toString(16).padStart(2, "0");
    for (let alpha = 0.5; alpha < 1; alpha += 0.05) {
        const candidate = "#" + hex(alpha) + hex(t.r) + hex(t.g) + hex(t.b);
        if (backgrounds.every(bg => ratio(candidate, bg) >= 4.5))
            return candidate;
    }
    return "#ff" + hex(t.r) + hex(t.g) + hex(t.b);
}
