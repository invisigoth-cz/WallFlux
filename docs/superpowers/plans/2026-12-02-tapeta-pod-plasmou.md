# The Wallpaper Under Plasma's Icons — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** On Plasma, the desktop's icons, folders and widgets sit above WallFlux's wallpaper, and a left click on the empty desktop reaches a web wallpaper (Stargate Dialing Computer can be dialled); whenever WallFlux is not playing on a screen, Plasma has its own wallpaper setting back.

**Architecture:** A QML-only Plasma wallpaper plugin (`plasma/cz.invisigoth.wallflux/`) is put on a screen's desktop only while WallFlux plays there: it makes the desktop window transparent, forwards left clicks on the empty desktop to WallFlux over D-Bus, and hands Plasma its previous plugin back by itself if WallFlux vanishes. In WallFlux a new C++ singleton `PlasmaDesktop` switches plugins through Plasma's scripting interface, runs a KWin script that keeps Plasma's desktop windows above our surfaces (`workspace.constrain`) and blended at 0.99 where our plugin is, and turns the plugin's D-Bus calls into signals. A second small singleton `Clicks` delivers synthetic mouse events into a surface's window. Our surfaces go to `LayerBackground` while the mode is on.

**Tech Stack:** C++20, Qt 6 (Quick, DBus, WebEngine), QtTest, CMake; Plasma 6 wallpaper package (QML), `org.kde.plasma.workspace.dbus`, KWin scripting.

**Spec:** `docs/superpowers/specs/2026-12-02-tapeta-pod-plasmou-design.md` (Czech) — read it first, including "Změřeno po schválení návrhu"; it is the authority on behaviour. CLAUDE.md is the authority on traps. Memory note `plocha-pod-plasmou-pokus` has the experiment's details.

## Global Constraints

- Plasma 6.8, KWin 6.8, Qt 6.12 (VM: one screen `Virtual-1`, 2560x1413). Plugin id **`cz.invisigoth.wallflux`**; WallFlux bus name **`cz.invisigoth.WallFlux`**; D-Bus object **`/PlasmaDesktop`**, interface **`cz.invisigoth.WallFlux.PlasmaDesktop`**.
- The plugin is QML only. No C++ in the plugin, no Qt private API anywhere.
- Our plugin is on a desktop **only while WallFlux draws a wallpaper on that screen** (`display.playing && !display.stopped`, and not handing back). Otherwise Plasma's own plugin, with its own settings untouched (the user runs a slideshow of folders). The previous plugin's name is kept in our plugin's config group, key `Previous`.
- KWin `opacity` 0.99 **only** on Plasma desktop windows whose screen has our plugin; 1.0 on every other one, and on all of them when the mode ends or WallFlux quits. Order when taking over a screen: 0.99 first, then our plugin. Order when handing back: Plasma's plugin first, 800 ms, then 1.0 and only then may our surface stop drawing.
- Plasma desktops are matched to Qt screens by top-left position (`screenGeometry(d.screen)` x/y against `QScreen::geometry()` x/y — both logical, measured equal).
- Only the **left** button on the **empty** desktop goes to the wallpaper, and only to web wallpapers. Icons, widgets, right click, rubber band: Plasma's alone, as today.
- The mode: `picker.underIcons`, default **true**, remembered; in effect only where `PlasmaDesktop.available` (plasmashell on the bus and our plugin installed). Off → exactly today's behaviour (`LayerBottom`, no plugin switching, no KWin script).
- Nothing plays at program start (CLAUDE.md, Decisions). Quitting WallFlux hands every screen back.
- Every user-visible string through `qsTr`, Czech in `i18n/wallflux_cs.ts` (`cmake --build build --target update_translations`, then fill the entries).
- Checks for every task: `cmake --build build && ctest --test-dir build --output-on-failure` and `cmake --build build --target wallflux_qmllint` (lint the module, not the folder: by hand on `qml/*.qml` it warns that `Look` is a singleton missing from a qmldir, because the source folder has none). Commit messages say why and end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Commit only; the user decides about pushing and releases.
- Restarting plasmashell more than ~4 times in a minute trips systemd's start limit and leaves the session without desktop and panel: `systemctl --user reset-failed plasma-plasmashell && systemctl --user start plasma-plasmashell`. Wait 15 s between restarts. `pkill -f <pattern>` kills your own shell if the command line holds the pattern — anchor it (`'^/usr/lib/qt6/bin/qml .*/x\.qml$'`).

## Review Focus

1. Black desktop anywhere: Off, quit, WallFlux killed, login without WallFlux, plugin missing. (Tasks 1, 4, 5.)
2. A click on an icon or widget reaching the wallpaper, or a click on the empty desktop not reaching Plasma (deselect, rubber band). (Task 1.)
3. Opacity left at 0.99 over Plasma's own picture (ghost of what is below, measured 3 levels). (Task 2.)
4. `Previous` overwritten with our own id when taking over a screen that already has our plugin (after a crash). (Task 2 test.)
5. Clone mode: a click on a mirrored screen goes to the first surface, mapped and un-flipped. (Task 4.)

---

### Task 1: The Plasma wallpaper plugin

**Files:**
- Create: `plasma/cz.invisigoth.wallflux/metadata.json`
- Create: `plasma/cz.invisigoth.wallflux/contents/config/main.xml`
- Create: `plasma/cz.invisigoth.wallflux/contents/ui/main.qml`
- Modify: `CMakeLists.txt` (install rule, after the autostart `install(FILES ...)`)

**Interfaces:**
- Produces: plugin id `cz.invisigoth.wallflux`; config group `["Wallpaper","cz.invisigoth.wallflux","General"]` key `Previous` (string); calls `press(s screen, i x, i y)` and `release(s screen, i x, i y)` on `cz.invisigoth.WallFlux` `/PlasmaDesktop` `cz.invisigoth.WallFlux.PlasmaDesktop`.

- [ ] **Step 1: metadata.json**

```json
{
    "KPackageStructure": "Plasma/Wallpaper",
    "KPlugin": {
        "Id": "cz.invisigoth.wallflux",
        "Name": "WallFlux",
        "Description": "The wallpaper WallFlux is playing, under the desktop's icons",
        "Icon": "wallflux",
        "License": "GPL-3.0-or-later"
    },
    "X-KDE-ParentApp": "org.kde.plasmashell"
}
```

- [ ] **Step 2: contents/config/main.xml** — declares `Previous` so Plasma keeps it with the plugin's settings.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<kcfg xmlns="http://www.kde.org/standards/kcfg/1.0"
      xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
      xsi:schemaLocation="http://www.kde.org/standards/kcfg/1.0 http://www.kde.org/standards/kcfg/1.0/kcfg.xsd">
  <kcfgfile name=""/>
  <group name="General">
    <!-- The wallpaper plugin this desktop had before WallFlux, handed back
         when WallFlux stops playing here, or vanishes. -->
    <entry name="Previous" type="String">
      <default>org.kde.image</default>
    </entry>
  </group>
</kcfg>
```

> **Changed while building (2 December):** the plugin must not call plasmashell's `evaluateScript` itself. A call from inside plasmashell to its own service is handled on the spot, the switch destroys the wallpaper while its handler is still running, and plasmashell crashes (three crashes in a row, then systemd's start limit: no desktop, no panel). The hand-back goes through KWin instead: the package carries `contents/handback.js`, which the plugin has KWin unload, load and start (`unloadScript` of `wallflux-under-icons` and `wallflux-handback` first); the script calls `evaluateScript` from KWin and sets every Plasma desktop window back to opacity 1.0 after 800 ms (`new QTimer()` works in KWin 6 scripts). Measured: hand-back within 2 s, no crash, also when plasmashell starts with our plugin set and WallFlux absent. The code below is the first version; the committed file is the truth.

- [ ] **Step 3: contents/ui/main.qml**

```qml
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
//
// WallFlux under the desktop's icons. Put here by WallFlux only while it
// plays a wallpaper on this screen, and taken away again when it stops.
//
// It draws nothing: the desktop window is made transparent so WallFlux's
// own surface, below it, shows through, with Plasma's icons, folders and
// widgets still drawn on top. (KWin also has to be told to blend the
// window -- a window born opaque keeps an opaque region Qt never takes
// back; WallFlux sets its opacity to 0.99 for that.)
//
// A left click on the empty desktop is passed on to WallFlux; a click on
// an icon or a widget, and every right click, stays Plasma's alone. And if
// WallFlux is not on the bus -- quit, crashed, not started yet at login --
// this desktop gets its previous wallpaper back from here, so that it is
// never left black.
import QtQuick
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus

WallpaperItem {
    id: root

    readonly property string service: "cz.invisigoth.WallFlux"

    Component.onCompleted: Qt.callLater(() => {
        if (root.Window.window)
            root.Window.window.color = "transparent";
    })

    // ---- WallFlux gone: hand the desktop back ---------------------------

    DBus.DBusServiceWatcher {
        id: wallflux
        busType: DBus.BusType.Session
        watchedService: root.service
    }

    // Read once at start as well: at login this plugin may load before
    // WallFlux, and nothing plays at WallFlux's start, so handing back is
    // right then too.
    readonly property bool gone: !wallflux.registered
    onGoneChanged: if (root.gone) handBack.restart()
    Component.onDestruction: handBack.stop()

    Timer {
        id: handBack
        // A moment's grace: the watcher reports false before it has asked.
        interval: 1500
        running: root.gone
        onTriggered: {
            if (wallflux.registered)
                return;
            DBus.SessionBus.asyncCall({
                service: "org.kde.plasmashell", path: "/PlasmaShell",
                iface: "org.kde.PlasmaShell", member: "evaluateScript",
                arguments: [new DBus.string(
                    "desktops().forEach(function (d) {\n"
                    + "  if (d.wallpaperPlugin !== 'cz.invisigoth.wallflux') return;\n"
                    + "  d.currentConfigGroup = ['Wallpaper', 'cz.invisigoth.wallflux', 'General'];\n"
                    + "  var previous = d.readConfig('Previous');\n"
                    + "  d.wallpaperPlugin = previous && previous !== 'cz.invisigoth.wallflux'"
                    + " ? previous : 'org.kde.image';\n"
                    + "});")],
                signature: "(s)"
            });
        }
    }

    // ---- Clicks on the empty desktop ------------------------------------

    function nameOf(o) {
        return String(o).replace(/\(0x[0-9a-f]+.*\)/, "").replace(/_QML(TYPE)?_\d+/, "");
    }
    function find(item, name) {
        for (const k of item.children) {
            if (k === watcher)
                continue;
            if (root.nameOf(k) === name)
                return k;
            const f = root.find(k, name);
            if (f)
                return f;
        }
        return null;
    }
    function inWidget(item, x, y) {
        for (const k of item.children) {
            if (k === watcher || !k.visible)
                continue;
            if (root.nameOf(k).indexOf("AppletContainer") >= 0) {
                if (k.contains(k.mapFromItem(null, x, y)))
                    return true;
            } else if (root.inWidget(k, x, y)) {
                return true;
            }
        }
        return false;
    }
    // As Plasma's own FolderView.qml decides it: an icon is a hovered item
    // that is not a blank cell of the grid. FolderView is made a moment
    // after this plugin, so it is looked for at the click.
    function onEmptyDesktop(x, y) {
        const desk = root.Window.contentItem;
        if (root.inWidget(desk, x, y))
            return false;
        const folder = root.find(desk, "FolderView");
        const hovered = folder ? folder.hoveredItem : null;
        return !(hovered && !hovered.blank);
    }

    function tell(member, p) {
        DBus.SessionBus.asyncCall({
            service: root.service, path: "/PlasmaDesktop",
            iface: "cz.invisigoth.WallFlux.PlasmaDesktop", member: member,
            arguments: [new DBus.string(root.Screen.name),
                        new DBus.int32(Math.round(p.x)), new DBus.int32(Math.round(p.y))],
            signature: "(sii)"
        });
    }

    // Over the whole desktop and taking nothing from anybody: a
    // PointHandler only ever takes a passive grab, so icons, the rubber
    // band and the desktop's menu go on working underneath.
    Item {
        id: watcher
        parent: root.Window.contentItem
        anchors.fill: parent
        z: 100000

        PointHandler {
            acceptedButtons: Qt.LeftButton
            property bool passing: false
            onActiveChanged: {
                const p = point.scenePosition;
                if (active) {
                    passing = wallflux.registered && root.onEmptyDesktop(p.x, p.y);
                    if (passing)
                        root.tell("press", p);
                } else if (passing) {
                    passing = false;
                    root.tell("release", p);
                }
            }
        }
    }
}
```

- [ ] **Step 4: install it** — in `CMakeLists.txt`, after the autostart `install(FILES wallflux.desktop ...)`:

```cmake
# The Plasma wallpaper WallFlux puts on a desktop while it plays there, so
# the desktop's icons stay above the wallpaper. QML only, read by plasmashell.
install(DIRECTORY plasma/cz.invisigoth.wallflux
    DESTINATION ${CMAKE_INSTALL_DATADIR}/plasma/wallpapers
)
```

- [ ] **Step 5: check it loads in Plasma, without WallFlux**

```bash
ln -sfn "$PWD/plasma/cz.invisigoth.wallflux" ~/.local/share/plasma/wallpapers/cz.invisigoth.wallflux
systemctl --user restart plasma-plasmashell; sleep 8
qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript \
  'desktops().forEach(function(d){ d.currentConfigGroup=["Wallpaper","cz.invisigoth.wallflux","General"]; d.writeConfig("Previous","org.kde.image"); d.wallpaperPlugin="cz.invisigoth.wallflux"; })'
sleep 4
qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript \
  'print(desktops().map(function(d){return d.wallpaperPlugin}).join(","))'
journalctl --user --since "-30s" -o cat | grep -i "wallflux/contents\|cz.invisigoth"
```

Expected: no QML errors from the plugin; the desktop is back on `org.kde.image` within ~2 s **because WallFlux is not running under the bus name yet** (that is the self-hand-back working). If WallFlux is running, quit it first (tray → Quit).

- [ ] **Step 6: Commit**

```bash
git add plasma/ CMakeLists.txt
git commit -m "A Plasma wallpaper that lets WallFlux's own show under the icons" # body: why; hands itself back
```

---

### Task 2: `PlasmaDesktop` — switching plugins, the KWin script, the plugin's calls

**Files:**
- Create: `src/plasmadesktop.h`, `src/plasmadesktop.cpp`
- Modify: `src/kwinscript.h` (a `fromPlasma` beside `fromKWin`)
- Modify: `src/main.cpp` (register the bus name)
- Modify: `CMakeLists.txt` (sources; test target)
- Test: `tests/tst_plasmadesktop.cpp`

**Interfaces:**
- Consumes: plugin id and `Previous` key (Task 1); `KWinScript` (`load`, `unload`).
- Produces (QML singleton `PlasmaDesktop`):
  - `Q_PROPERTY(bool available READ available NOTIFY availableChanged)` — plasmashell on the bus and `plasma/wallpapers/cz.invisigoth.wallflux/metadata.json` found by `QStandardPaths::locate(GenericDataLocation, ...)`.
  - `Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)` — the mode is on; loads/unloads the KWin script; going false hands every screen back.
  - `Q_INVOKABLE void setDrawing(const QStringList &screens)` — connector names WallFlux draws on now; kept whether or not the mode is on, and applied while it is: takes over the new ones, hands back the gone ones.
  - `void handBackAll()` — synchronous, called on `QCoreApplication::aboutToQuit`.
  - signals `pressed(QString screen, QPointF at)`, `released(QString screen, QPointF at)`.
  - public slots (D-Bus) `press(const QString &screen, int x, int y)`, `release(...)`.
  - static, for tests: `QString takeOverScript(const QList<QPoint> &corners)`, `QString handBackScript(const QList<QPoint> &corners)`, `QString kwinScript(qint64 pid, const QStringList &blended)`.

- [ ] **Step 1: Write the failing tests** (`tests/tst_plasmadesktop.cpp`)

```cpp
// SPDX-License-Identifier: GPL-3.0-or-later
#include "plasmadesktop.h"

#include <QJSEngine>
#include <QSignalSpy>
#include <QTest>

// Runs a Plasma desktop script against fake desktops and reports what it
// left: each desktop's plugin and its Previous.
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
        "state.map(function (s) { return s.plugin + '/' + (s.config['Wallpaper/cz.invisigoth.wallflux/General'] || {}).Previous; }).join(' ')"))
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
        QCOMPARE(releases.at(0).at(1).toPointF(), QPointF(11, 21));
    }
};

QTEST_GUILESS_MAIN(TestPlasmaDesktop)
#include "tst_plasmadesktop.moc"
```

Register in `CMakeLists.txt`, after the `pointer` test:

```cmake
    qt_add_executable(tst_plasmadesktop
        tests/tst_plasmadesktop.cpp
        src/plasmadesktop.cpp
        src/kwinscript.cpp
    )
    target_include_directories(tst_plasmadesktop PRIVATE src)
    target_link_libraries(tst_plasmadesktop PRIVATE Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Test)
    add_test(NAME plasmadesktop COMMAND tst_plasmadesktop)
    # No bus, so a test cannot switch the wallpaper of whoever runs it.
    set_tests_properties(plasmadesktop PROPERTIES
        ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent/wallflux-no-bus")
```

and add `src/plasmadesktop.h` / `src/plasmadesktop.cpp` to the `wallflux` module's `SOURCES` next to `src/pointer.*`.

- [ ] **Step 2: Run to see it fail**: `cmake --build build` → fails, `plasmadesktop.h` missing.

- [ ] **Step 3: `fromPlasma`** in `src/kwinscript.h`, after `fromKWin`, the same shape:

```cpp
/// Whether a D-Bus call came from plasmashell -- what the desktop's
/// wallpaper plugin runs in. As `fromKWin`: true when not over D-Bus.
inline bool fromPlasma(const QDBusContext &call)
{
    if (!call.calledFromDBus())
        return true;
    static QString plasma;
    const QString sender = call.message().service();
    if (!plasma.isEmpty() && sender == plasma)
        return true;
    const QDBusReply<QString> owner =
        call.connection().interface()->serviceOwner(QStringLiteral("org.kde.plasmashell"));
    plasma = owner.isValid() ? owner.value() : QString();
    if (!plasma.isEmpty() && sender == plasma)
        return true;
    qWarning("a D-Bus call from %s, which is not plasmashell: refused", qPrintable(sender));
    return false;
}
```

- [ ] **Step 4: `src/plasmadesktop.h`**

```cpp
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
/// window, and that window was above WallFlux's. While WallFlux plays on a
/// screen, the desktop there is given WallFlux's own Plasma wallpaper
/// (`plasma/cz.invisigoth.wallflux`), which draws nothing and makes the
/// window transparent, and a KWin script keeps the window above our surface
/// and blended (0.99: a window born opaque keeps an opaque region that Qt
/// never takes back, and only blending gets past it). When WallFlux stops
/// there, Plasma's own wallpaper goes back, with its settings untouched.
///
/// The plugin passes left clicks on the empty desktop back here; they come
/// out as `pressed` and `released`.
class PlasmaDesktop : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_NAMED_ELEMENT(PlasmaDesktop)
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "cz.invisigoth.WallFlux.PlasmaDesktop")

    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit PlasmaDesktop(QObject *parent = nullptr);
    ~PlasmaDesktop() override;

    bool available() const { return m_available; }
    bool active() const { return m_active; }
    void setActive(bool active);

    /// The screens, by connector name, WallFlux is drawing a wallpaper on.
    Q_INVOKABLE void setDrawing(const QStringList &screens);

    /// Every screen back to Plasma's own wallpaper, at once: at quit.
    void handBackAll();

    /// Plasma desktop scripts, for the desktops whose screen's top-left
    /// corner is one of `corners`.
    static QString takeOverScript(const QList<QPoint> &corners);
    static QString handBackScript(const QList<QPoint> &corners);
    /// The KWin script: Plasma's desktop windows above every surface of
    /// process `pid`, and 0.99 on those whose screen is in `blended`.
    static QString kwinScript(qint64 pid, const QStringList &blended);

public slots:
    /// Called by the plugin over D-Bus: a left press and release on the
    /// empty desktop of `screen`, in that screen's pixels.
    void press(const QString &screen, int x, int y);
    void release(const QString &screen, int x, int y);

signals:
    void availableChanged();
    void activeChanged();
    void pressed(const QString &screen, QPointF at);
    void released(const QString &screen, QPointF at);

private:
    void runInPlasma(const QString &script);
    void blend(const QStringList &screens);
    static QList<QPoint> cornersOf(const QStringList &screens);

    KWinScript m_kwin{QStringLiteral("wallflux-under-icons")};
    bool m_available = false;
    bool m_active = false;
    void apply();

    QStringList m_asked;     // what QML said is drawn, whether active or not
    QStringList m_drawing;   // what we have taken over
    QStringList m_blended;   // what KWin blends
    QTimer m_settle;         // hand back, then 800 ms, then 1.0
};
```

- [ ] **Step 5: `src/plasmadesktop.cpp`**

```cpp
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "plasmadesktop.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>
#include <QStandardPaths>

Q_LOGGING_CATEGORY(lcPlasma, "wallflux.plasma")

namespace {

constexpr auto Plugin = "cz.invisigoth.wallflux";
constexpr auto ObjectPath = "/PlasmaDesktop";
// Plasma's own picture needs a moment to load once it is put back; the
// desktop stays blended until then, or it would be black (measured).
constexpr int HandBackMs = 800;

QString cornersJs(const QList<QPoint> &corners)
{
    QStringList each;
    for (const QPoint &c : corners)
        each << QStringLiteral("[%1,%2]").arg(c.x()).arg(c.y());
    return u'[' + each.join(u',') + u']';
}

QString forEachDesktopOn(const QList<QPoint> &corners, const QString &body)
{
    return QStringLiteral(
               "var corners = %1;\n"
               "desktops().forEach(function (d) {\n"
               "  var g = screenGeometry(d.screen);\n"
               "  if (!corners.some(function (c) { return c[0] === g.x && c[1] === g.y; })) return;\n"
               "  d.currentConfigGroup = ['Wallpaper', '%2', 'General'];\n"
               "%3"
               "});\n")
        .arg(cornersJs(corners), QLatin1StringView(Plugin), body);
}

} // namespace

QString PlasmaDesktop::takeOverScript(const QList<QPoint> &corners)
{
    return forEachDesktopOn(corners, QStringLiteral(
        "  if (d.wallpaperPlugin === '%1') return;\n"
        "  d.writeConfig('Previous', d.wallpaperPlugin);\n"
        "  d.wallpaperPlugin = '%1';\n").arg(QLatin1StringView(Plugin)));
}

QString PlasmaDesktop::handBackScript(const QList<QPoint> &corners)
{
    return forEachDesktopOn(corners, QStringLiteral(
        "  if (d.wallpaperPlugin !== '%1') return;\n"
        "  var previous = d.readConfig('Previous');\n"
        "  d.wallpaperPlugin = previous && previous !== '%1' ? previous : 'org.kde.image';\n")
        .arg(QLatin1StringView(Plugin)));
}

QString PlasmaDesktop::kwinScript(qint64 pid, const QStringList &blended)
{
    QStringList quoted;
    for (const QString &s : blended)
        quoted << u'"' + s + u'"';
    return QStringLiteral(R"JS(
var ours = %1;
var blended = [%2];
function plasmaDesktop(w) { return w.desktopWindow && w.resourceClass === "plasmashell"; }
function wallpaper(w) { return w.pid === ours; }
function arrange() {
    var all = workspace.stackingOrder;
    var plasma = all.filter(plasmaDesktop), mine = all.filter(wallpaper);
    for (var i = 0; i < plasma.length; ++i) {
        var p = plasma[i];
        p.opacity = p.output && blended.indexOf(p.output.name) >= 0 ? 0.99 : 1.0;
        for (var j = 0; j < mine.length; ++j)
            workspace.constrain(mine[j], p);
    }
}
workspace.windowAdded.connect(function (w) { if (plasmaDesktop(w) || wallpaper(w)) arrange(); });
arrange();
)JS").arg(pid).arg(quoted.join(u','));
}

PlasmaDesktop::PlasmaDesktop(QObject *parent)
    : QObject(parent)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(HandBackMs);
    connect(&m_settle, &QTimer::timeout, this, [this] { blend(m_drawing); });

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    if (!bus.registerObject(QLatin1StringView(ObjectPath), this, QDBusConnection::ExportAllSlots))
        qCWarning(lcPlasma) << "cannot answer on the session bus:" << bus.lastError().message();

    const bool plasma = bus.interface()->isServiceRegistered(QStringLiteral("org.kde.plasmashell"));
    const bool plugin = !QStandardPaths::locate(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("plasma/wallpapers/%1/metadata.json").arg(QLatin1StringView(Plugin))).isEmpty();
    m_available = plasma && plugin;
    qCInfo(lcPlasma) << "under the icons:" << (m_available ? "possible" : "not here")
                     << "(plasmashell" << plasma << ", plugin" << plugin << ")";

    connect(qApp, &QCoreApplication::aboutToQuit, this, &PlasmaDesktop::handBackAll);
}

PlasmaDesktop::~PlasmaDesktop() = default;

void PlasmaDesktop::setActive(bool active)
{
    active = active && m_available;
    if (active == m_active)
        return;
    m_active = active;
    // QML may say what is drawn before it says the mode is on, or after:
    // the list is kept either way and applied here.
    if (!active)
        handBackAll();
    else
        apply();
    emit activeChanged();
}

void PlasmaDesktop::setDrawing(const QStringList &screens)
{
    m_asked = screens;
    apply();
}

void PlasmaDesktop::apply()
{
    const QStringList wanted = m_active ? m_asked : QStringList{};
    QStringList gained, lost;
    for (const QString &s : wanted)
        if (!m_drawing.contains(s))
            gained << s;
    for (const QString &s : m_drawing)
        if (!wanted.contains(s))
            lost << s;
    if (gained.isEmpty() && lost.isEmpty())
        return;
    m_drawing = wanted;

    if (!gained.isEmpty()) {
        // Blended first: our plugin over an unblended window is black.
        blend(m_blended + gained);
        runInPlasma(takeOverScript(cornersOf(gained)));
    }
    if (!lost.isEmpty()) {
        // Plasma's own back first, unblended only once it has loaded.
        runInPlasma(handBackScript(cornersOf(lost)));
        m_settle.start();
    }
}

void PlasmaDesktop::handBackAll()
{
    m_settle.stop();
    if (!m_drawing.isEmpty())
        runInPlasma(handBackScript(cornersOf(m_drawing)));
    m_drawing.clear();
    if (!m_blended.isEmpty() || m_active) {
        // A last script that leaves every desktop at 1.0; unloading does not.
        m_blended.clear();
        m_kwin.load(kwinScript(QCoreApplication::applicationPid(), {}));
        m_kwin.unload();
    }
}

void PlasmaDesktop::blend(const QStringList &screens)
{
    m_blended = screens;
    m_blended.removeDuplicates();
    if (m_active)
        m_kwin.load(kwinScript(QCoreApplication::applicationPid(), m_blended));
}

void PlasmaDesktop::runInPlasma(const QString &script)
{
    QDBusInterface shell(QStringLiteral("org.kde.plasmashell"), QStringLiteral("/PlasmaShell"),
                         QStringLiteral("org.kde.PlasmaShell"), QDBusConnection::sessionBus());
    if (!shell.isValid()) {
        qCWarning(lcPlasma) << "no plasmashell to switch the wallpaper in";
        return;
    }
    const QDBusMessage reply = shell.call(QStringLiteral("evaluateScript"), script);
    if (reply.type() == QDBusMessage::ErrorMessage)
        qCWarning(lcPlasma) << "plasmashell would not run the script:" << reply.errorMessage();
}

QList<QPoint> PlasmaDesktop::cornersOf(const QStringList &screens)
{
    QList<QPoint> corners;
    for (QScreen *s : QGuiApplication::screens())
        if (screens.contains(s->name()))
            corners << s->geometry().topLeft();
    return corners;
}

void PlasmaDesktop::press(const QString &screen, int x, int y)
{
    if (fromPlasma(*this))
        emit pressed(screen, QPointF(x, y));
}

void PlasmaDesktop::release(const QString &screen, int x, int y)
{
    if (fromPlasma(*this))
        emit released(screen, QPointF(x, y));
}
```

- [ ] **Step 6: the bus name** — in `src/main.cpp`, right after `quitOnSignals(app);` add (and `#include <QDBusConnection>` at the top):

```cpp
    // A name the desktop's wallpaper plugin can find WallFlux by -- and
    // watch, to give the desktop back if WallFlux goes. Taken after the
    // single-copy lock, so only the copy that runs ever holds it.
    if (!QDBusConnection::sessionBus().registerService(QStringLiteral("cz.invisigoth.WallFlux")))
        qWarning("wallflux: cannot take the name cz.invisigoth.WallFlux on the session bus");
```

- [ ] **Step 7: Run the tests**: `cmake --build build && ctest --test-dir build -R plasmadesktop --output-on-failure` → PASS (7 tests). Then the whole suite.

- [ ] **Step 8: Commit** (`src/plasmadesktop.*`, `src/kwinscript.h`, `src/main.cpp`, `CMakeLists.txt`, `tests/tst_plasmadesktop.cpp`).

---

### Task 3: `Clicks` — a mouse event into a surface, and the layer

**Files:**
- Create: `src/clicks.h`, `src/clicks.cpp`
- Modify: `src/desktop.h`, `src/desktop.cpp` (`asWallpaper(window, underIcons)`, `setUnderIcons(window, on)`)
- Modify: `CMakeLists.txt` (sources; test)
- Test: `tests/tst_clicks.cpp`

**Interfaces:**
- Produces: QML singleton `Clicks` with `Q_INVOKABLE void press(QQuickWindow *w, QPointF at)`, `release(QQuickWindow *w, QPointF at)`, `move(QQuickWindow *w, QPointF at)` — a move while that window's button is down carries `Qt::LeftButton`.
- Produces: `Desktop.asWallpaper(window, underIcons)` (`LayerBackground` when true, `LayerBottom` when false) and `Desktop.setUnderIcons(window, on)` changing it on a shown surface.

- [ ] **Step 1: Write the failing test** (`tests/tst_clicks.cpp`) — a window that the compositor gives no input still gets them:

```cpp
// SPDX-License-Identifier: GPL-3.0-or-later
#include "clicks.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QTest>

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
                width: 200; height: 100; visible: true
                flags: Qt.FramelessWindowHint | Qt.WindowTransparentForInput
                property int clicks: 0
                property bool hovered: area.containsMouse
                property bool heldWhileMoving: false
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: parent.clicks++
                    onPositionChanged: if (pressed) parent.heldWhileMoving = true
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
```

CMake (after `plasmadesktop`):

```cmake
    qt_add_executable(tst_clicks
        tests/tst_clicks.cpp
        src/clicks.cpp
    )
    target_include_directories(tst_clicks PRIVATE src)
    target_link_libraries(tst_clicks PRIVATE Qt6::Quick Qt6::Qml Qt6::Test)
    add_test(NAME clicks COMMAND tst_clicks)
    set_tests_properties(clicks PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
```

and `src/clicks.h` / `src/clicks.cpp` into the module's `SOURCES`.

- [ ] **Step 2: Run to see it fail**: `cmake --build build` → `clicks.h` missing.

- [ ] **Step 3: `src/clicks.h` and `src/clicks.cpp`**

```cpp
// clicks.h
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
/// A wallpaper's surface takes no input from the compositor, and must not
/// -- a click on the desktop is Plasma's. Under the icons, Plasma's
/// wallpaper plugin passes a left click on the empty desktop back to
/// WallFlux, and this puts it into the surface's window as Qt's own
/// event, which the window hands to the web page like any other. Measured:
/// a page's `onclick` fires, and `:hover` follows a run of moves.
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
```

```cpp
// clicks.cpp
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
         m_held == window ? Qt::LeftButton : Qt::NoButton);
}
```

- [ ] **Step 4: Run**: `ctest --test-dir build -R clicks --output-on-failure` → PASS.

- [ ] **Step 5: the layer** — `src/desktop.h`: change the declaration to `Q_INVOKABLE bool asWallpaper(QQuickWindow *window, bool underIcons = false);` and add

```cpp
    /// Under Plasma's icons a surface lies in the background layer, below
    /// Plasma's desktop window, which a KWin script keeps above it; else in
    /// the bottom layer, above that window (see the comment in asWallpaper).
    Q_INVOKABLE void setUnderIcons(QQuickWindow *window, bool underIcons);
```

`src/desktop.cpp`: in `asWallpaper`, replace `layer->setLayer(Layer::LayerBottom);` with `layer->setLayer(underIcons ? Layer::LayerBackground : Layer::LayerBottom);` and add to its comment: "Under the icons it is the background layer instead, so that Plasma's desktop -- made transparent by WallFlux's Plasma wallpaper -- lies above it." Then

```cpp
void Desktop::setUnderIcons(QQuickWindow *window, bool underIcons)
{
    if (LayerShellQt::Window *layer = window ? LayerShellQt::Window::get(window) : nullptr)
        layer->setLayer(underIcons ? LayerShellQt::Window::LayerBackground
                                   : LayerShellQt::Window::LayerBottom);
}
```

- [ ] **Step 6: Check that the layer changes on a shown surface** (LayerShellQt sends `set_layer` on a live surface only with protocol v2+; measure, do not assume): build, run `QT_FORCE_STDERR_LOGGING=1 ./build/wallflux` with a wallpaper playing, call `Desktop.setUnderIcons` both ways from a temporary `Component.onCompleted` or via Task 4's wiring, and print KWin's stacking order with the script in the spec's experiment (`workspace.stackingOrder`, `layer` of the `wallflux` window: 0 under, 1 not). **If the layer does not change live**, make the mode take effect for surfaces made after it changes and say so in Task 4's Settings row ("from the next wallpaper") — record the finding in CLAUDE.md Traps.

- [ ] **Step 7: Commit** (`src/clicks.*`, `src/desktop.*`, `CMakeLists.txt`, `tests/tst_clicks.cpp`).

---

### Task 4: QML — the mode, the screens drawn on, the clicks, Off without black

**Files:**
- Modify: `qml/Picker.qml` (`underIcons` property and its `remembered` alias)
- Modify: `qml/SettingsView.qml` (the switch, Settings › Performance/Display, after "Follow the mouse")
- Modify: `qml/Main.qml` (mode, `setDrawing`, routing clicks and moves, Pointer binding)
- Modify: `qml/Display.qml` (`surfaceOn(name)`, `handingBack`, delayed clear)
- Modify: `qml/WallpaperSurface.qml` (`underIcons` property → `Desktop`)
- Modify: `i18n/wallflux_cs.ts`

**Interfaces:**
- Consumes: `PlasmaDesktop` (Task 2), `Clicks`, `Desktop.asWallpaper(window, underIcons)`, `Desktop.setUnderIcons` (Task 3).

- [ ] **Step 1: Picker.qml** — beside `property bool mouse: true`:

```qml
    /// On Plasma: the desktop's icons above the wallpaper, and a click on
    /// the empty desktop into a web wallpaper. Off is the program as it was.
    property bool underIcons: true
```

and in `remembered`: `property alias underIcons: picker.underIcons`.

- [ ] **Step 2: SettingsView.qml** — after the "Follow the mouse" `Setting`:

```qml
                Setting {
                    home: 2
                    title: qsTr("Icons above the wallpaper")
                    applies: PlasmaDesktop.available
                    about: qsTr("Plasma's icons, folders and widgets stay on top, and a click on "
                                + "the empty desktop reaches a web wallpaper. While no wallpaper "
                                + "plays, Plasma shows its own.")

                    Toggle {
                        value: view.picker.underIcons
                        onChanged: (to) => view.picker.underIcons = to
                    }
                }
```

- [ ] **Step 3: Display.qml** — the surface on a screen, and Off that waits for Plasma:

```qml
    /// The surface drawing on the screen of this connector name, or null.
    function surfaceOn(name: string): WallpaperSurface {
        for (let i = 0; i < surfaces.count; ++i) {
            const s = surfaces.objectAt(i) as WallpaperSurface;
            if (s && s.onScreen && s.onScreen.name === name)
                return s;
        }
        return null;
    }

    /// Under the icons, Off first gives Plasma its own wallpaper back and
    /// only then stops drawing: stopped at once, the desktop is black until
    /// Plasma's picture has loaded. True while that is happening.
    property bool handingBack: false
    /// Set by Main.qml: whether this display's screens are under the icons.
    property bool underIcons: false

    Timer {
        id: clearWhenPlasmaIsBack
        interval: 1000
        onTriggered: { display.handingBack = false; shown.clear(); }
    }
```

Change `clear()` to:

```qml
    function clear() {
        const midway = display.arriving !== "";
        display.arriving = "";
        playlist.stop();
        if (display.underIcons && display.playing && !midway) {
            display.handingBack = true;
            clearWhenPlasmaIsBack.restart();
            return;
        }
        shown.clear();
        if (midway)
            display.swapNow();
    }
```

and at the top of `select(id)`: `clearWhenPlasmaIsBack.stop(); display.handingBack = false;`. In the surfaces `Instantiator` delegate add `underIcons: display.underIcons`.

- [ ] **Step 4: WallpaperSurface.qml** — add `property bool underIcons: false`; in `Component.onCompleted` call `Desktop.asWallpaper(surface, surface.underIcons);`; add `onUnderIconsChanged: Desktop.setUnderIcons(surface, surface.underIcons)`.

- [ ] **Step 5: Main.qml** — the mode and what is drawn:

```qml
    /// Plasma's icons above the wallpaper: asked for, and possible here.
    readonly property bool underIcons: picker.underIcons && PlasmaDesktop.available

    /// The screens a wallpaper is drawn on now, by connector name.
    readonly property var drawnOn: root.displays
        .filter(d => d.connected && d.playing && !d.stopped && !d.handingBack)
        .flatMap(d => d.screens.map(s => s.name))

    Binding { target: PlasmaDesktop; property: "active"; value: root.underIcons }
    onDrawnOnChanged: PlasmaDesktop.setDrawing(root.drawnOn)
    onUnderIconsChanged: PlasmaDesktop.setDrawing(root.drawnOn)
```

Give both kinds of `Display` (the `clone` one and the `perMonitor` delegate) `underIcons: root.underIcons`.

The click routing — a click on a mirrored screen goes to the first surface, scaled, and turned back where the mirror is flipped:

```qml
    /// Where a point on a screen lands on the surface that works the
    /// wallpaper out: itself, or the first one when this screen mirrors it.
    function webTarget(name, at) {
        const d = root.displayOn(name);
        if (!d || !d.showingWeb || d.covered)
            return null;
        const here = d.surfaceOn(name);
        const first = d.firstSurface();
        if (!here || !first)
            return null;
        if (here === first)
            return { window: first, at: at };
        let x = at.x * first.width / here.width;
        if (here.flipped)
            x = first.width - x;
        return { window: first, at: Qt.point(x, at.y * first.height / here.height) };
    }

    Connections {
        target: PlasmaDesktop
        function onPressed(screen, at) {
            const t = root.webTarget(screen, at);
            if (t) Clicks.press(t.window, t.at);
        }
        function onReleased(screen, at) {
            const t = root.webTarget(screen, at);
            if (t) Clicks.release(t.window, t.at);
        }
    }

    // A web wallpaper under the icons follows the pointer, which is what its
    // :hover needs -- the pointer as KWin tells it, in desktop coordinates.
    Connections {
        target: Pointer
        enabled: root.underIcons
        function onPositionChanged() {
            if (!Pointer.known)
                return;
            const s = Application.screens.find(s => Pointer.position.x >= s.virtualX
                && Pointer.position.x < s.virtualX + s.width
                && Pointer.position.y >= s.virtualY && Pointer.position.y < s.virtualY + s.height);
            if (!s)
                return;
            const t = root.webTarget(s.name, Qt.point(Pointer.position.x - s.virtualX,
                                                      Pointer.position.y - s.virtualY));
            if (t) Clicks.move(t.window, t.at);
        }
    }
```

And widen the `Pointer.watching` binding:

```qml
        value: (picker.mouse && root.displays.some(d => d.connected && d.showingScene && !d.covered))
               || (root.underIcons && root.displays.some(d => d.connected && d.showingWeb && !d.covered))
```

- [ ] **Step 6: Translations**: `cmake --build build --target update_translations`; Czech for the two new strings: "Ikony nad tapetou" and "Ikony, složky a widgety Plasmy zůstanou nahoře a klik na prázdnou plochu dojde do webové tapety. Když žádná tapeta nehraje, ukazuje Plasma svou vlastní."

- [ ] **Step 7: Checks**: `cmake --build build && ctest --test-dir build --output-on-failure`; `/usr/lib/qt6/bin/qmllint -I build/ qml/*.qml` — nothing new.

- [ ] **Step 8: Commit** (the QML files and the catalogue).

---

### Task 5: On the desktop — measured, then shown to the user

No new code unless a check fails; fixes go into the task they belong to, with a test where one can reach them.

- [ ] **Step 1: Run the build, not the package** (memory: test the binary you built). Plugin linked from the checkout as in Task 1 Step 5; quit the installed WallFlux (tray → Quit), then `QT_FORCE_STDERR_LOGGING=1 QT_LOGGING_RULES="wallflux.*=true" ./build/wallflux --show > /tmp/.../run.log 2>&1 &`. Check `ps -o pid,lstart,cmd -p $(pgrep -x wallflux)` is `./build/wallflux`.

- [ ] **Step 2: Measure, without the user**, each with KWin's stacking order and a screenshot (minimise windows with a KWin script, `spectacle -b -n -f -o`):
  1. A scene playing → desktop plugin `cz.invisigoth.wallflux`, Plasma's window `opacity` 0.99 and above ours, icons over the scene.
  2. Off from the tray → within ~1 s plugin back to `org.kde.image`, opacity 1.0 after it, no frame of black (screenshot at 0.3 s and 1.2 s after Off).
  3. Settings switch off while playing → plugin back, opacity 1.0, our surface `layer` 1 again (or the documented fallback of Task 3 Step 6).
  4. `kill -9` WallFlux while playing → plugin back within ~2 s by itself.
  5. Quit from the tray while playing → plugin back, opacity 1.0.
  6. Stargate (1795132779) playing → `Clicks` reach it: log a `pressed` in `wallflux.plasma` when the user clicks (next step).

- [ ] **Step 3: The user, in the VM** — ask them to: see icons and the Trash above a scene; double-click HOME (opens), right-click a file (its menu), right-click the empty desktop (desktop menu), drag a rubber band; play Stargate and click a symbol, choose a glyph, open and close the iris, see the hover; Off in the footer → their own wallpaper; the switch in Settings off and on. Write down what they saw.

- [ ] **Step 4: CLAUDE.md** — What works today (a bullet "The wallpaper under Plasma's icons"); Layout (`src/plasmadesktop.*`, `src/clicks.*`, `plasma/cz.invisigoth.wallflux/`, `tests/tst_plasmadesktop.cpp`, `tests/tst_clicks.cpp`); Decisions: "The tray icon is the whole interface" gains the plugin as the one exception, asked for on 1 December; Known limitation: replaced by what is still true (other compositors unaffected; a plugin missing after `pacman -R` *and* a hard power-off leaves the desktop black); Traps: the opaque region of a window born opaque and the 0.99 blend; 0.99 over Plasma's own picture shows what is below; `workspace.constrain` for the order; plasmashell caches a plugin's QML until restarted, and its start limit; Show Desktop hides layer-shell windows that are not desktops; a missing wallpaper plugin is a black desktop. CHANGELOG.md under Unreleased.

- [ ] **Step 5: Commit** (`CLAUDE.md`, `CHANGELOG.md`, any fixes). Tell the user it is ready for a release whenever they want one, and that the real machine (several monitors, the slideshow) is the next check. Remove the experiment's `~/.local/share/plasma/wallpapers/org.wallflux.pokus` and the checkout symlink only once a package with the plugin is installed.
