// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "clicks.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QPointingDevice>

void Clicks::send(QQuickWindow *window, QEvent::Type type, QPointF at, Qt::MouseButton button,
                  Qt::MouseButtons buttons)
{
    if (!window)
        return;
    QMouseEvent event(type, at, at, window->mapToGlobal(at), button, buttons, Qt::NoModifier,
                      QPointingDevice::primaryPointingDevice());
    QCoreApplication::sendEvent(window, &event);
}

void Clicks::press(QQuickWindow *window, QPointF at)
{
    m_held = window;
    send(window, QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
}

void Clicks::release(QQuickWindow *window, QPointF at)
{
    if (m_held == window)
        m_held = nullptr;
    send(window, QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
}

void Clicks::move(QQuickWindow *window, QPointF at)
{
    send(window, QEvent::MouseMove, at, Qt::NoButton,
         m_held && m_held == window ? Qt::LeftButton : Qt::NoButton);
}
