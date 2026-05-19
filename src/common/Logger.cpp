#include "common/Logger.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

Logger& Logger::instance()
{
    static Logger logger;
    return logger;
}

void Logger::initialize(const QString& logFilePath)
{
    QMutexLocker locker(&m_mutex);

    const QString absolutePath = QFileInfo(logFilePath).absoluteFilePath();
    if (absolutePath.isEmpty()) {
        return;
    }

    QDir().mkpath(QFileInfo(absolutePath).absolutePath());

    auto file = std::make_unique<QFile>(absolutePath);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning() << "Logger failed to open file:" << absolutePath << file->errorString();
        return;
    }

    m_logFilePath = absolutePath;
    m_logFile = std::move(file);
}

void Logger::log(LogLevel level, const QString& component, const QString& message)
{
    if (!m_logFile) {
        initialize(defaultLogPath());
    }

    QMutexLocker locker(&m_mutex);

    const QString line = QStringLiteral("[%1] [%2] [%3] %4")
                             .arg(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs),
                                  levelToString(level),
                                  component,
                                  message);

    qDebug().noquote() << line;

    if (!m_logFile) {
        return;
    }

    QTextStream stream(m_logFile.get());
    stream << line << Qt::endl;
    m_logFile->flush();
}

void Logger::debug(const QString& component, const QString& msg)
{
    log(LogLevel::Debug, component, msg);
}

void Logger::info(const QString& component, const QString& msg)
{
    log(LogLevel::Info, component, msg);
}

void Logger::warning(const QString& component, const QString& msg)
{
    log(LogLevel::Warning, component, msg);
}

void Logger::error(const QString& component, const QString& msg)
{
    log(LogLevel::Error, component, msg);
}

QString Logger::defaultLogPath() const
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(appData).filePath(QStringLiteral("orbit.log"));
}

QString Logger::levelToString(LogLevel level)
{
    switch (level) {
    case LogLevel::Debug:
        return QStringLiteral("DEBUG");
    case LogLevel::Info:
        return QStringLiteral("INFO");
    case LogLevel::Warning:
        return QStringLiteral("WARN");
    case LogLevel::Error:
        return QStringLiteral("ERROR");
    }

    return QStringLiteral("UNKNOWN");
}
