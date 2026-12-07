// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QHORIZONINPUTCONTEXT_H
#define QHORIZONINPUTCONTEXT_H

#include <qpa/qplatforminputcontext.h>
#include <QtCore/qpointer.h>

#include <memory>

QT_BEGIN_NAMESPACE

class QHorizonKeyboard;

// Qt's side of the on-screen keyboard: shows it when a text field takes
// focus, hides it when focus leaves, and delivers what is typed to the
// focused object as input-method events (preedit while composing, a commit
// string when a word is chosen) or as keys (Backspace, Enter).
class QHorizonInputContext : public QPlatformInputContext
{
public:
    QHorizonInputContext();
    ~QHorizonInputContext() override;

    bool isValid() const override { return true; }
    void setFocusObject(QObject *object) override;
    void update(Qt::InputMethodQueries queries) override;
    void reset() override;
    void commit() override;
    void showInputPanel() override;
    void hideInputPanel() override;
    bool isInputPanelVisible() const override;
    QRectF keyboardRect() const override;

    // From the keyboard.
    void sendCommit(const QString &text);
    void sendPreedit(const QString &text);
    void sendKey(int key, const QString &text = QString());

    QHorizonKeyboard *keyboard() const { return m_keyboard.get(); }
    bool focusTakesText() const;

private:
    void ensureKeyboard();
    void setPanelVisible(bool visible);

    std::unique_ptr<QHorizonKeyboard> m_keyboard;
    QPointer<QObject> m_focus;
    bool m_visible = false;
};

QT_END_NAMESPACE

#endif
