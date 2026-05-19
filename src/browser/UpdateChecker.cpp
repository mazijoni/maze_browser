#include "browser/UpdateChecker.h"

#include "common/Logger.h"

#include <QTimer>

UpdateChecker::UpdateChecker(const Version& installedVersion, QObject* parent)
    : QObject(parent)
    , m_installedVersion(installedVersion)
    , m_fetcher(new VersionFetcher(this))
    , m_timer(new QTimer(this))
{
    m_timer->setSingleShot(false);

    connect(m_timer, &QTimer::timeout, this, &UpdateChecker::checkNow);
    connect(m_fetcher, &VersionFetcher::versionInfoReady, this, [this](const VersionInfo& info) {
        if (info.version > m_installedVersion) {
            LOG_INFO(QStringLiteral("UpdateChecker"),
                     QStringLiteral("Update available: %1 > %2").arg(info.version.toString(), m_installedVersion.toString()));
            emit updateAvailable(info);
        } else {
            LOG_INFO(QStringLiteral("UpdateChecker"), QStringLiteral("No update available."));
            emit noUpdateAvailable();
        }
    });

    connect(m_fetcher, &VersionFetcher::fetchFailed, this, [this](const QString& reason) {
        LOG_ERROR(QStringLiteral("UpdateChecker"), reason);
        emit checkFailed(reason);
    });
}

void UpdateChecker::setVersionUrl(const QUrl& url)
{
    m_versionUrl = url;
}

void UpdateChecker::checkNow()
{
    if (!m_versionUrl.isValid()) {
        const QString reason = QStringLiteral("Version URL is not configured.");
        LOG_ERROR(QStringLiteral("UpdateChecker"), reason);
        emit checkFailed(reason);
        return;
    }

    LOG_INFO(QStringLiteral("UpdateChecker"), QStringLiteral("Checking for updates at %1").arg(m_versionUrl.toString()));
    m_fetcher->fetch(m_versionUrl);
}

void UpdateChecker::startPeriodicCheck(int intervalMinutes)
{
    if (intervalMinutes <= 0) {
        intervalMinutes = 60;
    }

    m_timer->start(intervalMinutes * 60 * 1000);
    checkNow();
}

void UpdateChecker::stopPeriodicCheck()
{
    m_timer->stop();
}
