// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#pragma once

#include "kwinscript.h"

#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QQmlEngine>
#include <QStringList>
#include <QTimer>

/// The wallpaper under Plasma's icons.
///
/// Plasma draws its desktop -- picture, icons and widgets -- into one
/// window, and that window used to cover WallFlux's. While WallFlux plays on
/// a screen, the desktop there is given WallFlux's own Plasma wallpaper
/// (`plasma/cz.invisigoth.wallflux`), which draws nothing and makes the
/// window transparent, and a KWin script keeps the window above our surface
/// and blended at 0.99: a window born opaque keeps an opaque region that Qt
/// never takes back, and only blending gets past it. When WallFlux stops
/// there, Plasma's own wallpaper goes back with its settings untouched --
/// a slideshow goes on being a slideshow.
///
/// The plugin passes left clicks on the empty desktop back here; they come
/// out as `pressed` and `released`.
class PlasmaDesktop : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_NAMED_ELEMENT(PlasmaDesktop)
    QML_SINGLETON
    // Exported under a name of our own: the plugin has to spell it out.
    Q_CLASSINFO("D-Bus Interface", "cz.invisigoth.WallFlux.PlasmaDesktop")

    /// Whether this can be done here: plasmashell is on the bus and the
    /// plugin is installed.
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    /// Whether it is being done: asked for in Settings, and available.
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit PlasmaDesktop(QObject *parent = nullptr);
    ~PlasmaDesktop() override;

    bool available() const { return m_available; }
    bool active() const { return m_active; }
    void setActive(bool active);

    /// The screens, by connector name, WallFlux is drawing a wallpaper on.
    /// Kept whether or not the mode is on, and applied while it is.
    Q_INVOKABLE void setDrawing(const QStringList &screens);

    /// Every screen back to Plasma's own wallpaper and every desktop window
    /// whole, at once: at quit.
    void handBackAll();

    /// Plasma desktop scripts, for the desktops whose screen's top-left
    /// corner is one of `corners`: the two coordinate systems agree on
    /// positions, measured, where Plasma has no connector names to match.
    static QString takeOverScript(const QList<QPoint> &corners);
    static QString handBackScript(const QList<QPoint> &corners);
    /// The KWin script: Plasma's desktop windows above the wallpaper
    /// surfaces of process `pid` when `under`, below them when not, and
    /// blended where their screen is in `blended`.
    static QString kwinScript(qint64 pid, const QStringList &blended, bool under);

public slots:
    /// Called by the plugin over D-Bus: a left press and release on the
    /// empty desktop of `screen`, in that screen's pixels.
    void press(const QString &screen, int x, int y);
    void release(const QString &screen, int x, int y);
    /// Called by the plugin over D-Bus once it is on the desktop of `screen`
    /// and WallFlux is on the bus, whichever came first.
    void loaded(const QString &screen);

signals:
    void availableChanged();
    void activeChanged();
    void pressed(const QString &screen, QPointF at);
    void released(const QString &screen, QPointF at);

private:
    void apply();
    void runInPlasma(const QString &script);
    void blend(const QStringList &screens);
    /// The KWin script again, with what is blended and which way round.
    void arrange();
    static QList<QPoint> cornersOf(const QStringList &screens);

    /// Named as the plugin unloads it when WallFlux is gone.
    KWinScript m_kwin{QStringLiteral("wallflux-under-icons")};
    bool m_available = false;
    bool m_active = false;
    QStringList m_asked;     // what QML says is drawn
    QStringList m_drawing;   // what has our plugin
    QStringList m_blended;   // what KWin blends
    /// Plasma's picture back first, unblended only once it has loaded.
    QTimer m_settle;
    /// Blended first, our plugin only a moment later; see `apply`.
    QTimer m_takeOver;
    QStringList m_pending;   // blended, our plugin still to come
    /// Whether the wallpaper is under Plasma's desktop, or above it.
    bool m_under = false;
    QTimer m_goUnder;
};
