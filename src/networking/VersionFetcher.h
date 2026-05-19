#pragma once

#include "common/Version.h"

#include <QObject>
#include <QUrl>

class HttpClient;

struct VersionInfo {
    Version version;
    QUrl downloadUrl;
    QString sha256Hash;

    [[nodiscard]] bool isValid() const;
};
Q_DECLARE_METATYPE(VersionInfo)

class VersionFetcher : public QObject {
    Q_OBJECT
public:
    explicit VersionFetcher(QObject* parent = nullptr);
    void fetch(const QUrl& versionUrl);

signals:
    void versionInfoReady(const VersionInfo& info);
    void fetchFailed(const QString& reason);

private:
    HttpClient* m_httpClient{nullptr};
};
