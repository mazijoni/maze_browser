#pragma once

#include "common/Version.h"
#include "networking/VersionFetcher.h"

#include <QObject>

class QTimer;

class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(const Version& installedVersion, QObject* parent = nullptr);

    void setVersionUrl(const QUrl& url);
    void checkNow();
    void startPeriodicCheck(int intervalMinutes = 60);
    void stopPeriodicCheck();

signals:
    void updateAvailable(const VersionInfo& info);
    void noUpdateAvailable();
    void checkFailed(const QString& reason);

private:
    Version m_installedVersion;
    QUrl m_versionUrl;
    VersionFetcher* m_fetcher{nullptr};
    QTimer* m_timer{nullptr};
};
