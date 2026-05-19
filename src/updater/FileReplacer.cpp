#include "updater/FileReplacer.h"

#include "common/Logger.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <QThread>

namespace {
QString normalizedPath(const QString& path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

bool isCurrentUpdaterBinary(const QString& targetPath)
{
    return normalizedPath(targetPath).compare(normalizedPath(QCoreApplication::applicationFilePath()), Qt::CaseInsensitive) == 0;
}

bool copyFileWithOverwrite(const QString& sourceFile, const QString& targetFile)
{
    if (isCurrentUpdaterBinary(targetFile)) {
        return true;
    }

    QFile::remove(targetFile);
    return QFile::copy(sourceFile, targetFile);
}

bool copyDirectoryRecursively(const QString& sourceDir, const QString& targetDir, QString* errorMessage)
{
    QDir source(sourceDir);
    if (!source.exists()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Source directory does not exist: %1").arg(sourceDir);
        }
        return false;
    }

    if (!QDir().mkpath(targetDir)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Failed to create directory: %1").arg(targetDir);
        }
        return false;
    }

    const QFileInfoList entries = source.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
    for (const QFileInfo& entry : entries) {
        const QString sourcePath = entry.absoluteFilePath();
        const QString targetPath = QDir(targetDir).filePath(entry.fileName());

        if (entry.isDir()) {
            if (!copyDirectoryRecursively(sourcePath, targetPath, errorMessage)) {
                return false;
            }
            continue;
        }

        if (!QDir().mkpath(QFileInfo(targetPath).absolutePath())) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Failed to create directory for file: %1").arg(targetPath);
            }
            return false;
        }

        if (!copyFileWithOverwrite(sourcePath, targetPath)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Failed to copy %1 to %2").arg(sourcePath, targetPath);
            }
            return false;
        }
    }

    return true;
}

bool clearDirectoryContents(const QString& directoryPath, QString* errorMessage)
{
    QDir directory(directoryPath);
    if (!directory.exists()) {
        return QDir().mkpath(directoryPath);
    }

    const QFileInfoList entries = directory.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
    for (const QFileInfo& entry : entries) {
        const QString path = entry.absoluteFilePath();
        bool removed = false;
        if (entry.isDir()) {
            removed = QDir(path).removeRecursively();
        } else if (isCurrentUpdaterBinary(path)) {
            removed = true;
        } else {
            removed = QFile::remove(path);
        }

        if (!removed) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Failed to remove %1").arg(path);
            }
            return false;
        }
    }

    return true;
}

bool replaceSingleFile(const QString& sourcePath, const QString& targetPath, QString* errorMessage)
{
    for (int attempt = 0; attempt < 5; ++attempt) {
        if (!QDir().mkpath(QFileInfo(targetPath).absolutePath())) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Failed to create directory for %1").arg(targetPath);
            }
            return false;
        }

        if (QFile::exists(targetPath) && !QFile::remove(targetPath)) {
            QThread::msleep(500);
            continue;
        }

        QFile sourceFile(sourcePath);
        if (sourceFile.rename(targetPath)) {
            return true;
        }

        if (QFile::copy(sourcePath, targetPath)) {
            QFile::remove(sourcePath);
            return true;
        }

        QThread::msleep(500);
    }

    if (errorMessage) {
        *errorMessage = QStringLiteral("Exhausted retries replacing %1").arg(targetPath);
    }
    return false;
}
}

FileReplacer::FileReplacer(QObject* parent)
    : QObject(parent)
{
}

ReplacementResult FileReplacer::replace(const QString& extractedDir,
                                        const QString& installDir,
                                        const QString& backupDir)
{
    ReplacementResult result;

    QString errorMessage;
    if (!copyDirectoryRecursively(installDir, backupDir, &errorMessage)) {
        result.errorMessage = errorMessage;
        return result;
    }
    emit backupComplete(backupDir);

    QDirIterator iterator(extractedDir, QDir::NoDotAndDotDot | QDir::AllEntries, QDirIterator::Subdirectories);
    QStringList filesToReplace;
    while (iterator.hasNext()) {
        iterator.next();
        if (iterator.fileInfo().isFile()) {
            filesToReplace << iterator.filePath();
        }
    }

    if (filesToReplace.isEmpty()) {
        result.errorMessage = QStringLiteral("Extracted update directory is empty.");
        return result;
    }

    int processed = 0;
    const int total = filesToReplace.size();
    for (const QString& sourcePath : filesToReplace) {
        const QString relativePath = QDir(extractedDir).relativeFilePath(sourcePath);
        const QString targetPath = QDir(installDir).filePath(relativePath);

        if (isCurrentUpdaterBinary(targetPath)) {
            ++processed;
            emit progress(relativePath, (processed * 100) / total);
            LOG_WARNING(QStringLiteral("FileReplacer"), QStringLiteral("Skipping running updater binary: %1").arg(targetPath));
            continue;
        }

        QString fileError;
        if (!replaceSingleFile(sourcePath, targetPath, &fileError)) {
            emit replacementFailed(relativePath, fileError);
            QString rollbackError;
            const bool cleared = clearDirectoryContents(installDir, &rollbackError);
            const bool restored = cleared && copyDirectoryRecursively(backupDir, installDir, &rollbackError);
            result.rolledBack = restored;
            if (restored) {
                emit rollbackComplete();
            }
            result.errorMessage = restored
                                      ? QStringLiteral("Replacement failed for %1: %2").arg(relativePath, fileError)
                                      : QStringLiteral("Replacement failed for %1 and rollback failed: %2")
                                            .arg(relativePath, rollbackError);
            return result;
        }

        ++processed;
        emit progress(relativePath, (processed * 100) / total);
    }

    result.success = true;
    return result;
}
