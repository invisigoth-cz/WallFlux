// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "compatibility.h"
#include "wallpapercore.h"
#include "webguard.h"


#include <QApplication>
#include <QDBusConnection>
#include <QDir>
#include <QDirIterator>
#include <QFontDatabase>
#include <QIcon>
#include <QFileInfo>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QQmlApplicationEngine>
#include <QQmlNetworkAccessManagerFactory>
#include <QQuickWindow>
#include <QLoggingCategory>
#include <QStandardPaths>
#include <QtWebEngineQuick>
#include <algorithm>
#include <QQuickWebEngineProfile>
#include <QSocketNotifier>

#include <csignal>
#include <sys/socket.h>
#include <unistd.h>

namespace {

/// What QML fetches pictures with, with somewhere to keep them.
///
/// QML's own keeps nothing: every workshop preview is fetched again every
/// time it is shown, and the workshop answers fifty pictures at a time --
/// so turning back a page, or coming back to the tab, meant the whole lot
/// over the network again. Steam says a preview is good for a week
/// (`Cache-Control: max-age=604800`, read off the response), which is
/// exactly what a cache on the disk is for.
class CachingNetwork : public QQmlNetworkAccessManagerFactory
{
public:
    QNetworkAccessManager *create(QObject *parent) override
    {
        auto *network = new QNetworkAccessManager(parent);
        auto *cache = new QNetworkDiskCache(network);
        cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                                 + QStringLiteral("/previews"));
        // A preview is some twenty kilobytes at the size the cards ask for,
        // so this is room for thousands of them and still nothing much on
        // a disk. Qt throws the oldest out when it fills.
        cache->setMaximumCacheSize(200 * 1024 * 1024);
        network->setCache(cache);
        return network;
    }
};

/// The two ends of the line a signal is passed down: the handler writes
/// to the first, and the event loop hears the second.
int signalLine[2] = {-1, -1};

void heard(int)
{
    // Only what is safe inside a signal handler: one byte down a socket.
    const char one = 1;
    [[maybe_unused]] const ssize_t written = ::write(signalLine[0], &one, 1);
}

/// Ends the program the way Quit does when it is told to by a signal --
/// a logout, `systemctl stop`, the `pkill` an update ends the old copy
/// with. Left to the default, a signal ended it on the spot: no destructor
/// ran, so the KWin scripts it had loaded were left running in KWin and
/// their files in /tmp, twenty of them in one afternoon of tests
/// (1 December). Qt's own way: a socket pair and a notifier, since a
/// handler may not touch Qt.
void quitOnSignals(QCoreApplication &app)
{
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, signalLine) != 0) {
        qWarning("wallflux: no line for signals; a signal will end WallFlux untidily");
        return;
    }
    auto *notifier = new QSocketNotifier(signalLine[1], QSocketNotifier::Read, &app);
    QObject::connect(notifier, &QSocketNotifier::activated, &app, [notifier] {
        notifier->setEnabled(false);
        char one;
        [[maybe_unused]] const ssize_t read = ::read(signalLine[1], &one, 1);
        QCoreApplication::quit();
    });
    struct sigaction action = {};
    action.sa_handler = heard;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;
    for (const int which : {SIGTERM, SIGINT, SIGHUP})
        ::sigaction(which, &action, nullptr);
}

} // namespace

int main(int argc, char *argv[])
{
    // A game overlay has no business in a wallpaper, and MangoHud brings the
    // program down: ffmpeg 9, which QtMultimedia opens a Vulkan device with,
    // creates its queues with a flag, vkGetDeviceQueue answers null for such
    // a queue, and MangoHud 0.8.4 uses the answer unchecked. A session with
    // MANGOHUD=1 for its games loads it here as well. Said before anything
    // starts a thread, since the environment is not safe to change after.
    qputenv("DISABLE_MANGOHUD", "1");

    // Chromium wants a shared OpenGL context that exists before any window
    // does. Called after QGuiApplication is built, this aborts at startup
    // instead of failing quietly, so it stays ahead of everything of Qt's.
    QtWebEngineQuick::initialize();

    // Scene wallpapers are drawn with OpenGL into the scene graph's own
    // context, so the scene graph has to be OpenGL. It already is on the
    // machine this was written on; said out loud, because Qt is free to pick
    // Vulkan elsewhere, and the scenes would then draw nothing at all.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    // Every screen after the first shows the first one's picture, which is a
    // texture of another window's context; only contexts that share can read
    // each other's. QtWebEngine no longer asks for this itself -- measured:
    // without it the two windows were in different share groups and the
    // second screen read whatever its own texture of that number held.
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);

    // A wallpaper is somebody else's JavaScript, and its console is its own
    // business: one of the three here reports a WebGL complaint several
    // hundred times a minute and would otherwise bury everything we say.
    // Set before the application is built, so QT_LOGGING_RULES still wins
    // and `QT_LOGGING_RULES=js=true` brings the messages back for anyone
    // debugging a wallpaper.
    QLoggingCategory::setFilterRules(QStringLiteral("js=false"));

    // Started by Compatibility to try the library out, unseen and unheard:
    // a program of its own, so that a wallpaper that brings it down brings
    // down nothing else.
    if (argc > 1 && qstrcmp(argv[1], "--grade") == 0)
        return Compatibility::grade(argc, argv);

    // QApplication rather than QGuiApplication: the tray icon and its menu
    // are Qt Widgets' (Tray), which need it.
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("wallflux"));
    // Read in QML as `Application.version`, which is what the footer's
    // About icon says when it is hovered.
    app.setApplicationVersion(QStringLiteral(WALLFLUX_VERSION));
    app.setOrganizationName(QStringLiteral("WallFlux"));
    // KWin reads the desktop file name to decide what the window is; a
    // wallpaper that claims to be an ordinary application gets treated as one.
    app.setDesktopFileName(QStringLiteral("wallflux"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("wallflux"), QIcon(QStringLiteral(":/icons/wallflux.svg"))));

    // Every icon the window and the tray ask the theme for, carried in the
    // binary for a desktop whose theme lacks it: Qt looks here only after
    // the theme and its parents have nothing. Breeze has them all, but
    // Adwaita lacks 24 of them, and Steam's own logo comes from the Steam
    // package -- a clean system without Steam showed empty buttons. Breeze's
    // drawings (LGPL-3.0-or-later), and for "steam" a neutral globe.
    QIcon::setFallbackSearchPaths({QStringLiteral(":/icons/fallback")});

    // The typefaces Settings > Appearance offers, out of the binary. The
    // desktop's own is the default and needs nothing loading.
    for (QDirIterator font(QStringLiteral(":/fonts"), {QStringLiteral("*.ttf")}); font.hasNext();) {
        if (QFontDatabase::addApplicationFont(font.next()) < 0)
            qWarning("could not load the typeface %s", qPrintable(font.filePath()));
    }

    // One wallpaper to a session. Starting at login means the program is
    // usually already running by the time somebody starts it again by hand,
    // and two copies is two videos drawn over each other and two lots of
    // sound coming out of the speakers.
    //
    // The runtime directory is per-user and emptied at logout, which is the
    // lifetime this lock wants. Where a system has none, a temporary file
    // named after the user does the same job.
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    const QString place = runtime.isEmpty()
                              ? QDir::tempPath() + QStringLiteral("/wallflux-")
                                    + qEnvironmentVariable("USER", QStringLiteral("user"))
                              : runtime + QStringLiteral("/wallflux");
    QLockFile running(place + QStringLiteral(".lock"));
    // Where the copy that is running listens for the next one. Started again
    // from the menu, WallFlux shows the window of the copy already running --
    // which is the only way to reach it with the tray icon switched off.
    const QString door = place + QStringLiteral(".socket");
    if (!running.tryLock()) {
        // Not a failure: the wallpaper this copy was asked for is on the
        // screen already, put there by the copy that got here first.
        QLocalSocket knock;
        knock.connectToServer(door);
        if (knock.waitForConnected(1000)) {
            knock.write("show\n");
            knock.waitForBytesWritten(1000);
        }
        qWarning("wallflux: another copy is already running; asked it to show its window");
        return 0;
    }

    // WallpaperCore declares itself a singleton of the WallFlux QML module,
    // so there is nothing to register here: the engine builds it when the QML
    // first asks for `Wallpapers`, and it scans the Steam folders as it is
    // built.
    // Before the engine, so it is still there when the engine goes: the
    // engine is handed the factory and does not take it over.
    CachingNetwork network;

    QQuickWebEngineProfile::defaultProfile()->setUrlRequestInterceptor(new WallpaperFilesOnly(&app));

    QQmlApplicationEngine engine;
    engine.setNetworkAccessManagerFactory(&network);

    // Without this the program would sit there with no window and no reason
    // given when the QML fails to load.
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("WallFlux", "Main");

    if (engine.rootObjects().isEmpty()) {
        qWarning("wallflux: the QML did not load");
        return 1;
    }

    // No window is shown from here any more. A wallpaper is a layer-shell
    // surface and a layer-shell surface belongs to one screen, so there is
    // one window per screen and they come and go with the monitors --
    // which only QML is in a position to notice. `Desktop::asWallpaper()`
    // is what used to be written out below, called by each window while it
    // is still hidden, for the same reason it was done before `show()`:
    // a surface that has reached the compositor cannot be made into a
    // layer-shell one afterwards.

    QLocalServer::removeServer(door);
    QLocalServer listening;
    // The runtime folder is the user's alone already; said here as well,
    // so the door does not depend on it.
    listening.setSocketOptions(QLocalServer::UserAccessOption);
    if (!listening.listen(door))
        qWarning("wallflux: cannot listen for a second start: %s", qPrintable(listening.errorString()));
    QObject *root = engine.rootObjects().constFirst();
    QObject::connect(&listening, &QLocalServer::newConnection, &listening, [&listening, root] {
        while (QLocalSocket *knock = listening.nextPendingConnection()) {
            QObject::connect(knock, &QLocalSocket::disconnected, knock, &QObject::deleteLater);
            QMetaObject::invokeMethod(root, "showPicker");
        }
    });
    // Started again by an update, which is somebody's click: the window is
    // what they were looking at, so it is what they get back.
    if (app.arguments().contains(QStringLiteral("--show")))
        QMetaObject::invokeMethod(root, "showPicker", Qt::QueuedConnection);

    quitOnSignals(app);

    // A name the desktop's wallpaper plugin can find WallFlux by -- and
    // watch, to give the desktop back if WallFlux goes. Taken after the
    // single-copy lock, so only the copy that runs ever holds it.
    if (!QDBusConnection::sessionBus().registerService(QStringLiteral("cz.invisigoth.WallFlux")))
        qWarning("wallflux: cannot take the name cz.invisigoth.WallFlux on the session bus");

    return app.exec();
}
