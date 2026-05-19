#include "ui/BrowserWindow.h"
#include "browser/cef/CefBrowserClient.h"
#include "browser/cef/CefBrowserWidget.h"
#include "browser/UpdateManager.h"
#include "ui/DownloadPanel.h"
#include "sessions/SessionData.h"
#include "sessions/SessionManager.h"
#include "ui/AddressBar.h"
#include "ui/BrowserTheme.h"
#include "ui/CommandPalette.h"
#include "ui/Icons.h"
#include "ui/MIcons.h"
#include "ui/SidebarTabBar.h"
#include "ui/TabManager.h"

#include <QCloseEvent>
#include <QColor>
#include <QCursor>
#include <QLabel>
#include <QMap>
#include <QMenu>
#include <QApplication>
#include <QSettings>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <string>

QList<BrowserWindow*> BrowserWindow::s_windows;

BrowserWindow::BrowserWindow(const QString& startUrl, QWidget* parent)
    : QMainWindow(parent)
{
    MIcons::loadFont();    // ensure fonts are loaded before any widget paints
    MSymbols::loadFont();
    setWindowTitle(QStringLiteral("Orbit"));
    resize(1440, 900);
    setMinimumSize(800, 600);
    setStyleSheet(BrowserTheme::appStyleSheet());

    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralWidget"));
    setCentralWidget(central);

    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ── Top address bar ───────────────────────────────────────────
    m_addressBar = new AddressBar(this);
    rootLayout->addWidget(m_addressBar);

    // ── Update notification bar (hidden until update is available) ─
    m_updateBar = new QWidget(central);
    m_updateBar->setObjectName(QStringLiteral("updateBar"));
    m_updateBar->setFixedHeight(34);
    m_updateBar->setVisible(false);
    m_updateBar->setStyleSheet(QStringLiteral(
        "QWidget#updateBar { background: #1a2a1a; border-bottom: 1px solid #2a4a2a; }"
        "QLabel { color: #7ecf7e; font-size: 12px; }"
        "QPushButton { background: #2d5a2d; color: #9edd9e; border: 1px solid #3a7a3a;"
        "  border-radius: 4px; padding: 3px 10px; font-size: 12px; }"
        "QPushButton:hover { background: #3a7a3a; color: #c0f0c0; }"
    ));
    {
        auto* ubLayout = new QHBoxLayout(m_updateBar);
        ubLayout->setContentsMargins(12, 0, 12, 0);
        ubLayout->setSpacing(8);
        m_updateLabel = new QLabel(QStringLiteral("A new version is available"), m_updateBar);
        ubLayout->addWidget(m_updateLabel);
        ubLayout->addStretch();
        m_updateBtn = new QPushButton(QStringLiteral("Retry"), m_updateBar);
        m_updateBtn->setFocusPolicy(Qt::NoFocus);
        m_updateBtn->setCursor(Qt::PointingHandCursor);
        m_updateBtn->hide();   // only shown on error
        ubLayout->addWidget(m_updateBtn);
        auto* dismissBtn = new QPushButton(QStringLiteral("Dismiss"), m_updateBar);
        dismissBtn->setFocusPolicy(Qt::NoFocus);
        dismissBtn->setCursor(Qt::PointingHandCursor);
        dismissBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: transparent; color: #7ecf7e; border: 1px solid #2a4a2a;"
            "  border-radius: 4px; padding: 3px 10px; font-size: 12px; }"
            "QPushButton:hover { color: #a0e0a0; border-color: #3a6a3a; }"
        ));
        connect(dismissBtn, &QPushButton::clicked, m_updateBar, &QWidget::hide);
        ubLayout->addWidget(dismissBtn);
    }
    rootLayout->addWidget(m_updateBar);

    // ── Content row: browser occupies full width; sidebar floats as overlay ──
    m_contentArea = new QWidget(central);
    m_contentArea->setObjectName(QStringLiteral("contentArea"));
    m_contentArea->installEventFilter(this);  // for overlay repositioning
    rootLayout->addWidget(m_contentArea, 1);

    // ── Bottom navigation bar (secondary pane URL bar in horizontal split) ───
    m_bottomBar = new QWidget(central);
    m_bottomBar->setObjectName(QStringLiteral("topBar"));   // reuse topBar stylesheet
    m_bottomBar->setFixedHeight(BrowserTheme::kTopBarHeight);
    m_bottomBar->setVisible(false);

    auto* bottomLayout = new QHBoxLayout(m_bottomBar);
    bottomLayout->setContentsMargins(8, 6, 8, 6);
    bottomLayout->setSpacing(4);

    auto makeBottomBtn = [this](QWidget* parent, QHBoxLayout* lay,
                                QIcon icon, const QString& tip) {
        auto* btn = new QPushButton(parent);
        btn->setObjectName(QStringLiteral("navBtn"));
        btn->setFixedSize(BrowserTheme::kNavBtnSize, BrowserTheme::kNavBtnSize);
        btn->setIcon(icon);
        btn->setIconSize(QSize(20, 20));
        btn->setToolTip(tip);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::NoFocus);
        lay->addWidget(btn);
        return btn;
    };

    m_bottomBack    = makeBottomBtn(m_bottomBar, bottomLayout, Icons::back(),    QStringLiteral("Back"));
    m_bottomForward = makeBottomBtn(m_bottomBar, bottomLayout, Icons::forward(), QStringLiteral("Forward"));

    auto* bottomSep = new QFrame(m_bottomBar);
    bottomSep->setFrameShape(QFrame::VLine);
    bottomSep->setFixedSize(1, 16);
    bottomSep->setStyleSheet(QStringLiteral("background:#333333;"));
    bottomLayout->addWidget(bottomSep);

    m_bottomReload  = makeBottomBtn(m_bottomBar, bottomLayout, Icons::reload(),  QStringLiteral("Reload"));

    m_bottomUrlBar = new QLineEdit(m_bottomBar);
    m_bottomUrlBar->setObjectName(QStringLiteral("addressBar"));
    m_bottomUrlBar->setPlaceholderText(QStringLiteral("Search or enter address..."));
    bottomLayout->addWidget(m_bottomUrlBar, 1);

    rootLayout->addWidget(m_bottomBar);

    // Bottom bar navigation — lambdas check m_splitBrowser at call time
    auto buildBottomUrl = [](const QString& raw) -> QString {
        const QString t = raw.trimmed();
        if (t.isEmpty()) return QStringLiteral("about:blank");
        if (t.startsWith(QLatin1String("http://"))  ||
            t.startsWith(QLatin1String("https://")) ||
            t.startsWith(QLatin1String("about:")))   return t;
        if (!t.contains(QLatin1Char(' ')) && t.contains(QLatin1Char('.')))
            return QStringLiteral("https://") + t;
        return QStringLiteral("https://www.google.com/search?q=") +
               QString::fromLatin1(QUrl::toPercentEncoding(t));
    };
    connect(m_bottomUrlBar, &QLineEdit::returnPressed, this, [this, buildBottomUrl]() {
        if (m_splitBrowser) m_splitBrowser->navigate(buildBottomUrl(m_bottomUrlBar->text()));
        m_bottomUrlBar->clearFocus();
    });
    connect(m_bottomBack,    &QPushButton::clicked, this, [this]() {
        if (m_splitBrowser) m_splitBrowser->goBack();
    });
    connect(m_bottomForward, &QPushButton::clicked, this, [this]() {
        if (m_splitBrowser) m_splitBrowser->goForward();
    });
    connect(m_bottomReload,  &QPushButton::clicked, this, [this]() {
        if (m_splitBrowser) m_splitBrowser->reload();
    });

    m_contentRow = new QHBoxLayout(m_contentArea);
    m_contentRow->setContentsMargins(0, 0, 0, 0);
    m_contentRow->setSpacing(0);

    // Invisible placeholder that permanently reserves the collapsed sidebar width (52 px).
    // The actual sidebar widget floats on top at (0,0) as a native-HWND overlay.
    // – Collapsed: placeholder=52 px, sidebar=52 px  → no overlap with content.
    // – Expanded (hover, unpinned): placeholder stays 52 px, sidebar grows to 220 px
    //   and slides over the content (true overlay).
    // – Pinned: placeholder expands to 220 px → content is pushed right, no overlap.
    m_sidebarPlaceholder = new QWidget(m_contentArea);
    m_sidebarPlaceholder->setFixedWidth(BrowserTheme::kSidebarCollapsedWidth);
    m_sidebarPlaceholder->setAttribute(Qt::WA_NoSystemBackground);
    m_sidebarPlaceholder->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_contentRow->addWidget(m_sidebarPlaceholder);

    m_contentSplitter = new QSplitter(Qt::Horizontal);
    m_contentSplitter->setChildrenCollapsible(false);
    m_contentSplitter->setHandleWidth(1);
    m_contentRow->addWidget(m_contentSplitter, 1);

    m_stack = new QStackedWidget(m_contentSplitter);
    m_contentSplitter->addWidget(m_stack);

    // ── Sidebar: floating overlay over the browser area ───────────
    // When NOT pinned it slides over the web content (no layout space taken).
    // When pinned the content row gets a left margin equal to sidebar width.
    m_sidebar = new SidebarTabBar(m_contentArea);
    // WA_NativeWindow gives the sidebar its own HWND so it can be
    // Z-ordered above the CEF native HWND child.
    m_sidebar->setAttribute(Qt::WA_NativeWindow);

    // Zen-mode exit button — top-right corner, always raised
    m_zenExitBtn = new QPushButton(QStringLiteral("Exit Zen"), m_contentArea);
    m_zenExitBtn->setObjectName(QStringLiteral("zenExitBtn"));
    m_zenExitBtn->setCursor(Qt::PointingHandCursor);
    m_zenExitBtn->setFocusPolicy(Qt::NoFocus);
    m_zenExitBtn->setVisible(false);
    m_zenExitBtn->setStyleSheet(QStringLiteral(
        "QPushButton#zenExitBtn {"
        "  background: rgba(30,30,30,0.85);"
        "  color: #c0c0c0;"
        "  border: 1px solid #404040;"
        "  border-radius: 6px;"
        "  padding: 6px 14px;"
        "  font-size: 12px;"
        "}"
        "QPushButton#zenExitBtn:hover { background: rgba(60,60,60,0.95); color:#fff; }"
    ));
    connect(m_zenExitBtn, &QPushButton::clicked, this, &BrowserWindow::toggleZenMode);
    m_zenExitBtn->raise();

    // ── Download panel ────────────────────────────────────────────
    m_downloadPanel = new DownloadPanel(this);
    m_downloadPanel->hide();

    // ── Tab manager ───────────────────────────────────────────────
    m_tabManager = new TabManager(m_stack, m_sidebar, m_addressBar, this);

    connect(m_tabManager, &TabManager::settingChanged, this,
            [this](const QString& key, const QVariant& value) {
        if (key == QStringLiteral("sidebar/alwaysPinned")) {
            const bool want = value.toBool();
            if (want != m_sidebar->isPinned()) {
                m_sidebar->toggleCollapsed();
                // pinnedChanged signal from sidebar will call updateSidebarLayout + setSidebarPinned
            }
        }
    });

    // ── Address bar signals ───────────────────────────────────────
    // Helper: returns the primary browser (split pane has its own URL bar)
    auto activeBrowser = [this]() -> CefBrowserWidget* {
        return m_tabManager->currentBrowser();
    };

    connect(m_addressBar, &AddressBar::navigate, this, [this, activeBrowser](const QString& url) {
        if (auto* b = activeBrowser()) b->navigate(url);
    });
    connect(m_addressBar, &AddressBar::backRequested,    this, [this, activeBrowser]() {
        if (auto* b = activeBrowser()) b->goBack();
    });
    connect(m_addressBar, &AddressBar::forwardRequested, this, [this, activeBrowser]() {
        if (auto* b = activeBrowser()) b->goForward();
    });
    connect(m_addressBar, &AddressBar::reloadRequested,  this, [this, activeBrowser]() {
        if (auto* b = activeBrowser()) b->reload();
    });
    connect(m_addressBar, &AddressBar::stopRequested,    this, [this, activeBrowser]() {
        if (auto* b = activeBrowser()) b->stopLoad();
    });
    connect(m_addressBar, &AddressBar::homeRequested,    this, [this, activeBrowser]() {
        QSettings cfg(QStringLiteral("MazeBrowser"), QStringLiteral("Maze"));
        QString hp = cfg.value(QStringLiteral("navigation/homepage")).toString().trimmed();
        if (hp.isEmpty()) hp = QStringLiteral("https://www.google.com");
        if (auto* b = activeBrowser()) b->navigate(hp);
    });
    connect(m_addressBar, &AddressBar::splitViewToggled,  this, &BrowserWindow::toggleSplitView);
    connect(m_addressBar, &AddressBar::orientToggled,     this, &BrowserWindow::toggleSplitOrientation);
    connect(m_addressBar, &AddressBar::sidebarPinToggled, m_sidebar, &SidebarTabBar::toggleCollapsed);
    connect(m_addressBar, &AddressBar::menuRequested,     this, &BrowserWindow::showSettings);

    // ── Sidebar signals ───────────────────────────────────────────
    connect(m_sidebar, &SidebarTabBar::newTabRequested,    m_tabManager, [this]() {
        m_tabManager->openNewTab();
    });
    connect(m_sidebar, &SidebarTabBar::tabSelected,        m_tabManager, &TabManager::switchToTab);
    connect(m_sidebar, &SidebarTabBar::tabCloseRequested,  m_tabManager, &TabManager::closeTab);
    connect(m_sidebar, &SidebarTabBar::tabPinRequested,    m_tabManager, &TabManager::pinTab);
    connect(m_sidebar, &SidebarTabBar::tabUnpinRequested,  m_tabManager, &TabManager::unpinTab);
    connect(m_sidebar, &SidebarTabBar::workspaceSwitched,  m_tabManager, &TabManager::switchWorkspace);
    connect(m_sidebar, &SidebarTabBar::pinnedChanged,      this, &BrowserWindow::updateSidebarLayout);
    connect(m_sidebar, &SidebarTabBar::pinnedChanged,      m_addressBar, &AddressBar::setSidebarPinned);
    connect(m_sidebar, &SidebarTabBar::collapsedChanged,   this, [this](bool /*collapsed*/) {
        // Sidebar resizes itself; nothing extra needed here
    });
    // Workspace management
    connect(m_sidebar, &SidebarTabBar::workspaceRenamed, this, [this](int /*wsId*/, const QString& /*name*/) {
        saveSession();
    });
    connect(m_sidebar, &SidebarTabBar::workspaceIconChanged, this, [this](int /*wsId*/, const QString& /*icon*/) {
        saveSession();
    });
    connect(m_sidebar, &SidebarTabBar::workspaceDeleteRequested, this, &BrowserWindow::deleteWorkspace);
    connect(m_sidebar, &SidebarTabBar::tabTearOffRequested, this, &BrowserWindow::tearOffTab);

    // ── Downloads ─────────────────────────────────────────────────
    if (auto* dlBtn = m_sidebar->downloadsButton()) {
        dlBtn->setEnabled(true);
        connect(dlBtn, &QPushButton::clicked, this, [this, dlBtn]() {
            m_downloadPanel->showBelowButton(dlBtn);
        });
    }
    connect(m_tabManager, &TabManager::downloadUpdated, this, [this](const DownloadItem& item) {
        m_downloadPanel->addOrUpdateDownload(item);
        // Auto-show panel when a new download starts
        if (item.percent == 0 && !item.complete && !item.canceled) {
            if (auto* dlBtn = m_sidebar->downloadsButton()) {
                if (!m_downloadPanel->isVisible())
                    m_downloadPanel->showBelowButton(dlBtn);
            }
        }
    });

    // ── Command palette (Ctrl+K) ──────────────────────────────────
    m_commandPalette = new CommandPalette(this);
    connect(m_commandPalette, &CommandPalette::tabSelected, m_tabManager, &TabManager::switchToTab);
    connect(m_commandPalette, &CommandPalette::workspaceSelected, m_tabManager, &TabManager::switchWorkspace);
    connect(m_commandPalette, &CommandPalette::newTabRequested, this, [this]() {
        m_tabManager->openNewTab();
    });
    connect(m_commandPalette, &CommandPalette::urlRequested, this, [this](const QString& url) {
        m_tabManager->openNewTab(url);
    });

    // Track window — must happen before session restore check
    const bool isFirstWindow = s_windows.isEmpty();
    s_windows.append(this);

    // ── Open first tab or restore session ────────────────────────
    // Only the first window ever performs session restore.
    // Additional windows (Ctrl+N, tear-off) start fresh with startUrl.
    if (isFirstWindow && startUrl.isEmpty()) {
        SessionManager session;
        const auto saved = session.loadSession();
        if (saved.has_value() && saved->isValid()) {
            const auto& s = *saved;

            if (!s.workspaces.isEmpty()) {
                for (const auto& wd : s.workspaces)
                    m_sidebar->addWorkspace({wd.id, wd.icon, wd.name});
            } else {
                m_sidebar->addWorkspace({0, {}, QStringLiteral("General")});
                m_sidebar->addWorkspace({1, {}, QStringLiteral("Work")});
                m_sidebar->addWorkspace({2, {}, QStringLiteral("Personal")});
            }

            // Restore folders first so tabs can be placed into them
            QMap<int, int> folderIdMap;  // saved folder id → sidebar folder id
            for (const auto& fd : s.folders) {
                const int newId = m_sidebar->addFolder(
                    fd.name, QColor(fd.color.isEmpty() ? QStringLiteral("#4a9eff") : fd.color));
                folderIdMap.insert(fd.id, newId);
            }

            int activeTabId = -1;
            int tabIndex = 0;
            for (const auto& td : s.tabs) {
                m_tabManager->openNewTab(td.url, td.workspaceId);
                const int newTabId = m_tabManager->currentTabId();
                if (td.pinned) m_tabManager->pinTab(newTabId);
                if (td.folderId >= 0 && folderIdMap.contains(td.folderId))
                    m_sidebar->addTabToFolder(newTabId, folderIdMap.value(td.folderId));
                if (tabIndex == s.activeTabIndex) activeTabId = newTabId;
                ++tabIndex;
            }
            if (activeTabId >= 0) m_tabManager->switchToTab(activeTabId);
            m_tabManager->switchWorkspaceDirect(s.activeWorkspaceId);

            if (!s.windowGeometry.isEmpty())
                restoreGeometry(QByteArray::fromBase64(s.windowGeometry.toLatin1()));
        } else {
            m_sidebar->addWorkspace({0, {}, QStringLiteral("General")});
            m_sidebar->addWorkspace({1, {}, QStringLiteral("Work")});
            m_sidebar->addWorkspace({2, {}, QStringLiteral("Personal")});
            m_tabManager->openNewTab();
        }
    } else {
        // New window (Ctrl+N or tab tear-off): fresh workspaces + start URL
        m_sidebar->addWorkspace({0, {}, QStringLiteral("General")});
        m_sidebar->addWorkspace({1, {}, QStringLiteral("Work")});
        m_sidebar->addWorkspace({2, {}, QStringLiteral("Personal")});
        m_tabManager->openNewTab(startUrl);
    }

    // ── Apply startup settings ────────────────────────────────────
    {
        QSettings cfg(QStringLiteral("MazeBrowser"), QStringLiteral("Maze"));
        if (cfg.value(QStringLiteral("sidebar/alwaysPinned"), false).toBool()) {
            // Sidebar starts collapsed; toggle once to pin it
            QTimer::singleShot(10, this, [this]() { m_sidebar->toggleCollapsed(); });
        }
    }

    // ── Initial overlay geometry ───────────────────────────────────
    // Run after the event loop starts so geometry is valid
    QTimer::singleShot(0, this, &BrowserWindow::repositionOverlay);

    setupShortcuts();

    // ── Sidebar hover poll ────────────────────────────────────────
    // CEF's native HWND swallows Qt mouse events, so we poll cursor
    // position ourselves to drive sidebar expand/collapse.
    m_sidebarHoverTimer = new QTimer(this);
    m_sidebarHoverTimer->setInterval(40);   // ~25 checks/s
    connect(m_sidebarHoverTimer, &QTimer::timeout, this, &BrowserWindow::pollSidebarHover);
    m_sidebarHoverTimer->start();
}

BrowserWindow::~BrowserWindow() = default;

// ── Sidebar hover poll ────────────────────────────────────────────────────────
void BrowserWindow::pollSidebarHover()
{
    if (m_sidebar->isPinned() || m_zenMode) return;

    const QPoint cursor  = QCursor::pos();
    const QPoint local   = m_contentArea->mapFromGlobal(cursor);
    const QRect  content = m_contentArea->rect();

    // The sidebar always floats at (0, 0).  Use the LOGICAL target width so the
    // poll doesn't collapse the sidebar while it is still mid-animation.
    const int checkW = m_sidebar->isCollapsed()
        ? BrowserTheme::kSidebarCollapsedWidth   // hover the 52-px strip → expand
        : BrowserTheme::kSidebarWidth;           // inside 220 px → stay open

    const bool inSidebar = (local.x() >= 0 && local.x() < checkW
                             && local.y() >= 0 && local.y() < content.height());

    if (inSidebar && m_sidebar->isCollapsed())
        m_sidebar->expand();
    else if (!inSidebar && !m_sidebar->isCollapsed())
        m_sidebar->collapse();

    // Dismiss URL bar focus when the user mouses into the browser/CEF area.
    // CEF is a native HWND and doesn't send Qt focus events, so we detect it here.
    const bool inBrowserArea = !inSidebar
        && local.x() >= 0 && local.x() < content.width()
        && local.y() >= 0 && local.y() < content.height();
    if (inBrowserArea && (QApplication::mouseButtons() != Qt::NoButton))
        m_addressBar->dismissFocus();
}

void BrowserWindow::closeEvent(QCloseEvent* event)
{
    // Only the first window saves session (preserves original window's tabs on close)
    if (s_windows.isEmpty() || s_windows.first() == this)
        saveSession();
    s_windows.removeOne(this);
    QMainWindow::closeEvent(event);
}

void BrowserWindow::saveSession()
{
    const auto tabs = m_tabManager->allTabInfo();
    if (tabs.isEmpty()) return;

    SessionData s;
    s.activeWorkspaceId = m_tabManager->currentWorkspace();
    s.windowGeometry = QString::fromLatin1(saveGeometry().toBase64());

    // Save folder definitions
    const auto folders = m_sidebar->allFolderInfo();
    for (const auto& f : folders)
        s.folders.append({f.id, f.name, f.color, f.workspaceId});

    int activeIndex = 0;
    for (const auto& t : tabs) {
        const bool isBlank = (t.url == QStringLiteral("about:blank") && !t.pinned);
        if (!isBlank) {
            TabData td;
            td.url         = t.url;
            td.title       = t.title;
            td.workspaceId = t.workspaceId;
            td.pinned      = t.pinned;
            td.folderId    = (t.tabId >= 0) ? m_sidebar->tabFolderId(t.tabId) : -1;
            s.tabs.append(td);
            if (t.active) activeIndex = static_cast<int>(s.tabs.size()) - 1;
        }
    }
    s.activeTabIndex = activeIndex;

    // Save workspace list
    for (const auto& ws : m_sidebar->allWorkspaces())
        s.workspaces.append({ws.id, ws.name, ws.emoji});

    SessionManager sm;
    sm.saveSession(s);
}

void BrowserWindow::showCommandPalette()
{
    // Populate the palette with current tabs + workspaces
    QList<CommandPalette::TabInfo> tabInfos;
    const auto allTabs = m_tabManager->allTabInfo();
    for (const auto& t : allTabs) {
        tabInfos.append({-1, t.title, t.url, t.workspaceId, {}});
    }

    // Map tab IDs — allTabInfo() returns in QMap order (by key = tabId)
    const auto tabIds = m_tabManager->tabIds();
    for (int i = 0; i < tabInfos.size() && i < tabIds.size(); ++i) {
        tabInfos[i].id = tabIds.at(i);
    }

    QList<CommandPalette::WorkspaceInfo> wsInfos;
    // SidebarTabBar owns workspace names; for now use Room 0..N labels
    const auto wsIds = m_sidebar->workspaceIds();
    for (int id : wsIds) {
        wsInfos.append({id, m_sidebar->workspaceName(id)});
    }

    m_commandPalette->setData(tabInfos, wsInfos, m_tabManager->currentWorkspace());
    m_commandPalette->showCentered(this);
}

// ── Overlay geometry management ───────────────────────────────────────────────

bool BrowserWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_contentArea && event->type() == QEvent::Resize)
        repositionOverlay();
    return QMainWindow::eventFilter(obj, event);
}

void BrowserWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    repositionOverlay();
}

void BrowserWindow::repositionOverlay()
{
    if (!m_contentArea) return;
    const QRect r = m_contentArea->rect();

    // Position the floating sidebar at the left edge of the content area
    if (m_sidebar) {
        m_sidebar->move(0, 0);
        m_sidebar->setFixedHeight(r.height());
        m_sidebar->raise();
    }

    // Zen exit button floats top-right over the content area
    if (m_zenExitBtn) {
        m_zenExitBtn->adjustSize();
        m_zenExitBtn->move(r.width() - m_zenExitBtn->width() - 12, 12);
        m_zenExitBtn->raise();
    }
}

void BrowserWindow::updateSidebarLayout(bool pinned)
{
    // Grow/shrink the placeholder to push the content right when pinned,
    // or leave it at the collapsed strip width when in overlay mode.
    const int placeholderW = pinned ? BrowserTheme::kSidebarWidth
                                    : BrowserTheme::kSidebarCollapsedWidth;
    m_sidebarPlaceholder->setFixedWidth(placeholderW);
}

void BrowserWindow::deleteWorkspace(int wsId)
{
    const QList<int> ids = m_sidebar->workspaceIds();
    if (ids.size() <= 1) return;  // cannot delete the last workspace

    // Find a workspace to migrate tabs to (first that is not wsId)
    int targetWsId = -1;
    for (int id : ids) {
        if (id != wsId) { targetWsId = id; break; }
    }
    if (targetWsId < 0) return;

    // Reassign all tabs in the deleted workspace to the target workspace
    const auto allTabs = m_tabManager->allTabInfo();
    const auto tabIds  = m_tabManager->tabIds();
    for (int i = 0; i < tabIds.size(); ++i) {
        if (i < allTabs.size() && allTabs[i].workspaceId == wsId) {
            m_tabManager->moveTabToWorkspace(tabIds[i], targetWsId);
        }
    }

    // If the deleted workspace is the current one, switch first
    if (m_tabManager->currentWorkspace() == wsId) {
        m_tabManager->switchWorkspaceDirect(targetWsId);
    }

    m_sidebar->removeWorkspace(wsId);
    saveSession();
}

// ── Keyboard shortcuts ────────────────────────────────────────────────────────

void BrowserWindow::setupShortcuts()
{
    // Use ApplicationShortcut so these fire even when CEF has native focus
    auto add = [this](const QKeySequence& key, auto&& fn) {
        auto* sc = new QShortcut(key, this, nullptr, nullptr, Qt::ApplicationShortcut);
        connect(sc, &QShortcut::activated, this, fn);
    };

    add(QKeySequence(Qt::CTRL | Qt::Key_T),
        [this]() { m_tabManager->openNewTab(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_N),
        [this]() { openNewWindow(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_K),
        [this]() { showCommandPalette(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_W),
        [this]() { m_tabManager->closeTab(m_tabManager->currentTabId()); });
    add(QKeySequence(Qt::CTRL | Qt::Key_L),
        [this]() { m_addressBar->focusUrlBar(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_Tab),
        [this]() { switchToNextTab(+1); });
    add(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab),
        [this]() { switchToNextTab(-1); });
    add(QKeySequence(Qt::CTRL | Qt::Key_Backslash),
        [this]() { toggleSplitView(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_B),
        [this]() { m_sidebar->toggleCollapsed(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_R),
        [this]() { if (auto* b = m_tabManager->currentBrowser()) b->reload(); });
    add(QKeySequence(Qt::Key_F5),
        [this]() { if (auto* b = m_tabManager->currentBrowser()) b->reload(); });
    add(QKeySequence(Qt::Key_F11),
        [this]() { toggleZenMode(); });
    add(QKeySequence(Qt::Key_Escape),
        [this]() {
            if (m_zenMode) toggleZenMode();
            else if (isFullScreen()) showNormal();
        });

    const Qt::Key numKeys[] = {
        Qt::Key_1, Qt::Key_2, Qt::Key_3, Qt::Key_4, Qt::Key_5,
        Qt::Key_6, Qt::Key_7, Qt::Key_8, Qt::Key_9
    };
    for (int i = 0; i < 9; ++i) {
        const int idx = i;
        add(QKeySequence(Qt::CTRL | numKeys[i]),
            [this, idx]() { switchToTabN(idx); });
    }
}

// ── Split view ────────────────────────────────────────────────────────────────

void BrowserWindow::toggleSplitView()
{
    m_splitActive = !m_splitActive;
    m_addressBar->setSplitActive(m_splitActive);

    if (m_splitActive) {
        m_splitBrowser = new CefBrowserWidget(QStringLiteral("about:blank"), m_contentSplitter);
        m_contentSplitter->addWidget(m_splitBrowser);

        // Give the splitter a valid size before CEF tries to embed
        const int total = m_contentSplitter->width() > 10
                              ? m_contentSplitter->width()
                              : m_contentArea->width();
        m_contentSplitter->setSizes({total / 2, total / 2});

        // Secondary bar reflects split browser navigation
        connect(m_splitBrowser, &CefBrowserWidget::urlChanged, this, [this](const QString& u) {
            m_addressBar->setUrl2(u);
            // Also update bottom bar (shown in horizontal split)
            if (!m_bottomUrlBar->hasFocus()) {
                const QUrl qurl(u);
                const QString host = qurl.host();
                m_bottomUrlBar->setText(host.isEmpty() ? u : host);
            }
        });
        connect(m_splitBrowser, &CefBrowserWidget::loadStarted, this, [this]() {
            m_addressBar->setLoading2(true);
            m_bottomReload->setIcon(Icons::stop());
        });
        connect(m_splitBrowser, &CefBrowserWidget::loadFinished, this, [this](int) {
            m_addressBar->setLoading2(false);
            m_bottomReload->setIcon(Icons::reload());
        });
        // Route secondary bar navigation to split browser
        connect(m_addressBar, &AddressBar::navigate2,        m_splitBrowser, &CefBrowserWidget::navigate);
        connect(m_addressBar, &AddressBar::back2Requested,   m_splitBrowser, &CefBrowserWidget::goBack);
        connect(m_addressBar, &AddressBar::forward2Requested,m_splitBrowser, &CefBrowserWidget::goForward);
        connect(m_addressBar, &AddressBar::reload2Requested, m_splitBrowser, &CefBrowserWidget::reload);
        connect(m_addressBar, &AddressBar::stop2Requested,   m_splitBrowser, &CefBrowserWidget::stopLoad);

    } else {
        if (m_splitBrowser) {
            m_splitBrowser->deleteLater();
            m_splitBrowser = nullptr;
        }
        // Hide bottom bar and restore orientation state
        m_bottomBar->setVisible(false);
        if (m_splitHorizontal) {
            m_splitHorizontal = false;
            m_addressBar->setSplitHorizontal(false);
        }
        // Restore main pane URL
        m_addressBar->setUrl(m_tabManager->currentTabUrl());
    }
}

// -- Split orientation --------------------------------------------------------

void BrowserWindow::toggleSplitOrientation()
{
    if (!m_splitActive) return;
    m_splitHorizontal = !m_splitHorizontal;
    m_contentSplitter->setOrientation(
        m_splitHorizontal ? Qt::Vertical : Qt::Horizontal);
    m_addressBar->setSplitHorizontal(m_splitHorizontal);
    m_bottomBar->setVisible(m_splitHorizontal);
    // Defer size calculation until the layout has updated
    QTimer::singleShot(0, this, [this]() {
        if (!m_splitActive) return;
        const int total = m_splitHorizontal
            ? m_contentSplitter->height()
            : m_contentSplitter->width();
        if (total > 10)
            m_contentSplitter->setSizes({total / 2, total / 2});
    });
}

// ── Zen mode ──────────────────────────────────────────────────────────────────

void BrowserWindow::toggleZenMode()
{
    m_zenMode = !m_zenMode;
    m_addressBar->setVisible(!m_zenMode);
    m_sidebar->setVisible(!m_zenMode);
    if (m_zenExitBtn) {
        m_zenExitBtn->setVisible(m_zenMode);
        if (m_zenMode) {
            repositionOverlay();
            m_zenExitBtn->raise();
        }
    }
    // Also exit OS fullscreen if the window ended up in it (e.g. via CEF F11)
    if (!m_zenMode && isFullScreen())
        showNormal();
}

// ── Tab cycling ───────────────────────────────────────────────────────────────

void BrowserWindow::switchToNextTab(int direction)
{
    const QList<int> ids = m_tabManager->tabIds();
    if (ids.size() <= 1) return;

    const int curId  = m_tabManager->currentTabId();
    const int curPos = ids.indexOf(curId);
    if (curPos < 0) return;

    const int nextPos = (curPos + direction + ids.size()) % ids.size();
    m_tabManager->switchToTab(ids.at(nextPos));
}

void BrowserWindow::switchToTabN(int n)
{
    const QList<int> ids = m_tabManager->tabIds();
    if (n < 0 || n >= ids.size()) return;
    m_tabManager->switchToTab(ids.at(n));
}

// ── Multi-window ──────────────────────────────────────────────────────────────

void BrowserWindow::openNewWindow()
{
    auto* win = new BrowserWindow(QStringLiteral("about:blank"));
    win->resize(size());
    win->move(x() + 30, y() + 30);
    win->show();
}

void BrowserWindow::showSettings()
{
    QMenu menu(this);
    menu.setStyleSheet(QStringLiteral(
        "QMenu {"
        "  background: #1e1e1e;"
        "  border: 1px solid #303030;"
        "  color: #c0c0c0;"
        "  padding: 4px 0;"
        "}"
        "QMenu::item {"
        "  padding: 8px 32px 8px 16px;"
        "  font-size: 13px;"
        "}"
        "QMenu::item:selected { background: #2a2a2a; color: #e0e0e0; }"
        "QMenu::separator { height: 1px; background: #2e2e2e; margin: 4px 0; }"
        "QMenu::item:disabled { color: #484848; }"
    ));

    menu.addAction(QStringLiteral("New Tab"),    this, [this]() { m_tabManager->openNewTab(); });
    menu.addAction(QStringLiteral("New Window"), this, &BrowserWindow::openNewWindow);
    menu.addSeparator();

    auto* dld = menu.addAction(QStringLiteral("Downloads"));
    dld->setEnabled(false);
    auto* ext = menu.addAction(QStringLiteral("Extensions"));
    ext->setEnabled(false);

    menu.addSeparator();

    auto* find = menu.addAction(QStringLiteral("Find in Page..."));
    find->setEnabled(false);

    menu.addSeparator();

    menu.addAction(QStringLiteral("Settings"), this, [this]() {
        m_tabManager->openSettingsTab();
    });

    // Show the menu just below the cursor (button position)
    menu.exec(QCursor::pos());
}

void BrowserWindow::tearOffTab(int tabId, QPoint globalPos)
{
    // Don't tear off the last tab — would leave an empty window
    if (m_tabManager->tabIds().size() <= 1) return;

    // Find the tab URL from allTabInfo before closing it
    QString url;
    const auto tabIds = m_tabManager->tabIds();
    const auto allTabs = m_tabManager->allTabInfo();
    for (int i = 0; i < tabIds.size() && i < allTabs.size(); ++i) {
        if (tabIds[i] == tabId) {
            url = allTabs[i].url;
            break;
        }
    }
    if (url.isEmpty()) url = QStringLiteral("about:blank");

    // Check if the drop point is inside another BrowserWindow → merge there
    BrowserWindow* targetWindow = nullptr;
    for (auto* win : s_windows) {
        if (win != this && win->geometry().contains(globalPos)) {
            targetWindow = win;
            break;
        }
    }

    m_tabManager->closeTab(tabId);

    if (targetWindow) {
        targetWindow->adoptTab(url);
        targetWindow->raise();
        targetWindow->activateWindow();
    } else {
        auto* newWin = new BrowserWindow(url);
        newWin->resize(size());
        newWin->move(globalPos + QPoint(20, -60));
        newWin->show();
    }
}

void BrowserWindow::adoptTab(const QString& url)
{
    m_tabManager->openNewTab(url, m_tabManager->currentWorkspace());
}

void BrowserWindow::connectUpdateManager(UpdateManager* mgr)
{
    if (!mgr) return;

    // Download starts automatically once an update is detected — no user action needed.
    // The bar just shows status; the browser quits automatically when the updater launches.
    connect(mgr, &UpdateManager::updateAvailable, this, [this](const QString& version) {
        m_updateLabel->setText(
            QStringLiteral("Update available: v%1 — downloading…").arg(version));
        m_updateBtn->hide();
        m_updateBar->setVisible(true);
    });

    connect(mgr, &UpdateManager::updateDownloading, this, [this](int percent) {
        m_updateLabel->setText(
            QStringLiteral("Downloading update… %1%").arg(percent));
    });

    // updateReady fires just before the browser quits (updater already launched).
    connect(mgr, &UpdateManager::updateReady, this, [this]() {
        m_updateLabel->setText(QStringLiteral("Update ready — restarting…"));
    });

    connect(mgr, &UpdateManager::updateError, this, [this, mgr](const QString& msg) {
        m_updateLabel->setText(QStringLiteral("Update failed: %1").arg(msg));
        m_updateBtn->setText(QStringLiteral("Retry"));
        m_updateBtn->show();
        connect(m_updateBtn, &QPushButton::clicked, mgr, &UpdateManager::checkNow,
                Qt::UniqueConnection);
    });
}

