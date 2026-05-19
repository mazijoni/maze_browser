#include "ui/Icons.h"

// ── nanosvg – header-only SVG parser & rasterizer ────────────────────────────
// Implemented here (once) so we don't need Qt6::Svg or the imageformats plugin.
#define NANOSVG_ALL_COLOR_KEYWORDS
#define NANOSVG_IMPLEMENTATION
#include "nanosvg/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg/nanosvgrast.h"
// ─────────────────────────────────────────────────────────────────────────────

#include <QFile>
#include <QIcon>
#include <QImage>
#include <QPixmap>

namespace Icons {

// Render a Qt resource SVG to a QIcon at several pixel sizes.
// Works entirely in software – no Qt SVG module or plugin required.
static QIcon svgIcon(const QString& resourcePath)
{
    // Read the raw SVG bytes from the Qt resource system.
    QFile f(resourcePath);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QByteArray raw = f.readAll();
    f.close();
    if (raw.isEmpty()) return {};

    // nsvgParse() mutates the string, so work on a null-terminated copy.
    QByteArray buf = raw;
    buf.append('\0');
    NSVGimage* img = nsvgParse(buf.data(), "px", 96.0f);
    if (!img || img->width <= 0 || img->height <= 0) {
        if (img) nsvgDelete(img);
        return {};
    }

    NSVGrasterizer* rast = nsvgCreateRasterizer();
    if (!rast) { nsvgDelete(img); return {}; }

    QIcon icon;
    for (const int sz : {16, 20, 24, 32}) {
        const float scale = static_cast<float>(sz) / img->width;
        QImage image(sz, sz, QImage::Format_RGBA8888);
        image.fill(Qt::transparent);

        nsvgRasterize(rast, img, 0.0f, 0.0f, scale,
                      image.bits(), sz, sz, image.bytesPerLine());

        QPixmap px = QPixmap::fromImage(image);
        icon.addPixmap(px, QIcon::Normal);

        // Disabled variant: re-render at reduced opacity
        QImage dimmed = image;
        for (int y = 0; y < sz; ++y) {
            auto* line = reinterpret_cast<QRgb*>(dimmed.scanLine(y));
            for (int x = 0; x < sz; ++x) {
                QRgb c = line[x];
                line[x] = qRgba(qRed(c), qGreen(c), qBlue(c),
                                 qAlpha(c) * 35 / 100);
            }
        }
        icon.addPixmap(QPixmap::fromImage(dimmed), QIcon::Disabled);
    }

    nsvgDeleteRasterizer(rast);
    nsvgDelete(img);
    return icon;
}

QIcon back()       { return svgIcon(QStringLiteral(":/icons/icons/arrow-left.svg")); }
QIcon forward()    { return svgIcon(QStringLiteral(":/icons/icons/arrow-right.svg")); }
QIcon reload()     { return svgIcon(QStringLiteral(":/icons/icons/reload.svg")); }
QIcon stop()       { return svgIcon(QStringLiteral(":/icons/icons/close.svg")); }
QIcon newTab()     { return svgIcon(QStringLiteral(":/icons/icons/add.svg")); }
QIcon splitView()  { return svgIcon(QStringLiteral(":/icons/icons/split-screen.svg")); }
QIcon zenMode()    { return svgIcon(QStringLiteral(":/icons/icons/maximize.svg")); }
QIcon clearUrl()   { return svgIcon(QStringLiteral(":/icons/icons/close.svg")); }
QIcon search()     { return svgIcon(QStringLiteral(":/icons/icons/search.svg")); }
QIcon menu()       { return svgIcon(QStringLiteral(":/icons/icons/menu.svg")); }
QIcon sidebarPin() { return svgIcon(QStringLiteral(":/icons/icons/sidebar-pin.svg")); }
QIcon workspace()  { return svgIcon(QStringLiteral(":/icons/icons/workspace.svg")); }
QIcon download()   { return svgIcon(QStringLiteral(":/icons/icons/download.svg")); }
QIcon minimize()   { return svgIcon(QStringLiteral(":/icons/icons/minemize.svg")); }
QIcon lock()       { return svgIcon(QStringLiteral(":/icons/icons/lock.svg")); }
QIcon lockOpen()   { return svgIcon(QStringLiteral(":/icons/icons/lock-open.svg")); }
QIcon splitOrient(){ return svgIcon(QStringLiteral(":/icons/icons/splitscreen_horizontal.svg")); }
QIcon folder()     { return svgIcon(QStringLiteral(":/icons/icons/folder.svg")); }
QIcon folderOpen() { return svgIcon(QStringLiteral(":/icons/icons/folder_open.svg")); }
QIcon settings()    { return svgIcon(QStringLiteral(":/icons/icons/settings.svg")); }
QIcon extensions()  { return svgIcon(QStringLiteral(":/icons/icons/extension.svg")); }

} // namespace Icons
