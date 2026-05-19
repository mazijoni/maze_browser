#include "networking/HttpClient.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkRequest>
#include <QSslConfiguration>
#include <QSslError>
#include <QStringList>
#include <QUrl>

HttpClient::HttpClient(QObject* parent)
    : QObject(parent)
{
}

void HttpClient::get(const QUrl& url)
{
    if (!validateUrl(url)) {
        emit error(QStringLiteral("Only HTTPS URLs are allowed: %1").arg(url.toString()));
        return;
    }

    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setSslConfiguration(QSslConfiguration::defaultConfiguration());
    startRequest(request, Mode::Get);
}

void HttpClient::download(const QUrl& url, const QString& destPath)
{
    if (!validateUrl(url)) {
        emit error(QStringLiteral("Only HTTPS URLs are allowed: %1").arg(url.toString()));
        return;
    }

    const QFileInfo destinationInfo(destPath);
    if (!QDir().mkpath(destinationInfo.absolutePath())) {
        emit error(QStringLiteral("Failed to create download directory: %1").arg(destinationInfo.absolutePath()));
        return;
    }

    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setSslConfiguration(QSslConfiguration::defaultConfiguration());
    startRequest(request, Mode::Download, destPath);

    auto outputFile = std::make_unique<QFile>(destPath);
    if (!outputFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        abort();
        resetState();
        emit error(QStringLiteral("Failed to open destination file %1: %2").arg(destPath, outputFile->errorString()));
        return;
    }

    m_outputFile = std::move(outputFile);
    m_destinationPath = destPath;
}

void HttpClient::abort()
{
    if (m_reply) {
        m_reply->abort();
    }
}

void HttpClient::startRequest(const QNetworkRequest& request, Mode mode, const QString& destPath)
{
    abort();
    resetState(mode != Mode::Download);

    m_mode = mode;
    if (mode == Mode::Download) {
        m_destinationPath = destPath;
    }

    m_reply = m_manager.get(request);

    connect(m_reply, &QNetworkReply::sslErrors, this, [this](const QList<QSslError>& errors) {
        QStringList messages;
        for (const QSslError& sslError : errors) {
            messages << sslError.errorString();
        }
        emitReplyError(QStringLiteral("TLS validation failed: %1").arg(messages.join(QStringLiteral("; "))));
    });

    connect(m_reply, &QNetworkReply::downloadProgress, this, &HttpClient::downloadProgress);

    connect(m_reply, &QIODevice::readyRead, this, [this]() {
        if (m_mode != Mode::Download || !m_reply || !m_outputFile) {
            return;
        }

        const QByteArray chunk = m_reply->readAll();
        const qint64 written = m_outputFile->write(chunk);
        if (written != chunk.size()) {
            emitReplyError(QStringLiteral("Failed writing download data to %1").arg(m_destinationPath));
        }
    });

    connect(m_reply, &QNetworkReply::errorOccurred, this, [this](QNetworkReply::NetworkError) {
        if (!m_reply) {
            return;
        }
        emitReplyError(m_reply->errorString());
    });

    connect(m_reply, &QNetworkReply::finished, this, &HttpClient::handleReplyFinished);
}

void HttpClient::handleReplyFinished()
{
    if (!m_reply) {
        return;
    }

    const QVariant redirectTarget = m_reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    if (redirectTarget.isValid()) {
        const QUrl redirectedUrl = m_reply->url().resolved(redirectTarget.toUrl());
        if (!validateUrl(redirectedUrl)) {
            emitReplyError(QStringLiteral("Redirected to non-HTTPS URL: %1").arg(redirectedUrl.toString()));
            return;
        }
    }

    if (m_reply->error() != QNetworkReply::NoError) {
        resetState();
        return;
    }

    if (m_reply->url().scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0) {
        emitReplyError(QStringLiteral("Final URL is not HTTPS: %1").arg(m_reply->url().toString()));
        return;
    }

    if (m_mode == Mode::Get) {
        const QByteArray data = m_reply->readAll();
        resetState(true);
        emit finished(data);
        return;
    }

    if (m_mode == Mode::Download && m_outputFile) {
        const QByteArray remaining = m_reply->readAll();
        if (!remaining.isEmpty()) {
            const qint64 written = m_outputFile->write(remaining);
            if (written != remaining.size()) {
                emitReplyError(QStringLiteral("Failed finalizing download to %1").arg(m_destinationPath));
                return;
            }
        }

        m_outputFile->flush();
        m_outputFile->close();
        const QString filePath = m_destinationPath;
        resetState(true);
        emit downloadFinished(filePath);
        return;
    }

    resetState();
}

void HttpClient::emitReplyError(const QString& message)
{
    if (!m_reply) {
        emit error(message);
        return;
    }

    const bool alreadyEmitted = m_reply->property("orbit_error_emitted").toBool();
    if (alreadyEmitted) {
        return;
    }

    m_reply->setProperty("orbit_error_emitted", true);
    resetState();
    emit error(message);
}

bool HttpClient::validateUrl(const QUrl& url) const
{
    return url.isValid() && url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0;
}

void HttpClient::resetState(bool preserveFile)
{
    if (m_reply) {
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    if (m_outputFile) {
        if (m_outputFile->isOpen()) {
            m_outputFile->close();
        }
        m_outputFile.reset();
    }

    if (!preserveFile && !m_destinationPath.isEmpty()) {
        QFile::remove(m_destinationPath);
    }

    m_destinationPath.clear();
    m_mode = Mode::None;
}
