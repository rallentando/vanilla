#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QObject>
#include <QJSEngine>
#include <QMenu>

#include <algorithm>

#include "minimap.hpp"

#include "testsupport.hpp"

class tst_minimap : public QObject {
    Q_OBJECT

private slots:

    void slideStaysAtZeroWhileTheDrawingFits(){
        QCOMPARE(MiniMap::SlideOffset(500.0, 800.0, 0.0), 0.0);
        QCOMPARE(MiniMap::SlideOffset(500.0, 800.0, 0.5), 0.0);
        QCOMPARE(MiniMap::SlideOffset(500.0, 800.0, 1.0), 0.0);
        QCOMPARE(MiniMap::SlideOffset(800.0, 800.0, 1.0), 0.0);
    }

    void slideSpendsTheSpareHeightLinearly(){
        QCOMPARE(MiniMap::SlideOffset(1300.0, 800.0, 0.0),   0.0);
        QCOMPARE(MiniMap::SlideOffset(1300.0, 800.0, 0.5), 250.0);
        QCOMPARE(MiniMap::SlideOffset(1300.0, 800.0, 1.0), 500.0);

        QCOMPARE(MiniMap::SlideOffset(1300.0, 800.0, -1.0),  0.0);
        QCOMPARE(MiniMap::SlideOffset(1300.0, 800.0,  2.0), 500.0);
    }

    void theWindowMovesLikeAScrollBarThumb(){
        struct Regime { qreal contentsHeight, viewportHeight, scale, strip; };
        const Regime regimes[] = {
            { 10000.0, 500.0, 0.08, 400.0 },
            {  4000.0, 500.0, 0.08, 400.0 },
        };
        for(const Regime &regime : regimes){
            const qreal drawing = regime.contentsHeight * regime.scale;
            const qreal indicator = regime.viewportHeight * regime.scale;
            const qreal room = regime.contentsHeight - regime.viewportHeight;
            const qreal travel =
                MiniMap::IndicatorTravel(drawing, regime.strip, indicator);
            QVERIFY(travel > 0);
            for(qreal r = 0.0; r <= 1.0; r += 0.25){
                const qreal top =
                    r * room * regime.scale
                    - MiniMap::SlideOffset(drawing, regime.strip, r);
                QVERIFY2(qAbs(top - r * travel) < 1e-9,
                         qPrintable(QStringLiteral("r=%1: top %2, thumb %3")
                                    .arg(r).arg(top).arg(r * travel)));
            }
        }
    }

    void aClickAimsTheMiddleOfTheViewport(){
        QCOMPARE(MiniMap::JumpRatio(50.0, 0.1, 0.0, 100.0, 1000.0), 0.5);

        const qreal slid = MiniMap::JumpRatio(300.0, 0.1, 200.0, 500.0, 10000.0);
        QVERIFY(qAbs(slid - 0.5) < 1e-9);

        QCOMPARE(MiniMap::JumpRatio(   0.0, 0.1, 0.0, 100.0, 1000.0), 0.0);
        QCOMPARE(MiniMap::JumpRatio(1000.0, 0.1, 0.0, 100.0, 1000.0), 1.0);

        QCOMPARE(MiniMap::JumpRatio(50.0, 0.1, 0.0, 1000.0, 1000.0), 0.5);
        QCOMPARE(MiniMap::JumpRatio(50.0, 0.1, 0.0, 2000.0, 1000.0), 0.5);
    }

    void aDragMapsTheThumbLinearly(){
        QCOMPARE(MiniMap::DragRatio(  0.0, 0.0, 300.0), 0.0);
        QCOMPARE(MiniMap::DragRatio(150.0, 0.0, 300.0), 0.5);
        QCOMPARE(MiniMap::DragRatio(300.0, 0.0, 300.0), 1.0);
        QCOMPARE(MiniMap::DragRatio(310.0, 0.0, 300.0), 1.0);
        QCOMPARE(MiniMap::DragRatio( -10.0, 0.0, 300.0), 0.0);

        QCOMPARE(MiniMap::DragRatio(200.0, 50.0, 300.0), 0.5);

        QCOMPARE(MiniMap::DragRatio(100.0, 0.0, 0.0), 0.5);
        QCOMPARE(MiniMap::DragRatio(100.0, 0.0, -5.0), 0.5);
    }

    void aWindowAsTallAsTheStripDragsTheSame(){
        QCOMPARE(MiniMap::DragTravel(800.0, 600.0, 40.0), 560.0);
        QCOMPARE(MiniMap::GrabOffset(130.0, 30.0, 0.25, 560.0, 560.0), 30.0);
        QCOMPARE(MiniMap::DragTravel(9580.0, 600.0, 580.0), 300.0);
        QCOMPARE(MiniMap::DragTravel(9600.0, 600.0, 600.0), 300.0);
        QCOMPARE(MiniMap::DragTravel(9620.0, 600.0, 620.0), 300.0);
        QCOMPARE(MiniMap::DragTravel(630.0, 600.0, 580.0), 50.0);
        QCOMPARE(MiniMap::DragTravel(500.0, 600.0, 400.0), 100.0);
        QCOMPARE(MiniMap::DragTravel(4.0, 600.0, 3.0), 1.0);
        QVERIFY(MiniMap::DragTravel(600.0, 600.0, 600.0) <= 0);

        for(const qreal y : { 5.0, 300.0, 590.0 }){
            const qreal grab = MiniMap::GrabOffset(y, y, 0.4, 20.0, 300.0);
            QVERIFY(qAbs(MiniMap::DragRatio(y, grab, 300.0) - 0.4) < 1e-9);
            QVERIFY(qAbs(MiniMap::DragRatio(y + 30, grab, 300.0) - 0.5) < 1e-9);
        }
    }

    void parseSiftsTheAnswerOfThePage(){
        QVariantMap answer;
        answer[QStringLiteral("w")] = 1000;
        answer[QStringLiteral("h")] = 5000;
        answer[QStringLiteral("over")] = true;
        QVariantList values;
        values << 0 << false << 10.0 << 20.0 << 100.0 << 10.0
               << 1 << false << 0.0 << 100.0 << 50.0 << 50.0
               << 4 << true << 4.0 << 4.0 << 40.0 << 20.0
               << 2 << true << 5.0 << 5.0 << 30.0 << 10.0
               << 3 << false << 2.0 << 3.0 << 40.0 << 20.0
               << 99 << false << 0.0 << 0.0 << 10.0 << 10.0
               << 0 << false << QStringLiteral("x")
               << 0.0 << 10.0 << 10.0
               << 0 << false << 0.0 << 0.0 << 0.0 << 10.0
               << 0 << false << 1.0;
        answer[QStringLiteral("blocks")] = values;

        QSizeF pageSize;
        bool overflowed = false;
        const QList<MiniMap::Block> blocks =
            MiniMap::ParseBlocks(answer, &pageSize, &overflowed);

        QCOMPARE(pageSize, QSizeF(1000, 5000));
        QVERIFY(overflowed);
        QCOMPARE(blocks.size(), 5);
        QCOMPARE(blocks.at(0).kind, static_cast<int>(MiniMap::TextBlock));
        QCOMPARE(blocks.at(0).rect, QRectF(10, 20, 100, 10));
        QCOMPARE(blocks.at(1).kind, static_cast<int>(MiniMap::MediaBlock));
        QCOMPARE(blocks.at(2).kind,
                 static_cast<int>(MiniMap::PositionedBackgroundBlock));
        QVERIFY(blocks.at(2).followsViewport);
        QCOMPARE(blocks.at(3).kind, static_cast<int>(MiniMap::ControlBlock));
        QVERIFY(blocks.at(3).followsViewport);
        QCOMPARE(blocks.at(4).kind, static_cast<int>(MiniMap::FrameBlock));
    }

    void positionedBlocksFollowTheViewportIndicator(){
        const MiniMap::Block ordinary = {
            QRectF(10, 300, 40, 20), MiniMap::TextBlock, false
        };
        const MiniMap::Block positioned = {
            QRectF(10, 30, 40, 20),
            MiniMap::PositionedBackgroundBlock, true
        };

        const QRectF ordinaryAtTop =
            MiniMap::PaintedBlockRect(ordinary, 1.0, 0.5, QPointF(0, 20), QPointF(0, 40));
        const QRectF ordinaryAtBottom =
            MiniMap::PaintedBlockRect(ordinary, 1.0, 0.5, QPointF(0, 120), QPointF(0, 190));
        const QRectF fixedAtTop =
            MiniMap::PaintedBlockRect(positioned, 1.0, 0.5, QPointF(0, 20), QPointF(0, 40));
        const QRectF fixedAtBottom =
            MiniMap::PaintedBlockRect(positioned, 1.0, 0.5, QPointF(0, 120), QPointF(0, 190));

        QCOMPARE(ordinaryAtBottom.top() - ordinaryAtTop.top(), -100.0);
        QCOMPARE(fixedAtBottom.top() - fixedAtTop.top(), 150.0);
        QCOMPARE(fixedAtTop.top() - 40.0, fixedAtBottom.top() - 190.0);
    }

    void blocksAreLaidAcrossTheStripAsTheyAreDownIt(){
        const QRectF at(10, 30, 40, 20);
        const MiniMap::Block ordinary = { at, MiniMap::TextBlock, false };
        const MiniMap::Block positioned = { at, MiniMap::TextBlock, true };
        QCOMPARE(MiniMap::PaintedBlockRect(ordinary, 2.0, 0.5, QPointF(7, 3),
                                           QPointF(100, 200)),
                 QRectF(3, 27, 40, 20));
        QCOMPARE(MiniMap::PaintedBlockRect(positioned, 2.0, 0.5, QPointF(7, 3),
                                           QPointF(100, 200)),
                 QRectF(110, 230, 40, 20));
    }

    void thePageLiesAcrossTheStrip_data(){
        QTest::addColumn<qreal>("contents");
        QTest::addColumn<qreal>("viewport");
        QTest::addColumn<qreal>("x");
        QTest::addColumn<bool>("whole");
        QTest::addColumn<qreal>("scale");
        QTest::addColumn<qreal>("offset");
        QTest::addColumn<qreal>("left");
        QTest::addColumn<qreal>("width");
        auto row = [](const char *name, qreal contents, qreal viewport,
                      qreal x, bool whole, qreal scale, qreal offset,
                      qreal left, qreal width){
            QTest::newRow(name) << contents << viewport << x << whole
                                << scale << offset << left << width;
        };
        row("no room, whole",        800, 800, 0, true,  0.1, 0, 0, 80);
        row("no room, fit",          800, 800, 0, false, 0.1, 0, 0, 80);
        row("wider view, whole",     800, 815, 0, true,  0.1, 0, 0, 80);
        row("wider view, fit",       800, 815, 0, false, 0.1, 0, 0, 80);
        row("little room, whole",    800, 781, 19, true,  0.1, 0, 0, 80);
        row("little room, fit",      800, 781, 19, false, 0.1, 0, 0, 80);
        row("least room, whole",     800, 780, 20, true,  0.1, 0, 2, 78);
        row("least room, fit",       800, 780, 20, false, 80.0 / 780, 800 * 80.0 / 780 - 80, 0, 80);
        row("left, whole",           2000, 1000, 0, true,     0.04, 0, 0, 40);
        row("middle, whole",         2000, 1000, 500, true,   0.04, 0, 20, 40);
        row("right, whole",          2000, 1000, 1000, true,  0.04, 0, 40, 40);
        row("left, fit",             2000, 1000, 0, false,    0.08, 0, 0, 80);
        row("middle, fit",           2000, 1000, 500, false,  0.08, 40, 0, 80);
        row("right, fit",            2000, 1000, 1000, false, 0.08, 80, 0, 80);
        row("past the end, whole",   2000, 1000, 1015, true,  0.04, 0, 40, 40);
        row("past the end, fit",     2000, 1000, 1015, false, 0.08, 80, 0, 80);
        row("negative, whole",       2000, 1000, -500, true,  0.04, 0, 0, 40);
        row("negative, fit",         2000, 1000, -500, false, 0.08, 0, 0, 80);
        row("very wide, left",       80000, 1000, 0, true,     0.001, 0, 0, 8);
        row("very wide, middle",     80000, 1000, 39500, true, 0.001, 0, 39.5, 8);
        row("very wide, right",      80000, 1000, 79000, true, 0.001, 0, 72, 8);
        row("very wide, fit",        80000, 1000, 79000, false, 0.08, 6320, 0, 80);
        row("full size, fit",        160, 80, 40, false, 1, 40, 0, 80);
        row("full size, whole",      160, 80, 40, true,  0.5, 0, 20, 40);
        row("no width yet, whole",   800, 0, 0, true,  0.1, 0, 0, 80);
        row("no width yet, fit",     800, 0, 0, false, 0.1, 0, 0, 80);
    }
    void thePageLiesAcrossTheStrip(){
        QFETCH(qreal, contents);
        QFETCH(qreal, viewport);
        QFETCH(qreal, x);
        QFETCH(bool, whole);
        const MiniMap::Across a =
            MiniMap::PlaceAcross(contents, viewport, x, 80, whole, 2, 8);
        QCOMPARE(a.room, contents - viewport >= 20 && viewport > 0
                         ? contents - viewport : 0.0);
        auto same = [](qreal a, qreal b){ return qAbs(a - b) < 1e-9;};
        QFETCH(qreal, scale);
        QFETCH(qreal, offset);
        QFETCH(qreal, left);
        QFETCH(qreal, width);
        QVERIFY2(same(a.scale, scale), qPrintable(QString::number(a.scale)));
        QVERIFY2(same(a.offset, offset), qPrintable(QString::number(a.offset)));
        QVERIFY2(same(a.left, left), qPrintable(QString::number(a.left)));
        QVERIFY2(same(a.width, width), qPrintable(QString::number(a.width)));
    }

    void theDragGoesAcrossOnceItHasLeftThePress(){
        for(const int way : { 1, -1 }){
            MiniMap map(nullptr);
            const qreal play = map.ScaleByDevice(8);
            map.m_AcrossX = 100;
            QCOMPARE(map.AcrossStep(100 + way * (play - 1), 50), 0.0);
            QVERIFY(!map.m_Across);
            QCOMPARE(map.AcrossStep(100 + way * play, 0), 0.0);
            QVERIFY(!map.m_Across);
            QCOMPARE(map.AcrossStep(100 + way * play, 50), 0.0);
            QVERIFY(map.m_Across);
            QCOMPARE(map.AcrossStep(100 + way * (play + 5), 50), way * 5.0);
            QCOMPARE(map.AcrossStep(100 + way * (play + 3), 50), way * -2.0);
            QCOMPARE(map.AcrossStep(100 + way * (play + 30), 0), 0.0);
            QCOMPARE(map.AcrossStep(100 + way * (play + 31), 50), way * 1.0);
            map.ResizeNotify(QSize(500, 500));
            QVERIFY(!map.m_Across);
            map.m_Across = true;
            map.EndDrag();
            QVERIFY(!map.m_Across);
        }
    }

    void theCollectionWaitsForTheDragToEnd(){
        MiniMap map(nullptr);
        map.m_RecollectTimer.setInterval(1);
        QSignalSpy fired(&map.m_RecollectTimer, &QTimer::timeout);
        map.m_Dragging = true;
        map.Scrolled();
        QTRY_VERIFY(fired.size() >= 3);
        QVERIFY(map.m_RecollectTimer.isActive());
        map.EndDrag();
        QVERIFY(map.m_RecollectTimer.isActive());
        QTRY_VERIFY(!map.m_RecollectTimer.isActive());

        map.m_RecollectTimer.setInterval(10000);
        map.m_Dragging = true;
        map.m_PageSize = QSizeF(1000, 5000);
        map.LoadFinished(true);
        QVERIFY(map.m_RecollectTimer.isActive());
        map.m_PageSize = QSizeF();
        map.LoadFinished(true);
        QVERIFY(!map.m_RecollectTimer.isActive());
        map.EndDrag();
        map.m_PageSize = QSizeF(1000, 5000);
        map.m_RecollectTimer.start();
        map.LoadFinished(true);
        QVERIFY(!map.m_RecollectTimer.isActive());
    }

    void theDocumentIsMovedAcrossFromWhereItStands(){
        const QString fixture = QStringLiteral(
            "(function(){ var said = [];\n"
            "var window = { pageXOffset: 500, scrollTo: function(w){ said.push(w); } };\n"
            "var document = { documentElement: { scrollWidth: 2000, scrollHeight: 3000, clientHeight: 1000 },"
            " body: { scrollWidth: 1000, scrollHeight: 0, clientHeight: 0 } };\n"
            "%1;\n%2;\n"
            "document.documentElement.scrollHeight = 1000;\n"
            "document.body.scrollHeight = 900; document.body.clientHeight = 500;\n"
            "document.body.scrollWidth = 4000;\n"
            "%2;\n"
            "return said; })()")
            .arg(MiniMap::SetDocumentJsCode(0.25, 0),
                 MiniMap::SetDocumentJsCode(0.25, -0.02));
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantList said = result.toVariant().toList();
        QCOMPARE(said.size(), 3);
        const QVariantMap down = said[0].toMap();
        QCOMPARE(down.value(QStringLiteral("top")).toDouble(), 500.0);
        QVERIFY(!down.contains(QStringLiteral("left")));
        QCOMPARE(down.value(QStringLiteral("behavior")).toString(), QStringLiteral("instant"));
        const QVariantMap across = said[1].toMap();
        QCOMPARE(across.value(QStringLiteral("top")).toDouble(), 500.0);
        QCOMPARE(across.value(QStringLiteral("left")).toDouble(), 460.0);
        QCOMPARE(said[2].toMap().value(QStringLiteral("top")).toDouble(), 100.0);
        QCOMPARE(said[2].toMap().value(QStringLiteral("left")).toDouble(), 420.0);
    }

    void theInnerScrollerIsMovedAcrossFromWhereItStands(){
        const QString tail = QStringLiteral(
            "(function(){ var said = [];\n"
            "  scroller.scrollLeft = 70;\n"
            "  (function(){\n"
            "    var Element = { prototype: { scrollTo: function(o){ said.push(o);}}};\n"
            "    %1; %2;\n"
            "  })();\n"
            "  %1; var kept = scroller.scrollLeft;\n"
            "  %2; var moved = scroller.scrollLeft;\n"
            "  return { said: said, kept: kept, moved: moved }; })()")
            .arg(MiniMap::SetScrollerJsCode(1, 0.5, 0),
                 MiniMap::SetScrollerJsCode(1, 0.5, 30));
        QJSEngine engine;
        const QJSValue result =
            engine.evaluate(InnerScrollerFixture(800, 700, tail));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap then = result.toVariant().toMap()
            .value(QStringLiteral("then")).toMap();
        const QVariantList said = then.value(QStringLiteral("said")).toList();
        QCOMPARE(said.size(), 2);
        QVERIFY(!said[0].toMap().contains(QStringLiteral("left")));
        QCOMPARE(said[1].toMap().value(QStringLiteral("left")).toDouble(), 100.0);
        QCOMPARE(then.value(QStringLiteral("kept")).toDouble(), 70.0);
        QCOMPARE(then.value(QStringLiteral("moved")).toDouble(), 100.0);
    }

    void theWidthChoiceOnlyPaintsAgain(){
        MiniMap map(nullptr);
        QVERIFY(map.Whole());
        QSignalSpy changed(&map, &MiniMap::WholeChanged);
        const quint64 request = map.m_Request;
        map.m_Dragging = true;
        map.SetWhole(true);
        QVERIFY(map.m_Dragging);
        QCOMPARE(changed.size(), 0);
        QMenu menu;
        map.AddWholeAction(&menu);
        QCOMPARE(menu.actions().size(), 1);
        QVERIFY(menu.actions().first()->isChecked());
        menu.actions().first()->trigger();
        QVERIFY(!map.Whole());
        QVERIFY(!map.m_Dragging);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(map.m_Request, request);
        QVERIFY(!map.m_RecollectTimer.isActive());
        menu.actions().first()->trigger();
        QVERIFY(map.Whole());
    }

    void collectionWalksFrameDocumentsInTopPageCoordinates(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    function rectangle(left, top, width, height){
        return { left: left, top: top, width: width, height: height };
    }
    function documentOf(width, height){
        var d = {};
        d.documentElement = { scrollWidth: width, scrollHeight: height };
        d.defaultView = {
            getComputedStyle: function(el){ return el.style; },
            pageXOffset: 0,
            pageYOffset: 0
        };
        d.rangeCreations = 0;
        d.createRange = function(){
            ++d.rangeCreations;
            var selected = null;
            return {
                selectNodeContents: function(node){ selected = node; },
                getClientRects: function(){ return selected.rects; }
            };
        };
        return d;
    }
    function element(doc, tag, bounds){
        return {
            nodeType: 1,
            ownerDocument: doc,
            tagName: tag,
            namespaceURI: '',
            style: { display: 'block', visibility: 'visible', position: 'static' },
            shadowRoot: null,
            firstChild: null,
            nextSibling: null,
            getBoundingClientRect: function(){ return bounds; }
        };
    }
    function text(doc, value, rects){
        return { nodeType: 3, ownerDocument: doc, data: value,
                 rects: rects, nextSibling: null };
    }
    function children(parent, list){
        parent.firstChild = list.length ? list[0] : null;
        for(var i = 0; i < list.length; ++i)
            list[i].nextSibling = i + 1 < list.length ? list[i + 1] : null;
    }

    var nested = documentOf(100, 60);
    var nestedBody = element(nested, 'BODY', rectangle(0, 0, 100, 60));
    nested.body = nestedBody;
    children(nestedBody, [element(nested, 'INPUT', rectangle(3, 4, 20, 8))]);

    var inner = documentOf(500, 400);
    var innerBody = element(inner, 'BODY', rectangle(0, 0, 500, 400));
    inner.body = innerBody;
    var words = text(inner, 'inside', [rectangle(5, 6, 50, 10)]);
    var clippedImage = element(inner, 'IMG', rectangle(280, 140, 50, 30));
    var innerFixed = element(inner, 'BUTTON', rectangle(7, 8, 30, 10));
    innerFixed.style.position = 'fixed';
    var nestedFrame = element(inner, 'IFRAME', rectangle(70, 80, 100, 60));
    nestedFrame.contentDocument = nested;
    children(innerBody, [words, clippedImage, innerFixed, nestedFrame]);

    var legacy = documentOf(50, 40);
    var legacyBody = element(legacy, 'BODY', rectangle(0, 0, 50, 40));
    legacy.body = legacyBody;
    children(legacyBody, [element(legacy, 'BUTTON', rectangle(2, 3, 20, 8))]);

    var document = documentOf(1000, 5000);
    var body = element(document, 'BODY', rectangle(0, 0, 1000, 5000));
    body.scrollWidth = 1000;
    body.scrollHeight = 5000;
    document.body = body;
    var openFrame = element(document, 'IFRAME', rectangle(100, 200, 300, 150));
    openFrame.contentDocument = inner;
    var foreignFrame = element(document, 'IFRAME', rectangle(450, 100, 80, 60));
    foreignFrame.contentDocument = null;
    var legacyFrame = element(document, 'FRAME', rectangle(5, 10, 50, 40));
    legacyFrame.contentDocument = legacy;
    var fixedImage = element(document, 'IMG', rectangle(20, 30, 40, 50));
    fixedImage.style.position = 'fixed';
    var sticky = element(document, 'DIV', rectangle(20, 80, 100, 30));
    sticky.style.position = 'sticky';
    children(sticky, [text(document, 'sticky', [rectangle(25, 85, 60, 10)]),
                     text(document, 'next', [rectangle(25, 100, 60, 10)])]);
    var ordinaryImage = element(document, 'IMG', rectangle(600, 300, 40, 20));
    var ordinaryFigure = element(document, 'FIGURE', rectangle(650, 350, 60, 30));
    children(body, [openFrame, foreignFrame, legacyFrame,
                    fixedImage, sticky, ordinaryImage, ordinaryFigure]);

    var window = document.defaultView;
    window.pageXOffset = 10;
    window.pageYOffset = 20;
    var result = %1;
    result.rangeCreations = [document.rangeCreations, inner.rangeCreations,
                             nested.rangeCreations, legacy.rangeCreations];
    return result;
})()
)JS").arg(MiniMap::CollectBlocksJsCode());

        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));

        QSizeF pageSize;
        bool overflowed = true;
        const QList<MiniMap::Block> blocks =
            MiniMap::ParseBlocks(result.toVariant(), &pageSize, &overflowed);
        QCOMPARE(pageSize, QSizeF(1000, 5000));
        QVERIFY(!overflowed);
        QCOMPARE(result.property(QStringLiteral("rangeCreations")).toVariant().toList(),
                 (QVariantList{1, 1, 0, 0}));

        auto indexOf = [&blocks](MiniMap::BlockKind kind, const QRectF &rect,
                                 bool followsViewport = false){
            int index = 0;
            foreach(const MiniMap::Block &block, blocks){
                if(block.kind == kind && block.rect == rect &&
                   block.followsViewport == followsViewport) return index;
                ++index;
            }
            return -1;
        };
        auto has = [&indexOf](MiniMap::BlockKind kind, const QRectF &rect,
                              bool followsViewport = false){
            return indexOf(kind, rect, followsViewport) >= 0;
        };
        int frames = 0;
        foreach(const MiniMap::Block &block, blocks)
            if(block.kind == MiniMap::FrameBlock) ++frames;

        QCOMPARE(frames, 4);
        QVERIFY(has(MiniMap::FrameBlock, QRectF(110, 220, 300, 150)));
        QVERIFY(has(MiniMap::FrameBlock, QRectF(460, 120, 80, 60)));
        QVERIFY(has(MiniMap::FrameBlock, QRectF(15, 30, 50, 40)));
        QVERIFY(has(MiniMap::ControlBlock, QRectF(17, 33, 20, 8)));
        QVERIFY(has(MiniMap::TextBlock, QRectF(115, 226, 50, 10)));
        QVERIFY(has(MiniMap::FrameBlock, QRectF(180, 300, 100, 60)));
        QVERIFY(has(MiniMap::EmptyFieldBlock, QRectF(183, 304, 20, 8)));
        QVERIFY(has(MiniMap::PositionedBackgroundBlock,
                    QRectF(117, 228, 30, 10)));
        QVERIFY(!has(MiniMap::ControlBlock, QRectF(117, 228, 30, 10)));
        const QRectF fixedRect(20, 30, 40, 50);
        const QRectF stickyRect(20, 80, 100, 30);
        const QRectF stickyTextRect(25, 85, 60, 10);
        const QRectF nextStickyTextRect(25, 100, 60, 10);
        QVERIFY(has(MiniMap::PositionedBackgroundBlock, fixedRect, true));
        QVERIFY(!has(MiniMap::MediaBlock, fixedRect, true));
        QVERIFY(has(MiniMap::PositionedBackgroundBlock, stickyRect, true));
        QVERIFY(has(MiniMap::TextBlock, stickyTextRect, true));
        QVERIFY(has(MiniMap::TextBlock, nextStickyTextRect, true));
        QVERIFY(indexOf(MiniMap::PositionedBackgroundBlock,
                        stickyRect, true) <
                indexOf(MiniMap::TextBlock, stickyTextRect, true));
        QVERIFY(has(MiniMap::MediaBlock, QRectF(610, 320, 40, 20)));
        QVERIFY(has(MiniMap::MediaBlock, QRectF(660, 370, 60, 30)));
        QVERIFY(has(MiniMap::MediaBlock, QRectF(390, 360, 20, 10)));
    }

    void collectionKeepsShallowContentBeforeLongSubtrees(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 100000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 100,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var selected;
        return {
            selectNodeContents: function(n){ selected = n; },
            getClientRects: function(){ return selected.rects; }
        };
    };
    function element(tag, position, top){
        return {
            nodeType: 1, ownerDocument: document, tagName: tag,
            style: { display: 'block', visibility: 'visible', position: position },
            getBoundingClientRect: function(){
                return { left: 0, top: top, width: 100, height: 20 };
            }
        };
    }
    function text(rects){
        return { nodeType: 3, ownerDocument: document, data: 'text', rects: rects };
    }
    var body = document.body = element('BODY', 'static', 0);
    var heading = element('H1', 'static', 0);
    heading.firstChild = text([{ left: 0, top: 0, width: 100, height: 20 }]);
    var sticky = element('DIV', 'sticky', 30);
    sticky.shadowRoot = { firstChild: text([{ left: 0, top: 35, width: 50, height: 10 }]) };
    var shadowChild = element('SPAN', 'static', 45);
    shadowChild.firstChild = text([{ left: 0, top: 45, width: 50, height: 10 }]);
    sticky.shadowRoot.firstChild.nextSibling = shadowChild;
    var list = element('DIV', 'static', 100);
    var paragraph = element('P', 'static', 100);
    list.firstChild = paragraph;
    var rects = [];
    for(var i = 0; i < 100001; ++i)
        rects.push({ left: 0, top: 100 + i * 3, width: 100, height: 3 });
    paragraph.firstChild = text(rects);
    var fixed = element('DIV', 'fixed', 60);
    fixed.firstChild = text([{ left: 0, top: 65, width: 50, height: 10 }]);
    body.firstChild = heading;
    heading.nextSibling = sticky;
    sticky.nextSibling = list;
    list.nextSibling = fixed;
    return %1;
})()
)JS").arg(MiniMap::CollectBlocksJsCode());
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QSizeF size;
        bool over = false;
        const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
        QCOMPARE(blocks.size(), 100000);
        QVERIFY(over);
        auto indexOf = [&blocks](MiniMap::BlockKind kind, qreal top, bool viewport){
            for(int i = 0; i < blocks.size(); ++i)
                if(blocks[i].kind == kind && blocks[i].rect.top() == top &&
                   blocks[i].followsViewport == viewport) return i;
            return -1;
        };
        QVERIFY(indexOf(MiniMap::TextBlock, 100, false) >= 0);
        const int sticky = indexOf(MiniMap::PositionedBackgroundBlock, 30, true);
        const int fixed = indexOf(MiniMap::PositionedBackgroundBlock, 60, true);
        QVERIFY(sticky >= 0);
        QVERIFY(fixed >= 0);
        QVERIFY(indexOf(MiniMap::TextBlock, 35, true) > sticky);
        QVERIFY(indexOf(MiniMap::TextBlock, 45, true) > sticky);
        QVERIFY(indexOf(MiniMap::TextBlock, 65, true) > fixed);
    }

    void collectionSkipsContentsTheEngineHides(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var selected;
        return {
            selectNodeContents: function(n){ selected = n; },
            getClientRects: function(){ return selected.rects; }
        };
    };
    function element(tag, top, shown){
        var el = {
            nodeType: 1, ownerDocument: document, tagName: tag,
            style: { display: 'block', visibility: 'visible', position: 'static',
                     contentVisibility: 'visible' },
            getBoundingClientRect: function(){
                return { left: 0, top: top, width: 100, height: 20 };
            }
        };
        if(shown !== undefined) el.checkVisibility = function(){ return shown; };
        return el;
    }
    function text(top){
        return { nodeType: 3, ownerDocument: document, data: 'text',
                 rects: [{ left: 0, top: top, width: 50, height: 10 }] };
    }
    var body = document.body = element('BODY', 0, true);
    var details = element('DETAILS', 10, true);
    var summary = element('SUMMARY', 10, true);
    summary.firstChild = text(10);
    var folded = element('DIV', 50, false);
    folded.firstChild = text(50);
    folded.firstChild.nextSibling = element('IMG', 60, false);
    summary.nextSibling = folded;
    details.firstChild = summary;
    var locked = element('DIV', 100, true);
    locked.style.position = 'sticky';
    locked.style.contentVisibility = 'hidden';
    locked.firstChild = text(105);
    var plain = element('P', 200);
    plain.firstChild = text(200);
    // display:contents has no box, so checkVisibility() says false for it;
    // what it wraps is shown all the same (D-483 追記 1).
    var wrapper = element('DIV', 0, false);
    wrapper.style.display = 'contents';
    var wrapped = element('P', 300, true);
    wrapped.firstChild = text(300);
    wrapper.firstChild = wrapped;
    body.firstChild = details;
    details.nextSibling = locked;
    locked.nextSibling = plain;
    plain.nextSibling = wrapper;
    return %1;
})()
)JS").arg(MiniMap::CollectBlocksJsCode());
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
        QVERIFY(!over);
        QList<QPair<int, qreal>> found;
        for(const MiniMap::Block &block : blocks)
            found << qMakePair(int(block.kind), block.rect.top());
        QCOMPARE(found, (QList<QPair<int, qreal>>{
                     {MiniMap::PositionedBackgroundBlock, 100},
                     {MiniMap::TextBlock, 200},
                     {MiniMap::TextBlock, 10},
                     {MiniMap::TextBlock, 300}}));
    }

    void collectionPutsBackdropsUnderCodeTablesAndQuotes(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var selected;
        return {
            selectNodeContents: function(n){ selected = n; },
            getClientRects: function(){ return selected.rects; }
        };
    };
    function element(tag, top, role){
        return {
            nodeType: 1, ownerDocument: document, tagName: tag,
            style: { display: 'block', visibility: 'visible', position: 'static',
                     contentVisibility: 'visible', backgroundImage: 'none',
                     backgroundColor: 'rgb(255, 255, 255)' },
            getAttribute: function(name){ return name === 'role' ? role || null : null; },
            getBoundingClientRect: function(){
                return { left: 0, top: top, width: 100, height: 20 };
            }
        };
    }
    function text(top){
        return { nodeType: 3, ownerDocument: document, data: 'text',
                 rects: [{ left: 0, top: top, width: 50, height: 10 }] };
    }
    var body = document.body = element('BODY', 0);
    var pre = element('PRE', 10);
    pre.firstChild = text(12);
    var table = element('TABLE', 40);
    var layout = element('TABLE', 70, 'presentation');
    var quote = element('BLOCKQUOTE', 100);
    var sticky = element('PRE', 130);
    sticky.style.position = 'sticky';
    body.firstChild = pre;
    pre.nextSibling = table;
    table.nextSibling = layout;
    layout.nextSibling = quote;
    quote.nextSibling = sticky;
    // a table made a block is as wide as its rows; one which is still a
    // table keeps its box.
    function rows(table, width){
        table.firstElementChild = { getBoundingClientRect: function(){
            return { left: 0, top: table.getBoundingClientRect().top,
                     width: width, height: 20 };
        } };
    }
    var narrow = element('TABLE', 160);
    rows(narrow, 40);
    var real = element('TABLE', 190);
    real.style.display = 'table';
    rows(real, 40);
    sticky.nextSibling = narrow;
    narrow.nextSibling = real;
    return %1;
})()
)JS").arg(MiniMap::CollectBlocksJsCode());
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
        QList<QPair<int, qreal>> found;
        for(const MiniMap::Block &block : blocks)
            found << qMakePair(int(block.kind), block.rect.top());
        QCOMPARE(found, (QList<QPair<int, qreal>>{
                     {MiniMap::CodeBlock, 10},
                     {MiniMap::TextBlock, 12},
                     {MiniMap::TableBlock, 40},
                     {MiniMap::QuoteBlock, 100},
                     {MiniMap::PositionedBackgroundBlock, 130},
                     {MiniMap::TableBlock, 160},
                     {MiniMap::TableBlock, 190}}));
        for(const MiniMap::Block &block : blocks)
            if(block.kind == MiniMap::TableBlock)
                QCOMPARE(block.rect.width(), block.rect.top() == 160 ? 40.0 : 100.0);
    }

    void collectionOutlinesTheLayoutStructure(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        return { selectNodeContents: function(){},
                 getClientRects: function(){ return []; } };
    };
    function element(display, left, top, width, height, count){
        return {
            nodeType: 1, ownerDocument: document, tagName: 'DIV',
            childElementCount: count || 0,
            style: { display: display, visibility: 'visible', position: 'static',
                     contentVisibility: 'visible', backgroundImage: 'none',
                     backgroundColor: 'rgb(255, 255, 255)' },
            getAttribute: function(){ return null; },
            getBoundingClientRect: function(){
                return { left: left, top: top, width: width, height: height };
            }
        };
    }
    function chain(parent, children){
        parent.firstChild = children[0];
        for(var i = 0; i + 1 < children.length; i++)
            children[i].nextSibling = children[i + 1];
    }
    var body = document.body = element('block', 0, 0, 1000, 1000, 4);
    var flex = element('flex', 0, 0, 300, 40, 3);
    var item = element('block', 0, 0, 100, 40);
    var away = element('block', 120, 0, 50, 40);
    away.style.position = 'absolute';
    var contents = element('contents', 0, 0, 0, 0, 1);
    var inner = element('block', 200, 0, 100, 40);
    contents.firstChild = inner;
    chain(flex, [item, away, contents]);
    var grid = element('grid', 0, 100, 300, 60, 2);
    grid.style.gridTemplateColumns = '[a] 100px 190px';
    grid.style.columnGap = '10px';
    grid.style.gridTemplateRows = '30px 30px';
    grid.style.rowGap = 'normal';
    var same = element('inline-grid', 1, 101, 298, 58, 2);
    same.style.gridTemplateColumns = '100px 180px';
    same.style.columnGap = '10px';
    same.style.gridTemplateRows = '30px 28px';
    same.style.direction = 'rtl';
    grid.firstChild = same;
    var small = element('flex', 0, 200, 20, 10, 2);
    var single = element('inline-flex', 0, 220, 300, 40, 1);
    var up = element('flex', 0, 300, 300, 100, 2);
    up.style.flexDirection = 'column-reverse';
    var left = element('flex', 0, 420, 300, 40, 2);
    left.style.flexDirection = 'row';
    left.style.direction = 'rtl';
    var scrolls = element('block', 0, 500, 300, 100);
    scrolls.style.overflowY = 'auto';
    scrolls.scrollHeight = 500; scrolls.clientHeight = 100;
    var fits = element('block', 0, 620, 300, 100);
    fits.style.overflowY = 'scroll';
    fits.scrollHeight = 100; fits.clientHeight = 100;
    chain(body, [flex, grid, small, single, up, left, scrolls, fits]);
    return %1;
})()
)JS");
        const QList<QPair<int, QRectF>> all{
            {MiniMap::FlexRightBlock, QRectF(0, 0, 300, 40)},
            {MiniMap::GridBlock, QRectF(0, 100, 300, 60)},
            {MiniMap::GridTrackBlock, QRectF(0, 100, 100, 60)},
            {MiniMap::GridTrackBlock, QRectF(110, 100, 190, 60)},
            {MiniMap::GridTrackBlock, QRectF(0, 100, 300, 30)},
            {MiniMap::GridTrackBlock, QRectF(0, 130, 300, 30)},
            {MiniMap::FlexUpBlock, QRectF(0, 300, 300, 100)},
            {MiniMap::FlexLeftBlock, QRectF(0, 420, 300, 40)},
            {MiniMap::ScrollBlock, QRectF(0, 500, 300, 100)},
            {MiniMap::FlexItemBlock, QRectF(0, 0, 100, 40)},
            {MiniMap::GridTrackBlock, QRectF(199, 101, 100, 58)},
            {MiniMap::GridTrackBlock, QRectF(9, 101, 180, 58)},
            {MiniMap::GridTrackBlock, QRectF(1, 101, 298, 30)},
            {MiniMap::GridTrackBlock, QRectF(1, 131, 298, 28)},
            {MiniMap::FlexItemBlock, QRectF(200, 0, 100, 40)}};
        for(const int parts : {int(MiniMap::LayoutAll), 0,
                               int(MiniMap::LayoutGrid),
                               MiniMap::LayoutFlex | MiniMap::LayoutScroll}){
            QJSEngine engine;
            const QJSValue result = engine.evaluate
                (fixture.arg(MiniMap::CollectBlocksJsCode(QString(), parts)));
            QVERIFY2(!result.isError(), qPrintable(result.toString()));
            QSizeF size;
            bool over = true;
            const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
            QVERIFY(!over);
            QList<QPair<int, QRectF>> found, expected;
            for(const MiniMap::Block &block : blocks)
                if(MiniMap::IsLayout(block.kind))
                    found << qMakePair(int(block.kind), block.rect);
            for(const auto &one : all)
                if(MiniMap::LayoutPartOf(one.first) & parts) expected << one;
            QCOMPARE(found, expected);
        }
    }

    void theLayoutOfFieldsFiguresAndStickyItemsIsSeen(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        return { selectNodeContents: function(){},
                 getClientRects: function(){ return []; } };
    };
    function element(tag, display, top, count){
        return {
            nodeType: 1, ownerDocument: document, tagName: tag,
            childElementCount: count || 0, value: '',
            style: { display: display, visibility: 'visible', position: 'static',
                     contentVisibility: 'visible', backgroundImage: 'none',
                     backgroundColor: 'rgb(255, 255, 255)' },
            getAttribute: function(){ return null; },
            getBoundingClientRect: function(){
                return { left: 0, top: top, width: 300, height: 50 };
            }
        };
    }
    var body = document.body = element('BODY', 'block', 0, 3);
    var flex = element('DIV', 'flex', 0, 2);
    var sticky = element('DIV', 'block', 0);
    sticky.style.position = 'sticky';
    sticky.style.backgroundColor = 'rgb(0, 0, 0)';
    flex.firstChild = sticky;
    var area = element('TEXTAREA', 'inline-block', 100);
    area.style.overflowY = 'auto';
    area.scrollHeight = 300; area.clientHeight = 50;
    var figure = element('FIGURE', 'grid', 200, 2);
    body.firstChild = flex;
    flex.nextSibling = area;
    area.nextSibling = figure;
    return %1;
})()
)JS").arg(MiniMap::CollectBlocksJsCode(QString(), MiniMap::LayoutAll));
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
        QList<QPair<int, bool>> found;
        for(const MiniMap::Block &block : blocks)
            if(MiniMap::IsLayout(block.kind) ||
               block.kind == MiniMap::PositionedBackgroundBlock)
                found << qMakePair(int(block.kind), block.followsViewport);
        QCOMPARE(found, (QList<QPair<int, bool>>{
                     {MiniMap::FlexRightBlock, false},
                     {MiniMap::ScrollBlock, false},
                     {MiniMap::GridBlock, false},
                     {MiniMap::PositionedBackgroundBlock, true},
                     {MiniMap::FlexItemBlock, true}}));
    }

    void aFrameWhoseDocumentScrollsIsAScrollArea(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    function style(){
        return { display: 'block', visibility: 'visible', position: 'static',
                 contentVisibility: 'visible', backgroundImage: 'none',
                 backgroundColor: 'rgb(255, 255, 255)',
                 overflowX: 'visible', overflowY: 'visible' };
    }
    function element(doc, tag, top, count){
        return {
            nodeType: 1, ownerDocument: doc, tagName: tag,
            childElementCount: count || 0, style: style(),
            getAttribute: function(){ return null; },
            getBoundingClientRect: function(){
                return { left: 0, top: top, width: 300, height: 100 };
            }
        };
    }
    function documentOf(scrollHeight){
        var d = {};
        d.documentElement = { style: style(), scrollWidth: 300, clientWidth: 300,
                              scrollHeight: scrollHeight, clientHeight: 100 };
        d.defaultView = { pageXOffset: 0, pageYOffset: 0,
                          getComputedStyle: function(el){ return el.style; } };
        d.createRange = function(){
            return { selectNodeContents: function(){},
                     getClientRects: function(){ return []; } };
        };
        d.body = element(d, 'BODY', 0);
        return d;
    }
    function frame(top, doc, scrolling){
        var f = element(document, 'IFRAME', top);
        f.contentDocument = doc;
        f.getAttribute = function(n){ return n === 'scrolling' ? scrolling : null; };
        return f;
    }
    var document = documentOf(1000);
    document.documentElement.clientHeight = 1000;
    var window = document.defaultView;
    var rootHides = documentOf(500);
    rootHides.documentElement.style.overflowY = 'hidden';
    var bodyHides = documentOf(500);
    bodyHides.body.style.overflowY = 'clip';
    var frames = [frame(0, documentOf(500)), frame(150, documentOf(100)),
                  frame(300, documentOf(500), 'No'), frame(450, rootHides),
                  frame(600, bodyHides), frame(750, null)];
    document.body.childElementCount = frames.length;
    document.body.firstChild = frames[0];
    for(var i = 0; i + 1 < frames.length; i++)
        frames[i].nextSibling = frames[i + 1];
    return %1;
})()
)JS");
        for(const int parts : {int(MiniMap::LayoutAll), int(MiniMap::LayoutFlex)}){
            QJSEngine engine;
            const QJSValue result = engine.evaluate
                (fixture.arg(MiniMap::CollectBlocksJsCode(QString(), parts)));
            QVERIFY2(!result.isError(), qPrintable(result.toString()));
            QSizeF size;
            bool over = true;
            const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
            QList<QRectF> found;
            int frameBlocks = 0;
            for(const MiniMap::Block &block : blocks){
                if(block.kind == MiniMap::ScrollBlock) found << block.rect;
                if(block.kind == MiniMap::FrameBlock) ++frameBlocks;
            }
            QCOMPARE(frameBlocks, 6);
            QCOMPARE(found, parts & MiniMap::LayoutScroll
                     ? QList<QRectF>{QRectF(0, 0, 300, 100)} : QList<QRectF>());
        }
    }

    void whatOverflowCutsOffIsNotDrawn(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0, innerWidth: 1000, innerHeight: 1000,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        return { selectNodeContents: function(){},
                 getClientRects: function(){ return []; } };
    };
    function element(tag, left, top, position){
        return {
            nodeType: 1, ownerDocument: document, tagName: tag,
            childElementCount: 0,
            style: { display: 'block', visibility: 'visible',
                     position: position || 'static', transform: 'none',
                     contentVisibility: 'visible', backgroundImage: 'none',
                     backgroundColor: 'rgba(0, 0, 0, 0)',
                     overflowX: 'visible', overflowY: 'visible' },
            getAttribute: function(){ return null; },
            getBoundingClientRect: function(){
                return { left: left, top: top, width: 150, height: 50 };
            }
        };
    }
    function chain(parent, list){
        parent.firstChild = list[0];
        for(var i = 1; i < list.length; i++) list[i - 1].nextSibling = list[i];
    }
    var body = document.body = element('BODY', 0, 0);
    var still = element('DIV', 0, 0);
    still.getBoundingClientRect = function(){
        return { left: 0, top: 0, width: 300, height: 50 };
    };
    still.style.overflowX = 'hidden';
    chain(still, [element('IMG', 0, -20), element('IMG', 200, 0),
                  element('IMG', 400, 0), element('IMG', 400, 0, 'absolute'),
                  element('IMG', 600, 0, 'fixed')]);
    var placed = element('DIV', 0, 100, 'relative');
    placed.getBoundingClientRect = function(){
        return { left: 0, top: 100, width: 300, height: 50 };
    };
    placed.style.overflowY = 'hidden';
    chain(placed, [element('IMG', 0, 140), element('IMG', 400, 200, 'absolute')]);
    chain(body, [still, placed]);
    return %1;
})()
)JS").arg(MiniMap::CollectBlocksJsCode());
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QSizeF size;
        bool over = true;
        QList<QRectF> found;
        for(const MiniMap::Block &block :
                MiniMap::ParseBlocks(result.toVariant(), &size, &over))
            if(block.kind == MiniMap::MediaBlock) found << block.rect;
        QCOMPARE(found, (QList<QRectF>{
                     QRectF(0, -20, 150, 50), QRectF(200, 0, 100, 50),
                     QRectF(400, 0, 150, 50), QRectF(600, 0, 150, 50),
                     QRectF(0, 140, 150, 10)}));
    }

    void theFlexArrowPointsTheWayTheBoxRuns(){
        const QRectF r(0, 0, 60, 30);
        auto tip = [&](int kind){ return MiniMap::FlexArrow(kind, r, 1.0).value(1);};
        QCOMPARE(tip(MiniMap::FlexRightBlock), QPointF(58, 15));
        QCOMPARE(tip(MiniMap::FlexLeftBlock), QPointF(2, 15));
        QCOMPARE(tip(MiniMap::FlexDownBlock), QPointF(30, 28));
        QCOMPARE(tip(MiniMap::FlexUpBlock), QPointF(30, 2));
        QCOMPARE(MiniMap::FlexArrow(MiniMap::FlexRightBlock, r, 1.0).size(), 3);
        QVERIFY(MiniMap::FlexArrow(MiniMap::GridBlock, r, 1.0).isEmpty());
        QVERIFY(MiniMap::FlexArrow(MiniMap::FlexRightBlock,
                                   QRectF(0, 0, 60, 5.9), 1.0).isEmpty());
    }

    void theLayoutStructureIsCountedApart(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var selected;
        return { selectNodeContents: function(n){ selected = n; },
                 getClientRects: function(){ return selected.rects; } };
    };
    function element(display, count){
        return {
            nodeType: 1, ownerDocument: document, tagName: 'DIV',
            childElementCount: count,
            style: { display: display, visibility: 'visible', position: 'static',
                     contentVisibility: 'visible', backgroundImage: 'none',
                     backgroundColor: 'rgb(255, 255, 255)' },
            getAttribute: function(){ return null; },
            getBoundingClientRect: function(){
                return { left: 0, top: 0, width: 300, height: 40 };
            }
        };
    }
    var body = document.body = element('block', 2);
    var flex = element('flex', 40000), last = null;
    for(var i = 0; i < 40000; i++){
        var child = element('block', 0);
        if(last) last.nextSibling = child; else flex.firstChild = child;
        last = child;
    }
    var words = { nodeType: 3, ownerDocument: document, data: 'text',
                  rects: [{ left: 0, top: 900, width: 50, height: 10 }] };
    body.firstChild = flex;
    flex.nextSibling = words;
    return %1;
})()
)JS").arg(MiniMap::CollectBlocksJsCode(QString(), MiniMap::LayoutAll));
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
        QVERIFY(!over);
        int layout = 0, text = 0;
        for(const MiniMap::Block &block : blocks){
            if(MiniMap::IsLayout(block.kind)) ++layout;
            if(block.kind == MiniMap::TextBlock) ++text;
        }
        QCOMPARE(layout, 30000);
        QCOMPARE(text, 1);
    }

    void collectionAnswersWholePixelsWithTheEdgesRounded(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0.2,
        getComputedStyle: function(el){ return el.style; }
    };
    var rects = [{ left: 0.4, top: 20.1, width: 50.3, height: 10.3 },
                 { left: 0.4, top: 30.4, width: 50.3, height: 10.3 }];
    document.createRange = function(){
        return {
            selectNodeContents: function(n){},
            getClientRects: function(){ return rects; }
        };
    };
    var body = document.body = {
        nodeType: 1, ownerDocument: document, tagName: 'BODY',
        style: { display: 'block', visibility: 'visible', position: 'static' },
        getBoundingClientRect: function(){
            return { left: 0, top: 0, width: 1000, height: 1000 };
        }
    };
    body.firstChild = { nodeType: 3, ownerDocument: document, data: 'two lines' };
    return %1;
})()
)JS");
        QJSEngine engine;
        const QJSValue result =
            engine.evaluate(fixture.arg(MiniMap::CollectBlocksJsCode()));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantList raw =
            result.toVariant().toMap().value(QStringLiteral("blocks")).toList();
        QCOMPARE(raw.size(), 12);
        for(int i = 0; i < raw.size(); i++){
            if(i % 6 == 1) continue;
            QCOMPARE(raw.at(i).toDouble(), qRound(raw.at(i).toDouble()) * 1.0);
        }
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
        QCOMPARE(blocks.size(), 2);
        QCOMPARE(blocks.at(0).rect, QRectF(0, 20, 51, 11));
        QCOMPARE(blocks.at(1).rect, QRectF(0, 31, 51, 10));
        QCOMPARE(blocks.at(0).rect.bottom(), blocks.at(1).rect.top());
    }

    void theTimingsAreAnsweredAndWritten(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        return { selectNodeContents: function(n){},
                 getClientRects: function(){ return [{ left: 0, top: 0, width: 50, height: 10 }]; } };
    };
    var body = document.body = {
        nodeType: 1, ownerDocument: document, tagName: 'BODY',
        style: { display: 'block', visibility: 'visible', position: 'static' }
    };
    body.firstChild = { nodeType: 3, ownerDocument: document, data: 'a line' };
    return %1;
})()
)JS");
        QJSEngine engine;
        const QJSValue result =
            engine.evaluate(fixture.arg(MiniMap::CollectBlocksJsCode(QString(), 0, true)));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap answer = result.toVariant().toMap();
        QVERIFY(answer.value(QStringLiteral("t")).toReal() >= 0);
        QCOMPARE(answer.value(QStringLiteral("n")).toInt(), 2);
        const QJSValue untimed =
            engine.evaluate(fixture.arg(MiniMap::CollectBlocksJsCode()));
        QVERIFY2(!untimed.isError(), qPrintable(untimed.toString()));
        const QVariantMap plain = untimed.toVariant().toMap();
        QVERIFY(!plain.contains(QStringLiteral("t")));
        QVERIFY(!plain.contains(QStringLiteral("n")));
        QCOMPARE(plain.value(QStringLiteral("blocks")), answer.value(QStringLiteral("blocks")));

        using Row = MiniMap::TimingRow;
        auto row = [](const char *name, const char *value){
            return Row{ QString::fromLatin1(name), QString::fromLatin1(value) };
        };
        MiniMap::Timings timings;
        QCOMPARE(MiniMap::TimingRows(timings),
                 (QList<Row>{row("Collect", "- ms"), row("Trip", "- ms"),
                             row("Parse", "- ms"), row("Paint", "- ms"),
                             row("Blocks", "-"), row("Nodes", "-")}));
        timings.collect = 101.24; timings.trip = 0; timings.parse = 3.04;
        timings.paint = 0.46; timings.blocks = 21906; timings.visited = 0;
        const QList<Row> rows = MiniMap::TimingRows(timings);
        QCOMPARE(rows,
                 (QList<Row>{row("Collect", "101.2 ms"), row("Trip", "0.0 ms"),
                             row("Parse", "3.0 ms"), row("Paint", "0.5 ms"),
                             row("Blocks", "21906"), row("Nodes", "0")}));

        QFont font;
        font.setPixelSize(10);
        const QFontMetrics metrics(font);
        QVERIFY(MiniMap::TimingRowsSideBySide(rows, metrics, 10000));
        QVERIFY(!MiniMap::TimingRowsSideBySide(rows, metrics, 1));
    }

    void collectionMarksEachOccurrenceOfTheTerm(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var node, start = 0, end = 0;
        return {
            selectNodeContents: function(n){ node = n; start = 0; end = n.data.length; },
            setStart: function(n, at){ node = n; start = at; },
            setEnd: function(n, at){ end = at; },
            getClientRects: function(){
                return [{ left: start * 10, top: node.top,
                          width: (end - start) * 10, height: 10 }];
            }
        };
    };
    function text(value, top){
        return { nodeType: 3, ownerDocument: document, data: value, top: top };
    }
    var body = document.body = {
        nodeType: 1, ownerDocument: document, tagName: 'BODY',
        style: { display: 'block', visibility: 'visible', position: 'static' },
        getBoundingClientRect: function(){
            return { left: 0, top: 0, width: 1000, height: 1000 };
        }
    };
    var first = text('ab Nov 11月 x 11月', 100);
    var second = text('nothing here', 200);
    var third = text('11月10日', 300);
    // a button: one control, and the words on it found all the same (D-698).
    var label = text('11月', 400);
    var button = {
        nodeType: 1, ownerDocument: document, tagName: 'BUTTON', firstChild: label,
        style: { display: 'block', visibility: 'visible', position: 'static' },
        getBoundingClientRect: function(){
            return { left: 0, top: 400, width: 100, height: 20 };
        }
    };
    document.createTreeWalker = function(root, show){
        var at = null;
        return { nextNode: function(){
            at = at ? at.nextSibling : root.firstChild;
            return at;
        }};
    };
    body.firstChild = first;
    first.nextSibling = second;
    second.nextSibling = third;
    third.nextSibling = button;
    return %1;
})()
)JS");
        for(const QString &term : {QStringLiteral("11月"), QString()}){
            QJSEngine engine;
            const QJSValue result =
                engine.evaluate(fixture.arg(MiniMap::CollectBlocksJsCode(term)));
            QVERIFY2(!result.isError(), qPrintable(result.toString()));
            QSizeF size;
            bool over = true;
            const auto blocks = MiniMap::ParseBlocks(result.toVariant(), &size, &over);
            QList<QRectF> matches;
            int texts = 0, controls = 0;
            for(const MiniMap::Block &block : blocks){
                if(block.kind == MiniMap::MatchBlock) matches << block.rect;
                if(block.kind == MiniMap::TextBlock) ++texts;
                if(block.kind == MiniMap::ControlBlock) ++controls;
            }
            QCOMPARE(texts, 3);
            QCOMPARE(controls, 1);
            if(term.isEmpty()){
                QVERIFY(matches.isEmpty());
                continue;
            }
            QCOMPARE(matches, (QList<QRectF>{
                         QRectF(70, 100, 30, 10), QRectF(130, 100, 30, 10),
                         QRectF(0, 300, 30, 10), QRectF(0, 400, 30, 10)}));
        }
        QJSEngine engine;
        const QJSValue upper = engine.evaluate
            (fixture.arg(MiniMap::CollectBlocksJsCode(QStringLiteral("NOV"))));
        QSizeF size;
        bool over = true;
        int found = 0;
        for(const MiniMap::Block &block : MiniMap::ParseBlocks(upper.toVariant(), &size, &over))
            if(block.kind == MiniMap::MatchBlock){ ++found; QCOMPARE(block.rect, QRectF(30, 100, 30, 10));}
        QCOMPARE(found, 1);
        const QJSValue quoted = engine.evaluate
            (fixture.arg(MiniMap::CollectBlocksJsCode(QStringLiteral("\"');x"))));
        QVERIFY2(!quoted.isError(), qPrintable(quoted.toString()));
    }

    void collectionBoundsDiscoveryWithoutCollectingRectangles_data(){
        QTest::addColumn<int>("nodeType");
        QTest::addColumn<bool>("shadow");
        QTest::addColumn<bool>("deep");
        for(int kind : {1, 3, 8}){
            QTest::newRow(qPrintable(QStringLiteral("light-%1").arg(kind))) << kind << false << false;
            QTest::newRow(qPrintable(QStringLiteral("shadow-%1").arg(kind))) << kind << true << false;
        }
        QTest::newRow("deep-elements") << 1 << false << true;
    }

    void collectionBoundsDiscoveryWithoutCollectingRectangles(){
        QFETCH(int, nodeType);
        QFETCH(bool, shadow);
        QFETCH(bool, deep);
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var examined = 0, advanced = 0;
    var document = { documentElement: { scrollWidth: 100, scrollHeight: 100 } };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0,
        getComputedStyle: function(el){ return el.style; }
    };
    var node = {
        data: ' ', tagName: 'DIV', ownerDocument: document,
        style: { display: 'block', visibility: 'visible', position: 'static' }
    };
    Object.defineProperty(node, 'nodeType', { get: function(){
        if(++examined > 200000) throw new Error('unbounded node inspection');
        return %1;
    }});
    Object.defineProperty(node, %3 ? 'firstChild' : 'nextSibling', { get: function(){
        if(++advanced > 100000) throw new Error('unbounded sibling enumeration');
        return node;
    }});
    var body = document.body = {
        nodeType: 1, tagName: 'BODY', ownerDocument: document,
        style: { display: 'block', visibility: 'visible', position: 'static' }
    };
    if(%2) body.shadowRoot = { firstChild: node };
    else body.firstChild = node;
    var result = %4;
    return { result: result, advanced: advanced };
})()
)JS").arg(nodeType).arg(shadow ? QStringLiteral("true") : QStringLiteral("false"))
      .arg(deep ? QStringLiteral("true") : QStringLiteral("false"))
      .arg(MiniMap::CollectBlocksJsCode());
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QCOMPARE(result.property(QStringLiteral("advanced")).toInt(), 99999);
        const QJSValue answer = result.property(QStringLiteral("result"));
        QVERIFY(answer.property(QStringLiteral("over")).toBool());
        QCOMPARE(answer.property(QStringLiteral("blocks")).property(QStringLiteral("length")).toInt(), 0);
    }

    void collectionKeepsHundredThousandBlocksAndVisits(){
        const QString code = MiniMap::CollectBlocksJsCode();
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var rects = [];
    for(var i = 0; i < 100001; ++i)
        rects.push({ left: 0, top: i * 3, width: 10, height: 3 });

    var document = {};
    document.documentElement = { scrollWidth: 100, scrollHeight: 60003 };
    document.defaultView = {
        getComputedStyle: function(el){ return el.style; },
        pageXOffset: 0,
        pageYOffset: 0
    };
    document.createRange = function(){
        return {
            selectNodeContents: function(node){},
            getClientRects: function(){ return rects; }
        };
    };
    var body = {
        nodeType: 1,
        ownerDocument: document,
        tagName: 'BODY',
        namespaceURI: '',
        style: { display: 'block', visibility: 'visible', position: 'static' },
        shadowRoot: null,
        firstChild: null,
        nextSibling: null
    };
    body.scrollWidth = 100;
    body.scrollHeight = 60003;
    document.body = body;
    body.firstChild = {
        nodeType: 3,
        ownerDocument: document,
        data: 'many lines',
        nextSibling: null
    };
    var window = document.defaultView;
    return %1;
})()
)JS").arg(code);

        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap answer = result.toVariant().toMap();
        QCOMPARE(answer.value(QStringLiteral("blocks")).toList().size(), 600000);
        QVERIFY(answer.value(QStringLiteral("over")).toBool());
        QSizeF pageSize;
        bool overflowed = false;
        QCOMPARE(MiniMap::ParseBlocks(answer, &pageSize, &overflowed).size(), 100000);
        QVERIFY(overflowed);
    }

    void theViewportWindowIsNeverThinnerThanItIsDrawn(){
        const qreal scale = 0.02;
        const qreal minimum = 3.0;
        QCOMPARE(MiniMap::IndicatorHeight(800.0, scale, minimum), 16.0);
        QCOMPARE(MiniMap::IndicatorHeight(100.0, scale, minimum), 3.0);
        QCOMPARE(MiniMap::IndicatorHeight(0.0, scale, minimum), 3.0);

        const qreal drawing = 40000.0 * scale;
        const qreal strip = 600.0;
        const qreal height = MiniMap::IndicatorHeight(100.0, scale, minimum);
        QCOMPARE(MiniMap::IndicatorTravel(drawing, strip, height),
                 strip - height);

        QVERIFY(MiniMap::IndicatorTravel(drawing, strip, 100.0 * scale) >
                MiniMap::IndicatorTravel(drawing, strip, height));
    }

    void aStripWithNoViewIsNeverActive(){
        MiniMap map(nullptr);
        QVERIFY(!map.IsActive());

        map.SetView(nullptr);
        QVERIFY(!map.IsActive());
        QVERIFY(map.isHidden());

        map.SetShelved(true);
        QVERIFY(!map.IsActive());
        QVERIFY(map.isHidden());

        map.SetShelved(false);
        QVERIFY(!map.IsActive());
        QVERIFY(map.isHidden());
    }

    void otherWordsTakeTheOldMarksAndTheAnswerInFlight(){
        MiniMap map(nullptr);
        map.m_Blocks = {
            { QRectF(0, 0, 50, 10), MiniMap::TextBlock, false },
            { QRectF(0, 0, 20, 10), MiniMap::MatchBlock, false }};
        map.SetSeekTerm(QStringLiteral("a"));
        QCOMPARE(map.m_Blocks.size(), 1);
        QCOMPARE(map.m_Blocks.first().kind, int(MiniMap::TextBlock));
        const quint64 request = map.m_Request;
        map.SetSeekTerm(QStringLiteral("a"));
        QCOMPARE(map.m_Request, request);
        map.SetSeekTerm(QString());
        QVERIFY(map.m_Request != request);
        QVERIFY(!map.m_RecollectTimer.isActive());
    }

    void theLayoutChoiceTakesThePartAndKeepsTheAnswerInFlight(){
        MiniMap map(nullptr);
        QSignalSpy changed(&map, &MiniMap::LayoutChanged);
        const quint64 request = map.m_Request;
        map.SetLayout(MiniMap::LayoutAll | 8);
        QCOMPARE(map.Layout(), int(MiniMap::LayoutAll));
        QCOMPARE(changed.size(), 1);
        map.m_Blocks = {
            { QRectF(0, 0, 50, 10), MiniMap::TextBlock, false },
            { QRectF(0, 0, 300, 40), MiniMap::FlexDownBlock, false },
            { QRectF(0, 0, 100, 40), MiniMap::FlexItemBlock, false },
            { QRectF(0, 0, 300, 40), MiniMap::GridBlock, false },
            { QRectF(0, 0, 100, 40), MiniMap::GridTrackBlock, true },
            { QRectF(0, 0, 100, 40), MiniMap::ScrollBlock, false }};
        map.SetLayout(MiniMap::LayoutAll);
        QCOMPARE(changed.size(), 1);
        map.SetLayout(MiniMap::LayoutGrid | MiniMap::LayoutScroll);
        QCOMPARE(map.m_Request, request);
        QCOMPARE(changed.size(), 2);
        QList<int> kinds;
        for(const MiniMap::Block &block : map.m_Blocks) kinds << block.kind;
        QCOMPARE(kinds, (QList<int>{MiniMap::TextBlock, MiniMap::GridBlock,
                                    MiniMap::GridTrackBlock, MiniMap::ScrollBlock}));
        map.SetLayout(0);
        QCOMPARE(map.m_Request, request);
        QCOMPARE(map.m_Blocks.size(), 1);
        QCOMPARE(map.m_Blocks.first().kind, int(MiniMap::TextBlock));
        QVERIFY(!map.m_RecollectTimer.isActive());
    }

    void theMenuOffersEachPartAndAll(){
        MiniMap map(nullptr);
        QMenu menu;
        map.SetLayout(MiniMap::LayoutGrid);
        map.AddLayoutActions(&menu);
        const QList<QAction*> actions = menu.actions();
        QCOMPARE(actions.size(), 4);
        QList<bool> checked;
        for(QAction *action : actions) checked << action->isChecked();
        QCOMPARE(checked, (QList<bool>{false, true, false, false}));
        actions[0]->trigger();
        QCOMPARE(map.Layout(), MiniMap::LayoutFlex | MiniMap::LayoutGrid);
        actions[1]->trigger();
        QCOMPARE(map.Layout(), int(MiniMap::LayoutFlex));
        actions[3]->trigger();
        QCOMPARE(map.Layout(), int(MiniMap::LayoutAll));
        actions[3]->trigger();
        QCOMPARE(map.Layout(), 0);
        actions[2]->trigger();
        QCOMPARE(map.Layout(), int(MiniMap::LayoutScroll));
    }

    void theLayoutDrawnDependsOnItsSizeAndTheStrip_data(){
        QTest::addColumn<int>("kind");
        QTest::addColumn<QSizeF>("size");
        QTest::addColumn<int>("strip");
        QTest::addColumn<qreal>("unit");
        QTest::addColumn<bool>("drawn");
        const int narrow = MINIMAP_WIDTH, wide = MINIMAP_LAYOUT_DETAIL_WIDTH;
        QTest::newRow("flex box")         << int(MiniMap::FlexUpBlock) << QSizeF(12, 6) << narrow << 1.0 << true;
        QTest::newRow("scroll area")      << int(MiniMap::ScrollBlock) << QSizeF(12, 6) << narrow << 1.0 << true;
        QTest::newRow("grid")             << int(MiniMap::GridBlock) << QSizeF(12, 6) << narrow << 1.0 << true;
        QTest::newRow("narrow box")       << int(MiniMap::FlexRightBlock) << QSizeF(11.9, 6) << wide << 1.0 << false;
        QTest::newRow("flat box")         << int(MiniMap::GridBlock) << QSizeF(40, 5.9) << wide << 1.0 << false;
        QTest::newRow("box, scaled")      << int(MiniMap::FlexLeftBlock) << QSizeF(12, 6) << wide << 1.5 << false;
        QTest::newRow("item, narrow")     << int(MiniMap::FlexItemBlock) << QSizeF(40, 40) << wide - 1 << 1.0 << false;
        QTest::newRow("track, narrow")    << int(MiniMap::GridTrackBlock) << QSizeF(40, 40) << wide - 1 << 1.0 << false;
        QTest::newRow("item, wide")       << int(MiniMap::FlexItemBlock) << QSizeF(4, 4) << wide << 1.0 << true;
        QTest::newRow("track, wide")      << int(MiniMap::GridTrackBlock) << QSizeF(4, 4) << wide << 1.0 << true;
        QTest::newRow("thin track")       << int(MiniMap::GridTrackBlock) << QSizeF(100, 3.9) << wide << 1.0 << false;
        QTest::newRow("slim item")        << int(MiniMap::FlexItemBlock) << QSizeF(3.9, 100) << wide << 1.0 << false;
        QTest::newRow("not layout")       << int(MiniMap::TextBlock) << QSizeF(100, 100) << wide << 1.0 << false;
    }
    void theLayoutDrawnDependsOnItsSizeAndTheStrip(){
        QFETCH(int, kind);
        QFETCH(QSizeF, size);
        QFETCH(int, strip);
        QFETCH(qreal, unit);
        QFETCH(bool, drawn);
        QCOMPARE(MiniMap::DrawsLayoutBlock(kind, size, strip, unit), drawn);
    }

    void aBrokenEnvelopeLeavesTheStripBlank(){
        QSizeF pageSize(1, 1);
        bool overflowed = true;

        QVERIFY(MiniMap::ParseBlocks(QVariant(), &pageSize, &overflowed)
                .isEmpty());
        QVERIFY(pageSize.isEmpty());
        QVERIFY(!overflowed);

        QVariantMap noSize;
        noSize[QStringLiteral("blocks")] = QVariantList();
        QVERIFY(MiniMap::ParseBlocks(noSize, &pageSize, &overflowed)
                .isEmpty());
        QVERIFY(pageSize.isEmpty());
    }

    static QString InnerScrollerFixture(int docHeight, int innerHeight,
                                        const QString &tail,
                                        const QString &setup = QString()){
        return QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: %1 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0, innerWidth: 1000, innerHeight: 800,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var selected;
        return {
            selectNodeContents: function(n){ selected = n; },
            getClientRects: function(){ return selected.rects; }
        };
    };
    function element(tag, left, top, width, height){
        return {
            nodeType: 1, ownerDocument: document, tagName: tag,
            isConnected: true, parentElement: null,
            clientLeft: 0, clientTop: 0,
            style: { display: 'block', visibility: 'visible',
                     position: 'static', overflowY: 'visible',
                     contentVisibility: 'visible' },
            getBoundingClientRect: function(){
                return { left: left, top: top, width: width, height: height };
            }
        };
    }
    function text(left, top){
        return { nodeType: 3, ownerDocument: document, data: 'text',
                 rects: [{ left: left, top: top, width: 50, height: 10 }] };
    }
    var body = document.body = element('BODY', 0, 0, 1000, 800);
    body.scrollWidth = 1000; body.scrollHeight = 800;
    var header = element('HEADER', 0, 0, 1000, 40);
    header.style.position = 'fixed';
    header.firstChild = text(0, 10);
    var scroller = element('DIV', 100, 50, 600, %2);
    scroller.parentElement = body;
    scroller.style.overflowY = 'auto';
    scroller.clientWidth = 600; scroller.clientHeight = %2;
    scroller.scrollWidth = 600; scroller.scrollHeight = 3000;
    scroller.scrollLeft = 0; scroller.scrollTop = 300;
    // wider than the element: cut to its visible box.
    var sticky = element('DIV', 100, 50, 800, 20);
    sticky.parentElement = scroller;
    sticky.style.position = 'sticky';
    var line = element('P', 100, 60, 600, 10);
    line.parentElement = scroller;
    line.firstChild = text(110, 60);
    scroller.firstChild = sticky;
    sticky.nextSibling = line;
    body.firstChild = header;
    header.nextSibling = scroller;
    %5
    var middle = line;
    document.elementFromPoint = function(){ return middle; };
    var collected = %3;
    var then = %4;
    return { collected: collected, then: then };
})()
)JS").arg(docHeight).arg(innerHeight)
     .arg(MiniMap::CollectBlocksJsCode(), tail, setup);
    }

    void aStillDocumentIsDrawnFromItsInnerScroller(){
        QJSEngine engine;
        const QJSValue result = engine.evaluate(
            InnerScrollerFixture(800, 700, MiniMap::PollScrollerJsCode()));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap map = result.toVariant().toMap();
        const QVariant collected = map.value(QStringLiteral("collected"));

        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(collected, &size, &over);
        QCOMPARE(size, QSizeF(1000, 3100));
        const MiniMap::Scroller scroller = MiniMap::ParseScroller(collected);
        QVERIFY(scroller.fixed);
        QCOMPARE(scroller.id, qint64(1));
        QCOMPARE(scroller.viewport, QRectF(0, 300, 1000, 800));

        QList<QPair<int, QRectF>> found;
        QList<bool> follows;
        for(const MiniMap::Block &block : blocks){
            found << qMakePair(int(block.kind), block.rect);
            follows << block.followsViewport;
        }
        QCOMPARE(found, (QList<QPair<int, QRectF>>{
                     {MiniMap::PositionedBackgroundBlock, QRectF(100, 50, 600, 20)},
                     {MiniMap::TextBlock, QRectF(110, 360, 50, 10)},
                     {MiniMap::PositionedBackgroundBlock, QRectF(0, 0, 1000, 40)},
                     {MiniMap::TextBlock, QRectF(0, 10, 50, 10)}}));
        QCOMPARE(follows, (QList<bool>{true, false, true, true}));

        const MiniMap::Poll poll =
            MiniMap::ParsePoll(map.value(QStringLiteral("then")));
        QVERIFY(poll.valid);
        QVERIFY(poll.fixed);
        QCOMPARE(poll.pick, qint64(1));
        QCOMPARE(poll.id, qint64(1));
        QCOMPARE(poll.viewport, QRectF(0, 300, 1000, 800));
        QCOMPARE(poll.contents, QSizeF(1000, 3100));
    }

    void theWindowAroundTheInnerElementIsDrawnOnTheViewport(){
        const QString setup = QStringLiteral(
            "body.style.position = 'fixed';\n"
            "    var side = element('NAV', 0, 50, 100, 750);\n"
            "    side.firstChild = text(10, 60);\n"
            "    var tail = element('P', 0, 790, 100, 400);\n"
            "    tail.firstChild = { nodeType: 3, ownerDocument: document, data: 'text',\n"
            "        rects: [{ left: 10, top: 790, width: 50, height: 400 }] };\n"
            "    side.firstChild.nextSibling = tail;\n"
            "    scroller.nextSibling = side;\n"
            "    var layer = element('DIV', 0, 0, 1000, 800);\n"
            "    layer.style.position = 'fixed';\n"
            "    layer.style.backgroundColor = 'rgba(0, 0, 0, 0)';\n"
            "    layer.style.backgroundImage = 'none';\n"
            "    side.nextSibling = layer;\n"
            "    var logo = element('IMG', 900, 10, 40, 20);\n"
            "    logo.style.position = 'fixed';\n"
            "    logo.style.backgroundColor = 'rgba(0, 0, 0, 0)';\n"
            "    logo.style.backgroundImage = 'none';\n"
            "    layer.nextSibling = logo;");
        QJSEngine engine;
        const QJSValue result = engine.evaluate(
            InnerScrollerFixture(800, 700, QStringLiteral("null"), setup));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariant collected =
            result.toVariant().toMap().value(QStringLiteral("collected"));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(collected, &size, &over);
        auto has = [&](int kind, const QRectF &rect, bool follows){
            return std::any_of(blocks.cbegin(), blocks.cend(),
                               [&](const MiniMap::Block &block){
                                   return block.kind == kind &&
                                       block.rect == rect &&
                                       block.followsViewport == follows;});
        };
        QVERIFY(has(MiniMap::TextBlock, QRectF(10, 60, 50, 10), true));
        QVERIFY(has(MiniMap::TextBlock, QRectF(10, 790, 50, 10), true));
        QVERIFY(has(MiniMap::TextBlock, QRectF(110, 360, 50, 10), false));
        QVERIFY(has(MiniMap::MediaBlock, QRectF(900, 10, 40, 20), true));
        QVERIFY(!has(MiniMap::PositionedBackgroundBlock,
                     QRectF(0, 0, 1000, 800), true));
        QCOMPARE(std::count_if(blocks.cbegin(), blocks.cend(),
                               [](const MiniMap::Block &block){
                                   return block.rect.left() == 110;}),
                 qsizetype(1));
    }

    void theErrorsInsideAShadowedInnerElementAreMarked(){
        const QString setup = QStringLiteral(
            "var bad = element('INPUT', 100, 100, 100, 20);\n"
            "    bad.type = 'text'; bad.value = 'x';\n"
            "    bad.getAttribute = function(n){\n"
            "        return n === 'aria-invalid' ? 'true' :\n"
            "               n === 'aria-describedby' ? 'why' : null; };\n"
            "    var shadow = {\n"
            "        querySelectorAll: function(s){ return s === '[aria-invalid]' ? [bad] : []; },\n"
            "        getElementById: function(id){ return id === 'why' ? line : null; } };\n"
            "    scroller.getRootNode = function(){ return shadow; };");
        QJSEngine engine;
        const QJSValue result = engine.evaluate(
            InnerScrollerFixture(800, 700, QStringLiteral("null"), setup));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariant collected =
            result.toVariant().toMap().value(QStringLiteral("collected"));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(collected, &size, &over);
        QVERIFY(std::any_of(blocks.cbegin(), blocks.cend(),
                            [](const MiniMap::Block &block){
                                return block.kind == MiniMap::ErrorTextBlock &&
                                    block.rect == QRectF(110, 360, 50, 10);}));
    }

    void anElementScrolledFromItsBottomIsMeasuredFromItsTop(){
        const QString setup = QStringLiteral(
            "scroller.style.display = 'flex';\n"
            "    scroller.style.flexDirection = 'column-reverse';\n"
            "    scroller.scrollTop = -300;");
        const QString tail = QStringLiteral(
            "(function(){ var polled = %1;\n"
            "  scroller.scrollTo = function(){ throw new TypeError('a field'); };\n"
            "  (function(){\n"
            "    var Element = { prototype: { scrollTo: function(o){\n"
            "        this.scrollTop = o.top; this.behavior = o.behavior;}}};\n"
            "    %2;\n"
            "  })();\n"
            "  var top = scroller.scrollTop, behavior = scroller.behavior;\n"
            "  scroller.scrollTop = -300;\n"
            "  %2;\n"
            "  var assigned = scroller.scrollTop;\n"
            "  scroller.scrollTop = 0;\n"
            "  return { polled: polled, top: top, behavior: behavior, assigned: assigned,\n"
            "           bottom: %1 }; })()")
            .arg(MiniMap::PollScrollerJsCode(),
                 MiniMap::SetScrollerJsCode(1, 0.5, 0));
        QJSEngine engine;
        const QJSValue result =
            engine.evaluate(InnerScrollerFixture(800, 700, tail, setup));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap map = result.toVariant().toMap();
        const QVariant collected = map.value(QStringLiteral("collected"));

        const MiniMap::Scroller scroller = MiniMap::ParseScroller(collected);
        QCOMPARE(scroller.viewport, QRectF(0, 2000, 1000, 800));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(collected, &size, &over);
        QVERIFY(std::any_of(blocks.cbegin(), blocks.cend(),
                            [](const MiniMap::Block &block){
                                return block.kind == MiniMap::TextBlock &&
                                    block.rect.top() == 2060;}));

        const QVariantMap then = map.value(QStringLiteral("then")).toMap();
        const MiniMap::Poll poll = MiniMap::ParsePoll(then.value(QStringLiteral("polled")));
        QVERIFY(poll.valid);
        QCOMPARE(poll.viewport.top(), 2000.0);
        QCOMPARE(then.value(QStringLiteral("top")).toDouble(), -1150.0);
        QCOMPARE(then.value(QStringLiteral("behavior")).toString(), QStringLiteral("instant"));
        QCOMPARE(then.value(QStringLiteral("assigned")).toDouble(), -1150.0);
        const MiniMap::Poll bottom =
            MiniMap::ParsePoll(then.value(QStringLiteral("bottom")));
        QVERIFY(bottom.valid);
        QCOMPARE(bottom.viewport.top(), 2300.0);
    }

    void aScrollingDocumentKeepsBeingDrawnAsItself(){
        QJSEngine engine;
        const QJSValue result = engine.evaluate(
            InnerScrollerFixture(2000, 700, QStringLiteral("null")));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariant collected =
            result.toVariant().toMap().value(QStringLiteral("collected"));
        const MiniMap::Scroller scroller = MiniMap::ParseScroller(collected);
        QVERIFY(!scroller.fixed);
        QCOMPARE(scroller.id, qint64(0));
        QSizeF size;
        bool over = true;
        const auto blocks = MiniMap::ParseBlocks(collected, &size, &over);
        QCOMPARE(size, QSizeF(1000, 2000));
        QVERIFY(std::any_of(blocks.cbegin(), blocks.cend(),
                            [](const MiniMap::Block &block){
                                return block.kind ==
                                    MiniMap::PositionedBackgroundBlock &&
                                    block.rect.width() == 1000;}));
    }

    void aShortInnerElementIsNotChosen(){
        QJSEngine engine;
        const QJSValue result = engine.evaluate(
            InnerScrollerFixture(800, 300, MiniMap::PollScrollerJsCode()));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap map = result.toVariant().toMap();
        const MiniMap::Scroller scroller =
            MiniMap::ParseScroller(map.value(QStringLiteral("collected")));
        QVERIFY(scroller.fixed);
        QCOMPARE(scroller.id, qint64(0));
        const MiniMap::Poll poll =
            MiniMap::ParsePoll(map.value(QStringLiteral("then")));
        QVERIFY(poll.valid);
        QCOMPARE(poll.pick, qint64(0));
        QCOMPARE(poll.id, qint64(0));
    }

    void anotherElementInTheMiddleIsSeenByThePoll(){
        QJSEngine engine;
        const QJSValue result = engine.evaluate(InnerScrollerFixture(
            800, 700, QStringLiteral(
                "(function(){ var other = element('DIV', 0, 0, 1000, 800);\n"
                "  other.style.overflowY = 'scroll';\n"
                "  other.clientHeight = 800; other.scrollHeight = 2000;\n"
                "  other.parentElement = body;\n"
                "  middle = other; return %1; })()")
                .arg(MiniMap::PollScrollerJsCode())));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const MiniMap::Poll poll = MiniMap::ParsePoll(
            result.toVariant().toMap().value(QStringLiteral("then")));
        QVERIFY(poll.valid);
        QCOMPARE(poll.pick, qint64(-1));
        QCOMPARE(poll.id, qint64(1));
    }

    void aWideTablesWrapperInTheMiddleIsNotChosen(){
        QJSEngine engine;
        const QJSValue result = engine.evaluate(InnerScrollerFixture(
            800, 700, QStringLiteral(
                "(function(){ var wrap = element('DIV', 100, 100, 600, 600);\n"
                "  wrap.style.overflowY = 'auto';\n"
                "  wrap.clientHeight = 600; wrap.scrollHeight = 600;\n"
                "  wrap.parentElement = scroller;\n"
                "  middle = wrap; return %1; })()")
                .arg(MiniMap::PollScrollerJsCode())));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const MiniMap::Poll poll = MiniMap::ParsePoll(
            result.toVariant().toMap().value(QStringLiteral("then")));
        QVERIFY(poll.valid);
        QCOMPARE(poll.pick, qint64(1));
        QCOMPARE(poll.id, qint64(1));
    }

    void thePollFollowsTheDrawnElement(){
        MiniMap map(nullptr);
        map.m_PageSize = QSizeF(600, 3000);
        map.m_Scroller.fixed = true;
        map.m_Scroller.id = 4;
        map.m_Scroller.viewport = QRectF(0, 300, 600, 700);

        MiniMap::Poll poll;
        poll.valid = true;
        poll.fixed = true;
        poll.pick = 4;
        poll.id = 4;
        poll.viewport = QRectF(0, 900, 600, 700);
        poll.contents = QSizeF(600, 3000);
        map.TakePoll(poll);
        QCOMPARE(map.m_Scroller.viewport, poll.viewport);
        QVERIFY(map.m_RecollectTimer.isActive());

        map.m_RecollectTimer.stop();
        poll.contents = QSizeF(600, 3500);
        map.TakePoll(poll);
        QCOMPARE(map.m_PageSize, QSizeF(600, 3500));
        QVERIFY(map.m_RecollectTimer.isActive());
        map.m_RecollectTimer.stop();
        map.TakePoll(poll);
        QVERIFY(!map.m_RecollectTimer.isActive());

        map.m_PollTimer.start();
        poll.pick = -1;
        map.TakePoll(poll);
        QVERIFY(!map.m_PollTimer.isActive());
        QCOMPARE(map.m_Scroller.id, qint64(4));
    }

    void aDocumentWhichScrollsAgainStopsThePoll(){
        MiniMap map(nullptr);
        map.m_Scroller.fixed = true;
        map.m_PollTimer.start();
        MiniMap::Poll poll;
        poll.valid = true;
        poll.fixed = false;
        map.TakePoll(poll);
        QVERIFY(!map.m_PollTimer.isActive());
    }

    void clearingTheStripForgetsTheInnerElementAndItsPolls(){
        MiniMap map(nullptr);
        map.m_Scroller.fixed = true;
        map.m_Scroller.id = 2;
        map.m_PollTimer.start();
        map.m_PollIssued = 7;
        map.m_PollApplied = 3;
        map.ClearStrip();
        QVERIFY(!map.m_PollTimer.isActive());
        QCOMPARE(map.m_Scroller.id, qint64(0));
        QVERIFY(!map.m_Scroller.fixed);
        QCOMPARE(map.m_PollApplied, map.m_PollIssued);
    }

    void aStripWithoutAViewDoesNotPoll(){
        MiniMap map(nullptr);
        MiniMap::Scroller scroller;
        scroller.fixed = true;
        map.TakeScroller(scroller);
        QVERIFY(!map.m_PollTimer.isActive());
    }

    static QString FieldsFixture(const QString &setup, const QString &tail){
        return QStringLiteral(R"JS(
(function(){
    var document = {};
    document.documentElement = { scrollWidth: 1000, scrollHeight: 1000 };
    var window = document.defaultView = {
        pageXOffset: 0, pageYOffset: 0, innerWidth: 1000, innerHeight: 800,
        getComputedStyle: function(el){ return el.style; }
    };
    document.createRange = function(){
        var selected;
        return {
            selectNodeContents: function(n){ selected = n; },
            getClientRects: function(){ return selected.rects; }
        };
    };
    var ids = {}, invalidNow = [], userInvalidThrows = false;
    document.getElementById = function(id){ return ids[id] || null; };
    document.querySelectorAll = function(selector){
        if(selector === ':user-invalid'){
            if(userInvalidThrows) throw new Error('unknown pseudo-class');
            return invalidNow.filter(function(e){ return e.userInvalid; });
        }
        return invalidNow.filter(function(e){ return e.attrs['aria-invalid'] !== undefined; });
    };
    function element(tag, top, attrs){
        var el = {
            nodeType: 1, ownerDocument: document, tagName: tag, isConnected: true,
            attrs: attrs || {},
            style: { display: 'block', visibility: 'visible', position: 'static',
                     contentVisibility: 'visible', backgroundImage: 'none',
                     backgroundColor: 'rgb(255, 255, 255)' },
            getAttribute: function(name){
                return this.attrs[name] === undefined ? null : this.attrs[name];
            },
            hasAttribute: function(name){ return this.attrs[name] !== undefined; },
            matches: function(selector){
                if(userInvalidThrows) throw new Error('unknown pseudo-class');
                return selector === ':user-invalid' && !!this.userInvalid;
            },
            getBoundingClientRect: function(){
                return { left: 0, top: top, width: 100, height: 20 };
            }
        };
        if(attrs && attrs.id) ids[attrs.id] = el;
        return el;
    }
    function field(tag, type, top, props, attrs){
        var el = element(tag, top, attrs);
        el.type = type;
        el.value = '';
        for(var k in props) el[k] = props[k];
        invalidNow.push(el);
        return el;
    }
    function text(top){
        return { nodeType: 3, ownerDocument: document, data: 'text',
                 rects: [{ left: 0, top: top, width: 50, height: 10 }] };
    }
    function chain(parent, list){
        parent.firstChild = list[0];
        for(var i = 1; i < list.length; i++) list[i - 1].nextSibling = list[i];
    }
    var body = document.body = element('BODY', 0);
    %1
    var collected = %2;
    function poll(){ return %3; }
    return %4;
})()
)JS").arg(setup, MiniMap::CollectBlocksJsCode(),
          MiniMap::PollScrollerJsCode(false), tail);
    }

    static QList<QPair<int, qreal>> KindsAndTops(const QVariant &answer){
        QSizeF size;
        bool over = true;
        QList<QPair<int, qreal>> found;
        for(const MiniMap::Block &block : MiniMap::ParseBlocks(answer, &size, &over))
            found << qMakePair(int(block.kind), block.rect.top());
        return found;
    }

    void collectionTellsFieldsApart(){
        const QString setup = QStringLiteral(R"JS(
    var empty = field('INPUT', 'text', 10);
    var full = field('INPUT', 'text', 30, { value: 'x' });
    var ticked = field('INPUT', 'checkbox', 50, { checked: true });
    var unticked = field('INPUT', 'checkbox', 70, { checked: false });
    var submit = field('INPUT', 'submit', 90, { value: 'Send' });
    var choice = field('SELECT', '', 110);
    var memo = field('TEXTAREA', '', 130, { value: 'words' });
    var bad = field('INPUT', 'text', 150, { value: 'abc' }, { 'aria-invalid': 'true' });
    var fine = field('INPUT', 'text', 170, { value: 'abc' }, { 'aria-invalid': 'false' });
    var touched = field('INPUT', 'email', 190, { value: 'a', userInvalid: true });
    var button = element('BUTTON', 210);
    var custom = element('DIV', 230, { role: 'textbox', 'aria-invalid': 'true' });
    var pinned = field('INPUT', 'text', 250);
    pinned.style.position = 'sticky';
    var blank = field('INPUT', 'text', 270, {}, { 'aria-invalid': 'true' });
    var untouched = field('INPUT', 'checkbox', 290, { checked: false, userInvalid: true });
    chain(body, [empty, full, ticked, unticked, submit, choice, memo, bad, fine,
                 touched, button, custom, pinned, blank, untouched]);
)JS");
        QJSEngine engine;
        const QJSValue result = engine.evaluate(FieldsFixture(
            setup, QStringLiteral("collected")));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QCOMPARE(KindsAndTops(result.toVariant()), (QList<QPair<int, qreal>>{
                     {MiniMap::EmptyFieldBlock, 10},
                     {MiniMap::FilledFieldBlock, 30},
                     {MiniMap::FilledFieldBlock, 50},
                     {MiniMap::EmptyFieldBlock, 70},
                     {MiniMap::ControlBlock, 90},
                     {MiniMap::EmptyFieldBlock, 110},
                     {MiniMap::FilledFieldBlock, 130},
                     {MiniMap::InvalidFieldBlock, 150},
                     {MiniMap::FilledFieldBlock, 170},
                     {MiniMap::InvalidFieldBlock, 190},
                     {MiniMap::ControlBlock, 210},
                     {MiniMap::InvalidFieldBlock, 230},
                     {MiniMap::PositionedBackgroundBlock, 250},
                     {MiniMap::EmptyFieldBlock, 250},
                     {MiniMap::InvalidEmptyFieldBlock, 270},
                     {MiniMap::InvalidEmptyFieldBlock, 290}}));
        const MiniMap::Fields fields = MiniMap::ParseFields(result.toVariant());
        QVERIFY(fields.held);
        QCOMPARE(result.toVariant().toMap().value(QStringLiteral("f"))
                     .toList().value(0).toInt(), 13);

        QJSEngine older;
        const QJSValue old = older.evaluate(FieldsFixture(
            QStringLiteral("userInvalidThrows = true;\n") + setup,
            QStringLiteral("collected")));
        QVERIFY2(!old.isError(), qPrintable(old.toString()));
        QVERIFY(KindsAndTops(old.toVariant()).contains(
                    qMakePair(int(MiniMap::FilledFieldBlock), qreal(190))));
    }

    void collectionMarksTheWordsOfErrors(){
        const QString setup = QStringLiteral(R"JS(
    var zip = field('INPUT', 'text', 10, { value: 'abc' },
                    { 'aria-invalid': 'true', 'aria-describedby': 'hint zipError' });
    var zipError = element('P', 40, { id: 'zipError' });
    zipError.firstChild = text(40);
    var name = field('INPUT', 'text', 60, { value: 'x', userInvalid: true },
                     { 'aria-errormessage': 'nameError' });
    var nameError = element('DIV', 80, { id: 'nameError' });
    var inner = element('SPAN', 80);
    inner.firstChild = text(85);
    nameError.firstChild = inner;
    var mail = field('INPUT', 'text', 100, { value: 'x' },
                     { 'aria-invalid': 'false', 'aria-describedby': 'mailHint' });
    var mailHint = element('P', 120, { id: 'mailHint' });
    mailHint.firstChild = text(120);
    var alert = element('DIV', 140, { role: 'alert' });
    alert.firstChild = text(140);
    var plain = element('P', 160);
    plain.firstChild = text(160);
    chain(body, [zip, zipError, name, nameError, mail, mailHint, alert, plain]);
)JS");
        QJSEngine engine;
        const QJSValue result = engine.evaluate(FieldsFixture(
            setup, QStringLiteral("collected")));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const auto found = KindsAndTops(result.toVariant());
        QVERIFY(found.contains(qMakePair(int(MiniMap::ErrorTextBlock), qreal(40))));
        QVERIFY(found.contains(qMakePair(int(MiniMap::ErrorTextBlock), qreal(85))));
        QVERIFY(found.contains(qMakePair(int(MiniMap::ErrorTextBlock), qreal(140))));
        QVERIFY(found.contains(qMakePair(int(MiniMap::TextBlock), qreal(120))));
        QVERIFY(found.contains(qMakePair(int(MiniMap::TextBlock), qreal(160))));
        QCOMPARE(std::count_if(found.cbegin(), found.cend(),
                               [](const QPair<int, qreal> &p){
                                   return p.first == MiniMap::ErrorTextBlock;}),
                 qsizetype(3));
    }

    void theSummaryFollowsStatesNotValues(){
        const QString setup = QStringLiteral(R"JS(
    var a = field('INPUT', 'text', 10);
    var b = field('INPUT', 'text', 30, { value: 'x' });
    chain(body, [a, b]);
)JS");
        const QString tail = QStringLiteral(R"JS((function(){
    var out = { first: poll() };
    b.value = 'xy';           out.typed = poll();
    a.value = 'z';            out.filled = poll();
    b.attrs['aria-invalid'] = 'true'; out.invalid = poll();
    b.isConnected = false;    out.removed = poll();
    b.isConnected = true; document.defaultView = null; out.gone = poll();
    out.collected = collected;
    return out;
})())JS");
        QJSEngine engine;
        const QJSValue result = engine.evaluate(FieldsFixture(setup, tail));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantMap map = result.toVariant().toMap();
        auto summary = [&](const char *key){
            const MiniMap::Fields fields = MiniMap::ParseFields(
                key == QByteArray("collected") ? map.value(QStringLiteral("collected"))
                    : MiniMap::ParsePoll(map.value(QString::fromLatin1(key))).valid
                          ? map.value(QString::fromLatin1(key)) : QVariant());
            return fields.held ? qint64(fields.signature) : qint64(-1);
        };
        const MiniMap::Poll first = MiniMap::ParsePoll(map.value(QStringLiteral("first")));
        QVERIFY(first.valid);
        QCOMPARE(first.pick, qint64(0));
        QVERIFY(first.fields.held);
        QCOMPARE(summary("first"), summary("collected"));
        QCOMPARE(summary("typed"), summary("first"));
        QVERIFY(summary("filled") != summary("typed"));
        QVERIFY(summary("invalid") != summary("filled"));
        QVERIFY(summary("removed") != summary("invalid"));
        QVERIFY(summary("gone") != summary("invalid"));
        QVERIFY(summary("gone") != -1);
    }

    void aFormNamingItsFieldsAfterMethodsIsWalked(){
        const QString setup = QStringLiteral(R"JS(
    var form = element('FORM', 0);
    form.getAttribute = field('INPUT', 'text', 10);
    form.hasAttribute = form.getAttribute;
    form.matches = form.getAttribute;
    form.firstChild = form.getAttribute;
    form.getAttribute.nextSibling = text(40);
    var after = element('P', 60);
    after.firstChild = text(60);
    chain(body, [form, after]);
)JS");
        QJSEngine engine;
        const QJSValue result = engine.evaluate(FieldsFixture(
            setup, QStringLiteral("collected")));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const auto found = KindsAndTops(result.toVariant());
        QVERIFY(found.contains(qMakePair(int(MiniMap::EmptyFieldBlock), qreal(10))));
        QVERIFY(found.contains(qMakePair(int(MiniMap::TextBlock), qreal(40))));
        QVERIFY(found.contains(qMakePair(int(MiniMap::TextBlock), qreal(60))));
    }

    void parseFieldsSiftsTheSummary(){
        auto answer = [](const QVariant &f){
            QVariantMap map;
            map[QStringLiteral("f")] = f;
            return QVariant(map);
        };
        MiniMap::Fields fields = MiniMap::ParseFields(
            answer(QVariantList{3, 4294967295.0}));
        QVERIFY(fields.held);
        QCOMPARE(fields.signature, quint32(4294967295u));
        QVERIFY(!MiniMap::ParseFields(answer(QVariant())).held);
        QVERIFY(!MiniMap::ParseFields(answer(QVariantList{0, 5})).held);
        QVERIFY(!MiniMap::ParseFields(answer(QVariantList{2, -1})).held);
        QVERIFY(!MiniMap::ParseFields(answer(QVariantList{2, 4294967296.0})).held);
        QVERIFY(!MiniMap::ParseFields(answer(QVariantList{2, QStringLiteral("x")})).held);
        QVERIFY(!MiniMap::ParseFields(answer(QVariantList{2})).held);
    }

    void aChangedSummaryBooksOneCollection(){
        MiniMap map(nullptr);
        map.m_Fields.held = true;
        map.m_Fields.signature = 1;
        map.m_PollTimer.start();

        MiniMap::Poll poll;
        poll.valid = true;
        poll.fixed = false;
        poll.fields.held = true;
        poll.fields.signature = 1;
        map.TakePoll(poll);
        QVERIFY(!map.m_RecollectTimer.isActive());
        QVERIFY(map.m_PollTimer.isActive());

        poll.fields.signature = 2;
        map.TakePoll(poll);
        QVERIFY(map.m_RecollectTimer.isActive());
        QCOMPARE(map.m_Fields.signature, quint32(2));
        QVERIFY(map.m_PollTimer.isActive());
        map.m_RecollectTimer.stop();
        map.TakePoll(poll);
        QVERIFY(!map.m_RecollectTimer.isActive());

        poll.fields = MiniMap::Fields();
        map.TakePoll(poll);
        QCOMPARE(map.m_Fields.signature, quint32(2));
        QVERIFY(!map.m_RecollectTimer.isActive());

        map.m_Scroller.fixed = true;
        poll.fixed = true;
        poll.fields.held = true;
        poll.fields.signature = 3;
        map.TakePoll(poll);
        QCOMPARE(map.m_Fields.signature, quint32(3));
        QVERIFY(map.m_RecollectTimer.isActive());
    }

    void clearingTheStripForgetsTheFields(){
        MiniMap map(nullptr);
        map.m_Fields.held = true;
        map.m_Fields.signature = 9;
        map.ClearStrip();
        QVERIFY(!map.m_Fields.held);
        QCOMPARE(map.m_Fields.signature, quint32(0));
        map.m_Fields.held = true;
        map.TakeScroller(MiniMap::Scroller());
        QVERIFY(!map.m_PollTimer.isActive());
    }

    void theWidthStaysWithinItsBounds_data(){
        QTest::addColumn<int>("wanted");
        QTest::addColumn<int>("room");
        QTest::addColumn<int>("width");
        QTest::newRow("as asked")        << 120 << 2000 << 120;
        QTest::newRow("too narrow")      << 10  << 2000 << MINIMAP_MIN_WIDTH;
        QTest::newRow("too wide")        << 1500 << 2000 << 1000;
        QTest::newRow("half the room")   << 300 << 400  << 200;
        QTest::newRow("a tiny window")   << 300 << 50   << MINIMAP_MIN_WIDTH;
        QTest::newRow("no room known")   << 1500 << -1  << 1500;
        QTest::newRow("no room, narrow") << 10  << -1   << MINIMAP_MIN_WIDTH;
    }
    void theWidthStaysWithinItsBounds(){
        QFETCH(int, wanted);
        QFETCH(int, room);
        QFETCH(int, width);
        QCOMPARE(MiniMap::ClampWidth(wanted, room), width);
    }

    void aNarrowWindowNarrowsTheStripForAWhile(){
        QWidget host;
        MiniMap map(nullptr);
        map.setParent(&host);
        const qreal factor = map.ScaleByDevice(1000) / 1000.0;
        map.SetStripWidth(900);
        host.resize(qRound(1000 * factor), 600);
        QCOMPARE(map.ShownWidth(), 500);
        QCOMPARE(map.MapWidth(), map.ScaleByDevice(500));
        QCOMPARE(map.StripWidth(), 900);
        host.resize(qRound(2000 * factor), 600);
        QCOMPARE(map.ShownWidth(), 900);
    }

    void theLeftEdgeDragsTheWidth(){
        MiniMap map(nullptr);
        map.resize(map.MapWidth(), 600);
        QSignalSpy changed(&map, &MiniMap::StripWidthChanged);
        const qreal factor = map.ScaleByDevice(1000) / 1000.0;
        const int step = qRound(20 * factor);

        QTest::mousePress(&map, Qt::LeftButton, Qt::NoModifier, QPoint(1, 100));
        QTest::mouseMove(&map, QPoint(1 - step, 100));
        QCOMPARE(map.StripWidth(), MINIMAP_WIDTH + 20);
        map.ResizeNotify(QSize(map.MapWidth(), 600));
        QTest::mouseMove(&map, QPoint(1 - 2 * step, 100));
        QCOMPARE(map.StripWidth(), MINIMAP_WIDTH + 40);
        QTest::mouseRelease(&map, Qt::LeftButton, Qt::NoModifier, QPoint(1 - 2 * step, 100));
        QTest::mouseMove(&map, QPoint(1 - 3 * step, 100));
        QCOMPARE(map.StripWidth(), MINIMAP_WIDTH + 40);
        QCOMPARE(changed.count(), 2);

        QTest::mousePress(&map, Qt::LeftButton, Qt::NoModifier,
                          QPoint(map.ScaleByDevice(MINIMAP_GRIP_WIDTH) + 10, 100));
        QTest::mouseMove(&map, QPoint(0, 100));
        QTest::mouseRelease(&map, Qt::LeftButton, Qt::NoModifier, QPoint(0, 100));
        QCOMPARE(map.StripWidth(), MINIMAP_WIDTH + 40);

        QTest::mouseDClick(&map, Qt::LeftButton, Qt::NoModifier, QPoint(1, 100));
        QCOMPARE(map.StripWidth(), MINIMAP_WIDTH);

        const int said = changed.count();
        map.SetStripWidth(map.StripWidth());
        QCOMPARE(changed.count(), said);

        QTest::mousePress(&map, Qt::LeftButton, Qt::NoModifier, QPoint(1, 100));
        QMouseEvent lost(QEvent::MouseMove, QPointF(1 - step, 100),
                         map.mapToGlobal(QPointF(1 - step, 100)),
                         Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&map, &lost);
        QCOMPARE(map.StripWidth(), MINIMAP_WIDTH);
    }

    void scrolledBooksOneSettledCollection(){
        MiniMap map(nullptr);
        QVERIFY(!map.m_RecollectTimer.isActive());
        map.Scrolled();
        QVERIFY(map.m_RecollectTimer.isActive());
        QVERIFY(map.m_RecollectTimer.isSingleShot());
        map.Scrolled();
        QVERIFY(map.m_RecollectTimer.isActive());
        QTest::qWait(map.m_RecollectTimer.interval() + 100);
        QVERIFY(!map.m_RecollectTimer.isActive());
    }

    void clearingTheStripCancelsTheBooking(){
        MiniMap map(nullptr);
        map.Scrolled();
        QVERIFY(map.m_RecollectTimer.isActive());
        map.ClearStrip();
        QVERIFY(!map.m_RecollectTimer.isActive());
    }

    void theEndOfALoadKeepsTheStrip(){
        MiniMap map(nullptr);
        MiniMap::Block block;
        block.kind = MiniMap::TextBlock;
        block.rect = QRectF(0, 0, 100, 10);
        block.followsViewport = false;
        map.m_Blocks << block;
        map.m_PageSize = QSizeF(800, 1200);
        map.Scrolled();
        const quint64 generation = map.m_Generation;

        map.LoadFinished(true);
        QCOMPARE(map.m_Blocks.size(), 1);
        QCOMPARE(map.m_PageSize, QSizeF(800, 1200));
        QCOMPARE(map.m_Generation, generation);
        QVERIFY(!map.m_RecollectTimer.isActive());

        map.Scrolled();
        map.LoadFinished(false);
        QCOMPARE(map.m_Blocks.size(), 1);
        QVERIFY(map.m_RecollectTimer.isActive());
    }

    void theSameAddressAgainKeepsTheStrip(){
        MiniMap map(nullptr);
        const QUrl here(QStringLiteral("https://example.com/a"));
        map.UrlChanged(here);
        MiniMap::Block block;
        block.kind = MiniMap::TextBlock;
        block.rect = QRectF(0, 0, 100, 10);
        block.followsViewport = false;
        map.m_Blocks << block;
        map.m_PageSize = QSizeF(800, 1200);
        const quint64 generation = map.m_Generation;

        map.UrlChanged(here);
        QCOMPARE(map.m_Blocks.size(), 1);
        QCOMPARE(map.m_Generation, generation);

        map.UrlChanged(QUrl(QStringLiteral("https://example.com/b")));
        QVERIFY(map.m_Blocks.isEmpty());
        QVERIFY(map.m_Generation != generation);
        QVERIFY(map.m_RecollectTimer.isActive());
    }
};

QTEST_MAIN(tst_minimap)
#include "tst_minimap.moc"
