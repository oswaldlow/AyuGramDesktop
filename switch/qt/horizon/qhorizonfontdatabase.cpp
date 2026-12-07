// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qhorizonfontdatabase.h"

#include <QtCore/qdir.h>
#include <QtGui/qfont.h>

#include <switch.h>

QT_BEGIN_NAMESPACE

void QHorizonFontDatabase::populateFontDatabase()
{
    // Fonts the app brings (romfs:/fonts, or QT_QPA_FONTDIR) come first.
    QFreeTypeFontDatabase::populateFontDatabase();

    static const PlSharedFontType types[] = {
        PlSharedFontType_Standard,
        PlSharedFontType_ChineseSimplified,
        PlSharedFontType_ExtChineseSimplified,
        PlSharedFontType_ChineseTraditional,
        PlSharedFontType_KO,
        PlSharedFontType_NintendoExt,
    };
    for (PlSharedFontType type : types) {
        PlFontData font = {};
        if (R_FAILED(plGetSharedFontByType(&font, type)) || !font.address)
            continue;
        const QByteArray data = QByteArray::fromRawData(static_cast<const char *>(font.address),
                                                        qsizetype(font.size));
        const QStringList families = addTTFile(data, QByteArray());
        for (const QString &family : families) {
            if (!m_families.contains(family))
                m_families.append(family);
        }
    }
}

QString QHorizonFontDatabase::fontDir() const
{
    const QByteArray env = qgetenv("QT_QPA_FONTDIR");
    return env.isEmpty() ? QStringLiteral("romfs:/fonts") : QString::fromLocal8Bit(env);
}

QFont QHorizonFontDatabase::defaultFont() const
{
    return QFont(m_families.isEmpty() ? QString() : m_families.first());
}

QStringList QHorizonFontDatabase::fallbacksForFamily(const QString &family, QFont::Style style,
                                                     QFont::StyleHint styleHint,
                                                     QFontDatabasePrivate::ExtendedScript script) const
{
    QStringList result = QFreeTypeFontDatabase::fallbacksForFamily(family, style, styleHint, script);
    for (const QString &f : m_families) {
        if (!result.contains(f))
            result.append(f);
    }
    return result;
}

QT_END_NAMESPACE
