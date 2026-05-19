#pragma once

#include <QList>
#include <QString>

struct TabData {
    QString url;
    QString title;
    int     workspaceId{0};
    bool    pinned{false};
    int     folderId{-1};   // -1 = no folder
};

struct WorkspaceDefinition {
    int     id;
    QString name;
    QString icon;   // emoji or short icon string shown in workspace button
};

struct FolderData {
    int     id;
    QString name;
    QString color;      // hex string e.g. "#4a9eff"
    int     workspaceId{0};
};

struct SessionData {
    QList<TabData>             tabs;
    QList<WorkspaceDefinition> workspaces;
    QList<FolderData>          folders;
    int activeTabIndex{0};
    int activeWorkspaceId{0};
    QString windowGeometry;

    bool isValid() const { return !tabs.isEmpty(); }
};
