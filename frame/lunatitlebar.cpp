// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunatitlebar.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>
#include <QWhatsThis>
#include <QWindow>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace LunaChrome {
bool canResize(const QWidget *w, Qt::Orientation orientation)
{
    if (w->windowFlags().testFlag(Qt::MSWindowsFixedSizeDialogHint))
        return false;
    return orientation == Qt::Horizontal ? w->minimumWidth() < w->maximumWidth()
                                         : w->minimumHeight() < w->maximumHeight();
}

bool canMaximize(const QWidget *w)
{
    return w->windowFlags().testFlag(Qt::WindowMaximizeButtonHint)
        && canResize(w, Qt::Horizontal) && canResize(w, Qt::Vertical);
}

void drawBorder(QPainter &p, const QRect &rect, bool active, bool dialog)
{
    // Outer keyline, reflected light, enamel and a dark lip against the client.
    static constexpr QRgb left[]   = {0x0019cf, 0x0731d8, 0x166aee, 0x0855dd};
    static constexpr QRgb right[]  = {0x00138c, 0x001ea1, 0x003ddd, 0x0048f1};
    static constexpr QRgb dlgLeft[] = {0x0831d8, 0x166aee, 0x0855dd};
    static constexpr QRgb dlgRight[] = {0x00138c, 0x001da1, 0x003edc};
    static constexpr QRgb dlgBottom[] = {0x00138c, 0x001ea0, 0x0048f1};
    static constexpr QRgb fadedLeft[] = {0x5b68cd, 0x7480dc, 0x758cdd, 0x758cdc};
    static constexpr QRgb fadedRight[] = {0x4f53bc, 0x6d74cd, 0x7587dd, 0x7586dc};
    const auto *l = !active ? fadedLeft : dialog ? dlgLeft : left;
    const auto *rgt = !active ? fadedRight : dialog ? dlgRight : right;
    const auto *base = !active ? fadedRight : dialog ? dlgBottom : right;
    for (int i = 0; i < (dialog ? 3 : 4); ++i) {
        const QRect r = rect.adjusted(i, 0, -i, -i);
        p.fillRect(r.left(), 0, 1, r.height(), QColor(l[i]));
        p.fillRect(r.right(), 0, 1, r.height(), QColor(rgt[i]));
        p.fillRect(r.left(), r.bottom(), r.width(), 1, QColor(base[i]));
    }
}
}

void LunaChrome::drawButton(QPainter &p, const QRect &target, Symbol symbol, bool active,
                            bool enabled, bool down, bool hot)
{
    p.save();
    p.translate(target.topLeft());
    p.scale(target.width()/21.0, target.height()/21.0);
    const bool red = symbol == Symbol::Close;
    p.setRenderHint(QPainter::Antialiasing);
    if (!enabled || (!active && !hot))
        p.setOpacity(enabled ? 0.63 : 0.42);

    // A white rim, deep lower bevel and an off-centre highlight.
    const QRectF face(0.5, 0.5, 20, 20);
    QRadialGradient enamel(down ? QPointF(16, 18) : QPointF(3.5, 3.5), 22);
    if (red) {
        enamel.setColorAt(0, hot ? QColor(0xffdfb8) : QColor(0xefa18d));
        enamel.setColorAt(.38, QColor(hot ? 0xff8050 : 0xe76f54));
        enamel.setColorAt(.73, QColor(hot ? 0xf34a1d : 0xe35b39));
        enamel.setColorAt(1, QColor(0xc6370e));
    } else {
        enamel.setColorAt(0, QColor(hot ? 0xd4e7ff : 0x9ab7fa));
        enamel.setColorAt(.42, QColor(hot ? 0x84b0ff : 0x5d8af7));
        enamel.setColorAt(.77, QColor(hot ? 0x437ffc : 0x316bf4));
        enamel.setColorAt(1, QColor(0x1045be));
    }
    p.setBrush(enamel);
    p.setPen(QPen(Qt::white, 1));
    p.drawRoundedRect(face, 3, 3);
    QLinearGradient bevel(2, 1, 15, 20);
    bevel.setColorAt(0, red ? QColor(231,113,85) : QColor(96,140,247));
    bevel.setColorAt(.46, QColor(255,255,255,5));
    bevel.setColorAt(1, red ? QColor(155,35,6,213) : QColor(7,46,158,210));
    p.setPen(QPen(bevel, 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(face.adjusted(1,1,-1,-1), 2, 2);
    if (down) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 55, 62));
        p.drawRoundedRect(face.adjusted(1,1,-1,-1), 2, 2);
        p.translate(1,1);
    }

    // Draw the marks on the logical pixel grid, independent of symbol fonts.
    p.setRenderHint(QPainter::Antialiasing, false);
    auto box = [&p](int x, int y, int w, int h) {
        p.fillRect(x, y, w, 3, Qt::white);
        p.fillRect(x, y+3, 1, h-3, Qt::white);
        p.fillRect(x+w-1, y+3, 1, h-3, Qt::white);
        p.fillRect(x, y+h-1, w, 1, Qt::white);
    };
    switch (symbol) {
    case Symbol::Minimize:
        p.fillRect(5, 13, 7, 3, Qt::white);
        break;
    case Symbol::Maximize:
        box(5, 5, 11, 11);
        break;
    case Symbol::Restore:
        p.fillRect(8, 4, 9, 2, Qt::white);
        p.fillRect(8, 6, 1, 1, Qt::white);
        p.fillRect(16, 6, 1, 7, Qt::white);
        p.fillRect(14, 12, 2, 1, Qt::white);
        box(4, 8, 9, 9);
        break;
    case Symbol::Close:
        for (int row = 0; row < 11; ++row) {
            const int extent = qAbs(5 - row);
            const int radius = extent == 5 ? 0 : 1;
            const int offset = qMin(4, extent);
            for (int direction : {-1, 1})
                p.fillRect(10 + direction * offset - radius, 5 + row, 2 * radius + 1, 1, Qt::white);
        }
        break;
    case Symbol::Help:
        p.setPen(Qt::white);
        p.setFont(QFont("Tahoma", 10, QFont::Bold));
        p.drawText(QRect(0,0,21,21), Qt::AlignCenter, "?");
        break;
    }
    p.restore();
}

void LunaChrome::drawCaption(QPainter &p, const QRect &target, bool active)
{
    p.save();
    p.translate(target.topLeft());
    const int w = target.width(), h = target.height();
    {
        // Measured at the centre of an XP Professional caption, 96 dpi.
        // Fill individual logical rows to avoid half-pixel gradient sampling.
        static constexpr QRgb rows[] = {
            0x0058ee, 0x3f97ff, 0x2b90ff, 0x0372ff, 0x0365f1, 0x005ce9,
            0x0058e6, 0x0054e3, 0x0054e3, 0x0054e3, 0x0055e5, 0x0055e5,
            0x0055e5, 0x0055e5, 0x0055e5, 0x0055ea, 0x0055ea, 0x0058ee,
            0x005bf2, 0x005af5, 0x0060f9, 0x0164f9, 0x026afe, 0x026afe,
            0x026afe, 0x026afe, 0x0065fd, 0x0060fc, 0x004de3, 0x0043cf
        };
        static constexpr QRgb inactiveRows[] = {
            0x688de0, 0x98b2e8, 0x9db9eb, 0x8aace7, 0x7ea2e4, 0x7b9de1,
            0x7a99e0, 0x7996de, 0x7996de, 0x7996de, 0x7a96df, 0x7a96df,
            0x7a96df, 0x7a96e0, 0x7b97e0, 0x7b99e1, 0x7b99e1, 0x7d9be3,
            0x7d9be3, 0x7f9fe6, 0x7fa2e6, 0x80a5e7, 0x81a7e8, 0x82a9e9,
            0x82a9e9, 0x81a7e8, 0x80a5e7, 0x7e9de5, 0x7a93df, 0x7a93df
        };
        for (int y = 0; y < h; ++y) {
            const int index = h == 29 ? y + int(y >= 14) : y * 30 / h;
            p.fillRect(0, y, w, 1, QColor(active ? rows[index] : inactiveRows[index]));
        }
    }
    p.restore();
}

namespace {
using LunaChrome::Symbol;

class CaptionButton final : public QToolButton
{
public:
    CaptionButton(Symbol symbol, QWidget *parent) : QToolButton(parent), m_symbol(symbol)
    {
        setFixedSize(21, 21);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover);
        setSymbol(symbol);
    }

    void setSymbol(Symbol symbol)
    {
        m_symbol = symbol;
        static constexpr const char *names[] = {
            QT_TRANSLATE_NOOP("LunaTitleBar", "Minimize"),
            QT_TRANSLATE_NOOP("LunaTitleBar", "Maximize"),
            QT_TRANSLATE_NOOP("LunaTitleBar", "Restore"),
            QT_TRANSLATE_NOOP("LunaTitleBar", "What's This?"),
            QT_TRANSLATE_NOOP("LunaTitleBar", "Close")
        };
        const QString label = QApplication::translate("LunaTitleBar", names[int(symbol)]);
        setAccessibleName(label);
        setToolTip(label);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        LunaChrome::drawButton(p, rect(), m_symbol, window()->isActiveWindow(),
                               isEnabled(), isDown(), isEnabled() && underMouse());
    }

private:
    Symbol m_symbol;
};
}

LunaTitleBar::LunaTitleBar(QWidget *window)
    : QWidget(window), m_window(window)
{
    setObjectName("lunaTitleBar");
    setLayoutDirection(Qt::LeftToRight);
    auto *box = new QHBoxLayout(this);
    const bool dialog = LunaChrome::isDialog(window);
    // 21px square buttons centred at y=16 (15 for dialogs).
    box->setContentsMargins(0, dialog ? 2 : 3, dialog ? 5 : 6, 0);
    box->setSpacing(2);
    box->addStretch();
    auto add = [this, box](Symbol symbol, const char *name) {
        auto *button = new CaptionButton(symbol, this);
        button->setObjectName(name);
        box->addWidget(button);
        return button;
    };
    m_minimize = add(Symbol::Minimize, "lunaMinimize");
    m_maximize = add(Symbol::Maximize, "lunaMaximize");
    m_help = add(Symbol::Help, "lunaHelp");
    m_close = add(Symbol::Close, "lunaClose");
    connect(m_minimize, &QToolButton::clicked, window, &QWidget::showMinimized);
    connect(m_maximize, &QToolButton::clicked, this, &LunaTitleBar::toggleMaximize);
    connect(m_help, &QToolButton::clicked, this, [] { QWhatsThis::enterWhatsThisMode(); });
    connect(m_close, &QToolButton::clicked, window, &QWidget::close);
    auto *shortcut = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Space), this);
    connect(shortcut, &QShortcut::activated, this, [this] { systemMenu(mapToGlobal(QPoint(0, height()))); });
    updateState();
}

bool LunaTitleBar::hasIcon() const
{
    return m_window->windowFlags().testFlag(Qt::WindowSystemMenuHint)
        && (m_window->windowType() == Qt::Window || !m_window->windowIcon().isNull());
}

void LunaTitleBar::updateState()
{
    const auto flags = m_window->windowFlags();
    const bool min = flags.testFlag(Qt::WindowMinimizeButtonHint);
    const bool max = flags.testFlag(Qt::WindowMaximizeButtonHint);
    const bool help = flags.testFlag(Qt::WindowContextHelpButtonHint);
    const bool close = flags.testFlag(Qt::WindowCloseButtonHint);
    m_minimize->setVisible(min || max);
    m_minimize->setEnabled(min);
    m_maximize->setVisible(min || max);
    m_maximize->setEnabled(LunaChrome::canMaximize(m_window) || m_window->isMaximized());
    static_cast<CaptionButton *>(m_maximize)->setSymbol(m_window->isMaximized()
        ? Symbol::Restore : Symbol::Maximize);
    m_help->setVisible(help && !min && !max);
    m_close->setVisible(close || flags.testFlag(Qt::WindowSystemMenuHint));
    m_close->setEnabled(close);
    for (auto *button : {m_minimize, m_maximize, m_help, m_close})
        button->update();
    update();
}

void LunaTitleBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const bool active = m_window->isActiveWindow();
    const bool max = m_window->isMaximized();
    const int w = width(), h = height();
    LunaChrome::drawCaption(p, rect(), active);
    if (!max) {
        QLinearGradient side(0, 0, 7, 0);
        side.setColorAt(0, QColor(0, 22, 126, active ? 195 : 100));
        side.setColorAt(.4, QColor(0, 48, 187, 120));
        side.setColorAt(1, Qt::transparent);
        p.fillRect(0, 5, 6, h-5, side);
        p.save();
        p.translate(w, 0);
        p.scale(-1, 1);
        p.fillRect(0, 5, 6, h-5, side);
        p.restore();
        // The window mask already cuts the corners. Fade the enamel toward
        // those steps without putting a second curved line on top of them.
        for (int y = 0; y < 7; ++y) {
            static constexpr int inset[] = {5, 3, 2, 1, 1, 0, 0};
            const int x = inset[y];
            QLinearGradient corner(x, 0, 23, 0);
            corner.setColorAt(0, QColor(active ? (y < 3 ? 0x004bcd : 0x0032c1) : 0x607acb));
            corner.setColorAt(0.35, QColor(active ? 0x0053da : 0x6b87cf).lighter(y == 1 || y == 2 ? 132 : 100));
            corner.setColorAt(1, Qt::transparent);
            p.fillRect(0, y, 23, 1, corner);
            p.save();
            p.translate(w, 0);
            p.scale(-1, 1);
            p.fillRect(0, y, 23, 1, corner);
            p.restore();
        }
    }

    int left = 7;
    if (hasIcon()) {
        auto icon = m_window->windowIcon();
        if (icon.isNull())
            icon = style()->standardIcon(QStyle::SP_TitleBarMenuButton, nullptr, this);
        icon.paint(&p, QRect(6, (h-16)/2 + 1, 16, 16));
        left = 26;
    }
    int right = w - 5;
    for (auto *button : {m_minimize, m_maximize, m_help, m_close}) {
        if (!button->isHidden()) {
            right = qMin(right, button->x() - 4);
            p.fillRect(button->geometry().adjusted(2, 21, -2, 1), QColor(0, 27, 119, 130));
        }
    }
    if (right <= left)
        return;
    QFont font("Trebuchet MS", 10, QFont::Bold);
    font.setHintingPreference(QFont::PreferFullHinting);
    font.setStyleStrategy(QFont::PreferAntialias);
    p.setFont(font);
    QString caption = m_window->windowTitle();
    caption.replace("[*]", m_window->isWindowModified() ? "*" : "");
    const QRect textArea(left, 2, right-left, h);
    const QString text = p.fontMetrics().elidedText(caption, Qt::ElideRight, textArea.width());
    const int flags = Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine;
    if (active) {
        p.setPen(QColor(0, 30, 115, 235));
        p.drawText(textArea.translated(1, 1), flags, text);
    }
    p.setPen(active ? QColor(Qt::white) : QColor(0xd8e4f8));
    p.drawText(textArea, flags, text);
}

void LunaTitleBar::toggleMaximize()
{
    if (m_window->isMaximized())
        m_window->showNormal();
    else if (LunaChrome::canMaximize(m_window))
        m_window->showMaximized();
}

void LunaTitleBar::systemMenu(const QPoint &pos)
{
    if (!m_window->windowFlags().testFlag(Qt::WindowSystemMenuHint) || isHidden())
        return;
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const bool max = m_window->isMaximized();
    auto *restore = menu->addAction(QApplication::translate("LunaTitleBar", "&Restore"), m_window, &QWidget::showNormal);
    restore->setEnabled(max);
#ifdef Q_OS_WIN
    auto command = [this](WPARAM action) {
        PostMessageW(reinterpret_cast<HWND>(m_window->winId()), WM_SYSCOMMAND, action, 0);
    };
    menu->addAction(QApplication::translate("LunaTitleBar", "&Move"), [command] { command(SC_MOVE); })->setEnabled(!max);
    menu->addAction(QApplication::translate("LunaTitleBar", "&Size"),
                    [command] { command(SC_SIZE); })->setEnabled(!max &&
        (LunaChrome::canResize(m_window, Qt::Vertical) || LunaChrome::canResize(m_window, Qt::Horizontal)));
#endif
    menu->addAction(QApplication::translate("LunaTitleBar", "Mi&nimize"), m_window, &QWidget::showMinimized)
        ->setEnabled(m_window->windowFlags().testFlag(Qt::WindowMinimizeButtonHint));
    menu->addAction(QApplication::translate("LunaTitleBar", "Ma&ximize"), m_window, &QWidget::showMaximized)
        ->setEnabled(!max && LunaChrome::canMaximize(m_window));
    menu->addSeparator();
    menu->addAction(QApplication::translate("LunaTitleBar", "&Close\tAlt+F4"),
                    m_window, &QWidget::close)->setEnabled(m_close->isEnabled());
    menu->popup(pos);
}

void LunaTitleBar::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::RightButton)
        systemMenu(e->globalPosition().toPoint());
    else if (e->button() == Qt::LeftButton && hasIcon() && e->position().x() < 24)
        systemMenu(mapToGlobal(QPoint(0, height())));
    else if (e->button() == Qt::LeftButton && m_window->windowHandle())
        m_window->windowHandle()->startSystemMove();
}

void LunaTitleBar::mouseDoubleClickEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
        if (hasIcon() && e->position().x() < 24) {
            if (m_close->isEnabled())
                m_window->close();
        } else {
            toggleMaximize();
        }
    }
}
