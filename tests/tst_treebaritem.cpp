#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QImage>
#include <QLayout>
#include <QMainWindow>
#include <QPainter>
#include <QPointer>
#include <QPropertyAnimation>
#include <QStyle>
#include <QStyleOptionToolBar>
#include <QToolBar>
#include <QSignalSpy>

#include "application.hpp"
#include "lightnode.hpp"
#include "nodepreview.hpp"
#include "theme.hpp"
#include "treebank.hpp"
#include "treebar.hpp"
#include "view.hpp"

#include "testsupport.hpp"

static ViewNode *MakeTab(ViewNode *parent, bool pinned){
    ViewNode *tab = parent->MakeChild();
    tab->SetHoldView(true);
    if(pinned) tab->SetPinned(true);
    return tab;
}

namespace {

class StubView : public View {
public:
    QSize size() override { return QSize();}
    void resize(QSize) override {}
    void show() override {}
    void hide() override {}
    void raise() override {}
    void lower() override {}
    void repaint() override {}
    bool visible() override { return false;}
    void setFocus(Qt::FocusReason) override {}
};

class HandleReferenceToolBar : public QToolBar {
public:
    QRect HandleRect() const {
        QStyleOptionToolBar option;
        initStyleOption(&option);
        return style()->subElementRect(QStyle::SE_ToolBarHandle, &option, this);
    }
};

}

class tst_treebaritem : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void consecutiveFoldsKeepTheLatestTree_data();
    void consecutiveFoldsKeepTheLatestTree();
    void unfoldingRestoresTheWholeVisibleSubtree_data();
    void unfoldingRestoresTheWholeVisibleSubtree();
    void aFoldedDirectoryKeepsOnlyItsPrimaryCurrentPathVisible();
    void unfoldingDoesNotGrowWithWhatTheBarAlreadyShows();
    void foldingNearTheTopCostsWhatFoldingAtTheBottomDoes();
    void foldingMovesAlongTheDirectorysCentreLine_data();
    void foldingMovesAlongTheDirectorysCentreLine();
    void aComingOrGoingTabFades_data();
    void aComingOrGoingTabFades();
    void foldingADirectoryWithItsParentSlidesTheRestOnce();
    void foldingLetsGoOfAFocusedChild();
    void aFolderPressCanFinishLayoutButNotDragOrScroll();
    void aPressKeepsThePreviewAwayUntilThePointerMoves();
    void finishingAnimationsSurvivesLayerDestruction();
    void foldingSurvivesLayerDestruction_data();
    void foldingSurvivesLayerDestruction();
    void nodesCreatedTogetherArePlacedByTheirOwnNeighbours();
    void aNodeCreatedInAFoldedDirectoryStaysHidden();
    void aNodeCreatedAfterADirectoryKeepsTheNestOfItsSiblings_data();
    void aNodeCreatedAfterADirectoryKeepsTheNestOfItsSiblings();
    void aCurrentNodeBelowTheLastLayerGetsALayerBuilt();

    void anItemLetGoOfItsNodeDrawsNothingAndGoesNextTurn();
    void anItemLetGoOfItsNodeDrawsNothingAndGoesNextTurn_data();

    void theBarDrawsOnceWhenToldAndNotAgainUntilTold();
    void aLoadedTabWithNoIconOfItsOwnLooksLoaded_data();
    void aLoadedTabWithNoIconOfItsOwnLooksLoaded();

    void theBarLetsGoOfEveryItemAboutTheNodesItIsGiven();
    void theBarLetsGoOfAnItemWhichIsAlreadyLeaving();
    void anItemLetGoRightAfterTheCurrentMovedIsOutOfTheScene();
    void theBarLetsGoOfTheItemsBelowADirectory();
    void theBarKeepsTheItemsItWasNotAskedAbout();

    void theBarSaysWhenAnythingOnItPointsAtALeavingNode();
    void aLetGoItemIsNoLongerTheDropTarget();
    void aLetGoItemIsNoLongerTheDropTarget_data();

    void anItemLetGoOfGoesWithItsLayer();
    void anItemLetGoOfGoesWithItsLayer_data();

    void aLayerTakesTheExitHandlersOfItsLeavingItemsWithIt();
    void aLayerTakesTheExitHandlersOfItsLeavingItemsWithIt_data();

    void theExitHandlersBelongToTheLayerTheyReachInto();
    void forgettingTheNodeTakesTheExitHandlersWithIt();

    void aSceneWithoutTheItemDrawsNothingOfTheFreedNode();
    void aSceneWithoutTheItemDrawsNothingOfTheFreedNode_data();

    void theHandleUsesTheToolBarsCrossAxisMargin();
    void theScrollButtonFollowsTheColourScheme();
    void theScrollButtonFadesTheTabsOutOnATranslucentWindow();
    void theScrollArrowLinesUpWithThePlusIconAcrossTheBar();
    void theMinimumTabHeightKeepsCompactBreathingRoom();
    void anIconIsCentredInAnEvenHeightThumbnailTitleBand();
    void aButtonsIconSitsInTheMiddleOfItsChip();
    void aThumbnailTooThinToShowKeepsEveryControlOnTheTitleBand();

    void pinnedTabsShareTheRoomOfOneTabAndTheRestFollow();
    void aRunInOneFrameIsInTheMiddleOfIt();
    void aRunShortOfALineTakesTheWholeWidth();
    void aRunPastOneFrameGoesOnAtTheTopOfTheNext();
    void foldingAwayPinnedChildrenLeavesNoGap();
    void aTileDraggedAmongItsRunTakesTheNearestSlot();
    void aSlidingTileStaysOpaque();
    void aTileDraggedOffItsRunMovesNothingOnTheWay();
    void aTabCreatedAfterTheTilesGoesBetweenItsNeighbours();
    void aFolderCreatedAfterTheTilesKeepsItsChildrenInOrder();
    void aTabPinnedSlidesFromWhereItWasSeen();
    void aTilesTooltipIsTheTitleOfTheMoment();
    void aTitleWithNoRoomFadesOut();
    void aPinnedTabCreatedGrowsFromItsTile();
    void aTileLetGoOffItsRunAcrossGoesBackToItsSlot();
    void aWidenedTilesRunReachesNoFurtherThanItsFrames();
    void aTileLetGoOverAnEmptyLayerGoesIntoItsFolder();
    void aTileLetGoOverAFolderDownTheBarGoesIntoIt();
    void aTabDraggedOverARunOfTilesGoesPastAllOfIt();
    void aTabDraggedUnderAFolderGoesIntoIt();

private:
    QList<NodeItem*> BuildRun(int pinned, int plain, int height = 96);
    int TilesInAFrame(NodeItem *tile) const;
    void Build();
    void TearDown();
    NodeItem *AddItem(Node *nd);
    static void FreeNode(Node *nd);

    TreeBar *m_Bar = nullptr;
    LayerItem *m_Layer = nullptr;
    ViewNode *m_Root = nullptr;
};

void tst_treebaritem::initTestCase(){
    TestSupport::SilenceDebugOutput();
    TestSupport::DisableWidgetAnimation();
}

void tst_treebaritem::consecutiveFoldsKeepTheLatestTree_data(){
    QTest::addColumn<int>("count");
    QTest::addColumn<bool>("animated");
    QTest::newRow("small-animated") << 2 << true;
    QTest::newRow("large-animated") << 260 << true;
    QTest::newRow("small-plain") << 2 << false;
    QTest::newRow("large-plain") << 260 << false;
}

void tst_treebaritem::consecutiveFoldsKeepTheLatestTree(){
    QFETCH(int, count);
    QFETCH(bool, animated);
    Build();
    TreeBar::m_EnableAnimation = animated;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Vertical);
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    auto *folder = m_Root->MakeChild();
    folder->SetFolded(true);
    for(int i = 0; i < count; ++i) folder->MakeChild()->SetHoldView(true);
    auto *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(folder, 0, 0, 0, 300);
    m_Layer->CreateNodeItem(tail, 1, 0, 0, 300);
    NodeList changed{folder};
    for(bool folded : {false, true, false}){
        folder->SetFolded(folded);
        m_Bar->OnFoldedChanged(changed);
        if(count == 2) QVERIFY(!m_Layer->IsLocked());
    }
    QVERIFY(m_Layer->FinishAnimations());
    NodeList displayed;
    for(auto *item : m_Layer->GetNodeItems()) displayed.append(item->GetNode());
    NodeList expected{folder};
    expected.append(folder->GetChildren());
    expected.append(tail);
    QCOMPARE(displayed, expected);
    m_Layer->SetFocusedNode(m_Layer->GetNodeItems().at(1));
    folder->SetFolded(true);
    m_Bar->OnFoldedChanged(changed);
    for(auto *item : m_Layer->GetNodeItems()){
        if(item->GetNode()->GetParent() != folder) continue;
        item->SetFocused(false);
        item->setSelected(true);
        item->setSelected(false);
    }
    QVERIFY(m_Layer->FinishAnimations());
    QCOMPARE(m_Layer->GetNodeItems().size(), 2);
    QCOMPARE(m_Layer->GetFocusedNode(), static_cast<NodeItem*>(nullptr));
    QCOMPARE(m_Layer->GetNodeItems().last()->GetNode(), static_cast<Node*>(tail));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(m_Layer->GetNodeItems().size(), 2);
    TearDown();
}

void tst_treebaritem::unfoldingRestoresTheWholeVisibleSubtree_data(){
    QTest::addColumn<int>("nestedChildren");
    QTest::addColumn<bool>("animated");
    QTest::newRow("small-animated") << 2 << true;
    QTest::newRow("large-animated") << 260 << true;
    QTest::newRow("small-plain") << 2 << false;
    QTest::newRow("large-plain") << 260 << false;
}

void tst_treebaritem::unfoldingRestoresTheWholeVisibleSubtree(){
    QFETCH(int, nestedChildren);
    QFETCH(bool, animated);
    Build();
    TreeBar::m_EnableAnimation = animated;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);

    ViewNode *outer = m_Root->MakeChild();
    outer->SetFolded(true);
    ViewNode *inner = outer->MakeChild();
    inner->SetFolded(false);
    NodeList nestedTabs;
    for(int i = 0; i < nestedChildren; ++i){
        ViewNode *nestedTab = inner->MakeChild();
        nestedTab->SetHoldView(true);
        nestedTabs.append(nestedTab);
    }
    ViewNode *sibling = outer->MakeChild();
    sibling->SetHoldView(true);
    ViewNode *tail = m_Root->MakeChild();
    tail->SetHoldView(true);

    m_Layer->CreateNodeItem(outer, 0, 0, 0, 300);
    m_Layer->CreateNodeItem(tail, 1, 0, 0, 300);
    NodeList changed{outer};
    outer->SetFolded(false);
    m_Bar->OnFoldedChanged(changed);
    QVERIFY(m_Layer->FinishAnimations());
    QCOMPARE(m_Layer->GetNodeItems().size(), nestedChildren + 4);
    NodeList repeated{outer, inner};
    m_Bar->OnFoldedChanged(repeated);
    QVERIFY(m_Layer->FinishAnimations());

    NodeList displayed;
    QList<int> nests;
    foreach(NodeItem *item, m_Layer->GetNodeItems()){
        displayed.append(item->GetNode());
        nests.append(item->GetNest());
    }
    NodeList expected{outer, inner};
    expected.append(nestedTabs);
    expected.append(sibling);
    expected.append(tail);
    QCOMPARE(displayed, expected);
    QCOMPARE(nests.at(0), 0);
    QCOMPARE(nests.at(1), 1);
    for(int i = 0; i < nestedTabs.size(); ++i)
        QCOMPARE(nests.at(2 + i), 2);
    QCOMPARE(nests.at(2 + nestedTabs.size()), 1);
    QCOMPARE(nests.last(), 0);

    outer->SetFolded(true);
    m_Bar->OnFoldedChanged(repeated);
    QVERIFY(m_Layer->FinishAnimations());
    QCOMPARE(m_Layer->GetNodeItems().size(), 2);
    QCOMPARE(m_Layer->GetNodeItems().first()->GetNode(), static_cast<Node*>(outer));
    QCOMPARE(m_Layer->GetNodeItems().last()->GetNode(), static_cast<Node*>(tail));
    TearDown();
}

void tst_treebaritem::unfoldingDoesNotGrowWithWhatTheBarAlreadyShows(){
    Build();
    TreeBar::m_EnableAnimation = false;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Vertical);
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    const int CHILDREN = 2000;
    QList<ViewNode*> dirs;
    for(int d = 0; d < 5; d++){
        auto *dir = m_Root->MakeChild();
        dir->SetFolded(true);
        for(int i = 0; i < CHILDREN; ++i) dir->MakeChild()->SetHoldView(true);
        dirs << dir;
    }
    int index = 0;
    for(Node *nd : m_Root->GetChildren()) m_Layer->CreateNodeItem(nd, index++, 0, 0, 300);
    auto unfold = [&](ViewNode *dir){
        NodeList changed{dir};
        dir->SetFolded(false);
        QElapsedTimer timer;
        timer.start();
        m_Bar->OnFoldedChanged(changed);
        const qint64 elapsed = timer.nsecsElapsed();
        m_Layer->FinishAnimations();
        return elapsed;
    };
    const qint64 shortBar = unfold(dirs[0]);
    unfold(dirs[1]);
    unfold(dirs[2]);
    unfold(dirs[3]);
    QCOMPARE(m_Layer->GetNodeItems().size(), 5 + 4 * CHILDREN);
    const qint64 longBar = unfold(dirs[4]);
    QCOMPARE(m_Layer->GetNodeItems().size(), 5 + 5 * CHILDREN);
    QVERIFY2(longBar < shortBar * 4,
             qPrintable(QStringLiteral("unfolding %1 nodes took %2 ms on a bar of 5 items "
                                       "and %3 ms on one of %4")
                        .arg(CHILDREN).arg(shortBar / 1e6, 0, 'f', 1)
                        .arg(longBar / 1e6, 0, 'f', 1).arg(5 + 4 * CHILDREN)));
    TearDown();
}

void tst_treebaritem::foldingNearTheTopCostsWhatFoldingAtTheBottomDoes(){
    qint64 elapsed[2] = {0, 0};
    for(bool top : {true, false}){
        Build();
        TreeBar::m_EnableAnimation = true;
        {
            QSignalBlocker blocker(m_Bar);
            m_Bar->setOrientation(Qt::Vertical);
        }
        m_Bar->m_VerticalNodeHeight = 24;
        m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
        ViewNode *target = nullptr;
        auto makeTarget = [&]{
            target = m_Root->MakeChild();
            target->SetFolded(true);
            for(int i = 0; i < 100; i++) target->MakeChild()->SetHoldView(true);
        };
        if(top) makeTarget();
        for(int d = 0; d < 5; d++){
            auto *dir = m_Root->MakeChild();
            dir->SetFolded(false);
            for(int i = 0; i < 2000; ++i) dir->MakeChild()->SetHoldView(true);
        }
        if(!top) makeTarget();
        int index = 0;
        std::function<void(Node*, int)> add = [&](Node *nd, int nest){
            m_Layer->CreateNodeItem(nd, index++, 0, nest, 300);
            if(nd->IsDirectory() && !nd->GetFolded())
                for(Node *child : nd->GetChildren()) add(child, nest + 1);
        };
        for(Node *nd : m_Root->GetChildren()) add(nd, 0);
        const int shown = m_Layer->GetNodeItems().size();
        for(bool folded : {false, true}){
            NodeList changed{target};
            target->SetFolded(folded);
            QElapsedTimer timer;
            timer.start();
            m_Bar->OnFoldedChanged(changed);
            if(!folded) elapsed[top ? 0 : 1] = timer.nsecsElapsed();
            int running = 0;
            for(auto *item : m_Layer->GetNodeItems())
                if(item->GetAnimation()->state() == QAbstractAnimation::Running) ++running;
            QVERIFY2(running < 100 + 200, qPrintable(QString::number(running)));
            QVERIFY(m_Layer->FinishAnimations());
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            const auto &items = m_Layer->GetNodeItems();
            QCOMPARE(items.size(), folded ? shown : shown + 100);
            const qreal first = items.first()->GetRect().top();
            for(int i = 0; i < items.size(); i++)
                QCOMPARE(items[i]->GetRect().top(), first + i * 24);
            NodeList expected;
            std::function<void(Node*)> walk = [&](Node *nd){
                expected << nd;
                if(nd->IsDirectory() && !nd->GetFolded())
                    for(Node *child : nd->GetChildren()) walk(child);
            };
            for(Node *nd : m_Root->GetChildren()) walk(nd);
            NodeList displayed;
            for(auto *item : items) displayed << item->GetNode();
            QCOMPARE(displayed, expected);
        }
        TearDown();
    }
    QVERIFY2(elapsed[0] < elapsed[1] * 4 + 20000000,
             qPrintable(QStringLiteral("unfolding a hundred nodes took %1 ms at the top "
                                       "and %2 ms at the bottom")
                        .arg(elapsed[0] / 1e6, 0, 'f', 1).arg(elapsed[1] / 1e6, 0, 'f', 1)));
}

void tst_treebaritem::foldingMovesAlongTheDirectorysCentreLine_data(){
    QTest::addColumn<int>("count");
    QTest::newRow("few") << 2;
    QTest::newRow("many") << 300;
}

void tst_treebaritem::foldingMovesAlongTheDirectorysCentreLine(){
    QFETCH(int, count);
    Build();
    TreeBar::m_EnableAnimation = true;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Vertical);
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    auto *head = m_Root->MakeChild();
    head->SetHoldView(true);
    auto *folder = m_Root->MakeChild();
    folder->SetFolded(true);
    for(int i = 0; i < count; ++i) folder->MakeChild()->SetHoldView(true);
    auto *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(head, 0, 0, 0, 300);
    NodeItem *directory = m_Layer->CreateNodeItem(folder, 1, 0, 0, 300);
    m_Layer->CreateNodeItem(tail, 2, 0, 0, 300);
    const qreal line = directory->GetRect().center().y();
    NodeList changed{folder};

    folder->SetFolded(false);
    m_Bar->OnFoldedChanged(changed);
    int seen = 0;
    for(auto *item : m_Layer->GetNodeItems()){
        if(item->GetNode()->GetParent() != folder) continue;
        auto *animation = item->GetAnimation();
        if(animation->state() != QAbstractAnimation::Running) continue;
        const QRectF start = animation->startValue().toRectF();
        const QRectF end = animation->endValue().toRectF();
        QCOMPARE(start.top(), line);
        QCOMPARE(start.height(), 0.0);
        QCOMPARE(start.left(), end.left());
        QCOMPARE(start.width(), end.width());
        QVERIFY(item->zValue() < directory->zValue());
        ++seen;
    }
    QVERIFY(seen >= qMin(count, 20));
    QVERIFY(m_Layer->FinishAnimations());
    for(auto *item : m_Layer->GetNodeItems())
        QCOMPARE(item->zValue(), directory->zValue());

    folder->SetFolded(true);
    m_Bar->OnFoldedChanged(changed);
    seen = 0;
    for(auto *item : m_Layer->GetNodeItems()){
        if(item->GetNode()->GetParent() != folder) continue;
        auto *animation = item->GetAnimation();
        if(animation->state() != QAbstractAnimation::Running) continue;
        const QRectF start = animation->startValue().toRectF();
        const QRectF end = animation->endValue().toRectF();
        QCOMPARE(end.top(), line);
        QCOMPARE(end.height(), 0.0);
        QCOMPARE(end.left(), start.left());
        QCOMPARE(end.width(), start.width());
        ++seen;
    }
    QVERIFY(seen >= qMin(count, 20));
    QVERIFY(m_Layer->FinishAnimations());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(m_Layer->GetNodeItems().size(), 3);
    TearDown();
}

void tst_treebaritem::aComingOrGoingTabFades_data(){
    QTest::addColumn<int>("orientation");
    QTest::newRow("vertical") << int(Qt::Vertical);
    QTest::newRow("horizontal") << int(Qt::Horizontal);
}

void tst_treebaritem::aComingOrGoingTabFades(){
    QFETCH(int, orientation);
    const bool vertical = orientation == Qt::Vertical;
    Build();
    TreeBar::m_EnableAnimation = true;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(static_cast<Qt::Orientation>(orientation));
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_HorizontalNodeWidth = 160;
    m_Bar->m_Scene->setSceneRect(0, 0, 640, 640);
    const qreal whole = vertical ? 24 : 160;
    const auto extent = [&](const QRectF &rect){
        return vertical ? rect.height() : rect.width();
    };
    auto *node = m_Root->MakeChild();
    node->SetHoldView(true);
    NodeItem *item = m_Layer->CreateNodeItem(node, 0, 0, 0, vertical ? 300 : 24);
    QCOMPARE(item->TransitionRatio(), 1.0);

    item->OnCreated(item->GetRect());
    QCOMPARE(item->GetAnimation()->state(), QAbstractAnimation::Running);
    QCOMPARE(item->GetAnimation()->duration(), 200);
    item->GetAnimation()->setCurrentTime(50);
    qreal ratio = item->TransitionRatio();
    QVERIFY(ratio > 0 && ratio < 1);
    QCOMPARE(ratio, extent(item->GetRect()) / whole);
    QVERIFY(m_Layer->FinishAnimations());
    QCOMPARE(item->TransitionRatio(), 1.0);

    QRectF target = item->GetRect();
    if(vertical) target.setHeight(0); else target.setWidth(0);
    item->OnDeleted(target);
    item->GetAnimation()->setCurrentTime(100);
    ratio = item->TransitionRatio();
    QVERIFY(ratio > 0 && ratio < 1);
    QCOMPARE(ratio, extent(item->GetRect()) / whole);
    QVERIFY(m_Layer->FinishAnimations());
    TearDown();
}

void tst_treebaritem::foldingADirectoryWithItsParentSlidesTheRestOnce(){
    Build();
    TreeBar::m_EnableAnimation = true;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Vertical);
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    auto *outer = m_Root->MakeChild();
    outer->SetFolded(false);
    auto *inner = outer->MakeChild();
    inner->SetFolded(false);
    auto *child = inner->MakeChild();
    child->SetHoldView(true);
    auto *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(outer, 0, 0, 0, 300);
    m_Layer->CreateNodeItem(inner, 1, 0, 1, 300);
    m_Layer->CreateNodeItem(child, 2, 0, 2, 300);
    m_Layer->CreateNodeItem(tail, 3, 0, 0, 300);
    outer->SetFolded(true);
    inner->SetFolded(true);
    NodeList changed{outer, inner};
    m_Bar->OnFoldedChanged(changed);
    QVERIFY(m_Layer->FinishAnimations());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    const auto &items = m_Layer->GetNodeItems();
    QCOMPARE(items.size(), 2);
    QCOMPARE(items[0]->GetNode(), static_cast<Node*>(outer));
    QCOMPARE(items[1]->GetNode(), static_cast<Node*>(tail));
    QCOMPARE(items[1]->GetRect().top(), items[0]->GetRect().top() + 24);
    TearDown();
}

void tst_treebaritem::foldingLetsGoOfAFocusedChild(){
    Build();
    TreeBar::m_EnableAnimation = true;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Vertical);
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    auto *folder = m_Root->MakeChild();
    folder->SetFolded(false);
    QList<Node*> children;
    for(int i = 0; i < 3; i++){
        auto *child = folder->MakeChild();
        child->SetHoldView(true);
        children << child;
    }
    auto *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(folder, 0, 0, 0, 300);
    NodeItem *focused = nullptr;
    for(int i = 0; i < 3; i++){
        NodeItem *item = m_Layer->CreateNodeItem(children[i], i + 1, 0, 1, 300);
        if(i == 1) focused = item;
    }
    m_Layer->CreateNodeItem(tail, 4, 0, 0, 300);
    m_Layer->SetFocusedNode(focused);
    folder->SetFolded(true);
    NodeList changed{folder};
    m_Bar->OnFoldedChanged(changed);
    QVERIFY(m_Layer->GetFocusedNode() != focused);
    QVERIFY(m_Layer->FinishAnimations());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    const auto &items = m_Layer->GetNodeItems();
    QCOMPARE(items.size(), 2);
    QCOMPARE(items[0]->GetNode(), static_cast<Node*>(folder));
    QCOMPARE(items[1]->GetNode(), static_cast<Node*>(tail));
    QCOMPARE(items[1]->GetRect().top(), items[0]->GetRect().top() + 24);
    TearDown();
}

void tst_treebaritem::aFoldedDirectoryKeepsOnlyItsPrimaryCurrentPathVisible(){
    ViewNode root;
    ViewNode *folder = root.MakeChild();
    ViewNode *primary = folder->MakeChild();
    ViewNode *hidden = folder->MakeChild();
    primary->SetHoldView(true);
    hidden->SetHoldView(true);
    folder->SetFolded(true);
    folder->SetPrimary(primary);

    const NodeList currentPath{folder, primary};
    const QList<TreeBar::VisibleNode> visible =
        TreeBar::VisibleSubtree(folder, 0, currentPath);
    QCOMPARE(visible.size(), 2);
    QCOMPARE(visible[0], qMakePair(static_cast<Node*>(folder), 0));
    QCOMPARE(visible[1], qMakePair(static_cast<Node*>(primary), 1));
}

void tst_treebaritem::aFolderPressCanFinishLayoutButNotDragOrScroll(){
    Build();
    TreeBar::m_EnableAnimation = true;
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Vertical);
    }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    NodeItem *folder = AddItem(m_Root->MakeChild());
    folder->SetRect(QRectF(0, 0, 300, 24));
    NodeItem *other = AddItem(m_Root->MakeChild());
    auto press = [&]{
        QGraphicsSceneMouseEvent event(QEvent::GraphicsSceneMousePress);
        event.setButton(Qt::LeftButton);
        event.setButtons(Qt::LeftButton);
        event.setPos(QPointF(50, 12));
        folder->mousePressEvent(&event);
        return event.isAccepted();
    };
    auto animate = [&]{
        other->OnCreated(QRectF(0, 48, 300, 24), QRectF(0, 24, 300, 1));
        m_Layer->LockWhileAnimating();
    };
    animate();
    QVERIFY(press());
    QVERIFY(!m_Layer->IsLocked());
    QVERIFY(!other->IsLocked());
    animate();
    const bool closeEnabled = TreeBar::m_EnableCloseButton;
    TreeBar::m_EnableCloseButton = true;
    QGraphicsSceneMouseEvent control(QEvent::GraphicsSceneMousePress);
    control.setButton(Qt::LeftButton);
    control.setButtons(Qt::LeftButton);
    control.setPos(folder->CloseButtonRect().center());
    folder->mousePressEvent(&control);
    TreeBar::m_EnableCloseButton = closeEnabled;
    QVERIFY(!control.isAccepted());
    {
        QSignalBlocker blocker(m_Bar);
        m_Bar->setOrientation(Qt::Horizontal);
        QVERIFY(!press());
        m_Bar->setOrientation(Qt::Vertical);
    }
    QVERIFY(m_Layer->FinishAnimations());
    m_Layer->LockWhileAnimating();
    QVERIFY(!press());
    QVERIFY(m_Layer->FinishAnimations());

    animate();
    other->setZValue(30.0);
    other->SetFocused(true);
    QVERIFY(!m_Layer->FinishAnimations());
    other->setSelected(true);
    other->setSelected(false);
    bool dragCommitted = false;
    connect(other->GetAnimation(), &QPropertyAnimation::finished, this, [&]{ dragCommitted = true; });
    QVERIFY(!m_Layer->FinishAnimations());
    QVERIFY(!dragCommitted);
    QVERIFY(!press());
    other->GetAnimation()->stop();
    other->setZValue(10.0);
    QVERIFY(m_Layer->FinishAnimations());

    folder->OnCreated(QRectF(0, 120, 300, 24), QRectF(0, 0, 300, 24));
    QVERIFY(!press());
    folder->OnDeleted(QRectF(0, 120, 300, 0));
    QVERIFY(!press());
    TearDown();
}

void tst_treebaritem::aPressKeepsThePreviewAwayUntilThePointerMoves(){
    Build();
    NodeItem *item = AddItem(m_Root->MakeChild());
    NodePreview *preview = NodePreview::Instance();
    const QRect bar(0, 0, 320, 640);
    const QRect tab(0, 0, 300, 24);
    const QPoint pointer = QCursor::pos();

    preview->HoldUntilPointerMoves(QPoint(-10000, -10000));
    preview->Request(QImage(), QStringLiteral("a"), QString(), tab, bar, Qt::RightEdge, pointer, nullptr);
    QTRY_VERIFY(preview->isVisible());

    QGraphicsSceneMouseEvent event(QEvent::GraphicsSceneMousePress);
    event.setButton(Qt::LeftButton);
    event.setButtons(Qt::LeftButton);
    event.setPos(QPointF(50, 12));
    item->mousePressEvent(&event);
    QVERIFY(!preview->isVisible());

    preview->Request(QImage(), QStringLiteral("a"), QString(), tab, bar, Qt::RightEdge, pointer, nullptr);
    QVERIFY(!preview->isVisible());
    QVERIFY(!preview->IsAbout(QStringLiteral("a"), tab));

    preview->Request(QImage(), QStringLiteral("a"), QString(), tab, bar, Qt::RightEdge,
                     pointer + QPoint(1, 0), nullptr);
    QVERIFY(!preview->isVisible());
    QVERIFY(preview->IsAbout(QStringLiteral("a"), tab));
    preview->Dismiss();
    TearDown();
}

void tst_treebaritem::finishingAnimationsSurvivesLayerDestruction(){
    Build();
    TreeBar::m_EnableAnimation = true;
    NodeItem *item = AddItem(m_Root->MakeChild());
    item->OnCreated(QRectF(0, 0, 100, 24), QRectF(0, 0, 100, 1));
    QPointer<LayerItem> layer = m_Layer;
    connect(item->GetAnimation(), &QPropertyAnimation::finished, this, [&]{ delete m_Layer; });
    QVERIFY(!m_Layer->FinishAnimations());
    QVERIFY(layer.isNull());
    TearDown();
}

void tst_treebaritem::foldingSurvivesLayerDestruction_data(){
    QTest::addColumn<bool>("rebuild");
    QTest::newRow("deleted") << false;
    QTest::newRow("rebuilt") << true;
}

void tst_treebaritem::foldingSurvivesLayerDestruction(){
    QFETCH(bool, rebuild);
    Build();
    TreeBar::m_EnableAnimation = true;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    NodeItem *item = AddItem(m_Root->MakeChild());
    item->OnCreated(QRectF(0, 0, 100, 24), QRectF(0, 0, 100, 1));
    auto *second = new LayerItem(nullptr, m_Bar, m_Root, nullptr, nullptr);
    m_Bar->m_Scene->addItem(second);
    m_Bar->m_LayerList.append(second);
    QPointer<LayerItem> replacement;
    QPointer<LayerItem> layer = m_Layer;
    connect(item->GetAnimation(), &QPropertyAnimation::finished, this, [&]{
        delete second;
        delete m_Layer;
        if(rebuild){
            replacement = new LayerItem(nullptr, m_Bar, m_Root, nullptr, nullptr);
            m_Bar->m_Scene->addItem(replacement);
            m_Bar->m_LayerList.append(replacement);
        }
    });
    NodeList changed{m_Root};
    m_Bar->OnFoldedChanged(changed);
    QVERIFY(layer.isNull());
    QCOMPARE(m_Bar->m_LayerList.size(), rebuild ? 1 : 0);
    if(rebuild) QCOMPARE(m_Bar->m_LayerList.first(), replacement.data());
    TearDown();
}

void tst_treebaritem::nodesCreatedTogetherArePlacedByTheirOwnNeighbours(){
    Build();
    TreeBar::m_EnableAnimation = false;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);

    ViewNode *first = m_Root->MakeChild();
    ViewNode *between = m_Root->MakeChild();
    ViewNode *second = m_Root->MakeChild();
    ViewNode *last = m_Root->MakeChild();
    for(ViewNode *nd : {first, between, second, last}) nd->SetHoldView(true);
    m_Layer->CreateNodeItem(first, 0, 0, 0, 300);
    m_Layer->CreateNodeItem(second, 1, 0, 0, 300);

    NodeList created{between, last};
    m_Bar->OnNodeCreated(created);

    NodeList displayed;
    for(NodeItem *item : m_Layer->GetNodeItems()) displayed.append(item->GetNode());
    QCOMPARE(displayed, (NodeList{first, between, second, last}));
    TearDown();
}

void tst_treebaritem::aNodeCreatedInAFoldedDirectoryStaysHidden(){
    Build();
    TreeBar::m_EnableAnimation = false;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);

    ViewNode *folder = m_Root->MakeChild();
    folder->SetFolded(true);
    ViewNode *inner = folder->MakeChild();
    inner->MakeChild()->SetHoldView(true);
    ViewNode *created = folder->MakeChild();
    created->SetHoldView(true);
    ViewNode *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(folder, 0, 0, 0, 300);
    m_Layer->CreateNodeItem(tail, 1, 0, 0, 300);

    NodeList nds{created};
    m_Bar->OnNodeCreated(nds);

    NodeList displayed;
    for(NodeItem *item : m_Layer->GetNodeItems()) displayed.append(item->GetNode());
    QCOMPARE(displayed, (NodeList{folder, tail}));
    TearDown();
}

void tst_treebaritem::aNodeCreatedAfterADirectoryKeepsTheNestOfItsSiblings_data(){
    QTest::addColumn<qreal>("sight");
    QTest::newRow("in sight") << 640.0;
    QTest::newRow("out of sight") << 24.0;
}

void tst_treebaritem::aNodeCreatedAfterADirectoryKeepsTheNestOfItsSiblings(){
    QFETCH(qreal, sight);
    Build();
    TreeBar::m_EnableAnimation = true;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, sight);

    ViewNode *outer = m_Root->MakeChild();
    ViewNode *inner = outer->MakeChild();
    ViewNode *deep = inner->MakeChild();
    ViewNode *page = deep->MakeChild();
    page->SetHoldView(true);
    for(ViewNode *nd : {outer, inner, deep}) nd->SetFolded(false);
    ViewNode *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(outer, 0, 0, 0, 300);
    m_Layer->CreateNodeItem(inner, 1, 0, 1, 300);
    NodeItem *deepItem = m_Layer->CreateNodeItem(deep, 2, 0, 2, 300);
    m_Layer->CreateNodeItem(page, 3, 0, 3, 300);
    m_Layer->CreateNodeItem(tail, 4, 0, 0, 300);

    ViewNode *created = inner->MakeChild();
    created->SetHoldView(true);
    NodeList nds{created};
    m_Bar->OnNodeCreated(nds);

    NodeList displayed;
    NodeItem *createdItem = nullptr;
    for(NodeItem *item : m_Layer->GetNodeItems()){
        displayed.append(item->GetNode());
        if(item->GetNode() == created) createdItem = item;
    }
    QCOMPARE(displayed, (NodeList{outer, inner, deep, page, created, tail}));
    QVERIFY(createdItem);
    QCOMPARE(createdItem->GetNest(), deepItem->GetNest());
    QPropertyAnimation *animation = createdItem->GetAnimation();
    if(animation->state() == QAbstractAnimation::Running)
        animation->setCurrentTime(animation->totalDuration());
    QCOMPARE(createdItem->GetRect().left(), deepItem->GetRect().left());
    TearDown();
}

void tst_treebaritem::aCurrentNodeBelowTheLastLayerGetsALayerBuilt(){
    Build();
    m_Bar->m_HorizontalNodeWidth = 150;
    m_Bar->m_Scene->setSceneRect(0, 0, 640, 40);

    ViewNode *folder = m_Root->MakeChild();
    ViewNode *child = folder->MakeChild();
    child->SetHoldView(true);
    m_Layer->CreateNodeItem(folder, 0, 0, 0, 24);
    m_Layer->SetNode(folder);
    QCOMPARE(m_Bar->m_LayerList.size(), 1);

    m_Bar->OnCurrentChanged(child);

    QCOMPARE(m_Bar->m_LayerList.size(), 2);
    QCOMPARE(m_Bar->m_LayerList.at(0)->GetNode(), static_cast<Node*>(folder));
    QCOMPARE(m_Bar->m_LayerList.at(1)->GetNode(), static_cast<Node*>(child));
    QCOMPARE(m_Bar->m_LayerList.at(1)->GetNodeItems().size(), 1);
    TearDown();
}

void tst_treebaritem::Build(){
    m_Bar = new TreeBar(nullptr, nullptr);
    m_Root = new ViewNode();

    m_Layer = new LayerItem(nullptr, m_Bar, m_Root, nullptr, nullptr);
    m_Bar->m_Scene->addItem(m_Layer);
    m_Bar->m_LayerList << m_Layer;
}

void tst_treebaritem::TearDown(){
    m_Bar->m_LayerList.clear();
    m_Layer = nullptr;
    delete m_Bar;
    m_Bar = nullptr;
    m_Layer = nullptr;
    delete m_Root;
    m_Root = nullptr;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void tst_treebaritem::FreeNode(Node *nd){
    if(Node *parent = nd->GetParent()) parent->RemoveChild(nd);
    nd->Delete();
}

NodeItem *tst_treebaritem::AddItem(Node *nd){
    NodeItem *item = new NodeItem(nullptr, m_Bar, nd, m_Layer);
    m_Layer->GetNodeItems() << item;
    item->SetRect(QRectF(0, 0, 100, 24));
    return item;
}

void tst_treebaritem::theBarSaysWhenAnythingOnItPointsAtALeavingNode(){
    Build();
    ViewNode *a = m_Root->MakeChild();
    ViewNode *b = m_Root->MakeChild();
    ViewNode *c = m_Root->MakeChild();
    AddItem(a);

    QVERIFY(!m_Bar->RefersToAny(QSet<Node*>()));
    QVERIFY(!m_Bar->RefersToAny(QSet<Node*>() << b));
    QVERIFY( m_Bar->RefersToAny(QSet<Node*>() << a));
    QVERIFY( m_Bar->RefersToAny(QSet<Node*>() << m_Root));

    LayerItem *empty = new LayerItem(nullptr, m_Bar, nullptr, c, nullptr);
    m_Bar->m_Scene->addItem(empty);
    m_Bar->m_LayerList << empty;
    QVERIFY( m_Bar->RefersToAny(QSet<Node*>() << c));
    QVERIFY(!m_Bar->RefersToAny(QSet<Node*>() << b));

    ViewNode *d = m_Root->MakeChild();
    NodeItem *leaving = AddItem(d);
    m_Layer->RemoveFromNodeItems(leaving);
    QVERIFY(!m_Layer->GetNodeItems().contains(leaving));
    QVERIFY(m_Bar->m_Scene->items().contains(leaving));
    QVERIFY( m_Bar->RefersToAny(QSet<Node*>() << d));

    TearDown();
}

void tst_treebaritem::aLetGoItemIsNoLongerTheDropTarget(){
    QFETCH(Qt::Orientation, orientation);
    Build();
    ViewNode *a = m_Root->MakeChild();
    NodeItem *item = AddItem(a);
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(orientation); }
    m_Layer->SetInsertTarget(item);
    QVERIFY(m_Layer->InsertTarget() == item);

    NodeList list = NodeList() << a;
    m_Bar->ForgetNodes(list);
    QVERIFY(!m_Layer->InsertTarget());
    QCOMPARE(item->GetNode(), static_cast<Node*>(nullptr));

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    TearDown();
}

void tst_treebaritem::aLetGoItemIsNoLongerTheDropTarget_data(){
    QTest::addColumn<Qt::Orientation>("orientation");
    QTest::newRow("upright") << Qt::Vertical;
    QTest::newRow("level") << Qt::Horizontal;
}

void tst_treebaritem::anItemLetGoOfItsNodeDrawsNothingAndGoesNextTurn(){
    QFETCH(bool, animated);

    Build();
    TreeBar::m_EnableAnimation = animated;

    ViewNode *leaf = m_Root->MakeChild();
    leaf->SetHoldView(true);
    NodeItem *item = AddItem(leaf);
    QPointer<NodeItem> watched = item;

    QRectF rect = item->GetRect();
    rect.setWidth(0);
    item->OnDeleted(rect);

    QVERIFY(!watched.isNull());
    QCOMPARE(item->GetNode(), static_cast<Node*>(leaf));
    QVERIFY(m_Bar->m_Scene->items().contains(item));

    item->ForgetNode();

    QCOMPARE(item->GetNode(), static_cast<Node*>(nullptr));
    QVERIFY(item->scene() == m_Bar->m_Scene);
    QVERIFY(!m_Layer->GetNodeItems().contains(item));
    QVERIFY(!item->isVisible());
    QVERIFY(item->GetAnimation()->state() != QAbstractAnimation::Running);

    FreeNode(leaf);

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(watched.isNull());

    TearDown();
}

void tst_treebaritem::anItemLetGoOfItsNodeDrawsNothingAndGoesNextTurn_data(){
    QTest::addColumn<bool>("animated");
    QTest::newRow("animated") << true;
    QTest::newRow("plain") << false;
}

void tst_treebaritem::theBarLetsGoOfEveryItemAboutTheNodesItIsGiven(){
    Build();
    TreeBar::m_EnableAnimation = true;

    ViewNode *going = m_Root->MakeChild();
    going->SetHoldView(true);
    ViewNode *staying = m_Root->MakeChild();
    staying->SetHoldView(true);

    NodeItem *goingItem = AddItem(going);
    NodeItem *stayingItem = AddItem(staying);

    NodeList nds = NodeList() << going;
    m_Bar->ForgetNodes(nds);

    QCOMPARE(goingItem->GetNode(), static_cast<Node*>(nullptr));
    QCOMPARE(stayingItem->GetNode(), static_cast<Node*>(staying));
    QVERIFY(!goingItem->isVisible());
    QVERIFY(stayingItem->isVisible());

    FreeNode(going);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    TearDown();
}

void tst_treebaritem::theBarLetsGoOfAnItemWhichIsAlreadyLeaving(){
    Build();
    TreeBar::m_EnableAnimation = true;

    ViewNode *leaf = m_Root->MakeChild();
    leaf->SetHoldView(true);
    NodeItem *item = AddItem(leaf);
    QPointer<NodeItem> watched = item;

    QRectF rect = item->GetRect();
    rect.setWidth(0);
    item->OnDeleted(rect);
    m_Layer->RemoveFromNodeItems(item);
    QVERIFY(!m_Layer->GetNodeItems().contains(item));
    QVERIFY(m_Bar->m_Scene->items().contains(item));

    NodeList nds = NodeList() << leaf;
    m_Bar->ForgetNodes(nds);

    QCOMPARE(item->GetNode(), static_cast<Node*>(nullptr));
    QVERIFY(!item->isVisible());

    FreeNode(leaf);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(watched.isNull());
    TearDown();
}

void tst_treebaritem::anItemLetGoRightAfterTheCurrentMovedIsOutOfTheScene(){
    Build();
    TreeBar::m_EnableAnimation = true;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);

    QList<ViewNode*> leaves;
    for(int i = 0; i < 60; i++){
        ViewNode *leaf = m_Root->MakeChild();
        leaf->SetHoldView(true);
        leaves << leaf;
        m_Layer->CreateNodeItem(leaf, i, 0, 0, 300);
    }
    ViewNode *start = leaves.last();
    ViewNode *target = leaves.at(3);
    m_Layer->SetNode(start);
    m_Layer->Adjust();
    QVERIFY(m_Layer->GetScroll() > m_Layer->MinScroll());

    NodeItem *item = nullptr;
    foreach(NodeItem *each, m_Layer->GetNodeItems())
        if(each->GetNode() == start) item = each;
    QVERIFY(item);
    QPointer<NodeItem> watched = item;
    const void *stale = item;

    const QRectF everywhere(-1e5, -1e5, 2e5, 2e5);
    QVERIFY(m_Bar->m_Scene->items(everywhere, Qt::IntersectsItemBoundingRect).contains(item));

    m_Bar->OnCurrentChanged(target);
    const qreal before = m_Layer->GetScroll();
    m_Layer->GetAnimation()->setCurrentTime(100);
    QVERIFY(m_Layer->GetScroll() != before);

    NodeList nds = NodeList() << start;
    m_Bar->OnNodeDeleted(nds);
    m_Bar->ForgetNodes(nds);
    QVERIFY(item->scene() == m_Bar->m_Scene);
    QVERIFY(!item->isVisible());
    QVERIFY(!m_Layer->GetNodeItems().contains(item));
    FreeNode(start);

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(watched.isNull());

    foreach(QGraphicsItem *gi, m_Bar->m_Scene->items(everywhere, Qt::IntersectsItemBoundingRect))
        QVERIFY(static_cast<const void*>(gi) != stale);
    QImage image(320, 640, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        m_Bar->m_Scene->render(&painter);
    }
    m_Layer->GetAnimation()->setCurrentTime(200);
    {
        QPainter painter(&image);
        m_Bar->m_Scene->render(&painter);
    }
    TearDown();
}

void tst_treebaritem::theBarLetsGoOfTheItemsBelowADirectory(){
    Build();
    TreeBar::m_EnableAnimation = false;

    ViewNode *dir = m_Root->MakeChild();
    ViewNode *child = dir->MakeChild();
    child->SetHoldView(true);

    NodeItem *item = AddItem(child);

    NodeList nds = NodeList() << dir;
    m_Bar->ForgetNodes(nds);

    QCOMPARE(item->GetNode(), static_cast<Node*>(nullptr));

    FreeNode(dir);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    TearDown();
}

void tst_treebaritem::theBarKeepsTheItemsItWasNotAskedAbout(){
    Build();
    TreeBar::m_EnableAnimation = false;

    ViewNode *one = m_Root->MakeChild();
    one->SetHoldView(true);
    ViewNode *two = m_Root->MakeChild();
    two->SetHoldView(true);

    NodeItem *first = AddItem(one);
    NodeItem *second = AddItem(two);

    NodeList nds = NodeList();
    m_Bar->ForgetNodes(nds);

    QCOMPARE(first->GetNode(), static_cast<Node*>(one));
    QCOMPARE(second->GetNode(), static_cast<Node*>(two));
    QCOMPARE(m_Layer->GetNodeItems().length(), 2);

    TearDown();
}

void tst_treebaritem::theExitHandlersBelongToTheLayerTheyReachInto(){
    Build();

    TreeBar::m_EnableAnimation = false;
    ViewNode *plain = m_Root->MakeChild();
    plain->SetHoldView(true);
    NodeItem *plainItem = AddItem(plain);
    QRectF rect = plainItem->GetRect();
    rect.setWidth(0);
    plainItem->OnDeleted(rect);

    QVERIFY2(QObject::disconnect(plainItem, &QObject::destroyed, m_Layer, nullptr),
             "the item's exit handler is not the layer's");

    TreeBar::m_EnableAnimation = true;
    ViewNode *animated = m_Root->MakeChild();
    animated->SetHoldView(true);
    NodeItem *animatedItem = AddItem(animated);
    QRectF other = animatedItem->GetRect();
    other.setWidth(0);
    animatedItem->OnDeleted(other);

    QVERIFY2(QObject::disconnect(animatedItem->GetAnimation(),
                                 &QPropertyAnimation::finished, m_Layer, nullptr),
             "the animation's exit handler is not the layer's");

    TearDown();
}

void tst_treebaritem::forgettingTheNodeTakesTheExitHandlersWithIt(){
    Build();
    TreeBar::m_EnableAnimation = false;

    ViewNode *leaf = m_Root->MakeChild();
    leaf->SetHoldView(true);
    NodeItem *item = AddItem(leaf);

    QRectF rect = item->GetRect();
    rect.setWidth(0);
    item->OnDeleted(rect);
    QVERIFY(QObject::disconnect(item, &QObject::destroyed, m_Layer, nullptr));

    item->OnDeleted(rect);
    item->ForgetNode();

    QVERIFY2(!QObject::disconnect(item, &QObject::destroyed, nullptr, nullptr),
             "a forgotten item still calls out on its own destruction");
    QVERIFY2(!QObject::disconnect(item->GetAnimation(),
                                  &QPropertyAnimation::finished, nullptr, nullptr),
             "a forgotten item's animation still calls out");

    FreeNode(leaf);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    TearDown();
}

void tst_treebaritem::anItemLetGoOfGoesWithItsLayer(){
    QFETCH(bool, animated);

    Build();
    TreeBar::m_EnableAnimation = animated;

    ViewNode *leaf = m_Root->MakeChild();
    leaf->SetHoldView(true);
    NodeItem *item = AddItem(leaf);
    QPointer<NodeItem> watched = item;

    QRectF rect = item->GetRect();
    rect.setWidth(0);
    item->OnDeleted(rect);

    NodeList nds = NodeList() << leaf;
    m_Bar->ForgetNodes(nds);
    FreeNode(leaf);

    QVERIFY(!watched.isNull());
    m_Bar->m_LayerList.removeAll(m_Layer);
    delete m_Layer;
    m_Layer = nullptr;
    QVERIFY(watched.isNull());

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    TearDown();
}

void tst_treebaritem::anItemLetGoOfGoesWithItsLayer_data(){
    QTest::addColumn<bool>("animated");
    QTest::newRow("animated") << true;
    QTest::newRow("plain") << false;
}

namespace {

class WatchingItem : public NodeItem {
public:
    WatchingItem(TreeBar *bar, Node *nd, LayerItem *layer)
        : NodeItem(nullptr, bar, nd, layer), m_Layer(layer) {}
    bool DestroyedIsHooked() const { return receivers(SIGNAL(destroyed(QObject*))) > 0;}
    ~WatchingItem() override {
        s_Died = true;
        s_DestroyedHooked = QObject::disconnect(this, &QObject::destroyed, m_Layer, nullptr);
        s_FinishedHooked = QObject::disconnect(GetAnimation(), &QPropertyAnimation::finished,
                                               m_Layer, nullptr);
    }
    static bool s_Died;
    static bool s_DestroyedHooked;
    static bool s_FinishedHooked;
private:
    LayerItem *m_Layer;
};
bool WatchingItem::s_Died = false;
bool WatchingItem::s_DestroyedHooked = false;
bool WatchingItem::s_FinishedHooked = false;

}

void tst_treebaritem::aLayerTakesTheExitHandlersOfItsLeavingItemsWithIt(){
    QFETCH(bool, animated);

    Build();
    TreeBar::m_EnableAnimation = animated;

    ViewNode *leaf = m_Root->MakeChild();
    leaf->SetHoldView(true);
    WatchingItem *item = new WatchingItem(m_Bar, leaf, m_Layer);
    m_Layer->GetNodeItems() << item;
    item->SetRect(QRectF(0, 0, 100, 24));

    QRectF rect = item->GetRect();
    rect.setWidth(0);
    item->OnDeleted(rect);
    QCOMPARE(item->parentItem(), static_cast<QGraphicsItem*>(m_Layer));
    if(!animated) QVERIFY(item->DestroyedIsHooked());

    WatchingItem::s_Died = false;
    m_Bar->m_LayerList.removeAll(m_Layer);
    delete m_Layer;
    m_Layer = nullptr;

    QVERIFY(WatchingItem::s_Died);
    QVERIFY2(!WatchingItem::s_DestroyedHooked,
             "the layer went with an item's 'destroyed' still hooked to it");
    QVERIFY2(!WatchingItem::s_FinishedHooked,
             "the layer went with an item's exit animation still hooked to it");

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    TearDown();
}

void tst_treebaritem::aLayerTakesTheExitHandlersOfItsLeavingItemsWithIt_data(){
    QTest::addColumn<bool>("animated");
    QTest::newRow("animated") << true;
    QTest::newRow("plain") << false;
}

void tst_treebaritem::aSceneWithoutTheItemDrawsNothingOfTheFreedNode(){
    QFETCH(bool, animated);

    Build();
    TreeBar::m_EnableAnimation = animated;

    ViewNode *leaf = m_Root->MakeChild();
    leaf->SetHoldView(true);
    leaf->SetTitle(QStringLiteral("a tab which is going"));
    NodeItem *item = AddItem(leaf);

    QRectF rect = item->GetRect();
    rect.setWidth(0);
    item->OnDeleted(rect);

    NodeList nds = NodeList() << leaf;
    m_Bar->ForgetNodes(nds);

    FreeNode(leaf);

    QImage image(200, 60, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        m_Bar->m_Scene->render(&painter);
    }

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    TearDown();
}

void tst_treebaritem::aSceneWithoutTheItemDrawsNothingOfTheFreedNode_data(){
    QTest::addColumn<bool>("animated");
    QTest::newRow("animated") << true;
    QTest::newRow("plain") << false;
}

void tst_treebaritem::theScrollButtonFollowsTheColourScheme(){
    Build();
    TreeBar::m_EnableAnimation = false;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    for(int i = 0; i < 60; i++){
        ViewNode *leaf = m_Root->MakeChild();
        leaf->SetHoldView(true);
        m_Layer->CreateNodeItem(leaf, i, 0, 0, 300);
    }
    QVERIFY(m_Layer->MaxScroll() > m_Layer->MinScroll());
    m_Layer->SetScroll(m_Layer->MaxScroll());
    m_Layer->OnScrolled();
    QVERIFY(m_Layer->m_PrevScrollButton);
    const QPoint at = (m_Layer->m_PrevScrollButton->sceneBoundingRect().topLeft()
                       + QPointF(3, 2)).toPoint();

    auto band = [&]() -> QColor {
        QImage image(320, 640, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        { QPainter painter(&image); m_Bar->m_Scene->render(&painter); }
        return image.pixelColor(at);
    };

    Theme::ApplyScheme(QStringLiteral("Dark"));
    const QColor dark = Theme::Color(Theme::BarScrollFade);
    QCOMPARE(band(), dark);

    Theme::ApplyScheme(QStringLiteral("Light"));
    const QColor light = Theme::Color(Theme::BarScrollFade);
    QVERIFY(light != dark);
    QCOMPARE(band(), light);

    Theme::ApplyScheme(QStringLiteral("Auto"));
    TearDown();
}

void tst_treebaritem::theScrollButtonFadesTheTabsOutOnATranslucentWindow(){
    struct Translucent {
        Translucent(){ Application::m_TransparentWindowEffective = true; }
        ~Translucent(){ Application::m_TransparentWindowEffective = false; }
    } translucent;

    Build();
    TreeBar::m_EnableAnimation = false;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical); }
    m_Bar->m_VerticalNodeHeight = 24;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    for(int i = 0; i < 60; i++){
        ViewNode *leaf = m_Root->MakeChild();
        leaf->SetHoldView(true);
        m_Layer->CreateNodeItem(leaf, i, 0, 0, 300);
    }
    QVERIFY(m_Layer->MaxScroll() > m_Layer->MinScroll());
    m_Layer->SetScroll(m_Layer->MaxScroll());
    m_Layer->OnScrolled();
    QVERIFY(m_Layer->m_PrevScrollButton);
    const QRectF bound = m_Layer->m_PrevScrollButton->sceneBoundingRect();
    const QPoint outer = (bound.topLeft() + QPointF(3, 2)).toPoint();
    const QPoint inner = (bound.bottomLeft() + QPointF(3, -1)).toPoint();

    Theme::ApplyScheme(QStringLiteral("Dark"));
    QImage image(320, 640, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    { QPainter painter(&image); m_Bar->m_Scene->render(&painter); }
    Theme::ApplyScheme(QStringLiteral("Auto"));

    const QColor ground = Theme::Color(Theme::Dark, Theme::BarBackgroundTranslucent);
    const QColor band = image.pixelColor(outer);
    QCOMPARE(band.alpha(), ground.alpha());
    QVERIFY(qAbs(band.red()   - ground.red())   <= 1);
    QVERIFY(qAbs(band.green() - ground.green()) <= 1);
    QVERIFY(qAbs(band.blue()  - ground.blue())  <= 1);
    const QColor edge = image.pixelColor(inner);
    QVERIFY(edge.alpha() > ground.alpha());
    TearDown();
}

void tst_treebaritem::theScrollArrowLinesUpWithThePlusIconAcrossTheBar(){
    const QList<Qt::Orientation> orientations =
        { Qt::Horizontal, Qt::Vertical };
    foreach(Qt::Orientation orientation, orientations){
        Build();
        TreeBar::m_EnableAnimation = false;
        { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(orientation); }
        const bool horizontal = orientation == Qt::Horizontal;
        m_Bar->m_HorizontalNodeWidth = 100;
        m_Bar->m_VerticalNodeHeight = 24;
        m_Bar->resize(horizontal ? QSize(640, 44) : QSize(40, 640));
        m_Bar->m_Scene->setSceneRect(0, 0, horizontal ? 640 : 40, horizontal ? 44 : 640);
        const QSize size = horizontal
            ? QSize(640, qRound(m_Layer->boundingRect().height())) : QSize(40, 640);
        m_Bar->m_Scene->setSceneRect(QRectF(QPointF(), size));
        const int tab = horizontal ? m_Bar->GetHorizontalNodeHeight() : 30;
        for(int i = 0; i < 60; i++){
            ViewNode *leaf = m_Root->MakeChild();
            leaf->SetHoldView(true);
            if(horizontal) m_Layer->CreateNodeItem(leaf, 0, i, 0, tab);
            else           m_Layer->CreateNodeItem(leaf, i, 0, 0, tab);
        }
        QVERIFY(m_Layer->MaxScroll() > m_Layer->MinScroll());
        m_Layer->SetScroll(m_Layer->MaxScroll());
        m_Layer->OnScrolled();
        QVERIFY(m_Layer->m_PrevScrollButton);

        Theme::ApplyScheme(QStringLiteral("Dark"));
        QImage image(size, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        { QPainter painter(&image); m_Bar->m_Scene->render(&painter); }

        const QColor ground = Theme::Color(Theme::BarBackground);
        const QColor band = Theme::Color(Theme::BarScrollFade);
        auto ink = [&](const QRect &rect) -> QRect {
            QRect box;
            for(int y = rect.top(); y <= rect.bottom(); y++){
                for(int x = rect.left(); x <= rect.right(); x++){
                    const QColor pixel = image.pixelColor(x, y);
                    if(pixel == ground || pixel == band) continue;
                    box = box.isNull() ? QRect(x, y, 1, 1) : box.united(QRect(x, y, 1, 1));
                }
            }
            return box;
        };
        const int fringe = m_Bar->ScaleByDevice(17);
        const QRect plus = horizontal
            ? QRect(size.width() - fringe, 0, fringe, size.height())
            : QRect(0, size.height() - fringe, size.width(), fringe);
        QRect outer = m_Layer->m_PrevScrollButton->sceneBoundingRect().toRect();
        if(horizontal) outer.setWidth(outer.width() / 2);
        else           outer.setHeight(outer.height() / 2);
        const QRect plusInk = ink(plus);
        const QRect arrowInk = ink(outer);
        QVERIFY(!plusInk.isNull());
        QVERIFY(!arrowInk.isNull());

        auto centre = [](const QRect &box) -> QPointF {
            return QPointF((box.left() + box.right() + 1) / 2.0,
                           (box.top() + box.bottom() + 1) / 2.0);
        };
        if(horizontal) QCOMPARE(centre(arrowInk).y(), centre(plusInk).y());
        else           QCOMPARE(centre(arrowInk).x(), centre(plusInk).x());

        Theme::ApplyScheme(QStringLiteral("Auto"));
        TearDown();
    }
}

void tst_treebaritem::theHandleUsesTheToolBarsCrossAxisMargin(){
    const QList<Qt::Orientation> orientations =
        { Qt::Horizontal, Qt::Vertical };
    for(Qt::Orientation orientation : orientations){
        QMainWindow barWindow;
        QMainWindow referenceWindow;
        TreeBar *bar = new TreeBar(nullptr, &barWindow);
        HandleReferenceToolBar *reference = new HandleReferenceToolBar();
        reference->setStyleSheet(QStringLiteral("QToolBar{ padding: %1px; spacing: %2px;}")
                                 .arg(bar->ScaleByDevice(TOOL_BAR_PADDING))
                                 .arg(bar->ScaleByDevice(TOOL_BAR_ICON_SPACING)));

        const Qt::ToolBarArea area = orientation == Qt::Horizontal
            ? Qt::TopToolBarArea : Qt::LeftToolBarArea;
        barWindow.addToolBar(area, bar);
        referenceWindow.addToolBar(area, reference);
        barWindow.resize(500, 500);
        referenceWindow.resize(500, 500);
        barWindow.layout()->activate();
        referenceWindow.layout()->activate();
        const QSize size = orientation == Qt::Horizontal
            ? QSize(500, 80) : QSize(80, 500);
        bar->resize(size);
        reference->resize(size);
        bar->ensurePolished();
        reference->ensurePolished();

        QStyleOptionToolBar option;
        bar->initStyleOption(&option);
        const QRect raw = bar->style()->subElementRect
            (QStyle::SE_ToolBarHandle, &option, bar);
        const QRect paint = bar->HandlePaintRect(raw);

        QRect expected = reference->HandleRect();
        if(orientation == Qt::Horizontal)
            expected.setRight(qMin(expected.right(), raw.right()));
        else
            expected.setBottom(qMin(expected.bottom(), raw.bottom()));
        QCOMPARE(paint, expected);

        bar->layout()->activate();
        QVERIFY(!paint.intersects(bar->m_View->geometry()));
        QVERIFY((orientation == Qt::Horizontal ? paint.width() : paint.height())
                >= bar->ScaleByDevice(BAR_HANDLE_THICKNESS));
    }
}

void tst_treebaritem::theMinimumTabHeightKeepsCompactBreathingRoom(){
    Build();
    m_Bar->resize(200, m_Bar->MinHeight());

    QCOMPARE(m_Bar->GetHorizontalNodeHeight(),
             m_Bar->ScaleByDevice(TREE_BAR_TAB_MINIMUM_HEIGHT));
    QVERIFY(TREE_BAR_TAB_MINIMUM_HEIGHT > 24);

    TearDown();
}

void tst_treebaritem::anIconIsCentredInAnEvenHeightThumbnailTitleBand(){
    const QRect titleBand(6, 22, 120, 20);
    const QSize favicon(16, 16);
    const QRect icon = NodeItem::CenteredIconRect(titleBand, favicon);

    QCOMPARE(icon, QRect(6, 24, 16, 16));
    QCOMPARE(icon.top() - titleBand.top(), titleBand.bottom() - icon.bottom());
}

void tst_treebaritem::aButtonsIconSitsInTheMiddleOfItsChip(){
    const QRectF chip(177, 10, 20, 20);
    const QRect icon = NodeItem::IconInChip(chip, QSize(12, 12));
    QCOMPARE(icon, QRect(181, 14, 12, 12));
    QCOMPARE(icon.left() - int(chip.left()), int(chip.right()) - (icon.right() + 1));
    QCOMPARE(icon.top() - int(chip.top()), int(chip.bottom()) - (icon.bottom() + 1));
    QCOMPARE(NodeItem::IconInChip(QRectF(0, 0, 16, 16), QSize(9, 9)), QRect(3, 3, 9, 9));

    Build();
    NodeItem *item = AddItem(m_Root->MakeChild());
    item->SetRect(QRectF(0, 0, 220, 40));
    const bool closeWasEnabled = TreeBar::m_EnableCloseButton;
    const bool cloneWasEnabled = TreeBar::m_EnableCloneButton;
    TreeBar::m_EnableCloseButton = true;
    TreeBar::m_EnableCloneButton = true;
    const QSize size(m_Bar->ScaleByDevice(10), m_Bar->ScaleByDevice(10));
    QCOMPARE(item->CloseIconRect(), NodeItem::IconInChip(item->CloseButtonRect(), size));
    QCOMPARE(item->CloneIconRect(), NodeItem::IconInChip(item->CloneButtonRect(), size));
    QCOMPARE(item->SoundIconRect(), NodeItem::IconInChip(item->SoundChipRect(), size));
    TreeBar::m_EnableCloseButton = closeWasEnabled;
    TreeBar::m_EnableCloneButton = cloneWasEnabled;
    TearDown();
}

void tst_treebaritem::aThumbnailTooThinToShowKeepsEveryControlOnTheTitleBand(){
    Build();
    ViewNode *leaf = m_Root->MakeChild();
    NodeItem *item = AddItem(leaf);

    const int tabHeight =
        m_Bar->ScaleByDevice(3) * 2 + m_Bar->ScaleByDevice(22)
        + m_Bar->ScaleByDevice(TREE_BAR_TAB_MINIMUM_IMAGE_HEIGHT) - 1;
    item->SetRect(QRectF(0, 0, 220, tabHeight));
    const QRectF bound = item->GetRect();
    const QRectF thumbnail = item->ThumbnailRect(bound);
    QVERIFY(thumbnail.height()
            < m_Bar->ScaleByDevice(TREE_BAR_TAB_MINIMUM_IMAGE_HEIGHT));

    const QRect titleBand = item->TitleBandRect(bound);
    const QSize faviconSize = m_Bar->ScaleByDevice(QSize(16, 16));
    const QList<QRect> icons = {
        NodeItem::CenteredIconRect(titleBand, faviconSize),
        item->CloseIconRect(),
        item->CloneIconRect(),
        item->SoundIconRect()
    };
    foreach(const QRect &icon, icons)
        QCOMPARE(icon.center().y(), icons.first().center().y());

    const bool closeWasEnabled = TreeBar::m_EnableCloseButton;
    const bool cloneWasEnabled = TreeBar::m_EnableCloneButton;
    TreeBar::m_EnableCloseButton = true;
    TreeBar::m_EnableCloneButton = true;
    const QRectF closeButton = item->CloseButtonRect();
    const QRectF cloneButton = item->CloneButtonRect();
    TreeBar::m_EnableCloseButton = closeWasEnabled;
    TreeBar::m_EnableCloneButton = cloneWasEnabled;
    QCOMPARE(closeButton.center().y(), QRectF(icons.first()).center().y());
    QCOMPARE(cloneButton.center().y(), QRectF(icons.first()).center().y());

    const QRectF textRect = item->TitleTextRect(bound, titleBand);
    QCOMPARE(textRect.top(), qreal(titleBand.top() - m_Bar->ScaleByDevice(1)));

    TearDown();
}

void tst_treebaritem::theBarDrawsOnceWhenToldAndNotAgainUntilTold(){
    QMainWindow window;
    TreeBar *bar = new TreeBar(nullptr, &window);
    ViewNode *root = new ViewNode();
    LayerItem *layer = new LayerItem(nullptr, bar, root, nullptr, nullptr);
    bar->m_Scene->addItem(layer);
    bar->m_LayerList << layer;
    window.addToolBar(Qt::TopToolBarArea, bar);
    window.resize(500, 300);
    window.show();
    QVERIFY(bar->isVisible());
    QTest::qWait(300);

    QSignalSpy drawn(bar->m_Scene, &QGraphicsScene::changed);
    for(int i = 0; i < 100; i++) bar->ScheduleRepaint();
    QTRY_COMPARE(drawn.count(), 1);
    QTest::qWait(700);
    QCOMPARE(drawn.count(), 1);

    window.hide();
    QVERIFY(!bar->isVisible());
    bar->ScheduleRepaint();
    QVERIFY(!bar->m_RepaintTimer.isActive());

    bar->m_LayerList.clear();
    delete root;
}

void tst_treebaritem::aLoadedTabWithNoIconOfItsOwnLooksLoaded_data(){
    QTest::addColumn<QUrl>("url");
    QTest::addColumn<QString>("scheme");
    for(const QString scheme : {QStringLiteral("Light"), QStringLiteral("Dark")}){
        QTest::newRow(qPrintable(QStringLiteral("no icon, ") + scheme))
            << QUrl(QStringLiteral("http://127.0.0.1:1/")) << scheme;
        QTest::newRow(qPrintable(QStringLiteral("settings, ") + scheme))
            << QUrl(QStringLiteral("vanilla://settings/")) << scheme;
    }
}

void tst_treebaritem::aLoadedTabWithNoIconOfItsOwnLooksLoaded(){
    QFETCH(QUrl, url);
    QFETCH(QString, scheme);
    Theme::ApplyScheme(scheme);
    QMainWindow window;
    TreeBar *bar = new TreeBar(nullptr, &window);
    ViewNode *root = new ViewNode();
    LayerItem *layer = new LayerItem(nullptr, bar, root, nullptr, nullptr);
    bar->m_Scene->addItem(layer);
    bar->m_LayerList << layer;
    window.addToolBar(Qt::TopToolBarArea, bar);
    window.resize(500, 300);
    window.show();

    bar->m_HorizontalNodeWidth = 160;
    ViewNode *node = root->MakeChild();
    node->SetHoldView(true);
    node->SetUrl(url);
    layer->CreateNodeItem(node, 0, 0, 0, 28);

    const auto draw = [&](){
        bar->m_Scene->setSceneRect(0, 0, 400, 40);
        QImage image(400, 40, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        bar->m_Scene->render(&painter);
        return image;
    };

    const QImage unloaded = draw();
    StubView view;
    node->SetView(&view);
    view.SetViewNode(node);
    const QImage loaded = draw();
    const auto ink = [](const QImage &image){
        const QColor ground = image.pixelColor(image.width() - 1, image.height() / 2);
        int count = 0;
        for(int y = 0; y < image.height(); y++)
            for(int x = 0; x < image.width(); x++){
                const QColor c = image.pixelColor(x, y);
                if(qAbs(c.lightness() - ground.lightness()) > 60) count++;
            }
        return count;
    };
    QVERIFY2(ink(loaded) > ink(unloaded) + 8,
             qPrintable(QStringLiteral("%1 against %2").arg(ink(loaded)).arg(ink(unloaded))));

    if(url.scheme() == QStringLiteral("vanilla")){
        const QImage filled = node->GetIcon().pixmap(QSize(16, 16)).toImage();
        node->SetView(nullptr);
        const QImage hollow = node->GetIcon().pixmap(QSize(16, 16)).toImage();
        QVERIFY(!filled.isNull());
        QVERIFY(filled != hollow);
        QCOMPARE(Application::GetIcon(url).pixmap(QSize(16, 16)).toImage(), hollow);
    }

    window.hide();
    bar->m_LayerList.clear();
    node->SetView(nullptr);
    view.SetViewNode(nullptr);
    delete root;
    Theme::ApplyScheme(QStringLiteral("Auto"));
}

QList<NodeItem*> tst_treebaritem::BuildRun(int pinned, int plain, int height){
    Build();
    TreeBar::m_EnableAnimation = false;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical);}
    m_Bar->resize(320, 640);
    m_Bar->m_VerticalNodeHeight = height;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    QList<NodeItem*> items;
    for(int i = 0; i < pinned + plain; i++){
        ViewNode *tab = MakeTab(m_Root, i < pinned);
        items << m_Layer->CreateNodeItem(tab, i, 0, 0, 300);
    }
    m_Layer->PlaceItems();
    return items;
}

int tst_treebaritem::TilesInAFrame(NodeItem *tile) const {
    int columns, lines;
    Theme::TileGrid(QSizeF(m_Bar->GetVerticalNodeWidth() + 1 - tile->GetRect().left(),
                           m_Bar->GetVerticalNodeHeight()),
                    QSizeF(m_Bar->ScaleByDevice(PINNED_TILE_MIN_WIDTH),
                           m_Bar->ScaleByDevice(PINNED_TILE_MIN_HEIGHT)),
                    columns, lines);
    return columns * lines;
}

void tst_treebaritem::aTitleWithNoRoomFadesOut(){
    Build();
    ViewNode *node = m_Root->MakeChild();
    node->SetHoldView(true);
    NodeItem *item = AddItem(node);
    item->SetRect(QRectF(0, 0, 200, 28));
    const bool closeWasEnabled = TreeBar::m_EnableCloseButton;
    const bool cloneWasEnabled = TreeBar::m_EnableCloneButton;
    TreeBar::m_EnableCloseButton = true;
    TreeBar::m_EnableCloneButton = true;
    m_Bar->m_Scene->setSceneRect(0, 0, 200, 28);
    const auto draw = [&](const QString &title){
        node->SetTitle(title);
        QImage image(200, 28, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        item->paint(&painter, nullptr, nullptr);
        return image;
    };

    const auto ink = [&](const QImage &image, const QImage &ground, int from, int to){
        int most = 0;
        for(int y = 0; y < image.height(); y++)
            for(int x = from; x < to; x++)
                most = qMax(most, qAbs(image.pixelColor(x, y).lightness()
                                       - ground.pixelColor(x, y).lightness()));
        return most;
    };
    const int step = m_Bar->ScaleByDevice(8);
    foreach(bool hovered, QList<bool>() << false << true){
        item->m_IsHovered = hovered;
        const int buttons = hovered ? m_Bar->ScaleByDevice(18) * 2 : 0;
        const QRect band = item->TitleBandRect(item->boundingRect())
            .adjusted(m_Bar->ScaleByDevice(20), 0, -buttons, 0);
        const int right = band.right() + 1;
        const QImage ground = draw(QStringLiteral(" "));
        const QImage faded = draw(QString(80, QLatin1Char('m')));
        const int full = ink(faded, ground, right - step * 6, right - step * 4);
        const int middle = ink(faded, ground, right - step, right - step / 2);
        const int end = ink(faded, ground, right - step / 2, right);
        QVERIFY2(full > middle && middle > end && end < full / 3,
                 qPrintable(QStringLiteral("%1 %2 %3").arg(full).arg(middle).arg(end)));

        const int letters = band.width() / QFontMetrics(TreeBarTitleFont()).horizontalAdvance(QLatin1Char('m'));
        const QString fits = QString(letters, QLatin1Char('m'));
        const int last = band.left() + QFontMetrics(TreeBarTitleFont()).horizontalAdvance(fits);
        const QImage narrow = draw(fits);
        QVERIFY(ink(narrow, ground, last - step * 2, last) > full / 2);
        item->SetRect(QRectF(0, 0, 400, 28));
        const QImage wide = draw(fits);
        item->SetRect(QRectF(0, 0, 200, 28));
        QCOMPARE(narrow.copy(0, 0, last, 28), wide.copy(0, 0, last, 28));
    }
    item->m_IsHovered = false;
    TreeBar::m_EnableCloseButton = closeWasEnabled;
    TreeBar::m_EnableCloneButton = cloneWasEnabled;
    TearDown();
}

void tst_treebaritem::aTilesTooltipIsTheTitleOfTheMoment(){
    const QList<NodeItem*> items = BuildRun(1, 1);
    QVERIFY(items[0]->IsTile());
    items[0]->GetNode()->SetTitle(QStringLiteral("renamed;ID"));
    QVERIFY(items[0]->toolTip().isEmpty());

    items[0]->UpdateTileToolTip();
    QCOMPARE(items[0]->toolTip(), QStringLiteral("renamed"));

    items[0]->GetNode()->SetTitle(QStringLiteral("again"));
    items[0]->UpdateTileToolTip();
    QCOMPARE(items[0]->toolTip(), QStringLiteral("again"));

    items[1]->UpdateTileToolTip();
    QVERIFY(items[1]->toolTip().isEmpty());
    TearDown();
}

void tst_treebaritem::pinnedTabsShareTheRoomOfOneTabAndTheRestFollow(){
    const QList<NodeItem*> items = BuildRun(3, 2);
    QVERIFY(TilesInAFrame(items[0]) >= 3);
    const qreal height = m_Bar->GetVerticalNodeHeight();
    const qreal top = items[3]->GetRect().top() - height;
    for(int i = 0; i < 3; i++){
        QVERIFY(items[i]->IsTile());
        QCOMPARE(m_Layer->FrameOf(i), 0);
        QVERIFY(items[i]->GetRect().top() >= top);
        QVERIFY(items[i]->GetRect().bottom() <= top + height);
        QCOMPARE(items[i]->GetRect().size(), items[0]->GetRect().size());
        QCOMPARE(items[i]->TileSlot(), items[i]->GetRect());
    }
    QCOMPARE(items[1]->GetRect().top(), items[0]->GetRect().top());
    QVERIFY(items[1]->GetRect().left() > items[0]->GetRect().left());
    QVERIFY(!items[3]->IsTile());
    QCOMPARE(m_Layer->FrameOf(3), 1);
    QCOMPARE(m_Layer->FrameOf(4), 2);
    QCOMPARE(items[4]->GetRect().top(), items[3]->GetRect().top() + height);
    QCOMPARE(m_Layer->FrameCount(), 3);
    TearDown();
}

void tst_treebaritem::aRunInOneFrameIsInTheMiddleOfIt(){
    const QList<NodeItem*> items = BuildRun(2, 1);
    const qreal height = m_Bar->GetVerticalNodeHeight();
    const qreal top = items[2]->GetRect().top() - height;
    QVERIFY(items[0]->GetRect().height() * 2 <= height);
    const qreal above = items[0]->GetRect().top() - top;
    const qreal below = top + height - items[0]->GetRect().bottom();
    QVERIFY(above > 0);
    QVERIFY(qAbs(above - below) <= 1.0);
    TearDown();
}

void tst_treebaritem::aRunShortOfALineTakesTheWholeWidth(){
    for(int n : {1, 2}){
        const QList<NodeItem*> items = BuildRun(n, 1);
        QVERIFY(TilesInAFrame(items[0]) > 2 * n);
        const qreal left = items[0]->GetRect().left();
        const qreal width = m_Bar->GetVerticalNodeWidth() + 1 - left;
        for(int i = 0; i < n; i++){
            QCOMPARE(items[i]->GetRect().width(), floor(width / n));
            QCOMPARE(items[i]->GetRect().left(), left + i * floor(width / n));
        }
        TearDown();
    }
}

void tst_treebaritem::aRunPastOneFrameGoesOnAtTheTopOfTheNext(){
    QList<NodeItem*> items = BuildRun(1, 0);
    const int room = TilesInAFrame(items[0]);
    TearDown();
    items = BuildRun(room + 1, 1);
    const qreal height = m_Bar->GetVerticalNodeHeight();
    const qreal top = items[room + 1]->GetRect().top() - height * 2;
    QCOMPARE(m_Layer->FrameOf(room - 1), 0);
    QCOMPARE(m_Layer->FrameOf(room), 1);
    QCOMPARE(m_Layer->FrameCount(), 3);
    QCOMPARE(items[0]->GetRect().top(), top);
    QCOMPARE(items[room]->GetRect().top(), top + height);
    QCOMPARE(items[room]->GetRect().size(), items[0]->GetRect().size());
    TearDown();
}

void tst_treebaritem::foldingAwayPinnedChildrenLeavesNoGap(){
    Build();
    TreeBar::m_EnableAnimation = true;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical);}
    m_Bar->resize(320, 640);
    m_Bar->m_VerticalNodeHeight = 96;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    ViewNode *pinned = MakeTab(m_Root, true);
    ViewNode *folder = m_Root->MakeChild();
    folder->SetFolded(false);
    for(int i = 0; i < 3; i++){
        ViewNode *tab = MakeTab(folder, true);
    }
    ViewNode *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    ViewNode *last = m_Root->MakeChild();
    last->SetHoldView(true);
    m_Layer->CreateNodeItem(pinned, 0, 0, 0, 300);
    NodeItem *folderItem = m_Layer->CreateNodeItem(folder, 1, 0, 0, 300);
    for(int i = 0; i < 3; i++) m_Layer->CreateNodeItem(folder->GetChildAt(i), 2 + i, 0, 1, 300);
    NodeItem *tailItem = m_Layer->CreateNodeItem(tail, 5, 0, 0, 300);
    m_Layer->CreateNodeItem(last, 6, 0, 0, 300);
    m_Layer->PlaceItems();
    const qreal height = m_Bar->GetVerticalNodeHeight();
    QCOMPARE(tailItem->GetRect().top(), folderItem->GetRect().top() + height * 2);

    folder->SetFolded(true);
    NodeList changed{folder};
    m_Bar->OnFoldedChanged(changed);
    QVERIFY(m_Layer->FinishAnimations());
    QCOMPARE(tailItem->GetRect().top(), folderItem->GetRect().top() + height);
    QCOMPARE(m_Layer->FrameCount(), 4);
    QCOMPARE(m_Layer->GetNodeItems().length(), 4);
    QCOMPARE(m_Layer->FrameOf(2), 2);
    QCOMPARE(m_Layer->FrameOf(3), 3);
    TearDown();
}

void tst_treebaritem::aTileDraggedAmongItsRunTakesTheNearestSlot(){
    const QList<NodeItem*> items = BuildRun(4, 1);
    QVERIFY(TilesInAFrame(items[0]) >= 4);
    const QRectF slot2 = items[2]->TileSlot();
    NodeItem *dragged = items[0];
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(slot2.center() - dragged->GetRect().center());
    m_Layer->CorrectOrder();
    const QList<NodeItem*> order = m_Layer->GetNodeItems();
    QCOMPARE(order, (QList<NodeItem*>{items[1], items[2], items[0], items[3], items[4]}));
    QCOMPARE(dragged->TileSlot(), slot2);
    QCOMPARE(items[1]->GetRect().topLeft(), QPointF(m_Layer->GetNodeItems()[0]->TileSlot().topLeft()));
    QCOMPARE(items[1]->TileSlot().left() < items[2]->TileSlot().left(), true);
    TearDown();
}

void tst_treebaritem::aSlidingTileStaysOpaque(){
    const QList<NodeItem*> items = BuildRun(4, 1);
    QVERIFY(TilesInAFrame(items[0]) >= 4);
    QVERIFY(items[1]->TileSlot().height() < m_Bar->GetVerticalNodeHeight());
    TreeBar::m_EnableAnimation = true;
    const QRectF slot2 = items[2]->TileSlot();
    NodeItem *dragged = items[0];
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(slot2.center() - dragged->GetRect().center());
    m_Layer->CorrectOrder();
    QCOMPARE(items[1]->GetAnimation()->state(), QAbstractAnimation::Running);
    items[1]->GetAnimation()->setCurrentTime(100);
    QCOMPARE(items[1]->TransitionRatio(), 1.0);
    QVERIFY(m_Layer->FinishAnimations());
    dragged->setSelected(false);

    const QRectF slot = items[3]->TileSlot();
    items[3]->OnCreated(slot);
    items[3]->GetAnimation()->setCurrentTime(50);
    const qreal ratio = items[3]->TransitionRatio();
    QVERIFY(ratio > 0 && ratio < 1);
    QCOMPARE(ratio, items[3]->GetRect().height() / slot.height());
    QVERIFY(m_Layer->FinishAnimations());
    TearDown();
}

void tst_treebaritem::aTileDraggedOffItsRunMovesNothingOnTheWay(){
    const QList<NodeItem*> items = BuildRun(3, 3);
    QList<QRectF> before;
    for(NodeItem *item : items) before << item->GetRect();
    NodeItem *dragged = items[0];
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(items[5]->GetRect().center() - dragged->GetRect().center());
    m_Layer->CorrectOrder();
    QCOMPARE(m_Layer->GetNodeItems(), items);
    for(int i = 1; i < items.length(); i++) QCOMPARE(items[i]->GetRect(), before[i]);
    TearDown();
}

void tst_treebaritem::aTileLetGoOffItsRunAcrossGoesBackToItsSlot(){
    Build();
    TreeBar::m_EnableAnimation = true;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Horizontal);}
    m_Bar->resize(1280, 160);
    m_Bar->m_HorizontalNodeWidth = 160;
    m_Bar->m_Scene->setSceneRect(0, 0, 1280, 160);
    QList<NodeItem*> items;
    for(int i = 0; i < 6; i++){
        ViewNode *tab = MakeTab(m_Root, i < 3);
        items << m_Layer->CreateNodeItem(tab, 0, i, 0, 24);
    }
    m_Layer->PlaceItems();
    NodeItem *dragged = items[1];
    QVERIFY(dragged->IsTile());
    const QRectF slot = dragged->TileSlot();
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(items[5]->GetRect().center() - dragged->GetRect().center());
    m_Layer->CorrectOrder();
    QCOMPARE(m_Layer->GetNodeItems(), items);
    dragged->OnUngrabbed();
    QCOMPARE(dragged->GetAnimation()->endValue().toRectF(), slot);
    dragged->GetAnimation()->stop();

    ViewNode *folder = m_Root->MakeChild();
    ViewNode *inside = folder->MakeChild();
    inside->SetHoldView(true);
    auto *second = new LayerItem(nullptr, m_Bar, inside, nullptr, nullptr);
    m_Bar->m_Scene->addItem(second);
    m_Bar->m_LayerList << second;
    m_Layer->PlaceItems();
    NodeItem *there = second->CreateNodeItem(inside, 1, 0, 0, m_Bar->GetHorizontalNodeHeight());
    const QRectF stays = there->GetRect();
    dragged->setPos(QPointF());
    dragged->setSelected(true);
    QGraphicsSceneMouseEvent move(QEvent::GraphicsSceneMouseMove);
    move.setButtons(Qt::LeftButton);
    move.setButtonDownScenePos(Qt::LeftButton, dragged->sceneBoundingRect().center());
    move.setLastScenePos(dragged->sceneBoundingRect().center());
    move.setScenePos(there->GetRect().center());
    dragged->mouseMoveEvent(&move);
    dragged->setPos(there->GetRect().center() - dragged->GetRect().center());
    QVERIFY(dragged->sceneBoundingRect().contains(there->GetRect().center()));
    m_Layer->CorrectOrder();
    QCOMPARE(dragged->Layer(), m_Layer);
    QCOMPARE(there->GetRect(), stays);
    Node *dir = nullptr;
    NodeList list;
    QVERIFY(dragged->TileDropOrder(dragged->sceneBoundingRect().center(), dir, list));
    QCOMPARE(dir, static_cast<Node*>(folder));
    QCOMPARE(list, NodeList() << inside << dragged->GetNode());
    const QPointF gap(there->GetRect().right() + m_Bar->GetHorizontalNodeWidth(), there->GetRect().center().y());
    QVERIFY(dragged->TileDropOrder(gap, dir, list));
    QCOMPARE(dir, static_cast<Node*>(folder));
    QCOMPARE(list, NodeList() << inside << dragged->GetNode());
    QVERIFY(!dragged->TileDropOrder(items[4]->sceneBoundingRect().center(), dir, list));
    dragged->setSelected(false);
    TreeBar::m_EnableAnimation = false;
    TearDown();
}

void tst_treebaritem::aWidenedTilesRunReachesNoFurtherThanItsFrames(){
    Build();
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Horizontal);}
    m_Bar->resize(1280, 160);
    m_Bar->m_HorizontalNodeWidth = 160;
    m_Bar->m_Scene->setSceneRect(0, 0, 1280, 160);
    QList<NodeItem*> items;
    for(int i = 0; i < 3; i++){
        ViewNode *tab = MakeTab(m_Root, i == 0);
        items << m_Layer->CreateNodeItem(tab, 0, i, 0, 24);
    }
    m_Layer->PlaceItems();
    NodeItem *tile = items[0];
    QVERIFY(tile->IsTile());
    const QRectF slot = tile->TileSlot();
    QCOMPARE(slot.width(), 160.0);
    const qreal y = slot.center().y();
    const QPointF within(slot.right() - 2, y), beyond(slot.right() + 2, y);
    QVERIFY( m_Layer->OverOwnRun(tile, nullptr, nullptr, &within));
    QVERIFY(!m_Layer->OverOwnRun(tile, nullptr, nullptr, &beyond));
    TearDown();

    const QList<NodeItem*> items2 = BuildRun(1, 1, 28);
    QVERIFY(items2[0]->IsTile());
    const QPointF row = items2[1]->GetRect().center();
    QVERIFY(items2[0]->TileSlot().bottom() + m_Bar->ScaleByDevice(PINNED_TILE_MIN_HEIGHT) / 2.0 > row.y());
    QVERIFY(!m_Layer->OverOwnRun(items2[0], nullptr, nullptr, &row));
    TearDown();
}

void tst_treebaritem::aTileLetGoOverAnEmptyLayerGoesIntoItsFolder(){
    Build();
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Horizontal);}
    m_Bar->resize(1280, 160);
    m_Bar->m_HorizontalNodeWidth = 160;
    m_Bar->m_Scene->setSceneRect(0, 0, 1280, 160);
    ViewNode *tab = MakeTab(m_Root, true);
    NodeItem *dragged = m_Layer->CreateNodeItem(tab, 0, 0, 0, 24);
    m_Layer->PlaceItems();
    QVERIFY(dragged->IsTile());
    ViewNode *folder = m_Root->MakeChild();
    auto *empty = new LayerItem(nullptr, m_Bar, nullptr, folder);
    m_Bar->m_Scene->addItem(empty);
    m_Bar->m_LayerList << empty;
    QVERIFY(!empty->GetNode());
    const QPointF at(600, empty->sceneBoundingRect().center().y());
    Node *dir = nullptr;
    NodeList list;
    QVERIFY(dragged->TileDropOrder(at, dir, list));
    QCOMPARE(dir, static_cast<Node*>(folder));
    QCOMPARE(list, NodeList() << tab);

    if(!TreeBank::GetTrashRoot()) TreeBank::Initialize();
    ViewNode *closed = TreeBank::GetTrashRoot()->MakeChild();
    m_Bar->m_LayerList.removeOne(empty);
    delete empty;
    auto *left = new LayerItem(nullptr, m_Bar, nullptr, closed);
    m_Bar->m_Scene->addItem(left);
    m_Bar->m_LayerList << left;
    QVERIFY(!dragged->TileDropOrder(QPointF(600, left->sceneBoundingRect().center().y()), dir, list));
    FreeNode(closed);
    TearDown();
}

void tst_treebaritem::aTabDraggedOverARunOfTilesGoesPastAllOfIt(){
    const auto build = [this](int count, int plain){
        BuildRun(0, 0);
        QList<NodeItem*> items;
        for(int i = 0; i < count; i++)
            items << m_Layer->CreateNodeItem(MakeTab(m_Root, i != plain), i, 0, 0, 300);
        m_Layer->PlaceItems();
        return items;
    };
    QList<NodeItem*> items = build(4, 1);
    QCOMPARE(m_Layer->FrameCount(), 3);
    NodeItem *dragged = items[1];
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(QPointF(0, m_Layer->FrameStart(2) - dragged->GetRect().top()));
    m_Layer->CorrectOrder();
    QCOMPARE(m_Layer->GetNodeItems(), (QList<NodeItem*>{items[0], items[2], items[3], dragged}));
    QCOMPARE(dragged->GetNest(), 0);
    TearDown();

    items = build(3, 2);
    QCOMPARE(m_Layer->FrameCount(), 2);
    dragged = items[2];
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(QPointF(0, m_Layer->FrameStart(0) - dragged->GetRect().top()));
    m_Layer->CorrectOrder();
    QCOMPARE(m_Layer->GetNodeItems(), (QList<NodeItem*>{dragged, items[0], items[1]}));
    TearDown();
}

void tst_treebaritem::aTabDraggedUnderAFolderGoesIntoIt(){
    BuildRun(0, 0);
    ViewNode *tab = MakeTab(m_Root, false);
    ViewNode *folder = m_Root->MakeChild();
    MakeTab(folder, false);
    NodeItem *dragged = m_Layer->CreateNodeItem(tab, 0, 0, 0, 300);
    NodeItem *row = m_Layer->CreateNodeItem(folder, 1, 0, 0, 300);
    QVERIFY(row->GetNode()->IsDirectory());
    m_Layer->SetFocusedNode(dragged);
    dragged->setSelected(true);
    dragged->setPos(QPointF(0, row->GetRect().top() - dragged->GetRect().top()));
    m_Layer->CorrectOrder();
    QCOMPARE(m_Layer->GetNodeItems(), (QList<NodeItem*>{row, dragged}));
    QCOMPARE(dragged->GetNest(), 1);
    dragged->setPos(QPointF(0, row->GetRect().top() - dragged->GetRect().top()));
    m_Layer->CorrectOrder();
    QCOMPARE(m_Layer->GetNodeItems(), (QList<NodeItem*>{dragged, row}));
    QCOMPARE(dragged->GetNest(), 0);
    TearDown();
}

void tst_treebaritem::aTileLetGoOverAFolderDownTheBarGoesIntoIt(){
    QList<NodeItem*> items = BuildRun(2, 1);
    ViewNode *folder = m_Root->MakeChild();
    ViewNode *inside = folder->MakeChild();
    inside->SetHoldView(true);
    NodeItem *row = m_Layer->CreateNodeItem(folder, 3, 0, 0, 300);
    m_Layer->PlaceItems();
    NodeItem *dragged = items[0];
    dragged->setSelected(true);
    Node *dir = nullptr;
    NodeList list;
    QVERIFY(dragged->TileDropOrder(row->sceneBoundingRect().center(), dir, list));
    QCOMPARE(dir, static_cast<Node*>(folder));
    QCOMPARE(list, NodeList() << dragged->GetNode() << inside);
    QVERIFY(!dragged->TileDropOrder(items[2]->sceneBoundingRect().center(), dir, list));
    {
        folder->SetFolded(false);
        ViewNode *pinned = MakeTab(folder, true);
        folder->MoveChild(1, 0);
        NodeItem *tile = m_Layer->CreateNodeItem(pinned, 4, 0, 1, 300);
        m_Layer->PlaceItems();
        QVERIFY(tile->IsTile());
        const QPointF gap(m_Bar->GetVerticalNodeWidth() - 2, tile->GetRect().bottom() + 2);
        QVERIFY(!tile->sceneBoundingRect().contains(gap));
        QVERIFY(dragged->TileDropOrder(gap, dir, list));
        QCOMPARE(dir, static_cast<Node*>(folder));
        QCOMPARE(list, NodeList() << pinned << inside << dragged->GetNode());
    }
    TreeBar::m_EnableAnimation = true;
    const QRectF slot = dragged->TileSlot();
    dragged->setPos(items[2]->GetRect().center() - dragged->GetRect().center());
    dragged->OnUngrabbed();
    QCOMPARE(m_Layer->GetNodeItems().indexOf(dragged), 0);
    QCOMPARE(dragged->GetAnimation()->endValue().toRectF(), slot);
    dragged->GetAnimation()->stop();
    TreeBar::m_EnableAnimation = false;
    TearDown();
}

void tst_treebaritem::aPinnedTabCreatedGrowsFromItsTile(){
    BuildRun(2, 2);
    TreeBar::m_EnableAnimation = true;
    ViewNode *made = MakeTab(m_Root, true);
    m_Root->MoveChild(4, 2);
    QCOMPARE(m_Root->ChildrenIndexOf(made), 2);
    NodeList created{made};
    m_Bar->OnNodeCreated(created);

    NodeItem *item = nullptr;
    for(NodeItem *it : m_Layer->GetNodeItems()) if(it->GetNode() == made) item = it;
    QVERIFY(item);
    QVERIFY(item->IsTile());
    QPropertyAnimation *animation = item->GetAnimation();
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    const QRectF slot = item->TileSlot();
    QCOMPARE(animation->endValue().toRectF(), slot);
    const QRectF start = animation->startValue().toRectF();
    QCOMPARE(start.topLeft(), slot.topLeft());
    QCOMPARE(start.width(), slot.width());
    QCOMPARE(start.height(), 0.0);
    animation->stop();
    TreeBar::m_EnableAnimation = false;
    TearDown();
}

void tst_treebaritem::aTabCreatedAfterTheTilesGoesBetweenItsNeighbours(){
    const QList<NodeItem*> items = BuildRun(3, 2);
    ViewNode *made = m_Root->MakeChild();
    made->SetHoldView(true);
    m_Root->MoveChild(5, 4);
    NodeList created{made};
    m_Bar->OnNodeCreated(created);
    NodeList displayed;
    for(NodeItem *item : m_Layer->GetNodeItems()) displayed.append(item->GetNode());
    NodeList expected;
    for(int i = 0; i < 6; i++) expected << m_Root->GetChildAt(i);
    QCOMPARE(displayed, expected);
    const qreal height = m_Bar->GetVerticalNodeHeight();
    const QList<NodeItem*> now = m_Layer->GetNodeItems();
    QCOMPARE(now[4]->GetRect().top(), items[3]->GetRect().top() + height);
    QCOMPARE(items[4]->GetRect().top(), items[3]->GetRect().top() + height * 2);
    QCOMPARE(m_Layer->FrameCount(), 4);
    TearDown();
}

void tst_treebaritem::aFolderCreatedAfterTheTilesKeepsItsChildrenInOrder(){
    Build();
    TreeBar::m_EnableAnimation = false;
    { QSignalBlocker blocker(m_Bar); m_Bar->setOrientation(Qt::Vertical);}
    m_Bar->resize(320, 640);
    m_Bar->m_VerticalNodeHeight = 96;
    m_Bar->m_Scene->setSceneRect(0, 0, 320, 640);
    ViewNode *shown = m_Root->MakeChild();
    shown->SetFolded(false);
    for(int i = 0; i < 4; i++){
        ViewNode *tab = MakeTab(shown, i < 3);
    }
    ViewNode *tail = m_Root->MakeChild();
    tail->SetHoldView(true);
    m_Layer->CreateNodeItem(shown, 0, 0, 0, 300);
    for(int i = 0; i < 4; i++) m_Layer->CreateNodeItem(shown->GetChildAt(i), 1 + i, 0, 1, 300);
    m_Layer->CreateNodeItem(tail, 5, 0, 0, 300);
    m_Layer->PlaceItems();

    ViewNode *made = m_Root->MakeChild();
    made->SetFolded(false);
    for(int i = 0; i < 3; i++) made->MakeChild()->SetHoldView(true);
    m_Root->MoveChild(2, 0);
    NodeList created{made};
    m_Bar->OnNodeCreated(created);
    NodeList displayed;
    for(NodeItem *item : m_Layer->GetNodeItems()) displayed.append(item->GetNode());
    NodeList expected{made};
    expected << made->GetChildren() << shown << shown->GetChildren() << tail;
    QCOMPARE(displayed, expected);
    TearDown();
}

void tst_treebaritem::aTabPinnedSlidesFromWhereItWasSeen(){
    QList<NodeItem*> items = BuildRun(2, 3);
    TreeBar::m_EnableAnimation = true;
    const QHash<Node*, QRectF> seen = m_Bar->SeenRects();
    QCOMPARE(seen.size(), 5);
    QCOMPARE(seen.value(items[3]->GetNode()), items[3]->GetRect());

    items[3]->GetNode()->ToViewNode()->SetPinned(true);
    m_Layer->GetNodeItems().move(3, 2);
    m_Layer->PlaceItems();
    QList<QRectF> to;
    for(NodeItem *item : items) to << item->GetRect();
    QVERIFY(items[3]->IsTile());

    m_Bar->SlideFrom(seen);
    QPropertyAnimation *pinned = items[3]->GetAnimation();
    QCOMPARE(pinned->state(), QAbstractAnimation::Running);
    QCOMPARE(pinned->startValue().toRectF(), seen.value(items[3]->GetNode()));
    QCOMPARE(pinned->endValue().toRectF(), to[3]);
    QVERIFY(items[3]->GetRect() != to[3]);
    QCOMPARE(items[4]->GetAnimation()->state(), QAbstractAnimation::Running);
    QCOMPARE(items[4]->GetAnimation()->endValue().toRectF(), to[4]);
    QCOMPARE(items[2]->GetAnimation()->state(), QAbstractAnimation::Stopped);
    QCOMPARE(items[2]->GetRect(), to[2]);
    QVERIFY(m_Layer->FinishAnimations());
    for(int i = 0; i < items.length(); i++) QCOMPARE(items[i]->GetRect(), to[i]);

    TreeBar::m_EnableAnimation = false;
    QVERIFY(m_Bar->SeenRects().isEmpty());
    TearDown();
}

QTEST_MAIN(tst_treebaritem)
#include "tst_treebaritem.moc"
