// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#ifndef LUNASTYLE_H
#define LUNASTYLE_H

#include <QFont>
#include <QPointer>
#include <QProxyStyle>

class QApplication;
class LunaAutoFrame;

class LunaStyle : public QProxyStyle
{
public:
    explicit LunaStyle(bool autoFrame = false) : QProxyStyle("windows"), m_autoFrame(autoFrame) {}

    using QProxyStyle::polish;
    using QProxyStyle::unpolish;
    void polish(QApplication *app) override;
    void unpolish(QApplication *app) override;
    QPalette standardPalette() const override;
    QIcon standardIcon(StandardPixmap id, const QStyleOption *option = nullptr,
                       const QWidget *widget = nullptr) const override;
    void polish(QPalette &pal) override;
    void polish(QWidget *widget) override;
    void unpolish(QWidget *widget) override;

    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr,
                    const QWidget *widget = nullptr) const override;

    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &contents,
                           const QWidget *widget) const override;

    QRect subElementRect(SubElement element, const QStyleOption *option,
                         const QWidget *widget) const override;

    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option,
                         SubControl subControl, const QWidget *widget) const override;

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                       const QWidget *widget) const override;

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                     const QWidget *widget) const override;

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                            QPainter *painter, const QWidget *widget) const override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool m_autoFrame = false;
    QPointer<LunaAutoFrame> m_autoFrameFilter;
    QFont m_previousFont;
    QFont m_appliedFont;
    bool m_fontChanged = false;
};

#endif // LUNASTYLE_H
