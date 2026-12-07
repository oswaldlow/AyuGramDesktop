// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qhorizoncompositor.h"
#include "qhorizonintegration.h"

#include <QtGui/qpainter.h>
#include <QtGui/qwindow.h>

#include <algorithm>

QT_BEGIN_NAMESPACE

QHorizonCompositor::QHorizonCompositor() = default;

QHorizonCompositor::~QHorizonCompositor()
{
    close();
}

void QHorizonCompositor::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_stack.clear();
    m_stores.clear();
    framebufferClose(&m_fb);
}

bool QHorizonCompositor::open()
{
    NWindow *win = nwindowGetDefault();
    // BGRA in memory is QImage::Format_ARGB32 on a little-endian CPU, so
    // windows are drawn straight into the framebuffer without a conversion.
    if (R_FAILED(framebufferCreate(&m_fb, win, QHorizonScreen::Width, QHorizonScreen::Height,
                                   PIXEL_FORMAT_BGRA_8888, 2))) {
        qWarning("QHorizonCompositor: framebufferCreate failed");
        return false;
    }
    framebufferMakeLinear(&m_fb);
    m_open = true;
    return true;
}

void QHorizonCompositor::keepOnTopWindowsOnTop()
{
    std::stable_partition(m_stack.begin(), m_stack.end(), [](QHorizonWindow *w) {
        return !w->window()->flags().testFlag(Qt::WindowStaysOnTopHint);
    });
}

void QHorizonCompositor::show(QHorizonWindow *window)
{
    m_stack.removeAll(window);
    m_stack.append(window);
    keepOnTopWindowsOnTop();
    m_dirty = true;
}

void QHorizonCompositor::hide(QHorizonWindow *window)
{
    m_stack.removeAll(window);
    m_dirty = true;
}

void QHorizonCompositor::raise(QHorizonWindow *window)
{
    if (m_stack.removeAll(window))
        m_stack.append(window);
    keepOnTopWindowsOnTop();
    m_dirty = true;
}

void QHorizonCompositor::lower(QHorizonWindow *window)
{
    if (m_stack.removeAll(window))
        m_stack.prepend(window);
    m_dirty = true;
}

void QHorizonCompositor::setBackingStore(QWindow *window, QHorizonBackingStore *store)
{
    m_stores.insert(window, store);
    m_dirty = true;
}

void QHorizonCompositor::removeBackingStore(QHorizonBackingStore *store)
{
    for (auto it = m_stores.begin(); it != m_stores.end();) {
        if (it.value() == store)
            it = m_stores.erase(it);
        else
            ++it;
    }
    m_dirty = true;
}

void QHorizonCompositor::present()
{
    if (!m_open || !m_dirty)
        return;
    m_dirty = false;

    u32 stride = 0;
    auto *pixels = static_cast<uchar *>(framebufferBegin(&m_fb, &stride));
    QImage target(pixels, QHorizonScreen::Width, QHorizonScreen::Height, int(stride),
                  QImage::Format_ARGB32_Premultiplied);
    const QRect screenRect(0, 0, QHorizonScreen::Width, QHorizonScreen::Height);

    QPainter painter(&target);
    bool covered = false;
    for (QHorizonWindow *w : std::as_const(m_stack)) {
        QHorizonBackingStore *store = m_stores.value(w->window());
        if (!store || store->image().isNull())
            continue;
        const QRect rect = w->geometry();
        if (!covered) {
            if (rect.contains(screenRect)) {
                // The bottom window covers the screen: a straight copy, no
                // blending and no clear.
                painter.setCompositionMode(QPainter::CompositionMode_Source);
            } else {
                painter.setCompositionMode(QPainter::CompositionMode_Source);
                painter.fillRect(screenRect, Qt::black);
                painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
            }
            covered = true;
        } else {
            painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        }
        painter.drawImage(rect.topLeft(), store->image(), QRect(QPoint(), rect.size()));
    }
    if (!covered)
        painter.fillRect(screenRect, Qt::black);
    painter.end();

    framebufferEnd(&m_fb);
}

QWindow *QHorizonCompositor::windowAt(const QPoint &pos) const
{
    for (auto it = m_stack.crbegin(); it != m_stack.crend(); ++it) {
        if ((*it)->geometry().contains(pos))
            return (*it)->window();
    }
    return nullptr;
}

QWindow *QHorizonCompositor::topAppWindow() const
{
    for (auto it = m_stack.crbegin(); it != m_stack.crend(); ++it) {
        if (!(*it)->window()->flags().testFlag(Qt::WindowStaysOnTopHint))
            return (*it)->window();
    }
    return nullptr;
}

QWindow *QHorizonCompositor::topWindow() const
{
    return m_stack.isEmpty() ? nullptr : m_stack.last()->window();
}

QT_END_NAMESPACE
