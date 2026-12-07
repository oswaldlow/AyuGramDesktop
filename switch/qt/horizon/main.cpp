// Copyright (C) 2026 AyuGram Desktop NX contributors
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include <qpa/qplatformintegrationplugin.h>
#include "qhorizonintegration.h"

QT_BEGIN_NAMESPACE

using namespace Qt::StringLiterals;

class QHorizonIntegrationPlugin : public QPlatformIntegrationPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QPlatformIntegrationFactoryInterface_iid FILE "horizon.json")
public:
    QPlatformIntegration *create(const QString &system, const QStringList &params) override
    {
        if (!system.compare("horizon"_L1, Qt::CaseInsensitive))
            return new QHorizonIntegration(params);
        return nullptr;
    }
};

QT_END_NAMESPACE

#include "main.moc"
