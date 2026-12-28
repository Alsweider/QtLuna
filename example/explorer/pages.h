// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once

#include <QList>
#include <QString>
class QWidget;
class QVBoxLayout;

struct Page
{
    QString category, title, classes, hint;
    void (*build)(QVBoxLayout *);
};

const QList<Page> &catalogue();
QWidget *makePage(const Page &page);
