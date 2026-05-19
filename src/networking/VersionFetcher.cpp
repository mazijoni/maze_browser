#include "networking/VersionFetcher.h"

#include "networking/HttpClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

bool VersionInfo::isValid() const
{
    static const QRegularExpression hashPattern(QStringLiteral(R"(^[A-Fa-f0-9]{64}$)"));
    return version.isValid() && downloadUrl.isValid()
           && downloadUrl.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0
           && hashPattern.match(sha256Hash).hasMatch();
}

VersionFetcher::VersionFetcher(QObject* parent)
    : QObject(parent)
    , m_httpClient(new HttpClient(this))
{
    qRegisterMetaType<VersionInfo>("VersionInfo");

    connect(m_httpClient, &HttpClient::finished, this, [this](const QByteArray& data) {
        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(data, &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) {
            emit fetchFailed(QStringLiteral("Invalid version manifest JSON: %1").arg(error.errorString()));
            return;
        }

        const QJsonObject object = document.object();
        VersionInfo info{
            Version(object.value(QStringLiteral("version")).toString()),
            QUrl(object.value(QStringLiteral("download")).toString()),
            object.value(QStringLiteral("sha256")).toString().trimmed().toLower()};

        if (!info.isValid()) {
            emit fetchFailed(QStringLiteral("Version manifest is missing required fields or contains invalid values."));
            return;
        }

        emit versionInfoReady(info);
    });

    connect(m_httpClient, &HttpClient::error, this, [this](const QString& message) {
        emit fetchFailed(message);
    });
}

void VersionFetcher::fetch(const QUrl& versionUrl)
{
    if (!versionUrl.isValid()) {
        emit fetchFailed(QStringLiteral("Version URL is invalid."));
        return;
    }

    m_httpClient->get(versionUrl);
}
