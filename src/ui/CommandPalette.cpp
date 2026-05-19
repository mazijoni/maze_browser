#include "ui/CommandPalette.h"
#include "ui/BrowserTheme.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QVBoxLayout>

// ── Item roles ───────────────────────────────────────────────────────────────
static constexpr int kTypeRole = Qt::UserRole + 0;  // "tab" | "ws" | "action"
static constexpr int kIdRole   = Qt::UserRole + 1;
static constexpr int kUrlRole  = Qt::UserRole + 2;

// ── Constructor ───────────────────────────────────────────────────────────────
CommandPalette::CommandPalette(QWidget* parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setObjectName(QStringLiteral("commandPalette"));
    setFixedWidth(560);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Inner frame with rounded corners + blur-like background
    auto* frame = new QWidget(this);
    frame->setObjectName(QStringLiteral("cmdFrame"));
    frame->setStyleSheet(QStringLiteral(
        "QWidget#cmdFrame {"
        "  background: #1e1e1e;"
        "  border: 1px solid #333;"
        "  border-radius: 12px;"
        "}"
    ));
    root->addWidget(frame);

    auto* lay = new QVBoxLayout(frame);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    // Search input
    m_search = new QLineEdit(frame);
    m_search->setObjectName(QStringLiteral("cmdSearch"));
    m_search->setPlaceholderText(QStringLiteral("Search tabs, rooms, or enter URL…"));
    m_search->setStyleSheet(QStringLiteral(
        "QLineEdit#cmdSearch {"
        "  background: transparent;"
        "  border: none;"
        "  border-bottom: 1px solid #2e2e2e;"
        "  border-radius: 0;"
        "  color: #e0e0e0;"
        "  font-size: 14px;"
        "  padding: 14px 16px;"
        "}"
        "QLineEdit#cmdSearch:focus { border-bottom: 1px solid #4a9eff; }"
    ));
    m_search->setFocusPolicy(Qt::StrongFocus);
    lay->addWidget(m_search);

    // Results list
    m_list = new QListWidget(frame);
    m_list->setObjectName(QStringLiteral("cmdList"));
    m_list->setMaximumHeight(360);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setStyleSheet(QStringLiteral(
        "QListWidget#cmdList {"
        "  background: transparent;"
        "  border: none;"
        "  outline: none;"
        "  padding: 4px 0;"
        "}"
        "QListWidget#cmdList::item {"
        "  padding: 8px 16px;"
        "  color: #c0c0c0;"
        "  font-size: 13px;"
        "  border-radius: 6px;"
        "  margin: 1px 6px;"
        "}"
        "QListWidget#cmdList::item:selected {"
        "  background: #2a2a2a;"
        "  color: #ffffff;"
        "}"
        "QListWidget#cmdList::item:hover {"
        "  background: #252525;"
        "  color: #e0e0e0;"
        "}"
    ));
    lay->addWidget(m_list);

    // Wire search → filter
    connect(m_search, &QLineEdit::textChanged, this, &CommandPalette::updateResults);

    // Wire list double-click
    connect(m_list, &QListWidget::itemActivated, this, [this](QListWidgetItem*) {
        activateCurrent();
    });

    // Initial results (all tabs + workspaces)
    updateResults(QStringLiteral(""));
}

// ── Public API ────────────────────────────────────────────────────────────────

void CommandPalette::setData(const QList<TabInfo>& tabs,
                              const QList<WorkspaceInfo>& workspaces,
                              int currentWorkspaceId)
{
    m_tabs             = tabs;
    m_workspaces       = workspaces;
    m_currentWorkspace = currentWorkspaceId;
    updateResults(m_search->text());
}

void CommandPalette::showCentered(QWidget* anchor)
{
    m_search->clear();
    updateResults(QStringLiteral(""));

    // Center horizontally, place at 20% from top
    const QRect ag = anchor->geometry();
    const QPoint tl = anchor->mapToGlobal(ag.topLeft());
    const int x = tl.x() + (ag.width()  - width())  / 2;
    const int y = tl.y() + (ag.height() * 20 / 100);
    move(x, y);

    show();
    raise();
    m_search->setFocus();

    if (m_list->count() > 0)
        m_list->setCurrentRow(0);
}

// ── Key handling ──────────────────────────────────────────────────────────────

void CommandPalette::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        hide();
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        activateCurrent();
        return;
    case Qt::Key_Down: {
        const int next = (m_list->currentRow() + 1) % m_list->count();
        m_list->setCurrentRow(next);
        return;
    }
    case Qt::Key_Up: {
        const int prev = (m_list->currentRow() - 1 + m_list->count()) % m_list->count();
        m_list->setCurrentRow(prev);
        return;
    }
    default:
        break;
    }
    QWidget::keyPressEvent(event);
}

void CommandPalette::focusOutEvent(QFocusEvent* event)
{
    QWidget::focusOutEvent(event);
    hide();
}

// ── Result building ───────────────────────────────────────────────────────────

static QListWidgetItem* makeItem(const QString& text, const QString& type, int id,
                                  const QString& url = {})
{
    auto* item = new QListWidgetItem(text);
    item->setData(kTypeRole, type);
    item->setData(kIdRole, id);
    item->setData(kUrlRole, url);
    return item;
}

void CommandPalette::updateResults(const QString& query)
{
    m_list->clear();

    const QString q = query.trimmed().toLower();

    // ── Rooms / workspaces ────────────────────────────────────────
    for (const auto& ws : m_workspaces) {
        if (q.isEmpty() || ws.name.toLower().contains(q)) {
            const QString label = QStringLiteral("  Room: %1").arg(ws.name);
            m_list->addItem(makeItem(label, QStringLiteral("ws"), ws.id));
        }
    }

    // ── Tabs ─────────────────────────────────────────────────────
    for (const auto& tab : m_tabs) {
        const bool matchTitle = tab.title.toLower().contains(q);
        const bool matchUrl   = tab.url.toLower().contains(q);
        if (q.isEmpty() || matchTitle || matchUrl) {
            const QString wsNote = tab.workspaceName.isEmpty()
                ? QString{}
                : QStringLiteral("  [%1]").arg(tab.workspaceName);
            const QString label = QStringLiteral("  %1%2").arg(tab.title, wsNote);
            m_list->addItem(makeItem(label, QStringLiteral("tab"), tab.id, tab.url));
        }
    }

    // ── Actions ───────────────────────────────────────────────────
    if (q.isEmpty() || QStringLiteral("new tab").contains(q)) {
        m_list->addItem(makeItem(QStringLiteral("  + New Tab"), QStringLiteral("action"), 0));
    }

    // If query looks like a URL or search term, offer to navigate
    if (!q.isEmpty()) {
        const QString label = q.contains(QLatin1Char('.')) && !q.contains(QLatin1Char(' '))
                                  ? QStringLiteral("  Go to: %1").arg(query)
                                  : QStringLiteral("  Search: %1").arg(query);
        auto* item = makeItem(label, QStringLiteral("url"), -1, query);
        m_list->addItem(item);
    }

    if (m_list->count() > 0)
        m_list->setCurrentRow(0);
}

// ── Activation ────────────────────────────────────────────────────────────────

void CommandPalette::activateCurrent()
{
    QListWidgetItem* item = m_list->currentItem();
    if (!item) {
        // No selection — treat input as URL/search
        const QString text = m_search->text().trimmed();
        if (!text.isEmpty()) {
            hide();
            emit urlRequested(text);
        }
        return;
    }

    hide();
    const QString type = item->data(kTypeRole).toString();
    if (type == QStringLiteral("tab")) {
        emit tabSelected(item->data(kIdRole).toInt());
    } else if (type == QStringLiteral("ws")) {
        emit workspaceSelected(item->data(kIdRole).toInt());
    } else if (type == QStringLiteral("url")) {
        emit urlRequested(item->data(kUrlRole).toString());
    } else if (type == QStringLiteral("action")) {
        emit newTabRequested();
    }
}
