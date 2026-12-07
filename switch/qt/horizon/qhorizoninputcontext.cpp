// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qhorizoninputcontext.h"
#include "qhorizonintegration.h"
#include "qhorizonkeyboard.h"

#include <QtCore/qcoreapplication.h>
#include <QtGui/qevent.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qtextformat.h>
#include <QtGui/qwindow.h>
#include <qpa/qwindowsysteminterface.h>

QT_BEGIN_NAMESPACE

QHorizonInputContext::QHorizonInputContext() = default;

QHorizonInputContext::~QHorizonInputContext() = default;

void QHorizonInputContext::ensureKeyboard()
{
    if (!m_keyboard)
        m_keyboard = std::make_unique<QHorizonKeyboard>(this);
}

bool QHorizonInputContext::focusTakesText() const
{
    QObject *focus = m_focus.data();
    if (!focus)
        return false;
    QInputMethodQueryEvent query(Qt::ImEnabled);
    QCoreApplication::sendEvent(focus, &query);
    return query.value(Qt::ImEnabled).toBool();
}

void QHorizonInputContext::setFocusObject(QObject *object)
{
    if (object == m_focus)
        return;
    // Whatever was being composed belongs to the field that is losing focus.
    if (m_keyboard && m_keyboard->composing())
        m_keyboard->commitComposition();
    m_focus = object;
    // A text field taking focus brings the keyboard up; anything else puts it
    // away. (Focus moving to the keyboard itself cannot happen: it never
    // accepts focus.)
    setPanelVisible(focusTakesText());
}

void QHorizonInputContext::update(Qt::InputMethodQueries queries)
{
    if ((queries & Qt::ImEnabled) && m_visible && !focusTakesText())
        setPanelVisible(false);
}

void QHorizonInputContext::reset()
{
    // Qt resets when the field changes under the composition (text set from
    // code, focus moving): the composition is dropped without events.
    if (m_keyboard)
        m_keyboard->cancelComposition();
}

void QHorizonInputContext::commit()
{
    if (m_keyboard)
        m_keyboard->commitComposition();
}

void QHorizonInputContext::showInputPanel()
{
    if (focusTakesText())
        setPanelVisible(true);
}

void QHorizonInputContext::hideInputPanel()
{
    setPanelVisible(false);
}

bool QHorizonInputContext::isInputPanelVisible() const
{
    return m_visible;
}

QRectF QHorizonInputContext::keyboardRect() const
{
    if (!m_visible)
        return QRectF();
    return QRectF(0, QHorizonScreen::Height - QHorizonKeyboard::Height, QHorizonScreen::Width,
                  QHorizonKeyboard::Height);
}

void QHorizonInputContext::setPanelVisible(bool visible)
{
    if (visible == m_visible)
        return;
    m_visible = visible;
    if (visible) {
        ensureKeyboard();
        m_keyboard->setGeometry(0, QHorizonScreen::Height - QHorizonKeyboard::Height,
                                QHorizonScreen::Width, QHorizonKeyboard::Height);
        m_keyboard->show();
        m_keyboard->raise();
    } else if (m_keyboard) {
        m_keyboard->hide();
    }
    // The app's windows give the keyboard its strip of the screen, so the
    // field being typed into stays visible above it.
    if (QHorizonIntegration *integration = QHorizonIntegration::instance())
        integration->setKeyboardHeight(visible ? QHorizonKeyboard::Height : 0);
    emitInputPanelVisibleChanged();
    emitKeyboardRectChanged();
}

void QHorizonInputContext::sendCommit(const QString &text)
{
    QObject *focus = m_focus.data();
    if (!focus)
        return;
    QInputMethodEvent event;
    event.setCommitString(text);
    QCoreApplication::sendEvent(focus, &event);
}

void QHorizonInputContext::sendPreedit(const QString &text)
{
    QObject *focus = m_focus.data();
    if (!focus)
        return;
    QList<QInputMethodEvent::Attribute> attributes;
    if (!text.isEmpty()) {
        QTextCharFormat format;
        format.setFontUnderline(true);
        attributes << QInputMethodEvent::Attribute(QInputMethodEvent::TextFormat, 0,
                                                   int(text.size()), format);
    }
    attributes << QInputMethodEvent::Attribute(QInputMethodEvent::Cursor, int(text.size()), 1,
                                               QVariant());
    QInputMethodEvent event(text, attributes);
    QCoreApplication::sendEvent(focus, &event);
}

void QHorizonInputContext::sendKey(int key, const QString &text)
{
    QWindow *window = QGuiApplication::focusWindow();
    if (!window)
        return;
    QWindowSystemInterface::handleKeyEvent<QWindowSystemInterface::SynchronousDelivery>(
        window, QEvent::KeyPress, key, Qt::NoModifier, text);
    QWindowSystemInterface::handleKeyEvent<QWindowSystemInterface::SynchronousDelivery>(
        window, QEvent::KeyRelease, key, Qt::NoModifier, text);
}

QT_END_NAMESPACE
