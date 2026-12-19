#include "switch.hpp"

#include <QtTest>
#include <QImage>
#include <QPainter>
#include <QIconEngine>

#include "theme.hpp"

#include "testsupport.hpp"

class tst_theme : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void aTileGridTakesWhatTheLeastTileLeavesRoomFor_data();
    void aTileGridTakesWhatTheLeastTileLeavesRoomFor();
    void aTileRectIsTheSameRuleForTheBarAndTheOverview_data();
    void aTileRectIsTheSameRuleForTheBarAndTheOverview();
    void aTileRectIsWholePixels();
    void aMissingIconIsNoneOrAPlaceholder();

    void lightColorsAreTheOnesTheCallSitesUsedToHold();
    void lightColorsAreTheOnesTheCallSitesUsedToHold_data();

    void darkColorsAreTheOnesTheDarkPaletteMeans();
    void darkColorsAreTheOnesTheDarkPaletteMeans_data();

    void everyRoleHasAValue();
    void everyRoleHasAValue_data();

    void schemeSurvivesThePropertiesThatMatter();

    void applySchemeReadsTheSetting();
    void applySchemeReadsTheSetting_data();
    void applySchemeOnlyReportsARealChange();

    void alphaOverloadKeepsTheColorAndReplacesTheAlpha();
    void panelPaletteCarriesThePanelsSurfaceAndInk();
    void brushAndPenCarryTheColor();
    void anOutOfRangeRoleIsInvalidRatherThanACrash();

    void inkLeavesTheLightPaletteAlone();
    void inkRepaintsForTheDarkPalette();
    void fillRepaintsForEitherPalette();
    void pixmapCacheFollowsTheScheme();

    void emptyThumbnailFillsTheBoxAndSaysWhichKindItIs();
    void emptyThumbnailLeavesOutACaptionThatWouldNotFit();

    void barHandleIsAShortBarAcrossTheBar();
    void barHandleIsCutDownToTheRoomItHas();
    void barHandleRoundsTheWayTheIconsRound();
};

namespace {

    int InkPixels(const QImage &image, const QColor &fill){
        int n = 0;
        for(int y = 0; y < image.height(); y++)
            for(int x = 0; x < image.width(); x++)
                if(image.pixelColor(x, y) != fill) n++;
        return n;
    }

    QRect InkBounds(const QImage &image, const QColor &fill){
        QRect box;
        for(int y = 0; y < image.height(); y++)
            for(int x = 0; x < image.width(); x++)
                if(image.pixelColor(x, y) != fill)
                    box = box.isNull() ? QRect(x, y, 1, 1) : box.united(QRect(x, y, 1, 1));
        return box;
    }

    QImage HandleDrawn(const QRect &handle, Qt::Orientation bar, int thickness, int length){
        QImage image(60, 60, QImage::Format_ARGB32);
        image.fill(Qt::magenta);
        QPainter painter(&image);
        Theme::DrawBarHandle(&painter, handle, bar, thickness, length);
        return image;
    }

    QImage Drawn(const QSize &size, Theme::Role fill, bool isDirectory){
        QImage image(size, QImage::Format_ARGB32);
        image.fill(Qt::magenta);
        QPainter painter(&image);
        Theme::DrawEmptyThumbnail(&painter, QRectF(QPointF(), QSizeF(size)),
                                  fill, Theme::FlatText, isDirectory);
        return image;
    }
}

void tst_theme::initTestCase(){
    TestSupport::SilenceDebugOutput();
}

void tst_theme::init(){
    Theme::ApplyScheme(QStringLiteral("light"));
}

void tst_theme::lightColorsAreTheOnesTheCallSitesUsedToHold_data(){
    QTest::addColumn<int>("role");
    QTest::addColumn<QColor>("expected");

#define ROW(role, r, g, b, a) \
    QTest::newRow(#role) << static_cast<int>(Theme::role) << QColor(r, g, b, a)

    ROW(Transparent,                          0,   0,   0,   0);
    ROW(TransparentWhite,                   255, 255, 255,   0);

    ROW(BarBackground,                      240, 240, 240, 255);
    ROW(BarBackgroundGhost,                 240, 240, 240,   1);
    ROW(BarBackgroundTranslucent,           240, 240, 240, 128);
    ROW(BarBorder,                          150, 150, 150, 255);
    ROW(BarButtonHovered,                   180, 180, 180, 255);
    ROW(BarButtonPressed,                   150, 150, 150, 255);
    ROW(BarButtonBackdrop,                  210, 210, 210, 255);
    ROW(BarIcon,                              0,   0,   0, 255);
    ROW(BarScrollFade,                      240, 240, 240, 255);
    ROW(BarScrollFadeHovered,               210, 210, 210, 255);
    ROW(BarScrollFadePressed,               128, 128, 128, 255);
    ROW(BarScrollerHandle,                    0,   0,   0,  50);
    ROW(BarInsertMarker,                      0,   0,   0,  48);
    ROW(BarTitleText,                         0,   0,   0, 255);
    ROW(BarTitleTextContrast,               255, 255, 255, 255);
    ROW(BarIconBackdrop,                    255, 255, 255, 255);
    ROW(BarPlaceholderDirectory,            217, 217, 217, 255);
    ROW(BarPlaceholderPage,                 225, 225, 225, 255);
    ROW(BarPlaceholderText,                 100, 100, 100, 255);
    ROW(BarTabTranslucent,                  255, 255, 255, 185);
    ROW(BarTabTranslucentHovered,           255, 255, 255, 215);
    ROW(BarTabTranslucentFocused,             0,   0,   0, 175);
    ROW(BarTabTranslucentFocusedHovered,      0,   0,   0, 205);
    ROW(BarTabHoverOverlay,                   0,   0,   0,  20);
    ROW(BarTabHoverOverlayTranslucent,        0,   0,   0,  10);
    ROW(BarTabHoverOverlayTranslucentFocused, 255, 255, 255, 50);
    ROW(BarTabCurrentBackground,             224, 237, 255, 255);
    ROW(BarTabCurrentAccent,                  42,  99, 208, 255);

    ROW(TitleBarButtonHovered,                0,   0,   0,  20);
    ROW(TitleBarText,                         0,   0,   0, 255);
    ROW(TitleBarCloseHovered,                 196,  43,  28, 255);
    ROW(TitleBarCloseText,                    255, 255, 255, 255);
    ROW(WindowEdgeGhost,                      0,   0,   0,   1);
    ROW(WindowEdgeLine,                       0,   0,   0, 255);
    ROW(MenuCard,                             0,   0,   0,  10);

    ROW(GlassOverlayBackground,               0,   0,   0, 170);
    ROW(GlassThumbLoaded,                   255, 255, 200,  44);
    ROW(GlassThumbPrimary,  42,  99, 208,  77);
    ROW(GlassThumbHovered,                  255, 255, 255,  77);
    ROW(GlassThumbSelected,                 255, 200, 220, 170);
    ROW(GlassSpotLightHovered,              255, 255, 255,  77);
    ROW(GlassSpotLightHoveredEdge,          255, 255, 255,  50);
    ROW(GlassBorder,                        255, 255, 255, 255);
    ROW(GlassText,                          255, 255, 255, 255);
    ROW(GlassPlaceholderDirectory,           72,  72,  72, 150);
    ROW(GlassPlaceholderPage,                80,  80,  80, 150);
    ROW(GlassInPlaceBackground,               0,   0,   0, 128);
    ROW(GlassAccessKeyChip,                   0,   0,   0, 100);
    ROW(GlassAccessKeyText,                 255, 255, 255, 200);
    ROW(GlassAccessKeyInfoBackground,         0,   0,   0, 100);
    ROW(GlassAccessKeyInfoText,             255, 255, 255, 200);
    ROW(GlassSelectRectBorder,              255, 255, 255, 255);
    ROW(GlassSelectRectFill,                255, 255, 255,  50);
    ROW(GlassHeaderBackground,                0,   0,   0, 215);
    ROW(GlassHeaderButton,                  255, 255, 255,  30);
    ROW(GlassHeaderButtonBorder,            255, 255, 255, 110);
    ROW(GlassHeaderButtonHovered,           255, 255, 255,  70);

    ROW(FlatOverlayBackground,              255, 255, 255, 170);
    ROW(FlatBorder,                         255, 255, 255, 255);
    ROW(FlatText,                           100, 100, 100, 255);
    ROW(FlatTextStrong,                       0,   0,   0, 255);
    ROW(FlatTitleBackground,                255, 255, 255, 200);
    ROW(FlatPlaceholderDirectory,           217, 217, 217, 255);
    ROW(FlatPlaceholderPage,                225, 225, 225, 255);
    ROW(FlatSelectedBorder,                 100, 100, 255, 255);
    ROW(FlatSelectedFill,                   100, 100, 255,  50);
    ROW(FlatPrimaryBorder,  42,  99, 208, 255);
    ROW(FlatAccessKeyChip,                  255, 255, 255, 255);
    ROW(FlatShadowPrimary,  42,  99, 208, 255);
    ROW(FlatShadow,                         120, 120, 120, 255);
    ROW(FlatShadowSoft,                       0,   0,   0, 127);
    ROW(FlatShadowLight,                    255, 255, 255, 255);
    ROW(FlatSelectRectBorder,               100, 100, 255, 255);
    ROW(FlatSelectRectFill,                 100, 100, 255,  50);
    ROW(FlatHeaderBackground,               245, 245, 245, 240);
    ROW(FlatHeaderButton,                   255, 255, 255, 255);
    ROW(FlatHeaderButtonBorder,             200, 200, 200, 255);
    ROW(FlatHeaderButtonHovered,            225, 232, 255, 255);

    ROW(GadgetsScrollIndicator,             255, 255, 255, 100);
    ROW(GadgetsScrollIndicatorSelected,     200, 200, 255, 100);
    ROW(GadgetsScrollIndicatorBorder,       255, 255, 255, 255);
    ROW(GadgetsAccessKeyLabelText,          255, 255, 255, 200);
    ROW(GadgetsAccessKeyLabelBorder,        255, 255, 255, 100);

    ROW(NotifierBackground,                 250, 250, 250, 255);
    ROW(NotifierText,                       102, 102, 102, 255);
    ROW(NotifierTextStrong,                  28,  28,  28, 255);
    ROW(NotifierScrollBorder,                 0,   0,   0,  30);
    ROW(NotifierScrollMarker,                 0,   0,   0, 200);
    ROW(NotifierScrollLine,                   0,   0,   0,  35);

    ROW(MiniMapBackground,                  245, 245, 245, 255);
    ROW(MiniMapBackgroundTranslucent,       245, 245, 245, 128);

    ROW(ReceiverBackground,                 250, 250, 250, 255);
    ROW(ReceiverBackgroundContrast,         232, 232, 232, 255);
    ROW(ReceiverText,                        28,  28,  28, 255);
    ROW(ReceiverTextContrast,                28,  28,  28, 255);

    ROW(LineEditBackgroundActive,           255, 255, 255, 255);
    ROW(LineEditBorder,                     240, 240, 240, 255);
    ROW(LineEditBorderActive,               192, 192, 192, 255);
    ROW(FieldButtonHovered,                 225, 225, 225, 255);

    ROW(PageBackground,                     255, 255, 255, 255);

    ROW(PreviewBackground,                  250, 250, 250, 255);
    ROW(PreviewBackgroundTranslucent,       250, 250, 250, 200);
    ROW(PreviewBorder,                      150, 150, 150, 255);
    ROW(PreviewText,                         28,  28,  28, 255);

    ROW(VanillaPageBackground,              255, 255, 255, 255);
    ROW(VanillaPageBackgroundSunken,        244, 244, 244, 255);
    ROW(VanillaPageText,                     28,  28,  28, 255);
    ROW(VanillaPageTextDim,                 102, 102, 102, 255);
    ROW(VanillaPageBorder,                  220, 220, 220, 255);
    ROW(VanillaPageAccent,                  42,  99, 208, 255);
    ROW(VanillaPageAccentText,              255, 255, 255, 255);
    ROW(VanillaPageFieldBackground,         255, 255, 255, 255);
    ROW(VanillaPageRaised,                  244, 244, 244, 255);
    ROW(VanillaPageInvalidBorder,           208,  74,  74, 255);
    ROW(VanillaPageToastBackground,          28,  28,  28, 255);
    ROW(VanillaPageToastText,               255, 255, 255, 255);

#undef ROW
}

void tst_theme::lightColorsAreTheOnesTheCallSitesUsedToHold(){
    QFETCH(int, role);
    QFETCH(QColor, expected);

    QCOMPARE(Theme::Color(static_cast<Theme::Role>(role)), expected);
}

void tst_theme::darkColorsAreTheOnesTheDarkPaletteMeans_data(){
    QTest::addColumn<int>("role");
    QTest::addColumn<QColor>("expected");

#define ROW(role, r, g, b, a) \
    QTest::newRow(#role) << static_cast<int>(Theme::role) << QColor(r, g, b, a)

    ROW(Transparent,                          0,   0,   0,   0);
    ROW(TransparentWhite,                   255, 255, 255,   0);

    ROW(BarBackground,                       32,  32,  32, 255);
    ROW(BarBackgroundGhost,                  32,  32,  32,   1);
    ROW(BarBackgroundTranslucent,            32,  32,  32, 128);
    ROW(BarBorder,                           70,  70,  70, 255);
    ROW(BarButtonHovered,                    58,  58,  58, 255);
    ROW(BarButtonPressed,                    80,  80,  80, 255);
    ROW(BarButtonBackdrop,                   96,  96,  96, 255);
    ROW(BarIcon,                            230, 230, 230, 255);
    ROW(BarScrollFade,                       32,  32,  32, 255);
    ROW(BarScrollFadeHovered,                58,  58,  58, 255);
    ROW(BarScrollFadePressed,                96,  96,  96, 255);
    ROW(BarScrollerHandle,                  255, 255, 255,  50);
    ROW(BarInsertMarker,                    255, 255, 255,  64);
    ROW(BarTitleText,                       230, 230, 230, 255);
    ROW(BarTitleTextContrast,                24,  24,  24, 255);
    ROW(BarIconBackdrop,                    255, 255, 255, 255);
    ROW(BarPlaceholderDirectory,             56,  56,  56, 255);
    ROW(BarPlaceholderPage,                  64,  64,  64, 255);
    ROW(BarPlaceholderText,                 170, 170, 170, 255);
    ROW(BarTabTranslucent,                   32,  32,  32, 185);
    ROW(BarTabTranslucentHovered,            56,  56,  56, 215);
    ROW(BarTabTranslucentFocused,           235, 235, 235, 175);
    ROW(BarTabTranslucentFocusedHovered,    255, 255, 255, 205);
    ROW(BarTabHoverOverlay,                 255, 255, 255,  20);
    ROW(BarTabHoverOverlayTranslucent,      255, 255, 255,  10);
    ROW(BarTabHoverOverlayTranslucentFocused, 0,   0,   0,  50);
    ROW(BarTabCurrentBackground,              38,  62,  89, 255);
    ROW(BarTabCurrentAccent,                 122, 162, 247, 255);

    ROW(TitleBarButtonHovered,              255, 255, 255,  24);
    ROW(TitleBarText,                       230, 230, 230, 255);
    ROW(TitleBarCloseHovered,               196,  43,  28, 255);
    ROW(TitleBarCloseText,                  255, 255, 255, 255);
    ROW(WindowEdgeGhost,                      0,   0,   0,   1);
    ROW(WindowEdgeLine,                     230, 230, 230, 255);
    ROW(MenuCard,                           255, 255, 255,  14);

    ROW(GlassOverlayBackground,               0,   0,   0, 190);
    ROW(GlassThumbLoaded,                   255, 255, 200,  44);
    ROW(GlassThumbPrimary, 122, 162, 247,  90);
    ROW(GlassThumbHovered,                  255, 255, 255,  60);
    ROW(GlassThumbSelected,                 255, 170, 200, 150);
    ROW(GlassSpotLightHovered,              255, 255, 255,  60);
    ROW(GlassSpotLightHoveredEdge,          255, 255, 255,  40);
    ROW(GlassBorder,                        255, 255, 255, 255);
    ROW(GlassText,                          240, 240, 240, 255);
    ROW(GlassPlaceholderDirectory,           56,  56,  56, 180);
    ROW(GlassPlaceholderPage,                64,  64,  64, 180);
    ROW(GlassInPlaceBackground,               0,   0,   0, 190);
    ROW(GlassAccessKeyChip,                   0,   0,   0, 140);
    ROW(GlassAccessKeyText,                 255, 255, 255, 220);
    ROW(GlassAccessKeyInfoBackground,         0,   0,   0, 140);
    ROW(GlassAccessKeyInfoText,             255, 255, 255, 220);
    ROW(GlassSelectRectBorder,              255, 255, 255, 255);
    ROW(GlassSelectRectFill,                255, 255, 255,  50);
    ROW(GlassHeaderBackground,                0,   0,   0, 225);
    ROW(GlassHeaderButton,                  255, 255, 255,  30);
    ROW(GlassHeaderButtonBorder,            255, 255, 255, 110);
    ROW(GlassHeaderButtonHovered,           255, 255, 255,  70);

    ROW(FlatOverlayBackground,               24,  24,  24, 190);
    ROW(FlatBorder,                          70,  70,  70, 255);
    ROW(FlatText,                           215, 215, 215, 255);
    ROW(FlatTextStrong,                     255, 255, 255, 255);
    ROW(FlatTitleBackground,                 40,  40,  40, 220);
    ROW(FlatPlaceholderDirectory,            56,  56,  56, 255);
    ROW(FlatPlaceholderPage,                 64,  64,  64, 255);
    ROW(FlatSelectedBorder,                 120, 150, 255, 255);
    ROW(FlatSelectedFill,                   120, 150, 255,  60);
    ROW(FlatPrimaryBorder, 122, 162, 247, 255);
    ROW(FlatAccessKeyChip,                   32,  32,  32, 255);
    ROW(FlatShadowPrimary, 122, 162, 247, 255);
    ROW(FlatShadow,                         140, 140, 140, 255);
    ROW(FlatShadowSoft,                       0,   0,   0, 127);
    ROW(FlatShadowLight,                    255, 255, 255, 255);
    ROW(FlatSelectRectBorder,               120, 150, 255, 255);
    ROW(FlatSelectRectFill,                 120, 150, 255,  60);
    ROW(FlatHeaderBackground,                32,  32,  32, 240);
    ROW(FlatHeaderButton,                    52,  52,  52, 255);
    ROW(FlatHeaderButtonBorder,              90,  90,  90, 255);
    ROW(FlatHeaderButtonHovered,             70,  80, 110, 255);

    ROW(GadgetsScrollIndicator,             255, 255, 255, 100);
    ROW(GadgetsScrollIndicatorSelected,     200, 200, 255, 120);
    ROW(GadgetsScrollIndicatorBorder,       255, 255, 255, 255);
    ROW(GadgetsAccessKeyLabelText,          255, 255, 255, 220);
    ROW(GadgetsAccessKeyLabelBorder,        255, 255, 255, 120);

    ROW(NotifierBackground,                  44,  44,  44, 255);
    ROW(NotifierText,                       160, 160, 160, 255);
    ROW(NotifierTextStrong,                 230, 230, 230, 255);
    ROW(NotifierScrollBorder,               255, 255, 255,  20);
    ROW(NotifierScrollMarker,               255, 255, 255, 220);
    ROW(NotifierScrollLine,                 255, 255, 255,  40);

    ROW(MiniMapBackground,                   38,  38,  38, 255);
    ROW(MiniMapBackgroundTranslucent,        38,  38,  38, 128);

    ROW(ReceiverBackground,                  44,  44,  44, 255);
    ROW(ReceiverBackgroundContrast,          64,  64,  64, 255);
    ROW(ReceiverText,                       230, 230, 230, 255);
    ROW(ReceiverTextContrast,               230, 230, 230, 255);

    ROW(LineEditBackgroundActive,            64,  64,  64, 255);
    ROW(LineEditBorder,                      48,  48,  48, 255);
    ROW(LineEditBorderActive,                96,  96,  96, 255);
    ROW(FieldButtonHovered,                  88,  88,  88, 255);

    ROW(PageBackground,                      32,  32,  32, 255);

    ROW(PreviewBackground,                   44,  44,  44, 255);
    ROW(PreviewBackgroundTranslucent,        44,  44,  44, 160);
    ROW(PreviewBorder,                       90,  90,  90, 255);
    ROW(PreviewText,                        230, 230, 230, 255);

    ROW(VanillaPageBackground,               32,  32,  32, 255);
    ROW(VanillaPageBackgroundSunken,         25,  25,  25, 255);
    ROW(VanillaPageText,                    230, 230, 230, 255);
    ROW(VanillaPageTextDim,                 160, 160, 160, 255);
    ROW(VanillaPageBorder,                   58,  58,  58, 255);
    ROW(VanillaPageAccent,                  122, 162, 247, 255);
    ROW(VanillaPageAccentText,               25,  25,  25, 255);
    ROW(VanillaPageFieldBackground,          42,  42,  42, 255);
    ROW(VanillaPageRaised,                   48,  48,  48, 255);
    ROW(VanillaPageInvalidBorder,           208,  74,  74, 255);
    ROW(VanillaPageToastBackground,         230, 230, 230, 255);
    ROW(VanillaPageToastText,                25,  25,  25, 255);

#undef ROW
}

void tst_theme::darkColorsAreTheOnesTheDarkPaletteMeans(){
    QFETCH(int, role);
    QFETCH(QColor, expected);

    Theme::ApplyScheme(QStringLiteral("dark"));
    QCOMPARE(Theme::Color(static_cast<Theme::Role>(role)), expected);
}

void tst_theme::everyRoleHasAValue_data(){
    QTest::addColumn<QString>("scheme");
    QTest::newRow("light") << QStringLiteral("light");
    QTest::newRow("dark")  << QStringLiteral("dark");
}

void tst_theme::everyRoleHasAValue(){
    QFETCH(QString, scheme);
    Theme::ApplyScheme(scheme);

    for(int i = 0; i < Theme::RoleCount; i++){
        const Theme::Role role = static_cast<Theme::Role>(i);
        const QColor color = Theme::Color(role);
        QVERIFY2(color.isValid(), qPrintable(QStringLiteral("role %1 has no colour").arg(i)));
        if(role != Theme::Transparent)
            QVERIFY2(color != QColor(0, 0, 0, 0),
                     qPrintable(QStringLiteral("role %1 is transparent black; a row is probably missing").arg(i)));
    }

    QCOMPARE(static_cast<int>(Theme::RoleCount), 150);
}

void tst_theme::schemeSurvivesThePropertiesThatMatter(){

    struct { Theme::Role role; const char *why; } lightInBothSchemes[] = {
        { Theme::BarIconBackdrop,           "the backdrop behind a favicon" },
    };

    const int readable = 160;

    for(unsigned i = 0; i < sizeof(lightInBothSchemes)/sizeof(lightInBothSchemes[0]); i++){
        const Theme::Role role = lightInBothSchemes[i].role;
        Theme::ApplyScheme(QStringLiteral("light"));
        const QColor light = Theme::Color(role);
        Theme::ApplyScheme(QStringLiteral("dark"));
        const QColor dark = Theme::Color(role);
        QVERIFY2(light.lightness() >= readable && dark.lightness() >= readable,
                 lightInBothSchemes[i].why);
    }

    struct { Theme::Role ink, surface; } contrasts[] = {
        { Theme::BarTitleText,     Theme::BarBackground },
        { Theme::BarPlaceholderText, Theme::BarPlaceholderPage },
        { Theme::FlatText,         Theme::FlatOverlayBackground },
        { Theme::FlatText,         Theme::FlatPlaceholderPage },
        { Theme::GlassText,        Theme::GlassOverlayBackground },
        { Theme::GlassText,        Theme::GlassPlaceholderPage },
        { Theme::ReceiverText,     Theme::ReceiverBackground },
        { Theme::PreviewText,      Theme::PreviewBackground },
        { Theme::NotifierText,     Theme::NotifierBackground },
        { Theme::TitleBarCloseText, Theme::TitleBarCloseHovered },
        { Theme::VanillaPageAccentText, Theme::VanillaPageAccent },
    };

    const QString schemes[] = { QStringLiteral("light"), QStringLiteral("dark") };
    for(int s = 0; s < 2; s++){
        Theme::ApplyScheme(schemes[s]);
        for(Theme::Role role : {Theme::BarTabCurrentAccent, Theme::GlassThumbPrimary,
                               Theme::FlatPrimaryBorder, Theme::FlatShadowPrimary,
                               Theme::PlainAccent}){
            QCOMPARE(Theme::Color(role).rgb(), Theme::Color(Theme::VanillaPageAccent).rgb());
        }
        const struct { Theme::Role chip, ground; } raised[] = {
            { Theme::BarButtonHovered,           Theme::BarBackground },
            { Theme::BarButtonPressed,           Theme::BarBackground },
            { Theme::VanillaPageRaised,          Theme::VanillaPageBackground },
            { Theme::ReceiverBackgroundContrast, Theme::ReceiverBackground },
            { Theme::FieldButtonHovered,         Theme::LineEditBackgroundActive },
        };
        for(const auto &pair : raised){
            const int chip = Theme::Color(pair.chip).lightness();
            const int ground = Theme::Color(pair.ground).lightness();
            QVERIFY2(s == 1 ? chip > ground : chip < ground,
                     qPrintable(QStringLiteral("%1: role %2 does not stand off role %3")
                                .arg(schemes[s]).arg(int(pair.chip)).arg(int(pair.ground))));
        }
        for(unsigned i = 0; i < sizeof(contrasts)/sizeof(contrasts[0]); i++){
            const int ink = Theme::Color(contrasts[i].ink).lightness();
            const int surface = Theme::Color(contrasts[i].surface).lightness();
            QVERIFY2(qAbs(ink - surface) > 60,
                     qPrintable(QStringLiteral("%1: role %2 on role %3 is only %4 apart")
                                .arg(schemes[s])
                                .arg(static_cast<int>(contrasts[i].ink))
                                .arg(static_cast<int>(contrasts[i].surface))
                                .arg(qAbs(ink - surface))));
        }
        const int frameAlpha = Theme::Color(Theme::MiniMapFrame).alpha();
        QVERIFY(frameAlpha > 0);
        QVERIFY(frameAlpha < Theme::Color(Theme::MiniMapMedia).alpha());
        const int controlAlpha = Theme::Color(Theme::MiniMapControl).alpha();
        QVERIFY(controlAlpha > frameAlpha);
        const int textAlpha = Theme::Color(Theme::MiniMapText).alpha();
        QVERIFY(controlAlpha * 10 >= textAlpha * 7);
        QVERIFY(controlAlpha * 4 <= textAlpha * 3);
        const QColor positioned =
            Theme::Color(Theme::MiniMapPositionedBackground);
        QVERIFY(positioned.alpha() > 0);
        QVERIFY(positioned.hsvHue() >= 90);
        QVERIFY(positioned.hsvHue() <= 170);
        QCOMPARE(Theme::Color(Theme::MiniMapCode),
                 Theme::Color(Theme::MiniMapTable));
        const QList<QColor> backdrops{
            Theme::Color(Theme::MiniMapTable),
            Theme::Color(Theme::MiniMapQuote), positioned};
        for(int i = 0; i < backdrops.size(); i++){
            QVERIFY(backdrops[i].alpha() > 0);
            QVERIFY(backdrops[i].alpha() < textAlpha);
            for(int j = i + 1; j < backdrops.size(); j++){
                const int apart = qAbs(backdrops[i].hsvHue() - backdrops[j].hsvHue());
                QVERIFY2(qMin(apart, 360 - apart) >= 30,
                         qPrintable(QStringLiteral("backdrops %1 and %2").arg(i).arg(j)));
            }
        }
        QVERIFY(Theme::Color(Theme::MiniMapFieldEmpty).alpha() > 0);
        QVERIFY(Theme::Color(Theme::MiniMapFieldEmpty).alpha() < controlAlpha);
        const QColor error = Theme::Color(Theme::MiniMapError);
        const QColor match = Theme::Color(Theme::MiniMapMatch);
        QCOMPARE(error.alpha(), match.alpha());
        const int errorHue = error.hsvHue();
        QVERIFY(errorHue <= 10 || errorHue >= 350);
        QVERIFY(qAbs(match.hsvHue() - (errorHue > 180 ? errorHue - 360 : errorHue)) >= 25);
        const QList<QColor> lines{
            Theme::Color(Theme::MiniMapFlex), Theme::Color(Theme::MiniMapGrid)};
        const QList<QColor> others{
            Theme::Color(Theme::MiniMapTable), Theme::Color(Theme::MiniMapQuote),
            positioned, match, error, Theme::Color(Theme::MiniMapMedia)};
        auto apart = [](const QColor &a, const QColor &b){
            const int d = qAbs(a.hsvHue() - b.hsvHue());
            return qMin(d, 360 - d);
        };
        QVERIFY(apart(lines[0], lines[1]) >= 60);
        for(int i = 0; i < lines.size(); i++){
            QVERIFY(lines[i].alpha() > textAlpha);
            for(int j = 0; j < others.size(); j++)
                QVERIFY2(apart(lines[i], others[j]) >= 30,
                         qPrintable(QStringLiteral("line %1 and colour %2").arg(i).arg(j)));
        }
        const QColor scroll = Theme::Color(Theme::MiniMapScroll);
        QCOMPARE(scroll.hsvSaturation(), 0);
        QCOMPARE(scroll.rgb(), Theme::Color(Theme::MiniMapText).rgb());
        QVERIFY(scroll.alpha() > textAlpha);
        const QColor opaque = Theme::Color(Theme::MiniMapBackground);
        const QColor translucent =
            Theme::Color(Theme::MiniMapBackgroundTranslucent);
        QCOMPARE(translucent.rgb(), opaque.rgb());
        QCOMPARE(translucent.alpha(),
                 Theme::Color(Theme::BarBackgroundTranslucent).alpha());
    }

    Theme::ApplyScheme(QStringLiteral("light"));
    QVERIFY(Theme::Color(Theme::BarBackground).lightness() > 180);
    QVERIFY(Theme::Color(Theme::BarIcon).lightness() < 80);
    QVERIFY(!Theme::IsDark());

    Theme::ApplyScheme(QStringLiteral("dark"));
    QVERIFY(Theme::Color(Theme::BarBackground).lightness() < 80);
    QVERIFY(Theme::Color(Theme::BarIcon).lightness() > 180);
    QVERIFY(Theme::IsDark());

    Theme::ApplyScheme(QStringLiteral("light"));
    QVERIFY(Theme::Color(Theme::BarButtonHovered).lightness()
            < Theme::Color(Theme::BarBackground).lightness());
    Theme::ApplyScheme(QStringLiteral("dark"));
    QVERIFY(Theme::Color(Theme::BarButtonHovered).lightness()
            > Theme::Color(Theme::BarBackground).lightness());
}

void tst_theme::applySchemeReadsTheSetting_data(){
    QTest::addColumn<QString>("setting");
    QTest::addColumn<int>("expected");

    QTest::newRow("light")  << QStringLiteral("light") << static_cast<int>(Theme::Light);
    QTest::newRow("dark")   << QStringLiteral("dark")  << static_cast<int>(Theme::Dark);
    QTest::newRow("Dark")   << QStringLiteral("Dark")  << static_cast<int>(Theme::Dark);
    QTest::newRow("padded") << QStringLiteral("  dark  ") << static_cast<int>(Theme::Dark);
}

void tst_theme::applySchemeReadsTheSetting(){
    QFETCH(QString, setting);
    QFETCH(int, expected);

    Theme::ApplyScheme(setting);
    QCOMPARE(static_cast<int>(Theme::CurrentScheme()), expected);
}

void tst_theme::applySchemeOnlyReportsARealChange(){
    QVERIFY(Theme::ApplyScheme(QStringLiteral("dark")));
    QVERIFY(!Theme::ApplyScheme(QStringLiteral("dark")));
    QVERIFY(Theme::ApplyScheme(QStringLiteral("light")));
    QVERIFY(!Theme::ApplyScheme(QStringLiteral("light")));

    Theme::ApplyScheme(QStringLiteral("nonsense"));
    QVERIFY(Theme::CurrentScheme() == Theme::Light ||
            Theme::CurrentScheme() == Theme::Dark);
}

void tst_theme::panelPaletteCarriesThePanelsSurfaceAndInk(){
    const Theme::Scheme before = Theme::CurrentScheme();
    QPalette base;
    base.setColor(QPalette::Window, QColor(1, 2, 3));
    base.setColor(QPalette::Highlight, QColor(4, 5, 6));
    base.setColor(QPalette::Link, QColor(4, 5, 6));
    base.setColor(QPalette::ButtonText, QColor(7, 8, 9));

    auto check = [&base](Theme::Scheme scheme){
        QVERIFY(Theme::SetScheme(scheme) || Theme::CurrentScheme() == scheme);
        const QPalette palette = Theme::PanelPalette(base);
        const QColor surface = Theme::Color(scheme, Theme::PreviewBackground);
        const QColor ink = Theme::Color(scheme, Theme::PreviewText);
        QCOMPARE(palette.color(QPalette::Window), surface);
        QCOMPARE(palette.color(QPalette::Base), surface);
        QCOMPARE(palette.color(QPalette::Button), surface);
        QCOMPARE(palette.color(QPalette::WindowText), ink);
        QCOMPARE(palette.color(QPalette::Text), ink);
        QCOMPARE(palette.color(QPalette::ButtonText), ink);
        const QColor accent = Theme::Color(scheme, Theme::VanillaPageAccent);
        const QColor onAccent = Theme::Color(scheme, Theme::VanillaPageAccentText);
        QCOMPARE(palette.color(QPalette::Accent), accent);
        QCOMPARE(palette.color(QPalette::Highlight), accent);
        QCOMPARE(palette.color(QPalette::HighlightedText), onAccent);
        QCOMPARE(palette.color(QPalette::Link), QColor(4, 5, 6));
    };
    check(Theme::Light);
    check(Theme::Dark);
    Theme::SetScheme(before);
}

void tst_theme::alphaOverloadKeepsTheColorAndReplacesTheAlpha(){
    const QColor base = Theme::Color(Theme::GlassThumbPrimary);
    const QColor faded = Theme::Color(Theme::GlassThumbPrimary, 0);

    QCOMPARE(faded.red(),   base.red());
    QCOMPARE(faded.green(), base.green());
    QCOMPARE(faded.blue(),  base.blue());
    QCOMPARE(faded.alpha(), 0);

    QCOMPARE(Theme::Color(Theme::BarBackground, 128), QColor(240, 240, 240, 128));
}

void tst_theme::brushAndPenCarryTheColor(){
    QCOMPARE(Theme::Brush(Theme::BarBackground).color(), QColor(240, 240, 240, 255));
    QCOMPARE(Theme::Pen(Theme::BarBorder).color(), QColor(150, 150, 150, 255));
    QCOMPARE(Theme::Brush(Theme::BarButtonHovered, 100).color(), QColor(180, 180, 180, 100));
    QCOMPARE(Theme::Pen(Theme::GlassText, 200).color(), QColor(255, 255, 255, 200));
}

void tst_theme::anOutOfRangeRoleIsInvalidRatherThanACrash(){
    QVERIFY(!Theme::Color(static_cast<Theme::Role>(-1)).isValid());
    QVERIFY(!Theme::Color(Theme::RoleCount).isValid());
}

namespace {
    QPixmap Glyph(){
        QImage image(2, 1, QImage::Format_ARGB32);
        image.setPixelColor(0, 0, QColor(40, 30, 20, 255));
        image.setPixelColor(1, 0, QColor(0, 0, 0, 0));
        return QPixmap::fromImage(image);
    }
}

void tst_theme::inkLeavesTheLightPaletteAlone(){
    const QImage before = Glyph().toImage();
    const QImage after = Theme::Ink(Glyph(), Theme::BarIcon).toImage();

    QCOMPARE(after.pixelColor(0, 0), before.pixelColor(0, 0));
    QCOMPARE(after.pixelColor(0, 0), QColor(40, 30, 20, 255));
}

void tst_theme::inkRepaintsForTheDarkPalette(){
    Theme::ApplyScheme(QStringLiteral("dark"));

    const QImage after = Theme::Ink(Glyph(), Theme::BarIcon).toImage();

    QCOMPARE(after.pixelColor(0, 0), Theme::Color(Theme::BarIcon));
    QCOMPARE(after.pixelColor(1, 0).alpha(), 0);
}

void tst_theme::fillRepaintsForEitherPalette(){
    const QImage light = Theme::Fill(Glyph(), Theme::PreviewBackground).toImage();
    QVERIFY(!Theme::IsDark());
    QCOMPARE(light.pixelColor(0, 0), Theme::Color(Theme::PreviewBackground));
    QVERIFY(light.pixelColor(0, 0) != QColor(40, 30, 20, 255));
    QCOMPARE(light.pixelColor(1, 0).alpha(), 0);

    Theme::ApplyScheme(QStringLiteral("dark"));
    const QImage dark = Theme::Fill(Glyph(), Theme::PreviewBackground).toImage();
    QCOMPARE(dark.pixelColor(0, 0), Theme::Color(Theme::PreviewBackground));
    QVERIFY(dark.pixelColor(0, 0) != light.pixelColor(0, 0));
    QCOMPARE(dark.pixelColor(1, 0).alpha(), 0);
}

void tst_theme::pixmapCacheFollowsTheScheme(){
    const QString path = QStringLiteral(":/does/not/exist.png");

    QVERIFY(Theme::Pixmap(path, Theme::BarIcon).isNull());

    Theme::ApplyScheme(QStringLiteral("dark"));
    QVERIFY(Theme::Pixmap(path, Theme::BarIcon).isNull());
    Theme::ApplyScheme(QStringLiteral("light"));

    const QPixmap &first = Theme::Pixmap(path, Theme::BarIcon);
    const QPixmap &second = Theme::Pixmap(path, Theme::BarIcon);
    QCOMPARE(&first, &second);
}

void tst_theme::emptyThumbnailFillsTheBoxAndSaysWhichKindItIs(){
    const QSize size(400, 300);

    const QImage page = Drawn(size, Theme::FlatPlaceholderPage, false);
    const QImage folder = Drawn(size, Theme::FlatPlaceholderDirectory, true);

    QCOMPARE(page.pixelColor(0, 0), Theme::Color(Theme::FlatPlaceholderPage));
    QCOMPARE(page.pixelColor(size.width() - 1, size.height() - 1),
             Theme::Color(Theme::FlatPlaceholderPage));
    QCOMPARE(folder.pixelColor(0, 0), Theme::Color(Theme::FlatPlaceholderDirectory));

    QVERIFY(InkPixels(page, Theme::Color(Theme::FlatPlaceholderPage)) > 0);
    QVERIFY(InkPixels(folder, Theme::Color(Theme::FlatPlaceholderDirectory)) > 0);

    QVERIFY(Drawn(size, Theme::FlatPlaceholderPage, true)
            != Drawn(size, Theme::FlatPlaceholderPage, false));
}

void tst_theme::emptyThumbnailLeavesOutACaptionThatWouldNotFit(){
    const QSize size(12, 8);
    const QImage image = Drawn(size, Theme::FlatPlaceholderPage, false);

    QCOMPARE(InkPixels(image, Theme::Color(Theme::FlatPlaceholderPage)), 0);
}

void tst_theme::barHandleIsAShortBarAcrossTheBar(){
    const QRect handle(10, 10, 40, 40);
    const int thickness = 3, length = 24;

    QRect ink = InkBounds(HandleDrawn(handle, Qt::Horizontal, thickness, length), Qt::magenta);
    QVERIFY(!ink.isNull());
    QVERIFY(handle.contains(ink));
    QCOMPARE(ink.width(), thickness);
    QCOMPARE(ink.height(), length);
    QCOMPARE(ink.left(), handle.left());
    QVERIFY(qAbs(ink.center().y() - handle.center().y()) <= 1);

    ink = InkBounds(HandleDrawn(handle, Qt::Vertical, thickness, length), Qt::magenta);
    QVERIFY(!ink.isNull());
    QVERIFY(handle.contains(ink));
    QCOMPARE(ink.width(), length);
    QCOMPARE(ink.height(), thickness);
    QCOMPARE(ink.top(), handle.top());
    QVERIFY(qAbs(ink.center().x() - handle.center().x()) <= 1);

    const QImage image = HandleDrawn(handle, Qt::Horizontal, thickness, length);
    QVERIFY(image.pixelColor(InkBounds(image, Qt::magenta).center()) != QColor(Qt::magenta));
}

void tst_theme::barHandleIsCutDownToTheRoomItHas(){
    const int thickness = 3, length = 24;

    QRect handle(10, 10, 8, 16);
    QRect ink = InkBounds(HandleDrawn(handle, Qt::Horizontal, thickness, length), Qt::magenta);
    QVERIFY(handle.contains(ink));
    QCOMPARE(ink.height(), handle.height());
    QCOMPARE(ink.width(), thickness);

    handle = QRect(10, 10, 40, 2);
    ink = InkBounds(HandleDrawn(handle, Qt::Vertical, thickness, length), Qt::magenta);
    QVERIFY(handle.contains(ink));
    QCOMPARE(ink.height(), handle.height());

    QVERIFY(InkBounds(HandleDrawn(QRect(), Qt::Horizontal, thickness, length), Qt::magenta).isNull());
}

void tst_theme::barHandleRoundsTheWayTheIconsRound(){
    const QRect handle(10, 0, 20, 40);
    const QRect ink = InkBounds(HandleDrawn(handle, Qt::Vertical, 3, 19), Qt::magenta);
    QCOMPARE(ink.left(), qRound(20.0 - 19 / 2.0));
    QCOMPARE(ink.width(), 19);
}

void tst_theme::aTileGridTakesWhatTheLeastTileLeavesRoomFor_data(){
    QTest::addColumn<QSizeF>("frame");
    QTest::addColumn<int>("columns");
    QTest::addColumn<int>("lines");
    QTest::newRow("a tab") << QSizeF(250, 96) << 6 << 3;
    QTest::newRow("just") << QSizeF(80, 64) << 2 << 2;
    QTest::newRow("short tab") << QSizeF(150, 28) << 3 << 1;
    QTest::newRow("narrower than one") << QSizeF(20, 10) << 1 << 1;
    QTest::newRow("nothing") << QSizeF(0, 0) << 1 << 1;
}

void tst_theme::aTileGridTakesWhatTheLeastTileLeavesRoomFor(){
    QFETCH(QSizeF, frame);
    QFETCH(int, columns);
    QFETCH(int, lines);
    int c = 0, l = 0;
    Theme::TileGrid(frame, QSizeF(40, 32), c, l);
    QCOMPARE(c, columns);
    QCOMPARE(l, lines);
}

void tst_theme::aTileRectIsTheSameRuleForTheBarAndTheOverview_data(){
    QTest::addColumn<int>("count");
    QTest::addColumn<int>("index");
    QTest::addColumn<QRectF>("rect");
    QTest::newRow("lone") << 1 << 0 << QRectF(10, 35, 120, 30);
    QTest::newRow("two") << 2 << 1 << QRectF(70, 35, 60, 30);
    QTest::newRow("four, the fourth") << 4 << 3 << QRectF(10, 50, 40, 30);
    QTest::newRow("three") << 3 << 2 << QRectF(90, 35, 40, 30);
    QTest::newRow("going on") << 6 << 1 << QRectF(50, 20, 40, 30);
    QTest::newRow("more than the room") << 9 << 0 << QRectF(10, 20, 40, 30);
}

void tst_theme::aTileRectIsTheSameRuleForTheBarAndTheOverview(){
    QFETCH(int, count);
    QFETCH(int, index);
    QFETCH(QRectF, rect);
    QCOMPARE(Theme::TileRect(QRectF(10, 20, 120, 60), 3, 2, count, index), rect);
}

void tst_theme::aTileRectIsWholePixels(){
    QCOMPARE(Theme::TileRect(QRectF(10, 20, 125, 61), 3, 2, 2, 1), QRectF(72, 35, 62, 30));
}

namespace {
class AnySizeEngine : public QIconEngine {
public:
    void paint(QPainter *, const QRect &, QIcon::Mode, QIcon::State) override {}
    QIconEngine *clone() const override { return new AnySizeEngine;}
};
QIcon Square(int side){
    QPixmap pixmap(side, side);
    pixmap.fill(Qt::red);
    return QIcon(pixmap);
}
}

void tst_theme::aMissingIconIsNoneOrAPlaceholder(){
    QVERIFY(Theme::IsNoIcon(QIcon()));
    QVERIFY(Theme::IsNoIcon(Square(1)));
    QVERIFY(Theme::IsNoIcon(Square(2)));
    QVERIFY(!Theme::IsNoIcon(Square(3)));
    QVERIFY(!Theme::IsNoIcon(Square(16)));
    const QIcon anySize(new AnySizeEngine);
    QVERIFY(anySize.availableSizes().isEmpty());
    QVERIFY(!Theme::IsNoIcon(anySize));
}

QTEST_MAIN(tst_theme)
#include "tst_theme.moc"
