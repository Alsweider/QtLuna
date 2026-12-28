// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "pagebuilders.h"

#include <QAction>
#include <QCheckBox>
#include <QColorDialog>
#include <QCoreApplication>
#include <QDialog>
#include <QDockWidget>
#include <QErrorMessage>
#include <QFileDialog>
#include <QFontDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressDialog>
#include <QPushButton>
#include <QSplashScreen>
#include <QStatusBar>
#include <QStyle>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>
#include <QWizard>
#include <QWizardPage>

namespace ExplorerPages {

void bars(QVBoxLayout *page)
{
    auto *window = new QMainWindow;
    window->setProperty("lunaNoFrame", true);
    window->setWindowFlags(Qt::Widget);
    window->menuBar()->setNativeMenuBar(false);
    auto *menu = sampleMenu(window);
    menu->setTitle("&File");
    window->menuBar()->addMenu(menu);
    auto *toolbar = window->addToolBar("Standard");
    auto *tools = window->menuBar()->addMenu("&View");
    tools->addAction(toolbar->toggleViewAction());
    window->menuBar()->addMenu("&Unavailable")->setEnabled(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->setIconSize(QSize(16, 16));
    toolbar->addAction(window->style()->standardIcon(QStyle::SP_FileIcon), "New");
    toolbar->addAction(window->style()->standardIcon(QStyle::SP_DirOpenIcon), "Open");
    toolbar->addSeparator();
    toolbar->addAction("Details")->setCheckable(true);
    toolbar->addAction("Print")->setEnabled(false);
    auto *dock = new QDockWidget("Folders", window);
    auto *folders = new QListWidget;
    folders->addItems({"Desktop", "My Documents", "My Computer"});
    dock->setWidget(folders);
    window->addDockWidget(Qt::LeftDockWidgetArea, dock);
    tools->addAction(dock->toggleViewAction());
    auto *note =
        new QTextEdit("Open File to inspect the menu.\n\nDrag the toolbar or dock by its handle.");
    window->setCentralWidget(note);
    window->statusBar()->addPermanentWidget(new QLabel("  Local  "));
    window->statusBar()->showMessage("Ready");
    QObject::connect(toolbar, &QToolBar::actionTriggered, window,
                     [=](QAction *a) { window->statusBar()->showMessage(a->text()); });
    page->addWidget(window);
}

void documents(QVBoxLayout *page)
{
    auto *area = new QMdiArea;
    area->setMinimumSize(380, 250);
    auto *tools = new QHBoxLayout;
    auto *add = new QPushButton("New document");
    auto *tile = new QPushButton("Tile");
    auto *cascade = new QPushButton("Cascade");
    tools->addWidget(add);
    tools->addWidget(tile);
    tools->addWidget(cascade);
    page->addLayout(tools);
    page->addWidget(area);
    QObject::connect(add, &QPushButton::clicked, area, [area] {
        auto *sub = area->addSubWindow(new QTextEdit("Sample text"));
        sub->setAttribute(Qt::WA_DeleteOnClose);
        sub->setWindowIcon(area->style()->standardIcon(QStyle::SP_FileIcon));
        sub->setWindowTitle(QString("Document %1").arg(area->subWindowList().size()));
        sub->resize(255, 155);
        sub->show();
    });
    QObject::connect(tile, &QPushButton::clicked, area, &QMdiArea::tileSubWindows);
    QObject::connect(cascade, &QPushButton::clicked, area, &QMdiArea::cascadeSubWindows);
    add->click();
    add->click();
    area->cascadeSubWindows();
}

void dialogs(QVBoxLayout *page)
{
    auto *grid = section(page, "Open a sample dialog");
    auto *parent = page->parentWidget();
    auto add = [=](int index, QString name, std::function<QDialog *()> create) {
        auto *button = new QPushButton(name);
        button->setObjectName("dialogSample");
        grid->addWidget(button, index / 3, index % 3);
        QObject::connect(button, &QPushButton::clicked, parent, [=] {
            auto *dialog = create();
            dialog->setObjectName("sampleWindow");
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->setLayoutDirection(parent->layoutDirection());
            dialog->open();
        });
    };
    add(0, "QDialog", [=] {
        auto *dialog =
            new QDialog(parent, Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint |
                                    Qt::WindowCloseButtonHint | Qt::WindowContextHelpButtonHint);
        dialog->setWindowTitle("Context help");
        auto *box = new QVBoxLayout(dialog);
        auto *field = new QCheckBox("Click ? and then click here");
        field->setWhatsThis("This is an example of context-sensitive help.");
        box->addWidget(field);
        auto *ok = new QPushButton("OK");
        box->addWidget(ok, 0, Qt::AlignRight);
        QObject::connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
        return dialog;
    });
    add(1, "QMessageBox", [=] {
        return new QMessageBox(QMessageBox::Information, "Luna Blue", "This is a sample message.",
                               QMessageBox::Ok | QMessageBox::Cancel, parent);
    });
    add(2, "QInputDialog", [=] {
        auto *input = new QInputDialog(parent);
        input->setLabelText("Display name");
        input->setTextValue("Luna Blue");
        return input;
    });
    add(3, "QFileDialog", [=] {
        auto *files = new QFileDialog(parent);
        files->setOption(QFileDialog::DontUseNativeDialog);
        files->setOption(QFileDialog::ReadOnly);
        files->setFileMode(QFileDialog::ExistingFile);
        files->setDirectory(QCoreApplication::applicationDirPath());
        return files;
    });
    add(4, "QColorDialog", [=] {
        auto *colors = new QColorDialog(QColor(0x316ac5), parent);
        colors->setOption(QColorDialog::DontUseNativeDialog);
        return colors;
    });
    add(5, "QFontDialog", [=] {
        auto *fonts = new QFontDialog(parent);
        fonts->setOption(QFontDialog::DontUseNativeDialog);
        return fonts;
    });
    add(6, "QErrorMessage", [=] {
        auto *error = new QErrorMessage(parent);
        error->showMessage("Sample warning. No files have been changed.");
        return error;
    });
    add(7, "QProgressDialog", [=] {
        auto *progress = new QProgressDialog("Copying sample files...", "Cancel", 0, 100, parent);
        progress->setValue(46);
        return progress;
    });
    add(8, "QWizard", [=] {
        auto *wizard = new QWizard(parent);
        wizard->setWizardStyle(QWizard::ClassicStyle);
        for (auto title : {"Welcome", "Finish"}) {
            auto *step = new QWizardPage;
            step->setTitle(title);
            auto *box = new QVBoxLayout(step);
            box->addWidget(new QLabel("This wizard only demonstrates navigation."));
            wizard->addPage(step);
        }
        return wizard;
    });
    auto *splash = new QPushButton("QSplashScreen");
    splash->setObjectName("splashSample");
    QObject::connect(splash, &QPushButton::clicked, parent, [=] {
        QPixmap image(320, 135);
        image.fill(QColor(0x0054e3));
        auto *screen = new QSplashScreen(image);
        screen->setAttribute(Qt::WA_DeleteOnClose);
        screen->showMessage("Luna Widget Explorer", Qt::AlignCenter, Qt::white);
        screen->show();
        QTimer::singleShot(1500, screen, &QWidget::close);
    });
    grid->addWidget(splash, 3, 0);
    page->addWidget(new QLabel(
        "The file chooser is read-only. Selections are discarded when each dialog closes."));
    page->addStretch();
}

} // namespace ExplorerPages
