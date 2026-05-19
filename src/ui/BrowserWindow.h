#pragma once
#include <QList>
#include <QMainWindow>
#include <memory>

class AddressBar;
class DownloadPanel;
class SidebarTabBar;
class TabManager;
class CommandPalette;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QSplitter;
class QStackedWidget;
class CefBrowserWidget;
class QPushButton;
class UpdateManager;

class BrowserWindow : public QMainWindow {
    Q_OBJECT
public:
    // startUrl: empty = session restore (first window) or new-tab (subsequent windows)
    explicit BrowserWindow(const QString& startUrl = {}, QWidget* parent = nullptr);
    ~BrowserWindow() override;

    static int windowCount() { return s_windows.size(); }
    static QList<BrowserWindow*>& windows() { return s_windows; }

    void adoptTab(const QString& url);  // receive a tab dragged from another window
    void connectUpdateManager(UpdateManager* mgr);  // wire update signals to notification bar

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupShortcuts();
    void toggleSplitView();
    void toggleSplitOrientation();
    void toggleZenMode();
    void switchToNextTab(int direction);
    void switchToTabN(int n);
    void repositionOverlay();
    void showCommandPalette();
    void saveSession();
    void pollSidebarHover();          // cursor-poll: expand/collapse sidebar
    void updateSidebarLayout(bool pinned); // set content margin for pinned sidebar
    void deleteWorkspace(int wsId);   // move tabs + remove workspace
    void openNewWindow();             // Ctrl+N: fresh browser window
    void tearOffTab(int tabId, QPoint globalPos); // drag-to-detach → new window
    void showSettings();              // open settings dialog

    static QList<BrowserWindow*> s_windows;

    AddressBar*    m_addressBar{nullptr};
    SidebarTabBar* m_sidebar{nullptr};
    QWidget*       m_contentArea{nullptr};
    QHBoxLayout*   m_contentRow{nullptr};
    QWidget*       m_sidebarPlaceholder{nullptr}; // reserves layout space for sidebar
    QSplitter*     m_contentSplitter{nullptr};
    QStackedWidget* m_stack{nullptr};
    TabManager*    m_tabManager{nullptr};
    CommandPalette* m_commandPalette{nullptr};

    QPushButton*   m_zenExitBtn{nullptr};
    QTimer*        m_sidebarHoverTimer{nullptr};

    // Update notification bar (shown below address bar when update is available)
    QWidget*       m_updateBar{nullptr};
    QLabel*        m_updateLabel{nullptr};
    QPushButton*   m_updateBtn{nullptr};

    DownloadPanel* m_downloadPanel{nullptr};

    CefBrowserWidget* m_splitBrowser{nullptr};
    bool m_splitActive{false};
    bool m_splitHorizontal{false};
    bool m_zenMode{false};

    // Bottom navigation bar — secondary URL bar for horizontal split
    QWidget*     m_bottomBar{nullptr};
    QLineEdit*   m_bottomUrlBar{nullptr};
    QPushButton* m_bottomBack{nullptr};
    QPushButton* m_bottomForward{nullptr};
    QPushButton* m_bottomReload{nullptr};
};

