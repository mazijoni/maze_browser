#include "sessions/SessionManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

SessionManager::SessionManager()
    : m_sessionPath(QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                        .filePath(QStringLiteral("session.json")))
{
}

bool SessionManager::saveSession(const SessionData& session)
{
    if (!session.isValid()) {
        return false;
    }

    if (!QDir().mkpath(QFileInfo(m_sessionPath).absolutePath())) {
        return false;
    }

    QJsonArray tabsArray;
    for (const TabData& tab : session.tabs) {
        QJsonObject obj{
            {QStringLiteral("url"),         tab.url},
            {QStringLiteral("title"),       tab.title},
            {QStringLiteral("workspaceId"), tab.workspaceId},
            {QStringLiteral("pinned"),      tab.pinned}
        };
        if (tab.folderId >= 0)
            obj.insert(QStringLiteral("folderId"), tab.folderId);
        tabsArray.append(obj);
    }

    QJsonArray wsArray;
    for (const WorkspaceDefinition& ws : session.workspaces) {
        wsArray.append(QJsonObject{
            {QStringLiteral("id"),   ws.id},
            {QStringLiteral("name"), ws.name},
            {QStringLiteral("icon"), ws.icon}
        });
    }

    QJsonArray foldersArray;
    for (const FolderData& f : session.folders) {
        foldersArray.append(QJsonObject{
            {QStringLiteral("id"),          f.id},
            {QStringLiteral("name"),        f.name},
            {QStringLiteral("color"),       f.color},
            {QStringLiteral("workspaceId"), f.workspaceId}
        });
    }

    const QJsonObject root{
        {QStringLiteral("tabs"),              tabsArray},
        {QStringLiteral("workspaces"),        wsArray},
        {QStringLiteral("folders"),           foldersArray},
        {QStringLiteral("activeTabIndex"),    session.activeTabIndex},
        {QStringLiteral("activeWorkspaceId"), session.activeWorkspaceId},
        {QStringLiteral("windowGeometry"),    session.windowGeometry}
    };

    QFile file(m_sessionPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    return file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) >= 0;
}

std::optional<SessionData> SessionManager::loadSession() const
{
    QFile file(m_sessionPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return std::nullopt;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return std::nullopt;
    }

    const QJsonObject root = document.object();
    const QJsonArray tabsArray    = root.value(QStringLiteral("tabs")).toArray();
    const QJsonArray wsArray      = root.value(QStringLiteral("workspaces")).toArray();
    const QJsonArray foldersArray = root.value(QStringLiteral("folders")).toArray();

    SessionData session;
    session.activeTabIndex    = root.value(QStringLiteral("activeTabIndex")).toInt();
    session.activeWorkspaceId = root.value(QStringLiteral("activeWorkspaceId")).toInt();
    session.windowGeometry    = root.value(QStringLiteral("windowGeometry")).toString();

    for (const QJsonValue& v : wsArray) {
        const QJsonObject o = v.toObject();
        session.workspaces.append(WorkspaceDefinition{
            o.value(QStringLiteral("id")).toInt(),
            o.value(QStringLiteral("name")).toString(),
            o.value(QStringLiteral("icon")).toString()
        });
    }

    for (const QJsonValue& v : foldersArray) {
        const QJsonObject o = v.toObject();
        session.folders.append(FolderData{
            o.value(QStringLiteral("id")).toInt(),
            o.value(QStringLiteral("name")).toString(),
            o.value(QStringLiteral("color")).toString(QStringLiteral("#4a9eff")),
            o.value(QStringLiteral("workspaceId")).toInt(0)
        });
    }

    for (const QJsonValue& tabValue : tabsArray) {
        const QJsonObject tabObject = tabValue.toObject();
        TabData td;
        td.url         = tabObject.value(QStringLiteral("url")).toString();
        td.title       = tabObject.value(QStringLiteral("title")).toString();
        td.workspaceId = tabObject.value(QStringLiteral("workspaceId")).toInt(0);
        td.pinned      = tabObject.value(QStringLiteral("pinned")).toBool(false);
        td.folderId    = tabObject.value(QStringLiteral("folderId")).toInt(-1);
        session.tabs.append(td);
    }

    if (!session.isValid()) {
        return std::nullopt;
    }

    if (session.activeTabIndex < 0 || session.activeTabIndex >= session.tabs.size()) {
        session.activeTabIndex = 0;
    }

    return session;
}

bool SessionManager::clearSession()
{
    return !QFile::exists(m_sessionPath) || QFile::remove(m_sessionPath);
}

bool SessionManager::hasSavedSession() const
{
    return QFile::exists(m_sessionPath);
}
