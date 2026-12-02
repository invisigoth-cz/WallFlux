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

// Runs the KWin script against a fake KWin: Plasma's desktop, a
// wallpaper surface and the library window (both ours, pid 4242), and
// somebody else's window. Says what was constrained and unconstrained.
static QString arrangedBy(bool under, double *opacity)
{
    QJSEngine js;
    js.evaluate(QStringLiteral(R"JS(
        var log = [];
        var plasma = { desktopWindow: true, resourceClass: "plasmashell", output: { name: "DP-1" },
                       opacity: 1, name: "plasma" };
        var surface = { desktopWindow: true, resourceClass: "wallflux", pid: 4242, name: "surface" };
        var picker = { desktopWindow: false, normalWindow: true, resourceClass: "wallflux", pid: 4242,
                       name: "picker" };
        var other = { desktopWindow: false, normalWindow: true, resourceClass: "konsole", pid: 7,
                      name: "other" };
        var workspace = {
            stackingOrder: [plasma, surface, picker, other],
            constrain: function (below, above) { log.push("constrain " + below.name + " " + above.name); },
            unconstrain: function (below, above) { log.push("unconstrain " + below.name + " " + above.name); },
            windowAdded: { connect: function () {} },
        };
    )JS"));
    const QJSValue run = js.evaluate(PlasmaDesktop::kwinScript(4242, {QStringLiteral("DP-1")}, under));
    if (run.isError())
        return run.toString();
    *opacity = js.evaluate(QStringLiteral("plasma.opacity")).toNumber();
    return js.evaluate(QStringLiteral("log.join(', ')")).toString();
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
        const QString s = PlasmaDesktop::kwinScript(4242, {QStringLiteral("DP-1")}, true);
        QVERIFY(s.contains(QStringLiteral("4242")));
        QVERIFY(s.contains(QStringLiteral("[\"DP-1\"]")));
        QVERIFY(s.contains(QStringLiteral("0.99")));
        QVERIFY(s.contains(QStringLiteral("windowAdded")));
    }

    void ordersOnlyTheWallpaperUnderPlasma()
    {
        // The library's window is ours too, by pid; held under Plasma's
        // desktop it was visible through it and took no click at all
        // (2 December, the user). Only the wallpaper's surfaces go under,
        // and anything else of ours is let go of.
        double opacity = 0;
        QCOMPARE(arrangedBy(true, &opacity),
                 QStringLiteral("unconstrain plasma surface, constrain surface plasma, "
                                "unconstrain picker plasma"));
        QCOMPARE(opacity, 0.99);
    }

    void keepsTheWallpaperOverPlasmaWhenNotUnder()
    {
        // The other way round, in the same layer -- what the bottom layer
        // used to do, without moving a surface between layers, which showed
        // Plasma's own wallpaper for a moment (2 December, the user).
        double opacity = 0;
        QCOMPARE(arrangedBy(false, &opacity),
                 QStringLiteral("unconstrain surface plasma, constrain plasma surface, "
                                "unconstrain picker plasma"));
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
