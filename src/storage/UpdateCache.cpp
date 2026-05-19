#include "storage/UpdateCache.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

UpdateCache::UpdateCache()
    : m_cacheDir(QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                     .filePath(QStringLiteral("OrbitUpdate")))
{
}

QString UpdateCache::cacheDir() const
{
    return m_cacheDir;
}

QString UpdateCache::packagePath(const QString& version) const
{
    QString safeVersion = version.trimmed();
    safeVersion.replace(QChar('.'), QChar('_'));
    return QDir(m_cacheDir).filePath(QStringLiteral("orbit_%1.zip").arg(safeVersion));
}

bool UpdateCache::ensureCacheDir()
{
    return QDir().mkpath(m_cacheDir);
}

bool UpdateCache::clear()
{
    QDir dir(m_cacheDir);
    if (!dir.exists()) {
        return true;
    }

    const QFileInfoList entries = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
    for (const QFileInfo& entry : entries) {
        if (entry.isDir()) {
            QDir(entry.absoluteFilePath()).removeRecursively();
        } else {
            QFile::remove(entry.absoluteFilePath());
        }
    }

    return ensureCacheDir();
}

bool UpdateCache::removePackage(const QString& version)
{
    const QString path = packagePath(version);
    return !QFile::exists(path) || QFile::remove(path);
}
