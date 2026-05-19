#pragma once

#include "updater/ProcessWatcher.h"

#include <QObject>
#include <QStringList>
#include <memory>

class UpdaterApp : public QObject {
    Q_OBJECT
public:
    explicit UpdaterApp(int argc, char* argv[], QObject* parent = nullptr);
    int run();

private:
    void parseArguments(const QStringList& args);
    void onProcessExited();
    void extractAndReplace();
    void relaunchBrowser();

    struct Config {
        QString installDir;
        QString updatePackage;
        QString backupDir;
        QString relaunchPath;
        qint64 browserPid{0};
    } m_config;

    int m_argc{0};
    char** m_argv{nullptr};
    int m_exitCode{0};
    std::unique_ptr<ProcessWatcher> m_processWatcher;
};
