// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#ifndef LUNASTYLEPLUGIN_H
#define LUNASTYLEPLUGIN_H

#include <QStylePlugin>

class LunaStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "luna.json")

public:
    QStyle *create(const QString &key) override;
};

#endif // LUNASTYLEPLUGIN_H
