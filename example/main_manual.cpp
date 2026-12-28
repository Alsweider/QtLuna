// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "mainwindow.h"
#include "lunaframe.h"
#include "localstyle.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    useLocalStyle("luna");

    MainWindow w;
    LunaFrame::attach(&w);           // XP title bar and window border, before show()
    w.show();
    return a.exec();
}
