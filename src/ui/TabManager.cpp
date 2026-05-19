#include "ui/TabManager.h"

#include "browser/cef/CefBrowserWidget.h"
#include "ui/AddressBar.h"
#include "ui/Icons.h"
#include "ui/SettingsPage.h"
#include "ui/SidebarTabBar.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QString>
#include <QUrl>
#include <QWidget>

namespace {
QString defaultTitleForUrl(const QString& url)
{
    if (url.isEmpty() || url.contains(QLatin1String("newtab.html")))
        return QStringLiteral("New Tab");
    if (url == QStringLiteral("about:blank"))
        return QStringLiteral("New Tab");
    return QStringLiteral("Loading...");
}
}

QString TabManager::newTabUrl()
{
    static QString cached;
    if (!cached.isEmpty()) return cached;

    // Extract next to the executable — CEF always has file:// access there.
    const QString dir  = QCoreApplication::applicationDirPath();
    const QString path = QDir(dir).filePath(QStringLiteral("newtab.html"));

    QFile src(QStringLiteral(":/ui/newtab.html"));
    if (src.open(QIODevice::ReadOnly)) {
        QFile dst(path);
        if (dst.open(QIODevice::WriteOnly | QIODevice::Truncate))
            dst.write(src.readAll());
    }

    if (QFile::exists(path)) {
        cached = QUrl::fromLocalFile(path).toString();
    } else {
        // Fallback: data: URL so we never get a blank tab
        QFile src2(QStringLiteral(":/ui/newtab.html"));
        if (src2.open(QIODevice::ReadOnly)) {
            cached = QStringLiteral("data:text/html;base64,") +
                     QString::fromLatin1(src2.readAll().toBase64());
        } else {
            cached = QStringLiteral("about:blank");
        }
    }
    return cached;
}

TabManager::TabManager(QStackedWidget* stack, SidebarTabBar* sidebar,
                       AddressBar* addressBar, QObject* parent)
    : QObject(parent)
    , m_stack(stack)
    , m_sidebar(sidebar)
    , m_addressBar(addressBar)
    , m_netManager(new QNetworkAccessManager(this))
{
}

void TabManager::openSettingsTab()
{
    // If settings tab already open, just switch to it
    if (m_settingsTabId >= 0 && m_tabs.contains(m_settingsTabId)) {
        switchToTab(m_settingsTabId);
        return;
    }

    const int tabId = m_nextTabId++;
    auto* page = new SettingsPage(m_stack);
    m_stack->addWidget(page);

    TabEntry entry;
    entry.specialWidget = page;
    entry.title         = QStringLiteral("Settings");
    entry.url           = QStringLiteral("orbit://settings");
    entry.workspaceId   = m_currentWorkspaceId;
    m_tabs.insert(tabId, entry);
    m_settingsTabId = tabId;

    m_sidebar->addTab(tabId, QStringLiteral("Settings"), m_currentWorkspaceId);

    // Set settings gear icon for this tab
    const QPixmap px = Icons::settings().pixmap(16, 16);
    if (!px.isNull())
        m_sidebar->setTabFaviconPixmap(tabId, px);

    // Forward live settings changes from the page to BrowserWindow
    connect(page, &SettingsPage::settingChanged, this, &TabManager::settingChanged);

    switchToTab(tabId);
}

void TabManager::openNewTab(const QString& url, int workspaceId)
{
    const QString actualUrl = url.isEmpty() ? newTabUrl() : url;
    const int wsId = (workspaceId < 0) ? m_currentWorkspaceId : workspaceId;
    const int tabId = m_nextTabId++;

    auto* browser = new CefBrowserWidget(actualUrl, m_stack);
    m_stack->addWidget(browser);

    TabEntry entry;
    entry.browser     = browser;
    entry.title       = defaultTitleForUrl(actualUrl);
    entry.url         = actualUrl;
    entry.workspaceId = wsId;
    m_tabs.insert(tabId, entry);

    m_sidebar->addTab(tabId, entry.title, wsId);
    fetchFavicon(tabId, actualUrl);
    connectBrowser(tabId, browser);
    switchToTab(tabId);
}

void TabManager::closeTab(int tabId)
{
    if (!m_tabs.contains(tabId)) return;

    // Ensure at least one tab stays open
    if (m_tabs.size() == 1) {
        openNewTab({}, m_currentWorkspaceId);
    }

    const bool wasActive = (m_currentTabId == tabId);
    auto& entry = m_tabs[tabId];

    if (entry.specialWidget) {
        m_stack->removeWidget(entry.specialWidget);
        entry.specialWidget->deleteLater();
        if (tabId == m_settingsTabId) m_settingsTabId = -1;
    } else if (entry.browser) {
        m_stack->removeWidget(entry.browser);
        entry.browser->deleteLater();
    }

    m_tabs.remove(tabId);
    m_sidebar->removeTab(tabId);

    if (wasActive && !m_tabs.isEmpty()) {
        int nextId = -1;
        for (auto it = m_tabs.begin(); it != m_tabs.end(); ++it) {
            if (it->workspaceId == m_currentWorkspaceId) {
                nextId = it.key();
                break;
            }
        }
        if (nextId < 0) nextId = m_tabs.lastKey();
        switchToTab(nextId);
    }
}

void TabManager::switchToTab(int tabId)
{
    auto it = m_tabs.find(tabId);
    if (it == m_tabs.end()) return;

    m_currentTabId = tabId;
    m_sidebar->setActiveTab(tabId);
    m_addressBar->setUrl(it->url);

    if (it->specialWidget) {
        m_stack->setCurrentWidget(it->specialWidget);
        m_addressBar->setLoading(false);
        m_addressBar->setCanGoBack(false);
        m_addressBar->setCanGoForward(false);
        if (QWidget* window = m_stack->window())
            window->setWindowTitle(it->title.isEmpty() ? QStringLiteral("Maze") : it->title);
        return;
    }

    m_stack->setCurrentWidget(it->browser);
    m_addressBar->setLoading(it->loading);

    bool canGoBack = false, canGoForward = false;
    if (auto cefBrowser = it->browser->browser()) {
        canGoBack    = cefBrowser->CanGoBack();
        canGoForward = cefBrowser->CanGoForward();
    }
    m_addressBar->setCanGoBack(canGoBack);
    m_addressBar->setCanGoForward(canGoForward);

    if (QWidget* window = m_stack->window()) {
        window->setWindowTitle(it->title.isEmpty() ? QStringLiteral("Maze") : it->title);
    }
}

void TabManager::pinTab(int tabId)
{
    auto it = m_tabs.find(tabId);
    if (it == m_tabs.end() || it->pinned) return;
    it->pinned = true;
    m_sidebar->setTabPinned(tabId, true);
}

void TabManager::unpinTab(int tabId)
{
    auto it = m_tabs.find(tabId);
    if (it == m_tabs.end() || !it->pinned) return;
    it->pinned = false;
    m_sidebar->setTabPinned(tabId, false);
}

void TabManager::moveTabToWorkspace(int tabId, int targetWorkspaceId)
{
    auto it = m_tabs.find(tabId);
    if (it == m_tabs.end()) return;
    it->workspaceId = targetWorkspaceId;
    m_sidebar->setTabWorkspace(tabId, targetWorkspaceId);
}

void TabManager::switchWorkspace(int workspaceId)
{
    // Called from SidebarTabBar::workspaceSwitched signal — sidebar already
    // updated its own UI, so do NOT call m_sidebar->switchWorkspace() here
    // (that would emit workspaceSwitched again and cause infinite recursion).
    m_currentWorkspaceId = workspaceId;

    // Switch to first tab in this workspace if the current tab isn't in it
    auto curIt = m_tabs.find(m_currentTabId);
    if (curIt == m_tabs.end() ||
        (!curIt->pinned && curIt->workspaceId != workspaceId)) {
        const int nextId = firstTabInWorkspace(workspaceId);
        if (nextId >= 0) {
            switchToTab(nextId);
        }
    }
}

void TabManager::switchWorkspaceDirect(int workspaceId)
{
    // Called during session restore — must also update the sidebar UI.
    m_sidebar->switchWorkspace(workspaceId);
    m_currentWorkspaceId = workspaceId;

    auto curIt = m_tabs.find(m_currentTabId);
    if (curIt == m_tabs.end() ||
        (!curIt->pinned && curIt->workspaceId != workspaceId)) {
        const int nextId = firstTabInWorkspace(workspaceId);
        if (nextId >= 0) switchToTab(nextId);
    }
}

int TabManager::firstTabInWorkspace(int workspaceId) const
{
    for (auto it = m_tabs.begin(); it != m_tabs.end(); ++it) {
        if (it->workspaceId == workspaceId) return it.key();
    }
    return -1;
}

CefBrowserWidget* TabManager::currentBrowser() const
{
    auto it = m_tabs.constFind(m_currentTabId);
    return it == m_tabs.cend() ? nullptr : it->browser;
}

QString TabManager::currentTabUrl() const
{
    auto it = m_tabs.constFind(m_currentTabId);
    return it == m_tabs.cend() ? QStringLiteral("https://www.google.com") : it->url;
}

QList<TabManager::TabInfo> TabManager::allTabInfo() const
{
    QList<TabInfo> result;
    for (auto it = m_tabs.cbegin(); it != m_tabs.cend(); ++it) {
        if (it->specialWidget) continue;  // skip non-CEF special tabs (e.g. settings)
        TabInfo ti;
        ti.tabId       = it.key();
        ti.url         = it->url;
        ti.title       = it->title;
        ti.workspaceId = it->workspaceId;
        ti.pinned      = it->pinned;
        ti.active      = (it.key() == m_currentTabId);
        result.append(ti);
    }
    return result;
}

void TabManager::fetchFavicon(int tabId, const QString& pageUrl)
{
    const QString host = QUrl(pageUrl).host();
    if (host.isEmpty()) {
        m_sidebar->setTabFavicon(tabId, {});
        return;
    }

    // Serve from cache immediately if available
    if (m_faviconCache.contains(host)) {
        m_sidebar->setTabFaviconPixmap(tabId, m_faviconCache.value(host));
        return;
    }

    // Clear old favicon while the real one loads
    m_sidebar->setTabFavicon(tabId, {});

    // Google's favicon API returns a crisp PNG at the requested size
    const QUrl faviconUrl = QString(
        QStringLiteral("https://www.google.com/s2/favicons?domain=%1&sz=32")).arg(host);
    auto* reply = m_netManager->get(QNetworkRequest(faviconUrl));
    connect(reply, &QNetworkReply::finished, this, [this, reply, tabId, host]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) return;
        QPixmap px;
        if (!px.loadFromData(reply->readAll())) return;
        m_faviconCache.insert(host, px);
        if (m_tabs.contains(tabId))
            m_sidebar->setTabFaviconPixmap(tabId, px);
    });
}

void TabManager::connectBrowser(int tabId, CefBrowserWidget* browser)
{
    connect(browser, &CefBrowserWidget::titleChanged, this, [this, tabId](const QString& title) {
        auto it = m_tabs.find(tabId);
        if (it == m_tabs.end()) return;
        it->title = title.trimmed().isEmpty() ? QStringLiteral("New Tab") : title;
        m_sidebar->setTabTitle(tabId, it->title);
        if (m_currentTabId == tabId) {
            if (QWidget* window = m_stack->window())
                window->setWindowTitle(it->title);
        }
    });

    connect(browser, &CefBrowserWidget::urlChanged, this, [this, tabId](const QString& url) {
        auto it = m_tabs.find(tabId);
        if (it == m_tabs.end()) return;
        it->url = url;
        fetchFavicon(tabId, url);
        if (m_currentTabId == tabId) m_addressBar->setUrl(url);
    });

    connect(browser, &CefBrowserWidget::loadStarted, this, [this, tabId]() {
        auto it = m_tabs.find(tabId);
        if (it == m_tabs.end()) return;
        it->loading = true;
        bool canGoBack = false, canGoForward = false;
        if (auto cefBrowser = it->browser->browser()) {
            canGoBack    = cefBrowser->CanGoBack();
            canGoForward = cefBrowser->CanGoForward();
        }
        if (m_currentTabId == tabId) {
            m_addressBar->setLoading(true);
            m_addressBar->setCanGoBack(canGoBack);
            m_addressBar->setCanGoForward(canGoForward);
        }
    });

    connect(browser, &CefBrowserWidget::loadFinished, this, [this, tabId](int) {
        auto it = m_tabs.find(tabId);
        if (it == m_tabs.end()) return;
        it->loading = false;
        bool canGoBack = false, canGoForward = false;
        if (auto cefBrowser = it->browser->browser()) {
            canGoBack    = cefBrowser->CanGoBack();
            canGoForward = cefBrowser->CanGoForward();
        }
        if (m_currentTabId == tabId) {
            m_addressBar->setLoading(false);
            m_addressBar->setCanGoBack(canGoBack);
            m_addressBar->setCanGoForward(canGoForward);
        }
    });

    // Intercept CEF popup requests (target="_blank", window.open) → open as new tab
    connect(browser, &CefBrowserWidget::newTabRequested, this, [this](const QString& url) {
        openNewTab(url, m_currentWorkspaceId);
    });

    connect(browser, &CefBrowserWidget::downloadUpdated, this, &TabManager::downloadUpdated);
}
