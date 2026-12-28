// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunastyle.h"
#include "lunapaint.h"
#include "lunatitlebar.h"

#include <QMdiSubWindow>
#include <QPainter>
#include <QStyleOption>
#include <QToolButton>

using namespace LunaPaint;

void LunaStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                              QPainter *painter, const QWidget *widget) const
{
    const bool enabled = option->state & State_Enabled;
    const bool hovered = option->state & State_MouseOver;
    const bool pressed = option->state & State_Sunken;

    switch (element) {

    case PE_FrameLineEdit: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->setPen(enabled ? FieldBorder : DisabledBorder);
        painter->setBrush(option->palette.brush(QPalette::Base));
        painter->drawRect(option->rect.adjusted(0, 0, -1, -1));
        painter->restore();
        return;
    }

    case PE_Frame: {
        if (option->state & State_Sunken) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, false);
            painter->setPen(enabled ? FieldBorder : DisabledBorder);
            painter->setBrush(Qt::NoBrush);
            painter->drawRect(option->rect.adjusted(0, 0, -1, -1));
            painter->restore();
            return;
        }
        break;
    }

    case PE_FrameTabWidget: {
        painter->save();
        painter->setPen(TabBorder);
        auto surface = gradient(option->rect, Qt::Vertical, QColor(0xfcfcfe), QColor(0xf4f3ee));
        surface.setColorAt(.55, QColor(0xf7f6f3));
        painter->setBrush(surface);
        painter->drawRect(option->rect.adjusted(0, 0, -1, -1));
        painter->setPen(QColor(0xfcfcfe));
        painter->drawRect(option->rect.adjusted(1, 1, -2, -2));
        painter->restore();
        return;
    }

    case PE_FrameWindow:
        if (const auto *sub = qobject_cast<const QMdiSubWindow *>(widget)) {
            const bool active = sub->windowState() & Qt::WindowActive;
            painter->fillRect(option->rect.left(), option->rect.top(), option->rect.width(), 4,
                              active ? QColor(0x0058ee) : QColor(0x688de0));
            LunaChrome::drawBorder(*painter, option->rect, active, false);
            return;
        }
        break;

    case PE_IndicatorBranch: {
        const QRect r = option->rect;
        const QPoint c = r.center();
        const bool rtl = option->direction == Qt::RightToLeft;
        const auto state = option->state;
        painter->save();
        painter->setClipRect(r, Qt::IntersectClip);
        painter->setPen(QColor(0x808080));
        const int bottom = (state & State_Sibling) ? r.bottom() : c.y();
        if (state & (State_Item | State_Children | State_Sibling))
            for (int y = r.top(); y <= bottom; y += 2)
                painter->drawPoint(c.x(), y);
        if (state & (State_Item | State_Children))
            for (int x = c.x(); rtl ? x >= r.left() : x <= r.right(); x += rtl ? -2 : 2)
                painter->drawPoint(x, c.y());
        if (state & State_Children) {
            const QRect box(c.x() - 4, c.y() - 4, 9, 9);
            painter->setBrush(gradient(box, Qt::Vertical, Qt::white, QColor(0xebeada)));
            painter->setPen(enabled ? QColor(0x8b9cac) : DisabledBorder);
            painter->drawRect(box.adjusted(0, 0, -1, -1));
            const QColor ink = enabled ? QColor(Qt::black) : DisabledText;
            painter->fillRect(c.x() - 2, c.y(), 5, 1, ink);
            if (!(state & State_Open))
                painter->fillRect(c.x(), c.y() - 2, 1, 5, ink);
        }
        painter->restore();
        return;
    }

    case PE_IndicatorHeaderArrow: {
        const auto *header = qstyleoption_cast<const QStyleOptionHeader *>(option);
        if (!header || header->sortIndicator == QStyleOptionHeader::None)
            break;
        const auto c = option->rect.center();
        const int direction = header->sortIndicator == QStyleOptionHeader::SortUp ? 1 : -1;
        for (int i = 0; i < 4; ++i)
            painter->fillRect(c.x() - i, c.y() + (i - 2) * direction, i * 2 + 1, 1,
                              QColor(0xaca899));
        return;
    }

    case PE_PanelToolBar:
        drawControl(CE_ToolBar, option, painter, widget);
        return;

    case PE_IndicatorToolBarSeparator:
    case PE_IndicatorToolBarHandle: {
        const bool horizontal = option->state & State_Horizontal;
        const bool handle = element == PE_IndicatorToolBarHandle;
        painter->save();
        painter->translate(option->rect.topLeft());
        QSize size = option->rect.size();
        if (!horizontal) {
            painter->rotate(90);
            painter->translate(0, -size.width());
            size.transpose();
        }
        const int x = size.width() / 2 - 1;
        for (int y = 3; y < size.height() - 3; y += handle ? 4 : 1) {
            const int d = handle ? 2 : 1;
            painter->fillRect(x + 1, y + d - 1, d, d, Qt::white);
            painter->fillRect(x, y, d, d, handle ? QColor(0x9d9b8b) : QColor(0xd8d2bd));
        }
        painter->restore();
        return;
    }

    case PE_PanelButtonTool: {
        const auto *tb = qobject_cast<const QToolButton *>(widget);
        const bool flat = tb && tb->autoRaise();
        const bool isOn = option->state & State_On;
        if (flat && !(enabled && (hovered || pressed || isOn)))
            return;
        drawLunaButton(painter, option->rect, enabled, pressed || isOn, hovered, false);
        return;
    }

    case PE_PanelMenu:
        painter->fillRect(option->rect, Qt::white);
        return;

    case PE_FrameMenu: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->setPen(Shadow3D);
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(option->rect.adjusted(0, 0, -1, -1));
        painter->restore();
        return;
    }

    case PE_PanelMenuBar:
        drawControl(CE_MenuBarEmptyArea, option, painter, widget);
        return;

    case PE_PanelStatusBar: {
        const QRect r = option->rect;
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, QColor(0xd7d4c5));
        g.setColorAt(.10, QColor(0xeeebd9));
        g.setColorAt(.16, QColor(0xece9d8));
        g.setColorAt(.58, QColor(0xece9d8));
        g.setColorAt(.86, QColor(0xe7e4d1));
        g.setColorAt(1, QColor(0xd9d6c0));
        painter->fillRect(r, g);
        return;
    }
    case PE_FrameStatusBarItem: {
        const QRect r = option->rect.adjusted(0, 2, 0, -2);
        const int x = option->direction == Qt::RightToLeft ? r.left() : r.right() - 1;
        painter->fillRect(x, r.top(), 1, r.height(), QColor(0xc9c5b2));
        painter->fillRect(x + 1, r.top(), 1, r.height(), Qt::white);
        return;
    }

    case PE_IndicatorItemViewItemCheck:
    case PE_IndicatorCheckBox: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const QRectF r = crisp(option->rect);

        QLinearGradient vl(r.topLeft(), r.bottomRight());
        if (!enabled) {
            vl.setColorAt(0, QColor(245, 244, 234));
            vl.setColorAt(1, QColor(245, 244, 234));
        } else if (pressed) {
            vl.setColorAt(0, Qt::white);
            vl.setColorAt(1, QColor(220, 220, 215));
        } else {
            vl.setColorAt(0, QColor(0xdcdcd7));
            vl.setColorAt(.18, QColor(0xdcdcd7));
            vl.setColorAt(.5, QColor(0xf1f1ef));
            vl.setColorAt(.86, Qt::white);
            vl.setColorAt(1, Qt::white);
        }
        painter->setPen(QPen(enabled ? QColor(28, 81, 128) : DisabledBorder, 1));
        painter->setBrush(vl);
        painter->drawRect(r);

        if (enabled && hovered && !pressed) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(Orange);
            painter->drawRect(crisp(option->rect, 1));
            painter->setPen(PaleYellow);
            painter->drawRect(crisp(option->rect, 2));
        }

        if (option->state & State_On) {
            painter->setRenderHint(QPainter::Antialiasing, false);
            const auto ink = enabled ? Green : QColor(160, 160, 150);
            const QPoint o = option->rect.center();
            for (int i = -3; i <= 3; ++i)
                painter->fillRect(o.x() + i, o.y() + 1 - qAbs(i + 1), 1, 3, ink);
        } else if (option->state & State_NoChange) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(enabled ? Green : DisabledText);
            painter->drawRect(QRectF(option->rect).adjusted(3.5, 3.5, -3.5, -3.5));
        }
        painter->restore();
        return;
    }

    case PE_IndicatorRadioButton: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const QRectF r = crisp(option->rect);

        QLinearGradient vl(r.topLeft(), r.bottomRight());
        if (!enabled) {
            vl.setColorAt(0, QColor(245, 244, 234));
            vl.setColorAt(1, QColor(245, 244, 234));
        } else if (pressed) {
            vl.setColorAt(0, Qt::white);
            vl.setColorAt(1, QColor(220, 220, 215));
        } else {
            vl.setColorAt(0, QColor(0xdcdcd7));
            vl.setColorAt(.18, QColor(0xdcdcd7));
            vl.setColorAt(.5, QColor(0xf1f1ef));
            vl.setColorAt(.86, Qt::white);
            vl.setColorAt(1, Qt::white);
        }
        painter->setPen(QPen(enabled ? QColor(28, 81, 128) : DisabledBorder, 1));
        painter->setBrush(vl);
        painter->drawEllipse(r);

        if (enabled && hovered && !pressed) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(Orange);
            painter->drawEllipse(crisp(option->rect, 1));
            painter->setPen(PaleYellow);
            painter->drawEllipse(crisp(option->rect, 2));
        }

        if (option->state & State_On) {
            const QPointF center = QRectF(option->rect).center();
            QRadialGradient dot(center, 3.4, center - QPointF(1, 1));
            dot.setColorAt(0, enabled ? QColor(190, 250, 190) : QColor(200, 200, 190));
            dot.setColorAt(1, enabled ? Green : QColor(160, 160, 150));
            painter->setPen(Qt::NoPen);
            painter->setBrush(dot);
            painter->drawEllipse(center, 3.2, 3.2);
        }
        painter->restore();
        return;
    }

    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}
