// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once

#include <QLinearGradient>
#include <QPainterPath>
#include <QSlider>

class QPainter;

namespace LunaPaint {

inline const QColor ButtonBorder(0, 60, 116);
inline const QColor FieldBorder(127, 157, 185);
inline const QColor TabBorder(145, 155, 156);
inline const QColor DisabledBorder(201, 199, 186);
inline const QColor Orange(248, 179, 48);
inline const QColor PaleYellow(255, 240, 207);
inline const QColor Green(33, 161, 33);
inline const QColor GroupBorder(208, 208, 191);
inline const QColor GroupTitle(0, 70, 213);
inline const QColor Shadow3D(172, 168, 153);
inline const QColor DisabledText(172, 168, 153);
inline const QColor ArrowBlue(77, 97, 133);
inline const QColor BarBorder(134, 134, 134);

QRectF crisp(const QRect &r, qreal inset = 0);
QLinearGradient gradient(const QRectF &r, Qt::Orientation axis, const QColor &startColor,
                         const QColor &endColor);
void buttonFace(QPainter *p, const QRect &r);
void arrowMark(QPainter *p, const QRect &r, Qt::ArrowType arrow, const QColor &ink,
               bool spin = false);
void blueButton(QPainter *p, const QRect &rect, Qt::Orientation axis, bool enabled, bool hovered,
                bool pressed);
void drawLunaButton(QPainter *p, const QRect &rect, bool enabled, bool pressed, bool hovered,
                    bool isDefault);
QPainterPath sliderHandle(const QRectF &r, Qt::Orientation direction, QSlider::TickPosition t);

} // namespace LunaPaint
