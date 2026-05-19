#include "ui/AddressBar.h"

#include "ui/BrowserTheme.h"
#include "ui/Icons.h"
#include "ui/SuggestionPopup.h"
#include "ui/TabManager.h"

#include <QAction>
#include <QApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QSettings>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

// -- Helpers ------------------------------------------------------------------

static QString buildNavigateUrl(const QString& input)
{
    const QString t = input.trimmed();
    if (t.isEmpty()) return QStringLiteral("about:blank");

    if (t == QStringLiteral("orbit://blank"))
        return QStringLiteral("about:blank");
    if (t == QStringLiteral("orbit://newtab"))
        return TabManager::newTabUrl();
    if (t == QStringLiteral("orbit://settings"))
        return t;  // handled specially by tab manager
    if (t.startsWith(QStringLiteral("http://"))  ||
        t.startsWith(QStringLiteral("https://")) ||
        t.startsWith(QStringLiteral("file://"))  ||
        t.startsWith(QStringLiteral("about:")))
        return t;

    if (!t.contains(QLatin1Char(' ')) && t.contains(QLatin1Char('.')))
        return QStringLiteral("https://") + t;

    const QString encoded = QString::fromLatin1(QUrl::toPercentEncoding(t));
    QSettings cfg(QStringLiteral("MazeBrowser"), QStringLiteral("Maze"));
    const QString engine = cfg.value(QStringLiteral("search/engine"), QStringLiteral("google")).toString();
    if (engine == QLatin1String("bing"))
        return QStringLiteral("https://www.bing.com/search?q=") + encoded;
    if (engine == QLatin1String("duckduckgo"))
        return QStringLiteral("https://duckduckgo.com/?q=") + encoded;
    if (engine == QLatin1String("brave"))
        return QStringLiteral("https://search.brave.com/search?q=") + encoded;
    if (engine == QLatin1String("yahoo"))
        return QStringLiteral("https://search.yahoo.com/search?p=") + encoded;
    return QStringLiteral("https://www.google.com/search?q=") + encoded;
}

// -- Constructor --------------------------------------------------------------

AddressBar::AddressBar(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("topBar"));
    setFixedHeight(BrowserTheme::kTopBarHeight);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(4);

    // -- Sidebar pin button (far left) ----------------------------------------
    m_sidebarPin = new QPushButton(this);
    m_sidebarPin->setObjectName(QStringLiteral("sidebarPinBtn"));
    m_sidebarPin->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
    m_sidebarPin->setIcon(Icons::sidebarPin());
    m_sidebarPin->setIconSize(QSize(20, 20));
    m_sidebarPin->setToolTip(QStringLiteral("Pin sidebar (Ctrl+B)"));
    m_sidebarPin->setCursor(Qt::PointingHandCursor);
    m_sidebarPin->setFocusPolicy(Qt::NoFocus);
    m_sidebarPin->setProperty("pinned", false);
    layout->addWidget(m_sidebarPin);

    auto makeNavBtn = [this, layout](QIcon icon, const QString& tip) {
        auto* btn = new QPushButton(this);
        btn->setObjectName(QStringLiteral("navBtn"));
        btn->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
        btn->setIcon(icon);
        btn->setIconSize(QSize(20, 20));
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::NoFocus);
        layout->addWidget(btn);
        return btn;
    };

    m_back    = makeNavBtn(Icons::back(),    QStringLiteral("Back (Alt+Left)"));
    m_forward = makeNavBtn(Icons::forward(), QStringLiteral("Forward (Alt+Right)"));

    auto* sep = new QFrame(this);
    sep->setFrameShape(QFrame::VLine);
    sep->setFixedSize(1, 16);
    sep->setStyleSheet(QStringLiteral("background:#333333;"));
    layout->addWidget(sep);

    m_reload = makeNavBtn(Icons::reload(), QStringLiteral("Reload (F5)"));

    // -- Primary URL bar ------------------------------------------------------
    m_urlBar = new QLineEdit(this);
    m_urlBar->setObjectName(QStringLiteral("addressBar"));
    m_urlBar->setPlaceholderText(QStringLiteral("Search or enter address..."));
    m_urlBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_securityAction = m_urlBar->addAction(QIcon(), QLineEdit::LeadingPosition);
    m_securityAction->setVisible(false);

    m_clearAction = m_urlBar->addAction(Icons::clearUrl(), QLineEdit::TrailingPosition);
    m_clearAction->setVisible(false);
    m_clearAction->setToolTip(QStringLiteral("Clear"));
    connect(m_clearAction, &QAction::triggered, this, [this]() {
        m_urlBar->clear();
        m_urlBar->setFocus();
    });
    layout->addWidget(m_urlBar, 1);

    // -- Secondary URL bar (visible only in split view) -----------------------
    m_splitSep = new QFrame(this);
    m_splitSep->setFrameShape(QFrame::VLine);
    m_splitSep->setFixedSize(1, 16);
    m_splitSep->setStyleSheet(QStringLiteral("background:#333333;"));
    m_splitSep->setVisible(false);
    layout->addWidget(m_splitSep);

    m_urlBar2 = new QLineEdit(this);
    m_urlBar2->setObjectName(QStringLiteral("addressBar"));
    m_urlBar2->setPlaceholderText(QStringLiteral("Search or enter address..."));
    m_urlBar2->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_urlBar2->setVisible(false);

    m_securityAction2 = m_urlBar2->addAction(QIcon(), QLineEdit::LeadingPosition);
    m_securityAction2->setVisible(false);

    m_clearAction2 = m_urlBar2->addAction(Icons::clearUrl(), QLineEdit::TrailingPosition);
    m_clearAction2->setVisible(false);
    m_clearAction2->setToolTip(QStringLiteral("Clear"));
    connect(m_clearAction2, &QAction::triggered, this, [this]() {
        m_urlBar2->clear();
        m_urlBar2->setFocus();
    });
    layout->addWidget(m_urlBar2, 1);

    // -- Split-view toggle button ---------------------------------------------
    m_split = new QPushButton(this);
    m_split->setObjectName(QStringLiteral("splitBtn"));
    m_split->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
    m_split->setIcon(Icons::splitView());
    m_split->setIconSize(QSize(20, 20));
    m_split->setToolTip(QStringLiteral("Toggle split view (Ctrl+\\)"));
    m_split->setCursor(Qt::PointingHandCursor);
    m_split->setFocusPolicy(Qt::NoFocus);
    m_split->setProperty("active", false);
    layout->addWidget(m_split);

    // -- Orientation toggle (replaces zen button) -----------------------------
    m_orient = new QPushButton(this);
    m_orient->setObjectName(QStringLiteral("orientBtn"));
    m_orient->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
    m_orient->setIcon(Icons::splitOrient());
    m_orient->setIconSize(QSize(20, 20));
    m_orient->setToolTip(QStringLiteral("Switch to horizontal split"));
    m_orient->setCursor(Qt::PointingHandCursor);
    m_orient->setFocusPolicy(Qt::NoFocus);
    m_orient->setEnabled(false);
    layout->addWidget(m_orient);

    // -- Extensions button ----------------------------------------------------
    m_extBtn = new QPushButton(this);
    m_extBtn->setObjectName(QStringLiteral("navBtn"));
    m_extBtn->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
    m_extBtn->setIcon(Icons::extensions());
    m_extBtn->setIconSize(QSize(20, 20));
    m_extBtn->setToolTip(QStringLiteral("Extensions"));
    m_extBtn->setCursor(Qt::PointingHandCursor);
    m_extBtn->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_extBtn);

    // Extensions popup panel (Qt::Tool so it floats without a taskbar entry)
    m_extPanel = new QFrame(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    m_extPanel->setObjectName(QStringLiteral("extPanel"));
    m_extPanel->setFixedWidth(320);
    m_extPanel->setStyleSheet(QStringLiteral(
        "#extPanel { background:#1a1a1a; border:1px solid #333; border-radius:8px; }"
        "QLabel#extTitle { color:#e0e0e0; font-size:14px; font-weight:600; padding:4px 0; }"
        "QLabel#extEmpty { color:#666; font-size:12px; }"
    ));

    auto* panelLayout = new QVBoxLayout(m_extPanel);
    panelLayout->setContentsMargins(16, 14, 16, 16);
    panelLayout->setSpacing(12);

    auto* titleRow = new QHBoxLayout;
    auto* titleLabel = new QLabel(QStringLiteral("Extensions"), m_extPanel);
    titleLabel->setObjectName(QStringLiteral("extTitle"));
    titleRow->addWidget(titleLabel);
    titleRow->addStretch();
    panelLayout->addLayout(titleRow);

    auto* sep2 = new QFrame(m_extPanel);
    sep2->setFrameShape(QFrame::HLine);
    sep2->setStyleSheet(QStringLiteral("background:#2e2e2e; max-height:1px;"));
    panelLayout->addWidget(sep2);

    // Empty state
    auto* emptyLabel = new QLabel(
        QStringLiteral("No extensions installed.\nExtension support coming soon."), m_extPanel);
    emptyLabel->setObjectName(QStringLiteral("extEmpty"));
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setWordWrap(true);
    emptyLabel->setContentsMargins(0, 20, 0, 20);
    panelLayout->addWidget(emptyLabel);
    panelLayout->addStretch();

    m_extPanel->hide();

    connect(m_extBtn, &QPushButton::clicked, this, [this]() {
        if (m_extPanel->isVisible()) {
            m_extPanel->hide();
            return;
        }
        const QPoint btnBottomLeft = m_extBtn->mapToGlobal(QPoint(0, m_extBtn->height() + 4));
        const int panelX = btnBottomLeft.x() - m_extPanel->width() + m_extBtn->width();
        m_extPanel->move(panelX, btnBottomLeft.y());
        m_extPanel->show();
        m_extPanel->raise();
    });

    // -- Menu button (far right) ----------------------------------------------
    m_menuBtn = new QPushButton(this);
    m_menuBtn->setObjectName(QStringLiteral("menuBtn"));
    m_menuBtn->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
    m_menuBtn->setIcon(Icons::menu());
    m_menuBtn->setIconSize(QSize(20, 20));
    m_menuBtn->setToolTip(QStringLiteral("Menu / Settings"));
    m_menuBtn->setCursor(Qt::PointingHandCursor);
    m_menuBtn->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_menuBtn);

    // -- Connections ----------------------------------------------------------
    connect(m_sidebarPin, &QPushButton::clicked, this, &AddressBar::sidebarPinToggled);
    connect(m_menuBtn,    &QPushButton::clicked, this, &AddressBar::menuRequested);
    connect(m_back,    &QPushButton::clicked, this, &AddressBar::backRequested);
    connect(m_forward, &QPushButton::clicked, this, &AddressBar::forwardRequested);
    connect(m_reload,  &QPushButton::clicked, this, [this]() {
        emit(m_loading ? stopRequested() : reloadRequested());
    });
    connect(m_split,  &QPushButton::clicked, this, &AddressBar::splitViewToggled);
    connect(m_orient, &QPushButton::clicked, this, &AddressBar::orientToggled);

    // Primary URL bar enter
    connect(m_urlBar, &QLineEdit::returnPressed, this, [this]() {
        const QString url = buildNavigateUrl(m_urlBar->text());
        if (m_popup) m_popup->hide();
        m_urlBar->clearFocus();
        addToHistory(url);
        emit navigate(url);
    });

    connect(qApp, &QApplication::focusChanged, this,
            [this](QWidget* old, QWidget* now) {
        if (now == m_urlBar) {
            updateUrlDisplay(true);
            QTimer::singleShot(0, m_urlBar, &QLineEdit::selectAll);
        } else if (old == m_urlBar) {
            updateUrlDisplay(false);
            QTimer::singleShot(150, this, [this]() {
                if (!m_urlBar->hasFocus() && m_popup) m_popup->hide();
            });
        }
        if (now == m_urlBar2) {
            updateUrlDisplay2(true);
            QTimer::singleShot(0, m_urlBar2, &QLineEdit::selectAll);
        } else if (old == m_urlBar2) {
            updateUrlDisplay2(false);
            QTimer::singleShot(150, this, [this]() {
                if (!m_urlBar2->hasFocus() && m_popup2) m_popup2->hide();
            });
        }
    });

    connect(m_urlBar, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_clearAction->setVisible(!t.isEmpty());
        if (m_urlBar->hasFocus() && !t.isEmpty())
            m_popup->showFor(t, m_history, m_urlBar);
        else
            m_popup->hide();
    });

    // Secondary URL bar enter
    connect(m_urlBar2, &QLineEdit::returnPressed, this, [this]() {
        const QString url = buildNavigateUrl(m_urlBar2->text());
        if (m_popup2) m_popup2->hide();
        m_urlBar2->clearFocus();
        addToHistory(url);
        emit navigate2(url);
    });

    connect(m_urlBar2, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_clearAction2->setVisible(!t.isEmpty());
        if (m_urlBar2->hasFocus() && !t.isEmpty())
            m_popup2->showFor(t, m_history, m_urlBar2);
        else
            m_popup2->hide();
    });

    // Suggestion popups
    m_popup = new SuggestionPopup;
    connect(m_popup, &SuggestionPopup::selected, this, [this](const QString& text) {
        const QString url = buildNavigateUrl(text);
        m_urlBar->setText(text);
        m_popup->hide();
        m_urlBar->clearFocus();
        addToHistory(url);
        emit navigate(url);
    });

    m_popup2 = new SuggestionPopup;
    connect(m_popup2, &SuggestionPopup::selected, this, [this](const QString& text) {
        const QString url = buildNavigateUrl(text);
        m_urlBar2->setText(text);
        m_popup2->hide();
        m_urlBar2->clearFocus();
        addToHistory(url);
        emit navigate2(url);
    });

    m_urlBar->installEventFilter(this);
    m_urlBar2->installEventFilter(this);

    setCanGoBack(false);
    setCanGoForward(false);

    // Reposition suggestion popup when the browser window moves
    QTimer::singleShot(0, this, [this]() {
        if (QWidget* w = window()) w->installEventFilter(this);
    });
}

// -- Primary pane -------------------------------------------------------------

void AddressBar::setUrl(const QString& url)
{
    // Normalize internal URLs to orbit:// scheme for display
    if (url.isEmpty() || url == QStringLiteral("about:blank")) {
        m_fullUrl = QStringLiteral("orbit://blank");
    } else if (url.contains(QLatin1String("newtab.html")) || url.startsWith(QLatin1String("data:"))) {
        m_fullUrl = QStringLiteral("orbit://newtab");
    } else if (url == QStringLiteral("orbit://settings")) {
        m_fullUrl = url;
    } else {
        m_fullUrl = url;
        addToHistory(url);
    }
    if (!m_urlBar->hasFocus()) {
        updateSecurityIcon();
        updateUrlDisplay(false);
    }
}

void AddressBar::updateUrlDisplay(bool focused)
{
    if (focused) {
        m_urlBar->setText(m_fullUrl);
        m_securityAction->setVisible(false);
        m_clearAction->setVisible(!m_fullUrl.isEmpty());
    } else {
        const QUrl qurl(m_fullUrl);
        const QString host = qurl.host();
        m_urlBar->setText(host.isEmpty() ? m_fullUrl : host);
        m_securityAction->setVisible(!host.isEmpty());
        m_clearAction->setVisible(false);
    }
}

void AddressBar::updateSecurityIcon()
{
    if (m_fullUrl.startsWith(QStringLiteral("https://"))) {
        m_securityAction->setIcon(Icons::lock());
        m_securityAction->setToolTip(QStringLiteral("Connection is secure"));
    } else if (m_fullUrl.startsWith(QStringLiteral("http://"))) {
        m_securityAction->setIcon(Icons::lockOpen());
        m_securityAction->setToolTip(QStringLiteral("Connection is not secure"));
    } else {
        m_securityAction->setIcon(QIcon());
        m_securityAction->setToolTip(QString());
    }
}

void AddressBar::setLoading(bool loading)
{
    if (m_loading == loading) return;
    m_loading = loading;
    m_reload->setIcon(m_loading ? Icons::stop() : Icons::reload());
}

void AddressBar::setCanGoBack(bool can)    { m_back->setEnabled(can); }
void AddressBar::setCanGoForward(bool can) { m_forward->setEnabled(can); }

void AddressBar::focusUrlBar()
{
    updateUrlDisplay(true);
    m_urlBar->setFocus();
    m_urlBar->selectAll();
}

void AddressBar::dismissFocus()
{
    // Called when user clicks into the CEF (native) window; Qt doesn't get focus
    // events from native HWNDs, so BrowserWindow calls this via the hover timer.
    if (m_urlBar->hasFocus())  { updateUrlDisplay(false);  m_urlBar->clearFocus(); }
    if (m_urlBar2->hasFocus()) { updateUrlDisplay2(false); m_urlBar2->clearFocus(); }
    if (m_popup)  m_popup->hide();
    if (m_popup2) m_popup2->hide();
}

void AddressBar::addToHistory(const QString& url)
{
    if (url.isEmpty() || url.startsWith(QStringLiteral("about:"))) return;
    m_history.removeAll(url);
    m_history.prepend(url);
    if (m_history.size() > 200)
        m_history.removeLast();
}

// -- Secondary pane -----------------------------------------------------------

void AddressBar::setUrl2(const QString& url)
{
    m_fullUrl2 = url;
    if (!m_urlBar2->hasFocus()) {
        updateSecurityIcon2();
        updateUrlDisplay2(false);
    }
}

void AddressBar::updateUrlDisplay2(bool focused)
{
    if (focused) {
        m_urlBar2->setText(m_fullUrl2);
        m_securityAction2->setVisible(false);
        m_clearAction2->setVisible(!m_fullUrl2.isEmpty());
    } else {
        const QUrl qurl(m_fullUrl2);
        const QString host = qurl.host();
        m_urlBar2->setText(host.isEmpty() ? m_fullUrl2 : host);
        m_securityAction2->setVisible(!host.isEmpty());
        m_clearAction2->setVisible(false);
    }
}

void AddressBar::updateSecurityIcon2()
{
    if (m_fullUrl2.startsWith(QStringLiteral("https://"))) {
        m_securityAction2->setIcon(Icons::lock());
        m_securityAction2->setToolTip(QStringLiteral("Connection is secure"));
    } else if (m_fullUrl2.startsWith(QStringLiteral("http://"))) {
        m_securityAction2->setIcon(Icons::lockOpen());
        m_securityAction2->setToolTip(QStringLiteral("Connection is not secure"));
    } else {
        m_securityAction2->setIcon(QIcon());
        m_securityAction2->setToolTip(QString());
    }
}

void AddressBar::setLoading2(bool loading)
{
    m_loading2 = loading;
}

void AddressBar::setCanGoBack2(bool /*can*/)    {}
void AddressBar::setCanGoForward2(bool /*can*/) {}

// -- Sidebar pin button -------------------------------------------------------

void AddressBar::setSidebarPinned(bool pinned)
{
    m_sidebarPin->setProperty("pinned", pinned);
    m_sidebarPin->style()->unpolish(m_sidebarPin);
    m_sidebarPin->style()->polish(m_sidebarPin);
}

// -- Split state --------------------------------------------------------------

void AddressBar::setSplitActive(bool active)
{
    m_splitActive = active;

    m_split->setProperty("active", active);
    m_split->style()->unpolish(m_split);
    m_split->style()->polish(m_split);

    m_orient->setEnabled(active);

    m_urlBar2->setVisible(active);
    m_splitSep->setVisible(active);

    if (!active) {
        m_fullUrl2.clear();
        m_urlBar2->clear();
    }
}

void AddressBar::setSplitHorizontal(bool horiz)
{
    m_splitHoriz = horiz;
    // In horizontal split the secondary URL bar moves to a bottom bar in BrowserWindow;
    // hide it from the top bar. In vertical split show it inline.
    if (m_splitActive) {
        m_urlBar2->setVisible(!horiz);
        m_splitSep->setVisible(!horiz);
    }
    // Vertical split icon = split-screen.svg; horizontal = splitscreen_horizontal.svg
    m_orient->setIcon(horiz ? Icons::splitView() : Icons::splitOrient());
    m_orient->setToolTip(horiz
        ? QStringLiteral("Switch to vertical split")
        : QStringLiteral("Switch to horizontal split"));
}

// -- Event filter -------------------------------------------------------------

bool AddressBar::eventFilter(QObject* obj, QEvent* event)
{
    // Reposition suggestion popups when the parent window moves or resizes
    if (event->type() == QEvent::Move || event->type() == QEvent::Resize) {
        if (m_popup && m_popup->isVisible())
            m_popup->showFor(m_urlBar->text(), m_history, m_urlBar);
        if (m_popup2 && m_popup2->isVisible())
            m_popup2->showFor(m_urlBar2->text(), m_history, m_urlBar2);
    }

    auto handleKey = [&](QLineEdit* bar, SuggestionPopup* popup) -> bool {
        if (event->type() != QEvent::KeyPress) return false;
        auto* ke = static_cast<QKeyEvent*>(event);
        if (ke->key() == Qt::Key_Down) {
            if (popup) { const QString s = popup->moveSelection(+1);
            if (!s.isEmpty()) { bar->blockSignals(true); bar->setText(s); bar->blockSignals(false); } }
            return true;
        }
        if (ke->key() == Qt::Key_Up) {
            if (popup) { const QString s = popup->moveSelection(-1);
            if (!s.isEmpty()) { bar->blockSignals(true); bar->setText(s); bar->blockSignals(false); } }
            return true;
        }
        if (ke->key() == Qt::Key_Escape) {
            if (popup) popup->hide();
            // Restore the display URL so the bar shows host again after dismiss
            if (bar == m_urlBar)  updateUrlDisplay(false);
            if (bar == m_urlBar2) updateUrlDisplay2(false);
            bar->clearFocus();
            return true;
        }
        return false;
    };

    if (obj == m_urlBar)  return handleKey(m_urlBar,  m_popup);
    if (obj == m_urlBar2) return handleKey(m_urlBar2, m_popup2);
    return QWidget::eventFilter(obj, event);
}
