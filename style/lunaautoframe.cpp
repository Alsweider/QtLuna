// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunaautoframe.h"
#include "lunaframe.h"
#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QFileDialog>
#include <QColorDialog>
#include <QFontDialog>
#include <QMainWindow>
#include <QTimer>

namespace {
bool candidate(QWidget *w)
{
    if (!w || !w->isWindow() || w->property("lunaFramed").toBool() ||
        w->property("lunaNoFrame").toBool() || w->testAttribute(Qt::WA_DontShowOnScreen) ||
        w->windowFlags().testFlag(Qt::FramelessWindowHint))
        return false;
    // Leave native platform dialogs and popups to their owners. Widgets with
    // absolute positioning cannot make room for a title via contentsMargins.
    if (auto *file = qobject_cast<QFileDialog *>(w))
        return file->testOption(QFileDialog::DontUseNativeDialog);
    if (auto *color = qobject_cast<QColorDialog *>(w))
        return color->testOption(QColorDialog::DontUseNativeDialog);
    if (auto *font = qobject_cast<QFontDialog *>(w))
        return font->testOption(QFontDialog::DontUseNativeDialog);
    if (w->windowType() == Qt::Dialog || w->windowType() == Qt::Sheet)
        return w->layout() && qobject_cast<QDialog *>(w);
    return w->windowType() == Qt::Window && !w->parentWidget() &&
           (qobject_cast<QMainWindow *>(w) || w->layout());
}
} // namespace

bool LunaAutoFrame::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Polish && event->type() != QEvent::Show)
        return false;
    auto *w = qobject_cast<QWidget *>(watched);
    if (!candidate(w))
        return false;
    // Before the first show the widget is still hidden. Never change its opacity.
    if (event->type() == QEvent::Polish && !w->isVisible())
        wrap(w);
    else if (!event->spontaneous())
        schedule(w);
    return false;
}

void LunaAutoFrame::schedule(QWidget *window)
{
    QTimer::singleShot(0, this, [this, w = QPointer<QWidget>(window)] {
        if (w && w->isVisible() && candidate(w))
            wrap(w);
    });
}

void LunaAutoFrame::wrapExisting()
{
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget *w : widgets)
        if (w->isVisible() && candidate(w))
            schedule(w);
}

void LunaAutoFrame::wrap(QWidget *w)
{
    if (auto *frame = LunaFrame::attach(w)) {
        m_frames.removeAll(nullptr);
        m_frames.append(frame);
    }
}

void LunaAutoFrame::detachAll()
{
    // Do not touch frames installed manually by the application.
    qApp->removeEventFilter(this);
    for (const auto &frame : std::as_const(m_frames))
        if (frame)
            frame->detach();
    m_frames.clear();
}
