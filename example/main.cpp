// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "mainwindow.h"
#include "localstyle.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    // Consume a Luna request before QApplication can load a global copy.
    QString key = qEnvironmentVariable("QT_STYLE_OVERRIDE", "luna-frame").toLower();
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        int count = 0;
        if (arg == "-style" && i + 1 < argc) {
            key = QString::fromLocal8Bit(argv[i+1]).toLower();
            count = 2;
        } else if (arg.startsWith("-style=")) {
            key = arg.mid(7).toLower();
            count = 1;
        }
        if (count && (key == "luna" || key == "luna-frame")) {
            for (int j = i; j + count <= argc; ++j)
                argv[j] = argv[j + count];
            argc -= count;
            --i;
        }
    }
    const QByteArray previous = qgetenv("QT_STYLE_OVERRIDE");
    if (previous.toLower() == "luna" || previous.toLower() == "luna-frame")
        qunsetenv("QT_STYLE_OVERRIDE");
    QApplication a(argc, argv);
    if (!previous.isNull())
        qputenv("QT_STYLE_OVERRIDE", previous);
    if (key == "luna" || key == "luna-frame")
        useLocalStyle(key);

    MainWindow w;
    w.show();
    return a.exec();
}
