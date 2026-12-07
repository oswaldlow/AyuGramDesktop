// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qhorizoninput.h"
#include "qhorizoncompositor.h"
#include "qhorizonintegration.h"
#include "qhorizoninputcontext.h"
#include "qhorizonkeyboard.h"

#include <QtCore/qcoreapplication.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qpointingdevice.h>
#include <QtGui/qwindow.h>
#include <qpa/qwindowsysteminterface.h>

#include <cmath>

QT_BEGIN_NAMESPACE

namespace {

struct ButtonKey
{
    u64 button;
    int key;
    const char *text;
};

// A is "activate", B is "back": Return and Escape are what Qt's widgets (and
// Telegram Desktop) already understand for those.
constexpr ButtonKey kButtonKeys[] = {
    { HidNpadButton_A, Qt::Key_Return, "\r" },
    { HidNpadButton_B, Qt::Key_Escape, "\x1b" },
    { HidNpadButton_X, Qt::Key_Backspace, "\b" },
    { HidNpadButton_Y, Qt::Key_Space, " " },
    { HidNpadButton_Up, Qt::Key_Up, nullptr },
    { HidNpadButton_Down, Qt::Key_Down, nullptr },
    { HidNpadButton_Left, Qt::Key_Left, nullptr },
    { HidNpadButton_Right, Qt::Key_Right, nullptr },
    { HidNpadButton_L, Qt::Key_PageUp, nullptr },
    { HidNpadButton_R, Qt::Key_PageDown, nullptr },
    { HidNpadButton_ZL, Qt::Key_Backtab, nullptr },
    { HidNpadButton_ZR, Qt::Key_Tab, "\t" },
    { HidNpadButton_Plus, Qt::Key_Menu, nullptr },
    { HidNpadButton_Minus, Qt::Key_Back, nullptr },
};

} // namespace

QHorizonInput::QHorizonInput(QHorizonCompositor *compositor)
    : m_compositor(compositor)
{
}

QHorizonInput::~QHorizonInput() = default;

void QHorizonInput::start()
{
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&m_pad);
    hidInitializeTouchScreen();

    m_touchDevice = new QPointingDevice(QStringLiteral("Switch touch screen"), 1,
                                        QInputDevice::DeviceType::TouchScreen,
                                        QPointingDevice::PointerType::Finger,
                                        QInputDevice::Capability::Position
                                            | QInputDevice::Capability::Area
                                            | QInputDevice::Capability::NormalizedPosition,
                                        10, 0);
    QWindowSystemInterface::registerInputDevice(m_touchDevice);

    m_timer.start(16, Qt::PreciseTimer, this);
}

void QHorizonInput::timerEvent(QTimerEvent *event)
{
    if (event->timerId() != m_timer.timerId())
        return QObject::timerEvent(event);

    if (!appletMainLoop()) {
        QCoreApplication::quit();
        return;
    }
    padUpdate(&m_pad);
    pollTouch();
    pollButtons();
    pollSticks();
    m_compositor->present();
}

QWindow *QHorizonInput::keyTarget() const
{
    if (QWindow *focus = QGuiApplication::focusWindow())
        return focus;
    return m_compositor->topAppWindow();
}

void QHorizonInput::pollTouch()
{
    HidTouchScreenState state = {};
    if (!hidGetTouchScreenStates(&state, 1))
        return;

    QList<QWindowSystemInterface::TouchPoint> points;
    QHash<int, QPointF> current;
    const s32 count = qMin<s32>(state.count, 16);
    for (s32 i = 0; i < count; ++i) {
        const HidTouchState &t = state.touches[i];
        const int id = int(t.finger_id);
        const QPointF pos(t.x, t.y);
        current.insert(id, pos);

        QWindowSystemInterface::TouchPoint tp;
        tp.id = id;
        const auto previous = m_touches.constFind(id);
        if (previous == m_touches.cend())
            tp.state = QEventPoint::State::Pressed;
        else if (*previous != pos)
            tp.state = QEventPoint::State::Updated;
        else
            tp.state = QEventPoint::State::Stationary;
        const qreal w = qMax<qreal>(1, t.diameter_x);
        const qreal h = qMax<qreal>(1, t.diameter_y);
        tp.area = QRectF(pos.x() - w / 2, pos.y() - h / 2, w, h);
        tp.normalPosition = QPointF(pos.x() / QHorizonScreen::Width,
                                    pos.y() / QHorizonScreen::Height);
        tp.pressure = 1;
        points.append(tp);
    }
    for (auto it = m_touches.cbegin(); it != m_touches.cend(); ++it) {
        if (current.contains(it.key()))
            continue;
        QWindowSystemInterface::TouchPoint tp;
        tp.id = it.key();
        tp.state = QEventPoint::State::Released;
        tp.area = QRectF(it.value() - QPointF(0.5, 0.5), QSizeF(1, 1));
        tp.normalPosition = QPointF(it.value().x() / QHorizonScreen::Width,
                                    it.value().y() / QHorizonScreen::Height);
        tp.pressure = 0;
        points.append(tp);
    }

    if (points.isEmpty())
        return;

    // A touch sequence belongs to the window it started in, as on a desktop.
    if (m_touches.isEmpty() || !m_touchWindow) {
        const QPoint first = points.first().area.center().toPoint();
        m_touchWindow = m_compositor->windowAt(first);
        if (!m_touchWindow)
            m_touchWindow = m_compositor->topWindow();
    }
    m_touches = current;

    bool onlyStationary = true;
    for (const auto &p : std::as_const(points))
        onlyStationary &= (p.state == QEventPoint::State::Stationary);
    if (m_touchWindow && !onlyStationary)
        QWindowSystemInterface::handleTouchEvent(m_touchWindow, m_touchDevice, points);
    if (m_touches.isEmpty())
        m_touchWindow = nullptr;
}

void QHorizonInput::pollButtons()
{
    const u64 down = padGetButtonsDown(&m_pad);
    const u64 up = padGetButtonsUp(&m_pad);
    if (!down && !up)
        return;
    QWindow *target = keyTarget();
    if (!target)
        return;
    QHorizonInputContext *ic = QHorizonIntegration::instance()
        ? QHorizonIntegration::instance()->horizonInputContext()
        : nullptr;
    const bool keyboardUp = ic && ic->isInputPanelVisible() && ic->keyboard();
    for (const ButtonKey &b : kButtonKeys) {
        const QString text = b.text ? QString::fromLatin1(b.text) : QString();
        if (keyboardUp) {
            // The on-screen keyboard has the controller while it is shown.
            if ((down & b.button) && ic->keyboard()->handleButton(b.key))
                continue;
            if (up & b.button)
                continue;
        }
        if (down & b.button) {
            QWindowSystemInterface::handleKeyEvent(target, QEvent::KeyPress, b.key,
                                                   Qt::NoModifier, text);
        }
        if (up & b.button) {
            QWindowSystemInterface::handleKeyEvent(target, QEvent::KeyRelease, b.key,
                                                   Qt::NoModifier, text);
        }
    }
}

void QHorizonInput::pollSticks()
{
    // Right stick: scroll whatever is under the last touch, or the window.
    const HidAnalogStickState right = padGetStickPos(&m_pad, 1);
    if (std::abs(right.y) < 6000) {
        m_wheelRemainder = 0;
        return;
    }
    QWindow *target = m_compositor->windowAt(QPoint(QHorizonScreen::Width / 2,
                                                    QHorizonScreen::Height / 2));
    if (!target)
        return;
    // Up on the stick scrolls up, like a wheel turned away; about three
    // notches a second at full tilt.
    const int delta = int(right.y / 32767.0 * 24);
    const QPointF global = target->geometry().center();
    const QPointF local = global - target->geometry().topLeft();
    QWindowSystemInterface::handleWheelEvent(target, local, global, QPoint(0, delta * 2),
                                             QPoint(0, delta));
}

QT_END_NAMESPACE
