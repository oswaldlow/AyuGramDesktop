// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QHORIZONFONTDATABASE_H
#define QHORIZONFONTDATABASE_H

#include <QtGui/private/qfreetypefontdatabase_p.h>

QT_BEGIN_NAMESPACE

// The console's shared system fonts (Latin + Japanese, Simplified and
// Traditional Chinese, Korean, Nintendo symbols) are already in memory; they
// are registered from there, so the app ships no fonts of its own for CJK.
class QHorizonFontDatabase : public QFreeTypeFontDatabase
{
public:
    void populateFontDatabase() override;
    QString fontDir() const override;
    QFont defaultFont() const override;
    QStringList fallbacksForFamily(const QString &family, QFont::Style style,
                                   QFont::StyleHint styleHint,
                                   QFontDatabasePrivate::ExtendedScript script) const override;

private:
    QStringList m_families;
};

QT_END_NAMESPACE

#endif
