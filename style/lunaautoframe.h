// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#pragma once

#include <QObject>
#include <QPointer>
#include <QList>

class LunaFrame;
class QWidget;

class LunaAutoFrame : public QObject
{
public:
    using QObject::QObject;
    void wrapExisting();
    void detachAll();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void wrap(QWidget *window);
    void schedule(QWidget *window);
    QList<QPointer<LunaFrame>> m_frames;
};
