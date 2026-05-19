#include "ui/TabFolder.h"
#include "ui/Icons.h"
#include "ui/MIcons.h"

#include <QAction>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QVBoxLayout>
#include <QInputDialog>
#include <QLineEdit>

TabFolder::TabFolder(int id, const QString& name, const QColor& color, QWidget* parent)
    : QWidget(parent), m_id(id), m_name(name), m_color(color)
{
    setObjectName(QStringLiteral("tabFolder"));
    setAttribute(Qt::WA_OpaquePaintEvent);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // ── Header row ────────────────────────────────────────────────
    m_header = new QWidget(this);
    m_header->setFixedHeight(34);   // matches kItemHNormal
    m_header->setCursor(Qt::PointingHandCursor);
    m_header->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    // Hover is painted in TabFolder::paintEvent — keep header transparent
    m_header->setStyleSheet(QStringLiteral("background: transparent;"));
    m_header->installEventFilter(this);

    auto* hlay = new QHBoxLayout(m_header);
    hlay->setContentsMargins(12, 0, 8, 0);  // align folder icon with tab favicons
    hlay->setSpacing(6);

    // Folder open/closed icon (SVG via Icons namespace)
    m_folderIcon = new QLabel(m_header);
    m_folderIcon->setFixedSize(16, 16);
    m_folderIcon->setAlignment(Qt::AlignCenter);
    hlay->addWidget(m_folderIcon);

    // Colored dot
    m_dot = new QLabel(m_header);
    m_dot->setFixedSize(6, 6);
    m_dot->setStyleSheet(QString("background: %1; border-radius: 3px;").arg(color.name()));
    hlay->addWidget(m_dot);

    // Name label
    m_nameLabel = new QLabel(m_name, m_header);
    m_nameLabel->setStyleSheet(QStringLiteral(
        "color: #909090; font-size: 13px; font-family: 'Segoe UI'; background: transparent;"));
    hlay->addWidget(m_nameLabel, 1);

    outer->addWidget(m_header);

    // ── Content area (indented to show hierarchy) ─────────────────
    m_content = new QWidget(this);
    m_contentLayout = new QVBoxLayout(m_content);
    m_contentLayout->setContentsMargins(10, 0, 0, 0);
    m_contentLayout->setSpacing(2);
    outer->addWidget(m_content);

    updateArrow();
}

bool TabFolder::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_header) {
        if (event->type() == QEvent::Enter) {
            m_headerHovered = true;
            update();
            return false;
        }
        if (event->type() == QEvent::Leave) {
            m_headerHovered = false;
            update();
            return false;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                setExpanded(!m_expanded);
                emit expandToggled(m_expanded);
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void TabFolder::setName(const QString& name)
{
    m_name = name;
    m_nameLabel->setText(name);
}

void TabFolder::setColor(const QColor& color)
{
    m_color = color;
    m_dot->setStyleSheet(QString("background: %1; border-radius: 3px;").arg(color.name()));
    update();
}

void TabFolder::setExpanded(bool expanded)
{
    m_expanded = expanded;
    m_content->setVisible(expanded);
    updateArrow();
}

void TabFolder::setCollapsed(bool collapsed)
{
    // Keep header visible (folder icon + colored accent bar always shown);
    // just hide the text labels when the sidebar is narrow.
    m_nameLabel->setVisible(!collapsed);
    m_dot->setVisible(!collapsed);
    m_contentLayout->setContentsMargins(collapsed ? 0 : 10, 0, 0, 0);
    // Always respect the folder's own expanded state — never force-show content.
    m_content->setVisible(m_expanded);
}

void TabFolder::updateArrow()
{
    // Swap folder icon: open folder SVG when expanded, closed folder SVG when collapsed
    const QIcon icon = m_expanded ? Icons::folderOpen() : Icons::folder();
    m_folderIcon->setPixmap(icon.pixmap(16, 16));
    m_folderIcon->setToolTip(m_expanded ? QStringLiteral("Collapse") : QStringLiteral("Expand"));
}

void TabFolder::addTab(QWidget* tabItem)
{
    m_contentLayout->addWidget(tabItem);
}

void TabFolder::removeTab(QWidget* tabItem)
{
    m_contentLayout->removeWidget(tabItem);
    tabItem->setParent(nullptr);
}

bool TabFolder::isEmpty() const
{
    return m_contentLayout->count() == 0;
}

void TabFolder::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    p.fillRect(rect(), QColor(0x14, 0x14, 0x14));

    if (m_headerHovered && m_nameLabel->isVisible()) {
        const QRect bg = QRect(0, 0, width(), m_header->height()).adjusted(4, 3, -4, -3);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 11));
        p.drawRoundedRect(bg, 8, 8);
    }

    p.setPen(Qt::NoPen);
    p.setBrush(m_color);
    p.drawRoundedRect(0, 4, 3, m_header->height() - 8, 1.5, 1.5);
}

void TabFolder::contextMenuEvent(QContextMenuEvent* event)
{
    QMenu menu(this);

    auto* renameAct = menu.addAction(QStringLiteral("Rename"));

    // Color swatches submenu
    auto* colorMenu = menu.addMenu(QStringLiteral("Change color"));
    static const struct { const char* label; QColor color; } kColors[] = {
        {"Blue",   {0x4a, 0x9e, 0xff}},
        {"Green",  {0x7c, 0xd8, 0x7c}},
        {"Orange", {0xff, 0xa5, 0x00}},
        {"Red",    {0xff, 0x5f, 0x5f}},
        {"Purple", {0xc0, 0x80, 0xff}},
        {"Pink",   {0xff, 0xa0, 0xc0}},
        {"Teal",   {0x40, 0xc4, 0xaa}},
        {"Yellow", {0xff, 0xd7, 0x40}},
    };
    for (const auto& c : kColors) {
        QPixmap px(14, 14);
        px.fill(Qt::transparent);
        QPainter pp(&px);
        pp.setRenderHint(QPainter::Antialiasing);
        pp.setPen(Qt::NoPen);
        pp.setBrush(c.color);
        pp.drawEllipse(1, 1, 12, 12);
        auto* act = colorMenu->addAction(QIcon(px), QLatin1String(c.label));
        connect(act, &QAction::triggered, this, [this, col = c.color]() {
            setColor(col);
        });
    }

    menu.addSeparator();
    auto* deleteAct = menu.addAction(QStringLiteral("Delete folder"));

    connect(renameAct, &QAction::triggered, this, [this]() {
        const QString newName = QInputDialog::getText(
            this, QStringLiteral("Rename Folder"), QStringLiteral("Name:"),
            QLineEdit::Normal, m_name);
        if (!newName.isEmpty()) setName(newName);
    });
    connect(deleteAct, &QAction::triggered, this, [this]() { emit deleteRequested(m_id); });

    menu.exec(event->globalPos());
}

#include "moc_TabFolder.cpp"
