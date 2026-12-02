// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#pragma once

#include <QObject>
#include <QQmlEngine>
// The whole type, not a forward declaration: a Q_INVOKABLE taking a
// pointer needs a meta-type for it, and a meta-type needs the definition.
#include <QQuickWindow>

/// Turns a window into a wallpaper.
///
/// A wallpaper is a layer-shell surface: anchored to all four edges of one
/// screen, below every ordinary window, taking no input and reserving no
/// room. Asking for that is the one thing QML cannot do for itself, and it
/// has to be asked before the window reaches the compositor -- afterwards
/// it is an ordinary surface and cannot be made into a layer-shell one.
///
/// So the window is built hidden, handed here, and shown afterwards. It
/// used to be `main()` that did this to the one window there was; there is
/// one per screen now, and they come and go as monitors are plugged in, so
/// it is QML that says when.
class Desktop : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Desktop)
    QML_SINGLETON

public:
    explicit Desktop(QObject *parent = nullptr);

    /// Asks the compositor to treat this window as the desktop's wallpaper.
    /// Answers false where there is no layer shell -- under X11, or on a
    /// compositor without the protocol -- and the window is then an
    /// ordinary one, which is what the fullscreen fallback in Main.qml is
    /// for.
    ///
    /// Under Plasma's icons it lies in the background layer instead, below
    /// Plasma's desktop window -- see `setUnderIcons`.
    Q_INVOKABLE bool asWallpaper(QQuickWindow *window, bool underIcons = false);

    /// Under Plasma's icons a surface lies in the background layer, below
    /// Plasma's desktop window, which WallFlux's Plasma wallpaper has made
    /// transparent and a KWin script keeps above it (PlasmaDesktop). Not
    /// under them, it is in the bottom layer, above that window, as it has
    /// always been.
    Q_INVOKABLE void setUnderIcons(QQuickWindow *window, bool underIcons);

    /// Gives back what a wallpaper that has just left this window used,
    /// two seconds on, once its scene, page or player has been let go.
    ///
    /// Two things keep it otherwise, and neither is WallFlux's. Mesa holds a
    /// freed buffer for the next allocation and lets an expired one go only
    /// when something is allocated or freed after it -- with nothing on show
    /// nothing ever is, so after Turn off DOOM's 1.4 GB of video memory, and
    /// a page's 600 MB, stayed until another wallpaper played. One small
    /// texture made and deleted on the window's render thread is that
    /// something. And glibc keeps freed memory for the next allocation; a
    /// trim hands it to the system, as `release()` in sceneview.cpp does for
    /// each scene. Measured on 30 November: after Turn off both are back
    /// where they were before the wallpaper.
    Q_INVOKABLE void letGo(QQuickWindow *window);
};
