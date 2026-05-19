#pragma once

#include "common/Version.h"

#include <optional>

struct PendingUpdate {
    Version version;
    QString packagePath;
    QString sha256Hash;
    QString backupDir;

    bool isValid() const;
};

class UpdateMetadata {
public:
    UpdateMetadata();

    bool savePendingUpdate(const PendingUpdate& update);
    [[nodiscard]] std::optional<PendingUpdate> loadPendingUpdate() const;
    bool clearPendingUpdate();
    [[nodiscard]] bool hasPendingUpdate() const;

private:
    QString m_metadataPath;
};
