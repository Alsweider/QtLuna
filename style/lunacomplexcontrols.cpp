// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunastyle.h"
#include "lunapaint.h"
#include "lunatitlebar.h"

#include <QAbstractSpinBox>
#include <QDial>
#include <QMdiSubWindow>
#include <QPainter>
#include <QStyleOption>
#include <QtMath>

using namespace LunaPaint;

void LunaStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                                   QPainter *painter, const QWidget *widget) const
{
    const bool enabled = option->state & State_Enabled;

    switch (control) {

    case CC_TitleBar: {
        const auto *bar = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
        if (!bar || !qobject_cast<const QMdiSubWindow *>(widget))
            break;
        // Let Qt manage the hit rectangles, window flags and system menu.
        const bool active = bar->titleBarState & Qt::WindowActive;
        if (bar->subControls & SC_TitleBarLabel) {
            LunaChrome::drawCaption(*painter, bar->rect, active);
            const auto label = subControlRect(control, bar, SC_TitleBarLabel, widget);
            painter->save();
            painter->setFont(QFont("Trebuchet MS", 10, QFont::Bold));
            const auto text =
                painter->fontMetrics().elidedText(bar->text, Qt::ElideRight, label.width());
            const int flags = Qt::AlignVCenter | Qt::AlignLeading | Qt::TextSingleLine;
            if (active) {
                painter->setPen(QColor(0x001e73));
                painter->drawText(label.translated(1, 1), flags, text);
            }
            painter->setPen(active ? QColor(Qt::white) : QColor(0xd8e4f8));
            painter->drawText(label, flags, text);
            painter->restore();
        }
        if (bar->subControls & SC_TitleBarSysMenu) {
            auto icon = bar->icon;
            if (icon.isNull())
                icon = standardIcon(SP_TitleBarMenuButton, bar, widget);
            icon.paint(painter, subControlRect(control, bar, SC_TitleBarSysMenu, widget));
        }
        using LunaChrome::Symbol;
        auto button = [&](SubControl part, Symbol symbol) {
            if (!(bar->subControls & part))
                return;
            const auto slot = subControlRect(control, bar, part, widget);
            if (slot.isEmpty())
                return;
            const int size = qMin(21, qMin(slot.width(), slot.height()));
            const auto face = alignedRect(bar->direction, Qt::AlignCenter, QSize(size, size), slot);
            const bool over = bar->activeSubControls & part;
            LunaChrome::drawButton(*painter, face, symbol, active, enabled,
                                   over && (bar->state & State_Sunken), over && enabled);
        };
        const auto flags = widget->windowFlags();
        if (flags & Qt::WindowMinimizeButtonHint)
            button(SC_TitleBarMinButton, Symbol::Minimize);
        if (flags & Qt::WindowMaximizeButtonHint)
            button(SC_TitleBarMaxButton, Symbol::Maximize);
        if (bar->titleBarState & (Qt::WindowMinimized | Qt::WindowMaximized))
            button(SC_TitleBarNormalButton, Symbol::Restore);
        if ((flags & Qt::WindowContextHelpButtonHint) && !(flags & Qt::WindowMinMaxButtonsHint))
            button(SC_TitleBarContextHelpButton, Symbol::Help);
        if (flags & Qt::WindowCloseButtonHint)
            button(SC_TitleBarCloseButton, Symbol::Close);
        return;
    }

    case CC_GroupBox: {
        const auto *gb = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
        if (!gb)
            break;
        const QRect frameRect = subControlRect(CC_GroupBox, gb, SC_GroupBoxFrame, widget);
        const QRect labelRect = subControlRect(CC_GroupBox, gb, SC_GroupBoxLabel, widget);
        const QRect checkRect = subControlRect(CC_GroupBox, gb, SC_GroupBoxCheckBox, widget);

        if (!(gb->features & QStyleOptionFrame::Flat)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            QRegion visible(gb->rect);
            if (gb->subControls & (SC_GroupBoxLabel | SC_GroupBoxCheckBox)) {
                QRect hole = labelRect;
                if (gb->subControls & SC_GroupBoxCheckBox)
                    hole = hole.united(checkRect);
                visible = visible.subtracted(QRegion(hole.adjusted(-2, 0, 2, 0)));
            }
            painter->setClipRegion(visible);
            painter->setPen(GroupBorder);
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(crisp(frameRect), 4, 4);
            painter->restore();
        }

        if (gb->subControls & SC_GroupBoxCheckBox) {
            QStyleOptionButton box;
            box.QStyleOption::operator=(*gb);
            box.rect = checkRect;
            drawPrimitive(PE_IndicatorCheckBox, &box, painter, widget);
        }

        if ((gb->subControls & SC_GroupBoxLabel) && !gb->text.isEmpty()) {
            painter->save();
            painter->setPen(enabled ? GroupTitle : DisabledText);
            int flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic;
            if (!styleHint(SH_UnderlineShortcut, gb, widget))
                flags |= Qt::TextHideMnemonic;
            drawItemText(painter, labelRect, flags, gb->palette, enabled, gb->text,
                         QPalette::NoRole);
            painter->restore();
        }
        return;
    }

    case CC_ScrollBar: {
        const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!sb)
            break;
        const bool horizontal = sb->orientation == Qt::Horizontal;
        const Qt::Orientation crossAxis =
            horizontal ? Qt::Vertical : Qt::Horizontal; // gradient axis

        // groove underneath everything
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        const QRectF area(sb->rect);
        QLinearGradient g(area.topLeft(), horizontal ? area.bottomLeft() : area.topRight());
        g.setColorAt(0, QColor(0xeeede5));
        g.setColorAt(.1, QColor(0xf3f1ec));
        g.setColorAt(.5, QColor(0xf9f9f7));
        g.setColorAt(.9, QColor(0xfefefb));
        painter->fillRect(sb->rect, g);
        if (horizontal)
            painter->fillRect(sb->rect.left(), sb->rect.bottom(), sb->rect.width(), 1,
                              QColor(0xeeede5));
        else
            painter->fillRect(sb->rect.right(), sb->rect.top(), 1, sb->rect.height(),
                              QColor(0xeeede5));

        // darken the pressed half of the groove
        const SubControls activeParts = sb->activeSubControls;
        if (enabled && (sb->state & State_Sunken) &&
            (activeParts.testFlag(SC_ScrollBarAddPage) ||
             activeParts.testFlag(SC_ScrollBarSubPage))) {
            const QRect pageRect =
                subControlRect(CC_ScrollBar, sb,
                               activeParts.testFlag(SC_ScrollBarAddPage) ? SC_ScrollBarAddPage
                                                                         : SC_ScrollBarSubPage,
                               widget);
            painter->fillRect(pageRect, QColor(200, 198, 186));
        }
        painter->restore();

        // The 17 px scroll strip includes one white shoulder on each side.
        const bool scrollable = enabled && sb->maximum > sb->minimum;
        auto arrowButton = [&](SubControl part, Qt::ArrowType arrow) {
            if (!(sb->subControls & part))
                return;
            const QRect k = subControlRect(CC_ScrollBar, sb, part, widget);
            const bool isDown = activeParts.testFlag(part) && (sb->state & State_Sunken);
            const bool isHot = activeParts.testFlag(part) && !isDown;
            painter->fillRect(k, Qt::white);
            blueButton(painter, k.adjusted(1, 1, -1, -1), crossAxis, scrollable, isHot, isDown);
            arrowMark(painter, k, arrow, scrollable ? ArrowBlue : QColor(0xc9c9c2));
        };
        const bool rtl = sb->direction == Qt::RightToLeft;
        arrowButton(SC_ScrollBarSubLine,
                    horizontal ? (rtl ? Qt::RightArrow : Qt::LeftArrow) : Qt::UpArrow);
        arrowButton(SC_ScrollBarAddLine,
                    horizontal ? (rtl ? Qt::LeftArrow : Qt::RightArrow) : Qt::DownArrow);

        // Thumb
        if (scrollable && (sb->subControls & SC_ScrollBarSlider)) {
            const QRect s = subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, widget);
            const bool isDown =
                activeParts.testFlag(SC_ScrollBarSlider) && (sb->state & State_Sunken);
            const bool isHot = activeParts.testFlag(SC_ScrollBarSlider) && !isDown;
            painter->fillRect(s, Qt::white);
            const QRect thumb = horizontal ? s.adjusted(0, 1, 0, -1) : s.adjusted(1, 0, -1, 0);
            blueButton(painter, thumb, crossAxis, true, isHot, isDown);

            // Four light ridges with 1 px blue shadows.
            if ((horizontal ? s.width() : s.height()) >= 20) {
                const QPoint m = s.center();
                for (int i = 0; i < 8; ++i) {
                    const QColor ink(i % 2 ? 0x8cb0f8 : 0xeef4fe);
                    if (horizontal)
                        painter->fillRect(m.x() - 4 + i, m.y() - 3, 1, 7, ink);
                    else
                        painter->fillRect(m.x() - 3, m.y() - 4 + i, 7, 1, ink);
                }
            }
        }
        return;
    }

    case CC_ComboBox: {
        const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (!cb)
            break;
        const bool hovered = cb->state & State_MouseOver;
        const bool pressed = cb->state & (State_On | State_Sunken);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->setPen(enabled ? FieldBorder : DisabledBorder);
        painter->setBrush(cb->palette.brush(QPalette::Base));
        painter->drawRect(cb->rect.adjusted(0, 0, -1, -1));

        if (enabled && !cb->editable && (cb->state & State_HasFocus)) {
            const QRect f = subControlRect(CC_ComboBox, cb, SC_ComboBoxEditField, widget);
            painter->fillRect(f, cb->palette.brush(QPalette::Highlight));
        }
        painter->restore();

        if (cb->subControls & SC_ComboBoxArrow) {
            const QRect k = subControlRect(CC_ComboBox, cb, SC_ComboBoxArrow, widget);
            blueButton(painter, k, Qt::Horizontal, enabled, hovered, pressed);
            arrowMark(painter, k, Qt::DownArrow, enabled ? ArrowBlue : DisabledText);
        }
        return;
    }

    case CC_SpinBox: {
        const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        if (!sb)
            break;

        if (sb->frame) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, false);
            painter->setPen(enabled ? FieldBorder : DisabledBorder);
            painter->setBrush(sb->palette.brush(QPalette::Base));
            painter->drawRect(sb->rect.adjusted(0, 0, -1, -1));
            painter->restore();
        }

        if (sb->buttonSymbols != QAbstractSpinBox::NoButtons) {
            const SubControls activeParts = sb->activeSubControls;
            auto spinButton = [&](SubControl part, Qt::ArrowType arrow, bool allowed) {
                if (!(sb->subControls & part))
                    return;
                const QRect k = subControlRect(CC_SpinBox, sb, part, widget);
                const bool isOn = enabled && allowed;
                const bool isDown =
                    isOn && activeParts.testFlag(part) && (sb->state & State_Sunken);
                const bool isHot = isOn && activeParts.testFlag(part) && !isDown;
                blueButton(painter, k, Qt::Horizontal, isOn, isHot, isDown);
                const auto color = isOn ? ArrowBlue : DisabledText;
                if (sb->buttonSymbols == QAbstractSpinBox::PlusMinus) {
                    const QPoint m = k.center();
                    painter->fillRect(m.x() - 2, m.y(), 5, 1, color);
                    if (part == SC_SpinBoxUp)
                        painter->fillRect(m.x(), m.y() - 2, 1, 5, color);
                } else {
                    arrowMark(painter, k, arrow, color, true);
                }
            };
            spinButton(SC_SpinBoxUp, Qt::UpArrow,
                       sb->stepEnabled.testFlag(QAbstractSpinBox::StepUpEnabled));
            spinButton(SC_SpinBoxDown, Qt::DownArrow,
                       sb->stepEnabled.testFlag(QAbstractSpinBox::StepDownEnabled));
        }
        return;
    }

    // Qt has no standard Win32 dial part. Use the same enamel, focus cues
    // and marker colours as the other Luna controls. QDial supplies its
    // own notch interval and uses upsideDown for the normal clockwise sweep.
    case CC_Dial: {
        const auto *dial = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!dial)
            break;
        const int side = qMin(dial->rect.width(), dial->rect.height());
        if (side < 6)
            return;
        const bool ticks = dial->subControls.testFlag(SC_DialTickmarks) && side >= 28;
        const bool pressed = enabled && (dial->state & State_Sunken);
        const bool hot = enabled && (dial->state & State_MouseOver);
        const qreal radius = side * .5 - (ticks ? 9 : 2);
        const QPointF center = QRectF(dial->rect).center();
        const qint64 span = qint64(dial->maximum) - dial->minimum;
        auto point = [&](qint64 pos, qreal distance) {
            qreal fraction = span > 0 ? qBound(0., double(pos) / span, 1.) : 0.;
            if (!dial->upsideDown)
                fraction = 1. - fraction;
            const auto angle = qDegreesToRadians(dial->dialWrapping ? 90. + 360. * fraction
                                                                    : 120. + 300. * fraction);
            return center + QPointF(qCos(angle), qSin(angle)) * distance;
        };

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (ticks && span > 0 && dial->tickInterval > 0) {
            painter->setPen(enabled ? ArrowBlue : DisabledText);
            // Bound work for extreme ranges without changing the value mapping.
            const qint64 step = qMax<qint64>(dial->tickInterval, (span + 359) / 360);
            for (qint64 pos = 0; pos <= span; pos += step) {
                const bool major = dial->pageStep > 0 && pos % dial->pageStep == 0;
                painter->drawLine(point(pos, radius + 3), point(pos, radius + (major ? 8 : 5)));
            }
        }
        if (dial->subControls & SC_DialGroove) {
            QRadialGradient face(center - QPointF(radius * .38, radius * .46), radius * 1.65);
            face.setColorAt(0, pressed ? QColor(0xddd9cb) : QColor(0xffffff));
            face.setColorAt(.62, QColor(0xf1f0eb));
            face.setColorAt(1, pressed ? QColor(0xffffff) : QColor(0xc8c1ad));
            painter->setBrush(enabled ? QBrush(face) : QBrush(QColor(0xf5f4ea)));
            painter->setPen(enabled ? ButtonBorder : DisabledBorder);
            painter->drawEllipse(center, radius, radius);
            if (radius > 4) {
                painter->setBrush(Qt::NoBrush);
                painter->setPen(QPen(hot                              ? Orange
                                     : (dial->state & State_HasFocus) ? QColor(0x89ade4)
                                                                      : QColor(Qt::white),
                                     1.5));
                painter->drawEllipse(center, radius - 1.6, radius - 1.6);
            }
        }
        if (dial->subControls & SC_DialHandle) {
            const qint64 pos = qint64(dial->sliderPosition) - dial->minimum;
            painter->setPen(QPen(enabled ? ButtonBorder : DisabledText, qBound(1., radius / 8., 4.),
                                 Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(point(pos, radius * .32), point(pos, radius * .80));
            painter->setBrush(enabled ? QColor(0x67b949) : DisabledText);
            painter->setPen(enabled ? ButtonBorder : DisabledBorder);
            const qreal cap = qMin(radius * .18, 5.);
            painter->drawEllipse(center, cap, cap);
        }
        painter->restore();
        return;
    }

    case CC_Slider: {
        const auto *sl = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!sl)
            break;
        const bool horizontal = sl->orientation == Qt::Horizontal;

        if (sl->subControls & SC_SliderGroove) {
            const QRect g = subControlRect(CC_Slider, sl, SC_SliderGroove, widget);
            const QRect groove = horizontal ? QRect(g.left(), g.center().y() - 2, g.width(), 4)
                                            : QRect(g.center().x() - 2, g.top(), 4, g.height());
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, false);
            painter->fillRect(groove, QColor(231, 231, 222));
            painter->setPen(Shadow3D);
            painter->drawLine(groove.topLeft(), groove.topRight());
            painter->drawLine(groove.topLeft(), groove.bottomLeft());
            painter->setPen(Qt::white);
            painter->drawLine(groove.bottomLeft(), groove.bottomRight());
            painter->drawLine(groove.topRight(), groove.bottomRight());
            painter->restore();
        }

        if (sl->subControls & SC_SliderTickmarks) { // the base style draws the tick marks
            QStyleOptionSlider ticksOnly = *sl;
            ticksOnly.subControls = SC_SliderTickmarks;
            QProxyStyle::drawComplexControl(CC_Slider, &ticksOnly, painter, widget);
        }

        if (sl->subControls & SC_SliderHandle) {
            const QRect h = subControlRect(CC_Slider, sl, SC_SliderHandle, widget);
            const bool isDown =
                sl->activeSubControls.testFlag(SC_SliderHandle) && (sl->state & State_Sunken);
            const bool isHot = sl->activeSubControls.testFlag(SC_SliderHandle) && !isDown;

            QColor topColor, bottomColor;
            if (!enabled) {
                topColor = bottomColor = QColor(245, 244, 234);
            } else if (isDown) {
                topColor = QColor(205, 201, 184);
                bottomColor = QColor(226, 225, 214);
            } else if (isHot) {
                topColor = Qt::white;
                bottomColor = QColor(244, 243, 238);
            } else {
                topColor = Qt::white;
                bottomColor = QColor(214, 208, 197);
            }

            const QRectF r = crisp(h);
            const QPainterPath path = sliderHandle(r, sl->orientation, sl->tickPosition);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->fillPath(path, gradient(r, horizontal ? Qt::Vertical : Qt::Horizontal,
                                             topColor, bottomColor));
            painter->strokePath(path, QPen(enabled ? ButtonBorder : DisabledBorder, 1));
            if (enabled && !isDown) {
                painter->setClipPath(path, Qt::IntersectClip);
                const QColor accent = isHot ? Orange : QColor(89, 175, 62);
                const QRect inner = h.adjusted(1, 1, -1, -1);
                if (horizontal) {
                    painter->fillRect(inner.left(), inner.top(), inner.width(), 3, accent);
                    painter->fillRect(inner.left(), inner.bottom() - 2, inner.width(), 3, accent);
                } else {
                    painter->fillRect(inner.left(), inner.top(), 3, inner.height(), accent);
                    painter->fillRect(inner.right() - 2, inner.top(), 3, inner.height(), accent);
                }
                painter->strokePath(path, QPen(ButtonBorder, 1));
            }
            painter->restore();
        }
        return;
    }

    default:
        break;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}
