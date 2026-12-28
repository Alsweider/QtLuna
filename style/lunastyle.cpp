// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunastyle.h"
#include "lunaautoframe.h"
#include "lunaframe.h"
#include "lunapaint.h"

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDial>
#include <QEvent>
#include <QFontDatabase>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHeaderView>
#include <QLCDNumber>
#include <QPainter>
#include <QScrollBar>
#include <QStyleOption>
#include <QTabBar>
#include <QTimer>

using namespace LunaPaint;

static QFont lunaFont()
{
    QFont font("Tahoma", 8);
    font.setHintingPreference(QFont::PreferFullHinting);
    return font;
}

void LunaStyle::polish(QApplication *app)
{
    QProxyStyle::polish(app);
    // Tahoma 8 pt, the Windows XP font (only if installed)
    if (QFontDatabase::families().contains("Tahoma")) {
        const QFont font = lunaFont();
        m_previousFont = app->font();
        app->setFont(font);
        m_appliedFont = app->font();
        m_fontChanged = true;
    }

    if (m_autoFrame && !m_autoFrameFilter) {
        auto *filter = new LunaAutoFrame(app);
        m_autoFrameFilter = filter;
        app->installEventFilter(filter);
        filter->wrapExisting();
    }
}

void LunaStyle::unpolish(QApplication *app)
{
    if (m_autoFrameFilter) {
        m_autoFrameFilter->detachAll();
        delete m_autoFrameFilter;
    }
    if (m_fontChanged && app->font() == m_appliedFont)
        app->setFont(m_previousFont);
    m_fontChanged = false;
    QProxyStyle::unpolish(app);
}

static void applyLunaPalette(QPalette &pal)
{
    pal.setColor(QPalette::Base, Qt::white);
    pal.setColor(QPalette::Text, Qt::black);
    pal.setColor(QPalette::WindowText, Qt::black);
    pal.setColor(QPalette::ButtonText, Qt::black);
    pal.setColor(QPalette::Window, QColor(236, 233, 216)); // Luna beige
    pal.setColor(QPalette::Button, QColor(236, 233, 216));
    pal.setColor(QPalette::Highlight, QColor(49, 106, 197)); // Luna blue
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::AlternateBase, QColor(241, 239, 226));

    // Edges of classic sunken areas (separators, frames)
    pal.setColor(QPalette::Light, Qt::white);
    pal.setColor(QPalette::Midlight, QColor(241, 239, 226));
    pal.setColor(QPalette::Mid, QColor(197, 194, 184));
    pal.setColor(QPalette::Dark, Shadow3D);
    pal.setColor(QPalette::Shadow, QColor(113, 111, 100));

    pal.setColor(QPalette::ToolTipBase, QColor(255, 255, 225));
    pal.setColor(QPalette::ToolTipText, Qt::black);

    // disabled elements: grey text, beige background
    pal.setColor(QPalette::Disabled, QPalette::WindowText, DisabledText);
    pal.setColor(QPalette::Disabled, QPalette::Text, DisabledText);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, DisabledText);
    pal.setColor(QPalette::Disabled, QPalette::Base, QColor(236, 233, 216));
}

QPalette LunaStyle::standardPalette() const
{
    // Designer requests a palette from the style without changing its own.
    QPalette pal = QProxyStyle::standardPalette();
    applyLunaPalette(pal);
    return pal;
}

void LunaStyle::polish(QPalette &pal)
{
    QProxyStyle::polish(pal);
    applyLunaPalette(pal);
}

// Qt Designer can polish a form as a child, then reparent it or put it in a
// graphics proxy. Test the final window only after Designer has shown it.
static QWidget *previewWindow(QWidget *form)
{
    if (form->isWindow() && form->property("_q_custom_style_disabled").toBool())
        return form;
    if (auto *proxy = form->graphicsProxyWidget()) {
        if (auto *scene = proxy->scene()) {
            for (auto *view : scene->views()) {
                if (view->isWindow() && view->property("_q_custom_style_disabled").toBool())
                    return view;
            }
        }
    }
    return nullptr;
}

bool LunaStyle::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Show && !m_autoFrameFilter) {
        auto *w = qobject_cast<QWidget *>(watched);
        if (w && (w->isWindow() || w->graphicsProxyWidget()) &&
            !w->property("lunaFramed").toBool()) {
            // A style sheet may wrap this style. Keep the actual wrapper for
            // the identity check instead of assuming widget->style() == this.
            QTimer::singleShot(
                0, this, [this, form = QPointer<QWidget>(w), style = QPointer<QStyle>(w->style())] {
                    if (!form || !form->isVisible() || !style || form->style() != style)
                        return;
                    QWidget *window = previewWindow(form);
                    if (!window || !window->isVisible() || window->property("lunaFramed").toBool())
                        return;
                    if (!form->testAttribute(Qt::WA_SetFont) &&
                        QFontDatabase::families().contains("Tahoma"))
                        form->setFont(lunaFont());
                    if (m_autoFrame && !form->property("lunaNoFrame").toBool() &&
                        !window->windowFlags().testFlag(Qt::FramelessWindowHint) &&
                        (window->windowType() == Qt::Window || window->windowType() == Qt::Dialog))
                        LunaFrame::attach(window);
                });
        }
    }
    return QProxyStyle::eventFilter(watched, event);
}

void LunaStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    if (QApplication::style() != this && !m_autoFrameFilter)
        widget->installEventFilter(this);
    // QLCDNumber paints its own segments. Give its default outline enough
    // contrast, preserving custom palettes and the selected segment style.
    if (qobject_cast<QLCDNumber *>(widget) && !widget->testAttribute(Qt::WA_SetPalette)) {
        auto lcd = widget->palette();
        lcd.setColor(QPalette::Window, QColor(0xe6edf4));
        lcd.setColor(QPalette::WindowText, ButtonBorder);
        lcd.setColor(QPalette::Light, QColor(0x446181));
        lcd.setColor(QPalette::Dark, QColor(0x102e52));
        for (auto role : {QPalette::WindowText, QPalette::Light, QPalette::Dark})
            lcd.setColor(QPalette::Disabled, role, DisabledText);
        widget->setPalette(lcd);
        widget->setProperty("_lunaLcdPalette", widget->palette());
    }
    // without this attribute Qt reports no hover (State_MouseOver) to the classic style
    if (!widget->testAttribute(Qt::WA_Hover) &&
        (qobject_cast<QAbstractButton *>(widget) || qobject_cast<QComboBox *>(widget) ||
         qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QSlider *>(widget) ||
         qobject_cast<QScrollBar *>(widget) || qobject_cast<QDial *>(widget) ||
         qobject_cast<QTabBar *>(widget) || qobject_cast<QHeaderView *>(widget))) {
        widget->setProperty("_lunaHover", true);
        widget->setAttribute(Qt::WA_Hover, true);
    }
}

void LunaStyle::unpolish(QWidget *widget)
{
    widget->removeEventFilter(this);
    if (const auto lcd = widget->property("_lunaLcdPalette"); lcd.isValid()) {
        // Inherited roles may already belong to the incoming application style.
        // Leave an explicit override made after polish untouched.
        const QPalette current = widget->palette();
        const QPalette applied = lcd.value<QPalette>();
        bool ours = current.resolveMask() == applied.resolveMask();
        for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
            for (auto role :
                 {QPalette::Window, QPalette::WindowText, QPalette::Light, QPalette::Dark})
                ours &= current.brush(group, role) == applied.brush(group, role);
        if (ours)
            widget->setPalette(QPalette());
        widget->setProperty("_lunaLcdPalette", QVariant());
    }
    if (widget->property("_lunaHover").toBool()) {
        widget->setAttribute(Qt::WA_Hover, false);
        widget->setProperty("_lunaHover", QVariant());
    }
    QProxyStyle::unpolish(widget);
}

// Small folder and page icons for standard Qt actions. Applications can
// still supply their own QIcon or use a platform file icon provider.
QIcon LunaStyle::standardIcon(StandardPixmap id, const QStyleOption *option,
                              const QWidget *widget) const
{
    const bool folder = id == SP_DirIcon || id == SP_DirClosedIcon || id == SP_DirOpenIcon;
    if (!folder && id != SP_FileIcon)
        return QProxyStyle::standardIcon(id, option, widget);

    QIcon result;
    for (int size : {16, 24, 32, 48}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.scale(size / 16., size / 16.);
        p.setRenderHint(QPainter::Antialiasing);
        if (folder) {
            p.setPen(QPen(QColor(0xb58326), .8));
            p.setBrush(QColor(0xf6c859));
            p.drawPolygon(QPolygonF{{1, 2.5}, {6, 2.5}, {7.5, 4}, {14, 4}, {14, 13.5}, {1, 13.5}});
            p.fillRect(QRectF(2, 5, 11, 7), QColor(0xfffdf1));
            const qreal shift = id == SP_DirOpenIcon ? 1.5 : 0;
            auto face =
                gradient(QRectF(1, 5, 13, 9), Qt::Vertical, QColor(0xfff6b6), QColor(0xf1b541));
            face.setColorAt(.28, QColor(0xffdf79));
            p.setBrush(face);
            p.drawPolygon(QPolygonF{{1 + shift, 6.5}, {14 + shift, 5.5}, {14, 13.5}, {1, 14}});
            p.setPen(QPen(QColor(0xfff8cf), .8));
            p.drawLine(QPointF(2 + shift, 7), QPointF(13 + shift, 6.3));
        } else {
            p.setPen(QPen(QColor(0x637b97), .9));
            p.setBrush(gradient(QRectF(3, 1, 10, 14), Qt::Horizontal, Qt::white, QColor(0xd0e3fa)));
            p.drawPolygon(QPolygonF{{3, 1}, {10, 1}, {13, 4}, {13, 15}, {3, 15}});
            p.drawPolyline(QPolygonF{{10, 1}, {10, 4}, {13, 4}});
            for (int y : {6, 8, 10, 12})
                p.fillRect(QRectF(5, y, y == 12 ? 4 : 6, .8), QColor(0x5890bc));
        }
        p.end();
        result.addPixmap(pixmap);
    }
    return result;
}
