// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "clicks.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QTest>

#include <memory>

class TestClicks : public QObject
{
    Q_OBJECT

private slots:
    void reachesAWindowThatTakesNoInput()
    {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"QML(
            import QtQuick
            Window {
                id: window
                width: 200; height: 100; visible: true
                flags: Qt.FramelessWindowHint | Qt.WindowTransparentForInput
                property int clicks: 0
                property bool hovered: area.containsMouse
                property bool heldWhileMoving: false
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: window.clicks++
                    onPositionChanged: if (pressed) window.heldWhileMoving = true
                }
            }
        )QML", QUrl());
        std::unique_ptr<QObject> made(component.create());
        auto *window = qobject_cast<QQuickWindow *>(made.get());
        QVERIFY2(window, qPrintable(component.errorString()));
        QVERIFY(QTest::qWaitForWindowExposed(window));

        Clicks clicks;
        clicks.move(window, QPointF(40, 40));
        clicks.move(window, QPointF(50, 50));
        QTRY_VERIFY(window->property("hovered").toBool());
        clicks.press(window, QPointF(50, 50));
        clicks.move(window, QPointF(52, 50));
        clicks.release(window, QPointF(52, 50));
        QCOMPARE(window->property("clicks").toInt(), 1);
        QVERIFY(window->property("heldWhileMoving").toBool());
    }
};

QTEST_MAIN(TestClicks)
#include "tst_clicks.moc"
