#include "ui/DownloadPanel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

DownloadPanel::DownloadPanel(QWidget* parent)
    : QFrame(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
{
    setObjectName(QStringLiteral("downloadPanel"));
    setFixedWidth(320);
    setStyleSheet(QStringLiteral(
        "QFrame#downloadPanel {"
        "  background: #1c1c1c;"
        "  border: 1px solid #303030;"
        "  border-radius: 6px;"
        "}"
        "QLabel#dlName { color: #c8c8c8; font-size: 12px; }"
        "QLabel#dlStatus { color: #666666; font-size: 11px; }"
        "QFrame#dlProgress { background: #4a9eff; border-radius: 2px; }"
        "QFrame#dlTrack { background: #2a2a2a; border-radius: 2px; }"
    ));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* header = new QLabel(QStringLiteral("Downloads"), this);
    header->setStyleSheet(QStringLiteral(
        "padding: 10px 14px 8px; font-size: 12px; font-weight: 600;"
        "color: #909090; border-bottom: 1px solid #282828;"
    ));
    rootLayout->addWidget(header);

    m_scroll = new QScrollArea(this);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setWidgetResizable(true);
    m_scroll->setMaximumHeight(360);

    m_listWidget = new QWidget(m_scroll);
    m_listLayout = new QVBoxLayout(m_listWidget);
    m_listLayout->setContentsMargins(0, 0, 0, 0);
    m_listLayout->setSpacing(0);

    m_emptyLabel = new QLabel(QStringLiteral("No downloads"), m_listWidget);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral(
        "color: #505050; font-size: 12px; padding: 24px;"
    ));
    m_listLayout->addWidget(m_emptyLabel);
    m_listLayout->addStretch();

    m_scroll->setWidget(m_listWidget);
    rootLayout->addWidget(m_scroll);
}

void DownloadPanel::ensureRow(const QString& id, const QString& filename)
{
    if (m_rows.contains(id)) return;

    m_emptyLabel->hide();

    auto* row = new QWidget(m_listWidget);
    row->setStyleSheet(QStringLiteral(
        "QWidget { border-bottom: 1px solid #242424; padding: 8px 14px; }"
    ));
    auto* rowLayout = new QVBoxLayout(row);
    rowLayout->setContentsMargins(14, 8, 14, 8);
    rowLayout->setSpacing(4);

    auto* nameLabel = new QLabel(filename, row);
    nameLabel->setObjectName(QStringLiteral("dlName"));
    nameLabel->setWordWrap(false);
    nameLabel->setMaximumWidth(280);
    rowLayout->addWidget(nameLabel);

    // Progress track + bar
    auto* track = new QFrame(row);
    track->setObjectName(QStringLiteral("dlTrack"));
    track->setFixedHeight(4);
    track->setMinimumWidth(0);

    auto* bar = new QFrame(track);
    bar->setObjectName(QStringLiteral("dlProgress"));
    bar->setFixedHeight(4);
    bar->setFixedWidth(0);

    rowLayout->addWidget(track);

    auto* statusLabel = new QLabel(QStringLiteral("Starting…"), row);
    statusLabel->setObjectName(QStringLiteral("dlStatus"));
    rowLayout->addWidget(statusLabel);

    // Insert before the stretch
    m_listLayout->insertWidget(m_listLayout->count() - 1, row);

    Row r;
    r.widget      = row;
    r.nameLabel   = nameLabel;
    r.statusLabel = statusLabel;
    r.progressBar = bar;
    m_rows.insert(id, r);
}

void DownloadPanel::addOrUpdateDownload(const DownloadItem& item)
{
    ensureRow(item.id, item.filename);
    auto& r = m_rows[item.id];

    if (item.canceled) {
        r.statusLabel->setText(QStringLiteral("Canceled"));
        if (r.progressBar)
            r.progressBar->setStyleSheet(QStringLiteral(
                "background: #aa3333; border-radius: 2px;"));
        return;
    }
    if (item.complete) {
        r.statusLabel->setText(QStringLiteral("Done"));
        if (r.progressBar && r.progressBar->parentWidget()) {
            r.progressBar->setFixedWidth(r.progressBar->parentWidget()->width());
        }
        r.progressBar->setStyleSheet(QStringLiteral(
            "background: #3a9a3a; border-radius: 2px;"));
        return;
    }

    const int pct = qBound(0, item.percent, 100);
    r.statusLabel->setText(QStringLiteral("%1%").arg(pct));

    // Resize the bar proportionally within the track
    if (r.progressBar && r.progressBar->parentWidget()) {
        const int trackW = r.progressBar->parentWidget()->width();
        r.progressBar->setFixedWidth(trackW * pct / 100);
    }
}

void DownloadPanel::showBelowButton(QWidget* anchorBtn)
{
    if (!anchorBtn) return;
    adjustSize();
    const QPoint g = anchorBtn->mapToGlobal(QPoint(0, anchorBtn->height() + 4));
    move(g);

    if (isVisible()) {
        hide();
    } else {
        show();
        raise();
    }
}
