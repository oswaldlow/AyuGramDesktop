// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QHORIZONKEYBOARD_H
#define QHORIZONKEYBOARD_H

#include <QtGui/qrasterwindow.h>
#include <QtCore/qlist.h>
#include <QtCore/qrect.h>

#include "ime/input_method.hpp"

QT_BEGIN_NAMESPACE

class QHorizonInputContext;

// The on-screen keyboard: a window of its own along the bottom of the screen,
// drawn with QPainter and used by touch. English, Chinese (Google Pinyin) and
// Japanese (romaji to kana to kanji with SKK-JISYO) — the console's own
// keyboard applet is never used.
class QHorizonKeyboard : public QRasterWindow
{
public:
    static constexpr int Height = 330;

    explicit QHorizonKeyboard(QHorizonInputContext *context);
    ~QHorizonKeyboard() override;

    // Finishes or drops any composition (focus moved, field reset).
    void commitComposition();
    void cancelComposition();
    bool composing() const { return m_ime.composing(); }

    // Controller: the keyboard takes the buttons while it is up.
    bool handleButton(int qtKey);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    enum class KeyKind {
        Char,
        Shift,
        Backspace,
        Space,
        Enter,
        Layer,     // letters <-> symbols
        Language,  // EN -> 中 -> あ
        Hide,
    };
    struct Key
    {
        QRectF rect;
        KeyKind kind = KeyKind::Char;
        QString label;
        QString text;
    };

    void layout();
    int keyAt(const QPointF &pos) const;
    int candidateAt(const QPointF &pos) const;
    void press(const Key &key);
    void typeChar(const QString &text);
    void chooseCandidate(int index);
    void cycleLanguage();
    void syncPreedit();
    QString languageLabel() const;

    QHorizonInputContext *m_context;
    sporegram::ime::InputMethod m_ime;
    QList<Key> m_keys;
    QList<QRectF> m_candidateRects;
    bool m_shift = false;
    bool m_capsLock = false;
    bool m_symbols = false;
    int m_pressedKey = -1;
    int m_pressedCandidate = -1;
    int m_focusKey = 0; // controller cursor
};

QT_END_NAMESPACE

#endif
