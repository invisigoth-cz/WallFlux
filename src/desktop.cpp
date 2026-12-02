// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 invisigoth
// With the Steamworks SDK linking exception; see LICENSE-EXCEPTION.

#include "desktop.h"

#include <LayerShellQt/Window>

#include <QLoggingCategory>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QPointer>
#include <QQuickWindow>
#include <QRunnable>
#include <QTimer>
#include <QScreen>

#include <malloc.h>

Q_LOGGING_CATEGORY(lcDesktop, "wallflux.desktop")

Desktop::Desktop(QObject *parent)
    : QObject(parent)
{
}

bool Desktop::asWallpaper(QQuickWindow *window, bool underIcons)
{
    if (!window)
        return false;

    LayerShellQt::Window *layer = LayerShellQt::Window::get(window);
    if (!layer) {
        qCInfo(lcDesktop) << "no layer shell here; the window stays an ordinary one";
        return false;
    }

    using Layer = LayerShellQt::Window;

    // Bottom rather than background. Plasma draws its own desktop --
    // wallpaper, icons and widgets -- into a background-layer surface of
    // its own, and clicking the desktop raises that surface above ours
    // within the same layer, which took the wallpaper off the screen.
    // Layers are a fixed order the compositor will not reshuffle, and
    // bottom is still below every ordinary window.
    //
    // Under the icons it is the background layer after all, and now below
    // Plasma's desktop on purpose: WallFlux's Plasma wallpaper makes that
    // window transparent, and a KWin script holds it above ours however it
    // is activated (PlasmaDesktop).
    layer->setLayer(underIcons ? Layer::LayerBackground : Layer::LayerBottom);

    // Anchored to all four edges, which is what makes the compositor give
    // it the whole screen.
    layer->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorBottom
                                     | Layer::AnchorLeft | Layer::AnchorRight));

    // A wallpaper reserves no space of its own and never takes the
    // keyboard, so panels keep their room and focus never lands here.
    layer->setExclusiveZone(-1);
    layer->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
    layer->setActivateOnShow(false);

    // The compositor reads the scope as the surface's role; KWin sees this
    // one as a desktop rather than as a panel.
    layer->setScope(QStringLiteral("desktop"));

    // Named outright. Left to QWindow::screen(), which is read only when the
    // surface is made, every window landed on the screen its position (0,0)
    // falls on -- the first one -- whichever screen QML had given it: on a
    // laptop with a monitor beside it, both surfaces lay on the laptop's.
    layer->setScreen(window->screen());

    qCInfo(lcDesktop) << "wallpaper surface asked for on"
                      << (window->screen() ? window->screen()->name() : QStringLiteral("no screen"));
    return true;
}

void Desktop::setUnderIcons(QQuickWindow *window, bool underIcons)
{
    LayerShellQt::Window *layer = window ? LayerShellQt::Window::get(window) : nullptr;
    if (!layer)
        return;
    const auto wanted = underIcons ? LayerShellQt::Window::LayerBackground
                                   : LayerShellQt::Window::LayerBottom;
    if (layer->layer() == wanted)
        return;
    // A surface already on the screen keeps the layer it was made with:
    // measured, setLayer alone left it where it was. Hidden and shown again
    // it is made anew, and in the layer asked for.
    const bool shown = window->isVisible();
    if (shown)
        window->hide();
    layer->setLayer(wanted);
    if (shown)
        window->show();
    qCInfo(lcDesktop) << "wallpaper surface on"
                      << (window->screen() ? window->screen()->name() : QStringLiteral("no screen"))
                      << (underIcons ? "under Plasma's icons" : "over Plasma's desktop");
}

namespace {

/// One small texture, made and deleted: something for the driver to see
/// after the buffers it is holding have expired. See `letGo`.
class NudgeTheDriver : public QRunnable
{
    void run() override
    {
        QOpenGLContext *context = QOpenGLContext::currentContext();
        if (!context)
            return;
        QOpenGLFunctions *gl = context->functions();
        GLint bound = 0;
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
        GLuint texture = 0;
        gl->glGenTextures(1, &texture);
        gl->glBindTexture(GL_TEXTURE_2D, texture);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        gl->glBindTexture(GL_TEXTURE_2D, GLuint(bound));
        gl->glDeleteTextures(1, &texture);
        // The driver keeps its cache in a bucket per kind of memory and
        // looks only into the bucket of what was just allocated, so one of
        // each kind a buffer can ask for: a page's buffers are not a
        // scene's textures.
        gl->glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &bound);
        for (GLenum usage : {GL_STATIC_DRAW, GL_DYNAMIC_DRAW, GL_STREAM_DRAW}) {
            GLuint buffer = 0;
            gl->glGenBuffers(1, &buffer);
            gl->glBindBuffer(GL_ARRAY_BUFFER, buffer);
            gl->glBufferData(GL_ARRAY_BUFFER, 1 << 20, nullptr, usage);
            gl->glBindBuffer(GL_ARRAY_BUFFER, GLuint(bound));
            gl->glDeleteBuffers(1, &buffer);
        }
        gl->glFinish();
    }
};

} // namespace

void Desktop::letGo(QQuickWindow *window)
{
    if (!window)
        return;
    // Long enough for the scene graph to have dropped what left -- the
    // renderer of a scene goes at the next sync -- and for Mesa's half
    // second to be over.
    QTimer::singleShot(2000, window, [window = QPointer<QQuickWindow>(window)] {
        malloc_trim(0);
        if (!window)
            return;
        window->scheduleRenderJob(new NudgeTheDriver, QQuickWindow::NoStage);
        window->update();
    });
}
