// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QHORIZONINPUT_H
#define QHORIZONINPUT_H

#include <QtCore/qbasictimer.h>
#include <QtCore/qhash.h>
#include <QtCore/qobject.h>
#include <QtCore/qpoint.h>
#include <QtCore/qpointer.h>

#include <switch.h>

QT_BEGIN_NAMESPACE

class QPointingDevice;
class QWindow;
class QHorizonCompositor;

// Reads the touch screen and the controllers once per frame and turns them
// into Qt events: touches into touch events (which Qt also turns into mouse
// presses for widgets that do not take touch), buttons into keys, the right
// stick into wheel scrolling. The same tick runs the applet loop (HOME,
// sleep, exit requests) and presents the compositor's frame.
class QHorizonInput : public QObject
{
public:
    explicit QHorizonInput(QHorizonCompositor *compositor);
    ~QHorizonInput() override;

    void start();

protected:
    void timerEvent(QTimerEvent *event) override;

private:
    void pollTouch();
    void pollButtons();
    void pollSticks();
    QWindow *keyTarget() const;

    QHorizonCompositor *m_compositor;
    QBasicTimer m_timer;
    PadState m_pad = {};
    QPointingDevice *m_touchDevice = nullptr;
    QHash<int, QPointF> m_touches; // finger id -> last position
    QPointer<QWindow> m_touchWindow;
    int m_wheelRemainder = 0;
};

QT_END_NAMESPACE

#endif
