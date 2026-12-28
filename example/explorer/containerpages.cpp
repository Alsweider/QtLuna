// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "pagebuilders.h"

#include <QCheckBox>
#include <QFocusFrame>
#include <QFrame>
#include <QGraphicsEllipseItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QRubberBand>
#include <QScrollArea>
#include <QSizeGrip>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBox>
#include <QVBoxLayout>
#include <QWidget>

namespace ExplorerPages {

void tabs(QVBoxLayout *page)
{
    auto *grid = section(page, "Tab position");
    for (int i = 0; i < 4; ++i) {
        auto *tabs = new QTabWidget;
        tabs->setTabPosition(QTabWidget::TabPosition(i));
        tabs->setMovable(true);
        for (auto title : {"General", "View", "More"}) {
            auto *label = new QLabel(QString("  %1 options").arg(title));
            label->setAlignment(Qt::AlignCenter);
            tabs->addTab(label, title);
        }
        tabs->setTabEnabled(2, false);
        tabs->setMinimumHeight(i >= 2 ? 156 : 83);
        grid->addWidget(tabs, i / 2, i % 2);
    }
    auto *bar = new QTabBar;
    auto *stack = new QStackedWidget;
    for (auto title : {"First page", "Second page"}) {
        bar->addTab(title);
        stack->addWidget(new QLabel(title));
    }
    QObject::connect(bar, &QTabBar::currentChanged, stack, &QStackedWidget::setCurrentIndex);
    page->addWidget(bar);
    page->addWidget(stack);
}

void containers(QVBoxLayout *page)
{
    auto *split = new QSplitter;
    auto *box = new QToolBox;
    for (auto name : {"Display", "Sound", "Network"}) {
        auto *group = new QGroupBox("Options");
        group->setCheckable(true);
        auto *layout = new QVBoxLayout(group);
        layout->addWidget(new QCheckBox("Use defaults"));
        layout->addWidget(new QLineEdit(name));
        layout->addStretch();
        box->addItem(group, name);
    }
    box->setItemEnabled(2, false);
    split->addWidget(box);
    auto *area = new QScrollArea;
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    for (auto shape : {QFrame::Box, QFrame::Panel, QFrame::StyledPanel, QFrame::WinPanel}) {
        for (auto shadow : {QFrame::Raised, QFrame::Sunken}) {
            auto *frame = new QFrame;
            frame->setFrameShape(shape);
            frame->setFrameShadow(shadow);
            auto *inside = new QVBoxLayout(frame);
            inside->addWidget(
                new QLabel(shadow == QFrame::Raised ? "Raised frame" : "Sunken frame"));
            layout->addWidget(frame);
        }
    }
    panel->setMinimumSize(310, 450);
    area->setWidget(panel);
    area->setWidgetResizable(true);
    split->addWidget(area);
    page->addWidget(split, 1);
}

void graphics(QVBoxLayout *page)
{
    auto *view = new QGraphicsView;
    auto *scene = new QGraphicsScene(view);
    view->setScene(scene);
    view->setDragMode(QGraphicsView::RubberBandDrag);
    scene->setSceneRect(0, 0, 410, 150);
    for (int i = 0; i < 3; ++i) {
        auto *item = scene->addEllipse(0, 0, 78, 78, QPen(Qt::darkBlue),
                                       QBrush(QColor::fromRgb(i == 0   ? 0x316ac5
                                                              : i == 1 ? 0x86c348
                                                                       : 0xffc73c)));
        item->setPos(55 + i * 110, 35);
        item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable);
        item->setSelected(i == 0);
    }
    page->addWidget(view);
    auto *grid = section(page, "Focus frame, rubber band and size grip");
    auto *field = new QLineEdit("Focus target");
    grid->addWidget(field, 0, 0);
    auto *focus = new QFocusFrame(field);
    focus->setWidget(field);
    auto *sample = new QWidget;
    sample->setMinimumSize(120, 33);
    auto *band = new QRubberBand(QRubberBand::Rectangle, sample);
    band->setGeometry(3, 3, 111, 26);
    band->show();
    grid->addWidget(sample, 0, 1);
    grid->addWidget(new QSizeGrip(sample->parentWidget()), 0, 2, Qt::AlignRight | Qt::AlignBottom);
}

} // namespace ExplorerPages
