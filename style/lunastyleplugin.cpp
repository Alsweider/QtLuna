// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunastyleplugin.h"
#include "lunastyle.h"

QStyle *LunaStylePlugin::create(const QString &key)
{
    if (key.compare(QLatin1String("luna"), Qt::CaseInsensitive) == 0)
        return new LunaStyle;
    if (key.compare(QLatin1String("luna-frame"), Qt::CaseInsensitive) == 0)
        return new LunaStyle(true);
    return nullptr;
}
