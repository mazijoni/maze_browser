#include "storage/UpdateMetadata.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

bool PendingUpdate::isValid() const
{
    return version.isValid()
           && !packagePath.trimmed().isEmpty()
           && !sha256Hash.trimmed().isEmpty()
           && !backupDir.trimmed().isEmpty();
}

UpdateMetadata::UpdateMetadata()
    : m_metadataPath(QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                         .filePath(QStringLiteral("pending_update.json")))
{
}

bool UpdateMetadata::savePendingUpdate(const PendingUpdate& update)
{
    if (!update.isValid()) {
        return false;
    }

    const QString appDataDir = QFileInfo(m_metadataPath).absolutePath();
    if (!QDir().mkpath(appDataDir)) {
        return false;
    }

    QFile file(m_metadataPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    const QJsonObject object{
        {QStringLiteral("version"), update.version.toString()},
        {QStringLiteral("packagePath"), update.packagePath},
        {QStringLiteral("sha256Hash"), update.sha256Hash},
        {QStringLiteral("backupDir"), update.backupDir}};

    const qint64 written = file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    return written >= 0;
}

std::optional<PendingUpdate> UpdateMetadata::loadPendingUpdate() const
{
    QFile file(m_metadataPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return std::nullopt;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return std::nullopt;
    }

    const QJsonObject object = document.object();
    PendingUpdate update{
        Version(object.value(QStringLiteral("version")).toString()),
        object.value(QStringLiteral("packagePath")).toString(),
        object.value(QStringLiteral("sha256Hash")).toString(),
        object.value(QStringLiteral("backupDir")).toString()};

    if (!update.isValid()) {
        return std::nullopt;
    }

    return update;
}

bool UpdateMetadata::clearPendingUpdate()
{
    return !QFile::exists(m_metadataPath) || QFile::remove(m_metadataPath);
}

bool UpdateMetadata::hasPendingUpdate() const
{
    return QFile::exists(m_metadataPath);
}
