// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include <QProcess>
#include <QStandardPaths>
#include <QTest>

#include "updater.h"

/// What a release is newer than.
class TestUpdater : public QObject
{
    Q_OBJECT

private slots:
    void comparesNumbersNotText()
    {
        QVERIFY(Updater::newer(QStringLiteral("0.33.0"), QStringLiteral("0.32.0")));
        QVERIFY(Updater::newer(QStringLiteral("0.10.0"), QStringLiteral("0.9.0")));
        QVERIFY(Updater::newer(QStringLiteral("1.0.0"), QStringLiteral("0.99.9")));
        QVERIFY(!Updater::newer(QStringLiteral("0.32.0"), QStringLiteral("0.32.0")));
        QVERIFY(!Updater::newer(QStringLiteral("0.31.0"), QStringLiteral("0.32.0")));
    }

    /// The program goes through pacman, and nothing else happens unless
    /// that worked; the settings and the cache only when asked for, and
    /// then only WallFlux's own folders.
    void removesOnlyWhatItSays()
    {
        const QString program = Updater::uninstallCommand(false);
        QVERIFY(program.startsWith(QStringLiteral("sudo pacman -Rns wallflux && {")));
        QVERIFY(!program.contains(QStringLiteral("rm ")));

        const QString all = Updater::uninstallCommand(true);
        QVERIFY(all.startsWith(QStringLiteral("sudo pacman -Rns wallflux && {")));
        const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
        QVERIFY(all.contains(u'\'' + config + QStringLiteral("/WallFlux'")));
        QVERIFY(all.contains(u'\'' + cache + QStringLiteral("/WallFlux'")));
        QVERIFY(all.contains(u'\'' + config + QStringLiteral("/autostart/wallflux.desktop'")));
        // Deleted after the running copy is gone, which writes its settings
        // as it quits.
        QVERIFY(all.indexOf(QStringLiteral("rm -rf")) > all.indexOf(QStringLiteral("pkill")));
        QVERIFY(!all.contains(QStringLiteral("steamapps")));

        // And it is a line bash reads as one, braces and quotes matched.
        QProcess bash;
        bash.start(QStringLiteral("bash"), {QStringLiteral("-n"), QStringLiteral("-c"), all});
        QVERIFY(bash.waitForFinished());
        QCOMPARE(bash.exitCode(), 0);
    }
};

QTEST_GUILESS_MAIN(TestUpdater)
#include "tst_updater.moc"
