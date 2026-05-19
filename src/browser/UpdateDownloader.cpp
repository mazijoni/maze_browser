#include "browser/UpdateDownloader.h"

#include "common/HashVerifier.h"
#include "common/Logger.h"
#include "networking/HttpClient.h"

UpdateDownloader::UpdateDownloader(QObject* parent)
    : QObject(parent)
    , m_httpClient(new HttpClient(this))
{
    connect(m_httpClient, &HttpClient::downloadProgress, this, [this](qint64 received, qint64 total) {
        const int percent = total > 0 ? static_cast<int>((received * 100) / total) : 0;
        emit downloadProgress(received, total, percent);
    });

    connect(m_httpClient, &HttpClient::downloadFinished, this, [this](const QString& filePath) {
        const QString actualHash = HashVerifier::computeSha256(filePath);
        if (actualHash.isEmpty()) {
            emit downloadFailed(QStringLiteral("Failed to compute SHA-256 for downloaded package."));
            return;
        }

        if (!HashVerifier::verifySha256(filePath, m_currentInfo.sha256Hash)) {
            LOG_ERROR(QStringLiteral("UpdateDownloader"),
                      QStringLiteral("Hash verification failed. expected=%1 actual=%2")
                          .arg(m_currentInfo.sha256Hash, actualHash));
            emit verificationFailed(m_currentInfo.sha256Hash, actualHash);
            m_cache.removePackage(m_currentInfo.version.toString());
            return;
        }

        LOG_INFO(QStringLiteral("UpdateDownloader"), QStringLiteral("Package verified: %1").arg(filePath));
        emit downloadComplete(filePath, actualHash);
    });

    connect(m_httpClient, &HttpClient::error, this, [this](const QString& reason) {
        LOG_ERROR(QStringLiteral("UpdateDownloader"), reason);
        emit downloadFailed(reason);
    });
}

void UpdateDownloader::download(const VersionInfo& info)
{
    if (!info.isValid()) {
        emit downloadFailed(QStringLiteral("Version info is invalid."));
        return;
    }

    if (!m_cache.ensureCacheDir()) {
        emit downloadFailed(QStringLiteral("Failed to create update cache directory."));
        return;
    }

    m_currentInfo = info;
    const QString packagePath = m_cache.packagePath(info.version.toString());
    LOG_INFO(QStringLiteral("UpdateDownloader"), QStringLiteral("Downloading update package to %1").arg(packagePath));
    m_httpClient->download(info.downloadUrl, packagePath);
}

void UpdateDownloader::abort()
{
    m_httpClient->abort();
}
