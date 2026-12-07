// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QHORIZONINTEGRATION_H
#define QHORIZONINTEGRATION_H

#include <qpa/qplatformintegration.h>
#include <qpa/qplatformscreen.h>
#include <qpa/qplatformwindow.h>
#include <qpa/qplatformbackingstore.h>

#include <QtGui/qimage.h>

#include <memory>

QT_BEGIN_NAMESPACE

class QHorizonCompositor;
class QHorizonInput;
class QHorizonFontDatabase;
class QHorizonInputContext;

// The console's panel: 1280x720 in handheld mode, and the same framebuffer
// scaled by the dock in TV mode.
class QHorizonScreen : public QPlatformScreen
{
public:
    static constexpr int Width = 1280;
    static constexpr int Height = 720;

    QRect geometry() const override { return QRect(0, 0, Width, Height); }
    QRect availableGeometry() const override { return QRect(0, 0, Width, Height - m_reserved); }
    void setReservedBottom(int pixels) { m_reserved = pixels; }
    int depth() const override { return 32; }
    QImage::Format format() const override { return QImage::Format_ARGB32_Premultiplied; }
    // 6.2" 16:9 panel.
    QSizeF physicalSize() const override { return QSizeF(137.0, 77.0); }
    QDpi logicalDpi() const override { return QDpi(96, 96); }
    qreal refreshRate() const override { return 60; }
    QString name() const override { return QStringLiteral("Switch"); }
    QPlatformCursor *cursor() const override { return nullptr; }

private:
    int m_reserved = 0;
};

class QHorizonWindow : public QPlatformWindow
{
public:
    explicit QHorizonWindow(QWindow *window);
    ~QHorizonWindow() override;

    void setGeometry(const QRect &rect) override;
    void setVisible(bool visible) override;
    void raise() override;
    void lower() override;
    void requestActivateWindow() override;
    void propagateSizeHints() override {}
    WId winId() const override { return WId(this); }
    bool isExposed() const override { return m_visible; }

    bool isTopLevelFullScreen() const;

private:
    bool m_visible = false;
};

class QHorizonBackingStore : public QPlatformBackingStore
{
public:
    explicit QHorizonBackingStore(QWindow *window);
    ~QHorizonBackingStore() override;

    QPaintDevice *paintDevice() override { return &m_image; }
    void flush(QWindow *window, const QRegion &region, const QPoint &offset) override;
    void resize(const QSize &size, const QRegion &staticContents) override;
    QImage toImage() const override { return m_image; }

    const QImage &image() const { return m_image; }

private:
    QImage m_image;
};

class QHorizonIntegration : public QPlatformIntegration
{
public:
    explicit QHorizonIntegration(const QStringList &params);
    ~QHorizonIntegration() override;

    static QHorizonIntegration *instance();

    void initialize() override;
    void destroy() override;
    bool hasCapability(Capability cap) const override;

    QPlatformWindow *createPlatformWindow(QWindow *window) const override;
    QPlatformBackingStore *createPlatformBackingStore(QWindow *window) const override;
    QAbstractEventDispatcher *createEventDispatcher() const override;
    QPlatformFontDatabase *fontDatabase() const override;
    QPlatformInputContext *inputContext() const override;

    // The on-screen keyboard's height; full-screen windows shrink above it.
    void setKeyboardHeight(int height);
    QHorizonInputContext *horizonInputContext() const { return m_inputContext.get(); }

    QStringList themeNames() const override;

    QHorizonCompositor *compositor() const { return m_compositor.get(); }
    QHorizonScreen *screen() const { return m_screen; }

private:
    QHorizonScreen *m_screen = nullptr;
    std::unique_ptr<QHorizonCompositor> m_compositor;
    std::unique_ptr<QHorizonInput> m_input;
    mutable std::unique_ptr<QHorizonFontDatabase> m_fontDatabase;
    std::unique_ptr<QHorizonInputContext> m_inputContext;
};

QT_END_NAMESPACE

#endif
