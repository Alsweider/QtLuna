// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunastyle.h"

#include <QAbstractSpinBox>
#include <QMdiSubWindow>
#include <QStyleOption>
#include <QTabBar>

int LunaStyle::pixelMetric(PixelMetric metric, const QStyleOption *option,
                           const QWidget *widget) const
{
    switch (metric) {
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return 13;
    case PM_DefaultFrameWidth:
        return 1; // thin border instead of a 2-pixel groove
    case PM_ComboBoxFrameWidth:
        return 1;
    case PM_SpinBoxFrameWidth:
        return 1;
    case PM_MenuPanelWidth:
        return 1;
    case PM_ToolBarHandleExtent:
        return 8;
    case PM_ToolBarSeparatorExtent:
        return 8;
    case PM_MenuBarPanelWidth:
        return 0;
    case PM_HeaderMarkSize:
        return 9;
    case PM_SizeGripSize:
        return 16;
    case PM_TitleBarHeight:
        if (qobject_cast<const QMdiSubWindow *>(widget))
            return 25;
        break;
    case PM_ProgressBarChunkWidth:
        return 6;
    case PM_ScrollBarExtent:
        return 17;
    case PM_ScrollBarSliderMin:
        return 17;
    case PM_SliderLength:
        return 11; // width of the handle
    case PM_SliderThickness:
        return 21;
    case PM_SliderControlThickness:
        return 21; // height of the handle
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

QSize LunaStyle::sizeFromContents(ContentsType type, const QStyleOption *option,
                                  const QSize &contents, const QWidget *widget) const
{
    QSize size = QProxyStyle::sizeFromContents(type, option, contents, widget);
    // Minimum dimensions at 96 dpi. Allow larger fonts and icons to grow.
    switch (type) {
    case CT_HeaderSection:
        if (const auto *header = qstyleoption_cast<const QStyleOptionHeader *>(option))
            if (header->orientation == Qt::Horizontal)
                size.setHeight(qMax(size.height(), 21));
        break;
    case CT_ComboBox:
        size.setHeight(qMax(size.height(), 21));
        break;
    case CT_LineEdit:
    case CT_SpinBox:
        size.setHeight(qMax(size.height(), 20));
        break;
    case CT_PushButton:
        size.setHeight(qMax(size.height(), 23));
        break;
    case CT_TabBarTab:
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
            const bool vertical =
                tab->shape == QTabBar::RoundedEast || tab->shape == QTabBar::RoundedWest ||
                tab->shape == QTabBar::TriangularEast || tab->shape == QTabBar::TriangularWest;
            if (vertical)
                size.setWidth(qMax(size.width(), 22));
            else
                size.setHeight(qMax(size.height(), 22));
        }
        break;
    default:
        break;
    }
    return size;
}

QRect LunaStyle::subElementRect(SubElement element, const QStyleOption *option,
                                const QWidget *widget) const
{
    switch (element) {
    // Progress labels are superimposed on the groove
    case SE_ProgressBarGroove:
    case SE_ProgressBarContents:
    case SE_ProgressBarLabel:
        return option->rect;
    default:
        break;
    }
    return QProxyStyle::subElementRect(element, option, widget);
}

QRect LunaStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option,
                                SubControl subControl, const QWidget *widget) const
{
    const QRect r = option->rect;

    auto visual = [&](const QRect &area) { return visualRect(option->direction, r, area); };

    if (control == CC_ComboBox) {
        switch (subControl) {
        case SC_ComboBoxFrame:
            return r;
        case SC_ComboBoxArrow:
            return visual(QRect(r.right() - 16, r.top() + 2, 15, r.height() - 4));
        case SC_ComboBoxEditField:
            return visual(QRect(r.left() + 3, r.top() + 3, r.width() - 21, r.height() - 6));
        default:
            break;
        }
    }

    if (control == CC_SpinBox) {
        const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        const bool hasButtons = !sb || sb->buttonSymbols != QAbstractSpinBox::NoButtons;
        const int total = r.height() - 4;
        const int upHeight = total / 2;
        switch (subControl) {
        case SC_SpinBoxFrame:
            return r;
        case SC_SpinBoxUp:
            return hasButtons ? visual(QRect(r.right() - 16, r.top() + 2, 15, upHeight)) : QRect();
        case SC_SpinBoxDown:
            return hasButtons
                       ? visual(QRect(r.right() - 16, r.top() + 2 + upHeight, 15, total - upHeight))
                       : QRect();
        case SC_SpinBoxEditField:
            return hasButtons
                       ? visual(QRect(r.left() + 2, r.top() + 2, r.width() - 20, r.height() - 4))
                       : r.adjusted(2, 2, -2, -2);
        default:
            break;
        }
    }

    return QProxyStyle::subControlRect(control, option, subControl, widget);
}
