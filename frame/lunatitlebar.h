// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once
#include <QWidget>

class QToolButton;

namespace LunaChrome {
enum class Symbol { Minimize, Maximize, Restore, Help, Close };
void drawButton(QPainter &p, const QRect &target, Symbol symbol, bool active,
                bool enabled, bool down, bool hot);
void drawCaption(QPainter &p, const QRect &target, bool active);
// XP at 96 dpi has a narrower frame on dialog windows.
inline bool isDialog(const QWidget *w)
{
    return w->windowType() == Qt::Dialog || w->windowType() == Qt::Sheet;
}
inline int border(const QWidget *w) { return isDialog(w) ? 3 : 4; }
inline int height(const QWidget *w) { return isDialog(w) ? 29 : 30; }
bool canMaximize(const QWidget *w);
bool canResize(const QWidget *w, Qt::Orientation orientation);
void drawBorder(QPainter &p, const QRect &rect, bool active, bool dialog);
}

class LunaTitleBar : public QWidget
{
public:
    explicit LunaTitleBar(QWidget *window);
    void updateState();
    void systemMenu(const QPoint &pos);
    bool hasIcon() const;
    void toggleMaximize();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;

private:
    QWidget *m_window;
    QToolButton *m_minimize;
    QToolButton *m_maximize;
    QToolButton *m_help;
    QToolButton *m_close;
};

class LunaEdge : public QWidget
{
public:
    LunaEdge(QWidget *parent, Qt::Edges edges);
    Qt::Edges edges() const { return m_edges; }
protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
private:
    Qt::Edges m_edges;
    QPoint m_press;
    QRect m_initial;
};
