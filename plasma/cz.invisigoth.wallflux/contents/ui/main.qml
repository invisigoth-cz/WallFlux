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
// the desktop gets its previous wallpaper back, by way of KWin
// (handback.js), so that it is never left black.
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

    // At login this plugin may load before WallFlux, and nothing plays at
    // WallFlux's start, so handing back is right then too. Where WallFlux
    // is up already, or comes up within the grace, it is told below.
    readonly property bool gone: !wallflux.registered

    Timer {
        id: handBack
        // A moment's grace: the watcher may say "not there" before it has
        // asked the bus.
        interval: 1500
        running: root.gone
        onTriggered: if (!wallflux.registered) root.askKWinToHandBack()
    }

    // WallFlux there: it may be drawing nothing here, when this was left on
    // the desktop from the last login -- only WallFlux knows, and it hands
    // the desktop back then. A moment later, when this screen has its name.
    Timer {
        interval: 200
        running: wallflux.registered
        onTriggered: DBus.SessionBus.asyncCall({
            service: root.service, path: "/PlasmaDesktop",
            iface: "cz.invisigoth.WallFlux.PlasmaDesktop", member: "loaded",
            arguments: [new DBus.string(root.Screen.name)],
            signature: "(s)"
        })
    }

    function kwin(member, args, then) {
        DBus.SessionBus.asyncCall({
            service: "org.kde.KWin", path: "/Scripting", iface: "org.kde.kwin.Scripting",
            member: member, arguments: args,
            signature: "(" + args.map(() => "s").join("") + ")"
        }, () => then && then(), error => console.warn("WallFlux:", member, error.message));
    }

    // Not plasmashell: see handback.js. Unloaded first, every time, because
    // KWin given a name it already has runs nothing (CLAUDE.md); and the
    // script WallFlux left blending the desktop goes with it.
    function askKWinToHandBack() {
        const file = String(Qt.resolvedUrl("../handback.js")).replace(/^file:\/\//, "");
        root.kwin("unloadScript", [new DBus.string("wallflux-under-icons")], () =>
            root.kwin("unloadScript", [new DBus.string("wallflux-handback")], () =>
                root.kwin("loadScript", [new DBus.string(file), new DBus.string("wallflux-handback")], () =>
                    root.kwin("start", []))));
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
            id: pointer
            acceptedButtons: Qt.LeftButton
            property bool passing: false
            onActiveChanged: {
                const p = pointer.point.scenePosition;
                if (pointer.active) {
                    pointer.passing = wallflux.registered && root.onEmptyDesktop(p.x, p.y);
                    if (pointer.passing)
                        root.tell("press", p);
                } else if (pointer.passing) {
                    pointer.passing = false;
                    root.tell("release", p);
                }
            }
        }
    }
}
