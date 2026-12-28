// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunapaint.h"

#include <QPainter>
#include <QPolygonF>

namespace LunaPaint {

// Shift a rectangle so that 1-pixel lines are drawn crisply
QRectF crisp(const QRect &r, qreal inset)
{
    return QRectF(r).adjusted(0.5 + inset, 0.5 + inset, -0.5 - inset, -0.5 - inset);
}

// Gradient along the chosen axis (Vertical = top to bottom)
QLinearGradient gradient(const QRectF &r, Qt::Orientation axis, const QColor &startColor,
                         const QColor &endColor)
{
    QLinearGradient g(r.topLeft(), axis == Qt::Vertical ? r.bottomLeft() : r.topRight());
    g.setColorAt(0, startColor);
    g.setColorAt(1, endColor);
    return g;
}

// Sample the 19 interior rows of the 21 px XP push button. Keep the end
// highlights at their original thickness even on taller buttons.
void buttonFace(QPainter *p, const QRect &r)
{
    static constexpr QRgb rows[] = {0xffffff, 0xfefefe, 0xfcfcfb, 0xfafaf9, 0xf8f8f6,
                                    0xf6f6f3, 0xf6f6f2, 0xf5f5f1, 0xf4f4f0, 0xf3f3ef,
                                    0xf3f3ee, 0xf2f2ed, 0xf1f1ed, 0xf1f1ec, 0xf0f0eb,
                                    0xf0f0ea, 0xecebe6, 0xe2dfd6, 0xd6d0c5};
    for (int y = 0; y < r.height(); ++y) {
        const int row = r.height() >= 19 && y >= r.height() - 3
                            ? 19 + y - r.height()
                            : qRound(18.0 * y / qMax(1, r.height() - 1));
        p->fillRect(r.x(), r.y() + y, r.width(), 1, QColor(rows[row]));
    }
}

// Pixel-aligned chevrons. Spin buttons use smaller solid triangles.
void arrowMark(QPainter *p, const QRect &r, Qt::ArrowType arrow, const QColor &ink, bool spin)
{
    p->save();
    p->setClipRect(r, Qt::IntersectClip);
    const QPoint m = r.center();
    const bool vertical = arrow == Qt::DownArrow || arrow == Qt::UpArrow;
    const int sign = arrow == Qt::UpArrow || arrow == Qt::LeftArrow ? -1 : 1;
    auto mark = [&](int x, int y) {
        const QPoint offset = vertical ? QPoint(x, y * sign) : QPoint(y * sign, x);
        p->fillRect(QRect(m + offset, QSize(1, 1)), ink);
    };
    if (spin) {
        for (int y = -1; y <= 1; ++y)
            for (int x = y - 1; x <= 1 - y; ++x)
                mark(x, y);
    } else {
        for (int x = -4; x <= 4; ++x) {
            const int y = 2 - qAbs(x);
            const int radius = qAbs(x) == 4 ? 0 : 1;
            for (int d = -radius; d <= radius; ++d)
                mark(x, y + d);
        }
    }
    p->restore();
}

// XP uses pale periwinkle faces with white shoulders and a darker lower lip.
void blueButton(QPainter *p, const QRect &rect, Qt::Orientation axis, bool enabled, bool hovered,
                bool pressed)
{
    if (rect.isEmpty())
        return;
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRectF r = crisp(rect);
    const QColor edge = !enabled  ? QColor(0xccccba)
                        : pressed ? QColor(0x4b75aa)
                        : hovered ? QColor(0x5782bb)
                                  : QColor(0x7c9fd3);
    auto face = gradient(r, axis,
                         !enabled  ? QColor(0xf7f7f3)
                         : pressed ? QColor(0x91afea)
                         : hovered ? QColor(0xe4f0ff)
                                   : QColor(0xd4e1fc),
                         !enabled  ? QColor(0xe4e4d9)
                         : pressed ? QColor(0xc0d4fd)
                         : hovered ? QColor(0x98bafb)
                                   : QColor(0xb6cdfb));
    if (enabled && !pressed)
        face.setColorAt(.42, hovered ? QColor(0xcbdfff) : QColor(0xc8d6fb));
    p->setPen(QPen(edge, 1));
    p->setBrush(face);
    p->drawRoundedRect(r, 2, 2);
    if (rect.height() >= 5 && rect.width() >= 5) {
        const auto light = pressed   ? QColor(0x7896cf)
                           : enabled ? QColor(0xf0f5ff)
                                     : QColor(Qt::white);
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(gradient(r, Qt::Vertical, light, QColor(255, 255, 255, 40)), 1));
        p->drawRoundedRect(crisp(rect, 1), 1, 1);
    }
    p->restore();
}

void drawLunaButton(QPainter *p, const QRect &rect, bool enabled, bool pressed, bool hovered,
                    bool isDefault)
{
    if (rect.isEmpty())
        return;
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRectF r = crisp(rect);
    QPainterPath shape;
    shape.addRoundedRect(r, 2.5, 2.5);
    if (!enabled) {
        p->fillPath(shape, QColor(0xf5f4ea));
    } else if (pressed) {
        auto inset = gradient(r, Qt::Vertical, QColor(0xb1ad9c), QColor(0xe2e1d6));
        inset.setColorAt(.16, QColor(0xd9d7c9));
        p->fillPath(shape, inset);
    } else {
        p->save();
        p->setClipPath(shape, Qt::IntersectClip);
        buttonFace(p, rect.adjusted(0, 1, 0, -1));
        if (hovered || isDefault) {
            const auto outer = gradient(r.adjusted(0, 1, 0, -1), Qt::Vertical,
                                        QColor(hovered ? 0xfff0cf : 0xcee7ff),
                                        QColor(hovered ? 0xe59700 : 0x6982ee));
            const auto inner = gradient(r.adjusted(0, 2, 0, -2), Qt::Vertical,
                                        QColor(hovered ? 0xffdc91 : 0xbcd4f6),
                                        QColor(hovered ? 0xf8b330 : 0x89ade4));
            p->setBrush(Qt::NoBrush);
            p->setPen(QPen(outer, 1));
            p->drawRoundedRect(crisp(rect, 1), 1.5, 1.5);
            p->setPen(QPen(inner, 1));
            p->drawRoundedRect(crisp(rect, 2), 1, 1);
        } else {
            p->fillRect(rect.right() - 1, rect.top() + 1, 1, rect.height() - 2,
                        QColor(180, 164, 134, 48));
        }
        p->restore();
    }
    p->strokePath(shape, QPen(enabled ? ButtonBorder : DisabledBorder, 1));
    p->restore();
}

// Pentagon-shaped slider handle (with tick marks), otherwise a rounded rectangle
QPainterPath sliderHandle(const QRectF &r, Qt::Orientation direction, QSlider::TickPosition t)
{
    QPainterPath path;
    QPolygonF poly;
    if (direction == Qt::Horizontal) {
        if (t == QSlider::TicksBelow)
            poly << r.topLeft() << r.topRight() << QPointF(r.right(), r.bottom() - 5)
                 << QPointF(r.center().x(), r.bottom()) << QPointF(r.left(), r.bottom() - 5);
        else if (t == QSlider::TicksAbove)
            poly << r.bottomLeft() << r.bottomRight() << QPointF(r.right(), r.top() + 5)
                 << QPointF(r.center().x(), r.top()) << QPointF(r.left(), r.top() + 5);
    } else {
        if (t == QSlider::TicksBelow) // = TicksRight
            poly << r.topLeft() << r.bottomLeft() << QPointF(r.right() - 5, r.bottom())
                 << QPointF(r.right(), r.center().y()) << QPointF(r.right() - 5, r.top());
        else if (t == QSlider::TicksAbove) // = TicksLeft
            poly << r.topRight() << r.bottomRight() << QPointF(r.left() + 5, r.bottom())
                 << QPointF(r.left(), r.center().y()) << QPointF(r.left() + 5, r.top());
    }
    if (poly.isEmpty()) {
        path.addRoundedRect(r, 2, 2);
    } else {
        path.addPolygon(poly);
        path.closeSubpath();
    }
    return path;
}

} // namespace LunaPaint
