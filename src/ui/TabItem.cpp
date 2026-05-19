#include "ui/TabItem.h"

#include "ui/MIcons.h"

#include <QAction>
#include <QColor>
#include <QContextMenuEvent>
#include <QEnterEvent>
#include <QFont>
#include <QFontMetrics>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QRect>

// ── Constants ─────────────────────────────────────────────────────────────────
static constexpr int kFavCompact   = 16;   // favicon px in icon-only mode (same as expanded)
static constexpr int kFavExpanded  = 16;   // favicon px in expanded mode
static constexpr int kItemHCompact = 34;   // item height in icon-only mode (same as normal)
static constexpr int kItemHNormal  = 34;   // item height in expanded mode
static constexpr int kCloseArea    = 18;   // close button hit-area size

// Sidebar background colour — keep in sync with BrowserTheme::kBgSidebar
static const QColor kSidebarBg(0x14, 0x14, 0x14);

// ── Construction ──────────────────────────────────────────────────────────────

TabItem::TabItem(int tabId, QWidget* parent)
    : QWidget(parent)
    , m_tabId(tabId)
{
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
    m_title = QStringLiteral("New Tab");
    setToolTip(m_title);
    applySize();
}

void TabItem::applySize()
{
    if (m_pinnedSquare) {
        setFixedSize(40, 40);   // rebuildPinnedList overrides this; keep in sync
    } else {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumWidth(0);
        setMaximumWidth(QWIDGETSIZE_MAX);
        setFixedHeight(m_compact ? kItemHCompact : kItemHNormal);
    }
}

// ── Setters ───────────────────────────────────────────────────────────────────

void TabItem::setTitle(const QString& t)
{
    m_title = t.trimmed().isEmpty() ? QStringLiteral("New Tab") : t;
    setToolTip(m_title);
    update();
}

void TabItem::setFavicon(const QString& /*emoji*/)
{
    // Clear any real favicon — globe icon will be drawn in paintEvent
    m_faviconPx = QPixmap{};
    update();
}

void TabItem::setFaviconPixmap(const QPixmap& px)
{
    m_faviconPx = px;
    update();
}

void TabItem::setActive(bool active)
{
    if (m_active == active) return;
    m_active = active;
    update();
}

void TabItem::setPinned(bool pinned)
{
    if (m_pinned == pinned) return;
    m_pinned = pinned;
    m_closeHovered = false;
    update();
}

void TabItem::setCompact(bool compact)
{
    if (m_compact == compact) return;
    m_compact = compact;
    m_closeHovered = false;
    applySize();
    update();
}

void TabItem::setPinnedSquare(bool sq)
{
    if (m_pinnedSquare == sq) return;
    m_pinnedSquare = sq;
    if (sq) m_compact = true;    // icon-only paint branch
    m_closeHovered = false;
    applySize();
    update();
}

// ── Helpers ───────────────────────────────────────────────────────────────────

QRect TabItem::closeBtnRect() const
{
    const QRect r = rect();
    return {r.right() - kCloseArea - 4, (r.height() - kCloseArea) / 2,
            kCloseArea, kCloseArea};
}

// ── Paint ─────────────────────────────────────────────────────────────────────

void TabItem::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    const QRect r       = rect();
    const bool iconMode = m_compact;

    // ── Pinned square mode (compact icon grid, Zen-style 44×44) ─────────────
    if (m_pinnedSquare) {
        const QRect bg = r.adjusted(3, 3, -3, -3);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, m_active ? 28 : (m_hovered ? 18 : 0)));
        p.drawRoundedRect(bg, 8, 8);

        // Active accent ring — gray, not blue
        if (m_active) {
            p.setPen(QPen(QColor(0x70, 0x70, 0x70), 1.5));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(bg.adjusted(1, 1, -1, -1), 7, 7);
        }

        const int favSize = 20;
        const int favX = (r.width()  - favSize) / 2;
        const int favY = (r.height() - favSize) / 2;

        if (!m_faviconPx.isNull()) {
            const QPixmap scaled = m_faviconPx.scaled(
                favSize, favSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            p.drawPixmap(favX + (favSize - scaled.width())  / 2,
                         favY + (favSize - scaled.height()) / 2,
                         scaled);
        } else {
            p.setFont(MIcons::font(favSize));
            p.setPen(QColor(0x88, 0x88, 0x88));
            p.drawText(QRect(favX, favY, favSize, favSize), Qt::AlignCenter,
                       MIcons::str(MIcons::kLanguage));
        }
        return;
    }

    // ── Background card ────────────────────────────────────────────
    // Active: white pill. Dragging/tearing: dimmer pill. Inactive: nothing (transparent).
    {
        const int alpha = (m_isDragReorder || m_isTearingOff) ? 10 : (m_active ? 22 : 0);
        if (alpha > 0) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, alpha));
            p.drawRoundedRect(r.adjusted(4, 3, -4, -3), 8, 8);
        }
    }

    // ── Favicon ───────────────────────────────────────────────────
    const int favSize = kFavExpanded;   // same in both modes
    const int favX    = 12;             // fixed left-aligned position in both modes
    const int favY    = (r.height() - favSize) / 2;

    if (!m_faviconPx.isNull()) {
        const QPixmap scaled = m_faviconPx.scaled(
            favSize, favSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap(favX + (favSize - scaled.width())  / 2,
                     favY + (favSize - scaled.height()) / 2,
                     scaled);
    } else {
        // Material Icons globe (language icon)
        p.setFont(MIcons::font(favSize));
        p.setPen(QColor(0x70, 0x70, 0x70));
        p.drawText(QRect(favX, favY, favSize, favSize), Qt::AlignCenter,
                   MIcons::str(MIcons::kLanguage));
    }

    if (iconMode) return;

    // ── Title (expanded mode) ─────────────────────────────────────
    const bool showClose = m_hovered || m_active;
    const int  titleX    = 12 + kFavExpanded + 8;
    const int  titleMaxX = showClose ? (r.right() - kCloseArea - 12) : (r.right() - 8);
    const QRect titleRect(titleX, 0, qMax(0, titleMaxX - titleX), r.height());

    QFont titleFont(QStringLiteral("Segoe UI"));
    titleFont.setPixelSize(13);
    p.setFont(titleFont);
    p.setPen(m_active ? QColor(0xe2, 0xe2, 0xe2) : QColor(0x8a, 0x8a, 0x8a));
    const QFontMetrics fm(titleFont);
    p.drawText(titleRect, Qt::AlignVCenter | Qt::AlignLeft,
               fm.elidedText(m_title, Qt::ElideRight, titleRect.width()));

    // ── Pin indicator (small push-pin icon, top-right corner for pinned tabs) ──
    if (m_pinned && !showClose) {
        const int pinSz = 11;
        p.setFont(MIcons::font(pinSz));
        p.setPen(QColor(0x55, 0x55, 0x55));
        p.drawText(QRect(r.right() - pinSz - 4, (r.height() - pinSz) / 2, pinSz, pinSz),
                   Qt::AlignCenter, MIcons::str(MIcons::kPushPin));
    }

    // ── Close button (× on hover or active) ───────────────────────
    if (showClose) {
        const QRect cr = closeBtnRect();
        if (m_closeHovered) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, 20));
            p.drawRoundedRect(cr, 5, 5);
        }
        const int mg = 6;
        const QRect cx = cr.adjusted(mg, mg, -mg, -mg);
        p.setPen(QPen(m_closeHovered ? QColor(0xe0, 0xe0, 0xe0) : QColor(0x70, 0x70, 0x70),
                      1.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(cx.topLeft(),  cx.bottomRight());
        p.drawLine(cx.topRight(), cx.bottomLeft());
    }
}

// ── Mouse ─────────────────────────────────────────────────────────────────────

void TabItem::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragStartPos = event->globalPosition().toPoint();
        m_dragging = false;

        if (!m_compact && (m_hovered || m_active) && closeBtnRect().contains(event->pos())) {
            // Close button: fire immediately, don't start drag tracking
            emit closeRequested(m_tabId);
            event->accept();
            return;
        }

        emit clicked(m_tabId);
        grabMouse();   // track mouse globally so drag works over CEF HWND
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TabItem::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_isDragReorder) {
            emit dragReorderReleased(m_tabId, event->globalPosition().toPoint());
            m_isDragReorder = false;
            update();
        } else if (m_isTearingOff) {
            // Tear-off fires on release so we know the final drop position
            m_isTearingOff = false;
            releaseMouse();
            m_dragging = false;
            emit tearOffRequested(m_tabId, event->globalPosition().toPoint());
            event->accept();
            return;
        }
        releaseMouse();
        m_dragging = false;
        update();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void TabItem::mouseMoveEvent(QMouseEvent* event)
{
    if (event->buttons() & Qt::LeftButton) {
        const QPoint delta = event->globalPosition().toPoint() - m_dragStartPos;
        if (!m_dragging) {
            // Rightward horizontal drag → enter tear-off mode (fires on release)
            if (delta.x() > 60 && qAbs(delta.y()) < qAbs(delta.x())) {
                m_dragging = true;
                m_isTearingOff = true;
                update();  // visually dim while tearing off
            }
            // Vertical drag → reorder within sidebar (threshold 6 px)
            if (!m_isTearingOff && qAbs(delta.y()) > 6 && qAbs(delta.y()) > qAbs(delta.x())) {
                m_dragging = true;
                m_isDragReorder = true;
                update();
            }
        }
        if (m_isDragReorder) {
            emit dragReorderMoved(m_tabId, event->globalPosition().toPoint());
            event->accept();
            return;
        }
    }

    if (!m_compact && !m_dragging) {
        const bool ch = (m_hovered || m_active) && closeBtnRect().contains(event->pos());
        if (ch != m_closeHovered) {
            m_closeHovered = ch;
            update();
        }
    }
    QWidget::mouseMoveEvent(event);
}

void TabItem::enterEvent(QEnterEvent* event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}

void TabItem::leaveEvent(QEvent* event)
{
    m_hovered      = false;
    m_closeHovered = false;
    update();
    QWidget::leaveEvent(event);
}

void TabItem::contextMenuEvent(QContextMenuEvent* event)
{
    QMenu menu(this);
    if (m_pinned) {
        auto* unpin = menu.addAction(QStringLiteral("Unpin Tab"));
        connect(unpin, &QAction::triggered, this, [this]() { emit unpinRequested(m_tabId); });
    } else {
        auto* pin = menu.addAction(QStringLiteral("Pin Tab"));
        connect(pin, &QAction::triggered, this, [this]() { emit pinRequested(m_tabId); });
    }
    menu.addSeparator();
    auto* toFolder = menu.addAction(QStringLiteral("Move to Folder"));
    connect(toFolder, &QAction::triggered, this, [this]() { emit folderRequested(m_tabId); });
    auto* fromFolder = menu.addAction(QStringLiteral("Remove from Folder"));
    connect(fromFolder, &QAction::triggered, this, [this]() { emit removeFolderRequested(m_tabId); });
    menu.addSeparator();
    auto* close = menu.addAction(QStringLiteral("Close Tab"));
    connect(close, &QAction::triggered, this, [this]() { emit closeRequested(m_tabId); });
    menu.exec(event->globalPos());
}
