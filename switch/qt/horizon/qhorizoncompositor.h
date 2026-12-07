// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QHORIZONCOMPOSITOR_H
#define QHORIZONCOMPOSITOR_H

#include <QtCore/qhash.h>
#include <QtCore/qlist.h>
#include <QtCore/qpoint.h>

#include <switch.h>

QT_BEGIN_NAMESPACE

class QWindow;
class QHorizonWindow;
class QHorizonBackingStore;

// There is one layer on the console, so every top-level window is drawn into
// the framebuffer here, bottom to top, the way a window system would.
class QHorizonCompositor
{
public:
    QHorizonCompositor();
    ~QHorizonCompositor();

    bool open();
    // Gives the framebuffer back to the display and the GPU. It must happen
    // before the process exits: memory left mapped to the GPU is unusable
    // for the next homebrew hbloader runs in the same process.
    void close();

    void show(QHorizonWindow *window);
    void hide(QHorizonWindow *window);
    void raise(QHorizonWindow *window);
    void lower(QHorizonWindow *window);

    void setBackingStore(QWindow *window, QHorizonBackingStore *store);
    void removeBackingStore(QHorizonBackingStore *store);

    void scheduleFrame() { m_dirty = true; }
    // Draws a frame if anything changed. Called once per input tick, so the
    // console's vsync paces it.
    void present();

    QWindow *windowAt(const QPoint &screenPos) const;
    // The topmost window that is not always-on-top (the app's own).
    QWindow *topAppWindow() const;
    QWindow *topWindow() const;

private:
    void keepOnTopWindowsOnTop();

    QList<QHorizonWindow *> m_stack; // bottom to top
    QHash<QWindow *, QHorizonBackingStore *> m_stores;
    Framebuffer m_fb = {};
    bool m_open = false;
    bool m_dirty = true;
};

QT_END_NAMESPACE

#endif
