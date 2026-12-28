// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "pagebuilders.h"

#include <QColumnView>
#include <QHeaderView>
#include <QListView>
#include <QListWidget>
#include <QSplitter>
#include <QStandardItemModel>
#include <QStringList>
#include <QStyle>
#include <QTableView>
#include <QTableWidget>
#include <QTreeView>
#include <QTreeWidget>
#include <QUndoCommand>
#include <QUndoStack>
#include <QUndoView>
#include <QVBoxLayout>

namespace ExplorerPages {

void lists(QVBoxLayout *page)
{
    const QStringList names{"Desktop",  "My Documents",     "My Pictures",
                            "My Music", "Shared Documents", "Downloads"};
    auto *split = new QSplitter;
    auto *list = new QListWidget;
    auto *model = new QStandardItemModel(list);
    for (const auto &name : names) {
        const auto icon = list->style()->standardIcon(QStyle::SP_DirIcon);
        auto *item = new QListWidgetItem(icon, name, list);
        item->setCheckState(name == "Desktop" ? Qt::Checked : Qt::Unchecked);
        model->appendRow(new QStandardItem(icon, name));
    }
    list->item(4)->setFlags(Qt::NoItemFlags);
    list->setCurrentRow(2);
    auto *icons = new QListView;
    icons->setModel(model);
    icons->setViewMode(QListView::IconMode);
    icons->setSpacing(8);
    icons->setResizeMode(QListView::Adjust);
    icons->setIconSize(QSize(32, 32));
    split->addWidget(list);
    split->addWidget(icons);
    page->addWidget(split);
    auto *actions = new QUndoView;
    auto *history = new QUndoStack(actions);
    actions->setStack(history);
    actions->setEmptyLabel("Original document");
    for (auto label : {"Type title", "Insert picture", "Change font"})
        history->push(new QUndoCommand(label));
    history->undo();
    page->addWidget(actions);
}

void trees(QVBoxLayout *page)
{
    auto *tree = new QTreeWidget;
    tree->setHeaderLabels({"Folder", "Type"});
    tree->setColumnWidth(0, 285);
    auto *model = new QStandardItemModel(tree);
    model->setHorizontalHeaderLabels({"Location"});
    for (auto folder : {"My Documents", "Local Disk (C:)", "Shared Documents"}) {
        auto *top = new QTreeWidgetItem(tree, {folder, "File folder"});
        auto *dir = new QStandardItem(folder);
        model->appendRow(dir);
        top->setIcon(0, tree->style()->standardIcon(QStyle::SP_DirIcon));
        for (auto child : {"Music", "Pictures", "Videos"}) {
            auto *leaf = new QTreeWidgetItem(top, {child, "File folder"});
            leaf->setCheckState(0, leaf->text(0) == "Music" ? Qt::Checked : Qt::Unchecked);
            auto *sub = new QStandardItem(child);
            dir->appendRow(sub);
            sub->appendRow(new QStandardItem("Samples"));
        }
    }
    tree->topLevelItem(0)->setExpanded(true);
    tree->setCurrentItem(tree->topLevelItem(0)->child(0));
    tree->setSelectionBehavior(QTreeView::SelectItems);
    tree->setSortingEnabled(true);
    tree->sortByColumn(0, Qt::DescendingOrder);
    page->addWidget(tree);
    auto *split = new QSplitter;
    auto *branches = new QTreeView;
    branches->setModel(model);
    branches->expand(model->index(0, 0));
    auto *columns = new QColumnView;
    columns->setModel(model);
    columns->setColumnWidths({150, 100, 95});
    columns->setCurrentIndex(model->index(0, 0));
    QObject::connect(branches, &QTreeView::clicked, columns, &QColumnView::setCurrentIndex);
    split->addWidget(branches);
    split->addWidget(columns);
    split->setStretchFactor(1, 2);
    page->addWidget(split);
}

void tables(QVBoxLayout *page)
{
    auto *table = new QTableWidget(12, 3);
    table->setHorizontalHeaderLabels({"Document", "Type", "Size"});
    for (int i = 0; i < table->rowCount(); ++i) {
        table->setItem(i, 0,
                       new QTableWidgetItem(QString("Report %1").arg(i + 1, 2, 10, QChar('0'))));
        table->setItem(i, 1, new QTableWidgetItem("Text document"));
        table->setItem(i, 2, new QTableWidgetItem(QString("%1 KB").arg(10 + i)));
    }
    table->setSortingEnabled(true);
    table->sortItems(0);
    table->setSelectionBehavior(QTableView::SelectRows);
    table->selectRow(1);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto *view = new QTableView;
    view->setModel(table->model());
    view->setAlternatingRowColors(true);
    view->horizontalHeader()->setSectionsMovable(true);
    view->horizontalHeader()->setStretchLastSection(true);
    view->setShowGrid(false);
    view->setCurrentIndex(view->model()->index(2, 1));
    page->addWidget(table);
    page->addWidget(view);
}

} // namespace ExplorerPages
