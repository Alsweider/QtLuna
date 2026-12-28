// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunastyle.h"
#include "lunapaint.h"

#include <QCalendarWidget>
#include <QFrame>
#include <QPainter>
#include <QStyleOption>
#include <QTabBar>
#include <QTextCharFormat>

using namespace LunaPaint;

void LunaStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                            const QWidget *widget) const
{
    if (element == CE_ShapedFrame && widget && widget->property("_lunaLcdPalette").isValid()) {
        const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
        if (frame && frame->frameShape == QFrame::Box) {
            painter->save();
            painter->fillRect(frame->rect, frame->palette.brush(QPalette::Window));
            painter->setPen(frame->state & State_Enabled ? FieldBorder : DisabledBorder);
            painter->drawRect(frame->rect.adjusted(0, 0, -1, -1));
            painter->restore();
            return;
        }
    }

    if (element == CE_SizeGrip) {
        const auto *grip = qstyleoption_cast<const QStyleOptionSizeGrip *>(option);
        if (grip) {
            const bool left =
                grip->corner == Qt::BottomLeftCorner || grip->corner == Qt::TopLeftCorner;
            const bool top =
                grip->corner == Qt::TopLeftCorner || grip->corner == Qt::TopRightCorner;
            painter->save();
            painter->setClipRect(grip->rect, Qt::IntersectClip);
            painter->translate(left ? grip->rect.left() : grip->rect.right() + 1,
                               top ? grip->rect.top() : grip->rect.bottom() + 1);
            painter->scale(left ? -1 : 1, top ? -1 : 1);
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3 - i; ++j) {
                    const int x = -5 - i * 4, y = -5 - j * 4;
                    painter->fillRect(x + 1, y + 1, 2, 2, Qt::white);
                    painter->fillRect(x, y, 2, 2, QColor(0xb8b4a1));
                }
            }
            painter->restore();
            return;
        }
    }

    if (element == CE_Splitter) {
        painter->fillRect(option->rect, option->palette.brush(QPalette::Window));
        return;
    }

    if (element == CE_ToolBar || element == CE_MenuBarEmptyArea) {
        const QRect full = widget ? widget->rect() : option->rect;
        QLinearGradient surface(full.topLeft(), full.topRight());
        surface.setColorAt(0, QColor(0xf4f5f7));
        surface.setColorAt(.65, QColor(0xf0efe4));
        surface.setColorAt(1, QColor(0xece9d8));
        painter->fillRect(option->rect, surface);
        if (element == CE_ToolBar) {
            const bool horizontal = option->state & State_Horizontal;
            const QRect r = option->rect;
            painter->fillRect(r.left(), r.top(), horizontal ? r.width() : 1,
                              horizontal ? 1 : r.height(), Qt::white);
            painter->fillRect(horizontal ? r.left() : r.right(), horizontal ? r.bottom() : r.top(),
                              horizontal ? r.width() : 1, horizontal ? 1 : r.height(),
                              QColor(0xd8d2bd));
        }
        return;
    }

    // Give the calendar header a blue band while retaining the application's
    // custom date formats and Qt's locale-dependent weekday and week columns.
    if (element == CE_ItemViewItem && widget &&
        widget->objectName() == "qt_calendar_calendarview") {
        const auto *calendar = qobject_cast<const QCalendarWidget *>(widget->parentWidget());
        const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (calendar && item && item->index.isValid() && (item->state & State_Enabled)) {
            QStyleOptionViewItem copy = *item;
            const bool header =
                (item->index.row() == 0 &&
                 calendar->horizontalHeaderFormat() != QCalendarWidget::NoHorizontalHeader) ||
                (item->index.column() == 0 &&
                 calendar->verticalHeaderFormat() != QCalendarWidget::NoVerticalHeader);
            if (header && !calendar->headerTextFormat().hasProperty(QTextFormat::BackgroundBrush)) {
                copy.backgroundBrush = QColor(0x7a96df);
                if (!calendar->headerTextFormat().hasProperty(QTextFormat::ForegroundBrush))
                    copy.palette.setColor(QPalette::Text, Qt::white);
            }
            copy.palette.setColor(QPalette::Highlight, QColor(0x0054e3));
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
    }

    if (element == CE_PushButtonBevel) {
        const auto *btnOpt = qstyleoption_cast<const QStyleOptionButton *>(option);
        if (btnOpt && (btnOpt->features & QStyleOptionButton::Flat)) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        // The XP push button has a one-pixel outer bevel, including on the
        // default button. Do not shift the label or the hit rectangle.
        QRect face = option->rect;
        if (face.height() >= 23) {
            if (option->state & State_Enabled) {
                painter->save();
                painter->setRenderHint(QPainter::Antialiasing);
                painter->setPen(
                    QPen(gradient(face, Qt::Vertical, QColor(0xd6d1bc), QColor(0xfcfcf9)), 1));
                painter->setBrush(Qt::NoBrush);
                painter->drawRoundedRect(crisp(face), 3.5, 3.5);
                painter->restore();
            }
            face.adjust(1, 1, -1, -1);
        }
        drawLunaButton(painter, face, option->state & State_Enabled,
                       option->state & (State_Sunken | State_On), option->state & State_MouseOver,
                       btnOpt && (btnOpt->features & QStyleOptionButton::DefaultButton));
        if (btnOpt && (btnOpt->features & QStyleOptionButton::HasMenu)) {
            const QRect slot(face.right() - 14, face.center().y() - 5, 11, 11);
            arrowMark(painter, visualRect(option->direction, face, slot), Qt::DownArrow,
                      option->palette.color(QPalette::ButtonText), true);
        }
        return;
    }

    if (element == CE_ProgressBar) {
        const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
        if (bar) {
            drawControl(CE_ProgressBarGroove, bar, painter, widget);
            drawControl(CE_ProgressBarContents, bar, painter, widget);
            if (bar->textVisible)
                drawControl(CE_ProgressBarLabel, bar, painter, widget);
            return;
        }
    }

    if (element == CE_ProgressBarGroove) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        const QRect r = option->rect;
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(BarBorder);
        painter->setBrush(option->palette.brush(QPalette::Base));
        painter->drawRoundedRect(crisp(r), 1.5, 1.5);
        painter->fillRect(r.left() + 1, r.top() + 1, r.width() - 2, 1, QColor(0xe3e3da));
        painter->fillRect(r.left() + 1, r.top() + 2, 1, r.height() - 3, QColor(0xeeeeea));
        painter->restore();
        return;
    }

    if (element == CE_ProgressBarContents) {
        const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
        if (!pb)
            return;

        // Busy indicator (indeterminate progress): the base style draws it, in green
        if (pb->minimum == 0 && pb->maximum == 0) {
            QStyleOptionProgressBar copy = *pb;
            copy.palette.setColor(QPalette::Highlight, QColor(54, 194, 44));
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }

        const bool horizontal = pb->state & State_Horizontal;
        const QRect inner = option->rect.adjusted(2, 2, -2, -2);
        const qint64 span = qint64(pb->maximum) - pb->minimum;
        qreal fraction = span > 0 ? qreal(qint64(pb->progress) - pb->minimum) / span : 0;
        fraction = qBound(qreal(0), fraction, qreal(1));

        const bool reversed =
            pb->invertedAppearance != (horizontal && pb->direction == Qt::RightToLeft);
        if (inner.isEmpty())
            return;
        const int pitch = pixelMetric(PM_ProgressBarChunkWidth, pb, widget);
        const int blockWidth = pitch - 1;
        const int length = horizontal ? inner.width() : inner.height();
        const int filled = qRound(length * fraction);
        const bool forward = horizontal != reversed;

        painter->save();
        for (int d = 0; d < filled; d += pitch) {
            const int width = qMin(blockWidth, filled - d);
            const int offset = forward ? d : length - d - width;
            const QRectF b = horizontal
                                 ? QRectF(inner.left() + offset, inner.top(), width, inner.height())
                                 : QRectF(inner.left(), inner.top() + offset, inner.width(), width);
            QLinearGradient g(b.topLeft(), horizontal ? b.bottomLeft() : b.topRight());
            g.setColorAt(0, QColor(0xd5f6cc));
            g.setColorAt(.22, QColor(0x96e58e));
            g.setColorAt(.54, QColor(0x48bf3c));
            g.setColorAt(.78, QColor(0x77d66b));
            g.setColorAt(1, QColor(0xc9f1c0));
            painter->fillRect(b, g);
        }
        painter->restore();
        return;
    }

    if (element == CE_ProgressBarLabel) {
        const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
        if (!bar || !bar->textVisible || bar->text.isEmpty())
            return;
        painter->save();
        QRect area = bar->rect;
        if (!(bar->state & State_Horizontal)) {
            painter->translate(QRectF(area).center());
            painter->rotate(bar->bottomToTop ? -90 : 90);
            area = QRect(-area.height() / 2, -area.width() / 2, area.height(), area.width());
        }
        drawItemText(painter, area, bar->textAlignment | Qt::AlignVCenter, bar->palette,
                     bar->state & State_Enabled, bar->text, QPalette::Text);
        painter->restore();
        return;
    }

    // The XP list header has a flat centre and three shadow rows.
    if (element == CE_HeaderSection || element == CE_HeaderEmptyArea) {
        const auto *header = qstyleoption_cast<const QStyleOptionHeader *>(option);
        const bool horizontal = !header || header->orientation == Qt::Horizontal;
        const bool section = element == CE_HeaderSection;
        const bool enabled = section && (option->state & State_Enabled);
        const bool pressed = enabled && (option->state & State_Sunken);
        const bool hot = enabled && !pressed && (option->state & State_MouseOver);
        painter->save();
        painter->setClipRect(option->rect, Qt::IntersectClip);
        painter->translate(option->rect.topLeft());
        QSize size = option->rect.size();
        if (!horizontal) {
            painter->rotate(-90);
            painter->translate(-size.height(), 0);
            size.transpose();
        }
        const int w = size.width(), h = size.height();
        painter->fillRect(0, 0, w, h,
                          pressed ? QColor(0xdedbc8)
                          : hot   ? QColor(0xfaf9f4)
                                  : QColor(0xebeadb));
        painter->fillRect(0, 0, w, 1, pressed ? QColor(0xbab5a3) : QColor(Qt::white));
        painter->fillRect(0, h - 3, w, 1, hot ? QColor(0xffda80) : QColor(0xe2decd));
        painter->fillRect(0, h - 2, w, 1, hot ? QColor(0xffc73c) : QColor(0xd6d2c2));
        painter->fillRect(0, h - 1, w, 1, hot ? QColor(0xe68b2c) : QColor(0xcbc7b8));
        if (section && h > 8) {
            const int x = horizontal && option->direction == Qt::RightToLeft ? 0 : w - 2;
            painter->fillRect(x, 3, 1, h - 8, QColor(0xc7c5b2));
            painter->fillRect(x + 1, 3, 1, h - 8, Qt::white);
        }
        painter->restore();
        return;
    }

    if (element == CE_ToolBoxTabShape) {
        const auto r = option->rect;
        painter->fillRect(r, gradient(r, Qt::Vertical, Qt::white, QColor(0xebeada)));
        const bool hot = (option->state & State_Enabled) && (option->state & State_MouseOver);
        painter->fillRect(r.left(), r.bottom() - 1, r.width(), 2, hot ? Orange : GroupBorder);
        return;
    }

    if (element == CE_MenuItem || element == CE_MenuEmptyArea) {
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (mi->menuItemType == QStyleOptionMenuItem::Separator && mi->text.isEmpty()) {
                painter->fillRect(mi->rect, Qt::white);
                painter->fillRect(mi->rect.x() + 2, mi->rect.center().y(), mi->rect.width() - 4, 1,
                                  Shadow3D);
                return;
            }
            QStyleOptionMenuItem copy = *mi;
            copy.palette.setColor(QPalette::Button, Qt::white);
            copy.palette.setColor(QPalette::Window, Qt::white);
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
    }

    // Fill each menu entry from the same gradient as its surroundings.

    if (element == CE_MenuBarItem) {
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (mi) {
            const bool enabled = mi->state & State_Enabled;
            const bool isOpen = mi->state & (State_Selected | State_Sunken);
            drawControl(CE_MenuBarEmptyArea, option, painter, widget);
            if (enabled && isOpen)
                painter->fillRect(mi->rect, mi->palette.brush(QPalette::Highlight));
            int flags =
                Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
            if (!styleHint(SH_UnderlineShortcut, mi, widget))
                flags |= Qt::TextHideMnemonic;
            drawItemText(painter, mi->rect, flags, mi->palette, enabled, mi->text,
                         (enabled && isOpen) ? QPalette::HighlightedText : QPalette::ButtonText);
            return;
        }
    }

    if (element == CE_ComboBoxLabel) {
        const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (cb && !cb->editable && (cb->state & State_HasFocus) && (cb->state & State_Enabled)) {
            QStyleOptionComboBox copy = *cb;
            copy.palette.setColor(QPalette::ButtonText,
                                  cb->palette.color(QPalette::HighlightedText));
            copy.palette.setColor(QPalette::Text, cb->palette.color(QPalette::HighlightedText));
            painter->save();
            painter->setPen(cb->palette.color(QPalette::HighlightedText));
            QProxyStyle::drawControl(element, &copy, painter, widget);
            painter->restore();
            return;
        }
    }

    if (element == CE_TabBarTabShape) {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (tab) {
            painter->save();
            painter->translate(tab->rect.topLeft());
            QRect area(QPoint(), tab->rect.size());
            switch (tab->shape) {
            case QTabBar::RoundedSouth:
            case QTabBar::TriangularSouth:
                painter->translate(0, area.height());
                painter->scale(1, -1);
                break;
            case QTabBar::RoundedWest:
            case QTabBar::TriangularWest:
                painter->translate(0, area.height());
                painter->rotate(-90);
                area = area.transposed();
                break;
            case QTabBar::RoundedEast:
            case QTabBar::TriangularEast:
                painter->translate(area.width(), 0);
                painter->rotate(90);
                area = area.transposed();
                break;
            default:
                break;
            }

            const bool selected = tab->state & State_Selected;
            const bool hovered = (tab->state & State_Enabled) && (tab->state & State_MouseOver);

            if (!selected)
                area.adjust(0, 2, 0, 0); // unselected tabs sit lower
            else
                area.adjust(0, 0, 0, 1); // the selected tab covers the edge of the page

            const QRectF f = QRectF(area).adjusted(0.5, 0.5, -0.5, 0);
            QPainterPath path;
            path.moveTo(f.left(), f.bottom());
            path.lineTo(f.left(), f.top() + 3);
            path.quadTo(f.left(), f.top(), f.left() + 3, f.top());
            path.lineTo(f.right() - 3, f.top());
            path.quadTo(f.right(), f.top(), f.right(), f.top() + 3);
            path.lineTo(f.right(), f.bottom());

            painter->setRenderHint(QPainter::Antialiasing);
            painter->save();
            painter->setClipPath(path, Qt::IntersectClip);
            if (selected) {
                painter->fillRect(area, QColor(0xfcfcfe));
            } else {
                // Inactive tabs use the upper part of the button face.
                buttonFace(painter, area.adjusted(0, 1, 0, 2));
            }
            if (selected || hovered) {
                const int y = area.top();
                painter->fillRect(0, y, area.width(), 1, QColor(0xe68b2c));
                painter->fillRect(0, y + 1, area.width(), 1, QColor(0xffc83c));
                painter->fillRect(0, y + 2, area.width(), 1, QColor(0xffc73c));
            }
            painter->restore();
            const auto edge = selected || hovered
                                  ? gradient(QRectF(0, area.top(), 1, 4), Qt::Vertical,
                                             QColor(0xe68b2c), TabBorder)
                                  : gradient(f, Qt::Vertical, QColor(0x91a7b4), QColor(0x91a7b4));
            painter->strokePath(path, QPen(edge, 1));
            painter->restore();
            return;
        }
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}
