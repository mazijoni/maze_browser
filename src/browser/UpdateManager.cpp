#include "browser/UpdateManager.h"

#include "browser/cef/CefBrowserApp.h"
#include "browser/UpdateChecker.h"
#include "browser/UpdateDownloader.h"
#include "common/AppVersion.h"
#include "common/Logger.h"
#include "sessions/SessionManager.h"
#include "storage/UpdateMetadata.h"
#include "ui/BrowserTheme.h"
#include "ui/MIcons.h"
#include "ui/BrowserWindow.h"
#include "include/cef_app.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

UpdateManager::UpdateManager(QObject* parent)
    : QObject(parent)
{
}

void UpdateManager::initialize(const Version& installedVersion, const QUrl& versionUrl)
{
    m_installedVersion = installedVersion;
    m_versionUrl = versionUrl;

    m_checker = std::make_unique<UpdateChecker>(installedVersion);
    m_downloader = std::make_unique<UpdateDownloader>();

    connect(m_checker.get(), &UpdateChecker::updateAvailable, this, &UpdateManager::handleUpdateAvailable);
    connect(m_checker.get(), &UpdateChecker::noUpdateAvailable, this, &UpdateManager::noUpdateAvailable);
    connect(m_checker.get(), &UpdateChecker::checkFailed, this, [this](const QString& reason) {
        emit updateError(reason);
    });

    connect(m_downloader.get(), &UpdateDownloader::downloadProgress, this,
            [this](qint64, qint64, int percent) { emit updateDownloading(percent); });
    connect(m_downloader.get(), &UpdateDownloader::downloadFailed, this, &UpdateManager::updateError);
    connect(m_downloader.get(), &UpdateDownloader::verificationFailed, this,
            [this](const QString& expected, const QString& actual) {
                emit updateError(QStringLiteral("Update package hash mismatch. expected=%1 actual=%2").arg(expected, actual));
            });
    connect(m_downloader.get(), &UpdateDownloader::downloadComplete, this,
            [this](const QString& packagePath, const QString& sha256Hash) { launchUpdater(packagePath, sha256Hash); });

    m_checker->setVersionUrl(m_versionUrl);
}

void UpdateManager::setInstallDir(const QString& path)
{
    m_installDir = path;
}

void UpdateManager::setUpdaterPath(const QString& path)
{
    m_updaterPath = path;
}

void UpdateManager::setBrowserPid(qint64 pid)
{
    m_browserPid = pid;
}

void UpdateManager::setSessionProvider(std::function<SessionData()> provider)
{
    m_sessionProvider = std::move(provider);
}

void UpdateManager::startBackgroundChecks()
{
    if (!m_checker) {
        emit updateError(QStringLiteral("UpdateManager is not initialized."));
        return;
    }

    emit updateCheckStarted();
    m_checker->startPeriodicCheck();
}

void UpdateManager::stopBackgroundChecks()
{
    if (m_checker) {
        m_checker->stopPeriodicCheck();
    }
}

void UpdateManager::checkNow()
{
    if (!m_checker) {
        emit updateError(QStringLiteral("UpdateManager is not initialized."));
        return;
    }

    emit updateCheckStarted();
    m_checker->checkNow();
}

void UpdateManager::handleUpdateAvailable(const VersionInfo& info)
{
    m_pendingInfo = info;
    emit updateAvailable(info.version.toString());
    if (!m_downloader) {
        emit updateError(QStringLiteral("Update downloader is unavailable."));
        return;
    }

    m_downloader->download(info);
}

void UpdateManager::launchUpdater(const QString& packagePath, const QString& sha256Hash)
{
    if (m_installDir.isEmpty() || m_updaterPath.isEmpty()) {
        emit updateError(QStringLiteral("Install directory or updater path is not configured."));
        return;
    }

    if (!QFileInfo::exists(m_updaterPath)) {
        emit updateError(QStringLiteral("Updater executable not found: %1").arg(m_updaterPath));
        return;
    }

    const QString browserExecutable = QFileInfo(QCoreApplication::applicationFilePath()).absoluteFilePath();
    const QString backupDir = defaultBackupDir();

    if (!m_pendingInfo.version.isValid()) {
        emit updateError(QStringLiteral("No pending update version is available."));
        return;
    }

    PendingUpdate update{m_pendingInfo.version, packagePath, sha256Hash, backupDir};
    UpdateMetadata metadata;
    if (!metadata.savePendingUpdate(update)) {
        emit updateError(QStringLiteral("Failed to persist pending update metadata."));
        return;
    }

    if (m_sessionProvider) {
        SessionManager sessionManager;
        const SessionData session = m_sessionProvider();
        if (session.isValid() && !sessionManager.saveSession(session)) {
            metadata.clearPendingUpdate();
            emit updateError(QStringLiteral("Failed to save browser session before update."));
            return;
        }
    }

    QStringList arguments{
        QStringLiteral("--browser-pid"),
        QString::number(m_browserPid > 0 ? m_browserPid : QCoreApplication::applicationPid()),
        QStringLiteral("--install-dir"),
        QDir::toNativeSeparators(m_installDir),
        QStringLiteral("--update-package"),
        QDir::toNativeSeparators(packagePath),
        QStringLiteral("--backup-dir"),
        QDir::toNativeSeparators(backupDir),
        QStringLiteral("--relaunch-path"),
        QDir::toNativeSeparators(browserExecutable)};

    LOG_INFO(QStringLiteral("UpdateManager"), QStringLiteral("Launching updater: %1").arg(m_updaterPath));
    const bool started = QProcess::startDetached(m_updaterPath, arguments, QFileInfo(m_updaterPath).absolutePath());
    if (!started) {
        metadata.clearPendingUpdate();
        emit updateError(QStringLiteral("Failed to launch updater executable."));
        return;
    }

    emit updateReady();
    QCoreApplication::quit();
}

QString UpdateManager::defaultBackupDir() const
{
    const QFileInfo installInfo(m_installDir);
    const QString parentDir = installInfo.absolutePath();
    const QString timestamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    return QDir(parentDir).filePath(QStringLiteral("orbit_backup_%1").arg(timestamp));
}

namespace {
void restoreSessionIfRequested(const QStringList& arguments)
{
    if (!arguments.contains(QStringLiteral("--restore-session"))) {
        return;
    }

    SessionManager manager;
    const auto session = manager.loadSession();
    if (!session.has_value()) {
        LOG_WARNING(QStringLiteral("OrbitBrowser"), QStringLiteral("Restore requested but no saved session was found."));
        return;
    }

    LOG_INFO(QStringLiteral("OrbitBrowser"),
             QStringLiteral("Restoring %1 tabs; active index %2.").arg(session->tabs.size()).arg(session->activeTabIndex));
    manager.clearSession();
}
}

int main(int argc, char* argv[])
{
#ifdef Q_OS_WIN
    // CEF subprocess check — must be before QApplication
    CefMainArgs cef_main_args(GetModuleHandle(nullptr));
    {
        int exit_code = CefExecuteProcess(cef_main_args, nullptr, nullptr);
        if (exit_code >= 0) return exit_code;
    }
#endif

    Q_INIT_RESOURCE(resources);

    QApplication app(argc, argv);
    MIcons::loadFont();
    QCoreApplication::setOrganizationName(QStringLiteral("Orbit"));
    QCoreApplication::setApplicationName(QStringLiteral("OrbitBrowser"));
    app.setStyleSheet(BrowserTheme::appStyleSheet());

    const QString logPath = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                .filePath(QStringLiteral("orbit_browser.log"));
    Logger::instance().initialize(logPath);
    LOG_INFO(QStringLiteral("OrbitBrowser"), QStringLiteral("Starting Orbit Browser."));

#ifdef Q_OS_WIN
    // Init CEF
    CefSettings settings;
    settings.multi_threaded_message_loop = 1;
    settings.no_sandbox = 1;
    const QString installDir = QCoreApplication::applicationDirPath();
    const QString subprocessPath = QDir(installDir).filePath(QStringLiteral("orbit_browser.exe"));
    CefString(&settings.browser_subprocess_path).FromString(subprocessPath.toStdString());
    CefInitialize(cef_main_args, settings, new CefBrowserApp(), nullptr);
#endif

    BrowserWindow window;

    // Wire update manager — checks for updates in the background.
    // Version and URL come from VERSION + release.cfg via CMake compile definitions.
    UpdateManager updateManager;
    const QString updateUrl = QStringLiteral(ORBIT_UPDATE_URL);
    if (!updateUrl.isEmpty() && !updateUrl.contains(QLatin1String("YOUR_USERNAME"))) {
        updateManager.initialize(
            Version(QStringLiteral(ORBIT_VERSION)),
            QUrl(updateUrl));
        updateManager.setInstallDir(installDir);
        updateManager.setUpdaterPath(QDir(installDir).filePath(QStringLiteral("orbit_updater.exe")));
        updateManager.setBrowserPid(QCoreApplication::applicationPid());
        window.connectUpdateManager(&updateManager);
        updateManager.startBackgroundChecks();
        LOG_INFO(QStringLiteral("OrbitBrowser"),
                 QStringLiteral("Update checks enabled. Current version: %1")
                     .arg(QStringLiteral(ORBIT_VERSION)));
    } else {
        LOG_INFO(QStringLiteral("OrbitBrowser"),
                 QStringLiteral("Update checks disabled (release.cfg not configured)."));
    }

    window.show();

    const int result = app.exec();

#ifdef Q_OS_WIN
    CefShutdown();
#endif

    return result;
}
