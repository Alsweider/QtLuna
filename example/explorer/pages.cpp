// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "pages.h"
#include "pagebuilders.h"

#include <QAction>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMenu>
#include <QVBoxLayout>

namespace ExplorerPages {

QGridLayout *section(QVBoxLayout *page, const QString &title)
{
    auto *box = new QGroupBox(title);
    page->addWidget(box);
    auto *grid = new QGridLayout(box);
    grid->setSpacing(9);
    return grid;
}

QMenu *sampleMenu(QWidget *owner)
{
    auto *menu = new QMenu(owner);
    menu->addAction("&Open...")->setShortcut(QKeySequence::Open);
    menu->addAction("&Save")->setEnabled(false);
    menu->addSeparator();
    auto *check = menu->addAction("Show &details");
    check->setCheckable(true);
    check->setChecked(true);
    auto *sort = menu->addMenu("Sort &by");
    for (auto field : {"Name", "Size", "Type"})
        sort->addAction(field);
    return menu;
}

} // namespace ExplorerPages

const QList<Page> &catalogue()
{
    using namespace ExplorerPages;
    static const QList<Page> pages{
        {"Controls", "Buttons and choices",
         "QPushButton QCheckBox QRadioButton QToolButton QCommandLinkButton QDialogButtonBox",
         "Hold a button down or use Tab to inspect keyboard focus.", buttons},
        {"Controls", "Fields and shortcuts",
         "QLineEdit QKeySequenceEdit QComboBox QFontComboBox QSpinBox QDoubleSpinBox",
         "Edit the values or open a list with Alt+Down.", inputs},
        {"Controls", "Sliders and gauges", "QDial QLCDNumber QProgressBar QSlider QScrollBar",
         "Turn the dial to change all volume controls.", ranges},
        {"Controls", "Date and time", "QCalendarWidget QDateEdit QTimeEdit QDateTimeEdit",
         "Choose a date or open the calendar from the date field.", dates},
        {"Controls", "Text editors", "QTextEdit QPlainTextEdit QTextBrowser",
         "The middle pane displays a plain text copy of the first.", editors},
        {"Views", "Lists and icons", "QListWidget QListView QUndoView",
         "Check a folder, move icons or choose a step in the undo history.", lists},
        {"Views", "Trees and columns", "QTreeWidget QTreeView QColumnView",
         "Expand a folder or select a location in the lower tree.", trees},
        {"Views", "Tables and headers", "QTableWidget QTableView QHeaderView",
         "Sort the upper table or drag a column heading in the lower one.", tables},
        {"Containers", "Tabs and pages", "QTabWidget QTabBar QStackedWidget",
         "Drag a tab to reorder the pages.", tabs},
        {"Containers", "Frames and splitters",
         "QToolBox QGroupBox QFrame QScrollArea QSplitter QSplitterHandle QWidget QLabel",
         "Drag the divider or clear the Options check box.", containers},
        {"Containers", "Graphics and focus", "QGraphicsView QRubberBand QFocusFrame QSizeGrip",
         "Drag a circle or draw a rectangle to select several circles.", graphics},
        {"Windows", "Menus and toolbars",
         "QMainWindow QMenu QMenuBar QToolBar QDockWidget QStatusBar",
         "Use the inner View menu to restore hidden panels.", bars},
        {"Windows", "Multiple documents", "QMdiArea QMdiSubWindow",
         "Open, tile, minimize or close document windows.", documents},
        {"Windows", "Dialogs and wizards",
         "QDialog QMessageBox QInputDialog QFileDialog QColorDialog QFontDialog QErrorMessage "
         "QProgressDialog QWizard QWizardPage QSplashScreen",
         "Open a dialog to inspect the Luna frame. Press Escape to return.", dialogs}};
    return pages;
}

QWidget *makePage(const Page &page)
{
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(12, 9, 12, 10);
    layout->setSpacing(10);
    auto *title = new QLabel(page.title);
    auto font = title->font();
    font.setBold(true);
    font.setPointSize(12);
    title->setFont(font);
    title->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto pal = title->palette();
    pal.setColor(QPalette::Active, QPalette::WindowText, QColor(0x003c74));
    title->setPalette(pal);
    layout->addWidget(title);
    auto *names = new QLabel(page.classes.split(' ').join("   "));
    names->setTextInteractionFlags(Qt::TextSelectableByMouse);
    names->setWordWrap(true);
    layout->addWidget(names);
    panel->setWhatsThis(page.hint);
    page.build(layout);
    return panel;
}
