// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Alsweider
#include "lunaframe.h"
#include "lunatitlebar.h"
#include <QScopedValueRollback>
#include <QAbstractScrollArea>
#include <QCursor>
#include <QPainter>
#include <QMouseEvent>
#include <QWindow>
#include <QEvent>
#include <QCoreApplication>
#include <QApplication>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QScreen>
#include <QTextStream>
#include <QTime>
#include <QPointer>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#endif

namespace {

// Designer uses a QGraphicsView for a zoomable preview. QAbstractScrollArea
// recalculates contentsMargins during every layout. Use its viewport API for
// that case. The pointers refer to base members on the actual scroll area.
struct PreviewViewport : QAbstractScrollArea
{
    static QMargins margins(QAbstractScrollArea *area)
    {
        const auto get = &PreviewViewport::viewportMargins;
        return (area->*get)();
    }
    static void apply(QAbstractScrollArea *area, const QMargins &margins)
    {
        using Setter = void (QAbstractScrollArea::*)(const QMargins &);
        const Setter set = &PreviewViewport::setViewportMargins;
        if (PreviewViewport::margins(area) != margins)
            (area->*set)(margins);
    }
};

// ---------------------------------------------------------------- Diagnostics
// Switches for finding problems (environment variables, all optional):
//   LUNA_FRAME_DEBUG=1       write a log to %TEMP%\\luna-frame-debug.log
//   LUNA_FRAME_NO_MASK=1     do not cut the stepped corners (no window region)
//   LUNA_FRAME_NO_HITTEST=1  Windows: use the resize strips (widgets) instead of WM_NCHITTEST
bool debugOn()
{
    static const bool on = qEnvironmentVariableIsSet("LUNA_FRAME_DEBUG");
    return on;
}

bool noMask()
{
    static const bool on = qEnvironmentVariableIsSet("LUNA_FRAME_NO_MASK");
    return on;
}

void logLine(const QString &text)
{
    if (!debugOn())
        return;
    static QFile file(QDir::temp().filePath("luna-frame-debug.log"));
    if (!file.isOpen())
        file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    QTextStream(&file) << QTime::currentTime().toString("HH:mm:ss.zzz") << "  " << text << "\n";
    file.flush();
    qWarning().noquote() << "[luna]" << text;
}

QString widgetName(const QObject *o)
{
    if (!o)
        return "null";
    return QString("%1 '%2'").arg(o->metaObject()->className(), o->objectName());
}

// Application-wide: reports mouse presses and releases, who gets them, who holds the grab
class LunaDebugFilter : public QObject
{
public:
    explicit LunaDebugFilter(QObject *parent) : QObject(parent) {}

protected:
    bool eventFilter(QObject *watched, QEvent *e) override
    {
        const auto *w = qobject_cast<QWidget *>(watched);
        if (!w)
            return false;
        switch (e->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick: {
            const auto *m = static_cast<QMouseEvent *>(e);
            const QPoint g = m->globalPosition().toPoint();
            logLine(QString("Qt mouse %1 -> %2  local=(%3,%4) global=(%5,%6) widgetAt=%7 grabber=%8 "
                            "buttons=%9 activeWindow=%10 spontaneous=%11")
                        .arg(e->type() == QEvent::MouseButtonPress ? "PRESS" :
                             e->type() == QEvent::MouseButtonRelease ? "RELEASE" : "DBLCLICK",
                             widgetName(w))
                        .arg(m->position().x()).arg(m->position().y()).arg(g.x()).arg(g.y())
                        .arg(widgetName(QApplication::widgetAt(g)), widgetName(QWidget::mouseGrabber()))
                        .arg(int(QApplication::mouseButtons()))
                        .arg(widgetName(QApplication::activeWindow()))
                        .arg(e->spontaneous()));
            break;
        }
        case QEvent::Enter:
        case QEvent::Leave:
            if (w->isWindow() || w->objectName().isEmpty())
                logLine(QString("Qt %1 %2").arg(e->type() == QEvent::Enter ? "ENTER" : "LEAVE", widgetName(w)));
            break;
        case QEvent::WindowActivate:
        case QEvent::WindowDeactivate:
        case QEvent::EnabledChange:
            if (w->isWindow())
                logLine(QString("Qt %1 %2 enabled=%3").arg(e->type() == QEvent::WindowActivate ? "ACTIVATE" :
                        e->type() == QEvent::WindowDeactivate ? "DEACTIVATE" : "ENABLEDCHANGE")
                        .arg(widgetName(w)).arg(w->isEnabled()));
            break;
        default:
            break;
        }
        return false;
    }
};

// Paints the blue border and the client area behind all other children of the window
class LunaBackdrop : public QWidget
{
public:
    explicit LunaBackdrop(QWidget *window) : QWidget(window), m_window(window)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), m_window->palette().window());
        if (!m_window->isMaximized() && !m_window->isFullScreen())
            LunaChrome::drawBorder(p, rect(), m_window->isActiveWindow(), LunaChrome::isDialog(m_window));
    }

private:
    QWidget *m_window;
};
}

// Resize strips

LunaEdge::LunaEdge(QWidget *parent, Qt::Edges edges)
    : QWidget(parent), m_edges(edges)
{
    const bool l = edges.testFlag(Qt::LeftEdge), r = edges.testFlag(Qt::RightEdge);
    const bool t = edges.testFlag(Qt::TopEdge),  b = edges.testFlag(Qt::BottomEdge);
    if ((l && t) || (r && b))      setCursor(Qt::SizeFDiagCursor);
    else if ((r && t) || (l && b)) setCursor(Qt::SizeBDiagCursor);
    else if (l || r)               setCursor(Qt::SizeHorCursor);
    else                           setCursor(Qt::SizeVerCursor);
}

void LunaEdge::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton)
        return;
    m_initial = {};
    auto *w = window();
    if (w->isMaximized() || w->isFullScreen() || !w->windowHandle())
        return;
    if (!w->windowHandle()->startSystemResize(m_edges)) {
        // Some window systems cannot start a native resize for a custom frame.
        m_press = e->globalPosition().toPoint();
        m_initial = w->geometry();
    }
}

void LunaEdge::mouseMoveEvent(QMouseEvent *e)
{
    auto *w = window();
    if (!m_initial.isValid() || !(e->buttons() & Qt::LeftButton) ||
        w->isMaximized() || w->isFullScreen())
        return;
    const QPoint delta = e->globalPosition().toPoint() - m_press;
    QRect next = m_initial;
    if (m_edges & Qt::LeftEdge)
        next.setLeft(next.left() + delta.x());
    if (m_edges & Qt::RightEdge)
        next.setRight(next.right() + delta.x());
    if (m_edges & Qt::TopEdge)
        next.setTop(next.top() + delta.y());
    if (m_edges & Qt::BottomEdge)
        next.setBottom(next.bottom() + delta.y());
    next.setSize(next.size().expandedTo(w->minimumSize()).boundedTo(w->maximumSize()));
    if (m_edges & Qt::LeftEdge)
        next.moveRight(m_initial.right());
    if (m_edges & Qt::TopEdge)
        next.moveBottom(m_initial.bottom());
    w->setGeometry(next);
}

void LunaEdge::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton)
        m_initial = {};
}

// ---------------------------------------------------------------------- Frame

LunaFrame *LunaFrame::attach(QWidget *window)
{
    if (!window || !window->isWindow() || window->property("lunaFramed").toBool())
        return nullptr;
    return new LunaFrame(window);
}

LunaFrame::LunaFrame(QWidget *window)
    : QObject(window), m_window(window), m_backdrop(nullptr), m_title(nullptr),
      m_margins(window->contentsMargins()), m_mask(window->mask()),
      m_minimum(window->minimumSize()), m_maximum(window->maximumSize()),
      m_wasFrameless(window->windowFlags().testFlag(Qt::FramelessWindowHint))
{
    window->setProperty("lunaFramed", true);
    if (window->property("_q_custom_style_disabled").toBool()) {
        m_previewArea = qobject_cast<QAbstractScrollArea *>(window);
        if (m_previewArea)
            m_margins = PreviewViewport::margins(m_previewArea);
    }

    const bool wasVisible = window->isVisible();
    const QPoint position = window->pos();
    const Qt::WindowStates state = window->windowState();

    // Replace the system frame. A visible window is hidden by this and shown again below.
    window->setWindowFlag(Qt::FramelessWindowHint, true);

    // Preserve the client size, including widgets with a fixed size or axis.
    const QSize extra(2 * LunaChrome::border(m_window), LunaChrome::height(m_window) + LunaChrome::border(m_window));
    const QSize oldSize = window->size();
    const QSize limit(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    window->setMaximumSize((m_maximum + extra).boundedTo(limit));
    if (!m_minimum.isNull())
        window->setMinimumSize((m_minimum + extra).boundedTo(limit));
    if (!(state & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized))) {
        window->resize(oldSize + extra);
        m_addedSize = window->size() - oldSize;
    } else {
        m_addedSize = QSize(0, 0);
    }
    window->setWindowState(state);

    // Designer also previews dialogs with manually positioned controls. Their
    // coordinates are relative to the original client area, not to the frame.
    if (!window->layout() && window->property("_q_custom_style_disabled").toBool()
        && !m_previewArea) {
        const auto children = window->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
        for (auto *child : children)
            if (!child->isWindow())
                m_previewControls.append(child);
    }

    // Created in this order: the later ones lie on top
    m_backdrop = new LunaBackdrop(window);
    m_title = new LunaTitleBar(window);
#ifdef Q_OS_WIN
    // On Windows the system hit test does the job of the resize strips, see nativeEventFilter():
    // no widget ever catches the mouse on the border.
    m_nativeHitTest = QGuiApplication::platformName() == "windows" &&
                      !qEnvironmentVariableIsSet("LUNA_FRAME_NO_HITTEST");
#endif
    if (!m_nativeHitTest) {
        const Qt::Edges all[] = {
            Qt::LeftEdge | Qt::TopEdge, Qt::TopEdge, Qt::RightEdge | Qt::TopEdge, Qt::LeftEdge,
            Qt::RightEdge, Qt::LeftEdge | Qt::BottomEdge, Qt::BottomEdge, Qt::RightEdge | Qt::BottomEdge };
        for (Qt::Edges e : all)
            m_edges.append(new LunaEdge(window, e));
    }

    window->installEventFilter(this);
#ifdef Q_OS_WIN
    if ((m_nativeHitTest || debugOn()) && QCoreApplication::instance())
        QCoreApplication::instance()->installNativeEventFilter(this);   // removed again by the destructor
#endif
    if (debugOn()) {
        static QPointer<QObject> debugFilter;
        if (!debugFilter && QCoreApplication::instance()) {
            debugFilter = new LunaDebugFilter(QCoreApplication::instance());
            QCoreApplication::instance()->installEventFilter(debugFilter);
        }
        logLine(QString("LunaFrame attached to %1, native hit test: %2, mask: %3")
                    .arg(widgetName(window)).arg(m_nativeHitTest).arg(!noMask()));
    }
    relayout();
    if (wasVisible || window->testAttribute(Qt::WA_Moved))
        window->move(position);
    if (wasVisible)
        window->show();
}

void LunaFrame::detach()
{
    if (!m_window)
        return;
    QWidget *w = m_window;
    w->removeEventFilter(this);
#ifdef Q_OS_WIN
    if (QCoreApplication::instance())
        QCoreApplication::instance()->removeNativeEventFilter(this);
#endif
    const auto state = w->windowState();
    const auto position = w->pos();
    const auto size = w->size();
    const bool visible = w->isVisible();
    // Qt may still be iterating the old style's widget list.
    for (QWidget *child : {m_backdrop, static_cast<QWidget *>(m_title)}) {
        child->hide();
        child->deleteLater();
    }
    for (auto *edge : std::as_const(m_edges)) {
        edge->hide();
        edge->deleteLater();
    }
    offsetPreviewControls({});
    if (m_previewArea)
        PreviewViewport::apply(m_previewArea, m_margins);
    else
        w->setContentsMargins(m_margins);
    w->setMinimumSize(m_minimum);
    w->setMaximumSize(m_maximum);
    w->setWindowFlag(Qt::FramelessWindowHint, m_wasFrameless);
    w->setMask(m_mask);
    if (!(state & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized)))
        w->resize(size - m_addedSize);
    w->move(position);
    w->setWindowState(state);
    if (visible)
        w->show();
    w->setProperty("lunaFramed", QVariant());
    m_window = nullptr;
    deleteLater();
}

bool LunaFrame::eventFilter(QObject *watched, QEvent *e)
{
    if (watched == m_window) {
        switch (e->type()) {
        case QEvent::LayoutRequest:
        case QEvent::Resize:
            relayout();
            dump("Resize");
            break;
        case QEvent::WindowStateChange:
            relayout();
            dump("WindowStateChange");
            break;
        case QEvent::Show:
#ifdef Q_OS_WIN
            // During a first show Qt may still have the previous native caption
            // height cached. Apply an explicit move after the new HWND is ready.
            if (m_window->windowHandle() && m_window->testAttribute(Qt::WA_Moved)
                && m_window->frameGeometry().size() != m_window->size()) {
                const QPoint target = m_window->pos();
                const QPoint nativePos = m_window->windowHandle()->position();
                QTimer::singleShot(0, this, [this, target, nativePos] {
                    if (m_window && m_window->isVisible() && !m_window->isMaximized()
                        && !m_window->isFullScreen() && m_window->windowHandle()
                        && m_window->windowHandle()->position() == nativePos)
                        m_window->windowHandle()->setPosition(target);
                });
            }
#endif
            relayout();
            dump("Show");
            break;
        case QEvent::ActivationChange:      // active or inactive: switch colours
        case QEvent::WindowTitleChange:
        case QEvent::WindowIconChange:
            m_title->updateState();
            m_backdrop->update();
            break;
        default:
            break;
        }
    }
    return QObject::eventFilter(watched, e);
}


// ------------------------------------------------------------ Hit test

// Which part of the frame lies under the point p (window coordinates)?
// Borders only count while the window is not maximized.
LunaFrame::Zone LunaFrame::zoneAt(const QPoint &p) const
{
    const int w = m_window->width(), h = m_window->height();
    if (p.x() < 0 || p.y() < 0 || p.x() >= w || p.y() >= h)
        return Zone::Client;

    if (m_window->isFullScreen())
        return Zone::Client;
    if (!m_window->isMaximized()) {
        const bool horizontal = LunaChrome::canResize(m_window, Qt::Horizontal);
        const bool vertical = LunaChrome::canResize(m_window, Qt::Vertical);
        const int t = LunaChrome::border(m_window), c = t + 2;     // strip thickness, corner size
        const bool nearLeft = horizontal && p.x() < c, nearRight = horizontal && p.x() >= w - c;
        const bool nearTop = vertical && p.y() < c, nearBottom = vertical && p.y() >= h - c;
        if (nearTop && nearLeft)     return Zone::TopLeft;
        if (nearTop && nearRight)    return Zone::TopRight;
        if (nearBottom && nearLeft)  return Zone::BottomLeft;
        if (nearBottom && nearRight) return Zone::BottomRight;
        if (horizontal && p.x() < t)               return Zone::Left;
        if (horizontal && p.x() >= w - t)          return Zone::Right;
        if (vertical && p.y() < t)               return Zone::Top;
        if (vertical && p.y() >= h - t)          return Zone::Bottom;
    }

    // Title bar: the bare bar moves the window, its buttons are ordinary widgets
    if (p.y() < LunaChrome::height(m_window) && !(m_title->hasIcon() && p.x() < 24) && m_window->childAt(p) == m_title)
        return Zone::Caption;
    return Zone::Client;
}

#ifdef Q_OS_WIN
// A frameless HWND lacks WS_THICKFRAME. Returning a resize hit alone does
// not start the Windows sizing loop on this kind of window.
bool LunaFrame::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
    if (eventType != "windows_generic_MSG" || !message || !m_window)
        return false;
    const MSG *msg = static_cast<const MSG *>(message);
    // Qt 6.5 delivers non-client mouse presses to application filters at
    // dispatch, without a result slot. Other messages wait for HWND delivery.
    if (!result && msg->message != WM_NCLBUTTONDOWN)
        return false;

    if (!debugOn() && msg->message != WM_NCHITTEST && msg->message != WM_NCLBUTTONDBLCLK
        && msg->message != WM_NCRBUTTONUP && msg->message != WM_SYSCOMMAND
        && msg->message != WM_NCLBUTTONDOWN && msg->message != WM_SETCURSOR)
        return false;

    // Only messages for our own window (effectiveWinId() does not create anything)
    const WId id = m_window->effectiveWinId();
    if (!id || reinterpret_cast<HWND>(id) != msg->hwnd)
        return false;

    if (debugOn()) {
        switch (msg->message) {
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_NCLBUTTONDOWN: case WM_NCLBUTTONUP:
        case WM_MOUSELEAVE: case WM_CAPTURECHANGED: case WM_ACTIVATE: case WM_MOUSEACTIVATE:
        case WM_ENABLE: {
            const char *name = msg->message == WM_LBUTTONDOWN ? "WM_LBUTTONDOWN" :
                msg->message == WM_LBUTTONUP ? "WM_LBUTTONUP" :
                msg->message == WM_NCLBUTTONDOWN ? "WM_NCLBUTTONDOWN" :
                msg->message == WM_NCLBUTTONUP ? "WM_NCLBUTTONUP" :
                msg->message == WM_MOUSELEAVE ? "WM_MOUSELEAVE" :
                msg->message == WM_CAPTURECHANGED ? "WM_CAPTURECHANGED" :
                msg->message == WM_ACTIVATE ? "WM_ACTIVATE" :
                msg->message == WM_MOUSEACTIVATE ? "WM_MOUSEACTIVATE" : "WM_ENABLE";
            POINT cur = {0, 0};
            GetCursorPos(&cur);
            logLine(QString("native %1 (%2) wParam=%3 lParam=(%4,%5) cursor=(%6,%7) capture=%8 "
                            "foreground=%9 enabled=%10")
                        .arg(name, eventType.constData()).arg(qulonglong(msg->wParam))
                        .arg(GET_X_LPARAM(msg->lParam)).arg(GET_Y_LPARAM(msg->lParam))
                        .arg(cur.x).arg(cur.y)
                        .arg(GetCapture() == msg->hwnd ? "this window" : (GetCapture() ? "other" : "none"))
                        .arg(GetForegroundWindow() == msg->hwnd).arg(IsWindowEnabled(msg->hwnd)));
            break;
        }
        case WM_SETCURSOR: {
            static int lastHit = -1;
            if (int(LOWORD(msg->lParam)) != lastHit) {
                lastHit = LOWORD(msg->lParam);
                logLine(QString("native WM_SETCURSOR hit test code %1").arg(lastHit));
            }
            break;
        }
        default:
            break;
        }
    }

    if (m_window->isFullScreen())
        return false;
    if (msg->message == WM_NCLBUTTONDOWN) {
        if (!m_nativeHitTest || m_window->isMaximized() || msg->wParam < HTLEFT ||
            msg->wParam > HTBOTTOMRIGHT || !m_window->windowHandle())
            return false;
        // Win32 orders the eight resize hit codes consecutively from HTLEFT.
        static const Qt::Edges edges[] = {
            Qt::LeftEdge, Qt::RightEdge, Qt::TopEdge, Qt::TopEdge | Qt::LeftEdge,
            Qt::TopEdge | Qt::RightEdge, Qt::BottomEdge, Qt::BottomEdge | Qt::LeftEdge,
            Qt::BottomEdge | Qt::RightEdge
        };
        const auto sides = edges[msg->wParam - HTLEFT];
        if (((sides & (Qt::LeftEdge | Qt::RightEdge)) && !LunaChrome::canResize(m_window, Qt::Horizontal)) ||
            ((sides & (Qt::TopEdge | Qt::BottomEdge)) && !LunaChrome::canResize(m_window, Qt::Vertical)))
            return false;
        if (result)
            *result = 0;
        return m_window->windowHandle()->startSystemResize(sides);
    }
    if ((msg->message == WM_NCRBUTTONUP && msg->wParam == HTCAPTION)
        || (msg->message == WM_SYSCOMMAND && (msg->wParam & 0xfff0) == SC_KEYMENU
            && msg->lParam == VK_SPACE)) {
        const QPoint pos = msg->message == WM_NCRBUTTONUP ? QCursor::pos()
            : m_window->mapToGlobal(QPoint(0,LunaChrome::height(m_window)));
        QTimer::singleShot(0, m_title, [title = m_title, pos] { title->systemMenu(pos); });
        *result = 0;
        return true;
    }
    if (!m_nativeHitTest)
        return false;
    if (msg->message == WM_SETCURSOR && !m_window->isMaximized()) {
        const int hit = LOWORD(msg->lParam);
        if (hit >= HTLEFT && hit <= HTBOTTOMRIGHT) {
            static const LPCWSTR cursors[] = {
                IDC_SIZEWE, IDC_SIZEWE, IDC_SIZENS, IDC_SIZENWSE,
                IDC_SIZENESW, IDC_SIZENS, IDC_SIZENESW, IDC_SIZENWSE
            };
            SetCursor(LoadCursorW(nullptr, cursors[hit - HTLEFT]));
            *result = TRUE;
            return true;
        }
    }
    if (msg->message == WM_NCLBUTTONDBLCLK && msg->wParam == HTCAPTION) {
        QTimer::singleShot(0, m_title, &LunaTitleBar::toggleMaximize);
        *result = 0;
        return true;
    }
    if (msg->message != WM_NCHITTEST)
        return false;

    // The mouse position arrives in screen pixels; the window has no frame of its own,
    // so its outer rectangle is its client area.
    RECT r;
    if (!GetWindowRect(msg->hwnd, &r))
        return false;
    const qreal dpr = m_window->devicePixelRatioF();
    const QPoint p(qFloor((GET_X_LPARAM(msg->lParam) - r.left) / dpr),
                   qFloor((GET_Y_LPARAM(msg->lParam) - r.top) / dpr));

    const Zone zone = zoneAt(p);
    if (debugOn() && int(zone) != m_lastHit) {
        m_lastHit = int(zone);
        static const char *names[] = { "Client", "Caption", "Left", "Right", "Top", "Bottom",
                                       "TopLeft", "TopRight", "BottomLeft", "BottomRight" };
        logLine(QString("native WM_NCHITTEST screen=(%1,%2) -> window=(%3,%4) dpr=%5 zone=%6")
                    .arg(GET_X_LPARAM(msg->lParam)).arg(GET_Y_LPARAM(msg->lParam))
                    .arg(p.x()).arg(p.y()).arg(dpr).arg(names[int(zone)]));
    }
    switch (zone) {
    case Zone::Caption:     *result = HTCAPTION;     return true;
    case Zone::Left:        *result = HTLEFT;        return true;
    case Zone::Right:       *result = HTRIGHT;       return true;
    case Zone::Top:         *result = HTTOP;         return true;
    case Zone::Bottom:      *result = HTBOTTOM;      return true;
    case Zone::TopLeft:     *result = HTTOPLEFT;     return true;
    case Zone::TopRight:    *result = HTTOPRIGHT;    return true;
    case Zone::BottomLeft:  *result = HTBOTTOMLEFT;  return true;
    case Zone::BottomRight: *result = HTBOTTOMRIGHT; return true;
    case Zone::Client:      break;
    }
    return false;                       // client area: Windows and Qt handle it as usual
}
#endif


// Writes the state of the window (Qt and, on Windows, the native one) to the log
void LunaFrame::dump(const char *why)
{
    if (!debugOn())
        return;
    QString s = QString("STATE after %1: geometry=%2,%3 %4x%5 frame=%6,%7 %8x%9 maximized=%10 dpr=%11 "
                        "minSizeHint=%12x%13 minimumSize=%14x%15 flags=0x%16 enabled=%17 active=%18 opacity=%19")
        .arg(why).arg(m_window->x()).arg(m_window->y()).arg(m_window->width()).arg(m_window->height())
        .arg(m_window->frameGeometry().x()).arg(m_window->frameGeometry().y())
        .arg(m_window->frameGeometry().width()).arg(m_window->frameGeometry().height())
        .arg(m_window->isMaximized()).arg(m_window->devicePixelRatioF())
        .arg(m_window->minimumSizeHint().width()).arg(m_window->minimumSizeHint().height())
        .arg(m_window->minimumSize().width()).arg(m_window->minimumSize().height())
        .arg(quint32(m_window->windowFlags()), 0, 16)
        .arg(m_window->isEnabled()).arg(m_window->isActiveWindow()).arg(m_window->windowOpacity());
    const QRect mb = m_window->mask().boundingRect();
    s += QString(" mask=%1,%2 %3x%4 (%5 rects) contentsRect=%6,%7 %8x%9")
        .arg(mb.x()).arg(mb.y()).arg(mb.width()).arg(mb.height()).arg(m_window->mask().rectCount())
        .arg(m_window->contentsRect().x()).arg(m_window->contentsRect().y())
        .arg(m_window->contentsRect().width()).arg(m_window->contentsRect().height());
    if (const QScreen *screen = m_window->screen())
        s += QString(" screen='%1' screenDpr=%2 screenGeometry=%3,%4 %5x%6")
            .arg(screen->name()).arg(screen->devicePixelRatio())
            .arg(screen->geometry().x()).arg(screen->geometry().y())
            .arg(screen->geometry().width()).arg(screen->geometry().height());
#ifdef Q_OS_WIN
    if (const WId id = m_window->effectiveWinId()) {
        const HWND hwnd = reinterpret_cast<HWND>(id);
        RECT wr = {0, 0, 0, 0}, cr = {0, 0, 0, 0}, rg = {0, 0, 0, 0};
        GetWindowRect(hwnd, &wr);
        GetClientRect(hwnd, &cr);
        const int regionType = GetWindowRgnBox(hwnd, &rg);   // 0 = no window region
        s += QString(" | native: windowRect=%1,%2 %3x%4 clientRect=%5x%6 style=0x%7 exStyle=0x%8 "
                     "regionType=%9 regionBox=%10,%11 %12x%13")
            .arg(wr.left).arg(wr.top).arg(wr.right - wr.left).arg(wr.bottom - wr.top)
            .arg(cr.right - cr.left).arg(cr.bottom - cr.top)
            .arg(qulonglong(GetWindowLongPtr(hwnd, GWL_STYLE)), 0, 16)
            .arg(qulonglong(GetWindowLongPtr(hwnd, GWL_EXSTYLE)), 0, 16)
            .arg(regionType).arg(rg.left).arg(rg.top).arg(rg.right - rg.left).arg(rg.bottom - rg.top);
    }
#endif
    if (s != m_lastDump) {          // the same state is written only once
        m_lastDump = s;
        logLine(s);
    }
}

void LunaFrame::offsetPreviewControls(const QPoint &offset)
{
    if (offset == m_previewOffset)
        return;
    for (const auto &child : std::as_const(m_previewControls)) {
        if (child && child->parentWidget() == m_window)
            child->move(child->pos() + offset - m_previewOffset);
    }
    m_previewOffset = offset;
}

void LunaFrame::relayout()
{
    if (m_layingOut)
        return;
    QScopedValueRollback<bool> guard(m_layingOut, true);
    const bool full = m_window->isFullScreen();
    const bool maximized = m_window->isMaximized();
    const int b = maximized || full ? 0 : LunaChrome::border(m_window);
    const auto margins = m_margins + QMargins(b, full ? 0 : LunaChrome::height(m_window), b, b);
    if (m_previewArea)
        PreviewViewport::apply(m_previewArea, margins);
    else
        m_window->setContentsMargins(margins);
    offsetPreviewControls(QPoint(b, full ? 0 : LunaChrome::height(m_window)));
    m_title->setVisible(!full);
    m_title->updateState();
    m_backdrop->setVisible(!full);
    m_backdrop->update();

    const int w = m_window->width(), h = m_window->height();
    m_backdrop->setGeometry(0, 0, w, h);
    m_backdrop->lower();
    m_title->setGeometry(0, 0, w, LunaChrome::height(m_window));
    m_title->raise();

    // resize strips: thickness t, corner pieces c
    const int t = LunaChrome::border(m_window), c = t + 2;
    const QRect geometry[] = {
        QRect(0, 0, c, c),          QRect(c, 0, w - 2 * c, t),      QRect(w - c, 0, c, c),
        QRect(0, c, t, h - 2 * c),  QRect(w - t, c, t, h - 2 * c),
        QRect(0, h - c, c, c),      QRect(c, h - t, w - 2 * c, t),  QRect(w - c, h - c, c, c) };
    for (int i = 0; i < m_edges.size(); ++i) {
        m_edges[i]->setGeometry(geometry[i]);
        const auto sides = m_edges[i]->edges();
        m_edges[i]->setVisible(!maximized && !full &&
            (!(sides & (Qt::LeftEdge | Qt::RightEdge)) || LunaChrome::canResize(m_window, Qt::Horizontal)) &&
            (!(sides & (Qt::TopEdge | Qt::BottomEdge)) || LunaChrome::canResize(m_window, Qt::Vertical)));
        m_edges[i]->raise();
    }
    updateMask();
}

// The two top corners are cut in small steps, like the stepped corners of Windows XP.
void LunaFrame::updateMask()
{
    if (m_window->isMaximized() || m_window->isFullScreen() || noMask()) {
        m_window->setMask(m_mask);
        return;
    }
    static const int cut[] = { 5, 3, 2, 1, 1 };   // pixels removed per row, from the corner
    const int w = m_window->width(), h = m_window->height();
    QRegion region(0, 0, w, h);
    for (int row = 0; row < 5; ++row) {
        region -= QRect(0, row, cut[row], 1);
        region -= QRect(w - cut[row], row, cut[row], 1);
    }
    if (!m_mask.isEmpty())
        region &= m_mask;
    if (m_window->mask() != region)
        m_window->setMask(region);
}
