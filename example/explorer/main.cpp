// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "pages.h"
#include "localstyle.h"
#include <QtWidgets>

namespace {
class Explorer : public QMainWindow
{
    QTreeWidget *tree = new QTreeWidget;
    QLineEdit *search = new QLineEdit;
    QStackedWidget *pages = new QStackedWidget;
    QList<QTreeWidgetItem *> items;
    QAction *disabled, *rtl, *back, *next;
    QLabel *position = new QLabel;
    QDockWidget *dock = new QDockWidget("Widget catalogue", this);

    void select(int n)
    {
        if (n < 0 || n >= items.size() || items[n]->isHidden())
            return;
        tree->setCurrentItem(items[n]);
        pages->setCurrentIndex(n);
        tree->scrollToItem(items[n]);
        position->setText(QString("  %1 of %2  ").arg(n + 1).arg(items.size()));
        statusBar()->showMessage(catalogue()[n].hint);
        back->setEnabled(neighbour(-1) >= 0);
        next->setEnabled(neighbour(1) >= 0);
    }

    int neighbour(int step) const
    {
        for (int i = pages->currentIndex() + step; i >= 0 && i < items.size(); i += step)
            if (!items[i]->isHidden())
                return i;
        return -1;
    }

    void filter(const QString &query)
    {
        int first = -1;
        const QString key = query.trimmed();
        // QDial is also a prefix of QDialog and QDialogButtonBox.
        bool exact = false;
        for (const auto &page : catalogue())
            exact |= page.classes.split(' ').contains(key, Qt::CaseInsensitive);
        for (int i = 0; i < items.size(); ++i) {
            const auto &page = catalogue()[i];
            const bool match = exact ? page.classes.split(' ').contains(key, Qt::CaseInsensitive)
                                     : (page.title + " " + page.classes + " " + page.category)
                                           .contains(key, Qt::CaseInsensitive);
            items[i]->setHidden(!match);
            if (first < 0 && match)
                first = i;
        }
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            auto *group = tree->topLevelItem(i);
            bool empty = true;
            for (int j = 0; j < group->childCount(); ++j)
                empty &= group->child(j)->isHidden();
            group->setHidden(empty);
            group->setExpanded(true);
        }
        if (first < 0) {
            statusBar()->showMessage("No matching widgets. Clear the search to see all pages.");
            back->setEnabled(false);
            next->setEnabled(false);
        } else {
            const int current = pages->currentIndex();
            select(items[current]->isHidden() ? first : current);
        }
    }

    QScrollArea *createPage(int i)
    {
        auto *view = new QScrollArea;
        view->setFrameShape(QFrame::NoFrame);
        view->setWidgetResizable(true);
        view->setWidget(makePage(catalogue()[i]));
        return view;
    }

    void reset()
    {
        const int i = pages->currentIndex();
        QWidget *old = pages->widget(i);
        pages->removeWidget(old);
        old->deleteLater();
        pages->insertWidget(i, createPage(i));
        pages->setCurrentIndex(i);
        disabled->setChecked(false);
        rtl->setChecked(false);
    }

public:
    Explorer()
    {
        setWindowTitle("Luna Widget Explorer");
        menuBar()->setNativeMenuBar(false);
        setWindowIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        setCentralWidget(pages);
        auto *file = menuBar()->addMenu("&File");
        auto *view = menuBar()->addMenu("&View");
        auto *help = menuBar()->addMenu("&Help");
        auto *tools = addToolBar("Navigation");
        tools->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        tools->setIconSize(QSize(16, 16));
        auto action = [this, tools](QStyle::StandardPixmap id, QString label, QKeySequence key) {
            auto *a = tools->addAction(style()->standardIcon(id), label);
            a->setShortcut(key);
            return a;
        };
        back = action(QStyle::SP_ArrowBack, "Previous", QKeySequence("Alt+Left"));
        next = action(QStyle::SP_ArrowForward, "Next", QKeySequence("Alt+Right"));
        connect(back, &QAction::triggered, this, [this] { select(neighbour(-1)); });
        connect(next, &QAction::triggered, this, [this] { select(neighbour(1)); });
        tools->addSeparator();
        auto *restore = action(QStyle::SP_BrowserReload, "Reset page", QKeySequence("Ctrl+R"));
        connect(restore, &QAction::triggered, this, &Explorer::reset);
        tools->addSeparator();
        disabled = tools->addAction("Disabled");
        disabled->setCheckable(true);
        connect(disabled, &QAction::toggled, pages, &QWidget::setDisabled);
        rtl = tools->addAction("Right to left");
        rtl->setCheckable(true);
        connect(rtl, &QAction::toggled, pages, [this](bool on) {
            pages->setLayoutDirection(on ? Qt::RightToLeft : Qt::LeftToRight);
        });
        file->addAction(restore);
        file->addSeparator();
        auto *quit = file->addAction("E&xit");
        quit->setShortcut(QKeySequence("Alt+F4"));
        connect(quit, &QAction::triggered, this, &QWidget::close);
        auto *find = view->addAction("&Find widget...");
        find->setShortcut(QKeySequence::Find);
        connect(find, &QAction::triggered, this, [this] {
            dock->show();
            dock->raise();
            search->setFocus();
            search->selectAll();
        });
        view->addActions({back, next});
        view->addSeparator();
        view->addActions({disabled, rtl});
        view->addSeparator();
        view->addActions({dock->toggleViewAction(), tools->toggleViewAction()});
        help->addAction(QWhatsThis::createAction(this));
        connect(help->addAction("&About Luna Widget Explorer"), &QAction::triggered, this, [this] {
            QMessageBox::information(this, "Luna Widget Explorer",
                                     "Luna Blue for Qt Widgets\n\nSearch by class name with "
                                     "Ctrl+F. Use Tab to move focus, "
                                     "hold the mouse button to inspect pressed states and press "
                                     "Ctrl+R to restore this page.");
        });

        auto *panel = new QWidget;
        auto *layout = new QVBoxLayout(panel);
        layout->setContentsMargins(4, 2, 4, 4);
        search->setPlaceholderText("Find a widget (Ctrl+F)");
        search->setClearButtonEnabled(true);
        search->setAccessibleName("Find widget");
        tree->setHeaderHidden(true);
        tree->setIndentation(16);
        tree->setMinimumWidth(178);
        layout->addWidget(search);
        layout->addWidget(tree);
        dock->setWidget(panel);
        addDockWidget(Qt::LeftDockWidgetArea, dock);
        resizeDocks({dock}, {195}, Qt::Horizontal);
        statusBar()->addPermanentWidget(position);
        QTreeWidgetItem *group = nullptr;
        for (const auto &page : catalogue()) {
            if (!group || group->text(0) != page.category) {
                group = new QTreeWidgetItem(tree, {page.category});
                group->setIcon(0, style()->standardIcon(QStyle::SP_DirOpenIcon));
                group->setFlags(group->flags() & ~Qt::ItemIsSelectable);
                group->setExpanded(true);
            }
            auto *item = new QTreeWidgetItem(group, {page.title});
            item->setIcon(0, style()->standardIcon(QStyle::SP_FileIcon));
            item->setToolTip(0, page.classes);
            pages->addWidget(createPage(items.size()));
            items.append(item);
        }
        connect(tree, &QTreeWidget::currentItemChanged, this, [this](auto *item) {
            const int index = items.indexOf(item);
            if (index >= 0 && pages->currentIndex() != index)
                select(index);
        });
        connect(search, &QLineEdit::textChanged, this, &Explorer::filter);
        connect(search, &QLineEdit::returnPressed, tree, [this] { tree->setFocus(); });
        resize(820, 600);
        select(0);
    }

    bool check(bool pictures)
    {
        if (!property("lunaFramed").toBool())
            return false;
        search->setText("QDial");
        if (pages->currentIndex() != 2 || next->isEnabled() || back->isEnabled())
            return false;
        search->clear();
        next->trigger();
        if (pages->currentIndex() != 3)
            return false;
        back->trigger();
        if (pages->currentIndex() != 2)
            return false;
        // Keep the blinking text cursor out of reference images.
        if (pictures)
            search->clearFocus();
        for (int i = 0; i < items.size(); ++i) {
            select(i);
            qApp->processEvents();
            auto *page = pages->currentWidget();
            if (page != pages->widget(i) || !page->isVisible())
                return false;
            if (pictures) {
                // Capture before dialogs change activation. Ignore the user's pointer
                // position, leaving the explicit hover example on the first page intact.
                for (auto *child : findChildren<QWidget *>()) {
                    if (child->underMouse())
                        child->setAttribute(Qt::WA_UnderMouse, false);
                }
                const auto name = QString("Explorer-%1.png").arg(i + 1, 2, 10, QChar('0'));
                if (!grab().save(name))
                    return false;
            }
            QSet<QString> missing;
            for (const auto &name : catalogue()[i].classes.split(' '))
                missing.insert(name);
            auto countWidgets = [&missing](QWidget *root) {
                for (auto *child : root->findChildren<QWidget *>())
                    missing.remove(QString::fromLatin1(child->metaObject()->className()));
            };
            countWidgets(page);
            if (auto *fonts = page->findChild<QFontComboBox *>()) {
                auto *sample = page->findChild<QLabel *>("fontSample");
                if (!sample || !qobject_cast<QStyledItemDelegate *>(fonts->itemDelegate()))
                    return false;
                if (fonts->count() > 1) {
                    fonts->setCurrentIndex(0);
                    fonts->setCurrentIndex(fonts->count() - 1);
                    QEventLoop loop;
                    QTimer::singleShot(200, &loop, &QEventLoop::quit);
                    loop.exec();
                    if (sample->font().family() != fonts->currentFont().family())
                        return false;
                }
            }
            if (auto *splash = page->findChild<QPushButton *>("splashSample")) {
                splash->click();
                qApp->processEvents();
                for (auto *window : QApplication::topLevelWidgets()) {
                    if (auto *screen = qobject_cast<QSplashScreen *>(window)) {
                        if (screen->isVisible() && !screen->grab().isNull())
                            missing.remove("QSplashScreen");
                        screen->close();
                    }
                }
            }
            for (auto *sample : page->findChildren<QPushButton *>("dialogSample")) {
                sample->click();
                qApp->processEvents();
                auto *dialog = page->findChild<QDialog *>("sampleWindow");
                if (!dialog || !dialog->isVisible() || dialog->grab().isNull())
                    return false;
                countWidgets(page);
                dialog->close();
                QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            }
            if (!missing.isEmpty()) {
                qCritical() << "Missing samples" << missing;
                return false;
            }
            const auto normal = page->grab();
            if (normal.isNull())
                return false;
            disabled->setChecked(true);
            if (page->isEnabled() || page->grab().isNull())
                return false;
            disabled->setChecked(false);
            rtl->setChecked(true);
            if (!page->isRightToLeft() || page->grab().isNull())
                return false;
            reset();
            if (!pages->isEnabled() || pages->isRightToLeft() || pages->currentIndex() != i)
                return false;
            qInfo() << "Checked" << catalogue()[i].title;
        }
        return true;
    }
};
} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (!useLocalStyle("luna-frame"))
        return 2;
    Explorer window;
    window.show();
    const bool pictures = app.arguments().contains("--screenshots");
    if (pictures || app.arguments().contains("--check")) {
        QTimer::singleShot(200, &window, [&] { app.exit(window.check(pictures) ? 0 : 1); });
    }
    return app.exec();
}
