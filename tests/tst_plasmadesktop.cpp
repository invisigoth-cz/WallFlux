// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "plasmadesktop.h"

#include <QJSEngine>
#include <QSignalSpy>
#include <QTest>

// Runs a Plasma desktop script against fake desktops and says what it left:
// each desktop's plugin and its Previous, as "plugin/previous".
static QString runAgainst(const QString &script, const QString &desktopsJson)
{
    QJSEngine js;
    js.evaluate(QStringLiteral(R"JS(
        var state = %1;
        function screenGeometry(i) { return state[i].geo; }
        function desktops() {
            return state.map(function (s, i) {
                var group = null;
                return {
                    screen: i,
                    get wallpaperPlugin() { return s.plugin; },
                    set wallpaperPlugin(v) { s.plugin = v; },
                    set currentConfigGroup(g) { group = g.join('/'); },
                    readConfig: function (k) { return (s.config[group] || {})[k]; },
                    writeConfig: function (k, v) { (s.config[group] = s.config[group] || {})[k] = v; },
                };
            });
        }
    )JS").arg(desktopsJson));
    const QJSValue result = js.evaluate(script);
    if (result.isError())
        return QStringLiteral("error: ") + result.toString();
    return js.evaluate(QStringLiteral(
                           "state.map(function (s) { return s.plugin + '/' + "
                           "(s.config['Wallpaper/cz.invisigoth.wallflux/General'] || {}).Previous; }).join(' ')"))
        .toString();
}

class TestPlasmaDesktop : public QObject
{
    Q_OBJECT

private slots:
    void takesOverOnlyTheScreensAsked()
    {
        const QString two = QStringLiteral(
            "[{geo:{x:0,y:0},plugin:'org.kde.slideshow',config:{}},"
            " {geo:{x:2560,y:0},plugin:'org.kde.image',config:{}}]");
        QCOMPARE(runAgainst(PlasmaDesktop::takeOverScript({QPoint(2560, 0)}), two),
                 QStringLiteral("org.kde.slideshow/undefined cz.invisigoth.wallflux/org.kde.image"));
    }

    void neverRemembersItselfAsThePrevious()
    {
        // After a crash the desktop may still have our plugin.
        const QString ours = QStringLiteral(
            "[{geo:{x:0,y:0},plugin:'cz.invisigoth.wallflux',"
            "  config:{'Wallpaper/cz.invisigoth.wallflux/General':{Previous:'org.kde.slideshow'}}}]");
        QCOMPARE(runAgainst(PlasmaDesktop::takeOverScript({QPoint(0, 0)}), ours),
                 QStringLiteral("cz.invisigoth.wallflux/org.kde.slideshow"));
    }

    void handsBackWhatWasThere()
    {
        const QString ours = QStringLiteral(
            "[{geo:{x:0,y:0},plugin:'cz.invisigoth.wallflux',"
            "  config:{'Wallpaper/cz.invisigoth.wallflux/General':{Previous:'org.kde.slideshow'}}},"
            " {geo:{x:2560,y:0},plugin:'cz.invisigoth.wallflux',config:{}}]");
        QCOMPARE(runAgainst(PlasmaDesktop::handBackScript({QPoint(0, 0), QPoint(2560, 0)}), ours),
                 QStringLiteral("org.kde.slideshow/org.kde.slideshow org.kde.image/undefined"));
    }

    void handsBackOnlyOurOwn()
    {
        const QString theirs = QStringLiteral("[{geo:{x:0,y:0},plugin:'org.kde.potd',config:{}}]");
        QCOMPARE(runAgainst(PlasmaDesktop::handBackScript({QPoint(0, 0)}), theirs),
                 QStringLiteral("org.kde.potd/undefined"));
    }

    void blendsOnlyTheScreensNamed()
    {
        const QString s = PlasmaDesktop::kwinScript(4242, {QStringLiteral("DP-1")});
        QVERIFY(s.contains(QStringLiteral("workspace.constrain")));
        QVERIFY(s.contains(QStringLiteral("4242")));
        QVERIFY(s.contains(QStringLiteral("[\"DP-1\"]")));
        QVERIFY(s.contains(QStringLiteral("0.99")));
        QVERIFY(s.contains(QStringLiteral("windowAdded")));
    }

    void keepsWhatIsDrawnUntilTheModeIsOn()
    {
        // Without plasmashell the mode never comes on, so nothing may be
        // taken over -- and asking must not crash or hang.
        PlasmaDesktop desktop;
        desktop.setDrawing({QStringLiteral("DP-1")});
        desktop.setActive(true);
        QVERIFY(!desktop.active());
    }

    void passesOnWhatThePluginSays()
    {
        PlasmaDesktop desktop;
        QSignalSpy presses(&desktop, &PlasmaDesktop::pressed);
        QSignalSpy releases(&desktop, &PlasmaDesktop::released);
        desktop.press(QStringLiteral("DP-1"), 10, 20);
        desktop.release(QStringLiteral("DP-1"), 11, 21);
        QCOMPARE(presses.count(), 1);
        QCOMPARE(presses.at(0).at(0).toString(), QStringLiteral("DP-1"));
        QCOMPARE(presses.at(0).at(1).toPointF(), QPointF(10, 20));
        QCOMPARE(releases.count(), 1);
        QCOMPARE(releases.at(0).at(1).toPointF(), QPointF(11, 21));
    }
};

QTEST_GUILESS_MAIN(TestPlasmaDesktop)
#include "tst_plasmadesktop.moc"
