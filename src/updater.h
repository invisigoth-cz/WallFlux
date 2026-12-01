// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#pragma once

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QObject>
#include <QQmlEngine>
#include <QUrl>

/// Whether a newer WallFlux has been released.
///
/// Asked of GitHub's releases, without a key: the newest release's tag.
/// Installing it is `install.sh`'s, the same line WallFlux was installed
/// with: `install()` runs it in Konsole on a click, where it asks once and
/// for the password once, and starts the new WallFlux at the end. And the
/// other way: `uninstall()` takes it off again, in Konsole too.
///
/// Says what is happening as a `State` and never as a sentence: see the
/// trap about a sentence built in C++ being built once.
class Updater : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Updater)
    QML_SINGLETON

public:
    enum State { Idle, Checking, Current, Available, Failed };
    Q_ENUM(State)

    Q_PROPERTY(State state READ state NOTIFY changed)
    /// The newest release's number, without the `v`.
    Q_PROPERTY(QString latest READ latest NOTIFY changed)
    /// What the release says about itself, in Markdown.
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QUrl page READ page NOTIFY changed)
    /// What went wrong, as the network said it.
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    /// The line that installs the newest release, for a terminal.
    Q_PROPERTY(QString command READ command CONSTANT)

    explicit Updater(QObject *parent = nullptr);

    State state() const { return m_state; }
    QString latest() const { return m_latest; }
    QString notes() const { return m_notes; }
    QUrl page() const { return m_page; }
    QString detail() const { return m_detail; }

    static QString command();

    Q_INVOKABLE void check();
    /// Asks again if a quarter of an hour has gone since it last asked, or
    /// it never has: what the window does each time it opens (the user's
    /// fifteen minutes, 1 December). A WallFlux started at login runs for
    /// days, and asked once it never heard of a release that came out after
    /// it started; and GitHub's answer to a question with no key can be
    /// minutes behind a release (1 December: 0.48.0 named the newest two
    /// minutes after 0.48.1 was out). Four questions an hour at most, of
    /// the sixty GitHub allows without a key.
    Q_INVOKABLE void checkIfDue();

    /// Runs `command()` in Konsole, which stays open at the end until a key
    /// is pressed. False if Konsole could not be started.
    Q_INVOKABLE bool install();

    /// The line that takes WallFlux off this computer: the package through
    /// pacman, which asks first and wants the password, and only once that
    /// has worked the running WallFlux quit and -- with `everything` -- its
    /// settings, playlists, profiles, cache and starting at login deleted.
    /// The wallpapers are Steam's and stay. Deleted after the program has
    /// gone, which writes its settings as it quits.
    static QString uninstallCommand(bool everything);

    /// Runs `uninstallCommand(everything)` in Konsole, as `install()` runs
    /// the update. False if Konsole could not be started.
    Q_INVOKABLE bool uninstall(bool everything);

    /// The removal line for a terminal, with everything or without.
    Q_INVOKABLE static QString uninstallLine(bool everything) { return uninstallCommand(everything); }

    /// Whether `candidate` is a later version than `current`, number by
    /// number: 0.10.0 is later than 0.9.0, which as text it is not.
    static bool newer(const QString &candidate, const QString &current);

signals:
    void changed();

private:
    void set(State state, const QString &detail = {});
    /// Runs `line` in Konsole, left open at the end until a key is pressed,
    /// in a scope of its own so it outlives the WallFlux it may end.
    static bool inTerminal(const QString &line);

    QNetworkAccessManager m_network;
    QElapsedTimer m_asked;
    State m_state = Idle;
    QString m_latest;
    QString m_notes;
    QUrl m_page;
    QString m_detail;
};
