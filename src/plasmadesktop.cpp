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

QString PlasmaDesktop::kwinScript(qint64 pid, const QStringList &blended)
{
    QStringList quoted;
    for (const QString &s : blended)
        quoted << u'"' + s + u'"';
    // `constrain` holds whatever activates what afterwards: a click on the
    // desktop raises Plasma's window, a surface made later would come up
    // above it. Measured: after a surface was made again and after
    // plasmashell restarted, both on windowAdded.
    //
    // Only the wallpaper's surfaces, which KWin calls desktop windows. The
    // library's window has the same pid, and held under Plasma's desktop it
    // was seen through it and took no click at all (2 December, the user);
    // anything of ours that is not a surface is let go of, in case it was
    // held before.
    return QStringLiteral(R"JS(
var ours = %1;
var blended = [%2];
function plasmaDesktop(w) { return w.desktopWindow && w.resourceClass === "plasmashell"; }
function wallpaper(w) { return w.pid === ours && w.desktopWindow; }
function otherOfOurs(w) { return w.pid === ours && !w.desktopWindow; }
function arrange() {
    var all = workspace.stackingOrder;
    var plasma = all.filter(plasmaDesktop), mine = all.filter(wallpaper), rest = all.filter(otherOfOurs);
    for (var i = 0; i < plasma.length; ++i) {
        var p = plasma[i];
        p.opacity = p.output && blended.indexOf(p.output.name) >= 0 ? 0.99 : 1.0;
        for (var j = 0; j < mine.length; ++j)
            workspace.constrain(mine[j], p);
        for (var k = 0; k < rest.length; ++k)
            workspace.unconstrain(rest[k], p);
    }
}
workspace.windowAdded.connect(function (w) { if (plasmaDesktop(w) || w.pid === ours) arrange(); });
arrange();
)JS")
        .arg(pid)
        .arg(quoted.join(u','));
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
    const bool plugin = !QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                QStringLiteral("plasma/wallpapers/%1/metadata.json")
                                                    .arg(QLatin1StringView(Plugin)))
                             .isEmpty();
    m_available = plasma && plugin;
    qCInfo(lcPlasma) << "the wallpaper under Plasma's icons:" << (m_available ? "possible" : "not here")
                     << "-- plasmashell" << plasma << "plugin" << plugin;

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
    if (active)
        apply();
    else
        handBackAll();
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
        // Blended first: our plugin in an unblended window is black.
        blend(m_blended + gained);
        runInPlasma(takeOverScript(cornersOf(gained)));
    }
    if (!lost.isEmpty()) {
        runInPlasma(handBackScript(cornersOf(lost)));
        m_settle.start();
    }
}

void PlasmaDesktop::handBackAll()
{
    m_settle.stop();
    if (!m_drawing.isEmpty()) {
        qCInfo(lcPlasma) << "Plasma's own wallpaper back on" << m_drawing;
        runInPlasma(handBackScript(cornersOf(m_drawing)));
    }
    m_drawing.clear();
    if (!m_blended.isEmpty()) {
        // Unloading the script leaves what it set; one last run sets 1.0.
        m_blended.clear();
        m_kwin.load(kwinScript(QCoreApplication::applicationPid(), {}));
    }
    m_kwin.unload();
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
