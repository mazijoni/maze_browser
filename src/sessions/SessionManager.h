#pragma once

#include "sessions/SessionData.h"

#include <optional>

class SessionManager {
public:
    SessionManager();

    bool saveSession(const SessionData& session);
    [[nodiscard]] std::optional<SessionData> loadSession() const;
    bool clearSession();
    [[nodiscard]] bool hasSavedSession() const;

private:
    QString m_sessionPath;
};
