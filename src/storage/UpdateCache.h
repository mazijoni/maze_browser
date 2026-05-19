#pragma once

#include <QString>

class UpdateCache {
public:
    UpdateCache();

    [[nodiscard]] QString cacheDir() const;
    [[nodiscard]] QString packagePath(const QString& version) const;
    bool ensureCacheDir();
    bool clear();
    bool removePackage(const QString& version);

private:
    QString m_cacheDir;
};
