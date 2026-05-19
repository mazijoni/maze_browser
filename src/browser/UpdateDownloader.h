#pragma once

#include "networking/VersionFetcher.h"
#include "storage/UpdateCache.h"

#include <QObject>

class HttpClient;

class UpdateDownloader : public QObject {
    Q_OBJECT
public:
    explicit UpdateDownloader(QObject* parent = nullptr);

    void download(const VersionInfo& info);
    void abort();

signals:
    void downloadProgress(qint64 received, qint64 total, int percent);
    void downloadComplete(const QString& packagePath, const QString& sha256);
    void downloadFailed(const QString& reason);
    void verificationFailed(const QString& expectedHash, const QString& actualHash);

private:
    VersionInfo m_currentInfo;
    UpdateCache m_cache;
    HttpClient* m_httpClient{nullptr};
};
