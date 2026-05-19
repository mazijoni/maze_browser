#pragma once
#include <QColor>
#include <QMap>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QString>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

class TabItem;
class TabFolder;
class QPushButton;
class QGridLayout;
class QLabel;
class QHBoxLayout;

struct Workspace {
    int     id;
    QString emoji;   // display icon/emoji shown in workspace button
    QString name;
};

class SidebarTabBar : public QWidget {
    Q_OBJECT
public:
    explicit SidebarTabBar(QWidget* parent = nullptr);

    // Tab management
    void addTab(int tabId, const QString& title, int workspaceId = 0);
    void removeTab(int tabId);
    void setActiveTab(int tabId);
    void setTabTitle(int tabId, const QString& title);
    void setTabFavicon(int tabId, const QString& emoji);
    void setTabFaviconPixmap(int tabId, const QPixmap& px);
    void setTabPinned(int tabId, bool pinned);
    void setTabWorkspace(int tabId, int workspaceId);

    // Folder (group) management
    int  addFolder(const QString& name, const QColor& color);  // returns folder id
    void removeFolder(int folderId);
    void addTabToFolder(int tabId, int folderId);
    void removeTabFromFolder(int tabId);

    // Sidebar state — hover-to-reveal (BrowserWindow drives via cursor poll)
    // Ctrl+B: pin/unpin
    void toggleCollapsed();
    void expand();    // called by BrowserWindow cursor poll
    void collapse();  // called by BrowserWindow cursor poll
    [[nodiscard]] bool isCollapsed() const { return m_collapsed; }
    [[nodiscard]] bool isPinned()    const { return m_pinned; }

    // Animation property — animated by QPropertyAnimation
    // setFixedWidth is used so the HBoxLayout respects the animated width.
    Q_PROPERTY(int sidebarW READ sidebarW WRITE setSidebarW)
    int  sidebarW() const { return width(); }
    void setSidebarW(int w) { setFixedWidth(w); update(); }  // update() prevents animation artifacts

    // Workspaces
    void addWorkspace(const Workspace& ws);
    void removeWorkspace(int wsId);              // remove from UI (caller reassigns tabs first)
    void clearWorkspaces();                          // remove all workspaces + buttons
    void switchWorkspace(int workspaceId);           // updates sidebar UI (no signal emitted)
    [[nodiscard]] int          currentWorkspaceId() const { return m_currentWorkspaceId; }
    [[nodiscard]] QList<int>   workspaceIds() const;
    [[nodiscard]] QString      workspaceName(int id) const;
    [[nodiscard]] QList<Workspace> allWorkspaces()  const { return m_workspaces; }
    [[nodiscard]] QPushButton* downloadsButton()    const { return m_downloadsBtn; }

    struct FolderInfo {
        int     id;
        QString name;
        QString color;
        int     workspaceId;
    };
    [[nodiscard]] QList<FolderInfo> allFolderInfo() const;
    [[nodiscard]] int tabFolderId(int tabId) const { return m_tabFolder.value(tabId, -1); }

signals:
    void tabSelected(int tabId);
    void tabCloseRequested(int tabId);
    void tabPinRequested(int tabId);
    void tabUnpinRequested(int tabId);
    void newTabRequested();
    void workspaceSwitched(int workspaceId);
    void collapsedChanged(bool collapsed);
    void pinnedChanged(bool pinned);
    void workspaceAdded(const Workspace& ws);        // emitted when user adds a workspace
    void workspaceRenamed(int wsId, const QString& name); // emitted when user renames
    void workspaceIconChanged(int wsId, const QString& icon); // emitted when icon set
    void workspaceDeleteRequested(int wsId);         // emitted when user deletes workspace
    void tabTearOffRequested(int tabId, QPoint globalPos); // drag tab out → new window

private:
    void applyCollapsedState();
    void refreshTabVisibility();
    void updateWorkspaceButtons();
    void showAddWorkspaceDialog();
    void showWorkspaceContextMenu(int wsId, const QPoint& globalPos);
    void resizeEvent(QResizeEvent*) override;

    void rebuildPinnedList();

    // Tab drag-reorder
    void onTabDragMoved(int tabId, QPoint globalPos);
    void onTabDragReleased(int tabId, QPoint globalPos);
    int  findDropIndex(int scrollContentY) const;
    void showDropIndicator(int insertIdx);
    void reorderTab(int tabId, int insertIdx);

    // Layout widgets
    QWidget*     m_pinnedSection{nullptr};           // top grid of pinned tabs (no label)
    QGridLayout* m_pinnedLayout{nullptr};
    QScrollArea* m_scrollArea{nullptr};
    QWidget*     m_scrollContent{nullptr};
    QVBoxLayout* m_tabLayout{nullptr};
    QPushButton* m_newTabBtn{nullptr};
    QWidget*     m_newTabWrap{nullptr};              // container for newTabBtn in tab list
    QWidget*     m_workspaceBar{nullptr};            // bottom strip
    QHBoxLayout* m_workspaceBarLayout{nullptr};
    QPushButton* m_downloadsBtn{nullptr};            // downloads (left)
    QPushButton* m_addWsBtn{nullptr};                // "+" menu button (right)

    // Hover-collapse: BrowserWindow drives via QTimer cursor poll
    QPropertyAnimation* m_anim{nullptr};

    // Data
    QMap<int, TabItem*>   m_items;
    QMap<int, int>        m_tabWorkspace;
    QMap<int, int>        m_tabFolder;        // tabId -> folderId (-1 = no folder)
    QMap<int, TabFolder*> m_folders;          // folderId -> TabFolder widget
    QMap<int, int>        m_folderWorkspace;  // folderId -> workspaceId
    int  m_nextFolderId{0};
    int  m_dragTabId{-1};
    QWidget* m_dropIndicator{nullptr};
    QList<Workspace>      m_workspaces;
    QMap<int, QPushButton*> m_wsBtnMap;              // workspaceId -> workspace button
    int  m_nextWsId{3};                              // auto-increment for new workspaces
    int  m_activeTabId{-1};
    int  m_currentWorkspaceId{0};
    bool m_collapsed{true};   // starts collapsed; hover expands
    bool m_pinned{false};     // true = Ctrl+B pinned it open (no auto-collapse)
};
