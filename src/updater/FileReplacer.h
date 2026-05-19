#pragma once

#include <QObject>
#include <QString>

struct ReplacementResult {
    bool success{false};
    bool rolledBack{false};
    QString errorMessage;
};

class FileReplacer : public QObject {
    Q_OBJECT
public:
    explicit FileReplacer(QObject* parent = nullptr);
    ReplacementResult replace(const QString& extractedDir,
                              const QString& installDir,
                              const QString& backupDir);

signals:
    void progress(const QString& currentFile, int percent);
    void backupComplete(const QString& backupDir);
    void replacementFailed(const QString& file, const QString& reason);
    void rollbackComplete();
};
