#pragma once
#include <QChar>
#include <QFont>
#include <QFontDatabase>
#include <QPainter>
#include <QPixmap>
#include <QRect>
#include <QString>

// Google Material Icons — https://fonts.google.com/icons
// Font embedded at :/icons/material-icons.ttf (MaterialIcons-Regular.ttf)
// Codepoints from: MaterialIcons-Regular.codepoints

namespace MIcons {

// ── Codepoints (BMP, verified against official codepoints file) ──────────────
inline constexpr char16_t kAdd           = 0xe145;  // add
inline constexpr char16_t kArrowBack     = 0xe5c4;  // arrow_back
inline constexpr char16_t kArrowForward  = 0xe5c8;  // arrow_forward
inline constexpr char16_t kChevronLeft   = 0xe5cb;  // chevron_left
inline constexpr char16_t kChevronRight  = 0xe5cc;  // chevron_right
inline constexpr char16_t kClose         = 0xe5cd;  // close
inline constexpr char16_t kHistory       = 0xe889;  // history
inline constexpr char16_t kHome          = 0xe88a;  // home
inline constexpr char16_t kLanguage      = 0xe894;  // language (globe)
inline constexpr char16_t kMenu          = 0xe5d2;  // menu — sidebar toggle
inline constexpr char16_t kMoreVert      = 0xe5d4;  // more_vert
inline constexpr char16_t kPushPin       = 0xf10d;  // push_pin
inline constexpr char16_t kFolder        = 0xe2c7;  // folder
inline constexpr char16_t kFolderOpen    = 0xe2c8;  // folder_open
inline constexpr char16_t kRefresh       = 0xe5d5;  // refresh
inline constexpr char16_t kSearch        = 0xe8b6;  // search
inline constexpr char16_t kWork          = 0xe8f9;  // work

// ── Helpers ───────────────────────────────────────────────────────────────────

// Register the font — call once after QApplication is created.
// Stores the actual family name Qt assigns (queried from QFontDatabase).
inline QString& _fontFamily()
{
    static QString s;
    return s;
}

inline void loadFont()
{
    const int id = QFontDatabase::addApplicationFont(
        QStringLiteral(":/icons/material-icons.ttf"));
    if (id >= 0) {
        const auto families = QFontDatabase::applicationFontFamilies(id);
        if (!families.isEmpty())
            _fontFamily() = families.first();
    }
    if (_fontFamily().isEmpty())
        _fontFamily() = QStringLiteral("Material Icons");
}

// Return a QFont set to Material Icons at the given pixel size.
// Calls loadFont() on first use so callers don't have to worry about
// init order (safe even if called before loadFont() in main).
inline QFont font(int pixelSize = 18)
{
    if (_fontFamily().isEmpty()) loadFont();   // lazy init / retry
    QFont f(_fontFamily().isEmpty()
                ? QStringLiteral("Material Icons")
                : _fontFamily());
    f.setPixelSize(pixelSize);
    return f;
}

// Return a single-character QString for the given codepoint.
inline QString str(char16_t cp)
{
    return QString(QChar(cp));
}

// Render a Material Icon to a transparent QPixmap of the given size.
inline QPixmap pixmap(char16_t cp, int size,
                      const QColor& color = QColor(0x80, 0x80, 0x80))
{
    QPixmap px(size, size);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(color);
    p.setFont(font(size));
    p.drawText(QRect(0, 0, size, size), Qt::AlignCenter, str(cp));
    return px;
}

} // namespace MIcons

// ── Material Symbols Outlined (subset: dock_to_right, border_all) ─────────────
namespace MSymbols {

inline constexpr char16_t kDockToRight = 0xf7e4;  // dock_to_right
inline constexpr char16_t kBorderAll   = 0xe228;  // border_all

inline QString& _symbolFamily()
{
    static QString s;
    return s;
}

inline void loadFont()
{
    const int id = QFontDatabase::addApplicationFont(
        QStringLiteral(":/icons/material-symbols-outlined.ttf"));
    if (id >= 0) {
        const auto families = QFontDatabase::applicationFontFamilies(id);
        if (!families.isEmpty())
            _symbolFamily() = families.first();
    }
    if (_symbolFamily().isEmpty())
        _symbolFamily() = QStringLiteral("Material Symbols Outlined");
}

inline QFont font(int pixelSize = 18)
{
    if (_symbolFamily().isEmpty()) loadFont();   // lazy init / retry
    QFont f(_symbolFamily().isEmpty()
                ? QStringLiteral("Material Symbols Outlined")
                : _symbolFamily());
    f.setPixelSize(pixelSize);
    return f;
}

} // namespace MSymbols
