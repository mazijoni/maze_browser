#include "updater/UpdaterApp.h"

#include "common/Logger.h"
#include "storage/UpdateMetadata.h"
#include "updater/FileReplacer.h"
#include "updater/ProcessWatcher.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

namespace {
QString escapePowerShellLiteral(const QString& value)
{
    QString escaped = value;
    escaped.replace(QStringLiteral("'"), QStringLiteral("''"));
    return escaped;
}

bool extractArchive(const QString& archivePath, const QString& destinationPath, QString* errorMessage)
{
#ifdef Q_OS_WIN
    // A dedicated archive library such as QuaZip is preferable long-term, but PowerShell's
    // Expand-Archive provides a reliable built-in extractor on Windows without extra runtime deps.
    const QString command = QStringLiteral("Expand-Archive -LiteralPath '%1' -DestinationPath '%2' -Force")
                                .arg(escapePowerShellLiteral(QDir::toNativeSeparators(archivePath)),
                                     escapePowerShellLiteral(QDir::toNativeSeparators(destinationPath)));

    QProcess process;
    process.start(QStringLiteral("powershell"),
                  {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"), QStringLiteral("-Command"), command});
    if (!process.waitForStarted() || !process.waitForFinished(-1) || process.exitCode() != 0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Expand-Archive failed: %1")
                                .arg(QString::fromLocal8Bit(process.readAllStandardError()));
        }
        return false;
    }
    return true;
#else
    Q_UNUSED(archivePath)
    Q_UNUSED(destinationPath)
    if (errorMessage) {
        *errorMessage = QStringLiteral("Archive extraction is only implemented on Windows.");
    }
    return false;
#endif
}
}

UpdaterApp::UpdaterApp(int argc, char* argv[], QObject* parent)
    : QObject(parent)
    , m_argc(argc)
    , m_argv(argv)
{
}

int UpdaterApp::run()
{
    const QString logPath = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                .filePath(QStringLiteral("orbit_updater.log"));
    Logger::instance().initialize(logPath);

    parseArguments(QCoreApplication::arguments());

    if (m_config.installDir.isEmpty() || m_config.updatePackage.isEmpty() || m_config.backupDir.isEmpty()
        || m_config.relaunchPath.isEmpty()) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), QStringLiteral("Missing required updater arguments."));
        return 1;
    }

    if (!QFileInfo::exists(m_config.updatePackage)) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), QStringLiteral("Update package not found: %1").arg(m_config.updatePackage));
        return 1;
    }

    m_processWatcher = std::make_unique<ProcessWatcher>();
    connect(m_processWatcher.get(), &ProcessWatcher::processExited, this, &UpdaterApp::onProcessExited);
    connect(m_processWatcher.get(), &ProcessWatcher::waitTimedOut, this, [this] {
        LOG_ERROR(QStringLiteral("UpdaterApp"), QStringLiteral("Timed out waiting for Orbit to exit."));
        m_exitCode = 1;
        QCoreApplication::quit();
    });
    connect(m_processWatcher.get(), &ProcessWatcher::watchFailed, this, [this](const QString& reason) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), reason);
        m_exitCode = 1;
        QCoreApplication::quit();
    });

    if (m_config.browserPid > 0) {
        LOG_INFO(QStringLiteral("UpdaterApp"), QStringLiteral("Waiting for browser PID %1").arg(m_config.browserPid));
        m_processWatcher->waitForProcess(m_config.browserPid);
    } else {
        QMetaObject::invokeMethod(this, &UpdaterApp::onProcessExited, Qt::QueuedConnection);
    }

    QCoreApplication::exec();
    return m_exitCode;
}

void UpdaterApp::parseArguments(const QStringList& args)
{
    QCommandLineParser parser;
    parser.setOptionsAfterPositionalArgumentsMode(QCommandLineParser::ParseAsOptions);

    QCommandLineOption browserPidOption(QStringLiteral("browser-pid"), QStringLiteral("Orbit browser process ID."),
                                        QStringLiteral("pid"));
    QCommandLineOption installDirOption(QStringLiteral("install-dir"), QStringLiteral("Orbit install directory."),
                                        QStringLiteral("path"));
    QCommandLineOption updatePackageOption(QStringLiteral("update-package"), QStringLiteral("Downloaded update package."),
                                           QStringLiteral("path"));
    QCommandLineOption backupDirOption(QStringLiteral("backup-dir"), QStringLiteral("Backup directory."),
                                       QStringLiteral("path"));
    QCommandLineOption relaunchPathOption(QStringLiteral("relaunch-path"), QStringLiteral("Orbit executable path."),
                                          QStringLiteral("path"));

    parser.addOption(browserPidOption);
    parser.addOption(installDirOption);
    parser.addOption(updatePackageOption);
    parser.addOption(backupDirOption);
    parser.addOption(relaunchPathOption);
    parser.process(args);

    m_config.browserPid = parser.value(browserPidOption).toLongLong();
    m_config.installDir = parser.value(installDirOption);
    m_config.updatePackage = parser.value(updatePackageOption);
    m_config.backupDir = parser.value(backupDirOption);
    m_config.relaunchPath = parser.value(relaunchPathOption);
}

void UpdaterApp::onProcessExited()
{
    LOG_INFO(QStringLiteral("UpdaterApp"), QStringLiteral("Browser process exited; continuing update."));
    extractAndReplace();
}

void UpdaterApp::extractAndReplace()
{
    const QString extractionTemplate = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                                           .filePath(QStringLiteral("OrbitUpdate/extracted_XXXXXX"));
    QDir().mkpath(QFileInfo(extractionTemplate).absolutePath());
    QTemporaryDir extractedDirectory(extractionTemplate);
    if (!extractedDirectory.isValid()) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), QStringLiteral("Failed to create temporary extraction directory."));
        m_exitCode = 1;
        QCoreApplication::quit();
        return;
    }

    QString extractionError;
    if (!extractArchive(m_config.updatePackage, extractedDirectory.path(), &extractionError)) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), extractionError);
        m_exitCode = 1;
        QCoreApplication::quit();
        return;
    }

    FileReplacer replacer;
    connect(&replacer, &FileReplacer::backupComplete, this, [](const QString& backupDir) {
        LOG_INFO(QStringLiteral("UpdaterApp"), QStringLiteral("Backup complete: %1").arg(backupDir));
    });
    connect(&replacer, &FileReplacer::progress, this, [](const QString& currentFile, int percent) {
        LOG_INFO(QStringLiteral("UpdaterApp"), QStringLiteral("Replacing %1 (%2%)").arg(currentFile).arg(percent));
    });
    connect(&replacer, &FileReplacer::replacementFailed, this, [](const QString& file, const QString& reason) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), QStringLiteral("Replacement failed for %1: %2").arg(file, reason));
    });
    connect(&replacer, &FileReplacer::rollbackComplete, this, [] {
        LOG_WARNING(QStringLiteral("UpdaterApp"), QStringLiteral("Rollback completed successfully."));
    });

    const ReplacementResult result = replacer.replace(extractedDirectory.path(), m_config.installDir, m_config.backupDir);
    if (!result.success) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), result.errorMessage);
        m_exitCode = 1;
        QCoreApplication::quit();
        return;
    }

    UpdateMetadata metadata;
    metadata.clearPendingUpdate();
    QFile::remove(m_config.updatePackage);
    m_exitCode = 0;
    relaunchBrowser();
    QCoreApplication::quit();
}

void UpdaterApp::relaunchBrowser()
{
    LOG_INFO(QStringLiteral("UpdaterApp"), QStringLiteral("Relaunching Orbit: %1").arg(m_config.relaunchPath));
    const bool started = QProcess::startDetached(m_config.relaunchPath,
                                                 {QStringLiteral("--restore-session")},
                                                 QFileInfo(m_config.relaunchPath).absolutePath());
    if (!started) {
        LOG_ERROR(QStringLiteral("UpdaterApp"), QStringLiteral("Failed to relaunch Orbit browser."));
        m_exitCode = 1;
    }
}
