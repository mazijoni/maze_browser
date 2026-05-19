#include "ui/SuggestionPopup.h"

#include "ui/MIcons.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QListWidget>
#include <QListWidgetItem>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QVBoxLayout>

static constexpr int kMaxHistory     = 4;
static constexpr int kMaxGoogle      = 5;
static constexpr int kItemHeight     = 38;

SuggestionPopup::SuggestionPopup()
    : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
    , m_net(new QNetworkAccessManager(this))
{
    // Never steal focus from the URL bar
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFocusPolicy(Qt::NoFocus);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_list = new QListWidget(this);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setMouseTracking(true);
    m_list->setStyleSheet(QStringLiteral(R"(
        QListWidget {
            background: #1c1c1c;
            border: 1px solid #333333;
            border-radius: 10px;
            color: #e0e0e0;
            font-size: 13px;
            outline: 0;
            padding: 4px;
        }
        QListWidget::item {
            border-radius: 6px;
            padding: 0 10px;
            height: 36px;
        }
        QListWidget::item:hover {
            background: #2a2a2a;
        }
        QListWidget::item:selected {
            background: #1e3050;
            color: #ffffff;
        }
    )"));
    layout->addWidget(m_list);

    connect(m_list, &QListWidget::itemPressed,
            this, &SuggestionPopup::onItemPressed);
}

void SuggestionPopup::showFor(const QString& query,
                               const QStringList& history,
                               QWidget* anchor)
{
    const QString q = query.trimmed();
    if (q.isEmpty()) {
        hide();
        return;
    }

    m_query = q;
    m_googleSuggestions.clear();

    // Filter history — substring match, case-insensitive
    m_filteredHistory.clear();
    const QString lower = q.toLower();
    for (const QString& url : history) {
        if (url.toLower().contains(lower)) {
            m_filteredHistory.append(url);
            if (m_filteredHistory.size() >= kMaxHistory) break;
        }
    }

    rebuild(m_query, m_filteredHistory, m_googleSuggestions);

    // Position the popup just below the anchor widget
    const QPoint globalPos = anchor->mapToGlobal(QPoint(0, anchor->height() + 4));
    move(globalPos);
    setFixedWidth(anchor->width());
    show();
    raise();

    fetchGoogleSuggestions(q);
}

QString SuggestionPopup::moveSelection(int direction)
{
    const int count = m_list->count();
    if (count == 0) return {};
    int row = m_list->currentRow() + direction;
    row = qBound(0, row, count - 1);
    m_list->setCurrentRow(row);
    auto* item = m_list->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString{};
}

void SuggestionPopup::onItemPressed(QListWidgetItem* item)
{
    if (!item) return;
    emit selected(item->data(Qt::UserRole).toString());
    hide();
}

void SuggestionPopup::fetchGoogleSuggestions(const QString& query)
{
    const int seq = ++m_reqSeq;
    const QUrl url = QString(
        QStringLiteral("https://suggestqueries.google.com/complete/search?client=chrome&q=%1"))
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(query)));

    auto* reply = m_net->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, seq, query]() {
        reply->deleteLater();
        if (seq != m_reqSeq) return;  // superseded by a newer request
        if (reply->error() != QNetworkReply::NoError) return;

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isArray() || doc.array().size() < 2) return;

        const QJsonArray suggestions = doc.array().at(1).toArray();
        m_googleSuggestions.clear();
        for (const auto& sv : suggestions) {
            if (m_googleSuggestions.size() >= kMaxGoogle) break;
            m_googleSuggestions.append(sv.toString());
        }

        if (query == m_query)  // only update if query hasn't changed
            rebuild(m_query, m_filteredHistory, m_googleSuggestions);
    });
}

void SuggestionPopup::rebuild(const QString& rawQuery,
                               const QStringList& history,
                               const QStringList& google)
{
    m_list->clear();

    // Pre-render icons
    const QPixmap searchIcon  = MIcons::pixmap(MIcons::kSearch,  16, QColor(0x70,0x70,0x70));
    const QPixmap historyIcon = MIcons::pixmap(MIcons::kHistory, 16, QColor(0x70,0x70,0x70));
    const QPixmap goIcon      = MIcons::pixmap(MIcons::kArrowForward, 16, QColor(0x70,0x70,0x70));

    auto addItem = [this](const QString& display, const QString& value,
                          const QPixmap& icon) {
        auto* item = new QListWidgetItem(m_list);
        item->setText(display);
        item->setData(Qt::UserRole, value);
        item->setIcon(QIcon(icon));
        item->setSizeHint(QSize(0, kItemHeight));
    };

    // Raw query always first
    const bool looksLikeUrl = !rawQuery.contains(QLatin1Char(' '))
                               && rawQuery.contains(QLatin1Char('.'));
    addItem(rawQuery, rawQuery, looksLikeUrl ? goIcon : searchIcon);

    // History matches
    for (const QString& url : history)
        addItem(url, url, historyIcon);

    // Google suggestions (skip ones that duplicate the raw query)
    for (const QString& s : google) {
        if (s.compare(rawQuery, Qt::CaseInsensitive) == 0) continue;
        addItem(s, s, searchIcon);
    }

    if (m_list->count() == 0) {
        hide();
        return;
    }

    const int h = m_list->count() * kItemHeight + 10;  // +10 for padding
    setFixedHeight(h);
    m_list->setFixedHeight(h);
}
