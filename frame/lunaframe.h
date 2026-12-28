// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once

#include <QList>
#include <QPointer>
#include <QWidget>
#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#endif

class QAbstractScrollArea;
class LunaEdge;
class LunaTitleBar;

// The original top-level widget remains the real window. The frame object is
// owned by it. Call detach() to restore the native frame before destruction.
class LunaFrame : public QObject
#ifdef Q_OS_WIN
    , public QAbstractNativeEventFilter
#endif
{
public:
    explicit LunaFrame(QWidget *window);
    static LunaFrame *attach(QWidget *window);
    void detach();

protected:
    bool eventFilter(QObject *watched, QEvent *e) override;
#ifdef Q_OS_WIN
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;
#endif

private:
    enum class Zone { Client, Caption, Left, Right, Top, Bottom,
                      TopLeft, TopRight, BottomLeft, BottomRight };
    Zone zoneAt(const QPoint &p) const;
    void relayout();
    void offsetPreviewControls(const QPoint &offset);
    void updateMask();
    void dump(const char *why);

    bool m_nativeHitTest = false;
    bool m_layingOut = false;
    int m_lastHit = -1;
    QString m_lastDump;
    QWidget *m_window;
    QWidget *m_backdrop;
    LunaTitleBar *m_title;
    QList<LunaEdge *> m_edges;
    QList<QPointer<QWidget>> m_previewControls;
    QPoint m_previewOffset;
    QAbstractScrollArea *m_previewArea = nullptr;
    QMargins m_margins;
    QRegion m_mask;
    QSize m_minimum;
    QSize m_maximum;
    QSize m_addedSize;
    bool m_wasFrameless;
};
