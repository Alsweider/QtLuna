// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once

#include <QString>

class QGridLayout;
class QMenu;
class QVBoxLayout;
class QWidget;

namespace ExplorerPages {

QGridLayout *section(QVBoxLayout *page, const QString &title);
QMenu *sampleMenu(QWidget *owner);

void buttons(QVBoxLayout *page);
void inputs(QVBoxLayout *page);
void ranges(QVBoxLayout *page);
void dates(QVBoxLayout *page);
void editors(QVBoxLayout *page);
void lists(QVBoxLayout *page);
void trees(QVBoxLayout *page);
void tables(QVBoxLayout *page);
void tabs(QVBoxLayout *page);
void containers(QVBoxLayout *page);
void graphics(QVBoxLayout *page);
void bars(QVBoxLayout *page);
void documents(QVBoxLayout *page);
void dialogs(QVBoxLayout *page);

} // namespace ExplorerPages
