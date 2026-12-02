// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
//
// Run by KWin, at the request of WallFlux's Plasma wallpaper, when WallFlux
// is gone: every desktop that has WallFlux's wallpaper gets its previous
// one back, and once that has had a moment to load, every desktop window is
// drawn whole again.
//
// It goes through KWin because plasmashell cannot be asked from inside:
// a call the wallpaper makes to plasmashell is handled on the spot, the
// switch destroys the wallpaper while its own code is still running, and
// plasmashell crashes -- measured, three times in a row, on 2 December.
// From KWin it is another program's call, handled when plasmashell gets to it.

callDBus("org.kde.plasmashell", "/PlasmaShell", "org.kde.PlasmaShell", "evaluateScript",
    "desktops().forEach(function (d) {\n"
    + "  if (d.wallpaperPlugin !== 'cz.invisigoth.wallflux') return;\n"
    + "  d.currentConfigGroup = ['Wallpaper', 'cz.invisigoth.wallflux', 'General'];\n"
    + "  var previous = d.readConfig('Previous');\n"
    + "  d.wallpaperPlugin = previous && previous !== 'cz.invisigoth.wallflux' ? previous : 'org.kde.image';\n"
    + "});");

// Unblended only after the picture is back: a desktop window that is not
// blended and has nothing drawn in it is black.
var whole = new QTimer();
whole.singleShot = true;
whole.interval = 800;
whole.timeout.connect(function () {
    var all = workspace.stackingOrder;
    for (var i = 0; i < all.length; ++i)
        if (all[i].desktopWindow && all[i].resourceClass === "plasmashell")
            all[i].opacity = 1.0;
});
whole.start();
