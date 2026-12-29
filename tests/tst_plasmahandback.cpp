// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "plasmadesktop.h"

#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QScreen>
#include <QTemporaryDir>
#include <QTest>

/// Stands in for plasmashell and keeps what it was asked to run.
class FakePlasma : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.PlasmaShell")
public:
    QStringList ran;
public slots:
    QString evaluateScript(const QString &script)
    {
        ran << script;
        return {};
    }
};

/// Whose desktop it is after a logout, a login and a quit. On a bus of its
/// own (CMakeLists.txt runs it under dbus-run-session), so that no real
/// desktop is ever asked for anything.
class TestPlasmaHandBack : public QObject
{
    Q_OBJECT

    QTemporaryDir m_data;
    FakePlasma m_plasma;
    QString m_screen;

private slots:
    void initTestCase()
    {
        // Offscreen, the one screen has no name, which names it as well as any.
        m_screen = QGuiApplication::primaryScreen()->name();
        const QString plugin = m_data.path() + QStringLiteral("/plasma/wallpapers/cz.invisigoth.wallflux");
        QVERIFY(QDir().mkpath(plugin));
        QFile metadata(plugin + QStringLiteral("/metadata.json"));
        QVERIFY(metadata.open(QIODevice::WriteOnly));
        qputenv("XDG_DATA_HOME", m_data.path().toUtf8());

        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.registerService(QStringLiteral("org.kde.plasmashell")))
            QSKIP("no bus of its own to stand in for plasmashell on");
        QVERIFY(bus.registerObject(QStringLiteral("/PlasmaShell"), &m_plasma, QDBusConnection::ExportAllSlots));
    }

    void init() { m_plasma.ran.clear(); }
    void cleanup() { QDBusConnection::sessionBus().unregisterObject(QStringLiteral("/PlasmaDesktop")); }

    void handsBackADesktopLeftFromLastTime()
    {
        // Plasma ended before WallFlux at a logout, so our plugin was still
        // in its settings at the next login -- and WallFlux, up within the
        // plugin's grace, played nothing: black (29 December, the user).
        PlasmaDesktop desktop;
        QVERIFY(desktop.available());
        desktop.setActive(true);
        desktop.loaded(m_screen);
        QCOMPARE(m_plasma.ran, QStringList{PlasmaDesktop::handBackScript({QPoint(0, 0)})});
    }

    void keepsADesktopItIsDrawingOn()
    {
        PlasmaDesktop desktop;
        desktop.setActive(true);
        desktop.setDrawing({m_screen});
        QCOMPARE(m_plasma.ran, QStringList{PlasmaDesktop::takeOverScript({QPoint(0, 0)})});
        desktop.loaded(m_screen);
        QCOMPARE(m_plasma.ran.size(), 1);
    }

    void takesNothingOverOnceItHasHandedBack()
    {
        // At a logout the screens go while WallFlux is quitting, and what
        // is drawn is said again: it asked for the desktop it had just
        // given back (28 December, the log).
        PlasmaDesktop desktop;
        desktop.setActive(true);
        desktop.setDrawing({m_screen});
        desktop.handBackAll();
        m_plasma.ran.clear();
        desktop.setDrawing({});
        desktop.setDrawing({m_screen});
        QCOMPARE(m_plasma.ran, QStringList{});
    }
};

QTEST_MAIN(TestPlasmaHandBack)
#include "tst_plasmahandback.moc"
