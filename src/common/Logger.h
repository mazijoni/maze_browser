#pragma once

#include <QFile>
#include <QMutex>
#include <QString>
#include <memory>

enum class LogLevel { Debug, Info, Warning, Error };

class Logger {
public:
    static Logger& instance();

    void initialize(const QString& logFilePath);
    void log(LogLevel level, const QString& component, const QString& message);
    void debug(const QString& component, const QString& msg);
    void info(const QString& component, const QString& msg);
    void warning(const QString& component, const QString& msg);
    void error(const QString& component, const QString& msg);

private:
    Logger() = default;
    [[nodiscard]] QString defaultLogPath() const;
    [[nodiscard]] static QString levelToString(LogLevel level);

    mutable QMutex m_mutex;
    std::unique_ptr<QFile> m_logFile;
    QString m_logFilePath;
};

#define LOG_DEBUG(component, msg) Logger::instance().debug((component), (msg))
#define LOG_INFO(component, msg) Logger::instance().info((component), (msg))
#define LOG_WARNING(component, msg) Logger::instance().warning((component), (msg))
#define LOG_ERROR(component, msg) Logger::instance().error((component), (msg))
