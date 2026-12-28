// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QCommandLinkButton>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGroupBox>
#include <QKeySequenceEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTextBrowser>
#include <QToolBox>
#include <QTreeWidget>
#include <QDial>
#include <QLCDNumber>
#include <QWhatsThis>
#include <QPainter>
#include <QProgressBar>
#include <QStyleOption>
#include <QMenu>
#include <QShortcut>
#include <QTabWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QStyle>
#include <QStyleFactory>
#include <memory>
#include <QToolButton>
#include <QVBoxLayout>
#include <QTimer>
#include <QEventLoop>
#include "lunaframe.h"
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#define VERIFY(condition) do { if (!(condition)) { qCritical() << __LINE__ << #condition; ++failures; } } while (false)

static void settle()
{
    QEventLoop loop;
    QTimer::singleShot(45, &loop, &QEventLoop::quit);
    loop.exec();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

#ifdef Q_OS_WIN
// A successful hit test alone does not mean Windows will start resizing a
// frameless window. End the native sizing loop before it can move the window.
class ResizeProbe : public QAbstractNativeEventFilter
{
public:
    explicit ResizeProbe(HWND hwnd) : window(hwnd) {}
    HWND window;
    bool started = false;
    WPARAM command = 0;
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override
    {
        const auto *msg = static_cast<MSG *>(message);
        if (type != "windows_generic_MSG" || msg->hwnd != window)
            return false;
        if (msg->message == WM_SYSCOMMAND && (msg->wParam & 0xfff0) == SC_SIZE)
            command = msg->wParam;
        if (msg->message == WM_ENTERSIZEMOVE) {
            started = true;
            PostMessageW(window, WM_CANCELMODE, 0, 0);
        }
        return false;
    }
};
#endif

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    int failures = 0;
    const auto originalFont = app.font();
    if (!app.setStyle("luna-frame"))
        return 2;
    const bool screenshots = app.arguments().contains("--screenshots");
    QMainWindow w;
    w.setAttribute(Qt::WA_ShowWithoutActivating);
    w.setContentsMargins(2, 3, 5, 6);
    auto *button = new QPushButton("Test");
    w.setCentralWidget(button);
    w.move(95, 85);
    w.resize(360, 240);
    const auto originalSize = w.size();
    w.show();
    settle();
    VERIFY(w.isWindow() && w.property("lunaFramed").toBool());
    VERIFY(w.contentsMargins() == QMargins(6,33,9,10));
    auto *close = w.findChild<QToolButton *>("lunaClose");
    VERIFY(close && close->geometry() == QRect(w.width() - 27, 6, 21, 21));
    VERIFY(w.size() == originalSize + QSize(8,34));
    VERIFY(w.windowOpacity() == 1);
    if (app.platformName() == "windows") {
        qInfo() << "Window position" << w.pos() << "content origin" << w.mapToGlobal(QPoint());
        VERIFY((w.pos() - QPoint(95,85)).manhattanLength() <= 2);
    }
    auto *title = w.findChild<QWidget *>("lunaTitleBar");
    VERIFY(title && title->isVisible());
    VERIFY(w.childAt(button->mapTo(&w, button->rect().center())) == button);
    if (app.platformName() == "offscreen") {
        // Offscreen has no system resize operation. Exercise the Qt fallback
        // with a drag past the maximum size, keeping the opposite corner fixed.
        const auto initial = w.geometry();
        const auto maximum = w.maximumSize();
        w.setMaximumSize(initial.size() + QSize(20, 10));
        auto *corner = w.childAt(3, 3);
        VERIFY(corner);
        if (corner) {
            const auto start = w.mapToGlobal(QPoint(3, 3));
            const auto end = start - QPoint(40, 30);
            QMouseEvent down(QEvent::MouseButtonPress, QPoint(3, 3), start,
                             Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            app.sendEvent(corner, &down);
            QMouseEvent move(QEvent::MouseMove, QPoint(-37, -27), end,
                             Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            app.sendEvent(corner, &move);
            QMouseEvent up(QEvent::MouseButtonRelease, QPoint(-17, -17), end,
                           Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            app.sendEvent(corner, &up);
            VERIFY(w.size() == w.maximumSize());
            VERIFY(w.geometry().bottomRight() == initial.bottomRight());
        }
        w.setMaximumSize(maximum);
        w.setGeometry(initial);
    }
#ifdef Q_OS_WIN
    if (app.platformName() == "windows") {
        HWND handle = reinterpret_cast<HWND>(w.winId());
        const auto scale = w.devicePixelRatioF();
        auto hit = [&](int x, int y) {
            POINT pt{qRound(x * scale), qRound(y * scale)};
            ClientToScreen(handle, &pt);
            return SendMessageW(handle, WM_NCHITTEST, 0, MAKELPARAM(pt.x,pt.y));
        };
        VERIFY(hit(1,80) == HTLEFT);
        VERIFY(hit(80,w.height()-2) == HTBOTTOM);
        VERIFY(hit(100,15) == HTCAPTION);
        VERIFY(hit(100,100) == HTCLIENT);
        ResizeProbe probe(handle);
        app.installNativeEventFilter(&probe);
        const int right = w.width() - 3, bottom = w.height() - 3;
        const struct { int x, y, code, direction; } cases[] = {
            {2, 80, HTLEFT, WMSZ_LEFT}, {right, 80, HTRIGHT, WMSZ_RIGHT},
            {80, 2, HTTOP, WMSZ_TOP}, {80, bottom, HTBOTTOM, WMSZ_BOTTOM},
            {3, 3, HTTOPLEFT, WMSZ_TOPLEFT}, {right, 3, HTTOPRIGHT, WMSZ_TOPRIGHT},
            {3, bottom, HTBOTTOMLEFT, WMSZ_BOTTOMLEFT},
            {right, bottom, HTBOTTOMRIGHT, WMSZ_BOTTOMRIGHT}
        };
        for (const auto &edge : cases) {
            VERIFY(hit(edge.x, edge.y) == edge.code);
            POINT pt{qRound(edge.x * scale), qRound(edge.y * scale)};
            ClientToScreen(handle, &pt);
            probe.started = false;
            probe.command = 0;
            VERIFY(PostMessageW(handle, WM_NCLBUTTONDOWN, edge.code, MAKELPARAM(pt.x,pt.y)));
            settle();
            VERIFY(probe.started);
            VERIFY(probe.command == WPARAM(SC_SIZE + edge.direction));
        }
        app.removeNativeEventFilter(&probe);
        const auto min = w.minimumSize(), max = w.maximumSize();
        w.setFixedWidth(w.width());
        VERIFY(hit(2,80) == HTCLIENT);
        VERIFY(hit(2,bottom) == HTBOTTOM);
        w.setFixedHeight(w.height());
        VERIFY(hit(2,bottom) == HTCLIENT);
        w.setMinimumSize(min);
        w.setMaximumSize(max);
        int clicks = 0;
        auto connection = QObject::connect(button, &QPushButton::clicked, [&] { ++clicks; });
        const QPoint pos = button->mapTo(&w, button->rect().center()) * scale;
        SendMessageW(handle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pos.x(),pos.y()));
        SendMessageW(handle, WM_LBUTTONUP, 0, MAKELPARAM(pos.x(),pos.y()));
        settle();
        QObject::disconnect(connection);
        VERIFY(clicks == 1);
        // Real non-client double clicks arrive through the native message queue.
        for (int i = 0; i < 6; ++i) {
            POINT pt{qRound(120 * scale), qRound(15 * scale)};
            ClientToScreen(handle, &pt);
            VERIFY(PostMessageW(handle, WM_NCLBUTTONDBLCLK, HTCAPTION, MAKELPARAM(pt.x,pt.y)));
            settle();
            VERIFY(w.isMaximized() == (i % 2 == 0));
        }
    }
#endif
    if (title) {
        auto *shortcut = title->findChild<QShortcut *>();
        VERIFY(shortcut);
        if (shortcut) {
            shortcut->activated();
            settle();
            auto *menu = title->findChild<QMenu *>();
            VERIFY(menu && menu->isVisible());
            if (menu) {
                VERIFY(menu->actions().first()->text() == "&Restore");
                menu->close();
            }
        }
    }
    w.showMaximized();
    settle();
    VERIFY(w.contentsMargins() == QMargins(2,33,5,6) && w.mask().isEmpty());
    w.showFullScreen();
    settle();
    VERIFY(w.contentsMargins() == QMargins(2,3,5,6) && w.mask().isEmpty());
    VERIFY(title && !title->isVisible());
    w.showNormal();
    settle();
    VERIFY(title && title->isVisible());
    VERIFY(w.contentsMargins() == QMargins(6,33,9,10));
    w.hide();
    w.show();
    settle();
    VERIFY(w.findChildren<QWidget *>("lunaTitleBar").size() == 1);
    app.setStyle("fusion");
    settle();
    VERIFY(!w.property("lunaFramed").toBool());
    VERIFY(w.isVisible() && !w.windowFlags().testFlag(Qt::FramelessWindowHint));
    VERIFY(w.contentsMargins() == QMargins(2,3,5,6));
    VERIFY(w.mask().isEmpty() && w.size() == originalSize);
    VERIFY(app.font().family() == originalFont.family());

    app.setStyle("luna-frame");
    settle();
    VERIFY(w.property("lunaFramed").toBool());
    QMainWindow pending;
    pending.ensurePolished();
    app.setStyle("fusion");
    settle();
    VERIFY(pending.windowOpacity() == 1 && !pending.property("lunaFramed").toBool());
    VERIFY(!w.property("lunaFramed").toBool());
    QMainWindow fixed;
    fixed.setFixedSize(300,160);
    LunaFrame *frame = LunaFrame::attach(&fixed);
    VERIFY(frame && !LunaFrame::attach(&fixed));
    auto *maximize = fixed.findChild<QToolButton *>("lunaMaximize");
    VERIFY(maximize && !maximize->isEnabled());
    VERIFY(fixed.size() == QSize(308,194));
    if (frame)
        frame->detach();
    VERIFY(fixed.size() == QSize(300,160));
    app.setStyle("luna-frame");
    QDialog dialog(&w, Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint
                        | Qt::WindowContextHelpButtonHint | Qt::WindowCloseButtonHint);
    auto *layout = new QVBoxLayout(&dialog);
    auto *edit = new QComboBox;
    layout->addWidget(edit);
    dialog.show();
    settle();
    VERIFY(dialog.property("lunaFramed").toBool());
    VERIFY(dialog.contentsMargins() == QMargins(3,29,3,3));
    auto *dialogClose = dialog.findChild<QToolButton *>("lunaClose");
    VERIFY(dialogClose && dialogClose->geometry() == QRect(dialog.width() - 26, 5, 21, 21));
    VERIFY(dialog.isWindow() && dialog.parentWidget() == &w);
    VERIFY(edit->mapTo(&dialog,QPoint()).y() >= 30);
    VERIFY(edit->sizeHint().height() >= 21);
    auto *help = dialog.findChild<QToolButton *>("lunaHelp");
    VERIFY(help && help->isVisible());
    if (help) {
        help->click();
        VERIFY(QWhatsThis::inWhatsThisMode());
        QWhatsThis::leaveWhatsThisMode();
    }
    dialog.close();

    QDial dial;
    dial.resize(90,90);
    dial.setRange(-50, 50);
    dial.setValue(-50);
    const auto left = dial.grab().toImage();
    dial.setValue(50);
    VERIFY(left != dial.grab().toImage());
    dial.setInvertedAppearance(true);
    VERIFY(left == dial.grab().toImage());
    dial.setNotchesVisible(true);
    VERIFY(left != dial.grab().toImage());
    dial.setWrapping(true);
    dial.setValue(20);
    VERIFY(!dial.grab().isNull());
    // Exercise a degenerate range at the style boundary. Qt 6.5.3's
    // wrapping QDial divides by zero in setRange before it paints.
    QStyleOptionSlider zero;
    zero.rect = dial.rect();
    zero.minimum = zero.maximum = zero.sliderPosition = 0;
    zero.dialWrapping = true;
    QImage zeroFace(dial.size(), QImage::Format_ARGB32);
    zeroFace.fill(Qt::transparent);
    QPainter zeroPainter(&zeroFace);
    app.style()->drawComplexControl(QStyle::CC_Dial, &zero, &zeroPainter);
    zeroPainter.end();
    VERIFY(zeroFace.pixelColor(45,45).alpha() > 0);

    QLCDNumber lcd;
    lcd.resize(96,32);
    lcd.display(128);
    const auto outline = lcd.grab().toImage();
    VERIFY(lcd.palette().color(QPalette::WindowText) == QColor(0x003c74));
    lcd.setSegmentStyle(QLCDNumber::Flat);
    VERIFY(outline != lcd.grab().toImage());
    QLCDNumber custom;
    QPalette red = custom.palette();
    red.setColor(QPalette::WindowText, Qt::red);
    custom.setPalette(red);
    custom.ensurePolished();
    VERIFY(custom.palette().color(QPalette::WindowText) == Qt::red);

    QStyleOptionButton face;
    face.rect = QRect(0,0,75,23);
    face.state = QStyle::State_Enabled;
    auto renderButton = [&] {
        QImage image(face.rect.size(), QImage::Format_ARGB32);
        image.fill(QColor(0xece9d8));
        QPainter p(&image);
        app.style()->drawControl(QStyle::CE_PushButtonBevel, &face, &p);
        p.end();
        return image;
    };
    const auto normal = renderButton();
    VERIFY(normal.pixelColor(37,1) == QColor(0x003c74));
    VERIFY(normal.pixelColor(37,2) == QColor(0xffffff));
    VERIFY(normal.pixelColor(37,20) == QColor(0xd6d0c5));
    face.features = QStyleOptionButton::DefaultButton;
    VERIFY(normal != renderButton());
    face.state |= QStyle::State_MouseOver;
    const auto hot = renderButton();
    VERIFY(hot != normal);
    face.state |= QStyle::State_Sunken;
    VERIFY(renderButton() != hot);
    face.state = QStyle::State_None;
    VERIFY(renderButton().pixelColor(37,10) == QColor(0xf5f4ea));

    // XP list-view header, from Task Manager at 96 dpi.
    QStyleOptionHeader header;
    header.rect = QRect(0,0,96,21);
    header.orientation = Qt::Horizontal;
    header.state = QStyle::State_Enabled;
    auto renderHeader = [&] {
        QImage image(header.rect.size(), QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter p(&image);
        app.style()->drawControl(QStyle::CE_HeaderSection, &header, &p);
        p.end();
        return image;
    };
    const auto section = renderHeader();
    VERIFY(section.pixelColor(32,0) == QColor(Qt::white));
    VERIFY(section.pixelColor(32,10) == QColor(0xebeadb));
    VERIFY(section.pixelColor(32,18) == QColor(0xe2decd));
    VERIFY(section.pixelColor(32,19) == QColor(0xd6d2c2));
    VERIFY(section.pixelColor(32,20) == QColor(0xcbc7b8));
    header.state |= QStyle::State_MouseOver;
    VERIFY(renderHeader().pixelColor(32,20) == QColor(0xe68b2c));
    header.state |= QStyle::State_Sunken;
    VERIFY(renderHeader().pixelColor(32,10) != section.pixelColor(32,10));
    header.state = QStyle::State_MouseOver;
    VERIFY(renderHeader() == section);

    QStyleOption branch;
    branch.rect = QRect(0,0,17,17);
    branch.state = QStyle::State_Children | QStyle::State_Item | QStyle::State_Enabled;
    auto renderBranch = [&] {
        QImage image(branch.rect.size(), QImage::Format_ARGB32);
        image.fill(Qt::white);
        QPainter p(&image);
        app.style()->drawPrimitive(QStyle::PE_IndicatorBranch, &branch, &p);
        p.end();
        return image;
    };
    const auto closed = renderBranch();
    VERIFY(closed.pixelColor(8,6) == QColor(Qt::black));
    branch.state |= QStyle::State_Open;
    VERIFY(renderBranch().pixelColor(8,6) != QColor(Qt::black));
    VERIFY(renderBranch().pixelColor(6,8) == QColor(Qt::black));
    branch.direction = Qt::RightToLeft;
    VERIFY(renderBranch().pixelColor(0,8) == QColor(0x808080));

    QStyleOptionComboBox combo;
    combo.rect = QRect(0,0,132,21);
    for (auto direction : {Qt::LeftToRight, Qt::RightToLeft}) {
        combo.direction = direction;
        const QRect arrow = app.style()->subControlRect(QStyle::CC_ComboBox, &combo, QStyle::SC_ComboBoxArrow);
        VERIFY(arrow == QRect(direction == Qt::LeftToRight ? 115 : 2, 2, 15, 17));
    }
    QMessageBox message(QMessageBox::Information, "Luna", "Test", QMessageBox::Ok, &w);
    message.show();
    settle();
    VERIFY(message.property("lunaFramed").toBool());
    if (screenshots)
        message.grab().save("Message.png");
    message.close();
    QTabWidget tabs;
    tabs.addTab(new QWidget, "One");
    tabs.addTab(new QWidget, "Two");
    tabs.resize(240,150);
    for (auto position : {QTabWidget::South,QTabWidget::East,QTabWidget::West,QTabWidget::North}) {
        tabs.setTabPosition(position);
        VERIFY(!tabs.grab().isNull());
    }

    // Smoke-test controls that combine Qt painting with Luna primitives.
    QWidget panel;
    QToolBox toolbox(&panel);
    toolbox.addItem(new QWidget, "Options");
    toolbox.addItem(new QWidget, "More");
    QTableWidget table(2, 2, &panel);
    table.setItem(0,0,new QTableWidgetItem("Cell"));
    QTreeWidget tree(&panel);
    new QTreeWidgetItem(&tree, QStringList{"Branch"});
    QListWidget list(&panel);
    list.addItem("Row");
    QDialogButtonBox actions(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &panel);
    QGroupBox group("Choices", &panel);
    group.setCheckable(true);
    QCheckBox check("Option", &panel);
    check.setCheckState(Qt::PartiallyChecked);
    QRadioButton radio("Option", &panel);
    radio.setChecked(true);
    QScrollBar scroll(Qt::Horizontal, &panel);
    QSlider slider(Qt::Vertical, &panel);
    QCalendarWidget calendar(&panel);
    QDateTimeEdit dateTime(&panel);
    QSpinBox spin(&panel);
    QDoubleSpinBox number(&panel);
    QKeySequenceEdit shortcutEdit(&panel);
    QTextBrowser browser(&panel);
    QPlainTextEdit plain(&panel);
    QCommandLinkButton command("Open", &panel);
    QSplitter splitter(&panel);
    const auto controls = panel.findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *control : controls) {
        control->resize(control->sizeHint().expandedTo(QSize(96, 24)));
        VERIFY(!control->grab().isNull());
        control->setEnabled(false);
        VERIFY(!control->grab().isNull());
        control->setEnabled(true);
    }

    QStyleOptionProgressBar bar;
    bar.state = QStyle::State_Enabled | QStyle::State_Horizontal;
    bar.rect = QRect(0,0,124,20);
    bar.minimum = 0;
    bar.maximum = 100;
    bar.progress = 50;
    bar.text = "50%";
    bar.textAlignment = Qt::AlignCenter;
    auto renderBar = [&] {
        QImage image(bar.rect.size(), QImage::Format_ARGB32);
        image.fill(Qt::white);
        QPainter p(&image);
        app.style()->drawControl(QStyle::CE_ProgressBar, &bar, &p);
        p.end();
        return image;
    };
    bar.textVisible = false;
    const auto emptyLabel = renderBar();
    bar.textVisible = true;
    VERIFY(emptyLabel != renderBar());
    bar.textVisible = false;
    bar.invertedAppearance = true;
    VERIFY(emptyLabel != renderBar());
    QWidget skipped;
    skipped.setProperty("lunaNoFrame", true);
    new QVBoxLayout(&skipped);
    skipped.ensurePolished();
    VERIFY(!skipped.property("lunaFramed").toBool());
    app.setStyle("luna");
    settle();
    VERIFY(!w.property("lunaFramed").toBool());
    // Designer changes the form style without replacing the editor's application style.
    app.setStyle("fusion");
    VERIFY(!lcd.testAttribute(Qt::WA_SetPalette));
    VERIFY(custom.palette().color(QPalette::WindowText) == Qt::red);
    QStyle *editorStyle = app.style();
    const QFont editorFont = app.font();
    for (const auto &key : {"luna", "luna-frame"}) {
        std::unique_ptr<QStyle> previewStyle(QStyleFactory::create(key));
        if (!previewStyle)
            return 3;
        QMainWindow form;
        form.resize(390,260);
        form.setCentralWidget(new QPushButton("Test"));
        form.setStyle(previewStyle.get());
        form.setPalette(previewStyle->standardPalette());
        form.setParent(&w, Qt::Window | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
        form.setProperty("_q_custom_style_disabled", true);
        form.show();
        settle();
        VERIFY(form.palette().color(QPalette::Window) == QColor(236,233,216));
        VERIFY(form.property("lunaFramed").toBool() == (QString(key) == "luna-frame"));
        VERIFY(app.style() == editorStyle && app.font() == editorFont);
        VERIFY(!w.property("lunaFramed").toBool());
        if (screenshots)
            form.grab().save(QString(key) + "-preview.png");
        form.close();

        QDialog absoluteForm(&w);
        QPushButton topButton("Test", &absoluteForm);
        absoluteForm.setStyle(previewStyle.get());
        absoluteForm.setProperty("_q_custom_style_disabled", true);
        absoluteForm.show();
        settle();
        const bool framed = QString(key) == "luna-frame";
        VERIFY(absoluteForm.property("lunaFramed").toBool() == framed);
        VERIFY(topButton.pos() == (framed ? QPoint(3,29) : QPoint()));
        VERIFY(absoluteForm.childAt(topButton.pos() + QPoint(2, 2)) == &topButton);
        absoluteForm.hide();
        absoluteForm.show();
        settle();
        VERIFY(topButton.pos() == (framed ? QPoint(3,29) : QPoint()));
        absoluteForm.close();

        QWidget styled(&w);
        new QVBoxLayout(&styled);
        styled.setStyle(previewStyle.get());
        styled.setStyleSheet("QPushButton { color: blue }");
        styled.ensurePolished(); // initially an embedded child
        styled.setParent(&w, Qt::Window);
        styled.setProperty("_q_custom_style_disabled", true);
        styled.show();
        settle();
        VERIFY(styled.property("lunaFramed").toBool() == framed);
        styled.close();

        QGraphicsScene scene;
        QGraphicsView zoom(&scene);
        zoom.setProperty("_q_custom_style_disabled", true);
        auto *embedded = new QWidget;
        embedded->setStyle(previewStyle.get());
        scene.addWidget(embedded);
        zoom.show();
        settle();
        VERIFY(zoom.property("lunaFramed").toBool() == framed);
        if (framed)
            VERIFY(zoom.viewport()->geometry().top() >= 30);
        zoom.close();
    }
    qInfo() << "Luna tests finished, failures" << failures;
    return failures ? 1 : 0;
}
