#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QFileIconProvider>
#include <QTemporaryDir>
#include <atomic>
#include <memory>
#include <optional>
#include <thread>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QElapsedTimer>
#include <QPainter>
#include <QImage>
#include <QVariantAnimation>
#include <QGraphicsPixmapItem>
#include <QGraphicsSceneMouseEvent>

#include "application.hpp"
#include "lightnode.hpp"
#include "graphicstableview.hpp"
#include "gadgets.hpp"
#include "localview.hpp"
#include "dialog.hpp"
#include "treebank.hpp"
#include <QMenu>
#include "gadgetsstyle.hpp"
#include "thumbnail.hpp"
#include "nodetitle.hpp"

#include "testsupport.hpp"

namespace {

class Booting {
public:
    Booting(){ Node::SetBooting(true);}
    ~Booting(){ Node::SetBooting(false);}
};

const int   NODES = 1000;
const QSize SCREEN = QSize(1920, 1080);

const int    FRAMES = 20;
const double FLOOR_FPS = 20.0;

const QDateTime &Created(){
    static const QDateTime date =
        QDateTime::fromString(QStringLiteral("20260101120000"), NODE_DATETIME_FORMAT);
    return date;
}

QImage Snapshot(int seed){
    QImage image(200, 150, QImage::Format_ARGB32_Premultiplied);
    for(int y = 0; y < image.height(); y++){
        QRgb *line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for(int x = 0; x < image.width(); x++)
            line[x] = qRgb((x * 3 + seed) & 255, (y * 5 + seed) & 255, (x + y) & 255);
    }
    return image;
}

ViewNode *MakeDirectory(int count){
    ViewNode *root = new ViewNode();
    Booting booting;
    ViewNode *folder = root->MakeChild();
    folder->SetTitle(QStringLiteral("directory"));
    folder->SetCreateDate(Created());
    folder->SetLastUpdateDate(Created());
    folder->SetLastAccessDate(Created().addSecs(1));
    for(int i = 0; i < count; i++){
        ViewNode *tab = folder->MakeChild();
        tab->SetHoldView(true);
        tab->SetTitle(QStringLiteral("node %1").arg(i));
        tab->SetUrl(QUrl(QStringLiteral("https://example.com/page%1").arg(i)));
        tab->SetCreateDate(Created());
        tab->SetLastUpdateDate(Created());
        tab->SetLastAccessDate(Created().addSecs(1));
        tab->SetImage(Snapshot(i), false);
    }
    return root;
}

void UseStyle(const QString &name){
    Application::GlobalSettings()[QStringLiteral("gadgets/@Style")] = name;
    GraphicsTableView::LoadSettings();
    Q_ASSERT(GraphicsTableView::GetStyle()->StyleName() == name);
}

}

class tst_gadgetsframe : public QObject {
    Q_OBJECT

private slots:
    void aPasteTakesTheSelectionOnlyWhenTheSettingSaysSo();
    void aPasteOnAnEmptyPlaceGoesWhereThePlaceIs();
    void theTableDrawsOnceWhenToldAndNotAgainUntilTold();
    void aClockStartedTwiceCountsEachFrameOnce();
    void applyCollectionSetting();
    void collectionSettingRebuildsVisibleNodes();
    void savedCollectionType_data();
    void savedCollectionType();
    void collectionMenuAndCycle();
    void styleSwitchRestoresOpacity();
    void foldAnimation_data();
    void foldAnimation();
    void unfoldingALargeDirectoryAnimatesOnlyTheScreen_data();
    void unfoldingALargeDirectoryAnimatesOnlyTheScreen();
    void foldedDirectoryGlyph_data();
    void foldedDirectoryGlyph();
    void cardsAnswerTheMouseOnlyWhereTheyAreDrawn_data();
    void cardsAnswerTheMouseOnlyWhereTheyAreDrawn();
    void closeButtonKeepsTheCardItHangsOn_data();
    void closeButtonKeepsTheCardItHangsOn();
    void pinningKeepsThePointerOnTheTab();
    void pinningSlidesTheCardFromItsPlace();
    void theFilterShowsTheTitlesItAsksFor_data();
    void theFilterShowsTheTitlesItAsksFor();
    void recursivePrimaryTracksTheDisplayedPage_data();
    void recursivePrimaryTracksTheDisplayedPage();
    void upADirectoryFromWhereTheChosenTabsAre();
    void aLocalFolderGoesUpAsFarAsTheTop();
    void aLocalViewOfItsOwnStaysOnDeactivate();
    void theBarClosesTheTabListButNotALocalFolder();
    void intoADirectoryFromWhereTheChosenTabsAre();
    void theTabListIsNotDrawnOnOpenGLThroughATranslucentWindow();
    void initTestCase();
    void theTableLetsGoOfEverythingAboutALeavingNode();
    void anInactiveTableLetsGoAsWell();
    void theTrashDeletesForGoodOnlyWhenTheUserSaysSo();
    void thePageIsDrawnBehindNodesButNotBehindAccessKeys();
    void theBackdropBlurSoftensAnEdgeAndNothingElse();
    void theVeilAndTheRestAreTheWholeBackground_data();
    void theVeilAndTheRestAreTheWholeBackground();
    void aScrollIsSteppedByItsOwnClockToTheEnd();
    void aFrameDrawnStepsTheScroll();
    void takingTheScrollBarStopsTheScroll();
    void eachKindOfNodeHasItsMark();
    void plainStyleIsTheDefault();
    void plainStyleShowsWhatIsBehindAThroughATranslucentWindow();
    void plainStyleHoldsAsManyCardsAsFlatStyle();
    void plainStyleCoversThePageOnlyBehindNodes();
    void pinnedCardsShareACellAndTheRestFollow();
    void aRunPastOneCellGoesOnAtTheTopOfTheNext();
    void aLoneTileCardTakesTheWholeWidth();
    void theLastTitleCanBeScrolledToPastPinnedCells();
    void aCardMovedToByKeyIsOnTheScreenWithItsTitle_data();
    void aCardMovedToByKeyIsOnTheScreenWithItsTitle();
    void plainStyleFillsTheBoxAndRoundsItsCorners();
    void plainStyleCutsALongTitleOnceWithAnEllipsis();
    void aFileIconIsDrawnWholeInTheMiddle_data();
    void aFileIconIsDrawnWholeInTheMiddle();
    void anIconIsHeldAsLargeAsTheCardsNeed();
    void aCollectionToldToStopLeavesTheCacheAlone();
    void aFolderLoadedBeforeItHasASizeGetsAllItsPictures();
    void aLineOnTheScreenInPartIsCollected();
    void aHiddenTableStopsCollecting();
    void theCardForFilesHoldsWhatIsSeenChosen();
    void filesAreMadeCopiedAndMovedByTheNameGiven();
    void plainStyleKeepsTheRingOnTheSmallestCard();
    void plainStyleCutsTheTitleOnceThroughAFold();
    void plainStyleCornersAreAtTheDevicesPixels();

    void aZoomCarriesTheCardsFromWhereTheyAreDrawn_data();
    void aZoomCarriesTheCardsFromWhereTheyAreDrawn();
    void aZoomOfTooManyCardsIsDoneAtOnce();
    void aDropDuringAZoomKeepsTheOtherCardsInOrder();
    void aZoomAskedForByTheZoomsMessageLeavesNothingBehind();
    void zoomingOutDoesNotDivideByZero_data();
    void zoomingOutDoesNotDivideByZero();
    void aScreenfulOfNodesHoldsTwentyFramesASecond_data();
    void aScreenfulOfNodesHoldsTwentyFramesASecond();
    void scrollingAScreenful_data();
    void scrollingAScreenful();
    void aChordOnACardIsTheMapsAndNothingElse();
    void nothingIsCollectedAfterTheEnd();

private:
    static QString KeptAbout(GraphicsTableView *table, const QSet<Node*> &going);

public:
    static bool SwapTranslucent(bool on){
        const bool before = Application::m_TransparentWindowEffective;
        Application::m_TransparentWindowEffective = on;
        return before;
    }
    static void StartScroll(GraphicsTableView *table, qreal to){
        table->m_ScrollAnimation->setEasingCurve(QEasingCurve::OutCubic);
        table->m_ScrollAnimation->setDuration(400);
        table->m_ScrollAnimation->setStartValue(table->m_CurrentScroll);
        table->m_ScrollAnimation->setEndValue(to);
        table->m_TargetScroll = to;
        table->m_ScrollAnimation->start();
        table->m_ScrollAnimation->setCurrentTime(16);
        table->PumpScrollAnimation();
    }
    static void StopScroll(GraphicsTableView *table){
        table->m_ScrollAnimation->stop();
    }
};

class TranslucentWindow {
public:
    explicit TranslucentWindow(bool on = true)
        : m_Before(tst_gadgetsframe::SwapTranslucent(on)) {}
    ~TranslucentWindow(){ tst_gadgetsframe::SwapTranslucent(m_Before);}
private:
    bool m_Before;
};

static const char TRANSLUCENT_ROW[] = "PlainStyle through a translucent window";

static void FrameStyleData(){
    QTest::addColumn<QString>("style");
    QTest::newRow("GlassStyle") << QStringLiteral("GlassStyle");
    QTest::newRow("FlatStyle")  << QStringLiteral("FlatStyle");
    QTest::newRow("PlainStyle") << QStringLiteral("PlainStyle");
    QTest::newRow(TRANSLUCENT_ROW) << QStringLiteral("PlainStyle");
}

static void StyleData(){
    QTest::addColumn<QString>("style");
    QTest::newRow("GlassStyle") << QStringLiteral("GlassStyle");
    QTest::newRow("FlatStyle")  << QStringLiteral("FlatStyle");
    QTest::newRow("PlainStyle") << QStringLiteral("PlainStyle");
}

void tst_gadgetsframe::plainStyleIsTheDefault(){
    auto &settings = Application::GlobalSettings();
    const QString key = QStringLiteral("gadgets/@Style");
    const QVariant before = settings.value(key);
    const auto restore = qScopeGuard([&]{
        if(before.isValid()) settings.setValue(key, before);
        else settings.remove(key);
        GraphicsTableView::LoadSettings();
    });

    settings.remove(key);
    GraphicsTableView::LoadSettings();
    QCOMPARE(GraphicsTableView::GetStyle()->StyleName(), QStringLiteral("PlainStyle"));

    UseStyle(QStringLiteral("FlatStyle"));
    QCOMPARE(GraphicsTableView::GetStyle()->StyleName(), QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::plainStyleHoldsAsManyCardsAsFlatStyle(){
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    const auto layout = [&](const QString &style, float zoom){
        UseStyle(style);
        table->m_CurrentThumbnailZoomFactor = zoom;
        int col = 0, line = 0, width = 0, height = 0;
        GraphicsTableView::GetStyle()->ComputeContentsLayout(table, col, line, width, height);
        return QList<int>{col, line, width, height};
    };
    for(const float zoom : {0.25f, 0.5f, 0.8f, 1.0f, 1.5f, 2.0f}){
        const QList<int> flat = layout(QStringLiteral("FlatStyle"), zoom);
        QVERIFY(flat[0] > 0 && flat[1] > 0);
        QCOMPARE(layout(QStringLiteral("PlainStyle"), zoom), flat);
    }
    table->m_CurrentThumbnailZoomFactor = 1.0f;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::pinnedCardsShareACellAndTheRestFollow(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(24);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    for(int i = 0; i < 3; i++) folder->GetChildAt(i)->ToViewNode()->SetPinned(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(5));
    QVERIFY(table->m_TileColumns * table->m_TileLines >= 3);

    for(int i = 0; i < 3; i++){
        QVERIFY(table->IsTileCard(i));
        QCOMPARE(table->SlotOfCard(i), 0);
    }
    QVERIFY(!table->IsTileCard(3));
    QCOMPARE(table->SlotOfCard(3), 1);
    QCOMPARE(table->CardSlotCount(), 22);
    QCOMPARE(table->CardOfSlot(1), 3);

    const auto rect = [table](int i){ return table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i);};
    const qreal width = table->m_CurrentThumbnailWidth;
    const qreal height = table->m_CurrentThumbnailHeight;
    QVERIFY(table->m_CurrentThumbnailColumnCount > 1);
    const QRectF cell(rect(3).topLeft() - QPointF(width, 0), QSizeF(width, height));
    for(int i = 0; i < 3; i++) QVERIFY(cell.contains(rect(i)));
    QCOMPARE(rect(1).top(), rect(0).top());
    QVERIFY(rect(1).left() > rect(0).left());
    if(table->m_TileLines > 1) QVERIFY(rect(0).top() > cell.top());

    const int columns = table->m_CurrentThumbnailColumnCount;
    QVERIFY(columns < table->CardSlotCount());
    table->SetHoveredItem(0);
    table->ThumbList_MoveToLowerItem();
    QCOMPARE(table->m_HoveredItemIndex, table->CardOfSlot(columns));
    table->Deactivate();
    delete table;
    delete root;
}

void tst_gadgetsframe::aRunPastOneCellGoesOnAtTheTopOfTheNext(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *probe = MakeDirectory(2);
    probe->GetChildAt(0)->ToViewNode()->GetChildAt(0)->ToViewNode()->SetPinned(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(probe->GetChildAt(0)->ToViewNode()->GetChildAt(1));
    const int room = table->m_TileColumns * table->m_TileLines;
    table->Deactivate();

    auto *root = MakeDirectory(room + 2);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    for(int i = 0; i <= room; i++) folder->GetChildAt(i)->ToViewNode()->SetPinned(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(room + 1));
    QCOMPARE(table->m_TileColumns * table->m_TileLines, room);
    QCOMPARE(table->SlotOfCard(room - 1), 0);
    QCOMPARE(table->SlotOfCard(room), 1);
    QCOMPARE(table->SlotOfCard(room + 1), 2);
    const auto rect = [table](int i){ return table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i);};
    QVERIFY(table->m_CurrentThumbnailColumnCount > 2);
    QCOMPARE(rect(room).top(), rect(0).top());
    QCOMPARE(rect(room).size(), rect(0).size());
    table->Deactivate();
    delete table;
    delete root;
    delete probe;
}

void tst_gadgetsframe::aLoneTileCardTakesTheWholeWidth(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(4);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    folder->GetChildAt(0)->ToViewNode()->SetPinned(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(1));
    QVERIFY(table->m_TileColumns > 1);
    const auto rect = [table](int i){ return table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i);};
    const QRectF cell = table->CellRect(0);
    QCOMPARE(rect(0).left(), cell.left());
    QCOMPARE(rect(0).width(), cell.width());
    QCOMPARE(rect(0).height(), floor(cell.height() / table->m_TileLines));
    table->Deactivate();
    delete table;
    delete root;
}

void tst_gadgetsframe::theLastTitleCanBeScrolledToPastPinnedCells(){
    UseStyle(QStringLiteral("GlassStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(160);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    for(int i = 0; i < 150; i++) folder->GetChildAt(i)->ToViewNode()->SetPinned(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(155));
    const int titles = table->NodeTitleCountInScreen();
    const int count = table->m_DisplayThumbnails.length();
    QVERIFY(titles > 0 && count > titles);
    QVERIFY(table->TitleScroll(table->MaxScroll()) >= count - titles - 1e-6);
    for(qreal item : {0.0, 7.5, 33.25, 150.0})
        QVERIFY(qAbs(table->TitleScroll(table->ScrollOfTitle(item)) - item) < 1e-6);
    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::aCardMovedToByKeyIsOnTheScreenWithItsTitle_data(){
    QTest::addColumn<QSize>("screen");
    QTest::newRow("short") << QSize(1280, 360);
    QTest::newRow("tall") << QSize(900, 1080);
}

void tst_gadgetsframe::aCardMovedToByKeyIsOnTheScreenWithItsTitle(){
    QFETCH(QSize, screen);
    UseStyle(QStringLiteral("GlassStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(screen)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(screen));
    auto *root = MakeDirectory(110);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    for(int i = 0; i < 100; i++) folder->GetChildAt(i)->ToViewNode()->SetPinned(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(105));
    table->SetHoveredItem(0);
    table->SetScroll(0.0);
    QVERIFY(table->m_TileColumns * table->m_TileLines > 1);
    const int titles = table->NodeTitleCountInScreen();
    const int columns = table->m_CurrentThumbnailColumnCount;
    int fitting = 0;
    for(int step = 0; step < 8; step++){
        table->ThumbList_MoveToLowerItem();
        const int index = table->m_HoveredItemIndex;
        const QRectF card = table->ComputeRect(static_cast<const Thumbnail*>(nullptr), index);
        const QRectF title = table->ComputeRect(static_cast<const NodeTitle*>(nullptr), index);
        QVERIFY2(card.top() >= 0 && card.bottom() <= screen.height() && title.top() >= 0,
                 qPrintable(QStringLiteral("step %1 card %2-%3 title %4")
                            .arg(step).arg(card.top()).arg(card.bottom()).arg(title.top())));
        const int line = table->SlotOfCard(index) / columns * columns;
        if(table->CardOfSlot(line + columns) - table->CardOfSlot(line) <= titles){
            ++fitting;
            QVERIFY2(title.bottom() <= screen.height(),
                     qPrintable(QStringLiteral("step %1 title %2-%3").arg(step).arg(title.top()).arg(title.bottom())));
        }
    }
    if(screen.height() > 1000) QVERIFY(fitting > 0);
    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::plainStyleCoversThePageOnlyBehindNodes(){
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(1);
    UseStyle(QStringLiteral("PlainStyle"));
    GadgetsStyle *style = GraphicsTableView::GetStyle();
    QVERIFY(!table->IsDisplayingNode());
    QVERIFY(!style->CoversViewBehind(table));
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->ToViewNode()->GetChildAt(0));
    QVERIFY(table->IsDisplayingNode());
    QVERIFY(style->CoversViewBehind(table));

    QImage frame(QSize(100, 100), QImage::Format_ARGB32_Premultiplied);
    frame.fill(Qt::red);
    {
        QPainter painter(&frame);
        table->RenderBackground(&painter);
    }
    QCOMPARE(frame.pixelColor(50, 50), Theme::Color(Theme::PlainSurface));

    for(const QString &other : {QStringLiteral("FlatStyle"), QStringLiteral("GlassStyle")}){
        UseStyle(other);
        QVERIFY(!GraphicsTableView::GetStyle()->CoversViewBehind(table));
    }
    table->Deactivate();
    delete table;
    delete root;
}

void tst_gadgetsframe::plainStyleFillsTheBoxAndRoundsItsCorners(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    class CardTable : public GraphicsTableView {
    public:
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
    };
    auto *table = new CardTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    QImage page(800, 300, QImage::Format_ARGB32_Premultiplied);
    page.fill(Qt::blue);
    {
        QPainter painter(&page);
        painter.fillRect(QRect(0, 0, 800, 150), Qt::red);
    }
    Node *node = folder->GetChildAt(1);
    node->ToViewNode()->SetImage(page, false);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    Thumbnail *thumb = table->thumb(node);
    QVERIFY(thumb);

    const QRectF cell = thumb->boundingRect();
    const int margin = table->ScaleByDevice(PlainStyle::m_CardMargin);
    const int padding = table->ScaleByDevice(PlainStyle::m_ImagePadding);
    const int title = table->ScaleByDevice(PlainStyle::m_TitleHeight);
    const int inset = margin + padding;
    const QRect box(qRound(cell.left()) + inset, qRound(cell.top()) + inset,
                    qRound(cell.width()) - inset * 2,
                    qRound(cell.height()) - inset - margin - title);
    QVERIFY(box.height() > 20 && box.width() > 20);

    const QColor surface = Theme::Color(Theme::PlainSurface);
    QImage frame(SCREEN, QImage::Format_ARGB32_Premultiplied);
    frame.fill(surface);
    {
        QPainter painter(&frame);
        painter.translate(thumb->pos());
        thumb->paint(&painter, nullptr, nullptr);
    }
    const QPoint offset = thumb->pos().toPoint();
    const auto at = [&](int x, int y){ return frame.pixelColor(QPoint(x, y) + offset); };

    const int edge = table->ScaleByDevice(PlainStyle::m_EdgeWidth);
    QVERIFY(edge > 0);
    const QColor hairline = Theme::Color(Theme::PlainDivider);
    QCOMPARE(at(box.left(), box.center().y()), hairline);
    QCOMPARE(at(box.center().x(), box.top()), hairline);
    QCOMPARE(at(box.left() + edge,  box.top() + box.height() / 4), QColor(Qt::red));
    QCOMPARE(at(box.right() - edge, box.top() + box.height() / 4), QColor(Qt::red));
    QCOMPARE(at(box.center().x(), box.top() + edge), QColor(Qt::red));
    QCOMPARE(at(box.center().x(), box.bottom() - edge), QColor(Qt::blue));
    QCOMPARE(at(box.left(),  box.top()),    surface);
    QCOMPARE(at(box.right(), box.top()),    surface);
    QCOMPARE(at(box.left(),  box.bottom()), surface);
    QCOMPARE(at(box.right(), box.bottom()), surface);
    QCOMPARE(at(box.left() - 1, box.center().y()), surface);

    QImage tall(200, 800, QImage::Format_ARGB32_Premultiplied);
    tall.fill(Qt::blue);
    {
        QPainter painter(&tall);
        painter.fillRect(QRect(0, 0, 200, 400), Qt::red);
    }
    node->ToViewNode()->SetImage(tall, false);
    frame.fill(surface);
    {
        QPainter painter(&frame);
        painter.translate(thumb->pos());
        thumb->paint(&painter, nullptr, nullptr);
    }
    QCOMPARE(at(box.center().x(), box.top() + edge), QColor(Qt::red));
    QCOMPARE(at(box.center().x(), box.bottom() - edge), QColor(Qt::red));
    node->ToViewNode()->SetImage(page, false);

    thumb->setSelected(true);
    frame.fill(surface);
    {
        QPainter painter(&frame);
        painter.translate(thumb->pos());
        thumb->paint(&painter, nullptr, nullptr);
    }
    const QColor plate = Theme::Color(Theme::PlainSelected);
    const QColor accent = Theme::Color(Theme::PlainAccent);
    QCOMPARE(at(box.left() - 1, box.center().y()), plate);
    QCOMPARE(at(box.left(), box.center().y()), accent);
    QCOMPARE(at(box.right(), box.center().y()), accent);
    QCOMPARE(at(box.left(), box.top()), plate);
    QCOMPARE(at(qRound(cell.left()) + margin, qRound(cell.top()) + margin), surface);
    thumb->setSelected(false);

    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::plainStyleCutsALongTitleOnceWithAnEllipsis(){
    ViewNode *root = MakeDirectory(1);
    GraphicsTableView table(nullptr);
    auto *item = new Thumbnail(root->GetChildAt(0), 0, &table);
    Thumbnail &thumb = *item;
    const QFont font = ThumbnailTitleFont();
    const QString title = QString(200, QLatin1Char('x'));
    const int width = 100;

    QCOMPARE(thumb.TitleText(title, font).text(), title);

    const QString cut = thumb.TitleText(title, font, width).text();
    QVERIFY(cut.endsWith(QChar(0x2026)));
    QVERIFY(QFontMetrics(font).horizontalAdvance(cut) <= width);

    QCOMPARE(thumb.TitleText(QStringLiteral("ab"), font, width).text(), QStringLiteral("ab"));
    const QString longer = thumb.TitleText(title, font, width * 2).text();
    QVERIFY(longer.length() > cut.length());
    QCOMPARE(thumb.TitleText(title, font, width).text(), cut);

    delete item;
    delete root;
}

namespace {
    class PlainCardTable : public GraphicsTableView {
    public:
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
    };

    QImage PaintCard(Thumbnail *thumb, const QColor &under, qreal ratio = 1.0){
        QImage frame(SCREEN * ratio, QImage::Format_ARGB32_Premultiplied);
        frame.setDevicePixelRatio(ratio);
        frame.fill(under);
        QPainter painter(&frame);
        painter.translate(thumb->pos());
        thumb->paint(&painter, nullptr, nullptr);
        return frame;
    }
}

void tst_gadgetsframe::plainStyleShowsWhatIsBehindAThroughATranslucentWindow(){
    UseStyle(QStringLiteral("PlainStyle"));
    TranslucentWindow window;
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PlainCardTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *node = folder->GetChildAt(1);
    QImage solid(200, 150, QImage::Format_ARGB32_Premultiplied);
    solid.fill(Qt::green);
    node->ToViewNode()->SetImage(solid, false);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    QVERIFY(table->IsDisplayingNode());
    QVERIFY(!GraphicsTableView::GetStyle()->CoversViewBehind(table));

    QImage behind(QSize(100, 100), QImage::Format_ARGB32_Premultiplied);
    behind.fill(Qt::red);
    {
        QPainter painter(&behind);
        table->RenderBackground(&painter);
    }
    const QColor mixed = behind.pixelColor(50, 50);
    QVERIFY(mixed != Theme::Color(Theme::PlainSurface));
    QVERIFY(mixed != QColor(Qt::red));

    Thumbnail *thumb = table->thumb(node);
    QVERIFY(thumb);
    const QRectF cell = thumb->boundingRect();
    const int margin = table->ScaleByDevice(PlainStyle::m_CardMargin);
    const int inset = margin + table->ScaleByDevice(PlainStyle::m_ImagePadding);
    const int title = table->ScaleByDevice(PlainStyle::m_TitleHeight);
    const int edge = table->ScaleByDevice(PlainStyle::m_EdgeWidth);
    const QRect box(qRound(cell.left()) + inset, qRound(cell.top()) + inset,
                    qRound(cell.width()) - inset * 2,
                    qRound(cell.height()) - inset - margin - title);
    const QPoint offset = thumb->pos().toPoint();

    QImage frame = PaintCard(thumb, Qt::red);
    const auto at = [&](int x, int y){ return frame.pixelColor(QPoint(x, y) + offset); };
    QCOMPARE(at(box.left(), box.top()), QColor(Qt::red));
    QCOMPARE(at(box.right(), box.bottom()), QColor(Qt::red));
    QCOMPARE(at(box.center().x(), box.center().y()), QColor(Qt::green));
    QCOMPARE(at(box.left() + edge, box.center().y()), QColor(Qt::green));
    QCOMPARE(at(box.left(), box.center().y()), Theme::Color(Theme::PlainDivider));

    thumb->setSelected(true);
    frame = PaintCard(thumb, Qt::red);
    const QColor plate = at(box.left() - 1, box.center().y());
    QVERIFY(plate != Theme::Color(Theme::PlainSelected));
    QVERIFY(plate != QColor(Qt::red));
    QCOMPARE(at(box.left(), box.center().y()), Theme::Color(Theme::PlainAccent));
    thumb->setSelected(false);

    thumb->SetTransitionRect(cell);
    GraphicsTableView *base = table;
    const int width = base->m_CurrentThumbnailWidth;
    QVERIFY(width >= table->ScaleByDevice(PlainStyle::m_RoundedCellMinWidth));
    base->m_CurrentThumbnailWidth = table->ScaleByDevice(PlainStyle::m_RoundedCellMinWidth) - 1;
    frame = PaintCard(thumb, Qt::red);
    QCOMPARE(at(box.left(), box.top()), Theme::Color(Theme::PlainDivider));
    QCOMPARE(at(box.right(), box.bottom()), Theme::Color(Theme::PlainDivider));
    QCOMPARE(at(box.left(), box.center().y()), Theme::Color(Theme::PlainDivider));
    QCOMPARE(at(box.center().x(), box.center().y()), QColor(Qt::green));
    thumb->setSelected(true);
    frame = PaintCard(thumb, Qt::red);
    const QColor squarePlate = frame.pixelColor(offset + QPoint(qRound(cell.left()) + margin,
                                                                qRound(cell.top()) + margin));
    QVERIFY(squarePlate != QColor(Qt::red));
    QVERIFY(squarePlate != Theme::Color(Theme::PlainSelected));
    thumb->setSelected(false);
    base->m_CurrentThumbnailWidth = width;
    thumb->SetTransitionRect(std::nullopt);

    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::aFileIconIsDrawnWholeInTheMiddle_data(){
    QTest::addColumn<QString>("style");
    QTest::addColumn<bool>("translucent");
    QTest::newRow("plain, opaque") << QStringLiteral("PlainStyle") << false;
    QTest::newRow("plain, translucent") << QStringLiteral("PlainStyle") << true;
    QTest::newRow("flat") << QStringLiteral("FlatStyle") << false;
    QTest::newRow("glass") << QStringLiteral("GlassStyle") << false;
}

void tst_gadgetsframe::aFileIconIsDrawnWholeInTheMiddle(){
    QFETCH(QString, style);
    QFETCH(bool, translucent);
    UseStyle(style);
    std::optional<TranslucentWindow> window;
    if(translucent) window.emplace();
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PlainCardTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->ToViewNode()->GetChildAt(0));

    LocalNode file;
    file.SetTitle(QStringLiteral("file"));
    file.SetUrl(QUrl::fromLocalFile(QStringLiteral("C:/no/such/icon.bin")));
    const QString path = file.GetUrl().toLocalFile();
    QImage icon(48, 48, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::magenta);
    LocalNode::SetFileImage(path, { icon, 64 });
    QVERIFY(!file.GetImage().isNull());

    auto *thumb = new Thumbnail(&file, 0, table);
    thumb->SetIndex(1000);
    QVERIFY(!thumb->IsHovered());

    const int margin = table->ScaleByDevice(PlainStyle::m_CardMargin);
    const int inset = margin + table->ScaleByDevice(PlainStyle::m_ImagePadding);
    const int title = table->ScaleByDevice(PlainStyle::m_TitleHeight);
    const auto drawn = [&](const QSize &box){
        thumb->SetTransitionRect(QRectF(0, 0, box.width() + inset * 2,
                                        box.height() + inset + title + margin));
        const QImage frame = PaintCard(thumb, Theme::Color(Theme::PlainSurface));
        const QPoint offset = thumb->pos().toPoint() + QPoint(inset, inset);
        QRect found;
        for(int y = 0; y < box.height(); y++)
            for(int x = 0; x < box.width(); x++)
                if(frame.pixelColor(offset + QPoint(x, y)) == QColor(Qt::magenta))
                    found |= QRect(x, y, 1, 1);
        return found;
    };

    if(style != QStringLiteral("PlainStyle")){
        const QRect icon = drawn(QSize(248, 168));
        QCOMPARE(icon.width(), icon.height());
        QVERIFY(icon.height() > 90);
        QVERIFY(qAbs(icon.left() + icon.right() - 247) <= 2);
        QVERIFY(qAbs(icon.top() + icon.bottom() - 167) <= 24);
        delete thumb;
        LocalNode::RemoveFileImage(path);
        table->Deactivate();
        delete table;
        delete root;
        UseStyle(QStringLiteral("FlatStyle"));
        return;
    }

    QCOMPARE(drawn(QSize(248, 168)), QRect(54, 14, 140, 140));
    QCOMPARE(drawn(QSize(60, 30)), QRect(17, 2, 26, 26));

    delete thumb;
    LocalNode::RemoveFileImage(path);
    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::anIconIsHeldAsLargeAsTheCardsNeed(){
    QCOMPARE(LocalView::IconSideFor(60, 50), 64);
    QCOMPARE(LocalView::IconSideFor(300, 64), 64);
    QCOMPARE(LocalView::IconSideFor(65, 90), 128);
    QCOMPARE(LocalView::IconSideFor(300, 250), 256);

    const QString path = QStringLiteral("C:/no/such/held.bin");
    const auto held = [&](){ return LocalNode::GetFileImage(path); };
    QImage icon(256, 256, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::magenta);

    LocalNode::SetFileImage(path, { icon, 256 });
    LocalView::CollectImage(path, 64);
    QCOMPARE(held().iconSide, 64);
    QCOMPARE(held().image.size(), QSize(64, 64));
    QCOMPARE(held().image.pixelColor(32, 32), QColor(Qt::magenta));

    LocalNode::SetFileImage(path, { icon.copy(0, 0, 48, 48), 256 });
    const qint64 key = held().image.cacheKey();
    LocalView::CollectImage(path, 256);
    QCOMPARE(held().image.cacheKey(), key);

    QTemporaryDir dir;
    QFile file(dir.filePath(QStringLiteral("a.bin")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    LocalNode::SetFileImage(file.fileName(), { icon, 0 });
    LocalView::CollectImage(file.fileName(), 64);
    QCOMPARE(LocalNode::GetFileImage(file.fileName()).image.size(), QSize(256, 256));
    QCOMPARE(LocalNode::GetFileImage(file.fileName()).iconSide, 0);

    LocalNode::SetFileImage(file.fileName(), { icon.copy(0, 0, 64, 64), 64 });
    LocalView::CollectImage(file.fileName(), 256);
    const LocalNode::FileImage again = LocalNode::GetFileImage(file.fileName());
    QVERIFY(!again.image.isNull());
    if(!QFileIconProvider().icon(QFileInfo(file.fileName())).isNull()){
        QCOMPARE(again.iconSide, 256);
        QVERIFY(again.image.pixelColor(again.image.width() / 2, again.image.height() / 2) != QColor(Qt::magenta));
    }
    LocalNode::RemoveFileImage(file.fileName());
    LocalNode::RemoveFileImage(path);
}

void tst_gadgetsframe::aCollectionToldToStopLeavesTheCacheAlone(){
    const QString path = QStringLiteral("C:/no/such/stopped.bin");
    QImage icon(256, 256, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::magenta);
    LocalNode::SetFileImage(path, { icon, 256 });
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    LocalView::CollectImages(QStringList{path}, 64, LocalView::NewCollection(), cancelled);
    QCOMPARE(LocalNode::GetFileImage(path).iconSide, 256);
    cancelled->store(false);

    const int older = LocalView::NewCollection();
    LocalView::NewCollection();
    LocalView::CollectImages(QStringList{path}, 64, older, cancelled);
    QCOMPARE(LocalNode::GetFileImage(path).iconSide, 256);
    LocalView::CollectImages(QStringList{path}, 64, LocalView::NewCollection(), cancelled);
    QCOMPARE(LocalNode::GetFileImage(path).iconSide, 64);
    LocalNode::RemoveFileImage(path);
}

void tst_gadgetsframe::aFolderLoadedBeforeItHasASizeGetsAllItsPictures(){
    QTemporaryDir dir;
    QStringList paths;
    QImage page(40, 30, QImage::Format_RGB32);
    page.fill(Qt::red);
    for(int i = 0; i < 12; i++){
        paths << dir.path() + QStringLiteral("/%1.png").arg(i);
        QVERIFY(page.save(paths.last()));
    }
    const auto pictures = [&](){
        int count = 0;
        for(const QString &path : paths) count += !LocalNode::GetFileImage(path).image.isNull();
        return count;
    };
    QGraphicsScene scene;
    LocalView *view = new LocalView(nullptr, QString(), QStringList());
    scene.addItem(view->base());
    view->Load(QUrl::fromLocalFile(dir.path()));
    view->base()->show();
    view->Resize(SCREEN);
    QTRY_COMPARE(pictures(), 12);

    LocalView::ClearCache();
    view->Resize(SCREEN);
    scene.removeItem(view->base());
    delete view;
}

void tst_gadgetsframe::aLineOnTheScreenInPartIsCollected(){
    QTemporaryDir dir;
    QImage page(40, 30, QImage::Format_RGB32);
    page.fill(Qt::red);
    for(int i = 0; i < 40; i++) QVERIFY(page.save(dir.path() + QStringLiteral("/%1.png").arg(i)));
    QGraphicsScene scene;
    LocalView *view = new LocalView(nullptr, QString(), QStringList());
    GraphicsTableView *table = view;
    scene.addItem(view->base());
    view->Load(QUrl::fromLocalFile(dir.path()));
    view->base()->show();
    view->Resize(SCREEN);
    const QRectF second = table->CellRect(table->m_CurrentThumbnailColumnCount);
    view->Resize(QSizeF(SCREEN.width(), second.top() + second.height() / 2));
    LocalView::ClearCache();
    view->Resize(QSizeF(SCREEN.width(), second.top() + second.height() / 2));
    QCOMPARE(table->m_CurrentThumbnailLineCount, 1);
    const int shown = 2 * table->m_CurrentThumbnailColumnCount;
    QVERIFY(shown > 2 && shown <= table->m_DisplayThumbnails.length());
    const auto missing = [&](){
        int count = 0;
        for(int i = 0; i < shown; i++)
            count += table->m_DisplayThumbnails[i]->GetNode()->GetImage().isNull();
        return count;
    };
    QTRY_COMPARE(missing(), 0);

    const int columns = table->m_CurrentThumbnailColumnCount;
    LocalView::ClearCache();
    table->m_CurrentScroll = 2 * columns - 1;
    view->Resize(QSizeF(SCREEN.width(), second.top() + second.height() / 2));
    QTRY_VERIFY(!table->m_DisplayThumbnails[columns]->GetNode()->GetImage().isNull());
    scene.removeItem(view->base());
    delete view;
}

void tst_gadgetsframe::aHiddenTableStopsCollecting(){
    QGraphicsScene scene;
    LocalView *view = new LocalView(nullptr, QString(), QStringList());
    scene.addItem(view->base());
    QTemporaryDir dir;
    for(int i = 0; i < 12; i++){
        QFile file(dir.path() + QStringLiteral("/%1.bin").arg(i));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    {
        QMutexLocker locker(&LocalNode::m_DiskAccessMutex);
        view->Load(QUrl::fromLocalFile(dir.path()));
        view->base()->show();
        view->Resize(SCREEN);
        LocalView::ClearCache();
        static_cast<View*>(view)->hide();
    }
    QTest::qWait(200);
    for(int i = 0; i < 12; i++)
        QVERIFY(LocalNode::GetFileImage(dir.path() + QStringLiteral("/%1.bin").arg(i)).image.isNull());
    scene.removeItem(view->base());
    delete view;
}

void tst_gadgetsframe::theCardForFilesHoldsWhatIsSeenChosen(){
    QTemporaryDir dir;
    for(const char *name : {"a.bin", "b.bin", "c.txt"}){
        QFile file(dir.path() + QLatin1Char('/') + QLatin1String(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QGraphicsScene scene;
    LocalView *view = new LocalView(nullptr, QString(), QStringList());
    GraphicsTableView *table = view;
    scene.addItem(view->base());
    view->Load(QUrl::fromLocalFile(dir.path()));
    view->base()->show();
    view->Resize(SCREEN);
    const auto names = [&](){
        QStringList list;
        for(const QUrl &url : view->HeldFiles()) list << url.fileName();
        return list;
    };
    const auto at = [&](const QString &name){
        for(int i = 0; i < table->m_DisplayThumbnails.length(); i++)
            if(table->m_DisplayThumbnails[i]->GetNode()->GetUrl().fileName() == name) return i;
        return -1;
    };
    QCOMPARE(table->m_DisplayThumbnails.length(), 3);
    table->m_HoveredItemIndex = -1;
    QCOMPARE(names(), QStringList());
    const int first = at(QStringLiteral("a.bin")), last = at(QStringLiteral("c.txt"));
    QVERIFY(first != -1 && first < last);
    table->m_HoveredItemIndex = at(QStringLiteral("b.bin"));
    QCOMPARE(names(), QStringList(QStringLiteral("b.bin")));
    table->SetSelectedByIndex(last);
    table->SetSelectedByIndex(first);
    QCOMPARE(names(), QStringList() << QStringLiteral("a.bin") << QStringLiteral("c.txt"));
    QVERIFY(GraphicsTableView::m_SharedSelection.isEmpty());
    LocalView *behind = new LocalView(nullptr, QString(), QStringList());
    scene.addItem(behind->base());
    behind->Load(QUrl::fromLocalFile(dir.path()));
    GraphicsTableView *back = behind;
    QVERIFY(back->m_NodesRegister.isEmpty());
    back->SetSelectedByIndex(0);
    static_cast<View*>(behind)->hide();
    QVERIFY(back->m_NodesRegister.isEmpty());
    scene.removeItem(behind->base());
    delete behind;
    QCOMPARE(names(), QStringList() << QStringLiteral("a.bin") << QStringLiteral("c.txt"));
    static_cast<View*>(view)->OnBeforeStartingDisplayGadgets();
    QVERIFY(table->m_NodesRegister.isEmpty());
    QVERIFY(scene.selectedItems().isEmpty());
    QCOMPARE(view->base()->opacity(), 0.0);
    static_cast<View*>(view)->OnAfterFinishingDisplayGadgets();
    QCOMPARE(view->base()->opacity(), 1.0);
    static_cast<View*>(view)->OnBeforeStartingDisplayGadgets();
    static_cast<View*>(view)->show();
    QCOMPARE(view->base()->opacity(), 1.0);
    table->SetSelectedByIndex(first);
    table->SetFilter(QStringLiteral("txt"));
    QVERIFY(table->m_NodesRegister.isEmpty());
    table->m_HoveredItemIndex = 0;
    QCOMPARE(names(), QStringList(QStringLiteral("c.txt")));
    scene.removeItem(view->base());
    delete view;
}

void tst_gadgetsframe::filesAreMadeCopiedAndMovedByTheNameGiven(){
    QTemporaryDir dir;
    const QString at = dir.path() + QLatin1Char('/');
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("folder/deep")));
    for(const char *name : {"folder/deep/x.bin", "a.bin", "b.bin"}){
        QFile file(at + QLatin1String(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QGraphicsScene scene;
    QPointer<LocalView> view = new LocalView(nullptr, QString(), QStringList());
    GraphicsTableView *table = view;
    scene.addItem(view->base());
    view->Load(QUrl::fromLocalFile(dir.path()));
    view->base()->show();
    view->Resize(SCREEN);
    const auto at_ = [&](const QString &name){
        for(int i = 0; i < table->m_DisplayThumbnails.length(); i++)
            if(table->m_DisplayThumbnails[i]->GetNode()->GetUrl().fileName() == name) return i;
        return -1;
    };
    const auto point = [&](const char *name){ table->m_HoveredItemIndex = at_(QLatin1String(name));};
    int asked = 0;
    const auto answer = [&asked](const QString &name, std::function<void()> meanwhile = nullptr){
        auto *timer = new QTimer(qApp);
        QObject::connect(timer, &QTimer::timeout, timer, [timer, name, meanwhile, &asked](){
            for(QWidget *widget : QApplication::allWidgets()){
                auto *field = qobject_cast<DialogLineEdit*>(widget);
                if(!field || !field->isVisible()) continue;
                timer->stop();
                timer->deleteLater();
                asked++;
                if(meanwhile) meanwhile();
                field->setText(name);
                if(name.isNull()) emit field->Aborted();
                else emit field->Returned();
                return;
            }
        });
        timer->start(10);
    };
    const auto told = [](){
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        int count = 0;
        for(QWidget *widget : QApplication::allWidgets()){
            auto *dialog = qobject_cast<ModelessDialog*>(widget);
            if(!dialog || dialog->property("told").toBool()) continue;
            dialog->setProperty("told", true);
            count++;
        }
        return count;
    };
    const auto there = [&](const char *name){ return QFileInfo::exists(at + QLatin1String(name));};

    point("a.bin");
    answer(QString());
    QVERIFY(!view->ThumbList_MakeDirectory());
    QCOMPARE(asked, 1);
    QCOMPARE(told(), 0);
    answer(QStringLiteral("made"));
    QVERIFY(view->ThumbList_MakeDirectory());
    QVERIFY(QFileInfo(at + QStringLiteral("made")).isDir());
    QVERIFY(at_(QStringLiteral("made")) != -1);
    point("a.bin");
    answer(QStringLiteral("folder"));
    QVERIFY(!view->ThumbList_MakeDirectory());
    QCOMPARE(told(), 1);

    point("folder");
    answer(QStringLiteral("copy"));
    QVERIFY(view->ThumbList_CloneNode());
    QTRY_VERIFY(!view->m_FileOperationRunning);
    QVERIFY(there("copy/deep/x.bin") && there("folder/deep/x.bin"));
    QVERIFY(at_(QStringLiteral("copy")) != -1);
    QCOMPARE(told(), 0);
    point("folder");
    answer(QStringLiteral("made"));
    QVERIFY(!view->ThumbList_CloneNode());
    QVERIFY(!there("made/deep"));
    QCOMPARE(told(), 1);

    asked = 0;
    QVERIFY(!view->ThumbList_MakeDirectoryWithSelectedNode());
    QCOMPARE(asked, 0);
    table->SetSelectedByIndex(at_(QStringLiteral("a.bin")));
    table->SetSelectedByIndex(at_(QStringLiteral("folder")));
    answer(QStringLiteral("together"));
    QVERIFY(view->ThumbList_MakeDirectoryWithSelectedNode());
    QTRY_VERIFY(!view->m_FileOperationRunning);
    QVERIFY(there("together/a.bin") && there("together/folder/deep/x.bin"));
    QVERIFY(!there("a.bin") && !there("folder") && there("b.bin"));
    QCOMPARE(told(), 0);
    asked = 0;
    QVERIFY(!view->ThumbList_MakeDirectoryWithSameDomainNode());
    QCOMPARE(asked, 0);

    table->SetSelectedByIndex(at_(QStringLiteral("b.bin")));
    answer(QStringLiteral("elsewhere"), [&](){ view->Load(QUrl::fromLocalFile(at + QStringLiteral("made")));});
    QVERIFY(!view->ThumbList_MakeDirectoryWithSelectedNode());
    QVERIFY(there("b.bin") && !there("elsewhere") && !there("made/elsewhere"));
    view->Load(QUrl::fromLocalFile(dir.path()));

    point("b.bin");
    answer(QStringLiteral("late"), [&](){ scene.removeItem(view->base()); delete view;});
    QVERIFY(!view->ThumbList_CloneNode());
    QVERIFY(view.isNull());
    QVERIFY(!there("late"));
}

void tst_gadgetsframe::nothingIsCollectedAfterTheEnd(){
    QTemporaryDir dir;
    QFile file(dir.path() + QStringLiteral("/a.bin"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    QGraphicsScene scene;
    LocalView *view = new LocalView(nullptr, QString(), QStringList());
    scene.addItem(view->base());
    std::atomic_bool held(false), ending(false), released(false);
    std::thread disk([&](){
        LocalNode::m_DiskAccessMutex.lock();
        held.store(true);
        while(!ending.load()) QThread::msleep(1);
        QThread::msleep(200);
        released.store(true);
        LocalNode::m_DiskAccessMutex.unlock();
    });
    while(!held.load()) QThread::msleep(1);
    view->Load(QUrl::fromLocalFile(dir.path()));
    view->base()->show();
    view->Resize(SCREEN);
    ending.store(true);
    LocalView::EndCollecting();
    const bool waited = released.load();
    disk.join();
    QVERIFY(waited);
    scene.removeItem(view->base());
    delete view;

    const QString path = QStringLiteral("C:/no/such/ended.bin");
    QImage icon(256, 256, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::magenta);
    LocalNode::SetFileImage(path, { icon, 256 });
    LocalView::EndCollecting();
    LocalView::CollectImages(QStringList{path}, 64, LocalView::NewCollection(), std::make_shared<std::atomic_bool>(false));
    QCOMPARE(LocalNode::GetFileImage(path).iconSide, 256);
    LocalNode::RemoveFileImage(path);
}

void tst_gadgetsframe::plainStyleKeepsTheRingOnTheSmallestCard(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PlainCardTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *node = folder->GetChildAt(1);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(node);
    Thumbnail *thumb = table->thumb(node);
    QVERIFY(thumb);
    QVERIFY(thumb->IsPrimary());
    static_cast<GraphicsTableView*>(table)->m_HoveredItemIndex = -1;
    QVERIFY(!thumb->IsHovered());

    const int inset = table->ScaleByDevice(PlainStyle::m_CardMargin)
                    + table->ScaleByDevice(PlainStyle::m_ImagePadding);
    const int title = table->ScaleByDevice(PlainStyle::m_TitleHeight);
    const int margin = table->ScaleByDevice(PlainStyle::m_CardMargin);
    const int boxHeight = table->ScaleByDevice(PlainStyle::m_CornerRadius) * 2 - 1;
    const QRectF cell(0, 0, 60, inset + boxHeight + title + margin);
    thumb->SetTransitionRect(cell);
    const QImage frame = PaintCard(thumb, Theme::Color(Theme::PlainSurface));
    thumb->SetTransitionRect(std::nullopt);

    const QPoint offset = thumb->pos().toPoint();
    const QColor accent = Theme::Color(Theme::PlainAccent);
    QCOMPARE(frame.pixelColor(offset + QPoint(30, inset)), accent);
    QCOMPARE(frame.pixelColor(offset + QPoint(30, inset + boxHeight - 1)), accent);
    QCOMPARE(frame.pixelColor(offset + QPoint(inset, inset + boxHeight / 2)), accent);
    QCOMPARE(frame.pixelColor(offset + QPoint(59 - inset, inset + boxHeight / 2)), accent);

    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::plainStyleCutsTheTitleOnceThroughAFold(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PlainCardTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *node = folder->GetChildAt(1);
    node->SetTitle(QString(300, QLatin1Char('x')));
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    Thumbnail *thumb = table->thumb(node);
    QVERIFY(thumb);

    PaintCard(thumb, Qt::black);
    const int settled = thumb->m_TitleTextElideWidth;
    QVERIFY(settled > 0);
    const QString cut = thumb->m_TitleText.text();
    QVERIFY(cut.endsWith(QChar(0x2026)));

    const QRectF cell = thumb->boundingRect();
    for(const qreal part : {0.9, 0.7, 0.5}){
        thumb->SetTransitionRect(QRectF(cell.topLeft(), cell.size() * part));
        PaintCard(thumb, Qt::black);
        QCOMPARE(thumb->m_TitleTextElideWidth, settled);
        QCOMPARE(thumb->m_TitleText.text(), cut);
    }
    thumb->SetTransitionRect(std::nullopt);

    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::plainStyleCornersAreAtTheDevicesPixels(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PlainCardTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *node = folder->GetChildAt(1);
    QImage solid(200, 150, QImage::Format_ARGB32_Premultiplied);
    solid.fill(Qt::red);
    node->ToViewNode()->SetImage(solid, false);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    Thumbnail *thumb = table->thumb(node);
    QVERIFY(thumb);

    const QImage frame = PaintCard(thumb, Theme::Color(Theme::PlainSurface), 2.0);
    const int inset = table->ScaleByDevice(PlainStyle::m_CardMargin)
                    + table->ScaleByDevice(PlainStyle::m_ImagePadding);
    const int radius = table->ScaleByDevice(PlainStyle::m_CornerRadius);
    const QRectF cell = thumb->boundingRect();
    const QPoint corner = (thumb->pos().toPoint()
                           + QPoint(qRound(cell.left()) + inset, qRound(cell.top()) + inset)) * 2;
    bool finer = false;
    for(int y = 0; y < radius * 2; y += 2){
        for(int x = 0; x < radius * 2; x += 2){
            const QRgb first = frame.pixel(corner + QPoint(x, y));
            if(frame.pixel(corner + QPoint(x + 1, y)) != first
               || frame.pixel(corner + QPoint(x, y + 1)) != first
               || frame.pixel(corner + QPoint(x + 1, y + 1)) != first)
                finer = true;
        }
    }
    QVERIFY(finer);

    table->Deactivate();
    delete table;
    delete root;
    UseStyle(QStringLiteral("FlatStyle"));
}

void tst_gadgetsframe::zoomingOutDoesNotDivideByZero_data(){ StyleData();}
void tst_gadgetsframe::aScreenfulOfNodesHoldsTwentyFramesASecond_data(){ FrameStyleData();}
void tst_gadgetsframe::scrollingAScreenful_data(){ FrameStyleData();}
void tst_gadgetsframe::foldAnimation_data(){ StyleData();}
void tst_gadgetsframe::unfoldingALargeDirectoryAnimatesOnlyTheScreen_data(){ StyleData();}
void tst_gadgetsframe::foldedDirectoryGlyph_data(){ StyleData();}
void tst_gadgetsframe::cardsAnswerTheMouseOnlyWhereTheyAreDrawn_data(){ StyleData();}
void tst_gadgetsframe::closeButtonKeepsTheCardItHangsOn_data(){ StyleData();}

void tst_gadgetsframe::unfoldingALargeDirectoryAnimatesOnlyTheScreen(){
    QFETCH(QString, style);
    UseStyle(style);
    class FoldTable : public GraphicsTableView {
    public:
        using GraphicsTableView::OnFoldedChanged;
        Node *displayed = nullptr;
        Node *DisplayedViewNode() const override { return displayed; }
        NodeCollectionType GetNodeCollectionType() const override { return Foldable; }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new FoldTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(300);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    table->displayed = folder->GetChildAt(0);
    folder->SetFolded(true);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder);
    auto *animation = table->findChild<QVariantAnimation*>(QStringLiteral("foldAnimation"));
    QVERIFY(animation);

    folder->SetFolded(false);
    table->OnFoldedChanged(NodeList() << folder);
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    animation->setCurrentTime(0);
    QList<AbstractNodeItem*> appearing;
    for(auto *item : table->childItems())
        if(auto *node = dynamic_cast<AbstractNodeItem*>(item))
            if(node->isVisible() && node->opacity() == 0) appearing << node;
    QVERIFY(!appearing.isEmpty());

    animation->setCurrentTime(animation->duration());
    const QRectF screen = QRectF(QPointF(), QSizeF(SCREEN));
    int offscreen = 0;
    for(auto *item : table->childItems())
        if(auto *node = dynamic_cast<AbstractNodeItem*>(item))
            if(node->isVisible() && !node->boundingRect().intersects(screen)) ++offscreen;
    QVERIFY(offscreen > 0);
    for(auto *node : appearing)
        QVERIFY2(node->boundingRect().intersects(screen),
                 qPrintable(node->GetNode()->GetTitle()));

    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::foldAnimation(){
    QFETCH(QString, style);
    UseStyle(style);
    class FoldTable : public GraphicsTableView {
    public:
        Node *displayed = nullptr;
        NodeCollectionType type = Foldable;
        Node *DisplayedViewNode() const override { return displayed; }
        NodeCollectionType GetNodeCollectionType() const override { return type; }
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
        NodeTitle *title(Node *node) {
            for(auto *item : childItems())
                if(auto *title = dynamic_cast<NodeTitle*>(item))
                    if(title->GetNode() == node) return title;
            return nullptr;
        }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new FoldTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(12);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    ViewNode *tail;
    ViewNode *deepPage;
    {
        Booting booting;
        tail = root->MakeChild();
        tail->SetHoldView(true);
        tail->SetTitle(QStringLiteral("tail"));
        auto *inner = folder->MakeChild();
        inner->SetFolded(false);
        inner->SetTitle(QStringLiteral("inner"));
        deepPage = inner->MakeChild();
        deepPage->SetHoldView(true);
        deepPage->SetTitle(QStringLiteral("deep page"));
    }
    auto *page = folder->GetChildAt(0);
    table->displayed = page;
    folder->SetFolded(false);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder);
    table->SetCurrent(folder);
    const qreal titleOpacity = table->title(page)->opacity();
    const qreal thumbOpacity = table->thumb(page)->opacity();
    auto item = [&](Node *node) -> AbstractNodeItem* {
        return style != QStringLiteral("GlassStyle") ?
            static_cast<AbstractNodeItem*>(table->thumb(node)) : table->title(node);
    };
    folder->SetFolded(true);
    table->SetCurrent(folder);
    const QRectF foldedTail = item(tail)->boundingRect();
    auto *animation = table->findChild<QVariantAnimation*>(QStringLiteral("foldAnimation"));
    QVERIFY(animation);
    auto ghosts = [&]{
        int count = 0;
        for(auto *item : table->childItems())
            if(dynamic_cast<QGraphicsPixmapItem*>(item)) ++count;
        return count;
    };
    auto toggle = [&](bool folded){
        folder->SetFolded(folded);
        table->OnFoldedChanged(NodeList() << folder);
        if(animation->state() == QAbstractAnimation::Running){
            QCOMPARE(animation->currentTime(), 16);
            animation->setCurrentTime(0);
        }
    };
    auto finish = [&]{ animation->setCurrentTime(animation->duration()); };
    auto clean = [&]{
        return ghosts() == 0 && animation->state() == QAbstractAnimation::Stopped &&
               table->title(page)->opacity() == titleOpacity && table->thumb(page)->opacity() == thumbOpacity;
    };
    auto render = [&](const QString &name){
        QImage image(SCREEN, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        {
            QPainter painter(&image);
            scene.render(&painter);
        }
        const QString directory = qEnvironmentVariable("VANILLA_TEST_ARTIFACTS");
        if(!directory.isEmpty())
            image.save(QDir(directory).filePath(style + QLatin1Char('-') + name + QStringLiteral(".png")));
        return image;
    };
    const QImage foldedFrame = render(QStringLiteral("folded"));

    toggle(false);
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), page);
    QCOMPARE(item(page)->opacity(), 0.0);
    QCOMPARE(table->thumb(page)->boundingRect().center(), table->thumb(folder)->boundingRect().center());
    QCOMPARE(table->thumb(deepPage)->boundingRect().center(), table->thumb(folder)->boundingRect().center());
    const bool titles = table->NodeTitleAreaRect().isValid();
    const QRectF startTitle = table->title(page)->boundingRect();
    const QRectF startDeep = table->title(deepPage)->boundingRect();
    if(titles){
        QCOMPARE(startTitle.center().y(), table->title(folder)->boundingRect().center().y());
        QCOMPARE(startDeep.center().y(), table->title(folder)->boundingRect().center().y());
        QCOMPARE(startTitle.height(), 1.0);
    }
    QCOMPARE(item(tail)->boundingRect(), foldedTail);
    animation->setCurrentTime(60);
    const QRectF middleTail = item(tail)->boundingRect();
    const QRectF middlePage = item(page)->boundingRect();
    const QRectF middleTitle = table->title(page)->boundingRect();
    const QImage unfoldingFrame = render(QStringLiteral("unfolding"));
    QVERIFY(middleTail.top() > foldedTail.top());
    QVERIFY(item(page)->opacity() > 0 && item(page)->opacity() < 1);
    QVERIFY(table->thumb(page)->opacity() > 0 && table->thumb(page)->opacity() < 1);
    finish();
    QVERIFY(clean());
    const QRectF unfoldedTail = item(tail)->boundingRect();
    const QRectF unfoldedPage = item(page)->boundingRect();
    const QImage unfoldedFrame = render(QStringLiteral("unfolded"));
    QVERIFY(unfoldingFrame != foldedFrame);
    QVERIFY(unfoldingFrame != unfoldedFrame);
    QVERIFY(middleTail.top() < unfoldedTail.top());
    QVERIFY(middlePage.height() < unfoldedPage.height());
    const QRectF unfoldedTitle = table->title(page)->boundingRect();
    QCOMPARE(startTitle.left(), unfoldedTitle.left());
    QCOMPARE(startTitle.width(), unfoldedTitle.width());
    QCOMPARE(startDeep.left(), table->title(deepPage)->boundingRect().left());
    QCOMPARE(startDeep.width(), table->title(deepPage)->boundingRect().width());
    QCOMPARE(middleTitle.left(), unfoldedTitle.left());
    QCOMPARE(middleTitle.width(), unfoldedTitle.width());
    if(titles) QVERIFY(middleTitle.height() < unfoldedTitle.height());

    toggle(true);
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), folder);
    QVERIFY(!item(page)->isVisible());
    QVERIFY(ghosts() > 0);
    animation->setCurrentTime(60);
    const QImage foldingFrame = render(QStringLiteral("folding"));
    QVERIFY(foldingFrame != foldedFrame);
    QVERIFY(foldingFrame != unfoldedFrame);
    QVERIFY(item(tail)->boundingRect().top() > foldedTail.top());
    QVERIFY(item(tail)->boundingRect().top() < unfoldedTail.top());
    for(auto *item : table->childItems()){
        if(auto *ghost = dynamic_cast<QGraphicsPixmapItem*>(item)){
            QVERIFY(ghost->opacity() > 0 && ghost->opacity() < 1);
            QVERIFY(ghost->transform().m22() > 0 && ghost->transform().m22() < 1);
            const bool title = ghost->boundingRect().left() >= table->NodeTitleAreaRect().left();
            if(title) QVERIFY(qAbs(ghost->transform().m11() - 1) < 0.01);
            else QVERIFY(ghost->transform().m11() > 0 && ghost->transform().m11() < 1);
            QCOMPARE(ghost->acceptedMouseButtons(), Qt::NoButton);
        }
    }
    animation->setCurrentTime(animation->duration() - 1);
    for(auto *child : table->childItems()){
        if(auto *ghost = dynamic_cast<QGraphicsPixmapItem*>(child)){
            const bool title = ghost->boundingRect().left() >= table->NodeTitleAreaRect().left();
            const QPointF target = title ? table->title(folder)->boundingRect().center() :
                                           table->thumb(folder)->boundingRect().center();
            const QRectF shown = ghost->mapRectToParent(ghost->boundingRect());
            if(title){
                QVERIFY(qAbs(shown.center().y() - target.y()) < 0.01);
                QVERIFY(qAbs(shown.left() - ghost->offset().x()) < 0.01);
                QVERIFY(qAbs(shown.width() - ghost->boundingRect().width()) < 0.01);
            } else {
                QVERIFY(QLineF(shown.center(), target).length() < 0.01);
            }
        }
    }
    finish();
    QVERIFY(clean());
    QCOMPARE(item(tail)->boundingRect(), foldedTail);

    toggle(false);
    animation->setCurrentTime(45);
    toggle(true);
    animation->setCurrentTime(45);
    toggle(false);
    QCOMPARE(ghosts(), 0);
    finish();
    QVERIFY(clean());
    QCOMPARE(item(tail)->boundingRect(), unfoldedTail);
    QCOMPARE(item(page)->boundingRect(), unfoldedPage);

    toggle(true);
    table->ThumbList_RefreshNoScroll();
    QVERIFY(clean());
    QCOMPARE(item(tail)->boundingRect(), foldedTail);
    toggle(false);
    table->SetScroll(table->GetScroll());
    QVERIFY(clean());
    QCOMPARE(item(page)->boundingRect(), unfoldedPage);
    toggle(true);
    table->Resize(SCREEN);
    QVERIFY(clean());
    toggle(false);
    table->Deactivate();
    QVERIFY(clean());
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder);
    table->type = GraphicsTableView::Recursive;
    toggle(true);
    QVERIFY(clean());
    QVERIFY(item(page)->isVisible());
    table->type = GraphicsTableView::Foldable;
    table->ThumbList_RefreshNoScroll();
    toggle(false);
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    finish();
    toggle(true);
    QVERIFY(ghosts() > 0);
    folder->RemoveChild(page);
    page->Delete();
    table->displayed = nullptr;
    animation->setCurrentTime(60);
    QImage frame(SCREEN, QImage::Format_ARGB32_Premultiplied);
    frame.fill(Qt::transparent);
    {
        QPainter painter(&frame);
        scene.render(&painter);
    }
    delete table;
    delete root;
}

void tst_gadgetsframe::aChordOnACardIsTheMapsAndNothingElse(){
    class ChordTable : public GraphicsTableView {
    public:
        int taken = 0;
        int menus = 0;
        NodeCollectionType GetNodeCollectionType() const override { return Foldable; }
        QMenu *CreateNodeMenu() override { ++menus; return nullptr; }
        bool TakeMappedPress(QGraphicsSceneMouseEvent *ev) override {
            ++taken;
            for(Qt::MouseButton button : { Qt::LeftButton, Qt::RightButton })
                if((ev->buttons() | ev->button()) & button) m_TakenButtons.Press(button, true);
            ev->setAccepted(true);
            return true;
        }
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new ChordTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *page = root->GetChildAt(0)->ToViewNode();
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(page);
    Thumbnail *thumb = table->thumb(page);
    QVERIFY(thumb);
    const QPointF at = thumb->sceneBoundingRect().center();
    const auto send = [&](QEvent::Type type, Qt::MouseButton button, Qt::MouseButtons held){
        QGraphicsSceneMouseEvent ev(type);
        ev.setScenePos(at);
        ev.setPos(table->mapFromScene(at));
        ev.setScreenPos(at.toPoint());
        ev.setButton(button);
        ev.setButtons(held);
        ev.setAccepted(false);
        QCoreApplication::sendEvent(&scene, &ev);
    };

    send(QEvent::GraphicsSceneMousePress, Qt::RightButton, Qt::RightButton);
    QVERIFY(scene.mouseGrabberItem() == thumb);
    QCOMPARE(table->taken, 0);
    send(QEvent::GraphicsSceneMousePress, Qt::LeftButton, Qt::RightButton | Qt::LeftButton);
    QCOMPARE(table->taken, 1);
    send(QEvent::GraphicsSceneMouseRelease, Qt::LeftButton, Qt::RightButton);
    send(QEvent::GraphicsSceneMouseRelease, Qt::RightButton, Qt::NoButton);
    QCOMPARE(table->menus, 0);

    send(QEvent::GraphicsSceneMousePress, Qt::LeftButton, Qt::LeftButton);
    send(QEvent::GraphicsSceneMousePress, Qt::RightButton, Qt::LeftButton | Qt::RightButton);
    QCOMPARE(table->taken, 2);
    send(QEvent::GraphicsSceneMouseRelease, Qt::RightButton, Qt::LeftButton);
    QCOMPARE(table->menus, 0);
    send(QEvent::GraphicsSceneMouseRelease, Qt::LeftButton, Qt::NoButton);

    send(QEvent::GraphicsSceneMousePress, Qt::RightButton, Qt::RightButton);
    QCOMPARE(table->taken, 2);
    send(QEvent::GraphicsSceneMouseRelease, Qt::RightButton, Qt::NoButton);
    QCOMPARE(table->menus, 1);
    delete table;
    delete root;
}

void tst_gadgetsframe::foldedDirectoryGlyph(){
    QFETCH(QString, style);
    UseStyle(style);
    class GlyphTable : public GraphicsTableView {
    public:
        NodeCollectionType type = Foldable;
        NodeCollectionType GetNodeCollectionType() const override { return type; }
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GlyphTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    table->Activate(GraphicsTableView::ViewTree);
    auto card = [&]{
        table->SetCurrent(folder);
        Thumbnail *thumb = table->thumb(folder);
        if(!thumb) return QImage();
        const QRect rect = thumb->sceneBoundingRect().toAlignedRect();
        QImage image(rect.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        scene.render(&painter, QRectF(QPointF(), rect.size()), rect);
        return image;
    };
    folder->SetFolded(true);
    const QImage folded = card();
    folder->SetFolded(false);
    const QImage unfolded = card();
    table->type = GraphicsTableView::Recursive;
    const QImage plain = card();
    QVERIFY(!folded.isNull());
    QCOMPARE(unfolded.size(), folded.size());
    QCOMPARE(plain.size(), folded.size());
    QVERIFY(folded != unfolded);
    QVERIFY(folded != plain);
    QVERIFY(unfolded != plain);
    delete table;
    delete root;
}

void tst_gadgetsframe::cardsAnswerTheMouseOnlyWhereTheyAreDrawn(){
    QFETCH(QString, style);
    UseStyle(style);
    class HitTable : public GraphicsTableView {
    public:
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new HitTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(1));
    Thumbnail *thumb = table->thumb(folder->GetChildAt(1));
    QVERIFY(thumb);
    const QRectF cell = thumb->boundingRect();
    const QRectF hit = thumb->shape().boundingRect();
    QVERIFY(cell.contains(hit));
    if(style == QStringLiteral("FlatStyle")){
        const qreal dx = table->ScaleByDevice(FlatStyle::m_ThumbnailPaddingX);
        const qreal dy = table->ScaleByDevice(FlatStyle::m_ThumbnailPaddingY);
        QVERIFY(dx > 0 && dy > 0);
        QCOMPARE(hit, cell.adjusted(dx, dy, -dx, -dy));
    } else if(style == QStringLiteral("PlainStyle")){
        const qreal margin = table->ScaleByDevice(PlainStyle::m_CardMargin);
        QVERIFY(margin > 0);
        QCOMPARE(hit, cell.adjusted(margin, margin, -margin, -margin));
    } else {
        QCOMPARE(hit, cell);
    }
    const QPointF centre = thumb->mapToScene(cell.center());
    const QPointF corner = thumb->mapToScene(cell.topLeft() + QPointF(1, 1));
    QCOMPARE(scene.itemAt(centre, QTransform()), static_cast<QGraphicsItem*>(thumb));
    QGraphicsItem *atCorner = scene.itemAt(corner, QTransform());
    if(style != QStringLiteral("GlassStyle")){
        QCOMPARE(atCorner, static_cast<QGraphicsItem*>(table));
    } else {
        QCOMPARE(atCorner, static_cast<QGraphicsItem*>(thumb));
    }
    delete table;
    delete root;
}

void tst_gadgetsframe::closeButtonKeepsTheCardItHangsOn(){
    QFETCH(QString, style);
    UseStyle(style);
    QVERIFY(GraphicsTableView::EnableCloseButton());
    class HoverTable : public GraphicsTableView {
    public:
        Thumbnail *thumb(Node *node) {
            for(auto *item : childItems())
                if(auto *thumb = dynamic_cast<Thumbnail*>(item))
                    if(thumb->GetNode() == node) return thumb;
            return nullptr;
        }
        CloseButton *closeButton() {
            for(auto *item : childItems())
                if(auto *button = dynamic_cast<CloseButton*>(item)) return button;
            return nullptr;
        }
        Node *hoveredNode() const { return GetHoveredNode(); }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new HoverTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *node = folder->GetChildAt(1);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(node);
    Thumbnail *thumb = table->thumb(node);
    QVERIFY(thumb);
    CloseButton *button = table->closeButton();
    QVERIFY(button);
    auto hover = [&](const QPointF &scenePos){
        QGraphicsSceneHoverEvent ev(QEvent::GraphicsSceneHoverMove);
        ev.setScenePos(scenePos);
        QApplication::sendEvent(&scene, &ev);
    };
    const QRectF cell = thumb->boundingRect();
    hover(thumb->mapToScene(cell.center()));
    QCOMPARE(table->hoveredNode(), node);
    QVERIFY(button->isVisible());
    const QRectF buttonRect = button->boundingRect();
    QVERIFY(cell.contains(buttonRect));
    hover(QPointF(buttonRect.center().x(), cell.top() + 1));
    if(style != QStringLiteral("GlassStyle")){
        QCOMPARE(table->hoveredNode(), static_cast<Node*>(nullptr));
    } else {
        QCOMPARE(table->hoveredNode(), node);
    }
    hover(buttonRect.center());
    QCOMPARE(button->GetState(), GraphicsButton::Hovered);
    QCOMPARE(table->hoveredNode(), node);

    auto painted = [&](){
        const QRectF rect = button->boundingRect();
        QImage image(rect.size().toSize() + QSize(2, 2), QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.translate(QPointF(1, 1) - rect.topLeft());
        button->paint(&painter, nullptr, nullptr);
        painter.end();
        return image.pixelColor(3, image.height() / 2);
    };
    QCOMPARE(painted().rgb(), Theme::Color(Theme::VanillaPageAccent).rgb());
    hover(thumb->mapToScene(cell.center()));
    QCOMPARE(button->GetState(), GraphicsButton::NotHovered);
    const QColor quiet = painted();
    const QColor ground = Theme::Color(Theme::VanillaPageBackground);
    QCOMPARE(quiet.alpha(), 204);
    QVERIFY(qAbs(quiet.red() - ground.red()) <= 1 && qAbs(quiet.green() - ground.green()) <= 1
            && qAbs(quiet.blue() - ground.blue()) <= 1);
    delete table;
    delete root;
}

void tst_gadgetsframe::styleSwitchRestoresOpacity(){
    class FoldTable : public GraphicsTableView {
    public:
        NodeCollectionType GetNodeCollectionType() const override { return Foldable; }
    };
    UseStyle(QStringLiteral("GlassStyle"));
    QGraphicsScene scene;
    auto *table = new FoldTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(2);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    folder->SetFolded(false);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder);
    table->ThumbList_RefreshNoScroll();
    QList<AbstractNodeItem*> cached;
    for(auto *child : table->childItems()){
        if(auto *item = dynamic_cast<AbstractNodeItem*>(child))
            if(item->GetNode() == folder->GetChildAt(0)) cached.append(item);
    }
    QCOMPARE(cached.size(), 2);
    for(auto *item : cached) QCOMPARE(item->opacity(), 0.8);
    for(const QString &style : {QStringLiteral("FlatStyle"), QStringLiteral("PlainStyle"), QStringLiteral("GlassStyle")}){
        UseStyle(style);
        table->ThumbList_RefreshNoScroll();
        for(auto *item : cached)
            QCOMPARE(item->opacity(), style != QStringLiteral("GlassStyle") ? 1.0 : 0.8);
    }
    folder->SetFolded(true);
    table->OnFoldedChanged(NodeList() << folder);
    folder->SetFolded(false);
    table->OnFoldedChanged(NodeList() << folder);
    auto *animation = table->findChild<QVariantAnimation*>(QStringLiteral("foldAnimation"));
    QVERIFY(animation);
    animation->setCurrentTime(60);
    for(auto *item : cached) QVERIFY(item->opacity() < 0.8);
    UseStyle(QStringLiteral("FlatStyle"));
    table->ThumbList_RefreshNoScroll();
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    for(auto *item : cached) QCOMPARE(item->opacity(), 1.0);
    QTest::qWait(200);
    for(auto *item : cached) QCOMPARE(item->opacity(), 1.0);
    delete table;
    delete root;
}

void tst_gadgetsframe::initTestCase(){
    TestSupport::SilenceDebugOutput();
    GraphicsTableView::LoadSettings();
    TreeBank::Initialize();
}

void tst_gadgetsframe::theTabListIsNotDrawnOnOpenGLThroughATranslucentWindow(){
    Settings &s = Application::GlobalSettings();
    const QString key = QStringLiteral("application/@Viewport");
    const QVariant before = s.value(key);
    const struct { const char *value; bool translucent; bool expected; } rows[] = {
        { "Widget",       false, false },
        { "OpenGLWidget", false, true  },
        { "GLWidget",     false, true  },
        { "OpenGLWidget", true,  false },
        { "GLWidget",     true,  false },
    };
    for(const auto &row : rows){
        s[key] = QString::fromLatin1(row.value);
        TreeBank::LoadSettings();
        TranslucentWindow window(row.translucent);
        QVERIFY2(TreeBank::DrawsOnOpenGL() == row.expected, row.value);
    }
    if(before.isValid()) s[key] = before; else s.remove(key);
    TreeBank::LoadSettings();
}

void tst_gadgetsframe::applyCollectionSetting(){
    class Table : public Gadgets {
    public:
        int refreshes = 0;
        bool ThumbList_Refresh() override { ++refreshes; return true; }
    };
    const QString key = QStringLiteral("gadgets/thumblist/@NodeCollectionType");
    auto &settings = Application::GlobalSettings();
    const QVariant before = settings.value(key);
    const auto restore = qScopeGuard([&]{
        if(before.isValid()) settings.setValue(key, before);
        else settings.remove(key);
        GraphicsTableView::LoadSettings();
    });
    for(auto mode : {GraphicsTableView::ViewTree, GraphicsTableView::TrashTree,
                     GraphicsTableView::AccessKey}){
        for(bool visible : {false, true}){
            Table table;
            table.m_DisplayType = mode;
            table.setVisible(visible);
            table.SetStat({QStringLiteral("2"), QStringLiteral("0.75")});
            for(auto type : {GraphicsTableView::Foldable, GraphicsTableView::Flat,
                             GraphicsTableView::Recursive}){
                settings.setValue(key, GraphicsTableView::NodeCollectionTypeName(type));
                GraphicsTableView::LoadSettings();
                table.refreshes = 0;
                table.ApplyNodeCollectionTypeSetting();
                QCOMPARE(table.GetStat().first().toInt(), int(type));
                QCOMPARE(table.GetZoomFactor(), 0.75f);
                QCOMPARE(table.refreshes, visible && mode != GraphicsTableView::AccessKey ? 1 : 0);
                QCOMPARE(table.GetNodeCollectionType(), !visible || mode == GraphicsTableView::AccessKey
                         ? GraphicsTableView::Flat : type);
                Gadgets restored;
                restored.SetStat(table.GetStat());
                QCOMPARE(restored.GetStat(), table.GetStat());
            }
        }
    }
}

void tst_gadgetsframe::collectionSettingRebuildsVisibleNodes(){
    class Table : public Gadgets {
    public:
        int count() const { return m_DisplayThumbnails.size(); }
    };
    const QString key = QStringLiteral("gadgets/thumblist/@NodeCollectionType");
    auto &settings = Application::GlobalSettings();
    const QVariant before = settings.value(key);
    const auto restore = qScopeGuard([&]{
        if(before.isValid()) settings.setValue(key, before);
        else settings.remove(key);
        GraphicsTableView::LoadSettings();
    });
    auto *root = MakeDirectory(2);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    folder->SetFolded(false);
    {
        Table table;
        table.Resize(SCREEN);
        table.m_DisplayType = GraphicsTableView::ViewTree;
        table.show();
        table.SetStat({"0", "1"});
        table.SetCurrent(folder);
        QCOMPARE(table.count(), 1);
        settings.setValue(key, "Recursive");
        GraphicsTableView::LoadSettings();
        table.ApplyNodeCollectionTypeSetting();
        QCOMPARE(table.count(), 3);
        folder->SetFolded(true);
        settings.setValue(key, "Foldable");
        GraphicsTableView::LoadSettings();
        table.ApplyNodeCollectionTypeSetting();
        QCOMPARE(table.count(), 1);
    }
    delete root;
}

void tst_gadgetsframe::savedCollectionType_data(){
    QTest::addColumn<QStringList>("saved");
    QTest::addColumn<int>("expected");
    for(const QString &value : { QStringLiteral("0"), QStringLiteral("2"),
                                QStringLiteral("3"), QStringLiteral("1"),
                                QStringLiteral("-1"), QStringLiteral("99"),
                                QStringLiteral("invalid") }){
        const int expected = value == QStringLiteral("2") ? 2
                           : value == QStringLiteral("3") ? 3 : 0;
        QTest::newRow(qPrintable(value + QStringLiteral("-two-fields")))
            << (QStringList() << value << QStringLiteral("0.75")) << expected;
        QTest::newRow(qPrintable(value + QStringLiteral("-legacy-three-fields")))
            << (QStringList() << value << QStringLiteral("99") << QStringLiteral("0.75")) << expected;
    }
}

void tst_gadgetsframe::savedCollectionType(){
    QFETCH(QStringList, saved);
    QFETCH(int, expected);
    QCOMPARE(static_cast<int>(GraphicsTableView::Flat), 0);
    QCOMPARE(static_cast<int>(GraphicsTableView::Recursive), 2);
    QCOMPARE(static_cast<int>(GraphicsTableView::Foldable), 3);
    Gadgets table(nullptr);
    table.SetStat(saved);
    QCOMPARE(table.GetStat().first().toInt(), expected);
    QCOMPARE(table.GetZoomFactor(), 0.75f);
    const QStringList normalized = table.GetStat();
    table.SetStat(QStringList());
    QCOMPARE(table.GetStat(), normalized);
    table.SetStat(normalized);
    QCOMPARE(table.GetStat(), normalized);
}

void tst_gadgetsframe::collectionMenuAndCycle(){
    class Table : public GraphicsTableView {
    public:
        Table(){ m_DisplayType = ViewTree; }
        NodeCollectionType type = Flat;
        int refreshes = 0;
        NodeCollectionType GetNodeCollectionType() const override { return type; }
        void SetNodeCollectionType(NodeCollectionType value) override { type = value; }
        bool ThumbList_Refresh() override { ++refreshes; return true; }
        using GraphicsTableView::CreateNodeCollectionTypeMenu;
        using GraphicsTableView::ThumbList_SwitchNodeCollectionType;
        using GraphicsTableView::ThumbList_SwitchNodeCollectionTypeReverse;
    } table;
    for(auto expected : { GraphicsTableView::Recursive, GraphicsTableView::Foldable,
                          GraphicsTableView::Flat }){
        QVERIFY(table.ThumbList_SwitchNodeCollectionType());
        QCOMPARE(table.type, expected);
    }
    for(auto expected : { GraphicsTableView::Foldable, GraphicsTableView::Recursive,
                          GraphicsTableView::Flat }){
        QVERIFY(table.ThumbList_SwitchNodeCollectionTypeReverse());
        QCOMPARE(table.type, expected);
    }
    QCOMPARE(table.refreshes, 6);
    QMenu parent;
    QMenu *menu = table.CreateNodeCollectionTypeMenu(&parent);
    QCOMPARE(menu->actions().size(), 3);
    const QList<int> values = { 0, 2, 3 };
    for(int i = 0; i < values.size(); ++i){
        QAction *action = menu->actions().at(i);
        QCOMPARE(action->data().toInt(), values.at(i));
        QCOMPARE(action->isChecked(), i == 0);
    }
    for(QAction *action : menu->actions()){
        action->trigger();
        QCOMPARE(static_cast<int>(table.type), action->data().toInt());
    }
    QCOMPARE(table.refreshes, 9);
}

namespace {
    void TakeOutOfTree(Node *nd){
        nd->GetParent()->RemoveChild(nd);
        nd->SetParent(nullptr);
    }
}

QString tst_gadgetsframe::KeptAbout(GraphicsTableView *table, const QSet<Node*> &going){
        QStringList found;
        for(Node *nd : table->m_ThumbnailCache.keys()) if(going.contains(nd)) found << QStringLiteral("thumbnail cache");
        for(Node *nd : table->m_NodeTitleCache.keys()) if(going.contains(nd)) found << QStringLiteral("title cache");
        for(Thumbnail *t : table->m_DisplayThumbnails) if(going.contains(t->GetNode())) found << QStringLiteral("display");
        for(NodeTitle *t : table->m_DisplayNodeTitles) if(going.contains(t->GetNode())) found << QStringLiteral("display titles");
        for(Node *nd : table->m_NodesRegister) if(going.contains(nd)) found << QStringLiteral("register");
        if(going.contains(table->m_CurrentNode)) found << QStringLiteral("current");
        if(going.contains(table->m_DummyViewNode->GetParent())) found << QStringLiteral("empty place");
        if(going.contains(table->m_CloseButton->GetNode())) found << QStringLiteral("close button");
        if(going.contains(table->m_CloneButton->GetNode())) found << QStringLiteral("clone button");
        if(going.contains(table->m_SoundButton->GetNode())) found << QStringLiteral("sound button");
        if(going.contains(table->m_InPlaceNotifier->GetNode())) found << QStringLiteral("notifier");
        return found.join(QStringLiteral(", "));
}

void tst_gadgetsframe::theTableLetsGoOfEverythingAboutALeavingNode(){
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));
    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = MakeDirectory(6);
    Node *folder = root->GetChildAt(0);
    Node *current = folder->GetChildAt(2);
    Node *hovered = folder->GetChildAt(3);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(current);

    Thumbnail *thumb = table->m_ThumbnailCache.value(hovered);
    QVERIFY(thumb);
    table->m_CloseButton->SetItem(thumb);
    table->m_CloneButton->SetItem(thumb);
    table->m_SoundButton->SetItem(thumb);
    table->m_InPlaceNotifier->SetNode(hovered);
    GraphicsTableView::m_SharedSelection << current << hovered;

    const QSet<Node*> going = QSet<Node*>() << current << hovered;
    TakeOutOfTree(current);
    TakeOutOfTree(hovered);
    const int stays = folder->ChildrenLength();

    table->LetGoOf(going, folder);
    QCOMPARE(KeptAbout(table, going), QString());
    QVERIFY(table->m_CurrentNode == table->m_DummyViewNode);
    QVERIFY(table->m_DummyViewNode->GetParent() == folder);
    QCOMPARE(table->m_DisplayThumbnails.length(), stays);

    delete current;
    delete hovered;
    QImage image(SCREEN, QImage::Format_ARGB32_Premultiplied);
    QPainter painter(&image);
    scene.render(&painter);
    painter.end();

    table->Deactivate();
    GraphicsTableView::m_SharedSelection.clear();
    delete root;
}

void tst_gadgetsframe::anInactiveTableLetsGoAsWell(){
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));
    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = MakeDirectory(4);
    Node *folder = root->GetChildAt(0);
    Node *leaving = folder->GetChildAt(1);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    table->Deactivate();
    QVERIFY(table->m_ThumbnailCache.contains(leaving));

    const QSet<Node*> going = QSet<Node*>() << leaving;
    TakeOutOfTree(leaving);
    table->LetGoOf(going, folder);
    QCOMPARE(KeptAbout(table, going), QString());
    delete leaving;

    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    QCOMPARE(table->m_DisplayThumbnails.length(), folder->ChildrenLength());
    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::theTrashDeletesForGoodOnlyWhenTheUserSaysSo(){
    if(!TreeBank::GetTrashRoot()) TreeBank::Initialize();
    ViewNode *trash = TreeBank::GetTrashRoot();
    QVERIFY(trash->HasNoChildren());
    auto tab = [](ViewNode *parent, const QString &name){
        ViewNode *vn = parent->MakeChild();
        vn->SetHoldView(true);
        vn->SetTitle(name);
        vn->SetUrl(QUrl(QStringLiteral("https://example.com/") + name));
        return vn;
    };
    ViewNode *folder;
    ViewNode *inner;
    ViewNode *inner2;
    ViewNode *loose;
    {
        Booting booting;
        folder = trash->MakeChild();
        folder->SetTitle(QStringLiteral("folder"));
        inner = tab(folder, QStringLiteral("inner"));
        inner2 = tab(folder, QStringLiteral("inner2"));
        loose = tab(trash, QStringLiteral("loose"));
    }

    class RecursiveTable : public GraphicsTableView {
    public:
        NodeCollectionType GetNodeCollectionType() const override { return Recursive;}
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));
    GraphicsTableView *table = new RecursiveTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    table->Activate(GraphicsTableView::ViewTree);
    table->m_DisplayType = GraphicsTableView::TrashTree;
    table->SetCurrent(loose);
    QVERIFY(table->IsDisplayingTrashTree());
    QSet<Node*> shown;
    for(Thumbnail *thumb : table->m_DisplayThumbnails) shown << thumb->GetNode();
    QCOMPARE(shown, QSet<Node*>() << folder << inner << inner2 << loose);

    int askedAbout = -1;
    bool answer = false;
    TreeBank::SetDiscardConfirmer([&](int count){ askedAbout = count; return answer; });
    const auto unhook = qScopeGuard([]{ TreeBank::SetDiscardConfirmer(nullptr); });

    GraphicsTableView::m_SharedSelection << table->m_DummyViewNode;
    QVERIFY(!table->ThumbList_DeleteNode());
    QTest::qWait(50);
    QCOMPARE(askedAbout, -1);

    GraphicsTableView::m_SharedSelection = NodeList() << folder << inner << inner2 << loose << loose;
    QVERIFY(table->ThumbList_DeleteNode());
    QTRY_COMPARE_WITH_TIMEOUT(askedAbout, 3, 1000);
    QTest::qWait(50);
    QCOMPARE(trash->GetChildren(), NodeList() << folder << loose);
    QCOMPARE(table->m_DisplayThumbnails.length(), 4);
    QCOMPARE(GraphicsTableView::m_SharedSelection.length(), 4);

    askedAbout = -1;
    QVERIFY(table->DeleteNodes(NodeList() << folder << inner2 << loose));
    QTRY_COMPARE_WITH_TIMEOUT(askedAbout, 2, 1000);
    askedAbout = -1;
    QVERIFY(!table->DeleteNodes(NodeList() << folder));
    QTest::qWait(50);
    QCOMPARE(askedAbout, -1);

    answer = true;
    askedAbout = -1;
    GraphicsTableView::m_SharedSelection = NodeList() << folder;
    QVERIFY(table->ThumbList_DeleteOtherNode());
    GraphicsTableView::m_SharedSelection.clear();
    table->Deactivate();
    delete table;
    QTRY_COMPARE_WITH_TIMEOUT(trash->GetChildren(), NodeList() << folder, 1000);
    QCOMPARE(askedAbout, 3);
    QVERIFY(folder->HasNoChildren());

    bool settledWhileThere = true;
    bool settled = false;
    TreeBank::DiscardFromTrashAsked(QList<quint64>() << folder->GetSerial(), 1, QString(),
                                    [&](){ settled = true; settledWhileThere = trash->GetChildren().contains(folder); });
    QTRY_VERIFY_WITH_TIMEOUT(settled, 1000);
    QVERIFY(!settledWhileThere);
    QVERIFY(trash->HasNoChildren());
}

void tst_gadgetsframe::thePageIsDrawnBehindNodesButNotBehindAccessKeys(){
    QVERIFY(!Gadgets::DrawsBackdrop(false, false, true));
    QVERIFY(!Gadgets::DrawsBackdrop(false, false, false));
    QVERIFY( Gadgets::DrawsBackdrop(true, true,  true));
    QVERIFY(!Gadgets::DrawsBackdrop(true, true,  false));
    QVERIFY( Gadgets::DrawsBackdrop(true, false, true));
    QVERIFY( Gadgets::DrawsBackdrop(true, false, false));
}

void tst_gadgetsframe::theBackdropBlurSoftensAnEdgeAndNothingElse(){
    const int radius = 24;
    const QSize size(400, 200);

    QImage edge(size, QImage::Format_ARGB32_Premultiplied);
    edge.setDevicePixelRatio(1.5);
    edge.fill(Qt::white);
    for(int y = 0; y < size.height(); y++)
        for(int x = 0; x < size.width() / 2; x++)
            edge.setPixel(x, y, qRgb(0, 0, 0));

    const QImage blurred = Gadgets::BlurBackdrop(edge, radius);
    QCOMPARE(blurred.size(), size);
    QCOMPARE(blurred.devicePixelRatio(), 1.5);

    const int y = size.height() / 2;
    const auto grey = [&](int x){ return qGray(blurred.pixel(x, y));};
    QVERIFY(grey(10) <= 2);
    QVERIFY(grey(size.width() - 10) >= 253);
    QVERIFY2(qAbs(grey(200) - 128) <= 24, qPrintable(QString::number(grey(200))));
    QVERIFY2(grey(200 - radius) > 4 && grey(200 - radius) < 80,
             qPrintable(QString::number(grey(200 - radius))));
    QVERIFY2(grey(200 + radius) > 175 && grey(200 + radius) < 251,
             qPrintable(QString::number(grey(200 + radius))));
    for(int x = 150; x < 250; x++)
        QVERIFY2(grey(x) <= grey(x + 1) + 1, qPrintable(QString::number(x)));

    QImage strip(size, QImage::Format_ARGB32_Premultiplied);
    strip.fill(Qt::transparent);
    for(int y2 = 0; y2 < size.height(); y2++)
        for(int x = 0; x < size.width() / 2; x++)
            strip.setPixel(x, y2, qRgb(200, 40, 40));
    const QImage soft = Gadgets::BlurBackdrop(strip, radius)
        .convertToFormat(QImage::Format_ARGB32_Premultiplied);
    for(int x = 0; x < size.width(); x += 7){
        const QRgb p = soft.pixel(x, y);
        QVERIFY(qRed(p) <= qAlpha(p) && qGreen(p) <= qAlpha(p) && qBlue(p) <= qAlpha(p));
    }
    QCOMPARE(qAlpha(soft.pixel(size.width() - 10, y)), 0);

    QVERIFY(Gadgets::BlurBackdrop(QImage(), radius).isNull());
    QCOMPARE(Gadgets::BlurBackdrop(edge, 0), edge);
}

void tst_gadgetsframe::theVeilAndTheRestAreTheWholeBackground_data(){
    QTest::addColumn<QString>("style");
    QTest::addColumn<bool>("translucent");
    for(const QString &style : {QStringLiteral("GlassStyle"), QStringLiteral("FlatStyle"),
                                QStringLiteral("PlainStyle")}){
        QTest::newRow(qPrintable(style)) << style << false;
        QTest::newRow(qPrintable(style + QStringLiteral(" translucent"))) << style << true;
    }
}

void tst_gadgetsframe::theVeilAndTheRestAreTheWholeBackground(){
    QFETCH(QString, style);
    QFETCH(bool, translucent);
    UseStyle(style);
    TranslucentWindow window(translucent);
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    const bool frameRate = GraphicsTableView::m_EnableFrameRate;
    const auto restore = qScopeGuard([frameRate]{
        GraphicsTableView::m_EnableFrameRate = frameRate;
    });
    GraphicsTableView::m_EnableFrameRate = true;
    table->m_CurrentFrameRate = 59;
    auto *root = MakeDirectory(1);
    GadgetsStyle *skin = GraphicsTableView::GetStyle();

    const auto expected = [&]() -> QColor {
        const bool nodes = table->IsDisplayingNode();
        if(style == QStringLiteral("GlassStyle"))
            return Theme::Color(Theme::GlassOverlayBackground, nodes ? 170 : 100);
        if(style == QStringLiteral("PlainStyle") && nodes)
            return translucent ? Theme::Color(Theme::PlainSurface, 170)
                               : Theme::Color(Theme::PlainSurface);
        return Theme::Color(Theme::FlatOverlayBackground, nodes ? 170 : 100);
    };
    const auto compare = [&](){
        QCOMPARE(skin->BackgroundVeil(table), expected());
        QImage whole(SCREEN, QImage::Format_ARGB32_Premultiplied);
        whole.fill(QColor(200, 40, 40, 180));
        QImage split = whole;
        QImage once = whole;
        {
            QPainter painter(&once);
            painter.fillRect(QRect(QPoint(), SCREEN), expected());
        }
        {
            QPainter painter(&whole);
            skin->RenderBackground(table, &painter);
        }
        {
            QPainter painter(&split);
            painter.fillRect(QRect(QPoint(), SCREEN), skin->BackgroundVeil(table));
            skin->RenderBackgroundOverVeil(table, &painter);
        }
        QVERIFY(skin->BackgroundVeil(table).alpha() > 0);
        QCOMPARE(split, whole);
        const QPoint middle(SCREEN.width() / 2, SCREEN.height() / 2);
        QCOMPARE(whole.pixel(middle), once.pixel(middle));
    };

    QVERIFY(!table->IsDisplayingNode());
    compare();
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->ToViewNode()->GetChildAt(0));
    QVERIFY(table->IsDisplayingNode());
    compare();

    table->Deactivate();
    delete table;
    delete root;
}

namespace {
    struct ScrolledTable {
        QGraphicsScene scene;
        GraphicsTableView *table;
        ViewNode *root;
        ScrolledTable(){
            UseStyle(QStringLiteral("PlainStyle"));
            scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
            table = new GraphicsTableView(nullptr);
            scene.addItem(table);
            table->Resize(QSizeF(SCREEN));
            root = MakeDirectory(400);
            table->Activate(GraphicsTableView::ViewTree);
            table->SetCurrent(root->GetChildAt(0)->ToViewNode()->GetChildAt(0));
            table->SetScroll(0.0);
            table->ResetTargetScroll();
        }
        ~ScrolledTable(){
            tst_gadgetsframe::StopScroll(table);
            table->Deactivate();
            delete table;
            delete root;
        }
    };
}

void tst_gadgetsframe::aScrollIsSteppedByItsOwnClockToTheEnd(){
    ScrolledTable t;
    GraphicsTableView *table = t.table;
    const qreal to = qMin<qreal>(table->MaxScroll(), 70.0);
    QVERIFY(to > 0);

    StartScroll(table, to);
    QCOMPARE(table->m_ScrollAnimation->state(), QAbstractAnimation::Paused);
    QVERIFY(table->m_ScrollPump.isActive());
    QVERIFY(table->m_CurrentScroll > 0 && table->m_CurrentScroll < to);

    QTRY_COMPARE_WITH_TIMEOUT(table->m_ScrollAnimation->state(),
                              QAbstractAnimation::Stopped, 3000);
    QCOMPARE(table->m_CurrentScroll, to);
    QCOMPARE(table->m_TargetScroll, to);
    QVERIFY(!table->m_ScrollPump.isActive());

    StartScroll(table, 0.0);
    const qreal first = table->m_CurrentScroll;
    QVERIFY(first < to);
    StartScroll(table, 30.0);
    QCOMPARE(table->m_ScrollAnimation->state(), QAbstractAnimation::Paused);
    QTRY_COMPARE_WITH_TIMEOUT(table->m_CurrentScroll, 30.0, 3000);
}

void tst_gadgetsframe::aFrameDrawnStepsTheScroll(){
    ScrolledTable t;
    GraphicsTableView *table = t.table;
    const qreal to = qMin<qreal>(table->MaxScroll(), 70.0);
    StartScroll(table, to);
    table->m_ScrollPump.stop();
    const qreal before = table->m_CurrentScroll;

    QTest::qWait(30);
    QCoreApplication::processEvents();
    QCOMPARE(table->m_CurrentScroll, before);

    QImage frame(SCREEN, QImage::Format_ARGB32_Premultiplied);
    {
        QPainter painter(&frame);
        table->paint(&painter, nullptr, nullptr);
    }
    QCoreApplication::processEvents();
    QVERIFY2(table->m_CurrentScroll > before,
             qPrintable(QStringLiteral("%1 -> %2").arg(before).arg(table->m_CurrentScroll)));
    QCOMPARE(table->m_ScrollAnimation->state(), QAbstractAnimation::Paused);
}

void tst_gadgetsframe::eachKindOfNodeHasItsMark(){
    const auto check = [](bool dir, bool loaded, bool foldable, bool folded, const char *name){
        for(const bool light : { false, true }){
            const QString path = QStringLiteral(":/resources/%1%2.png")
                .arg(QLatin1String(name), light ? QStringLiteral("w") : QString());
            const QImage wanted = Theme::Icon(path).pixmap(16, 16).toImage();
            QVERIFY2(!wanted.isNull(), qPrintable(path));
            QVERIFY2(Theme::NodeMark(dir, loaded, foldable, folded, light).pixmap(16, 16).toImage() == wanted,
                     qPrintable(path));
        }
    };
    for(const bool foldable : { false, true })
        for(const bool folded : { false, true }){
            check(false, false, foldable, folded, "blank");
            check(false, true,  foldable, folded, "page");
        }
    for(const bool loaded : { false, true }){
        check(true, loaded, false, false, "folder");
        check(true, loaded, false, true,  "folder");
        check(true, loaded, true,  true,  "folded");
        check(true, loaded, true,  false, "unfolded");
    }
}

void tst_gadgetsframe::takingTheScrollBarStopsTheScroll(){
    ScrolledTable t;
    GraphicsTableView *table = t.table;
    const qreal to = qMin<qreal>(table->MaxScroll(), 70.0);
    StartScroll(table, to);
    QCOMPARE(table->m_ScrollAnimation->state(), QAbstractAnimation::Paused);

    QGraphicsSceneMouseEvent press(QEvent::GraphicsSceneMousePress);
    press.setButton(Qt::LeftButton);
    press.setButtons(Qt::LeftButton);
    t.scene.sendEvent(table->m_ScrollIndicator, &press);

    QCOMPARE(table->m_ScrollAnimation->state(), QAbstractAnimation::Stopped);
    const qreal at = table->m_CurrentScroll;
    QCOMPARE(table->m_TargetScroll, at);
    QTest::qWait(60);
    QCOMPARE(table->m_CurrentScroll, at);
}

void tst_gadgetsframe::aZoomCarriesTheCardsFromWhereTheyAreDrawn_data(){ StyleData();}
void tst_gadgetsframe::aZoomCarriesTheCardsFromWhereTheyAreDrawn(){
    QFETCH(QString, style);
    UseStyle(style);
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    ViewNode *root = MakeDirectory(60);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));
    auto *animation = table->findChild<QVariantAnimation*>(QStringLiteral("foldAnimation"));
    QVERIFY(animation);

    const QRectF screen(QPointF(0, 0), QSizeF(SCREEN));
    const auto drawn = [&]{
        QList<QRectF> rects;
        for(const Thumbnail *thumb : std::as_const(table->m_DisplayThumbnails)) rects << thumb->boundingRect();
        for(const NodeTitle *title : std::as_const(table->m_DisplayNodeTitles)) rects << title->boundingRect();
        return rects;
    };
    const auto placed = [&]{
        QList<QRectF> rects;
        for(int i = 0; i < table->m_DisplayThumbnails.length(); i++)
            rects << table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i);
        for(int i = 0; i < table->m_DisplayNodeTitles.length(); i++)
            rects << table->ComputeRect(static_cast<const NodeTitle*>(nullptr), i);
        return rects;
    };
    const auto startsFrom = [&](const QList<QRectF> &from){
        const QList<QRectF> now = drawn(), to = placed();
        int moving = 0;
        for(int i = 0; i < now.length(); i++){
            const bool shown = from[i].intersects(screen) || to[i].intersects(screen);
            if(now[i] != (shown ? from[i] : to[i])) return -1;
            if(shown && from[i] != to[i]) moving++;
        }
        return moving;
    };

    const auto layoutAt = [&](float zoom){
        const float now = std::exchange(table->m_CurrentThumbnailZoomFactor, zoom);
        int col = 0, line = 0, width = 0, height = 0;
        GraphicsTableView::GetStyle()->ComputeContentsLayout(table, col, line, width, height);
        table->m_CurrentThumbnailZoomFactor = now;
        return QList<int>{col, width, height};
    };
    const auto outMoves = [&]{
        const auto levels = View::GetZoomFactorLevels();
        const int level = levels.indexOf(table->m_CurrentThumbnailZoomFactor);
        return layoutAt(levels[level]) != layoutAt(levels[level - 1]);
    };
    while(!outMoves()){
        QVERIFY(table->ThumbList_ZoomOut());
        QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    }

    const QList<QRectF> before = drawn();
    QCOMPARE(before, placed());
    QVERIFY(table->ThumbList_ZoomOut());
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    QCOMPARE(animation->currentTime(), 16);
    animation->setCurrentTime(0);
    QVERIFY(startsFrom(before) > 0);

    animation->setCurrentTime(60);
    const QList<QRectF> midway = drawn();
    QVERIFY(midway != before && midway != placed());
    QVERIFY(table->ThumbList_ZoomIn());
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    animation->setCurrentTime(0);
    QVERIFY(startsFrom(midway) > 0);

    animation->setCurrentTime(animation->duration());
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QCOMPARE(drawn(), placed());
    QCOMPARE(drawn(), before);

    int kept = 0;
    for(int i = 0; i < 12; i++){
        table->FinishFoldAnimation();
        const auto levels = View::GetZoomFactorLevels();
        const int level = levels.indexOf(table->m_CurrentThumbnailZoomFactor);
        const bool nextStays = layoutAt(levels[level - 1]) == layoutAt(levels[level - 2]);
        QVERIFY(table->ThumbList_ZoomOut());
        if(!nextStays || animation->state() != QAbstractAnimation::Running) continue;
        animation->setCurrentTime(80);
        const QList<QRectF> shown = drawn();
        QVERIFY(table->ThumbList_ZoomOut());
        QCOMPARE(animation->currentTime(), 80);
        QCOMPARE(drawn(), shown);
        kept++;
    }
    if(style != QLatin1String("GlassStyle")) QVERIFY(kept > 0);
    table->FinishFoldAnimation();
    while(table->m_CurrentThumbnailZoomFactor < 1.0f) QVERIFY(table->ThumbList_ZoomIn());
    while(!outMoves()) QVERIFY(table->ThumbList_ZoomOut());
    table->FinishFoldAnimation();

    Thumbnail *held = table->m_DisplayThumbnails[1];
    held->setPos(30, 20);
    const QRectF at = held->sceneBoundingRect();
    QVERIFY(table->ThumbList_ZoomOut());
    animation->setCurrentTime(0);
    QCOMPARE(held->sceneBoundingRect(), at);

    table->Deactivate();
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QVERIFY(table->m_FoldTransitions.isEmpty());
    delete root;
}

void tst_gadgetsframe::aZoomOfTooManyCardsIsDoneAtOnce(){
    UseStyle(QStringLiteral("PlainStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    ViewNode *root = MakeDirectory(NODES);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));
    auto *animation = table->findChild<QVariantAnimation*>(QStringLiteral("foldAnimation"));
    QVERIFY(animation);

    for(int i = 0; i < 4 && animation->state() != QAbstractAnimation::Running; i++)
        QVERIFY(table->ThumbList_ZoomOut());
    QCOMPARE(animation->state(), QAbstractAnimation::Running);

    const QRectF screen(QPointF(0, 0), QSizeF(SCREEN));
    int crowdedSteps = 0;
    for(int step = 0; step < 40; step++){
        QList<QRectF> before;
        for(const Thumbnail *thumb : std::as_const(table->m_DisplayThumbnails))
            before << thumb->boundingRect();
        QVERIFY(table->ThumbList_ZoomOut());
        int moving = 0;
        for(int i = 0; i < NODES; i++){
            const QRectF place = table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i);
            if(before[i] != place && (before[i].intersects(screen) || place.intersects(screen))) moving++;
        }
        if(moving <= 300) continue;
        crowdedSteps++;
        QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
        QVERIFY(table->m_FoldTransitions.isEmpty());
        for(int i = 0; i < NODES; i++)
            QCOMPARE(table->m_DisplayThumbnails[i]->boundingRect(),
                     table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i));
    }
    QVERIFY(crowdedSteps > 0);

    const auto moved = [&]{
        auto from = table->ShownRects();
        for(int i = 0; i < 5; i++) from[table->m_DisplayThumbnails[i]].translate(3, 3);
        return from;
    };
    table->SlideFrom(moved(), 4);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QVERIFY(table->m_FoldTransitions.isEmpty());
    table->SlideFrom(moved(), 5);
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    QCOMPARE(table->m_FoldTransitions.length(), 5);

    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::aDropDuringAZoomKeepsTheOtherCardsInOrder(){
    class FlatTable : public GraphicsTableView {
    public:
        NodeCollectionType GetNodeCollectionType() const override { return Flat; }
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new FlatTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    ViewNode *root = MakeDirectory(60);
    Node *folder = root->GetChildAt(0);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    table->ThumbList_ApplyChildrenOrder(GraphicsTableView::ThumbnailArea);
    const NodeList order = folder->GetChildren();
    QCOMPARE(order.length(), 60);

    int dropped = 0;
    for(int i = 0; i < 12; i++){
        QVERIFY(table->ThumbList_ZoomOut());
        if(table->m_FoldTransitions.isEmpty()) continue;
        table->ThumbList_ApplyChildrenOrder(GraphicsTableView::ThumbnailArea);
        QCOMPARE(folder->GetChildren(), order);
        dropped++;
    }
    QVERIFY(dropped > 0);
    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::aZoomAskedForByTheZoomsMessageLeavesNothingBehind(){
    UseStyle(QStringLiteral("GlassStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    ViewNode *root = MakeDirectory(NODES);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));
    const auto movingCards = [&]{
        int cards = 0;
        for(const auto &entry : std::as_const(table->m_FoldTransitions))
            if(dynamic_cast<Thumbnail*>(entry.item)) cards++;
        return cards;
    };
    for(int i = 0; i < 20 && movingCards() <= 150; i++) QVERIFY(table->ThumbList_ZoomOut());
    QVERIFY(movingCards() > 150);
    table->FinishFoldAnimation();

    bool again = true;
    connect(table, &GraphicsTableView::statusBarMessage, table, [&]{
        if(std::exchange(again, false)) table->ThumbList_ZoomOut();
    });
    QVERIFY(table->ThumbList_ZoomIn());
    QVERIFY(!again);
    table->FinishFoldAnimation();
    for(const Thumbnail *thumb : std::as_const(table->m_DisplayThumbnails))
        QVERIFY(!thumb->m_TransitionRect);
    for(const NodeTitle *title : std::as_const(table->m_DisplayNodeTitles))
        QVERIFY(!title->m_TransitionRect);
    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::zoomingOutDoesNotDivideByZero(){
    QFETCH(QString, style);
    UseStyle(style);

    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));

    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = MakeDirectory(8);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));

    QVERIFY2(table->ThumbList_ZoomOut(), "the overview would not zoom out at all.");
    QVERIFY2(table->GetZoomFactor() < 1.0f, "zooming out did not lower the factor.");

    QVERIFY(table->ThumbnailAreaRect().width() > 0);

    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::aScreenfulOfNodesHoldsTwentyFramesASecond(){
    QFETCH(QString, style);
    UseStyle(style);
    TranslucentWindow window(QByteArray(QTest::currentDataTag()) == TRANSLUCENT_ROW);

    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));

    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = MakeDirectory(NODES);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));

    for(int i = 0; i < 40; i++){
        if(!table->ThumbList_ZoomOut()) break;
    }

    const QRectF area = table->ThumbnailAreaRect();
    int onScreen = 0;
    for(int i = 0; i < NODES; i++){
        if(area.intersects(table->ComputeRect(static_cast<const Thumbnail*>(nullptr), i)))
            onScreen++;
    }

    QImage frame(SCREEN, QImage::Format_ARGB32_Premultiplied);

    auto render = [&scene, &frame]() -> qint64 {
        QElapsedTimer timer;
        timer.start();
        QPainter painter(&frame);
        scene.render(&painter,
                     QRectF(QPointF(0, 0), QSizeF(SCREEN)),
                     QRectF(QPointF(0, 0), QSizeF(SCREEN)));
        return timer.nsecsElapsed();
    };

    const double first = double(render()) / 1000000.0;

    QList<qint64> times;
    for(int i = 0; i < FRAMES; i++) times << render();
    std::sort(times.begin(), times.end());

    const double median = double(times[times.length() / 2]) / 1000000.0;
    const double worst  = double(times.last()) / 1000000.0;

    qInfo().noquote()
        << QStringLiteral("\n[%10] %1 nodes in the directory, %2 of them on the screen "
                          "at zoom %3\nfirst frame %4 ms (%5 fps)\n"
                          "sustained: typical %6 ms (%7 fps), worst %8 ms (%9 fps)")
           .arg(NODES).arg(onScreen)
           .arg(double(table->GetZoomFactor()), 0, 'f', 2)
           .arg(first,  0, 'f', 1).arg(1000.0 / first,  0, 'f', 1)
           .arg(median, 0, 'f', 1).arg(1000.0 / median, 0, 'f', 1)
           .arg(worst,  0, 'f', 1).arg(1000.0 / worst,  0, 'f', 1)
           .arg(GraphicsTableView::GetStyle()->StyleName());

    QVERIFY2(onScreen >= NODES * 3 / 4,
             qPrintable(QStringLiteral("only %1 of %2 nodes are on the screen; "
                                       "the frame below is not a screenful.")
                        .arg(onScreen).arg(NODES)));

    QVERIFY2(1000.0 / median >= FLOOR_FPS,
             qPrintable(QStringLiteral("a typical frame of %1 nodes took %2 ms, "
                                       "which is %3 frames a second; %4 is the floor.")
                        .arg(onScreen).arg(median, 0, 'f', 1)
                        .arg(1000.0 / median, 0, 'f', 1)
                        .arg(FLOOR_FPS, 0, 'f', 1)));

    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::scrollingAScreenful(){
    QFETCH(QString, style);
    UseStyle(style);
    TranslucentWindow window(QByteArray(QTest::currentDataTag()) == TRANSLUCENT_ROW);

    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));

    QGraphicsView view(&scene);
    view.setCacheMode(QGraphicsView::CacheBackground);
    view.setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
    view.setOptimizationFlags(QGraphicsView::DontAdjustForAntialiasing |
                              QGraphicsView::DontSavePainterState);
    view.setFrameShape(QFrame::NoFrame);
    view.resize(SCREEN);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = MakeDirectory(NODES);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));
    for(int i = 0; i < 40; i++){
        if(!table->ThumbList_ZoomOut()) break;
    }
    QCoreApplication::processEvents();

    QList<qint64> marks, frames;
    for(int i = 0; i < FRAMES; i++){
        QElapsedTimer timer;
        timer.start();
        table->SetScroll(qreal(i * 3));
        marks << timer.nsecsElapsed();
        timer.restart();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::UpdateRequest);
        QCoreApplication::processEvents();
        frames << timer.nsecsElapsed();
    }
    std::sort(marks.begin(), marks.end());
    std::sort(frames.begin(), frames.end());

    const double mark  = double(marks[marks.length() / 2])   / 1000000.0;
    const double frame = double(frames[frames.length() / 2]) / 1000000.0;

    qInfo().noquote()
        << QStringLiteral("\n[%1] scroll step: marking %2 ms + repaint %3 ms "
                          "= %4 ms (%5 fps)")
           .arg(GraphicsTableView::GetStyle()->StyleName())
           .arg(mark,  0, 'f', 1).arg(frame, 0, 'f', 1)
           .arg(mark + frame, 0, 'f', 1)
           .arg(1000.0 / (mark + frame), 0, 'f', 1);

    QVERIFY2(1000.0 / (mark + frame) >= FLOOR_FPS,
             qPrintable(QStringLiteral("one scroll step of %1 nodes took %2 ms "
                                       "(%3 ms of it before anything was drawn), "
                                       "which is %4 frames a second; %5 is the floor.")
                        .arg(NODES).arg(mark + frame, 0, 'f', 1)
                        .arg(mark, 0, 'f', 1)
                        .arg(1000.0 / (mark + frame), 0, 'f', 1)
                        .arg(FLOOR_FPS, 0, 'f', 1)));

    table->Deactivate();
    delete root;
}

void tst_gadgetsframe::theFilterShowsTheTitlesItAsksFor_data(){
    QTest::addColumn<QString>("filter");
    QTest::addColumn<QList<int>>("shown");
    QTest::newRow("a word")          << QStringLiteral("apple")        << QList<int>{0, 1};
    QTest::newRow("in either case")  << QStringLiteral("APPLE")        << QList<int>{0, 1};
    QTest::newRow("every word")      << QStringLiteral("pie apple")    << QList<int>{1};
    QTest::newRow("any space")       << QStringLiteral(" pie \t apple ") << QList<int>{1};
    QTest::newRow("only spaces")     << QStringLiteral("  ")           << QList<int>{0, 1, 2};
    QTest::newRow("a pattern")       << QStringLiteral("/^Apple$/")    << QList<int>{0};
    QTest::newRow("its case counts") << QStringLiteral("/^apple/")     << QList<int>{1};
    QTest::newRow("a space in it")   << QStringLiteral("/e P/")        << QList<int>{1};
    QTest::newRow("a broken one")    << QStringLiteral("/(/")          << QList<int>{};
    QTest::newRow("an empty one")    << QStringLiteral("//")           << QList<int>{0, 1, 2};
    QTest::newRow("a slash")         << QStringLiteral("/")            << QList<int>{0, 1, 2};
}

void tst_gadgetsframe::theFilterShowsTheTitlesItAsksFor(){
    QFETCH(QString, filter);
    QFETCH(QList<int>, shown);
    class Table : public GraphicsTableView {
    public:
        QList<Node*> Nodes() const {
            QList<Node*> nodes;
            for(Thumbnail *thumb : m_DisplayThumbnails) nodes << thumb->GetNode();
            return nodes;
        }
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new Table;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    const QStringList titles = { QStringLiteral("Apple"), QStringLiteral("apple PIE"), QStringLiteral("Cherry") };
    for(int i = 0; i < titles.length(); i++) folder->GetChildAt(i)->SetTitle(titles[i]);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    QCOMPARE(table->Nodes().length(), 3);
    table->SetFilter(filter);
    QList<Node*> expected;
    for(int i : shown) expected << folder->GetChildAt(i);
    QCOMPARE(table->Nodes(), expected);
    table->SetFilter(QString());
    QCOMPARE(table->Nodes().length(), 3);
    table->Deactivate();
    delete table;
    delete root;
}

void tst_gadgetsframe::recursivePrimaryTracksTheDisplayedPage_data(){
    QTest::addColumn<int>("collection");
    QTest::newRow("recursive") << int(GraphicsTableView::Recursive);
    QTest::newRow("foldable") << int(GraphicsTableView::Foldable);
}

void tst_gadgetsframe::recursivePrimaryTracksTheDisplayedPage(){
    QFETCH(int, collection);
    class RecursiveTable : public GraphicsTableView {
    public:
        using GraphicsTableView::CollectNodes;
        Node *displayed = nullptr;
        Node *DisplayedViewNode() const override { return displayed; }
        NodeCollectionType type;
        NodeCollectionType GetNodeCollectionType() const override { return type; }
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new RecursiveTable;
    table->type = static_cast<GraphicsTableView::NodeCollectionType>(collection);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(2);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    folder->SetFolded(false);
    auto *page = folder->GetChildAt(1)->ToViewNode();
    table->displayed = page;
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder);
    QVERIFY(table->GetPrimaryThumbnail());
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), page);
    table->SetFilter(QStringLiteral("node 0"));
    QCOMPARE(table->GetPrimaryItemIndex(), -1);
    table->SetFilter(QStringLiteral("directory"));
    QVERIFY(table->GetPrimaryThumbnail());
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), folder);
    table->SetFilter(QString());
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), page);
    if(collection == GraphicsTableView::Foldable){
        folder->SetFolded(true);
        table->CollectNodes(folder);
        QVERIFY(table->GetPrimaryThumbnail());
        QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), folder);
        folder->SetFolded(false);
        table->CollectNodes(folder);
        QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), page);
    }
    table->displayed = folder->GetChildAt(0);
    table->CollectNodes(folder);
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), folder->GetChildAt(0));
    ViewNode *inner;
    ViewNode *deepPage;
    {
        Booting booting;
        inner = folder->MakeChild();
        inner->SetTitle(QStringLiteral("inner directory"));
        inner->SetFolded(false);
        deepPage = inner->MakeChild();
        deepPage->SetHoldView(true);
        deepPage->SetTitle(QStringLiteral("deep page"));
    }
    table->displayed = deepPage;
    table->SetFilter(QStringLiteral("directory"));
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), inner);
    table->SetFilter(QString());
    QCOMPARE(table->GetPrimaryThumbnail()->GetNode(), deepPage);
    table->displayed = nullptr;
    table->CollectNodes(folder);
    QCOMPARE(table->GetPrimaryItemIndex(), -1);
    table->Deactivate();
    delete table;
    delete root;
}

void tst_gadgetsframe::aLocalFolderGoesUpAsFarAsTheTop(){
    QCOMPARE(QUrl(QStringLiteral("file:///")).toLocalFile(), QStringLiteral("/"));
    QCOMPARE(LocalView::UpDirectoryPath(QStringLiteral("/")), QString());
#ifdef Q_OS_WIN
    QCOMPARE(LocalView::UpDirectoryPath(QStringLiteral("C:/Users/")), QStringLiteral("C:/"));
    QCOMPARE(LocalView::UpDirectoryPath(QStringLiteral("C:/")), QStringLiteral("/"));

    const QStringList folders = LocalView::PathFolders(QStringLiteral("C:/Users/"));
    QCOMPARE(folders, (QStringList{QStringLiteral("/"), QStringLiteral("C:"), QStringLiteral("Users")}));
    QCOMPARE(LocalView::PathOfFolder(folders, 0), QStringLiteral("/"));
    QCOMPARE(LocalView::PathOfFolder(folders, 1), QStringLiteral("C:/"));
    QCOMPARE(LocalView::PathOfFolder(folders, 2), QStringLiteral("C:/Users/"));
    QCOMPARE(LocalView::PathFolders(QStringLiteral("/")), QStringList{QStringLiteral("/")});
#else
    QCOMPARE(LocalView::UpDirectoryPath(QStringLiteral("/home/")), QStringLiteral("/"));
    const QStringList folders = LocalView::PathFolders(QStringLiteral("/home/"));
    QCOMPARE(LocalView::PathOfFolder(folders, 0), QStringLiteral("/"));
    QCOMPARE(LocalView::PathOfFolder(folders, 1), QStringLiteral("/home/"));
#endif
}

void tst_gadgetsframe::aLocalViewOfItsOwnStaysOnDeactivate(){
    QGraphicsScene scene;
    LocalView *view = new LocalView(nullptr, QString(), QStringList());
    scene.addItem(view->base());
    view->base()->show();
    view->Deactivate();
    QVERIFY(view->base()->isVisible());
    static_cast<View*>(view)->TriggerAction(QStringLiteral("Deactivate"));
    QVERIFY(view->base()->isVisible());

    QGraphicsSceneMouseEvent ev(QEvent::GraphicsSceneMouseDoubleClick);
    ev.setButton(Qt::LeftButton);
    ev.setPos(QPointF(5, 5));
    scene.sendEvent(view->base(), &ev);
    QVERIFY(ev.isAccepted());
    QVERIFY(view->base()->isVisible());
    scene.removeItem(view->base());
    delete view;
}

void tst_gadgetsframe::theBarClosesTheTabListButNotALocalFolder(){
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new GraphicsTableView;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();

    for(auto type : {GraphicsTableView::ViewTree, GraphicsTableView::TrashTree}){
        table->Activate(type);
        table->SetCurrent(folder);
        GraphicsButton *close = table->m_CloseTableButton;
        QVERIFY(close->isVisible());
        QVERIFY(close->isEnabled());
        QVERIFY(!close->boundingRect().isEmpty());
        QVERIFY(table->HeaderFilterRect().right() < close->boundingRect().left());
        QVERIFY(close->boundingRect().right() > SCREEN.width() - table->ScaleByDevice(DISPLAY_PADDING_X));
        QCOMPARE(SCREEN.width() - close->boundingRect().right(),
                 close->boundingRect().left() - table->HeaderFilterRect().right());

        const QPointF at = close->boundingRect().center();
        QGraphicsSceneMouseEvent press(QEvent::GraphicsSceneMousePress);
        press.setButton(Qt::LeftButton);
        press.setPos(at);
        press.setScenePos(at);
        scene.sendEvent(close, &press);
        QGraphicsSceneMouseEvent release(QEvent::GraphicsSceneMouseRelease);
        release.setButton(Qt::LeftButton);
        release.setPos(at);
        release.setScenePos(at);
        scene.sendEvent(close, &release);
        QVERIFY(!table->isVisible());
    }

    table->Activate(GraphicsTableView::LocalFolderTree);
    table->SetCurrent(folder);
    QVERIFY(!table->m_CloseTableButton->isVisible());
    QVERIFY(table->HeaderCloseRect().isNull());
    QCOMPARE(table->HeaderFilterRect().right(),
             qreal(SCREEN.width() - table->ScaleByDevice(DISPLAY_PADDING_X)));

    table->Deactivate();
    delete table;
    delete root;
}

void tst_gadgetsframe::upADirectoryFromWhereTheChosenTabsAre(){
    class MoveTable : public GraphicsTableView {
    public:
        NodeCollectionType GetNodeCollectionType() const override { return Foldable; }
        void choose(Node *hovered, const NodeList &nodes){
            for(int i = 0; i < m_DisplayThumbnails.length(); i++)
                if(m_DisplayThumbnails[i]->GetNode() == hovered) SetHoveredItem(i);
            m_NodesRegister = nodes;
        }
        Node *current() const { return m_CurrentNode;}
        NodeList chosen() const { return m_NodesRegister;}
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new MoveTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *level, *tab, *inner, *a, *b, *last;
    {
        Booting booting;
        auto page = [](ViewNode *parent, const char *title){
            ViewNode *vn = parent->MakeChild();
            vn->SetHoldView(true);
            vn->SetTitle(QString::fromLatin1(title));
            vn->SetUrl(QUrl(QStringLiteral("https://example.com/") + QString::fromLatin1(title)));
            return vn;
        };
        level = root->MakeChild();
        level->SetTitle(QStringLiteral("level"));
        tab = page(level, "tab");
        inner = level->MakeChild();
        inner->SetTitle(QStringLiteral("inner"));
        inner->SetFolded(false);
        a = page(inner, "a");
        b = page(inner, "b");
        last = page(level, "last");
    }
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(tab);

    table->choose(a, NodeList() << a << b);
    QVERIFY(table->ThumbList_TransferToUpDirectory());
    QCOMPARE(a->GetParent(), static_cast<Node*>(level));
    QCOMPARE(b->GetParent(), static_cast<Node*>(level));
    QVERIFY(inner->HasNoChildren());
    QCOMPARE(table->current(), static_cast<Node*>(tab));
    auto chosen = [table](){
        const NodeList nodes = table->chosen();
        return QSet<Node*>(nodes.begin(), nodes.end());
    };
    QCOMPARE(chosen(), QSet<Node*>() << a << b);

    table->choose(last, NodeList() << last);
    QVERIFY(table->ThumbList_TransferToUpDirectory());
    QCOMPARE(last->GetParent(), static_cast<Node*>(root));
    QCOMPARE(table->current(), static_cast<Node*>(level));
    QCOMPARE(chosen(), QSet<Node*>() << last);

    table->Deactivate();
    delete table;
    for(ViewNode *vn : { last, level }){
        root->RemoveChild(vn);
        vn->Delete();
    }
}

void tst_gadgetsframe::intoADirectoryFromWhereTheChosenTabsAre(){
    class MoveTable : public GraphicsTableView {
    public:
        NodeCollectionType GetNodeCollectionType() const override { return Foldable; }
        void choose(Node *hovered, const NodeList &nodes){
            for(int i = 0; i < m_DisplayThumbnails.length(); i++)
                if(m_DisplayThumbnails[i]->GetNode() == hovered) SetHoveredItem(i);
            m_NodesRegister = nodes;
        }
        Node *current() const { return m_CurrentNode;}
        QSet<Node*> chosen() const { return QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end());}
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new MoveTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *level, *tab, *inner, *a, *b, *target, *kept;
    {
        Booting booting;
        auto page = [](ViewNode *parent, const char *title){
            ViewNode *vn = parent->MakeChild();
            vn->SetHoldView(true);
            vn->SetTitle(QString::fromLatin1(title));
            vn->SetUrl(QUrl(QStringLiteral("https://example.com/") + QString::fromLatin1(title)));
            return vn;
        };
        level = root->MakeChild();
        level->SetTitle(QStringLiteral("level"));
        tab = page(level, "tab");
        inner = level->MakeChild();
        inner->SetTitle(QStringLiteral("inner"));
        inner->SetFolded(false);
        a = page(inner, "a");
        b = page(inner, "b");
        target = level->MakeChild();
        target->SetTitle(QStringLiteral("target"));
        target->SetFolded(true);
        kept = page(target, "kept");
    }
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(tab);

    table->choose(target, NodeList() << a << b << target);
    QVERIFY(table->ThumbList_TransferToDownDirectory());
    QCOMPARE(a->GetParent(), static_cast<Node*>(target));
    QCOMPARE(b->GetParent(), static_cast<Node*>(target));
    QCOMPARE(target->GetParent(), static_cast<Node*>(level));
    QCOMPARE(kept->GetParent(), static_cast<Node*>(target));
    QVERIFY(inner->HasNoChildren());
    QCOMPARE(table->current()->GetParent(), static_cast<Node*>(target));
    QCOMPARE(table->chosen(), QSet<Node*>() << a << b);

    table->Deactivate();
    delete table;
    root->RemoveChild(level);
    level->Delete();
}

void tst_gadgetsframe::aPasteTakesTheSelectionOnlyWhenTheSettingSaysSo(){
    class ClipTable : public GraphicsTableView {
    public:
        void choose(Node *hovered, const NodeList &nodes){
            for(int i = 0; i < m_DisplayThumbnails.length(); i++)
                if(m_DisplayThumbnails[i]->GetNode() == hovered) SetHoveredItem(i);
            m_NodesRegister = nodes;
        }
        void setOperation(const QString &operation){ m_SelectionOperation = operation;}
        Node *current() const { return m_CurrentNode;}
        bool middle(){ return PasteNodeAt(QPointF(-1.0, -1.0));}
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new ClipTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *from, *to, *a, *b, *kept;
    {
        Booting booting;
        auto page = [](ViewNode *parent, const char *title){
            ViewNode *vn = parent->MakeChild();
            vn->SetHoldView(true);
            vn->SetTitle(QString::fromLatin1(title));
            vn->SetUrl(QUrl(QStringLiteral("https://example.com/") + QString::fromLatin1(title)));
            return vn;
        };
        from = root->MakeChild();
        from->SetTitle(QStringLiteral("from"));
        a = page(from, "a");
        b = page(from, "b");
        to = root->MakeChild();
        to->SetTitle(QStringLiteral("to"));
        kept = page(to, "kept");
    }
    TreeBank::SetClipboardNodes(NodeList(), false);
    table->setOperation(QStringLiteral("None"));
    table->Activate(GraphicsTableView::ViewTree);

    table->SetCurrent(a);
    QVERIFY(table->ThumbList_SelectAll());
    QVERIFY(table->ThumbList_UpDirectory());
    table->choose(to, NodeList() << a << b);
    QVERIFY(table->ThumbList_DownDirectory());
    QCOMPARE(table->current()->GetParent(), static_cast<Node*>(to));
    table->choose(kept, NodeList() << a << b);
    QVERIFY(!table->middle());
    QCOMPARE(to->ChildrenLength(), 1);
    QCOMPARE(a->GetParent(), static_cast<Node*>(from));

    QVERIFY(!table->ThumbList_PasteNode());
    table->setOperation(QStringLiteral("Copy"));
    QVERIFY(table->ThumbList_PasteNode());
    QCOMPARE(to->ChildrenLength(), 3);
    TreeBank::SetClipboardNodes(NodeList(), false);
    foreach(Node *nd, to->GetChildren()) if(nd != kept) nd->ToViewNode()->Delete();
    to->SetChildren(NodeList() << kept);
    table->SetCurrent(kept);
    table->choose(kept, NodeList() << a << b);

    table->setOperation(QStringLiteral("Copy"));
    QVERIFY(table->middle());
    QCOMPARE(to->ChildrenLength(), 3);
    QVERIFY(table->middle());
    QCOMPARE(to->ChildrenLength(), 5);
    QCOMPARE(a->GetParent(), static_cast<Node*>(from));

    table->SetCurrent(kept);
    table->choose(kept, NodeList() << kept);
    QVERIFY(table->ThumbList_CutNode());
    table->SetCurrent(a);
    table->choose(a, NodeList() << kept);
    QVERIFY(table->middle());
    QCOMPARE(kept->GetParent(), static_cast<Node*>(from));

    table->setOperation(QStringLiteral("Cut"));
    table->SetCurrent(to->GetFirstChild());
    table->choose(to->GetFirstChild(), NodeList() << a << b);
    QVERIFY(table->middle());
    QCOMPARE(a->GetParent(), static_cast<Node*>(to));
    QCOMPARE(b->GetParent(), static_cast<Node*>(to));
    QVERIFY(!table->middle());

    LocalNode file;
    table->SetCurrent(a);
    TreeBank::SetClipboardNodes(NodeList() << b, false);
    table->choose(a, NodeList() << &file);
    QVERIFY(!table->ThumbList_CutNode());
    QVERIFY(!table->ThumbList_CopyNode());
    QVERIFY(TreeBank::ClipboardHolds(NodeList() << b));
    table->setOperation(QStringLiteral("Cut"));
    const int before = a->GetParent()->ChildrenLength();
    QVERIFY(table->middle());
    QVERIFY(TreeBank::ClipboardHolds(NodeList() << b));
    QCOMPARE(a->GetParent()->ChildrenLength(), before + 1);
    table->choose(a, NodeList());

    table->setOperation(QStringLiteral("None"));
    TreeBank::SetClipboardNodes(NodeList(), false);
    table->Deactivate();
    delete table;
    root->RemoveChild(from);
    root->RemoveChild(to);
    from->Delete();
    to->Delete();
}

void tst_gadgetsframe::aPasteOnAnEmptyPlaceGoesWhereThePlaceIs(){
    class PlaceTable : public GraphicsTableView {
    public:
        QPointF centerOf(Node *nd) const {
            for(Thumbnail *thumb : m_DisplayThumbnails)
                if(thumb->GetNode() == nd) return thumb->boundingRect().center() + thumb->pos();
            return QPointF();
        }
        QPointF titleOf(Node *nd) const {
            for(NodeTitle *title : m_DisplayNodeTitles)
                if(title->GetNode() == nd) return title->boundingRect().center() + title->pos();
            return QPointF();
        }
        qreal halfWidth() const { return m_CurrentThumbnailWidth / 2.0;}
        qreal halfHeight() const { return m_CurrentThumbnailHeight / 2.0;}
        using GraphicsTableView::PasteNodeAt;
        void select(Node *nd, const QString &operation){
            m_NodesRegister = NodeList() << nd;
            m_SelectionOperation = operation;
        }
        void hover(Node *nd){
            for(int i = 0; i < m_DisplayThumbnails.length(); i++)
                if(m_DisplayThumbnails[i]->GetNode() == nd) SetHoveredItem(i);
        }
        void unhover(){ SetHoveredItem(-1);}
        void menuAt(const QPointF &pos){ m_MenuPos = pos;}
        void menuClosed(){ m_MenuPos.reset();}
        void clearSelection(const QString &operation){
            m_NodesRegister.clear();
            m_SelectionOperation = operation;
        }
        bool middleClick(const QPointF &pos){
            QGraphicsSceneMouseEvent ev(QEvent::GraphicsSceneMouseRelease);
            ev.setButton(Qt::MiddleButton);
            ev.setPos(pos);
            ev.setAccepted(false);
            mouseReleaseEvent(&ev);
            return ev.isAccepted();
        }
    };
    UseStyle(QStringLiteral("FlatStyle"));
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PlaceTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *dir, *a, *b, *c;
    auto page = [](ViewNode *parent, const char *title){
        ViewNode *vn = parent->MakeChild();
        vn->SetHoldView(true);
        vn->SetTitle(QString::fromLatin1(title));
        vn->SetUrl(QUrl(QStringLiteral("https://example.com/") + QString::fromLatin1(title)));
        return vn;
    };
    {
        Booting booting;
        dir = root->MakeChild();
        dir->SetTitle(QStringLiteral("dir"));
        a = page(dir, "a");
        b = page(dir, "b");
        c = page(dir, "c");
    }
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(a);

    auto titles = [dir](){
        QStringList list;
        foreach(Node *nd, dir->GetChildren()) list << nd->GetTitle();
        return list;
    };

    TreeBank::SetClipboardNodes(NodeList() << a, true);
    QVERIFY(table->middleClick(table->centerOf(c) - QPointF(table->halfWidth(), 0)));
    QCOMPARE(titles(), (QStringList{QStringLiteral("b"), QStringLiteral("a"), QStringLiteral("c")}));

    TreeBank::SetClipboardNodes(NodeList() << b, true);
    table->unhover();
    QVERIFY(table->PasteNodeAt(table->centerOf(c) + QPointF(table->halfWidth(), 0)));
    QCOMPARE(titles(), (QStringList{QStringLiteral("a"), QStringLiteral("c"), QStringLiteral("b")}));

    TreeBank::SetClipboardNodes(NodeList() << a, true);
    QVERIFY(table->PasteNodeAt(table->centerOf(a) + QPointF(0, table->halfHeight() * 3)));
    QCOMPARE(titles(), (QStringList{QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("a")}));

    TreeBank::SetClipboardNodes(NodeList(), false);
    table->select(a, QStringLiteral("Cut"));
    QVERIFY(table->middleClick(table->centerOf(b) - QPointF(table->halfWidth(), 0)));
    QCOMPARE(titles(), (QStringList{QStringLiteral("c"), QStringLiteral("a"), QStringLiteral("b")}));
    table->clearSelection(QStringLiteral("None"));

    TreeBank::SetClipboardNodes(NodeList() << b, true);
    table->hover(c);
    table->menuAt(table->centerOf(a) + QPointF(table->halfWidth(), 0));
    QVERIFY(table->ThumbList_PasteNode());
    QCOMPARE(titles(), (QStringList{QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("a")}));

    TreeBank::SetClipboardNodes(NodeList() << a, true);
    table->unhover();
    table->menuAt(table->centerOf(b) - QPointF(table->halfWidth(), 0));
    QVERIFY(table->ThumbList_PasteNode());
    QCOMPARE(titles(), (QStringList{QStringLiteral("c"), QStringLiteral("a"), QStringLiteral("b")}));
    table->menuClosed();

    TreeBank::SetClipboardNodes(NodeList() << c, true);
    table->unhover();
    QVERIFY(table->ThumbList_PasteNode());
    QCOMPARE(titles(), (QStringList{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")}));

    table->Deactivate();
    delete table;

    UseStyle(QStringLiteral("GlassStyle"));
    table = new PlaceTable;
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(b);
    const QPointF aboveA = table->titleOf(a) - QPointF(0, 1);
    QVERIFY(table->NodeTitleAreaRect().contains(aboveA));
    TreeBank::SetClipboardNodes(NodeList() << b, true);
    table->unhover();
    QVERIFY(table->PasteNodeAt(aboveA));
    QCOMPARE(titles(), (QStringList{QStringLiteral("b"), QStringLiteral("a"), QStringLiteral("c")}));

    TreeBank::SetClipboardNodes(NodeList(), false);
    table->Deactivate();
    delete table;
    root->RemoveChild(dir);
    dir->Delete();
}

void tst_gadgetsframe::theTableDrawsOnceWhenToldAndNotAgainUntilTold(){
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(0, 0), QSizeF(SCREEN)));

    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);
    table->Resize(QSizeF(SCREEN));

    ViewNode *root = MakeDirectory(8);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(root->GetChildAt(0)->GetChildAt(0));
    QVERIFY(table->isVisible());
    QVERIFY(!table->m_FrameRateTimerId);
    QTest::qWait(300);

    QSignalSpy drawn(&scene, &QGraphicsScene::changed);
    QTest::qWait(700);
    QCOMPARE(drawn.count(), 0);

    table->ScheduleRepaint();
    QTRY_VERIFY(drawn.count() > 0);
    QTest::qWait(200);
    const int once = drawn.count();
    for(int i = 0; i < 100; i++) table->ScheduleRepaint();
    QTRY_COMPARE(drawn.count(), once * 2);
    QTest::qWait(700);
    QCOMPARE(drawn.count(), once * 2);

    table->Deactivate();
    table->hide();
    table->ScheduleRepaint();
    QVERIFY(!table->m_RepaintTimer.isActive());

    delete root;
}

void tst_gadgetsframe::aClockStartedTwiceCountsEachFrameOnce(){
    QGraphicsScene scene;
    GraphicsTableView *table = new GraphicsTableView(nullptr);
    scene.addItem(table);

    table->StartFrameRateTimer();
    table->StartFrameRateTimer();
    table->StartAutoUpdateTimer();
    table->StartAutoUpdateTimer();
    table->m_Frame = 0;
    emit scene.changed(QList<QRectF>() << QRectF(0, 0, 10, 10));
    QCOMPARE(table->m_Frame, 1);

    QVERIFY(table->IsCountingFrames());
    QVERIFY(table->IsAutoUpdating());
    table->StopFrameRateTimer();
    table->StopAutoUpdateTimer();
    QVERIFY(!table->IsCountingFrames());
    QVERIFY(!table->IsAutoUpdating());
    emit scene.changed(QList<QRectF>() << QRectF(0, 0, 10, 10));
    QCOMPARE(table->m_Frame, 1);

    QGraphicsScene other;
    table->StartFrameRateTimer();
    table->StopFrameRateTimer();
    scene.removeItem(table);
    other.addItem(table);
    table->StartFrameRateTimer();
    table->m_Frame = 0;
    emit scene.changed(QList<QRectF>() << QRectF(0, 0, 10, 10));
    QCOMPARE(table->m_Frame, 0);
    emit other.changed(QList<QRectF>() << QRectF(0, 0, 10, 10));
    QCOMPARE(table->m_Frame, 1);
    table->StopFrameRateTimer();
}

QTEST_MAIN(tst_gadgetsframe)
void tst_gadgetsframe::pinningKeepsThePointerOnTheTab(){
    class PinTable : public GraphicsTableView {
    public:
        Node *hoveredNode() const { return GetHoveredNode(); }
        void hover(Node *nd){
            for(int i = 0; i < m_DisplayThumbnails.length(); i++)
                if(m_DisplayThumbnails[i]->GetNode() == nd) SetHoveredItem(i);
        }
        Node *shownAt(int i) const { return m_DisplayThumbnails[i]->GetNode(); }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PinTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *last = folder->GetChildAt(2);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));

    table->hover(last);
    QCOMPARE(table->hoveredNode(), last);
    QVERIFY(table->ThumbList_TogglePinNode());
    QVERIFY(last->IsPinned());
    QCOMPARE(table->shownAt(0), last);
    QCOMPARE(table->hoveredNode(), last);

    QVERIFY(table->ThumbList_TogglePinNode());
    QVERIFY(!last->IsPinned());
    QCOMPARE(table->hoveredNode(), last);
    delete table;
    delete root;
}

void tst_gadgetsframe::pinningSlidesTheCardFromItsPlace(){
    class PinTable : public GraphicsTableView {
    public:
        void hover(Node *nd){
            for(int i = 0; i < m_DisplayThumbnails.length(); i++)
                if(m_DisplayThumbnails[i]->GetNode() == nd) SetHoveredItem(i);
        }
        Thumbnail *thumb(Node *nd) const {
            for(auto *item : m_DisplayThumbnails) if(item->GetNode() == nd) return item;
            return nullptr;
        }
    };
    QGraphicsScene scene;
    scene.setSceneRect(QRectF(QPointF(), QSizeF(SCREEN)));
    auto *table = new PinTable;
    scene.addItem(table);
    table->Resize(SCREEN);
    auto *root = MakeDirectory(3);
    auto *folder = root->GetChildAt(0)->ToViewNode();
    Node *last = folder->GetChildAt(2);
    table->Activate(GraphicsTableView::ViewTree);
    table->SetCurrent(folder->GetChildAt(0));
    auto *animation = table->findChild<QVariantAnimation*>(QStringLiteral("foldAnimation"));
    QVERIFY(animation);

    for(bool pin : { true, false }){
        const QRectF was = table->thumb(last)->boundingRect();
        table->hover(last);
        QVERIFY(table->ThumbList_TogglePinNode());
        QCOMPARE(last->IsPinned(), pin);
        QCOMPARE(animation->state(), QAbstractAnimation::Running);
        animation->setCurrentTime(0);
        QCOMPARE(table->thumb(last)->boundingRect(), was);
        animation->setCurrentTime(animation->duration());
        QVERIFY(animation->state() != QAbstractAnimation::Running);
        QVERIFY(table->thumb(last)->boundingRect() != was);
    }
    delete table;
    delete root;
}

#include "tst_gadgetsframe.moc"
