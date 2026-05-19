#pragma once

#include <QByteArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QPointer>
#include <QString>
#include <memory>

#include <QFile>

class QNetworkRequest;
class QUrl;

class HttpClient : public QObject {
    Q_OBJECT
public:
    explicit HttpClient(QObject* parent = nullptr);

    void get(const QUrl& url);
    void download(const QUrl& url, const QString& destPath);
    void abort();

signals:
    void finished(const QByteArray& data);
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadFinished(const QString& filePath);
    void error(const QString& message);

private:
    enum class Mode { None, Get, Download };

    void startRequest(const QNetworkRequest& request, Mode mode, const QString& destPath = QString());
    void handleReplyFinished();
    void emitReplyError(const QString& message);
    [[nodiscard]] bool validateUrl(const QUrl& url) const;
    void resetState(bool preserveFile = false);

    QNetworkAccessManager m_manager;
    QPointer<QNetworkReply> m_reply;
    std::unique_ptr<QFile> m_outputFile;
    QString m_destinationPath;
    Mode m_mode{Mode::None};
};
