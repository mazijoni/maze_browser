#pragma once

#include <QString>

class Version {
public:
    Version() = default;
    explicit Version(const QString& versionString);

    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] QString toString() const;
    [[nodiscard]] int major() const noexcept;
    [[nodiscard]] int minor() const noexcept;
    [[nodiscard]] int patch() const noexcept;

    bool operator>(const Version& other) const noexcept;
    bool operator<(const Version& other) const noexcept;
    bool operator==(const Version& other) const noexcept;
    bool operator>=(const Version& other) const noexcept;
    bool operator<=(const Version& other) const noexcept;
    bool operator!=(const Version& other) const noexcept;

private:
    int m_major{0};
    int m_minor{0};
    int m_patch{0};
    bool m_valid{false};
};
