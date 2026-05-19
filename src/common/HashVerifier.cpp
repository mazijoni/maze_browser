#include "common/HashVerifier.h"

#include <QCryptographicHash>
#include <QFile>

QString HashVerifier::computeSha256(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return QString();
    }

    return QString::fromLatin1(hash.result().toHex()).toLower();
}

bool HashVerifier::verifySha256(const QString& filePath, const QString& expectedHash)
{
    const QString actualHash = computeSha256(filePath);
    return !actualHash.isEmpty() && actualHash.compare(expectedHash.trimmed().toLower(), Qt::CaseInsensitive) == 0;
}
