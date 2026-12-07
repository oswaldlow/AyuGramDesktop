// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qhorizonintegration.h"
#include "qhorizoncompositor.h"
#include "qhorizonfontdatabase.h"
#include "qhorizoninput.h"
#include "qhorizoninputcontext.h"

#include <QtGui/private/qguiapplication_p.h>
#include <QtGui/private/qunixeventdispatcher_qpa_p.h>
#include <QtGui/qscreen.h>
#include <QtGui/qwindow.h>
#include <qpa/qwindowsysteminterface.h>

#include <switch.h>

#include <cstdlib>

QT_BEGIN_NAMESPACE

namespace {
QHorizonIntegration *g_instance = nullptr;

QHorizonCompositor *compositor()
{
    return g_instance ? g_instance->compositor() : nullptr;
}

bool takesNoFocus(const QWindow *window)
{
    return window->flags().testFlag(Qt::WindowDoesNotAcceptFocus);
}

bool isPopupLike(const QWindow *window)
{
    const Qt::WindowType type = window->type();
    return type == Qt::Popup || type == Qt::ToolTip || type == Qt::SplashScreen
        || type == Qt::Drawer;
}
} // namespace

// ── Windows ─────────────────────────────────────────────────────────────────

QHorizonWindow::QHorizonWindow(QWindow *window)
    : QPlatformWindow(window)
{
    QPlatformWindow::setGeometry(window->geometry());
}

QHorizonWindow::~QHorizonWindow()
{
    if (QHorizonCompositor *c = compositor())
        c->hide(this);
}

// Ordinary top-level windows fill the screen: there is no window manager to
// move or resize them, and one app owns the whole display anyway. Dialogs,
// menus and tooltips keep their size and are kept on the screen.
bool QHorizonWindow::isTopLevelFullScreen() const
{
    const QWindow *w = window();
    if (w->parent() || w->transientParent())
        return false;
    const Qt::WindowType type = w->type();
    return type == Qt::Window || type == Qt::Widget;
}

void QHorizonWindow::setGeometry(const QRect &requested)
{
    const QRect screen(0, 0, QHorizonScreen::Width, QHorizonScreen::Height);
    QRect rect = requested;
    if (!window()->parent()) {
        if (isTopLevelFullScreen()) {
            QHorizonIntegration *integration = QHorizonIntegration::instance();
            rect = integration && integration->screen()
                ? integration->screen()->availableGeometry()
                : screen;
        } else {
            rect.setSize(rect.size().boundedTo(screen.size()));
            if (rect.right() > screen.right())
                rect.moveRight(screen.right());
            if (rect.bottom() > screen.bottom())
                rect.moveBottom(screen.bottom());
            if (rect.left() < 0)
                rect.moveLeft(0);
            if (rect.top() < 0)
                rect.moveTop(0);
        }
    }
    QPlatformWindow::setGeometry(rect);
    QWindowSystemInterface::handleGeometryChange(window(), rect);
    if (m_visible)
        QWindowSystemInterface::handleExposeEvent(window(), QRect(QPoint(), rect.size()));
    if (QHorizonCompositor *c = compositor())
        c->scheduleFrame();
}

void QHorizonWindow::setVisible(bool visible)
{
    if (visible == m_visible)
        return;
    m_visible = visible;
    QHorizonCompositor *c = compositor();
    if (visible) {
        // Apply the full-screen rule before the first paint.
        setGeometry(window()->geometry());
        if (c)
            c->show(this);
        QWindowSystemInterface::handleExposeEvent(window(), QRect(QPoint(), geometry().size()));
        if (!isPopupLike(window()) && !takesNoFocus(window()))
            requestActivateWindow();
    } else {
        if (c)
            c->hide(this);
        QWindowSystemInterface::handleExposeEvent(window(), QRegion());
        if (QGuiApplication::focusWindow() == window() && c) {
            if (QWindow *next = c->topWindow())
                QWindowSystemInterface::handleFocusWindowChanged(next, Qt::ActiveWindowFocusReason);
        }
    }
}

void QHorizonWindow::raise()
{
    if (QHorizonCompositor *c = compositor())
        c->raise(this);
}

void QHorizonWindow::lower()
{
    if (QHorizonCompositor *c = compositor())
        c->lower(this);
}

void QHorizonWindow::requestActivateWindow()
{
    if (takesNoFocus(window()))
        return;
    QWindowSystemInterface::handleFocusWindowChanged(window(), Qt::ActiveWindowFocusReason);
}

// ── Backing stores ──────────────────────────────────────────────────────────

QHorizonBackingStore::QHorizonBackingStore(QWindow *window)
    : QPlatformBackingStore(window)
{
    if (QHorizonCompositor *c = compositor())
        c->setBackingStore(window, this);
}

QHorizonBackingStore::~QHorizonBackingStore()
{
    if (QHorizonCompositor *c = compositor())
        c->removeBackingStore(this);
}

void QHorizonBackingStore::flush(QWindow *, const QRegion &, const QPoint &)
{
    if (QHorizonCompositor *c = compositor())
        c->scheduleFrame();
}

void QHorizonBackingStore::resize(const QSize &size, const QRegion &)
{
    if (m_image.size() != size)
        m_image = QImage(size, QImage::Format_ARGB32_Premultiplied);
}

// ── Integration ─────────────────────────────────────────────────────────────

QHorizonIntegration::QHorizonIntegration(const QStringList &)
{
    g_instance = this;
}

QHorizonIntegration::~QHorizonIntegration()
{
    m_input.reset();
    if (m_screen)
        QWindowSystemInterface::handleScreenRemoved(m_screen);
    m_compositor.reset();
    plExit();
    g_instance = nullptr;
}

void QHorizonIntegration::destroy()
{
    qInfo("horizon: shutting down");
    m_input.reset();
    m_inputContext.reset();
    if (m_compositor)
        m_compositor->close();
    QPlatformIntegration::destroy();
}

QHorizonIntegration *QHorizonIntegration::instance()
{
    return g_instance;
}

void QHorizonIntegration::initialize()
{
    plInitialize(PlServiceType_User);

    m_compositor = std::make_unique<QHorizonCompositor>();
    m_compositor->open();
    // If the app exits without destroying QGuiApplication (exit(), a
    // fatal error), the framebuffer still has to go back.
    static bool registered = false;
    if (!registered) {
        registered = true;
        std::atexit([] {
            if (g_instance && g_instance->compositor())
                g_instance->compositor()->close();
        });
    }

    m_screen = new QHorizonScreen;
    QWindowSystemInterface::handleScreenAdded(m_screen, true);

    m_inputContext = std::make_unique<QHorizonInputContext>();

    m_input = std::make_unique<QHorizonInput>(m_compositor.get());
    m_input->start();
}

bool QHorizonIntegration::hasCapability(Capability cap) const
{
    switch (cap) {
    case ThreadedPixmaps:
    case MultipleWindows:
    case NonFullScreenWindows:
    case ForeignWindows:
        return cap != ForeignWindows;
    default:
        return QPlatformIntegration::hasCapability(cap);
    }
}

QPlatformWindow *QHorizonIntegration::createPlatformWindow(QWindow *window) const
{
    return new QHorizonWindow(window);
}

QPlatformBackingStore *QHorizonIntegration::createPlatformBackingStore(QWindow *window) const
{
    return new QHorizonBackingStore(window);
}

QAbstractEventDispatcher *QHorizonIntegration::createEventDispatcher() const
{
    return new QUnixEventDispatcherQPA;
}

QPlatformFontDatabase *QHorizonIntegration::fontDatabase() const
{
    if (!m_fontDatabase)
        m_fontDatabase = std::make_unique<QHorizonFontDatabase>();
    return m_fontDatabase.get();
}

QPlatformInputContext *QHorizonIntegration::inputContext() const
{
    return m_inputContext.get();
}

void QHorizonIntegration::setKeyboardHeight(int height)
{
    if (!m_screen)
        return;
    m_screen->setReservedBottom(height);
    if (QScreen *screen = m_screen->screen()) {
        QWindowSystemInterface::handleScreenGeometryChange(screen, m_screen->geometry(),
                                                           m_screen->availableGeometry());
    }
    // Re-apply the full-screen rule to every top-level window.
    const auto windows = QGuiApplication::topLevelWindows();
    for (QWindow *window : windows) {
        if (auto *platform = static_cast<QHorizonWindow *>(window->handle())) {
            if (platform->isTopLevelFullScreen())
                platform->setGeometry(window->geometry());
        }
    }
    if (m_compositor)
        m_compositor->scheduleFrame();
}

QStringList QHorizonIntegration::themeNames() const
{
    return { QStringLiteral("horizon") };
}

QT_END_NAMESPACE
