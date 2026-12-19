#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QTemporaryDir>
#include <QFile>

#include <memory>
#include <functional>

#include "application.hpp"
#include "mainwindow.hpp"
#include "treebank.hpp"
#include "lightnode.hpp"
#include "treeserializer.hpp"
#include "treebar.hpp"

#include "testsupport.hpp"
#include "sourcetext.hpp"

class tst_pinnedtab : public QObject {
    Q_OBJECT

private slots:
    void initTestCase(){
        TestSupport::SilenceDebugOutput();
        TestSupport::DisableWidgetAnimation();
        TreeBank::Initialize();
    }
    void init();
    void cleanup();

    void aPinnedChildIsKeptInTheRunAndAnotherBehindIt_data();
    void aPinnedChildIsKeptInTheRunAndAnotherBehindIt();
    void everyMutationOfTheListKeepsTheRunAtTheHead();
    void aPinnedChildMovedToTheEndStaysInTheRun();
    void pinningMovesTheTabToTheRunsEndAndUnpinningJustBehindIt();
    void unpinningSeveralKeepsTheirOrder();
    void severalAtOnceTellEachWindowOnce();
    void theBarScrolledToItsEndStaysThere_data();
    void theBarScrolledToItsEndStaysThere();
    void aScrollOnItsWayStopsAtAnEndWhichCameNearer();
    void aLongFolderUnfoldedKeepsTheLastTabsStill_data();
    void aLongFolderUnfoldedKeepsTheLastTabsStill();
    void anotherFolderInTheLayerIsNotPutAtItsEnd();
    void theWindowsActionTogglesTheCurrentTab();
    void aFolderOrATabInTheTrashIsNotPinned();
    void aTabLosesItsMarkInTheTrashButNotInAFolderThere();
    void aCopyIsNotPinned();
    void theMarkIsSavedAndTheOrderIsMadeGoodOnReading();
    void closingTogetherLeavesThePinnedTabsAndTheirFolders();
    void closingRightLeftOrOthersLeavesThePinned();

    void theEvictionTakesTheOldestDroppableAndRaisesTheLimitOnlyForTheRest_data();
    void theEvictionTakesTheOldestDroppableAndRaisesTheLimitOnlyForTheRest();
    void theEvictionAsksEachViewWhenItIsTaken();
    void aPinnedTabIsHeldOnlyWithTheSettingOn();
    void everyWayOfLettingAHiddenViewGoAsksThePin();
    void anExtensionPinsThroughTheTreeAndAsksTheNodeAgain();

private:
    static ViewNode *Tab(ViewNode *parent, const QString &name, bool pinned = false){
        ViewNode *vn = parent->MakeChild();
        vn->SetHoldView(true);
        vn->SetTitle(name);
        vn->SetUrl(QUrl(QStringLiteral("https://example.com/") + name));
        if(pinned) TreeBank::SetPinned(vn, true);
        return vn;
    }
    static ViewNode *Directory(ViewNode *parent, const QString &title){
        ViewNode *vn = parent->MakeChild();
        vn->SetTitle(title);
        return vn;
    }
    TreeBar *ShowVerticalBar(){
        TreeBar *bar = m_Window->GetTreeBar();
        m_Window->resize(1000, 700);
        m_Window->addToolBar(Qt::LeftToolBarArea, bar);
        bar->show();
        bar->hide();
        bar->show();
        if(bar->orientation() != Qt::Vertical || bar->GetLayerList().isEmpty()) return nullptr;
        return bar;
    }
    static QString Titles(Node *parent){
        QStringList titles;
        foreach(Node *nd, parent->GetChildren()) titles << nd->GetTitle() + (nd->IsPinned() ? QStringLiteral("*") : QString());
        return titles.join(QLatin1Char(' '));
    }
    static void Settle(){
        QTRY_COMPARE(TreeBank::FreshDeleteCount(), 0);
        TreeBank::DoDelete();
    }

    std::unique_ptr<MainWindow> m_Window;
    TreeBank *m_Bank = nullptr;
};

void tst_pinnedtab::theBarScrolledToItsEndStaysThere_data(){
    QTest::addColumn<int>("pinnedBefore");
    QTest::addColumn<int>("pinnedInside");
    QTest::addColumn<int>("act");
    enum { Pin, Fold, Close, Unfold };
    QTest::newRow("a tab pinned") << 3 << 0 << int(Pin);
    QTest::newRow("a directory folded") << 0 << 0 << int(Fold);
    QTest::newRow("a directory folded, pinned tabs above") << 3 << 0 << int(Fold);
    QTest::newRow("a directory of pinned tabs folded") << 0 << 3 << int(Fold);
    QTest::newRow("a pinned tab closed") << 3 << 0 << int(Close);
    QTest::newRow("a pinned tab closed, the rest closer") << 25 << 0 << int(Close);
    QTest::newRow("a directory unfolded") << 0 << 0 << int(Unfold);
    QTest::newRow("a directory unfolded, pinned tabs above") << 3 << 0 << int(Unfold);
    QTest::newRow("a directory of pinned tabs unfolded") << 0 << 3 << int(Unfold);
}

void tst_pinnedtab::theBarScrolledToItsEndStaysThere(){
    QFETCH(int, pinnedBefore);
    QFETCH(int, pinnedInside);
    QFETCH(int, act);
    ViewNode *root = TreeBank::GetViewRoot();
    NodeList tabs;
    for(int i = 0; i < 60; ++i) tabs << Tab(root, QString::number(i));
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    dir->SetFolded(false);
    NodeList inside;
    for(int i = 0; i < 6; ++i) inside << Tab(dir, QStringLiteral("d") + QString::number(i));
    for(int i = 60; i < 64; ++i) tabs << Tab(root, QString::number(i));
    if(pinnedBefore) TreeBank::TogglePinned(tabs.mid(0, pinnedBefore));
    if(pinnedInside) TreeBank::TogglePinned(inside.mid(0, pinnedInside));
    if(act == 3) dir->SetFolded(true);

    const bool animated = TreeBar::EnableAnimation();
    if(!animated) TreeBar::ToggleEnableAnimation();
    auto restore = qScopeGuard([animated](){
        if(TreeBar::EnableAnimation() != animated) TreeBar::ToggleEnableAnimation();
    });
    TreeBar *bar = ShowVerticalBar();
    QVERIFY(bar);

    LayerItem *layer = bar->GetLayerList().first();
    QVERIFY(layer->MaxScroll() > layer->MinScroll());
    layer->SetScroll(layer->MaxScroll());
    layer->ResetTargetScroll();
    auto end = [bar](){
        LayerItem *layer = bar->GetLayerList().first();
        qreal far = 0;
        for(NodeItem *item : layer->GetNodeItems())
            if(!item->IsLeaving())
                far = qMax(far, layer->Seen(item->GetRect().translated(item->pos())).bottom());
        return far;
    };
    const qreal before = end();
    const qreal maxBefore = layer->MaxScroll();

    if(act == 1){
        dir->SetFolded(true);
        NodeList nds; nds << dir;
        TreeBank::EmitFoldedChanged(nds);
    } else if(act == 2){
        NodeList nds; nds << tabs[0];
        TreeBank::EmitNodeDeleted(nds);
    } else if(act == 3){
        dir->SetFolded(false);
        NodeList nds; nds << dir;
        TreeBank::EmitFoldedChanged(nds);
    } else {
        TreeBank::TogglePinned(NodeList() << tabs[pinnedBefore]);
    }
    for(int i = 0; i < 12; i++){
        QVERIFY2(qAbs(end() - before) <= 1.0,
                 qPrintable(QString::asprintf("at %d: %.1f, was %.1f", i, end(), before)));
        QTest::qWait(25);
    }
    layer = bar->GetLayerList().first();
    QVERIFY(!layer->IsLocked());
    if(act == 3) QVERIFY(layer->MaxScroll() > maxBefore);
    else QVERIFY(layer->MaxScroll() <= maxBefore);
    QVERIFY2(qAbs(layer->GetScroll() - layer->MaxScroll()) <= 0.5,
             qPrintable(QString::asprintf("scroll %.2f, end %.2f", layer->GetScroll(), layer->MaxScroll())));
    QVERIFY(qAbs(end() - before) <= 1.0);
}

void tst_pinnedtab::aLongFolderUnfoldedKeepsTheLastTabsStill_data(){
    QTest::addColumn<int>("pinned");
    QTest::addColumn<bool>("current");
    QTest::newRow("100 tabs") << 0 << false;
    QTest::newRow("300 pinned, then 10 tabs") << 300 << false;
    QTest::newRow("100 tabs, the current one shown folded") << 0 << true;
}

void tst_pinnedtab::aLongFolderUnfoldedKeepsTheLastTabsStill(){
    QFETCH(int, pinned);
    QFETCH(bool, current);
    ViewNode *root = TreeBank::GetViewRoot();
    for(int i = 0; i < 40; ++i) Tab(root, QString::number(i));
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    NodeList inside;
    for(int i = 0; i < pinned + (pinned ? 10 : 100); ++i)
        inside << Tab(dir, QStringLiteral("d") + QString::number(i));
    for(int i = 0; i < 10; ++i) Tab(root, QStringLiteral("a") + QString::number(i));
    if(pinned) TreeBank::TogglePinned(inside.mid(0, pinned));
    dir->SetFolded(true);
    if(current) m_Bank->SetCurrentViewNode(inside[50]->ToViewNode());
    const bool animated = TreeBar::EnableAnimation();
    if(!animated) TreeBar::ToggleEnableAnimation();
    auto restore = qScopeGuard([animated](){
        if(TreeBar::EnableAnimation() != animated) TreeBar::ToggleEnableAnimation();
    });
    TreeBar *bar = ShowVerticalBar();
    QVERIFY(bar);
    LayerItem *layer = bar->GetLayerList().first();
    layer->SetScroll(layer->MaxScroll());
    layer->ResetTargetScroll();
    const QList<NodeItem*> after = layer->GetNodeItems().mid(layer->GetNodeItems().length() - 10);
    auto seen = [layer](NodeItem *item){ return layer->Seen(item->GetRect().translated(item->pos()));};
    const qreal before = seen(after.last()).bottom();

    dir->SetFolded(false);
    NodeList nds; nds << dir;
    TreeBank::EmitFoldedChanged(nds);
    const QRectF bar0 = layer->scene()->sceneRect();
    for(int i = 0; i < 12; i++){
        QVERIFY2(qAbs(seen(after.last()).bottom() - before) <= 1.0,
                 qPrintable(QString::asprintf("at %d: %.1f, was %.1f", i, seen(after.last()).bottom(), before)));
        const qreal top = seen(after.first()).top();
        for(NodeItem *item : layer->GetNodeItems()){
            if(!item->GetNode() || item->GetNode()->GetParent() != dir) continue;
            const QRectF rect = seen(item);
            if(rect.height() < 1 || rect.bottom() <= top + 1 || rect.top() >= bar0.bottom()) continue;
            QVERIFY2(item->zValue() < after.first()->zValue(),
                     qPrintable(QString::asprintf("at %d: %s over the last ones, %.1f-%.1f, they from %.1f",
                                                  i, qPrintable(item->GetNode()->GetTitle()),
                                                  rect.top(), rect.bottom(), top)));
        }
        QTest::qWait(25);
    }
    QTRY_VERIFY(!layer->IsLocked());
    QVERIFY(qAbs(layer->GetScroll() - layer->MaxScroll()) <= 0.5);
    QVERIFY(qAbs(seen(after.last()).bottom() - before) <= 1.0);
}

void tst_pinnedtab::anotherFolderInTheLayerIsNotPutAtItsEnd(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *a = Directory(root, QStringLiteral("a"));
    ViewNode *b = Directory(root, QStringLiteral("b"));
    NodeList inA, inB;
    for(int i = 0; i < 60; ++i) inA << Tab(a, QStringLiteral("a") + QString::number(i));
    for(int i = 0; i < 30; ++i) inB << Tab(b, QStringLiteral("b") + QString::number(i));

    TreeBar *bar = m_Window->GetTreeBar();
    m_Window->resize(1000, 700);
    m_Window->addToolBar(Qt::TopToolBarArea, bar);
    bar->show();
    bar->hide();
    bar->show();
    QCOMPARE(bar->orientation(), Qt::Horizontal);

    m_Bank->SetCurrentViewNode(inA.last()->ToViewNode());
    TreeBank::EmitTreeStructureChanged();
    QCOMPARE(bar->GetLayerList().size(), 2);
    LayerItem *layer = bar->GetLayerList().last();
    layer->SetScroll(layer->MaxScroll());
    layer->ResetTargetScroll();
    QVERIFY(layer->GetScroll() > layer->MinScroll());

    ViewNode *current = inB[2]->ToViewNode();
    m_Bank->SetCurrentViewNode(current);
    TreeBank::EmitTreeStructureChanged();
    QCOMPARE(bar->GetLayerList().size(), 2);
    layer = bar->GetLayerList().last();
    QVERIFY(layer->MaxScroll() > layer->MinScroll());
    NodeItem *shown = nullptr;
    for(NodeItem *item : layer->GetNodeItems())
        if(item->GetNode() == current) shown = item;
    QVERIFY(shown);
    const QRectF seen = layer->Seen(shown->GetRect());
    QVERIFY2(seen.right() > 0 && seen.left() < layer->scene()->sceneRect().width(),
             qPrintable(QString::asprintf("at %.1f, scroll %.1f", seen.left(), layer->GetScroll())));
    m_Bank->SetCurrentViewNode(nullptr);
}

void tst_pinnedtab::aScrollOnItsWayStopsAtAnEndWhichCameNearer(){
    ViewNode *root = TreeBank::GetViewRoot();
    NodeList tabs;
    for(int i = 0; i < 60; ++i) tabs << Tab(root, QString::number(i));
    const bool animated = TreeBar::EnableAnimation();
    if(!animated) TreeBar::ToggleEnableAnimation();
    auto restore = qScopeGuard([animated](){
        if(TreeBar::EnableAnimation() != animated) TreeBar::ToggleEnableAnimation();
    });
    TreeBar *bar = ShowVerticalBar();
    QVERIFY(bar);

    LayerItem *layer = bar->GetLayerList().first();
    const qreal max = layer->MaxScroll();
    QVERIFY(max > 300);
    layer->SetScroll(max - 300);
    layer->ResetTargetScroll();
    layer->Scroll(300);
    QVERIFY(layer->IsLocked());
    NodeList closed; closed << tabs[5] << tabs[6] << tabs[7];
    TreeBank::EmitNodeDeleted(closed);
    QTRY_VERIFY(!layer->IsLocked());
    QTRY_VERIFY(layer->MaxScroll() < max);
    QVERIFY2(qAbs(layer->GetScroll() - layer->MaxScroll()) <= 0.5,
             qPrintable(QString::asprintf("scroll %.2f, end %.2f", layer->GetScroll(), layer->MaxScroll())));

    const qreal nearer = layer->MaxScroll();
    layer->SetScroll(nearer - 300);
    layer->ResetTargetScroll();
    layer->Scroll(300);
    QVERIFY(layer->IsLocked());
    layer->GetAnimation()->setDuration(5000);
    NodeList more; more << tabs[8] << tabs[9] << tabs[10];
    TreeBank::EmitNodeDeleted(more);
    QTRY_VERIFY(layer->MaxScroll() < nearer);
    QTRY_VERIFY(layer->GetScroll() > layer->MaxScroll());
    layer->GetAnimation()->stop();
    QVERIFY2(qAbs(layer->GetScroll() - layer->MaxScroll()) <= 0.5,
             qPrintable(QString::asprintf("scroll %.2f, end %.2f", layer->GetScroll(), layer->MaxScroll())));

    const qreal before = layer->MaxScroll();
    layer->SetScroll(before);
    layer->ResetTargetScroll();
    NodeList last; last << tabs[57] << tabs[58] << tabs[59];
    TreeBank::EmitNodeDeleted(last);
    QVERIFY(layer->IsLocked());
    layer->GetAnimation()->stop();
    QVERIFY(layer->GetScroll() > before - 30);
    QTRY_VERIFY(layer->MaxScroll() < before);
    QTRY_VERIFY2(qAbs(layer->GetScroll() - layer->MaxScroll()) <= 0.5,
                 qPrintable(QString::asprintf("scroll %.2f, end %.2f", layer->GetScroll(), layer->MaxScroll())));

    const qreal end = layer->MaxScroll();
    layer->SetScroll(end - 300);
    layer->ResetTargetScroll();
    layer->Scroll(300);
    QVERIFY(layer->IsLocked());
    layer->GetAnimation()->setDuration(5000);
    NodeList again; again << tabs[14] << tabs[15] << tabs[16];
    TreeBank::EmitNodeDeleted(again);
    QTRY_VERIFY(layer->GetScroll() > layer->MaxScroll() + 20);
    TreeBar::ToggleEnableAnimation();
    layer->Scroll(-10);
    TreeBar::ToggleEnableAnimation();
    QVERIFY2(qAbs(layer->GetScroll() - layer->MaxScroll()) <= 0.5,
             qPrintable(QString::asprintf("scroll %.2f, end %.2f", layer->GetScroll(), layer->MaxScroll())));
}

void tst_pinnedtab::init(){
    Application::SetCurrentWindow(static_cast<MainWindow*>(nullptr));
    m_Window.reset(Application::NewWindow(946));
    m_Bank = m_Window->GetTreeBank();
}

void tst_pinnedtab::cleanup(){
    TreeBank::SetKeepPinnedViews(false);
    Settle();
    Application::SetCurrentWindow(static_cast<MainWindow*>(nullptr));
    Application::RemoveWindow(946);
    TreeBank::Initialize();
    m_Window.reset();
}

void tst_pinnedtab::aPinnedChildIsKeptInTheRunAndAnotherBehindIt_data(){
    QTest::addColumn<int>("pinnedRun");
    QTest::addColumn<int>("length");
    QTest::addColumn<int>("asked");
    QTest::addColumn<bool>("pinned");
    QTest::addColumn<int>("landed");

    QTest::newRow("none pinned, a tab anywhere") << 0 << 3 << 2 << false << 2;
    QTest::newRow("none pinned, a pinned one at the end") << 0 << 3 << 3 << true << 0;
    QTest::newRow("a tab asked among the pinned") << 2 << 4 << 0 << false << 2;
    QTest::newRow("a tab asked at the run's end") << 2 << 4 << 2 << false << 2;
    QTest::newRow("a tab asked past the end") << 2 << 4 << 9 << false << 4;
    QTest::newRow("a tab asked at the end") << 2 << 4 << 4 << false << 4;
    QTest::newRow("a pinned one asked behind the run") << 2 << 4 << 3 << true << 2;
    QTest::newRow("a pinned one asked in the run") << 2 << 4 << 1 << true << 1;
    QTest::newRow("a pinned one asked before the start") << 2 << 4 << -1 << true << 0;
    QTest::newRow("all pinned, a tab") << 3 << 3 << 0 << false << 3;
    QTest::newRow("all pinned, a tab at the end") << 3 << 3 << 3 << false << 3;
    QTest::newRow("a pinned one asked at the end") << 2 << 4 << 4 << true << 2;
}

void tst_pinnedtab::aPinnedChildIsKeptInTheRunAndAnotherBehindIt(){
    QFETCH(int, pinnedRun);
    QFETCH(int, length);
    QFETCH(int, asked);
    QFETCH(bool, pinned);
    QFETCH(int, landed);

    ViewNode *root = TreeBank::GetViewRoot();
    for(int i = 0; i < length; i++) Tab(root, QString::number(i), i < pinnedRun);
    QCOMPARE(Node::PinnedIndex(root->GetChildren(), asked, pinned), landed);
}

void tst_pinnedtab::everyMutationOfTheListKeepsTheRunAtTheHead(){
    ViewNode *root = TreeBank::GetViewRoot();
    Tab(root, QStringLiteral("a"));
    Tab(root, QStringLiteral("p"), true);
    QCOMPARE(Titles(root), QStringLiteral("p* a"));

    auto loose = [](const QString &name, bool pinned){
        ViewNode *vn = new ViewNode();
        vn->SetHoldView(true);
        vn->SetTitle(name);
        vn->SetPinned(pinned);
        return vn;
    };
    ViewNode *b = loose(QStringLiteral("b"), false);
    b->SetParent(root);
    root->PrependChild(b);
    QCOMPARE(Titles(root), QStringLiteral("p* b a"));

    ViewNode *q = loose(QStringLiteral("q"), true);
    q->SetParent(root);
    root->AppendChild(q);
    QCOMPARE(Titles(root), QStringLiteral("p* q* b a"));

    ViewNode *c = loose(QStringLiteral("c"), false);
    c->SetParent(root);
    root->InsertChild(1, c);
    QCOMPARE(Titles(root), QStringLiteral("p* q* c b a"));

    root->MoveChild(root->ChildrenIndexOf(c), 0);
    QCOMPARE(Titles(root), QStringLiteral("p* q* c b a"));

    NodeList reversed = root->GetChildren();
    std::reverse(reversed.begin(), reversed.end());
    QVERIFY(TreeBank::SetChildrenOrder(root, reversed));
    QCOMPARE(Titles(root), QStringLiteral("q* p* a b c"));

    QVERIFY(TreeBank::MoveNode(root->GetChildAt(4), root, 0));
    QCOMPARE(Titles(root), QStringLiteral("q* p* c a b"));
}

void tst_pinnedtab::aPinnedChildMovedToTheEndStaysInTheRun(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *p1 = Tab(root, QStringLiteral("p1"), true);
    Tab(root, QStringLiteral("p2"), true);
    Tab(root, QStringLiteral("a"));

    root->MoveChild(root->ChildrenIndexOf(p1), root->ChildrenLength() - 1);
    QCOMPARE(Titles(root), QStringLiteral("p2* p1* a"));
}

void tst_pinnedtab::pinningMovesTheTabToTheRunsEndAndUnpinningJustBehindIt(){
    ViewNode *root = TreeBank::GetViewRoot();
    Tab(root, QStringLiteral("p"), true);
    ViewNode *a = Tab(root, QStringLiteral("a"));
    Tab(root, QStringLiteral("b"));
    ViewNode *c = Tab(root, QStringLiteral("c"));
    QCOMPARE(Titles(root), QStringLiteral("p* a b c"));

    QVERIFY(TreeBank::SetPinned(c, true));
    QCOMPARE(Titles(root), QStringLiteral("p* c* a b"));
    QVERIFY(!TreeBank::SetPinned(c, true));

    QVERIFY(TreeBank::SetPinned(root->GetFirstChild(), false));
    QCOMPARE(Titles(root), QStringLiteral("c* p a b"));

    TreeBank::TogglePinned(NodeList() << a);
    QCOMPARE(Titles(root), QStringLiteral("c* a* p b"));
}

void tst_pinnedtab::unpinningSeveralKeepsTheirOrder(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *a = Tab(root, QStringLiteral("a"), true);
    ViewNode *b = Tab(root, QStringLiteral("b"), true);
    Tab(root, QStringLiteral("c"), true);
    Tab(root, QStringLiteral("d"));

    TreeBank::TogglePinned(NodeList() << a << b);
    QCOMPARE(Titles(root), QStringLiteral("c* a b d"));

    TreeBank::TogglePinned(NodeList() << a << b);
    QCOMPARE(Titles(root), QStringLiteral("c* a* b* d"));
}

void tst_pinnedtab::severalAtOnceTellEachWindowOnce(){
    std::unique_ptr<MainWindow> other(Application::NewWindow(947));
    auto forget = qScopeGuard([](){ Application::RemoveWindow(947); });

    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    ViewNode *a = Tab(root, QStringLiteral("a"));
    ViewNode *b = Tab(root, QStringLiteral("b"));
    ViewNode *c = Tab(root, QStringLiteral("c"));
    ViewNode *d = Tab(dir, QStringLiteral("d"));

    QSignalSpy here(m_Bank, &TreeBank::TreeStructureChanged);
    QSignalSpy there(other->GetTreeBank(), &TreeBank::TreeStructureChanged);
    QStringList seen;
    const QMetaObject::Connection reading =
        connect(m_Bank, &TreeBank::TreeStructureChanged, this, [&](){
            seen << Titles(root) + QStringLiteral(" / ") + Titles(dir);
        });
    auto stopReading = qScopeGuard([reading](){ disconnect(reading); });

    TreeBank::TogglePinned(NodeList() << b << a << d);
    QCOMPARE(here.count(), 1);
    QCOMPARE(there.count(), 1);
    QCOMPARE(seen, QStringList() << QStringLiteral("b* a* dir c / d*"));

    TreeBank::TogglePinned(NodeList() << b << a << d);
    QCOMPARE(here.count(), 2);
    QCOMPARE(there.count(), 2);
    QCOMPARE(seen.last(), QStringLiteral("b a dir c / d"));

    TreeBank::TogglePinned(NodeList() << dir);
    QCOMPARE(here.count(), 2);
    QCOMPARE(there.count(), 2);

    TreeBank::TogglePinned(NodeList() << dir << c);
    QCOMPARE(here.count(), 3);
    QCOMPARE(there.count(), 3);
    QCOMPARE(seen.last(), QStringLiteral("c* b a dir / d"));

    QVERIFY(TreeBank::MoveNode(a, root, 0));
    QCOMPARE(here.count(), 4);
    QCOMPARE(there.count(), 4);
}

void tst_pinnedtab::theWindowsActionTogglesTheCurrentTab(){
    ViewNode *root = TreeBank::GetViewRoot();
    Tab(root, QStringLiteral("p"), true);
    Tab(root, QStringLiteral("a"));
    ViewNode *b = Tab(root, QStringLiteral("b"));

    QAction *action = m_Bank->Action(TreeBank::_TogglePinViewNode);
    QVERIFY(action);

    m_Bank->SetCurrentViewNode(nullptr);
    action->trigger();
    QCOMPARE(Titles(root), QStringLiteral("p* a b"));

    m_Bank->SetCurrentViewNode(b);
    action->trigger();
    QCOMPARE(Titles(root), QStringLiteral("p* b* a"));
    action->trigger();
    QCOMPARE(Titles(root), QStringLiteral("p* b a"));
    m_Bank->SetCurrentViewNode(nullptr);
}

void tst_pinnedtab::aFolderOrATabInTheTrashIsNotPinned(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    QVERIFY(!TreeBank::SetPinned(dir, true));
    dir->SetPinned(true);
    QVERIFY(!dir->IsPinned());

    ViewNode *a = Tab(TreeBank::GetTrashRoot(), QStringLiteral("a"));
    QVERIFY(!TreeBank::SetPinned(a, true));
    QVERIFY(!a->IsPinned());
}

void tst_pinnedtab::aTabLosesItsMarkInTheTrashButNotInAFolderThere(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *trash = TreeBank::GetTrashRoot();
    ViewNode *p = Tab(root, QStringLiteral("p"), true);
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    ViewNode *q = Tab(dir, QStringLiteral("q"), true);
    ViewNode *s = Tab(root, QStringLiteral("s"), true);

    QVERIFY(TreeBank::MoveNode(p, trash, 0));
    QVERIFY(!p->IsPinned());
    QVERIFY(TreeBank::MoveNode(dir, trash, 0));
    QVERIFY(q->IsPinned());
    QCOMPARE(Titles(trash), QStringLiteral("dir p"));

    QVERIFY(TreeBank::SetChildrenOrder(trash, NodeList() << s << dir << p));
    QVERIFY(!s->IsPinned());
    QCOMPARE(Titles(trash), QStringLiteral("s dir p"));
}

void tst_pinnedtab::aCopyIsNotPinned(){
    Node::SetBooting(false);
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *p = Tab(root, QStringLiteral("p"), true);
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    Tab(dir, QStringLiteral("a"));
    Tab(dir, QStringLiteral("q"), true);

    ViewNode *copy = p->Clone();
    QVERIFY(copy);
    QVERIFY(!copy->IsPinned());
    QCOMPARE(Titles(root), QStringLiteral("p* p dir"));

    ViewNode *dirCopy = dir->Clone();
    QVERIFY(dirCopy);
    QCOMPARE(Titles(dirCopy), QStringLiteral("q a"));
}

void tst_pinnedtab::theMarkIsSavedAndTheOrderIsMadeGoodOnReading(){
    QTemporaryDir temp;
    QVERIFY(temp.isValid());

    ViewNode *root = new ViewNode();
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    Tab(dir, QStringLiteral("a"));
    ViewNode *q = Tab(dir, QStringLiteral("q"));
    q->SetPinned(true);
    dir->SetChildren(dir->GetChildren());
    QCOMPARE(Titles(dir), QStringLiteral("q* a"));

    const QString path = temp.filePath(QStringLiteral("tree.json"));
    QVERIFY(TreeSerializer::WriteJsonFile(path, root));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray written = file.readAll();
    file.close();
    QCOMPARE(written.count("\"pinned\""), 1);

    ViewNode *reread = new ViewNode();
    Node::SetBooting(true);
    QVERIFY(TreeSerializer::ReadJsonFile(path, reread));
    Node::SetBooting(false);
    QCOMPARE(Titles(reread->GetFirstChild()), QStringLiteral("q* a"));
    delete reread;
    delete root;

    const QString hand = temp.filePath(QStringLiteral("hand.json"));
    QFile out(hand);
    QVERIFY(out.open(QIODevice::WriteOnly));
    out.write("{\"children\": [{\"holdview\": false, \"title\": \"dir\", \"pinned\": true, \"children\": ["
              "{\"holdview\": true, \"title\": \"a\", \"url\": \"https://a.test/\"},"
              "{\"holdview\": true, \"title\": \"b\", \"url\": \"https://b.test/\"},"
              "{\"holdview\": true, \"title\": \"p\", \"url\": \"https://p.test/\", \"pinned\": true}"
              "]}]}");
    out.close();
    reread = new ViewNode();
    Node::SetBooting(true);
    QVERIFY(TreeSerializer::ReadJsonFile(hand, reread));
    Node::SetBooting(false);
    QVERIFY(!reread->GetFirstChild()->IsPinned());
    QCOMPARE(Titles(reread->GetFirstChild()), QStringLiteral("p* a b"));
    delete reread;
}

void tst_pinnedtab::closingTogetherLeavesThePinnedTabsAndTheirFolders(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *p = Tab(root, QStringLiteral("p"), true);
    ViewNode *a = Tab(root, QStringLiteral("a"));
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    ViewNode *q = Tab(dir, QStringLiteral("q"), true);
    ViewNode *other = Directory(root, QStringLiteral("other"));
    ViewNode *b = Tab(other, QStringLiteral("b"));

    QCOMPARE(Node::DropPinned(NodeList() << p << a << dir << q << other << b),
             NodeList() << a << other << b);
}

void tst_pinnedtab::closingRightLeftOrOthersLeavesThePinned(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *p = Tab(root, QStringLiteral("p"), true);
    ViewNode *a = Tab(root, QStringLiteral("a"));
    ViewNode *dir = Directory(root, QStringLiteral("dir"));
    Tab(dir, QStringLiteral("q"), true);
    ViewNode *b = Tab(root, QStringLiteral("b"));
    ViewNode *c = Tab(root, QStringLiteral("c"));

    QCOMPARE(root->GetChildren(), NodeList() << p << a << dir << b << c);
    QCOMPARE(Node::SiblingsToClose(b, 1), NodeList() << c);
    QCOMPARE(Node::SiblingsToClose(b, -1), NodeList() << a);
    QCOMPARE(Node::SiblingsToClose(b, 0), NodeList() << a << c);
    QCOMPARE(Node::SiblingsToClose(c, 1), NodeList());
    QCOMPARE(Node::SiblingsToClose(p, 1), NodeList() << a << b << c);

    ViewNode *stray = Tab(root, QStringLiteral("stray"));
    root->RemoveChild(stray);
    QCOMPARE(Node::SiblingsToClose(stray, 1), NodeList() << a << b << c);
    QCOMPARE(Node::SiblingsToClose(stray, -1), NodeList());
    QCOMPARE(Node::SiblingsToClose(stray, 0), NodeList() << a << b << c);
    stray->SetParent(nullptr);
    QCOMPARE(Node::SiblingsToClose(stray, 1), NodeList());
    QCOMPARE(Node::SiblingsToClose(stray, -1), NodeList());
    QCOMPARE(Node::SiblingsToClose(stray, 0), NodeList());
    stray->SetParent(root);
    root->AppendChild(stray);
}

namespace {
struct EvictionRun { QString released; QString order; int limit; };
EvictionRun RunEviction(const QString &views, int limit,
                        std::function<void(int, QString&)> onRelease = nullptr){
    QString kinds = views;
    QList<int> list;
    for(int i = 0; i < views.length(); i++) list << i;
    QStringList released;
    const int after = TreeBank::Evict(list, limit,
        [&kinds](int i){ return kinds.at(i) == QLatin1Char('h');},
        [&kinds](int i){
            const QChar c = kinds.at(i);
            return c == QLatin1Char('d') ? TreeBank::EvictionDroppable :
                   c == QLatin1Char('p') ? TreeBank::EvictionProtected :
                                           TreeBank::EvictionHeld;
        },
        [&](int i){
            released << QString::number(i);
            if(onRelease) onRelease(i, kinds);
        });
    QStringList order;
    for(int i : list) order << QString::number(i);
    return { released.join(QLatin1Char(' ')), order.join(QLatin1Char(' ')), after };
}
}

void tst_pinnedtab::theEvictionTakesTheOldestDroppableAndRaisesTheLimitOnlyForTheRest_data(){
    QTest::addColumn<QString>("views");
    QTest::addColumn<int>("limit");
    QTest::addColumn<QString>("released");
    QTest::addColumn<QString>("order");
    QTest::addColumn<int>("limitAfter");

    QTest::newRow("within")              << "ddd"   << 3  << ""      << "0 1 2"   << 3;
    QTest::newRow("the oldest go")       << "dddd"  << 2  << "3 2"   << "0 1"     << 2;
    QTest::newRow("protected passed by") << "ddpp"  << 2  << "1 0"   << "2 3"     << 3;
    QTest::newRow("protected, first kept") << "pdp" << 1  << "1"     << "0 2"     << 2;
    QTest::newRow("protected over")      << "pppd"  << 1  << "3"     << "0 1 2"   << 3;
    QTest::newRow("first let go")        << "dppp"  << 1  << "0"     << "1 2 3"   << 3;
    QTest::newRow("none is no limit")    << "dddd"  << 0  << ""      << "0 1 2 3" << 0;
    QTest::newRow("below none")          << "dddd"  << -2 << ""      << "0 1 2 3" << -2;
    QTest::newRow("held not counted")    << "hhdd"  << 2  << ""      << "0 1 2 3" << 2;
    QTest::newRow("held passed by")      << "dhdhd" << 1  << "4 2"   << "3 0 1"   << 1;
    QTest::newRow("all held")            << "hhh"   << 1  << ""      << "0 1 2"   << 1;
    QTest::newRow("held over, kept")     << "hhhp"  << 1  << ""      << "0 1 2 3" << 1;
    QTest::newRow("held first")          << "hpd"   << 1  << "2"     << "0 1"     << 1;
    QTest::newRow("held and protected")  << "hpph"  << 1  << ""      << "0 1 2 3" << 2;
}

void tst_pinnedtab::theEvictionTakesTheOldestDroppableAndRaisesTheLimitOnlyForTheRest(){
    QFETCH(QString, views);
    QFETCH(int, limit);
    QFETCH(QString, released);
    QFETCH(QString, order);
    QFETCH(int, limitAfter);

    const EvictionRun run = RunEviction(views, limit);
    QCOMPARE(run.released, released);
    QCOMPARE(run.order, order);
    QCOMPARE(run.limit, limitAfter);
}

void tst_pinnedtab::theEvictionAsksEachViewWhenItIsTaken(){
    EvictionRun run = RunEviction(QStringLiteral("ppdd"), 1, [](int i, QString &kinds){
        if(i == 3) kinds[1] = QLatin1Char('d');
    });
    QCOMPARE(run.released, QStringLiteral("3 2 1"));
    QCOMPARE(run.order, QStringLiteral("0"));
    QCOMPARE(run.limit, 1);

    run = RunEviction(QStringLiteral("dddd"), 2, [](int i, QString &kinds){
        if(i == 3) kinds[2] = QLatin1Char('p');
    });
    QCOMPARE(run.released, QStringLiteral("3 1"));
    QCOMPARE(run.order, QStringLiteral("2 0"));
    QCOMPARE(run.limit, 2);

    run = RunEviction(QStringLiteral("ddd"), 1, [](int i, QString &kinds){
        if(i == 2) kinds[1] = QLatin1Char('h');
    });
    QCOMPARE(run.released, QStringLiteral("2"));
    QCOMPARE(run.order, QStringLiteral("0 1"));
    QCOMPARE(run.limit, 1);
}

void tst_pinnedtab::aPinnedTabIsHeldOnlyWithTheSettingOn(){
    ViewNode *root = TreeBank::GetViewRoot();
    ViewNode *pinned = Tab(root, QStringLiteral("pinned"), true);
    ViewNode *plain = Tab(root, QStringLiteral("plain"));

    QVERIFY(!TreeBank::HeldByPin(pinned));
    QVERIFY(!TreeBank::HeldByPin(plain));
    QVERIFY(!TreeBank::HeldByPin(nullptr));

    TreeBank::SetKeepPinnedViews(true);
    QVERIFY( TreeBank::HeldByPin(pinned));
    QVERIFY(!TreeBank::HeldByPin(plain));
    QVERIFY(!TreeBank::HeldByPin(nullptr));

    TreeBank::SetPinned(pinned, false);
    QVERIFY(!TreeBank::HeldByPin(pinned));
}

void tst_pinnedtab::everyWayOfLettingAHiddenViewGoAsksThePin(){
    const QString tree = SourceFile(QStringLiteral("/ui/treebank.cpp"));
    QVERIFY2(!tree.isEmpty(), "treebank.cpp was not read; check VANILLA_SOURCE_DIR");

    const QString create = BodyOf(tree, QStringLiteral("SharedView TreeBank::CreateView("));
    QVERIFY(create.contains(QStringLiteral("HeldByPin(")));
    QVERIFY(create.contains(QStringLiteral("Evict(m_AllViews")));
    QVERIFY(SourceFile(QStringLiteral("/app/application.cpp")).contains(
                QStringLiteral("LiftMaxViewCountIfNeed(TreeBank::CountedCurrents())")));

    const QString hidden = BodyOf(tree, QStringLiteral("void TreeBank::ReleaseHiddenView("));
    QVERIFY(hidden.contains(QStringLiteral("HeldByPin(")));

    const QString autoload = BodyOf(tree, QStringLiteral("void TreeBank::AutoLoad()"));
    QCOMPARE(autoload.count(QStringLiteral("CountedViews()")), 2);
    QVERIFY(!autoload.contains(QStringLiteral("m_AllViews.length()")));

    QVERIFY(BodyOf(tree, QStringLiteral("bool TreeBank::SetPinned(")).contains(QStringLiteral("WakeHeldLater(")));
    QVERIFY(BodyOf(tree, QStringLiteral("void TreeBank::LoadSettings()")).contains(QStringLiteral("WakeHeldLater(")));
    const QString later = BodyOf(tree, QStringLiteral("void TreeBank::WakeHeldLater("));
    QVERIFY(later.contains(QStringLiteral("QTimer::singleShot(0")));
    QVERIFY(later.contains(QStringLiteral("HeldByPin(held->GetViewNode())")));

    const struct { const char *file; const char *signature; int asked; } suspends[] = {
        { "/view/webengine/webengineview.cpp",      "void WebEngineView::Suspend()",      2 },
        { "/view/webengine/quickwebengineview.cpp", "void QuickWebEngineView::Suspend()", 2 },
        { "/view/edge/edgewebviewprofile.cpp",      "void EdgeWebView::Suspend()",        3 },
    };
    for(const auto &s : suspends){
        const QString body = BodyOf(SourceFile(QLatin1String(s.file)), QLatin1String(s.signature));
        QVERIFY2(!body.isEmpty(), s.signature);
        QVERIFY2(!body.contains(QStringLiteral("HiddenViewsStayActive()")), s.signature);
        QVERIFY2(body.count(QStringLiteral("StaysActiveWhenHidden()")) == s.asked, s.signature);
    }
}

void tst_pinnedtab::anExtensionPinsThroughTheTreeAndAsksTheNodeAgain(){
    const QString host = SourceFile(QStringLiteral("/app/extensionhost.cpp"));
    QVERIFY2(!host.isEmpty(), "extensionhost.cpp was not read; check VANILLA_SOURCE_DIR");

    const QString pin = BodyOf(host, QStringLiteral("bool ExtensionHost::Pin("));
    const int set = pin.indexOf(QStringLiteral("TreeBank::SetPinned(vn, pinned)"));
    QVERIFY(set != -1);
    QVERIFY(pin.indexOf(QStringLiteral("if(!self) return false;"), set) != -1);
    QVERIFY(pin.indexOf(QStringLiteral("vn = NodeOf(id);"), set) > pin.indexOf(QStringLiteral("if(!self) return false;"), set));
    QVERIFY(!pin.contains(QStringLiteral("->SetPinned(")));

    const QString update = BodyOf(host, QStringLiteral("QJsonObject ExtensionHost::Update("));
    const int pinned = update.indexOf(QStringLiteral("Pin(id, act.pinned)"));
    QVERIFY(pinned > update.indexOf(QStringLiteral("view->Load(act.url)")));
    QVERIFY(pinned < update.indexOf(QStringLiteral("SetAudioMuted(")));
    QVERIFY(!update.contains(QStringLiteral("act.hasPinned) && !vn->GetView()")));
    const QString create = BodyOf(host, QStringLiteral("QJsonObject ExtensionHost::Create("));
    QVERIFY(create.indexOf(QStringLiteral("Pin(id, true)")) > create.indexOf(QStringLiteral("if(!ours)")));
}

QTEST_MAIN(tst_pinnedtab)
#include "tst_pinnedtab.moc"
