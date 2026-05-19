#include "common/Version.h"

#include <QRegularExpression>
#include <tuple>

Version::Version(const QString& versionString)
{
    static const QRegularExpression expression(
        QStringLiteral(R"(^\s*(\d+)\.(\d+)\.(\d+)\s*$)"));

    const QRegularExpressionMatch match = expression.match(versionString);
    if (!match.hasMatch()) {
        return;
    }

    bool majorOk = false;
    bool minorOk = false;
    bool patchOk = false;

    const int parsedMajor = match.captured(1).toInt(&majorOk);
    const int parsedMinor = match.captured(2).toInt(&minorOk);
    const int parsedPatch = match.captured(3).toInt(&patchOk);

    if (!majorOk || !minorOk || !patchOk) {
        return;
    }

    m_major = parsedMajor;
    m_minor = parsedMinor;
    m_patch = parsedPatch;
    m_valid = true;
}

bool Version::isValid() const noexcept
{
    return m_valid;
}

QString Version::toString() const
{
    if (!m_valid) {
        return QString();
    }

    return QStringLiteral("%1.%2.%3").arg(m_major).arg(m_minor).arg(m_patch);
}

int Version::major() const noexcept
{
    return m_major;
}

int Version::minor() const noexcept
{
    return m_minor;
}

int Version::patch() const noexcept
{
    return m_patch;
}

bool Version::operator>(const Version& other) const noexcept
{
    return std::tie(m_major, m_minor, m_patch) > std::tie(other.m_major, other.m_minor, other.m_patch);
}

bool Version::operator<(const Version& other) const noexcept
{
    return std::tie(m_major, m_minor, m_patch) < std::tie(other.m_major, other.m_minor, other.m_patch);
}

bool Version::operator==(const Version& other) const noexcept
{
    return m_valid == other.m_valid && std::tie(m_major, m_minor, m_patch) == std::tie(other.m_major, other.m_minor, other.m_patch);
}

bool Version::operator>=(const Version& other) const noexcept
{
    return !(*this < other);
}

bool Version::operator<=(const Version& other) const noexcept
{
    return !(*this > other);
}

bool Version::operator!=(const Version& other) const noexcept
{
    return !(*this == other);
}
