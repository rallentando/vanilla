#include "switch.hpp"

#include "theme.hpp"

#include "devicescale.hpp"

#include "const.hpp"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QStyleHints>
#include <QPainter>
#include <QFontMetricsF>
#include <QHash>
#include <QScreen>
#include <QFontDatabase>
#include <QFile>

namespace {

    const QColor LightPalette[] = {

        QColor(  0,   0,   0,   0),
        QColor(255, 255, 255,   0),

        QColor(240, 240, 240, 255),
        QColor(240, 240, 240,   1),
        QColor(240, 240, 240, 128),
        QColor(150, 150, 150, 255),
        QColor(180, 180, 180, 255),
        QColor(150, 150, 150, 255),
        QColor(210, 210, 210, 255),
        QColor(  0,   0,   0, 255),
        QColor(240, 240, 240, 255),
        QColor(210, 210, 210, 255),
        QColor(128, 128, 128, 255),
        QColor(  0,   0,   0,  50),
        QColor(  0,   0,   0, 120),
        QColor(  0,   0,   0, 180),
        QColor(255, 255, 255, 170),
        QColor(  0,   0,   0,  48),
        QColor(  0,   0,   0, 255),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255, 255),
        QColor(217, 217, 217, 255),
        QColor(225, 225, 225, 255),
        QColor(100, 100, 100, 255),
        QColor(255, 255, 255, 185),
        QColor(255, 255, 255, 215),
        QColor(  0,   0,   0, 175),
        QColor(  0,   0,   0, 205),
        QColor(  0,   0,   0,  20),
        QColor(  0,   0,   0,  10),
        QColor(255, 255, 255,  50),

        QColor(224, 237, 255, 255),
        QColor( 42,  99, 208, 255),

        QColor(  0,   0,   0,  20),
        QColor(  0,   0,   0, 255),
        QColor(196,  43,  28, 255),
        QColor(255, 255, 255, 255),
        QColor(  0,   0,   0,   1),
        QColor(  0,   0,   0, 255),
        QColor(175, 175, 175, 255),
        QColor(  0,   0,   0,  10),

        QColor(  0,   0,   0, 170),
        QColor(255, 255, 200,  44),
        QColor( 42,  99, 208,  77),
        QColor(255, 255, 255,  77),
        QColor(255, 200, 220, 170),
        QColor(255, 255, 255,  77),
        QColor(255, 255, 255,  50),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255, 255),
        QColor( 72,  72,  72, 150),
        QColor( 80,  80,  80, 150),
        QColor(  0,   0,   0, 128),
        QColor(  0,   0,   0, 100),
        QColor(255, 255, 255, 200),
        QColor(  0,   0,   0, 100),
        QColor(255, 255, 255, 200),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255,  50),
        QColor(  0,   0,   0, 215),
        QColor(255, 255, 255,  30),
        QColor(255, 255, 255, 110),
        QColor(255, 255, 255,  70),

        QColor(255, 255, 255, 170),
        QColor(255, 255, 255, 255),
        QColor(100, 100, 100, 255),
        QColor(  0,   0,   0, 255),
        QColor(255, 255, 255, 200),
        QColor(217, 217, 217, 255),
        QColor(225, 225, 225, 255),
        QColor(100, 100, 255, 255),
        QColor(100, 100, 255,  50),
        QColor( 42,  99, 208, 255),
        QColor(255, 255, 255, 255),
        QColor( 42,  99, 208, 255),
        QColor(120, 120, 120, 255),
        QColor(  0,   0,   0, 127),
        QColor(255, 255, 255, 255),
        QColor(100, 100, 255, 255),
        QColor(100, 100, 255,  50),
        QColor(245, 245, 245, 240),
        QColor(255, 255, 255, 255),
        QColor(200, 200, 200, 255),
        QColor(225, 232, 255, 255),

        QColor(243, 243, 243, 255),
        QColor(229, 229, 229, 255),
        QColor(214, 226, 247, 255),
        QColor( 72,  72,  72, 255),
        QColor( 20,  20,  20, 255),
        QColor( 42,  99, 208, 255),
        QColor(222, 222, 222, 255),
        QColor(255, 255, 255, 255),
        QColor(226, 226, 226, 255),
        QColor(232, 232, 232, 255),
        QColor(  0,   0,   0,  70),
        QColor(  0,   0,   0, 130),

        QColor(255, 255, 255, 100),
        QColor(200, 200, 255, 100),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255, 200),
        QColor(255, 255, 255, 100),

        QColor(250, 250, 250, 255),
        QColor(102, 102, 102, 255),
        QColor( 28,  28,  28, 255),
        QColor(  0,   0,   0,  30),
        QColor(  0,   0,   0, 200),
        QColor(  0,   0,   0,  35),

        QColor(245, 245, 245, 255),
        QColor(245, 245, 245, 128),
        QColor(  0,   0,   0,  25),
        QColor(  0,   0,   0,  70),
        QColor(  0,   0,   0,  90),
        QColor(  0,   0,   0,  65),
        QColor( 70, 110, 160, 110),
        QColor( 70, 110, 160,  35),
        QColor( 80, 120,  80,  50),
        QColor(255, 140,   0, 255),
        QColor(165, 120, 225,  50),
        QColor(165, 120, 225,  50),
        QColor( 40, 150, 160,  45),
        QColor(  0,   0,   0,  25),
        QColor(220,  40,  40, 255),
        QColor(195,  85, 170, 165),
        QColor(115, 160,  10, 210),
        QColor(  0,   0,   0, 150),

        QColor(250, 250, 250, 255),
        QColor(232, 232, 232, 255),
        QColor( 28,  28,  28, 255),
        QColor( 28,  28,  28, 255),

        QColor(255, 255, 255, 255),
        QColor(240, 240, 240, 255),
        QColor(192, 192, 192, 255),
        QColor(225, 225, 225, 255),

        QColor(255, 255, 255, 255),

        QColor(250, 250, 250, 255),
        QColor(250, 250, 250, 200),
        QColor(150, 150, 150, 255),
        QColor( 28,  28,  28, 255),

        QColor(255, 255, 255, 255),
        QColor(244, 244, 244, 255),
        QColor( 28,  28,  28, 255),
        QColor(102, 102, 102, 255),
        QColor(220, 220, 220, 255),
        QColor( 42,  99, 208, 255),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255, 255),
        QColor(244, 244, 244, 255),
        QColor(208,  74,  74, 255),
        QColor( 28,  28,  28, 255),
        QColor(255, 255, 255, 255),
    };

    static_assert(sizeof(LightPalette) / sizeof(LightPalette[0]) == Theme::RoleCount,
                  "the palette and the 'Role' enum have drifted apart.");

    const QColor DarkPalette[] = {

        QColor(  0,   0,   0,   0),
        QColor(255, 255, 255,   0),

        QColor( 32,  32,  32, 255),
        QColor( 32,  32,  32,   1),
        QColor( 32,  32,  32, 128),
        QColor( 70,  70,  70, 255),
        QColor( 58,  58,  58, 255),
        QColor( 80,  80,  80, 255),
        QColor( 96,  96,  96, 255),
        QColor(230, 230, 230, 255),
        QColor( 32,  32,  32, 255),
        QColor( 58,  58,  58, 255),
        QColor( 96,  96,  96, 255),
        QColor(255, 255, 255,  50),
        QColor(255, 255, 255, 150),
        QColor(255, 255, 255, 210),
        QColor(  0,   0,   0, 150),
        QColor(255, 255, 255,  64),
        QColor(230, 230, 230, 255),
        QColor( 24,  24,  24, 255),
        QColor(255, 255, 255, 255),
        QColor( 56,  56,  56, 255),
        QColor( 64,  64,  64, 255),
        QColor(170, 170, 170, 255),
        QColor( 32,  32,  32, 185),
        QColor( 56,  56,  56, 215),
        QColor(235, 235, 235, 175),
        QColor(255, 255, 255, 205),
        QColor(255, 255, 255,  20),
        QColor(255, 255, 255,  10),
        QColor(  0,   0,   0,  50),

        QColor( 38,  62,  89, 255),
        QColor(122, 162, 247, 255),

        QColor(255, 255, 255,  24),
        QColor(230, 230, 230, 255),
        QColor(196,  43,  28, 255),
        QColor(255, 255, 255, 255),
        QColor(  0,   0,   0,   1),
        QColor(230, 230, 230, 255),
        QColor( 80,  80,  80, 255),
        QColor(255, 255, 255,  14),

        QColor(  0,   0,   0, 190),
        QColor(255, 255, 200,  44),
        QColor(122, 162, 247,  90),
        QColor(255, 255, 255,  60),
        QColor(255, 170, 200, 150),
        QColor(255, 255, 255,  60),
        QColor(255, 255, 255,  40),
        QColor(255, 255, 255, 255),
        QColor(240, 240, 240, 255),
        QColor( 56,  56,  56, 180),
        QColor( 64,  64,  64, 180),
        QColor(  0,   0,   0, 190),
        QColor(  0,   0,   0, 140),
        QColor(255, 255, 255, 220),
        QColor(  0,   0,   0, 140),
        QColor(255, 255, 255, 220),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255,  50),
        QColor(  0,   0,   0, 225),
        QColor(255, 255, 255,  30),
        QColor(255, 255, 255, 110),
        QColor(255, 255, 255,  70),

        QColor( 24,  24,  24, 190),
        QColor( 70,  70,  70, 255),
        QColor(215, 215, 215, 255),
        QColor(255, 255, 255, 255),
        QColor( 40,  40,  40, 220),
        QColor( 56,  56,  56, 255),
        QColor( 64,  64,  64, 255),
        QColor(120, 150, 255, 255),
        QColor(120, 150, 255,  60),
        QColor(122, 162, 247, 255),
        QColor( 32,  32,  32, 255),
        QColor(122, 162, 247, 255),
        QColor(140, 140, 140, 255),
        QColor(  0,   0,   0, 127),
        QColor(255, 255, 255, 255),
        QColor(120, 150, 255, 255),
        QColor(120, 150, 255,  60),
        QColor( 32,  32,  32, 240),
        QColor( 52,  52,  52, 255),
        QColor( 90,  90,  90, 255),
        QColor( 70,  80, 110, 255),

        QColor( 24,  24,  24, 255),
        QColor( 44,  44,  44, 255),
        QColor( 38,  52,  80, 255),
        QColor(190, 190, 190, 255),
        QColor(240, 240, 240, 255),
        QColor(122, 162, 247, 255),
        QColor( 50,  50,  50, 255),
        QColor( 38,  38,  38, 255),
        QColor( 44,  44,  44, 255),
        QColor( 38,  38,  38, 255),
        QColor(255, 255, 255,  60),
        QColor(255, 255, 255, 120),

        QColor(255, 255, 255, 100),
        QColor(200, 200, 255, 120),
        QColor(255, 255, 255, 255),
        QColor(255, 255, 255, 220),
        QColor(255, 255, 255, 120),

        QColor( 44,  44,  44, 255),
        QColor(160, 160, 160, 255),
        QColor(230, 230, 230, 255),
        QColor(255, 255, 255,  20),
        QColor(255, 255, 255, 220),
        QColor(255, 255, 255,  40),

        QColor( 38,  38,  38, 255),
        QColor( 38,  38,  38, 128),
        QColor(255, 255, 255,  30),
        QColor(255, 255, 255,  80),
        QColor(255, 255, 255, 100),
        QColor(255, 255, 255,  70),
        QColor(120, 160, 210, 120),
        QColor(120, 160, 210,  40),
        QColor(120, 175, 120,  60),
        QColor(255, 170,  40, 255),
        QColor(195, 165, 245,  55),
        QColor(195, 165, 245,  55),
        QColor( 80, 200, 210,  50),
        QColor(255, 255, 255,  25),
        QColor(255,  90,  90, 255),
        QColor(230, 130, 210, 185),
        QColor(185, 225,  70, 220),
        QColor(255, 255, 255, 160),

        QColor( 44,  44,  44, 255),
        QColor( 64,  64,  64, 255),
        QColor(230, 230, 230, 255),
        QColor(230, 230, 230, 255),

        QColor( 64,  64,  64, 255),
        QColor( 48,  48,  48, 255),
        QColor( 96,  96,  96, 255),
        QColor( 88,  88,  88, 255),

        QColor( 32,  32,  32, 255),

        QColor( 44,  44,  44, 255),
        QColor( 44,  44,  44, 160),
        QColor( 90,  90,  90, 255),
        QColor(230, 230, 230, 255),

        QColor( 32,  32,  32, 255),
        QColor( 25,  25,  25, 255),
        QColor(230, 230, 230, 255),
        QColor(160, 160, 160, 255),
        QColor( 58,  58,  58, 255),
        QColor(122, 162, 247, 255),
        QColor( 25,  25,  25, 255),
        QColor( 42,  42,  42, 255),
        QColor( 48,  48,  48, 255),
        QColor(208,  74,  74, 255),
        QColor(230, 230, 230, 255),
        QColor( 25,  25,  25, 255),
    };

    static_assert(sizeof(DarkPalette) / sizeof(DarkPalette[0]) == Theme::RoleCount,
                  "the dark palette and the 'Role' enum have drifted apart.");

    Theme::Scheme g_Scheme = Theme::Light;
    const QColor *g_Palette = LightPalette;
    QHash<QString, QPixmap> g_Pixmaps;

    const struct { const char *name; Theme::Role role; } PageVariables[] = {
        {"--bg",         Theme::VanillaPageBackground},
        {"--bg-sunken",  Theme::VanillaPageBackgroundSunken},
        {"--fg",         Theme::VanillaPageText},
        {"--fg-dim",     Theme::VanillaPageTextDim},
        {"--line",       Theme::VanillaPageBorder},
        {"--accent",     Theme::VanillaPageAccent},
        {"--accent-fg",  Theme::VanillaPageAccentText},
        {"--field-bg",   Theme::VanillaPageFieldBackground},
        {"--raised",     Theme::VanillaPageRaised},
        {"--invalid",    Theme::VanillaPageInvalidBorder},
        {"--toast-bg",   Theme::VanillaPageToastBackground},
        {"--toast-fg",   Theme::VanillaPageToastText},
    };

    QByteArray CssColor(const QColor &color){
        if(color.alpha() == 255)
            return QStringLiteral("#%1%2%3")
                .arg(color.red(),   2, 16, QLatin1Char('0'))
                .arg(color.green(), 2, 16, QLatin1Char('0'))
                .arg(color.blue(),  2, 16, QLatin1Char('0')).toLatin1();
        return QStringLiteral("rgb(%1 %2 %3 / %4)")
            .arg(color.red()).arg(color.green()).arg(color.blue())
            .arg(color.alphaF(), 0, 'f', 3).toLatin1();
    }

    QByteArray CssBlock(Theme::Scheme scheme, const QByteArray &indent){
        QByteArray block;
        for(const auto &variable : PageVariables){
            block += indent + variable.name + ": "
                   + CssColor(Theme::Color(scheme, variable.role)) + ";\n";
        }
        return block;
    }

    Theme::Scheme DesktopScheme(){
        if(QStyleHints *hints = QGuiApplication::styleHints())
            return hints->colorScheme() == Qt::ColorScheme::Dark
                ? Theme::Dark : Theme::Light;
        return Theme::Light;
    }
}

namespace Theme {

Scheme CurrentScheme(){
    return g_Scheme;
}

bool IsDark(){
    return g_Scheme == Dark;
}

bool SetScheme(Scheme scheme){
    if(scheme == g_Scheme) return false;
    g_Scheme = scheme;
    g_Palette = scheme == Dark ? DarkPalette : LightPalette;
    g_Pixmaps.clear();
    return true;
}

bool ApplyScheme(const QString &setting){
    const QString value = setting.trimmed().toLower();
    const bool dark  = value == QStringLiteral("dark");
    const bool light = value == QStringLiteral("light");

    if(QStyleHints *hints = QGuiApplication::styleHints()){
        if(dark)       hints->setColorScheme(Qt::ColorScheme::Dark);
        else if(light) hints->setColorScheme(Qt::ColorScheme::Light);
        else           hints->unsetColorScheme();
    }

    return SetScheme(dark ? Dark : light ? Light : DesktopScheme());
}

QColor Color(Role role){
    if(role < 0 || role >= RoleCount) return QColor();
    return g_Palette[role];
}

QColor Color(Role role, int alpha){
    QColor color = Color(role);
    color.setAlpha(alpha);
    return color;
}

QColor Color(Scheme scheme, Role role){
    if(role < 0 || role >= RoleCount) return QColor();
    return (scheme == Dark ? DarkPalette : LightPalette)[role];
}

QString StyleSheetColor(Role role){
    return Color(role).name(QColor::HexRgb);
}

QPalette PanelPalette(const QPalette &base){
    QPalette palette = base;
    palette.setColor(QPalette::Window,     Color(PreviewBackground));
    palette.setColor(QPalette::WindowText, Color(PreviewText));
    palette.setColor(QPalette::Base,       Color(PreviewBackground));
    palette.setColor(QPalette::Text,       Color(PreviewText));
    palette.setColor(QPalette::Button,     Color(PreviewBackground));
    palette.setColor(QPalette::ButtonText, Color(PreviewText));
    palette.setColor(QPalette::Accent,          Color(VanillaPageAccent));
    palette.setColor(QPalette::Highlight,       Color(VanillaPageAccent));
    palette.setColor(QPalette::HighlightedText, Color(VanillaPageAccentText));
    return palette;
}

QByteArray PageFontVariables(){
    const QByteArray ui = QFontDatabase::systemFont(QFontDatabase::GeneralFont).family().toUtf8();

    return QByteArrayLiteral(":root {\n")
         + QByteArrayLiteral("    --font-family: \"") + ui
         + QByteArrayLiteral("\", system-ui, sans-serif;\n")
         + QByteArrayLiteral("    --font-mono: ") + MONOSPACE_FAMILIES.toUtf8()
         + QByteArrayLiteral(";\n")
         + QByteArrayLiteral("}\n\n");
}

QByteArray PageMetricVariables(){
    const struct { const char *name; int px; } metrics[] = {
        {"--radius-small", CHIP_CORNER_RADIUS},
        {"--radius",       PAGE_FIELD_CORNER_RADIUS},
        {"--radius-pill",  PAGE_PILL_CORNER_RADIUS},
    };

    QByteArray css = QByteArrayLiteral(":root {\n");
    for(const auto &metric : metrics){
        css += QByteArrayLiteral("    ") + metric.name + QByteArrayLiteral(": ")
             + QByteArray::number(metric.px) + QByteArrayLiteral("px;\n");
    }
    css += QByteArrayLiteral("}\n\n");
    return css;
}

QByteArray PageVariables(){
    return PageColorVariables() + PageFontVariables() + PageMetricVariables();
}

QByteArray PageColorVariables(){
    QByteArray css = QByteArrayLiteral(":root {\n    color-scheme: light dark;\n\n");
    css += CssBlock(Light, QByteArrayLiteral("    "));
    css += QByteArrayLiteral("}\n\n@media (prefers-color-scheme: dark) {\n    :root {\n");
    css += CssBlock(Dark, QByteArrayLiteral("        "));
    css += QByteArrayLiteral("    }\n}\n\n");
    return css;
}

QPixmap Ink(const QPixmap &pixmap, Role role){
    if(!IsDark() || pixmap.isNull()) return pixmap;
    return Fill(pixmap, role);
}

QPixmap Fill(const QPixmap &pixmap, Role role){
    if(pixmap.isNull()) return pixmap;

    QPixmap tinted = pixmap;
    QPainter painter(&tinted);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(tinted.rect(), Color(role));
    painter.end();
    return tinted;
}

const QPixmap &Pixmap(const QString &path, Role role){
    const QString key = QStringLiteral("%1#%2").arg(path).arg(static_cast<int>(role));

    QHash<QString, QPixmap>::const_iterator it = g_Pixmaps.constFind(key);
    if(it != g_Pixmaps.constEnd()) return it.value();

    QPixmap pixmap(path);
    const QSize size = DeviceScale::PrimarySize(pixmap.size());
    if(!pixmap.isNull() && size != pixmap.size()){
        const int dot = path.lastIndexOf(QLatin1Char('.'));
        if(dot >= 0){
            const QPixmap twice(path.left(dot) + QStringLiteral("@2x") + path.mid(dot));
            if(!twice.isNull())
                pixmap = twice.scaled(size, Qt::IgnoreAspectRatio,
                                      Qt::SmoothTransformation);
        }
    }
    return *g_Pixmaps.insert(key, Ink(pixmap, role));
}

QIcon Icon(const QString &path){
    QIcon icon(path);
    const int dot = path.lastIndexOf(QLatin1Char('.'));
    if(dot >= 0){
        const QString twice = path.left(dot) + QStringLiteral("@2x") + path.mid(dot);
        if(QFile::exists(twice)) icon.addFile(twice);
    }
    return icon;
}

void DrawPinnedMark(QPainter *painter, const QRectF &rect, qreal side){
    side = qMin(side, qMin(rect.width(), rect.height()));
    const QPointF corner = rect.topLeft();
    const QPointF ear[] = { corner, corner + QPointF(side, 0), corner + QPointF(0, side) };
    painter->save();
    painter->setBrush(Brush(BarTabCurrentAccent));
    painter->setPen(Qt::NoPen);
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->drawPolygon(ear, 3);
    painter->restore();
}

void TileGrid(const QSizeF &frame, const QSizeF &least, int &columns, int &lines){
    columns = qMax(1, static_cast<int>(frame.width()  / qMax<qreal>(1.0, least.width())));
    lines   = qMax(1, static_cast<int>(frame.height() / qMax<qreal>(1.0, least.height())));
}

bool IsNoIcon(const QIcon &icon){
    if(icon.isNull()) return true;
    const QList<QSize> sizes = icon.availableSizes();
    return !sizes.isEmpty() && sizes.first().width() <= 2;
}

const QIcon &NodeMark(bool isDirectory, bool loaded, bool foldable, bool folded, bool lightInk){
    static const QIcon blank     = Icon(QStringLiteral(":/resources/blank.png"));
    static const QIcon page      = Icon(QStringLiteral(":/resources/page.png"));
    static const QIcon folder    = Icon(QStringLiteral(":/resources/folder.png"));
    static const QIcon shut      = Icon(QStringLiteral(":/resources/folded.png"));
    static const QIcon open      = Icon(QStringLiteral(":/resources/unfolded.png"));
    static const QIcon blankw    = Icon(QStringLiteral(":/resources/blankw.png"));
    static const QIcon pagew     = Icon(QStringLiteral(":/resources/pagew.png"));
    static const QIcon folderw   = Icon(QStringLiteral(":/resources/folderw.png"));
    static const QIcon shutw     = Icon(QStringLiteral(":/resources/foldedw.png"));
    static const QIcon openw     = Icon(QStringLiteral(":/resources/unfoldedw.png"));

    if(!isDirectory) return loaded ? (lightInk ? pagew : page) : (lightInk ? blankw : blank);
    if(!foldable) return lightInk ? folderw : folder;
    return folded ? (lightInk ? shutw : shut) : (lightInk ? openw : open);
}

QRectF TileRect(const QRectF &cell, int columns, int lines, int count, int index){
    const int room = columns * lines;
    if(count > 0 && count < columns) columns = count;
    const qreal w = floor(cell.width() / columns);
    const qreal h = floor(cell.height() / lines);
    const qreal middle = count < room ? floor((lines - (count + columns - 1) / columns) * h / 2.0) : 0.0;
    return QRectF(cell.left() + (index % columns) * w, cell.top() + middle + (index / columns) * h, w, h);
}

void DrawEmptyThumbnail(QPainter *painter, const QRectF &rect,
                        Role fill, Role text, bool isDirectory,
                        const QRectF &captionRect){
    if(!painter || !rect.isValid()) return;

    painter->save();

    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setPen(Qt::NoPen);
    painter->setBrush(Brush(fill));
    painter->drawRect(rect);

    const QString caption = isDirectory
        ? QCoreApplication::translate("Theme", "Directory")
        : QCoreApplication::translate("Theme", "No image");

    painter->setFont(DefaultFont());

    const QRectF where = captionRect.isValid() ? captionRect : rect;
    const QFontMetricsF metrics(painter->font());
    const qreal margin = metrics.height() / 2.0;
    if(metrics.horizontalAdvance(caption) + margin * 2.0 <= where.width() &&
       metrics.height() <= where.height()){

        painter->setBrush(Qt::NoBrush);
        painter->setPen(Pen(text));
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->drawText(where, Qt::AlignCenter, caption);
    }

    painter->restore();
}

void DrawBarHandle(QPainter *painter, const QRect &handle,
                   Qt::Orientation bar, int thickness, int length){
    if(!painter || !handle.isValid()) return;

    const bool upright = bar == Qt::Horizontal;
    const int along  = upright ? handle.height() : handle.width();
    const int across = upright ? handle.width()  : handle.height();
    const int l = qMin(length, along);
    const int t = qMin(thickness, across);
    if(l <= 0 || t <= 0) return;

    const QSize size = upright ? QSize(t, l) : QSize(l, t);
    const QPointF centre = QRectF(handle).center();
    const QRect pill(upright ? handle.left() : qRound(centre.x() - size.width() / 2.0),
                     upright ? qRound(centre.y() - size.height() / 2.0) : handle.top(),
                     size.width(), size.height());

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(Brush(BarScrollerHandle));
    painter->drawRoundedRect(pill, t / 2.0, t / 2.0);
    painter->restore();
}

}
