#pragma once
#include <QWidget>
#include <QList>
#include <QString>

class QLineEdit;
class QListWidget;
class QListWidgetItem;

class CommandPalette : public QWidget {
    Q_OBJECT
public:
    explicit CommandPalette(QWidget* parent = nullptr);

    struct TabInfo {
        int     id{-1};
        QString title;
        QString url;
        int     workspaceId{0};
        QString workspaceName;
    };

    struct WorkspaceInfo {
        int     id{-1};
        QString name;
    };

    void setData(const QList<TabInfo>& tabs,
                 const QList<WorkspaceInfo>& workspaces,
                 int currentWorkspaceId);

    void showCentered(QWidget* anchor);

signals:
    void tabSelected(int tabId);
    void workspaceSelected(int workspaceId);
    void urlRequested(const QString& url);
    void newTabRequested();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    void updateResults(const QString& query);
    void activateCurrent();

    QLineEdit*   m_search{nullptr};
    QListWidget* m_list{nullptr};

    QList<TabInfo>       m_tabs;
    QList<WorkspaceInfo> m_workspaces;
    int                  m_currentWorkspace{0};
};
