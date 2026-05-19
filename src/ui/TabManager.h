#pragma once
#include "browser/cef/CefBrowserClient.h"

#include <QMap>
#include <QObject>
#include <QPixmap>
#include <QStackedWidget>

class CefBrowserWidget;
class QNetworkAccessManager;
class SidebarTabBar;
class AddressBar;

class TabManager : public QObject {
    Q_OBJECT
public:
    explicit TabManager(QStackedWidget* stack, SidebarTabBar* sidebar,
                        AddressBar* addressBar, QObject* parent = nullptr);

    void openNewTab(const QString& url = {}, int workspaceId = -1);
    void openSettingsTab();
    void closeTab(int tabId);
    void switchToTab(int tabId);
    void pinTab(int tabId);
    void unpinTab(int tabId);
    void switchWorkspace(int workspaceId);
    void switchWorkspaceDirect(int workspaceId); // called by BrowserWindow on restore (also updates sidebar)
    void moveTabToWorkspace(int tabId, int targetWorkspaceId);

    [[nodiscard]] static QString newTabUrl();  // file:/// path to extracted newtab.html

    [[nodiscard]] int              currentTabId()      const { return m_currentTabId; }
    [[nodiscard]] int              currentWorkspace()  const { return m_currentWorkspaceId; }
    [[nodiscard]] CefBrowserWidget* currentBrowser()  const;
    [[nodiscard]] QString          currentTabUrl()    const;
    [[nodiscard]] QList<int>       tabIds()            const { return m_tabs.keys(); }

    // For session saving
    struct TabInfo {
        int tabId{-1};
        QString url;
        QString title;
        int workspaceId{0};
        bool pinned{false};
        bool active{false};
    };
    [[nodiscard]] QList<TabInfo> allTabInfo() const;

    // Returns first tab ID in the current workspace (or any tab), -1 if none
    [[nodiscard]] int firstTabInWorkspace(int workspaceId) const;

signals:
    void settingChanged(const QString& key, const QVariant& value);
    void downloadUpdated(const DownloadItem& item);

private:
    void connectBrowser(int tabId, CefBrowserWidget* browser);
    void fetchFavicon(int tabId, const QString& pageUrl);

    QStackedWidget*        m_stack{nullptr};
    SidebarTabBar*         m_sidebar{nullptr};
    AddressBar*            m_addressBar{nullptr};
    QNetworkAccessManager* m_netManager{nullptr};
    QMap<QString, QPixmap> m_faviconCache;  // keyed by host

    struct TabEntry {
        CefBrowserWidget* browser{nullptr};
        QWidget*          specialWidget{nullptr};  // non-null for non-CEF tabs
        QString title;
        QString url;
        bool loading{false};
        bool pinned{false};
        int  workspaceId{0};
    };
    QMap<int, TabEntry> m_tabs;
    int m_currentTabId{-1};
    int m_nextTabId{0};
    int m_currentWorkspaceId{0};
    int m_settingsTabId{-1};
};

