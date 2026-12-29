// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "plasmadesktop.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>
#include <QStandardPaths>

Q_LOGGING_CATEGORY(lcPlasma, "wallflux.plasma")

namespace {

constexpr auto Plugin = "cz.invisigoth.wallflux";
constexpr auto ObjectPath = "/PlasmaDesktop";
// Plasma's own picture takes a moment to load once it is put back; until it
// has, the desktop window has nothing in it, and unblended that is black
// (measured on the VM).
constexpr int HandBackMs = 800;
// A surface under an opaque window is not asked for frames by KWin, so it
// shows whatever it last drew -- after being moved under, an empty frame,
// black. Blended, the window is no longer opaque to KWin and the surface
// is drawn again; this long is a few of the 15 frames a second a wallpaper
// draws, so that what shows when our plugin comes is the wallpaper.
// Measured as a black blink, seen by the user, when both came at once.
constexpr int TakeOverMs = 300;
// Switched on, how long our plugin has to load in Plasma's desktop, hidden
// behind the wallpaper, before the wallpaper goes under it.
constexpr int GoUnderMs = 500;

QString cornersJs(const QList<QPoint> &corners)
{
    QStringList each;
    for (const QPoint &c : corners)
        each << QStringLiteral("[%1,%2]").arg(c.x()).arg(c.y());
    return u'[' + each.join(u',') + u']';
}

QString forEachDesktopOn(const QList<QPoint> &corners, const QString &body)
{
    // Every activity's desktop on that screen, not just the current one, so
    // switching activities does not find a desktop left behind.
    return QStringLiteral("var corners = %1;\n"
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
    // Already ours -- left so by a WallFlux that did not end tidily -- is
    // left alone, or `Previous` would come to name ourselves.
    return forEachDesktopOn(corners, QStringLiteral("  if (d.wallpaperPlugin === '%1') return;\n"
                                                    "  d.writeConfig('Previous', d.wallpaperPlugin);\n"
                                                    "  d.wallpaperPlugin = '%1';\n")
                                         .arg(QLatin1StringView(Plugin)));
}

QString PlasmaDesktop::handBackScript(const QList<QPoint> &corners)
{
    return forEachDesktopOn(
        corners, QStringLiteral("  if (d.wallpaperPlugin !== '%1') return;\n"
                                "  var previous = d.readConfig('Previous');\n"
                                "  d.wallpaperPlugin = previous && previous !== '%1' ? previous : 'org.kde.image';\n")
                     .arg(QLatin1StringView(Plugin)));
}

QString PlasmaDesktop::kwinScript(qint64 pid, const QStringList &blended, bool under)
{
    QStringList quoted;
    for (const QString &s : blended)
        quoted << u'"' + s + u'"';
    // Our surfaces and Plasma's desktop are in the same layer, the
    // background, and which is above is said here: under, the wallpaper is
    // below Plasma's desktop and its icons; not under, above it, which is
    // what WallFlux always did. Said rather than moved between layers: a
    // surface can only change layer by being hidden and shown again, and
    // in between Plasma's own wallpaper was seen (2 December, the user).
    //
    // `constrain` holds whatever activates what afterwards -- a click on the
    // desktop raises Plasma's window, a surface made later would come up
    // above it. Measured both ways round: after a click on the desktop, a
    // surface made again and plasmashell restarted (windowAdded).
    //
    // Only the wallpaper's surfaces, which KWin calls desktop windows. The
    // library's window has the same pid, and held under Plasma's desktop it
    // was seen through it and took no click at all (2 December, the user);
    // anything of ours that is not a surface is let go of, in case it was
    // held before.
    return QStringLiteral(R"JS(
var ours = %1;
var blended = [%2];
var under = %3;
function plasmaDesktop(w) { return w.desktopWindow && w.resourceClass === "plasmashell"; }
function wallpaper(w) { return w.pid === ours && w.desktopWindow; }
function otherOfOurs(w) { return w.pid === ours && !w.desktopWindow; }
function arrange() {
    var all = workspace.stackingOrder;
    var plasma = all.filter(plasmaDesktop), mine = all.filter(wallpaper), rest = all.filter(otherOfOurs);
    for (var i = 0; i < plasma.length; ++i) {
        var p = plasma[i];
        p.opacity = p.output && blended.indexOf(p.output.name) >= 0 ? 0.99 : 1.0;
        for (var j = 0; j < mine.length; ++j) {
            if (under) {
                workspace.unconstrain(p, mine[j]);
                workspace.constrain(mine[j], p);
            } else {
                workspace.unconstrain(mine[j], p);
                workspace.constrain(p, mine[j]);
            }
        }
        for (var k = 0; k < rest.length; ++k)
            workspace.unconstrain(rest[k], p);
    }
}
workspace.windowAdded.connect(function (w) { if (plasmaDesktop(w) || w.pid === ours) arrange(); });
arrange();
)JS")
        .arg(pid)
        .arg(quoted.join(u','))
        .arg(under ? QStringLiteral("true") : QStringLiteral("false"));
}

PlasmaDesktop::PlasmaDesktop(QObject *parent)
    : QObject(parent)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(HandBackMs);
    connect(&m_settle, &QTimer::timeout, this, [this] { blend(m_drawing); });
    m_takeOver.setSingleShot(true);
    m_takeOver.setInterval(TakeOverMs);
    connect(&m_takeOver, &QTimer::timeout, this, [this] {
        if (!m_pending.isEmpty())
            runInPlasma(takeOverScript(cornersOf(m_pending)));
        m_pending.clear();
    });
    m_goUnder.setSingleShot(true);
    m_goUnder.setInterval(GoUnderMs);
    connect(&m_goUnder, &QTimer::timeout, this, [this] {
        m_under = true;
        arrange();
    });

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    if (!bus.registerObject(QLatin1StringView(ObjectPath), this, QDBusConnection::ExportAllSlots))
        qCWarning(lcPlasma) << "cannot answer on the session bus:" << bus.lastError().message();

    const bool plasma = bus.interface()->isServiceRegistered(QStringLiteral("org.kde.plasmashell"));
    const bool plugin = !QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                QStringLiteral("plasma/wallpapers/%1/metadata.json")
                                                    .arg(QLatin1StringView(Plugin)))
                             .isEmpty();
    m_available = plasma && plugin;
    qCInfo(lcPlasma) << "the wallpaper under Plasma's icons:" << (m_available ? "possible" : "not here")
                     << "-- plasmashell" << plasma << "plugin" << plugin;
    // Our surfaces are in Plasma's layer wherever this is possible, so they
    // are held above Plasma's desktop from the start, until they go under.
    arrange();

    connect(qApp, &QCoreApplication::aboutToQuit, this, &PlasmaDesktop::handBackAll);
}

PlasmaDesktop::~PlasmaDesktop() = default;

void PlasmaDesktop::setActive(bool active)
{
    active = active && m_available;
    if (active == m_active)
        return;
    m_active = active;
    // QML may say what is drawn before it says the mode is on, or after;
    // the list is kept either way and applied here.
    if (active) {
        // Our plugin goes on while the wallpaper is still above Plasma's
        // desktop and hides it; the wallpaper goes under once it has.
        apply();
        m_goUnder.start();
    } else {
        // The other way round: the wallpaper above first, then Plasma's
        // own back underneath it, where it is not seen being put back.
        m_goUnder.stop();
        m_under = false;
        arrange();
        m_takeOver.stop();
        m_settle.stop();
        m_pending.clear();
        if (!m_drawing.isEmpty())
            runInPlasma(handBackScript(cornersOf(m_drawing)));
        m_drawing.clear();
        blend({});
    }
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
    for (const QString &s : std::as_const(m_drawing))
        if (!wanted.contains(s))
            lost << s;
    if (gained.isEmpty() && lost.isEmpty())
        return;
    m_drawing = wanted;
    qCInfo(lcPlasma) << "under the icons on" << m_drawing << "-- now" << gained << "and not"
                     << lost;

    if (!gained.isEmpty()) {
        // Blended first: our plugin in an unblended window is black, and a
        // surface under an unblended window is not drawn (TakeOverMs). Not
        // under yet, the wallpaper hides Plasma's desktop and there is
        // nothing to wait for.
        blend(m_blended + gained);
        if (m_under) {
            m_pending += gained;
            m_takeOver.start();
        } else {
            runInPlasma(takeOverScript(cornersOf(gained)));
        }
    }
    if (!lost.isEmpty()) {
        for (const QString &s : std::as_const(lost))
            m_pending.removeAll(s);
        runInPlasma(handBackScript(cornersOf(lost)));
        m_settle.start();
    }
}

void PlasmaDesktop::handBackAll()
{
    // For good: at a logout the screens go while this quits, and what is
    // drawn is said once more.
    m_active = false;
    m_settle.stop();
    m_takeOver.stop();
    m_goUnder.stop();
    m_pending.clear();
    if (!m_drawing.isEmpty()) {
        qCInfo(lcPlasma) << "Plasma's own wallpaper back on" << m_drawing;
        runInPlasma(handBackScript(cornersOf(m_drawing)));
    }
    m_drawing.clear();
    if (m_available) {
        // Unloading the script leaves what it set; one last run sets 1.0.
        m_blended.clear();
        m_under = false;
        arrange();
        m_kwin.unload();
    }
}

void PlasmaDesktop::blend(const QStringList &screens)
{
    m_blended = screens;
    m_blended.removeDuplicates();
    arrange();
}

void PlasmaDesktop::arrange()
{
    if (m_available)
        m_kwin.load(kwinScript(QCoreApplication::applicationPid(), m_blended, m_under));
}

void PlasmaDesktop::runInPlasma(const QString &script)
{
    QDBusInterface shell(QStringLiteral("org.kde.plasmashell"), QStringLiteral("/PlasmaShell"),
                         QStringLiteral("org.kde.PlasmaShell"), QDBusConnection::sessionBus());
    if (!shell.isValid()) {
        qCWarning(lcPlasma) << "no plasmashell to change the wallpaper in";
        return;
    }
    const QDBusMessage reply = shell.call(QStringLiteral("evaluateScript"), script);
    if (reply.type() == QDBusMessage::ErrorMessage)
        qCWarning(lcPlasma) << "plasmashell would not run the script:" << reply.errorMessage();
}

QList<QPoint> PlasmaDesktop::cornersOf(const QStringList &screens)
{
    QList<QPoint> corners;
    const QList<QScreen *> all = QGuiApplication::screens();
    for (QScreen *s : all)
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

void PlasmaDesktop::loaded(const QString &screen)
{
    if (!fromPlasma(*this) || m_drawing.contains(screen))
        return;
    // Left in Plasma's settings by a WallFlux that could not take it away:
    // at a logout plasmashell may be gone first, and after a power cut
    // nobody was asked. The plugin hands back by itself only where WallFlux
    // is not running, and at a login the two come up together.
    qCInfo(lcPlasma) << "nothing is drawn on" << screen << "-- Plasma's own wallpaper back";
    runInPlasma(handBackScript(cornersOf({screen})));
}
