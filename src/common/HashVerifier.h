#pragma once

#include <QString>

class HashVerifier {
public:
    [[nodiscard]] static QString computeSha256(const QString& filePath);
    [[nodiscard]] static bool verifySha256(const QString& filePath, const QString& expectedHash);
};
