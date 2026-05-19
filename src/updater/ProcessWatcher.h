#pragma once

#include <QObject>
#include <QString>

class ProcessWatcher : public QObject {
    Q_OBJECT
public:
    explicit ProcessWatcher(QObject* parent = nullptr);
    void waitForProcess(qint64 pid, int timeoutMs = 30000);

signals:
    void processExited();
    void waitTimedOut();
    void watchFailed(const QString& reason);
};
