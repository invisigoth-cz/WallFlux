// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#pragma once

#include <QObject>
#include <QPointer>
#include <QPointF>
#include <QQmlEngine>
#include <QQuickWindow>

/// The mouse, handed to a wallpaper by hand.
///
/// A wallpaper's surface takes no input from the compositor, and must not:
/// a click on the desktop is Plasma's. Under the icons, WallFlux's Plasma
/// wallpaper passes a left click on the empty desktop back, and this puts
/// it into the surface's window as Qt's own event, which the window hands
/// to the web page like any other. Measured on 2 December: a page's
/// `onclick` fires, and its `:hover` follows a run of moves (one jump to
/// the spot is not enough -- the pointer KWin reports is a run).
class Clicks : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Clicks)
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE void press(QQuickWindow *window, QPointF at);
    Q_INVOKABLE void release(QQuickWindow *window, QPointF at);
    Q_INVOKABLE void move(QQuickWindow *window, QPointF at);

private:
    void send(QQuickWindow *window, QEvent::Type type, QPointF at, Qt::MouseButton button,
              Qt::MouseButtons buttons);

    /// The window whose left button is down, if any: a move then carries it.
    QPointer<QQuickWindow> m_held;
};
