#pragma once

#include "browser/UpdateChecker.h"
#include "browser/UpdateDownloader.h"
#include "common/Version.h"
#include "networking/VersionFetcher.h"
#include "sessions/SessionData.h"

#include <QObject>
#include <QUrl>
#include <functional>
#include <memory>

class UpdateManager : public QObject {
    Q_OBJECT
public:
    explicit UpdateManager(QObject* parent = nullptr);

    void initialize(const Version& installedVersion, const QUrl& versionUrl);
    void setInstallDir(const QString& path);
    void setUpdaterPath(const QString& path);
    void setBrowserPid(qint64 pid);
    void setSessionProvider(std::function<SessionData()> provider);

public slots:
    void startBackgroundChecks();
    void stopBackgroundChecks();
    void checkNow();

signals:
    void updateCheckStarted();
    void updateAvailable(const QString& newVersion);
    void updateDownloading(int percent);
    void updateReady();
    void updateError(const QString& message);
    void noUpdateAvailable();

private:
    void handleUpdateAvailable(const VersionInfo& info);
    void launchUpdater(const QString& packagePath, const QString& sha256Hash);
    [[nodiscard]] QString defaultBackupDir() const;

    Version m_installedVersion;
    QUrl m_versionUrl;
    QString m_installDir;
    QString m_updaterPath;
    qint64 m_browserPid{0};
    std::function<SessionData()> m_sessionProvider;
    VersionInfo m_pendingInfo;
    std::unique_ptr<UpdateChecker> m_checker;
    std::unique_ptr<UpdateDownloader> m_downloader;
};
