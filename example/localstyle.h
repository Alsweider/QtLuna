// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once

#include <QApplication>
#include <QPluginLoader>
#include <QStyle>
#include <QStylePlugin>

// Keep Qt's platform and image plugin search paths untouched. A globally
// installed style may have the very same keys as the one being developed.
inline bool useLocalStyle(const QString &key)
{
    const QString path = QCoreApplication::applicationDirPath() + "/styles/" LUNA_LIBRARY;
    QPluginLoader loader(path);
    auto *plugin = qobject_cast<QStylePlugin *>(loader.instance());
    QStyle *style = plugin ? plugin->create(key) : nullptr;
    if (!style) {
        qWarning() << "Cannot load local style" << key << path << loader.errorString();
        return false;
    }
    if (qEnvironmentVariableIsSet("LUNA_FRAME_DEBUG"))
        qInfo() << "Luna" << loader.fileName() << loader.metaData().value("MetaData").toObject().value("Version").toString();
    style->setObjectName(key.toLower());
    QApplication::setStyle(style);
    return true;
}

