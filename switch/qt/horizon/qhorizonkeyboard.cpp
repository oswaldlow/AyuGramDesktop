// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qhorizonkeyboard.h"
#include "qhorizoninputcontext.h"
#include "qhorizonintegration.h"

#include <QtGui/qevent.h>
#include <QtGui/qfont.h>
#include <QtGui/qpainter.h>
#include <QtGui/qpainterpath.h>

#include <sys/stat.h>

#include <cmath>

QT_BEGIN_NAMESPACE

namespace ime = sporegram::ime;

namespace {

constexpr int kCandidateBar = 54;
constexpr qreal kGap = 6;

const QColor kBackground(0x24, 0x24, 0x28);
const QColor kKey(0x4a, 0x4a, 0x52);
const QColor kSpecialKey(0x36, 0x36, 0x3c);
const QColor kPressed(0x7a, 0x7a, 0x86);
const QColor kAccent(0x4f, 0x9d, 0xff);
const QColor kText(0xf2, 0xf2, 0xf2);
const QColor kDimText(0xa8, 0xa8, 0xb0);

struct RowKey
{
    const char *label; // shown (lowercase for letters)
    const char *text;  // typed; nullptr for special keys
    int kind;          // 0 char, else a special kind (see below)
    qreal width;       // in key units
};

// Special kinds, mapped onto KeyKind in layout().
enum { C = 0, SHIFT, BKSP, SPACE, ENTER, LAYER, LANG, HIDE };

// "⌫", "⏎", "⇧", "▼" as UTF-8 escapes keep the source plain ASCII.
#define BKSP_LABEL "\xe2\x8c\xab"
#define ENTER_LABEL "\xe2\x8f\x8e"
#define SHIFT_LABEL "\xe2\x87\xa7"
#define HIDE_LABEL "\xe2\x96\xbc"

const RowKey kLetters[4][12] = {
    { { "q", "q", C, 1 }, { "w", "w", C, 1 }, { "e", "e", C, 1 }, { "r", "r", C, 1 },
      { "t", "t", C, 1 }, { "y", "y", C, 1 }, { "u", "u", C, 1 }, { "i", "i", C, 1 },
      { "o", "o", C, 1 }, { "p", "p", C, 1 }, { BKSP_LABEL, nullptr, BKSP, 1.5 }, { nullptr, nullptr, 0, 0 } },
    { { "a", "a", C, 1 }, { "s", "s", C, 1 }, { "d", "d", C, 1 }, { "f", "f", C, 1 },
      { "g", "g", C, 1 }, { "h", "h", C, 1 }, { "j", "j", C, 1 }, { "k", "k", C, 1 },
      { "l", "l", C, 1 }, { "'", "'", C, 1 }, { ENTER_LABEL, nullptr, ENTER, 1.5 }, { nullptr, nullptr, 0, 0 } },
    { { SHIFT_LABEL, nullptr, SHIFT, 1.5 }, { "z", "z", C, 1 }, { "x", "x", C, 1 }, { "c", "c", C, 1 },
      { "v", "v", C, 1 }, { "b", "b", C, 1 }, { "n", "n", C, 1 }, { "m", "m", C, 1 },
      { ",", ",", C, 1 }, { ".", ".", C, 1 }, { "?", "?", C, 1 }, { nullptr, nullptr, 0, 0 } },
    { { "?123", nullptr, LAYER, 1.5 }, { "", nullptr, LANG, 1.5 }, { "", nullptr, SPACE, 5.5 },
      { "!", "!", C, 1 }, { HIDE_LABEL, nullptr, HIDE, 1.5 }, { nullptr, nullptr, 0, 0 } },
};

const RowKey kSymbols[4][12] = {
    { { "1", "1", C, 1 }, { "2", "2", C, 1 }, { "3", "3", C, 1 }, { "4", "4", C, 1 },
      { "5", "5", C, 1 }, { "6", "6", C, 1 }, { "7", "7", C, 1 }, { "8", "8", C, 1 },
      { "9", "9", C, 1 }, { "0", "0", C, 1 }, { BKSP_LABEL, nullptr, BKSP, 1.5 }, { nullptr, nullptr, 0, 0 } },
    { { "@", "@", C, 1 }, { "#", "#", C, 1 }, { "$", "$", C, 1 }, { "%", "%", C, 1 },
      { "&", "&", C, 1 }, { "*", "*", C, 1 }, { "-", "-", C, 1 }, { "+", "+", C, 1 },
      { "(", "(", C, 1 }, { ")", ")", C, 1 }, { ENTER_LABEL, nullptr, ENTER, 1.5 }, { nullptr, nullptr, 0, 0 } },
    { { "=", "=", C, 1 }, { "/", "/", C, 1 }, { "_", "_", C, 1 }, { "\"", "\"", C, 1 },
      { ":", ":", C, 1 }, { ";", ";", C, 1 }, { "~", "~", C, 1 }, { "<", "<", C, 1 },
      { ">", ">", C, 1 }, { "[", "[", C, 1 }, { "]", "]", C, 1 }, { nullptr, nullptr, 0, 0 } },
    { { "ABC", nullptr, LAYER, 1.5 }, { "", nullptr, LANG, 1.5 }, { "", nullptr, SPACE, 5.5 },
      { "^", "^", C, 1 }, { HIDE_LABEL, nullptr, HIDE, 1.5 }, { nullptr, nullptr, 0, 0 } },
};

void drawBackspaceIcon(QPainter &p, const QRectF &key)
{
    const QPointF c = key.center();
    const qreal w = 40, h = 26;
    QPainterPath body;
    body.moveTo(c.x() - w / 2, c.y());
    body.lineTo(c.x() - w / 2 + 12, c.y() - h / 2);
    body.lineTo(c.x() + w / 2, c.y() - h / 2);
    body.lineTo(c.x() + w / 2, c.y() + h / 2);
    body.lineTo(c.x() - w / 2 + 12, c.y() + h / 2);
    body.closeSubpath();
    p.setPen(QPen(kText, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(body);
    const QPointF x(c.x() + 5, c.y());
    p.drawLine(x + QPointF(-6, -6), x + QPointF(6, 6));
    p.drawLine(x + QPointF(-6, 6), x + QPointF(6, -6));
}

void drawEnterIcon(QPainter &p, const QRectF &key)
{
    const QPointF c = key.center();
    p.setPen(QPen(kText, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    QPainterPath path;
    path.moveTo(c.x() + 16, c.y() - 14);
    path.lineTo(c.x() + 16, c.y() + 6);
    path.lineTo(c.x() - 16, c.y() + 6);
    p.drawPath(path);
    QPainterPath head;
    head.moveTo(c.x() - 8, c.y() - 2);
    head.lineTo(c.x() - 16, c.y() + 6);
    head.lineTo(c.x() - 8, c.y() + 14);
    p.drawPath(head);
}

void drawShiftIcon(QPainter &p, const QRectF &key, bool filled)
{
    const QPointF c = key.center();
    QPainterPath arrow;
    arrow.moveTo(c.x(), c.y() - 16);
    arrow.lineTo(c.x() + 16, c.y());
    arrow.lineTo(c.x() + 7, c.y());
    arrow.lineTo(c.x() + 7, c.y() + 14);
    arrow.lineTo(c.x() - 7, c.y() + 14);
    arrow.lineTo(c.x() - 7, c.y());
    arrow.lineTo(c.x() - 16, c.y());
    arrow.closeSubpath();
    p.setPen(QPen(kText, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(filled ? QBrush(kText) : QBrush(Qt::NoBrush));
    p.drawPath(arrow);
}

void drawHideIcon(QPainter &p, const QRectF &key)
{
    const QPointF c = key.center();
    p.setPen(QPen(kText, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    QPainterPath chevron;
    chevron.moveTo(c.x() - 14, c.y() - 6);
    chevron.lineTo(c.x(), c.y() + 8);
    chevron.lineTo(c.x() + 14, c.y() - 6);
    p.drawPath(chevron);
}

QFont keyFont(int pixelSize)
{
    QFont font;
    font.setPixelSize(pixelSize);
    return font;
}

} // namespace

QHorizonKeyboard::QHorizonKeyboard(QHorizonInputContext *context)
    : m_context(context)
{
    setFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus
             | Qt::WindowStaysOnTopHint);
    mkdir("sdmc:/switch/horizon-ime", 0777);
    setGeometry(0, 720 - Height, 1280, Height);
    layout();
}

QHorizonKeyboard::~QHorizonKeyboard() = default;

QString QHorizonKeyboard::languageLabel() const
{
    switch (m_ime.mode()) {
    case ime::Mode::Pinyin:
        return QString::fromUtf8("\xe4\xb8\xad"); // 中
    case ime::Mode::Japanese:
        return QString::fromUtf8("\xe3\x81\x82"); // あ
    default:
        return QStringLiteral("EN");
    }
}

void QHorizonKeyboard::layout()
{
    m_keys.clear();
    const auto &rows = m_symbols ? kSymbols : kLetters;
    const qreal rowHeight = (Height - kCandidateBar) / 4.0;
    for (int r = 0; r < 4; ++r) {
        qreal units = 0;
        for (int k = 0; k < 12 && rows[r][k].label; ++k)
            units += rows[r][k].width;
        const qreal unit = (width() - kGap) / units;
        qreal x = kGap / 2;
        const qreal y = kCandidateBar + r * rowHeight;
        for (int k = 0; k < 12 && rows[r][k].label; ++k) {
            const RowKey &rk = rows[r][k];
            Key key;
            key.rect = QRectF(x + kGap / 2, y + kGap / 2, rk.width * unit - kGap, rowHeight - kGap);
            key.label = QString::fromUtf8(rk.label);
            key.text = rk.text ? QString::fromUtf8(rk.text) : QString();
            switch (rk.kind) {
            case SHIFT: key.kind = KeyKind::Shift; break;
            case BKSP: key.kind = KeyKind::Backspace; break;
            case SPACE: key.kind = KeyKind::Space; break;
            case ENTER: key.kind = KeyKind::Enter; break;
            case LAYER: key.kind = KeyKind::Layer; break;
            case LANG: key.kind = KeyKind::Language; break;
            case HIDE: key.kind = KeyKind::Hide; break;
            default: key.kind = KeyKind::Char; break;
            }
            m_keys.append(key);
            x += rk.width * unit;
        }
    }
    m_focusKey = qBound(0, m_focusKey, int(m_keys.size()) - 1);
}

void QHorizonKeyboard::resizeEvent(QResizeEvent *)
{
    layout();
}

void QHorizonKeyboard::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(QRect(QPoint(), size()), kBackground);

    // ── Candidate bar ──
    m_candidateRects.clear();
    p.setFont(keyFont(28));
    const QRectF bar(0, 0, width(), kCandidateBar);
    if (m_ime.composing()) {
        qreal x = 16;
        const QString preedit = QString::fromStdString(m_ime.preedit());
        p.setPen(kAccent);
        const qreal preeditWidth = p.fontMetrics().horizontalAdvance(preedit);
        p.drawText(QRectF(x, 0, preeditWidth + 4, kCandidateBar), Qt::AlignVCenter, preedit);
        x += preeditWidth + 28;

        const auto &cands = m_ime.candidates();
        const std::size_t start = m_ime.page_start();
        const std::size_t end = std::min(cands.size(), start + m_ime.page_size());
        for (std::size_t i = start; i < end; ++i) {
            const QString text = QString::fromStdString(cands[i]);
            const qreal w = p.fontMetrics().horizontalAdvance(text) + 28;
            if (x + w > width() - 8)
                break;
            const QRectF r(x, 6, w, kCandidateBar - 12);
            if (i == m_ime.selected()) {
                p.setPen(Qt::NoPen);
                p.setBrush(kAccent.darker(160));
                p.drawRoundedRect(r, 8, 8);
            } else if (int(i) == m_pressedCandidate) {
                p.setPen(Qt::NoPen);
                p.setBrush(kPressed);
                p.drawRoundedRect(r, 8, 8);
            }
            p.setPen(kText);
            p.drawText(r, Qt::AlignCenter, text);
            m_candidateRects.append(r);
            x += w + 4;
        }
    } else {
        p.setPen(kDimText);
        p.setFont(keyFont(22));
        QString hint;
        if (!m_ime.ready() && m_ime.mode() != ime::Mode::Direct)
            hint = QStringLiteral("Dictionary missing (romfs:/ime)");
        else
            hint = QStringLiteral("%1   ·   language key or (-): switch   ·   B: hide").arg(languageLabel());
        p.drawText(bar.adjusted(16, 0, -16, 0), Qt::AlignVCenter | Qt::AlignLeft, hint);
    }

    // ── Keys ──
    for (int i = 0; i < m_keys.size(); ++i) {
        const Key &key = m_keys[i];
        const bool special = key.kind != KeyKind::Char && key.kind != KeyKind::Space;
        QColor fill = special ? kSpecialKey : kKey;
        if (i == m_pressedKey)
            fill = kPressed;
        else if (key.kind == KeyKind::Shift && (m_shift || m_capsLock))
            fill = m_capsLock ? kAccent : kAccent.darker(150);
        p.setPen(Qt::NoPen);
        p.setBrush(fill);
        p.drawRoundedRect(key.rect, 10, 10);
        if (i == m_focusKey && m_context->keyboard() && property("controllerFocus").toBool()) {
            p.setPen(QPen(kAccent, 3));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(key.rect.adjusted(1, 1, -1, -1), 10, 10);
        }

        QString label = key.label;
        if (key.kind == KeyKind::Char && !m_symbols && (m_shift || m_capsLock))
            label = label.toUpper();
        if (key.kind == KeyKind::Language)
            label = languageLabel();
        if (key.kind == KeyKind::Space) {
            label = m_ime.composing() ? QStringLiteral("select")
                                      : (m_ime.mode() == ime::Mode::Direct ? QStringLiteral("space")
                                                                          : languageLabel());
        }
        if (key.kind == KeyKind::Enter && m_ime.composing())
            label = QStringLiteral("abc");
        if (key.kind == KeyKind::Backspace) {
            drawBackspaceIcon(p, key.rect);
            continue;
        }
        if (key.kind == KeyKind::Enter && !m_ime.composing()) {
            drawEnterIcon(p, key.rect);
            continue;
        }
        if (key.kind == KeyKind::Shift) {
            drawShiftIcon(p, key.rect, m_shift || m_capsLock);
            continue;
        }
        if (key.kind == KeyKind::Hide) {
            drawHideIcon(p, key.rect);
            continue;
        }
        p.setPen(kText);
        p.setFont(keyFont(key.kind == KeyKind::Char ? 30 : 24));
        p.drawText(key.rect, Qt::AlignCenter, label);
    }
}

int QHorizonKeyboard::keyAt(const QPointF &pos) const
{
    for (int i = 0; i < m_keys.size(); ++i) {
        if (m_keys[i].rect.adjusted(-kGap / 2, -kGap / 2, kGap / 2, kGap / 2).contains(pos))
            return i;
    }
    return -1;
}

int QHorizonKeyboard::candidateAt(const QPointF &pos) const
{
    for (int i = 0; i < m_candidateRects.size(); ++i) {
        if (m_candidateRects[i].contains(pos))
            return int(m_ime.page_start()) + i;
    }
    return -1;
}

void QHorizonKeyboard::mousePressEvent(QMouseEvent *event)
{
    setProperty("controllerFocus", false);
    m_pressedCandidate = candidateAt(event->position());
    m_pressedKey = m_pressedCandidate >= 0 ? -1 : keyAt(event->position());
    update();
}

void QHorizonKeyboard::mouseMoveEvent(QMouseEvent *event)
{
    if (m_pressedKey >= 0) {
        const int now = keyAt(event->position());
        if (now != m_pressedKey && now >= 0) {
            m_pressedKey = now; // sliding to a neighbour, as on a phone
            update();
        }
    }
}

void QHorizonKeyboard::mouseReleaseEvent(QMouseEvent *event)
{
    const int candidate = m_pressedCandidate;
    const int key = m_pressedKey;
    m_pressedCandidate = -1;
    m_pressedKey = -1;
    if (candidate >= 0 && candidate == candidateAt(event->position()))
        chooseCandidate(candidate);
    else if (key >= 0)
        press(m_keys[key]);
    update();
}

void QHorizonKeyboard::press(const Key &key)
{
    switch (key.kind) {
    case KeyKind::Char:
        typeChar(key.text);
        break;
    case KeyKind::Shift:
        if (m_capsLock) {
            m_capsLock = false;
            m_shift = false;
        } else if (m_shift) {
            m_capsLock = true;
        } else {
            m_shift = true;
        }
        break;
    case KeyKind::Backspace:
        if (m_ime.composing()) {
            m_ime.backspace();
            syncPreedit();
        } else {
            m_context->sendKey(Qt::Key_Backspace, QStringLiteral("\b"));
        }
        break;
    case KeyKind::Space:
        if (m_ime.composing())
            chooseCandidate(int(m_ime.selected()));
        else
            m_context->sendCommit(QStringLiteral(" "));
        break;
    case KeyKind::Enter:
        if (m_ime.composing())
            commitComposition();
        else
            m_context->sendKey(Qt::Key_Return, QStringLiteral("\r"));
        break;
    case KeyKind::Layer:
        m_symbols = !m_symbols;
        layout();
        break;
    case KeyKind::Language:
        cycleLanguage();
        break;
    case KeyKind::Hide:
        commitComposition();
        m_context->hideInputPanel();
        break;
    }
    update();
}

void QHorizonKeyboard::typeChar(const QString &text)
{
    QString typed = text;
    if (!m_symbols && (m_shift || m_capsLock))
        typed = typed.toUpper();
    if (m_shift && !m_capsLock)
        m_shift = false;

    if (m_ime.mode() == ime::Mode::Direct) {
        m_context->sendCommit(typed);
        return;
    }
    std::string commit;
    const bool consumed = m_ime.feed(typed.toStdString(), commit);
    if (!commit.empty())
        m_context->sendCommit(QString::fromStdString(commit));
    if (!consumed) {
        if (m_ime.composing())
            m_context->sendCommit(QString::fromStdString(m_ime.commit_raw()));
        m_context->sendCommit(typed);
    }
    syncPreedit();
}

void QHorizonKeyboard::chooseCandidate(int index)
{
    if (index < 0 || std::size_t(index) >= m_ime.candidates().size())
        return;
    const std::string out = m_ime.choose(std::size_t(index));
    if (!out.empty())
        m_context->sendCommit(QString::fromStdString(out));
    syncPreedit();
    update();
}

void QHorizonKeyboard::cycleLanguage()
{
    commitComposition();
    switch (m_ime.mode()) {
    case ime::Mode::Direct:
        m_ime.set_mode(ime::Mode::Pinyin);
        break;
    case ime::Mode::Pinyin:
        m_ime.set_mode(ime::Mode::Japanese);
        break;
    default:
        m_ime.set_mode(ime::Mode::Direct);
        break;
    }
    m_symbols = false;
    layout();
    update();
}

void QHorizonKeyboard::syncPreedit()
{
    m_context->sendPreedit(m_ime.composing() ? QString::fromStdString(m_ime.preedit()) : QString());
    update();
}

void QHorizonKeyboard::commitComposition()
{
    if (!m_ime.composing())
        return;
    const std::string raw = m_ime.commit_raw();
    m_context->sendCommit(QString::fromStdString(raw));
    update();
}

void QHorizonKeyboard::cancelComposition()
{
    if (m_ime.composing())
        m_ime.cancel();
    update();
}

bool QHorizonKeyboard::handleButton(int qtKey)
{
    auto moveFocus = [&](qreal dx, qreal dy) {
        const QPointF from = m_keys[m_focusKey].rect.center();
        int best = -1;
        qreal bestScore = 1e9;
        for (int i = 0; i < m_keys.size(); ++i) {
            if (i == m_focusKey)
                continue;
            const QPointF d = m_keys[i].rect.center() - from;
            const qreal along = d.x() * dx + d.y() * dy;
            if (along <= 1)
                continue;
            const qreal across = std::abs(d.x() * dy - d.y() * dx);
            const qreal score = along + across * 2.5;
            if (score < bestScore) {
                bestScore = score;
                best = i;
            }
        }
        if (best >= 0)
            m_focusKey = best;
    };

    setProperty("controllerFocus", true);
    switch (qtKey) {
    case Qt::Key_Up: moveFocus(0, -1); break;
    case Qt::Key_Down: moveFocus(0, 1); break;
    case Qt::Key_Left: moveFocus(-1, 0); break;
    case Qt::Key_Right: moveFocus(1, 0); break;
    case Qt::Key_Return: // A
        press(m_keys[m_focusKey]);
        break;
    case Qt::Key_Escape: // B
        commitComposition();
        m_context->hideInputPanel();
        return true;
    case Qt::Key_Backspace: { // X
        Key k;
        k.kind = KeyKind::Backspace;
        press(k);
        break;
    }
    case Qt::Key_Space: { // Y: choose / space
        Key k;
        k.kind = KeyKind::Space;
        press(k);
        break;
    }
    case Qt::Key_PageUp: // L
        if (m_ime.composing())
            m_ime.move_selection(-1);
        break;
    case Qt::Key_PageDown: // R
        if (m_ime.composing())
            m_ime.move_selection(1);
        break;
    case Qt::Key_Menu: { // +: Enter
        Key k;
        k.kind = KeyKind::Enter;
        press(k);
        break;
    }
    case Qt::Key_Tab: { // ZR: Shift
        Key k;
        k.kind = KeyKind::Shift;
        press(k);
        break;
    }
    case Qt::Key_Back: // -: language
        cycleLanguage();
        break;
    default:
        return false;
    }
    update();
    return true;
}

QT_END_NAMESPACE
