#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QJSEngine>
#include <QJSValue>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPoint>
#include <QPointF>
#include <QRegularExpression>

#include "view.hpp"
#include "page.hpp"

#include "edgewebviewstate.hpp"
#include "testsupport.hpp"

class tst_jscode : public QObject {
    Q_OBJECT

private:
    typedef QPair<QString, QString> NamedScript;

    static QList<NamedScript> Helpers(){
        const QString xpath = QStringLiteral("//div[@id=\"a\"]/input");
        const QString text  = QStringLiteral("hello");
        const QPoint  pos   = QPoint(12, 34);
        const QPointF ratio = QPointF(0.25, 0.5);

        QList<QEvent::Type> types;
        types << QEvent::KeyPress << QEvent::KeyRelease
              << QEvent::MouseMove << QEvent::MouseButtonPress
              << QEvent::MouseButtonRelease << QEvent::Wheel;

        QList<NamedScript> list;
#define ADD(exp) list << NamedScript(QStringLiteral(#exp), View::exp)
        ADD(GetBaseUrlJsCode());
        ADD(GetCurrentBaseUrlJsCode());
        ADD(UpKeyEventJsCode());
        ADD(DownKeyEventJsCode());
        ADD(RightKeyEventJsCode());
        ADD(LeftKeyEventJsCode());
        ADD(PageDownKeyEventJsCode());
        ADD(PageUpKeyEventJsCode());
        ADD(HomeKeyEventJsCode());
        ADD(EndKeyEventJsCode());
        ADD(ElementPathJsCode());
        ADD(ResolveElementPathJsCode());
        ADD(CollectElementsJsCode());
        ADD(SetFocusToElementJsCode(xpath));
        ADD(FireClickEventJsCode(xpath, pos));
        ADD(GetScrollValuePointJsCode());
        ADD(SetScrollValuePointJsCode(pos));
        ADD(GetMediaTimeJsCode());
        ADD(SetMediaTimeJsCode(12.5f));
        ADD(GetScrollBarStateJsCode());
        ADD(GetScrollRatioPointJsCode());
        ADD(SetScrollRatioPointJsCode(ratio));
        ADD(HitElementJsCode(pos));
        ADD(HitLinkUrlJsCode(pos));
        ADD(HitImageUrlJsCode(pos));
        ADD(SelectedTextJsCode());
        ADD(SelectedHtmlJsCode());
        ADD(WholeTextJsCode());
        ADD(WholeHtmlJsCode());
        ADD(SelectionRegionJsCode());
        ADD(SetTextValueJsCode(xpath, text));
        ADD(ExecCommandJsCode(QStringLiteral("insertOrderedList")));
        ADD(ChangeTextDirectionJsCode(QStringLiteral("rtl")));
        ADD(ToggleMediaControlsJsCode());
        ADD(ToggleMediaLoopJsCode());
        ADD(ToggleMediaPlayPauseJsCode());
        ADD(ToggleMediaPlayPauseJsCode(pos));
        ADD(ToggleMediaMuteAtJsCode(pos));
        ADD(InstallEventFilterJsCode(types));
#ifdef EDGEWEBVIEW
        ADD(EdgeInputBridgeJsCode(QList<int>() << 81 << 87, QList<int>() << 81));
        ADD(EdgeHideWebViewJsCode());
        ADD(EdgeExtensionTabQueryJsCode());
#endif
#undef ADD
        static const QList<Page::FindElementsOption> options =
            QList<Page::FindElementsOption>()
            << Page::ForAccessKey << Page::HaveSource << Page::HaveReference
            << Page::RelIsNext << Page::RelIsPrev;
        foreach(Page::FindElementsOption option, options){
            list << NamedScript
                (QStringLiteral("FindElementsJsCode(%1)").arg(int(option)),
                 View::FindElementsJsCode(option));
        }
        return list;
    }

    static QString ParseError(QJSEngine &engine, const QString &script){
        const QJSValue value = engine.evaluate
            (QStringLiteral("(function(){\n") + script + QStringLiteral("\n})"));
        if(value.isError())
            return value.property(QStringLiteral("message")).toString();
        return QString();
    }

private slots:
    void everyHelperIsJavascript(){
        QJSEngine engine;
        const QList<NamedScript> helpers = Helpers();
        int expected = 42;
        expected += 2;
#ifdef EDGEWEBVIEW
        expected += 3;
#endif
        QCOMPARE(helpers.length(), expected);
        for(const NamedScript &helper : helpers){
            QVERIFY2(!helper.second.isEmpty(),
                     qPrintable(helper.first + QStringLiteral(" is empty")));
            const QString error = ParseError(engine, helper.second);
            QVERIFY2(error.isEmpty(),
                     qPrintable(helper.first + QStringLiteral(": ") + error));
        }
    }

#ifdef EDGEWEBVIEW

    void theEdgeBridgesTagTheirReportsWithTheirOwnToken(){
        const QString token = Application::EdgeEventToken();
        QVERIFY(QRegularExpression(QStringLiteral("^[0-9a-f]{32}$")).match(token).hasMatch());
        QVERIFY(token != Application::EventToken());
        QCOMPARE(Application::EdgeEventToken(), token);
        const QString tagged = QStringLiteral("\"") + token + QStringLiteral("\"");
        QVERIFY(View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>())
                .contains(QStringLiteral("var tag = ") + tagged + QStringLiteral(";")));
        QVERIFY(View::EdgeScrollReportJsCode()
                .contains(QStringLiteral("var tag = ") + tagged + QStringLiteral(";")));
    }

    void theInputBridgeTakesKeysOnlyInTheTopDocument(){
        QJSEngine engine;

        const QString script =
            View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>());

        const QString harness = QStringLiteral(
            "(function(isTop){\n"
            "  var window, document;\n"
            "  var out = { reported: 0, prevented: 0, listened: false, print: false };\n"
            "  var handler = null;\n"
            "  document = { activeElement: null,\n"
            "               addEventListener: function(t, f){\n"
            "                   if(t === 'keydown'){ handler = f; out.listened = true; } } };\n"
            "  window = { chrome: { webview: {\n"
            "                 postMessage: function(m){ out.reported++; } } } };\n"
            "  window.top = isTop ? window : {};\n"
            "%1\n"
            "  out.print = (typeof window.print === 'function');\n"
            "  if(handler) handler({ keyCode: 81, shiftKey: false, repeat: false,\n"
            "                        isTrusted: true,\n"
            "                        isComposing: false, ctrlKey: false,\n"
            "                        altKey: false, metaKey: false,\n"
            "                        preventDefault: function(){ out.prevented++; } });\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));

        const QJSValue top = fn.call(QJSValueList() << QJSValue(true));
        QVERIFY2(!top.isError(),
                 qPrintable(top.property(QStringLiteral("message")).toString()));
        QVERIFY(top.property(QStringLiteral("listened")).toBool());
        QCOMPARE(top.property(QStringLiteral("reported")).toInt(), 1);
        QCOMPARE(top.property(QStringLiteral("prevented")).toInt(), 1);

        const QJSValue frame = fn.call(QJSValueList() << QJSValue(false));
        QVERIFY2(!frame.isError(),
                 qPrintable(frame.property(QStringLiteral("message")).toString()));
        QVERIFY(!frame.property(QStringLiteral("listened")).toBool());
        QCOMPARE(frame.property(QStringLiteral("reported")).toInt(), 0);
        QCOMPARE(frame.property(QStringLiteral("prevented")).toInt(), 0);

        QVERIFY(top.property(QStringLiteral("print")).toBool());
        QVERIFY(!frame.property(QStringLiteral("print")).toBool());
    }

    void thePopupSizeIsTheDocumentsMinContent_data(){
        QTest::addColumn<double>("minContent");
        QTest::addColumn<double>("content");
        QTest::addColumn<double>("ratio");
        QTest::addColumn<int>("clientWidth");
        QTest::addColumn<bool>("hadStyle");
        QTest::addColumn<QString>("expected");
        QTest::newRow("uBOL") << 273.0 << 374.6 << 1.25 << 450 << false << QStringLiteral("342,469");
        QTest::newRow("cut to 600, the bar added") << 390.0 << 900.0 << 1.0 << 433 << true << QStringLiteral("407,600");
        QTest::newRow("cut to 800") << 1200.0 << 100.0 << 1.0 << 450 << false << QStringLiteral("800,100");
        QTest::newRow("no smaller than 25") << 5.0 << 3.0 << 2.0 << 450 << true << QStringLiteral("50,50");
    }
    void thePopupSizeIsTheDocumentsMinContent(){
        QFETCH(double, minContent);
        QFETCH(double, content);
        QFETCH(double, ratio);
        QFETCH(int, clientWidth);
        QFETCH(bool, hadStyle);
        QFETCH(QString, expected);
        QJSEngine engine;
        const QString harness = QStringLiteral(
            "(function(minContent, content, ratio, clientWidth, hadStyle, withBody){\n"
            "  var props = {}, attr = hadStyle, original = hadStyle ? 'color: red' : '', dirty = false;\n"
            "  var style = { setProperty: function(n, v, p){ props[n] = v; attr = true; dirty = true; },\n"
            "                get cssText(){ return Object.keys(props).length ? JSON.stringify(props) : original; },\n"
            "                set cssText(t){ props = {}; original = t; attr = true; } };\n"
            "  var root = { style: style, clientWidth: clientWidth,\n"
            "               hasAttribute: function(n){ return n === 'style' && attr; },\n"
            "               getAttribute: function(n){ dirty = false; return attr ? style.cssText : null; },\n"
            "               setAttribute: function(n, v){ props = {}; original = v; attr = true; },\n"
            "               // (a style the CSSOM changed comes back as '' unless it was read first.)\n"
            "               removeAttribute: function(n){ if(n === 'style'){ attr = dirty; props = {}; original = ''; } },\n"
            "               getBoundingClientRect: function(){\n"
            "                 if(minContent < 0) throw new Error('a page which throws');\n"
            "                 var w = props.width === 'min-content' ? minContent : props.width ? parseFloat(props.width) : 450;\n"
            "                 return { width: w, height: props.height === 'auto' ? content : 520 }; } };\n"
            "  var document = { documentElement: root, body: withBody ? {} : null };\n"
            "  var window = { innerWidth: 450, devicePixelRatio: ratio };\n"
            "  var answer; try { answer = %1; } catch(e){ answer = 'threw'; }\n"
            "  return { answer: answer, attr: attr, text: style.cssText };\n"
            "})").arg(View::ExtensionPopupSizeJsCode());
        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(), qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call(QJSValueList() << minContent << content << ratio << clientWidth << hadStyle << true);
        QVERIFY2(!out.isError(), qPrintable(out.property(QStringLiteral("message")).toString()));
        QCOMPARE(out.property(QStringLiteral("answer")).toString(), expected);
        QCOMPARE(out.property(QStringLiteral("attr")).toBool(), hadStyle);
        QCOMPARE(out.property(QStringLiteral("text")).toString(), hadStyle ? QStringLiteral("color: red") : QString());
        const QJSValue early = fn.call(QJSValueList() << minContent << content << ratio << clientWidth << hadStyle << false);
        QVERIFY(early.property(QStringLiteral("answer")).isNull());
        QCOMPARE(early.property(QStringLiteral("attr")).toBool(), hadStyle);
        const QJSValue thrown = fn.call(QJSValueList() << -1.0 << content << ratio << clientWidth << hadStyle << true);
        QCOMPARE(thrown.property(QStringLiteral("answer")).toString(), QStringLiteral("threw"));
        QCOMPARE(thrown.property(QStringLiteral("attr")).toBool(), hadStyle);
        QCOMPARE(thrown.property(QStringLiteral("text")).toString(), hadStyle ? QStringLiteral("color: red") : QString());
    }

    void theExtensionTabQueryAnswersTheTabTheHostNamed_data(){
        QTest::addColumn<QJSValue>("named");
        QTest::addColumn<int>("answered");
        QTest::newRow("the host names a tab") << QJSValue(1) << 1;
        QTest::newRow("the host names none") << QJSValue(QJSValue::NullValue) << 0;
    }
    void theExtensionTabQueryAnswersTheTabTheHostNamed(){
        QFETCH(QJSValue, named);
        QFETCH(int, answered);
        QJSEngine engine;
        const QString harness = QStringLiteral(
            "(function(isTop, named, holds){\n"
            "  var window, setTimeout, clearTimeout;\n"
            "  var out = { queries: [], posted: [], results: [], errors: 0, timers: 0, cleared: 0, delays: [],\n"
            "              wrapped: false, staleIgnored: false, isPromise: false, promised: -1, rejected: '', thrown: '' };\n"
            "  var listener = null;\n"
            "  var lastError;\n"
            "  var failing = false;\n"
            "  var fired = [];\n"
            "  var tabs = [ { id: 1, windowId: 10, active: true, url: 'http://127.0.0.1:1/', title: 'Page' },\n"
            "               { id: 2, windowId: 20, active: true, url: 'chrome-extension://abc/popup.html', title: 'Popup' },\n"
            "               { id: 3, windowId: 30, active: true },\n"
            "               { id: 4, windowId: 40, active: true, url: 'http://127.0.0.1:1/', title: 'B' } ];\n"
            "  var original = function(info, callback){\n"
            "    out.queries.push(info);\n"
            "    if(info && info.status === 'bogus') throw new Error('bogus');\n"
            "    if(failing){ lastError = { message: 'no' }; callback(undefined); lastError = undefined; return; }\n"
            "    var answered = tabs;\n"
            "    if(info && typeof info.title === 'string') answered = answered.filter(function(t){ return t.title === info.title; });\n"
            "    if(info && Array.isArray(info.url)) answered = answered.filter(function(t){ return info.url.indexOf(t.url) >= 0; });\n"
            "    callback(answered);\n"
            "  };\n"
            "  var chrome = { tabs: { query: original },\n"
            "                 windows: { WINDOW_ID_CURRENT: -2 },\n"
            "                 runtime: { get lastError(){ return lastError; },\n"
            "                            getManifest: function(){ return { permissions: holds === 'tabs' ? ['storage', 'tabs'] : ['storage'],\n"
            "                                                              host_permissions: holds === 'hosts' ? ['<all_urls>'] : [] }; } },\n"
            "                 webview: { postMessage: function(m){ out.posted.push(m); },\n"
            "                            addEventListener: function(t, f){ if(t === 'message'){ listener = f; out.listened = true; } } } };\n"
            "  setTimeout = function(f, ms){ fired.push(f); out.delays.push(ms); out.timers++; return out.timers; };\n"
            "  clearTimeout = function(){ out.cleared++; };\n"
            "  window = { chrome: chrome };\n"
            "  window.top = isTop ? window : {};\n"
            "%1\n"
            "  out.wrapped = chrome.tabs.query !== original;\n"
            "  if(!isTop || !out.wrapped) return out;\n"
            "  var last = function(){ return out.posted[out.posted.length - 1]; };\n"
            "  var answer = function(seq, id, doc){\n"
            "    listener({ data: { vanilla: 'extension-tab', doc: doc === undefined ? last().doc : doc, seq: seq, id: id } });\n"
            "  };\n"
            "  var keep = function(list){ out.results.push(list); };\n"
            "  // this window's active tab, with another key which is kept.\n"
            "  chrome.tabs.query({ active: true, currentWindow: true, status: 'complete' }, keep);\n"
            "  answer(last().seq, named);\n"
            "  // a stale answer, and one for another document, meet no waiter; the right one is still answered.\n"
            "  chrome.tabs.query({ windowId: -2 }, keep);\n"
            "  var before = out.results.length;\n"
            "  answer(last().seq + 100, 1);\n"
            "  answer(last().seq, 1, 'another document');\n"
            "  var untouched = (out.results.length === before);\n"
            "  answer(last().seq, 1);\n"
            "  out.staleIgnored = untouched && (out.results.length === before + 1);\n"
            "  // the engine's own: nothing here means this window.\n"
            "  chrome.tabs.query({}, keep);\n"
            "  chrome.tabs.query({ active: false }, keep);\n"
            "  chrome.tabs.query({ windowId: 30 }, keep);\n"
            "  out.postedAfterPassthrough = out.posted.length;\n"
            "  // the engine's error, as the callback would have seen it.\n"
            "  failing = true;\n"
            "  chrome.tabs.query({ active: true }, function(list){\n"
            "    if(chrome.runtime.lastError) out.errors++;\n"
            "    keep(list);\n"
            "  });\n"
            "  failing = false;\n"
            "  out.postedAfterError = out.posted.length;\n"
            "  // a condition the named tab does not meet: nothing, not the other tab at the address.\n"
            "  chrome.tabs.query({ active: true, currentWindow: true, title: 'B' }, keep);\n"
            "  answer(last().seq, 1);\n"
            "  // a request nobody answers.\n"
            "  chrome.tabs.query({ active: true }, keep);\n"
            "  var beforeTimeout = out.results.length;\n"
            "  fired[fired.length - 1]();\n"
            "  out.timedOut = (out.results.length === beforeTimeout + 1) ? JSON.stringify(out.results[beforeTimeout]) : 'not settled';\n"
            "  // and the promise form: an answer, and an engine error.\n"
            "  var promise = chrome.tabs.query({ lastFocusedWindow: true });\n"
            "  out.isPromise = !!promise && typeof promise.then === 'function';\n"
            "  if(out.isPromise) promise.then(function(list){ out.promised = list.length; });\n"
            "  answer(last().seq, 1);\n"
            "  failing = true;\n"
            "  var failed = chrome.tabs.query({ active: true });\n"
            "  failing = false;\n"
            "  if(failed && typeof failed.then === 'function') failed.then(null, function(e){ out.rejected = e.message; });\n"
            "  // a query the engine refuses outright, in both forms: settled, not left pending.\n"
            "  var refused = chrome.tabs.query({ active: true, status: 'bogus' });\n"
            "  answer(last().seq, 1);\n"
            "  if(refused && typeof refused.then === 'function') refused.then(null, function(e){ out.thrown = e.message; });\n"
            "  chrome.tabs.query({ active: true, status: 'bogus' }, keep);\n"
            "  answer(last().seq, 1);\n"
            "  out.refusedCallback = JSON.stringify(out.results[out.results.length - 1]);\n"
            "  // the conditions are the caller's at the call: changing the object afterwards changes nothing.\n"
            "  var reused = { active: true, currentWindow: true, title: 'Page' };\n"
            "  chrome.tabs.query(reused, keep);\n"
            "  reused.title = 'B';\n"
            "  answer(last().seq, 1);\n"
            "  out.snapshot = JSON.stringify(out.results[out.results.length - 1].map(function(t){ return t.id; }));\n"
            "  // and a list among them is copied, not shared (R-100 中1).\n"
            "  var urls = ['http://127.0.0.1:1/'];\n"
            "  chrome.tabs.query({ active: true, currentWindow: true, url: urls }, keep);\n"
            "  urls[0] = 'http://elsewhere/';\n"
            "  answer(last().seq, 1);\n"
            "  out.urlsCopied = JSON.stringify(out.results[out.results.length - 1].map(function(t){ return t.id; }));\n"
            "  out.delaysOk = out.delays.length > 0 && out.delays.every(function(ms){ return ms === 2000; });\n"
            "  out.queryKeys = out.queries.map(function(q){ return Object.keys(q).sort().join(','); }).join('|');\n"
            "  out.sentKeys = Object.keys(out.posted[0]).sort().join(',');\n"
            "  out.sentTabs = JSON.stringify(out.posted[0].tabs);\n"
            "  out.firstIds = JSON.stringify(out.results[0].map(function(t){ return t.id; }));\n"
            "  out.secondIds = JSON.stringify(out.results[1].map(function(t){ return t.id; }));\n"
            "  out.ownLengths = [out.results[2].length, out.results[3].length, out.results[4].length].join(',');\n"
            "  out.errorResult = JSON.stringify(out.results[5]);\n"
            "  out.narrowed = JSON.stringify(out.results[6]);\n"
            "  if(holds === 'hosts'){\n"
            "    // the engine's own answer fails in turn: the callback with 'lastError' set,\n"
            "    // the promise rejected, a query it refuses outright rejected -- settled, once.\n"
            "    out.fallback = { error: false, list: '', rejected: '', thrown: '', calls: 0 };\n"
            "    chrome.tabs.query({ active: true }, function(list){\n"
            "      out.fallback.calls++; out.fallback.error = !!chrome.runtime.lastError; out.fallback.list = JSON.stringify(list);\n"
            "    });\n"
            "    failing = true; answer(last().seq, null); failing = false;\n"
            "    var failed = chrome.tabs.query({ active: true });\n"
            "    failing = true; answer(last().seq, null); failing = false;\n"
            "    failed.then(null, function(e){ out.fallback.rejected = e.message; });\n"
            "    var refused = chrome.tabs.query({ active: true, status: 'bogus' });\n"
            "    answer(last().seq, null);\n"
            "    refused.then(null, function(e){ out.fallback.thrown = e.message; });\n"
            "  }\n"
            "  return out;\n"
            "})").arg(View::EdgeExtensionTabQueryJsCode());

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));

        const QJSValue top = fn.call(QJSValueList() << QJSValue(true) << named << QJSValue(QStringLiteral("tabs")));
        QVERIFY2(!top.isError(),
                 qPrintable(top.property(QStringLiteral("message")).toString()));
        QVERIFY(top.property(QStringLiteral("wrapped")).toBool());

        QCOMPARE(top.property(QStringLiteral("sentKeys")).toString(),
                 QStringLiteral("doc,seq,tabs,vanilla"));
        QCOMPARE(top.property(QStringLiteral("sentTabs")).toString(),
                 QStringLiteral("[{\"id\":1,\"url\":\"http://127.0.0.1:1/\"},"
                                "{\"id\":2,\"url\":\"chrome-extension://abc/popup.html\"},"
                                "{\"id\":4,\"url\":\"http://127.0.0.1:1/\"}]"));
        QCOMPARE(top.property(QStringLiteral("queryKeys")).toString(),
                 (answered ? QStringLiteral("|status") : QString())
                 + QStringLiteral("||||active|windowId|||title||||||status||status||title||url"));
        QCOMPARE(top.property(QStringLiteral("firstIds")).toString(),
                 answered ? QStringLiteral("[1]") : QStringLiteral("[]"));
        QCOMPARE(top.property(QStringLiteral("secondIds")).toString(), QStringLiteral("[1]"));
        QVERIFY(top.property(QStringLiteral("staleIgnored")).toBool());
        QCOMPARE(top.property(QStringLiteral("ownLengths")).toString(), QStringLiteral("4,4,4"));
        QCOMPARE(top.property(QStringLiteral("postedAfterPassthrough")).toInt(), 2);
        QCOMPARE(top.property(QStringLiteral("errors")).toInt(), 1);
        QCOMPARE(top.property(QStringLiteral("errorResult")).toString(), QStringLiteral("[]"));
        QCOMPARE(top.property(QStringLiteral("postedAfterError")).toInt(), 2);
        QCOMPARE(top.property(QStringLiteral("narrowed")).toString(), QStringLiteral("[]"));
        QCOMPARE(top.property(QStringLiteral("timedOut")).toString(), QStringLiteral("[]"));
        QVERIFY(top.property(QStringLiteral("isPromise")).toBool());
        QCoreApplication::processEvents();
        QCOMPARE(top.property(QStringLiteral("promised")).toInt(), 1);
        QCOMPARE(top.property(QStringLiteral("rejected")).toString(), QStringLiteral("no"));
        QCOMPARE(top.property(QStringLiteral("thrown")).toString(), QStringLiteral("bogus"));
        QCOMPARE(top.property(QStringLiteral("refusedCallback")).toString(), QStringLiteral("[]"));
        QCOMPARE(top.property(QStringLiteral("snapshot")).toString(), QStringLiteral("[1]"));
        QCOMPARE(top.property(QStringLiteral("urlsCopied")).toString(), QStringLiteral("[1]"));
        QCOMPARE(top.property(QStringLiteral("posted")).property(QStringLiteral("length")).toInt(), 9);
        QCOMPARE(top.property(QStringLiteral("timers")).toInt(), 9);
        QCOMPARE(top.property(QStringLiteral("cleared")).toInt(), 9);
        QVERIFY(top.property(QStringLiteral("delaysOk")).toBool());

        const QJSValue frame = fn.call(QJSValueList() << QJSValue(false) << named << QJSValue(QStringLiteral("tabs")));
        QVERIFY2(!frame.isError(),
                 qPrintable(frame.property(QStringLiteral("message")).toString()));
        QVERIFY(!frame.property(QStringLiteral("wrapped")).toBool());

        const QJSValue noTabs = fn.call(QJSValueList() << QJSValue(true) << named << QJSValue(QStringLiteral("none")));
        QVERIFY2(!noTabs.isError(),
                 qPrintable(noTabs.property(QStringLiteral("message")).toString()));
        QVERIFY(!noTabs.property(QStringLiteral("wrapped")).toBool());
        QCOMPARE(noTabs.property(QStringLiteral("posted")).property(QStringLiteral("length")).toInt(), 0);
        QVERIFY(!noTabs.property(QStringLiteral("listened")).toBool());

        const QJSValue hosts = fn.call(QJSValueList() << QJSValue(true) << named << QJSValue(QStringLiteral("hosts")));
        QVERIFY2(!hosts.isError(),
                 qPrintable(hosts.property(QStringLiteral("message")).toString()));
        QVERIFY(hosts.property(QStringLiteral("wrapped")).toBool());
        QCOMPARE(hosts.property(QStringLiteral("sentKeys")).toString(),
                 QStringLiteral("doc,seq,tabs,vanilla"));
        QCOMPARE(hosts.property(QStringLiteral("firstIds")).toString(),
                 answered ? QStringLiteral("[1]") : QStringLiteral("[1,2,3,4]"));
        QVERIFY(hosts.property(QStringLiteral("queryKeys")).toString().startsWith(
                    answered ? QStringLiteral("|status|") : QStringLiteral("|active,currentWindow,status|")));
        QCOMPARE(hosts.property(QStringLiteral("secondIds")).toString(), QStringLiteral("[1]"));
        QCOMPARE(hosts.property(QStringLiteral("narrowed")).toString(), QStringLiteral("[]"));
        QCOMPARE(hosts.property(QStringLiteral("timedOut")).toString().count(QStringLiteral("\"id\"")), 4);
        QCOMPARE(hosts.property(QStringLiteral("posted")).property(QStringLiteral("length")).toInt(), 12);
        QCOMPARE(hosts.property(QStringLiteral("cleared")).toInt(), 12);
        const QJSValue fallback = hosts.property(QStringLiteral("fallback"));
        QCOMPARE(fallback.property(QStringLiteral("calls")).toInt(), 1);
        QVERIFY(fallback.property(QStringLiteral("error")).toBool());
        QCOMPARE(fallback.property(QStringLiteral("list")).toString(), QStringLiteral("[]"));
        QCoreApplication::processEvents();
        QCOMPARE(fallback.property(QStringLiteral("rejected")).toString(), QStringLiteral("no"));
        QCOMPARE(fallback.property(QStringLiteral("thrown")).toString(), QStringLiteral("bogus"));
    }

    void theInputBridgeSeesTheCaretThroughAShadowRoot_data(){
        QTest::addColumn<QString>("focus");
        QTest::addColumn<int>("reported");
        QTest::addColumn<int>("prevented");

        QTest::newRow("body")
            << QStringLiteral("({ active: { tagName: 'BODY' } })") << 1 << 1;
        QTest::newRow("input")
            << QStringLiteral("({ active: { tagName: 'INPUT' } })") << 0 << 0;
        QTest::newRow("button")
            << QStringLiteral("({ active: { tagName: 'BUTTON' } })") << 1 << 0;
        QTest::newRow("checkbox")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'checkbox' } })") << 1 << 0;
        QTest::newRow("radio")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'radio' } })") << 1 << 0;
        QTest::newRow("submit")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'submit' } })") << 1 << 0;
        QTest::newRow("checkbox in a shadow root")
            << QStringLiteral("({ active: { tagName: 'X-ROW', shadowRoot: {\n"
                              "    activeElement: { tagName: 'INPUT', type: 'checkbox' } } } })") << 1 << 0;
        QTest::newRow("button, key taken by the page")
            << QStringLiteral("({ active: { tagName: 'BUTTON' }, taken: true })") << 0 << 0;
        QTest::newRow("text input")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'text' } })") << 0 << 0;
        QTest::newRow("search input")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'search' } })") << 0 << 0;
        QTest::newRow("number input")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'number' } })") << 0 << 0;
        QTest::newRow("input of an unknown kind")
            << QStringLiteral("({ active: { tagName: 'INPUT', type: 'whatever' } })") << 0 << 0;
        QTest::newRow("select")
            << QStringLiteral("({ active: { tagName: 'SELECT' } })") << 0 << 0;
        QTest::newRow("input in a shadow root")
            << QStringLiteral("({ active: { tagName: 'GR-APP', shadowRoot: {\n"
                              "    activeElement: { tagName: 'INPUT' } } } })") << 0 << 0;
        QTest::newRow("input two shadow roots deep")
            << QStringLiteral("({ active: { tagName: 'GR-APP', shadowRoot: {\n"
                              "    activeElement: { tagName: 'GR-SEARCH-BAR', shadowRoot: {\n"
                              "        activeElement: { tagName: 'INPUT' } } } } } })") << 0 << 0;
        QTest::newRow("div in a shadow root")
            << QStringLiteral("({ active: { tagName: 'GR-APP', shadowRoot: {\n"
                              "    activeElement: { tagName: 'DIV' } } } })") << 1 << 1;
        QTest::newRow("target named by the composed path")
            << QStringLiteral("({ active: { tagName: 'GR-APP' },\n"
                              "   path: [ { tagName: 'INPUT' } ] })") << 0 << 0;
        QTest::newRow("input behind a closed root")
            << QStringLiteral("({ active: { tagName: 'GR-APP' },\n"
                              "   path: [ { tagName: 'GR-APP' } ] })") << 1 << 1;
        QTest::newRow("path without an element")
            << QStringLiteral("({ active: { tagName: 'BODY' }, path: [ {} ] })") << 1 << 1;
    }

    void theInputBridgeSeesTheCaretThroughAShadowRoot(){
        QFETCH(QString, focus);
        QFETCH(int, reported);
        QFETCH(int, prevented);

        QJSEngine engine;
        const QString script =
            View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>());

        const QString harness = QStringLiteral(
            "(function(focus){\n"
            "  var window, document;\n"
            "  var out = { reported: 0, prevented: 0 };\n"
            "  var handler = null;\n"
            "  document = { activeElement: focus.active,\n"
            "               addEventListener: function(t, f){\n"
            "                   if(t === 'keydown') handler = f; } };\n"
            "  var timers = [];\n"
            "  window = { chrome: { webview: {\n"
            "                 postMessage: function(m){ out.reported++; } } },\n"
            "             setTimeout: function(f){ timers.push(f); } };\n"
            "  window.top = window;\n"
            "%1\n"
            "  var e = { keyCode: 81, shiftKey: false, repeat: false,\n"
            "            isTrusted: true, defaultPrevented: false,\n"
            "            isComposing: false, ctrlKey: false,\n"
            "            altKey: false, metaKey: false,\n"
            "            preventDefault: function(){ out.prevented++; e.defaultPrevented = true; } };\n"
            "  if(focus.path) e.composedPath = function(){ return focus.path; };\n"
            "  handler(e);\n"
            "  if(focus.taken) e.defaultPrevented = true;\n"
            "  while(timers.length) timers.shift()();\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue arg = engine.evaluate(focus);
        QVERIFY2(!arg.isError(),
                 qPrintable(arg.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call(QJSValueList() << arg);
        QVERIFY2(!out.isError(),
                 qPrintable(out.property(QStringLiteral("message")).toString()));
        QCOMPARE(out.property(QStringLiteral("reported")).toInt(), reported);
        QCOMPARE(out.property(QStringLiteral("prevented")).toInt(), prevented);
    }

    void thePageCannotRenameARealKeystroke_data(){
        QTest::addColumn<QString>("tamper");
        QTest::addColumn<int>("code");
        QTest::addColumn<bool>("ctrl");
        QTest::addColumn<QString>("focus");
        QTest::addColumn<int>("reported");

        const QString none = QStringLiteral("function(w, e){}");
        QTest::newRow("untouched") << none << 81 << false << QStringLiteral("div") << 81;
        QTest::newRow("an unbound key, untouched") << none << 70 << false << QStringLiteral("div") << 0;
        QTest::newRow("a letter typed into a box, untouched") << none << 81 << false << QStringLiteral("text") << 0;
        QTest::newRow("the keyCode getter replaced")
            << QStringLiteral("function(w, e){ Object.defineProperty(w.KeyboardEvent.prototype, 'keyCode',\n"
                              "    { get: function(){ return 87; }, configurable: true }); }")
            << 81 << false << QStringLiteral("div") << 81;
        QTest::newRow("a keyCode put on the event")
            << QStringLiteral("function(w, e){ Object.defineProperty(e, 'keyCode', { value: 87 }); }")
            << 81 << false << QStringLiteral("div") << 81;
        QTest::newRow("an unbound key dressed as a bound one")
            << QStringLiteral("function(w, e){ Object.defineProperty(w.KeyboardEvent.prototype, 'keyCode',\n"
                              "    { get: function(){ return 81; }, configurable: true }); }")
            << 70 << false << QStringLiteral("div") << 0;
        QTest::newRow("a code claimed on Object.prototype")
            << QStringLiteral("function(w, e){ Object.prototype[70] = 1; }")
            << 70 << false << QStringLiteral("div") << 0;
        QTest::newRow("Ctrl hidden by its getter")
            << QStringLiteral("function(w, e){ Object.defineProperty(w.KeyboardEvent.prototype, 'ctrlKey',\n"
                              "    { get: function(){ return false; }, configurable: true }); }")
            << 81 << true << QStringLiteral("div") << 0;
        QTest::newRow("Shift claimed by its getter")
            << QStringLiteral("function(w, e){ Object.defineProperty(w.KeyboardEvent.prototype, 'shiftKey',\n"
                              "    { get: function(){ return true; }, configurable: true }); }")
            << 81 << false << QStringLiteral("div") << 81;
        QTest::newRow("the box's type made a button")
            << QStringLiteral("function(w, e){ Object.defineProperty(w.HTMLInputElement.prototype, 'type',\n"
                              "    { get: function(){ return 'button'; }, configurable: true }); }")
            << 81 << false << QStringLiteral("text") << 0;
        QTest::newRow("the box's tag made a div")
            << QStringLiteral("function(w, e){ Object.defineProperty(w.Element.prototype, 'tagName',\n"
                              "    { get: function(){ return 'DIV'; }, configurable: true }); }")
            << 81 << false << QStringLiteral("text") << 0;
        QTest::newRow("Reflect.apply and postMessage replaced")
            << QStringLiteral("function(w, e){ Reflect.apply = function(){ return undefined; };\n"
                              "    w.chrome.webview.postMessage = function(){}; }")
            << 81 << false << QStringLiteral("div") << 81;
    }

    void thePageCannotRenameARealKeystroke(){
        QFETCH(QString, tamper);
        QFETCH(int, code);
        QFETCH(bool, ctrl);
        QFETCH(QString, focus);
        QFETCH(int, reported);

        QJSEngine engine;
        const QString script =
            View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>());

        const QString harness = QStringLiteral(
            "(function(tamper, code, ctrl, focus){\n"
            "  var out = { reported: 0, code: 0, shift: false };\n"
            "  var slots = new WeakMap();\n"
            "  var make = function(proto, fields){\n"
            "      var o = Object.create(proto); slots.set(o, fields); return o; };\n"
            "  var define = function(type, names){\n"
            "      names.forEach(function(n){\n"
            "          Object.defineProperty(type.prototype, n, { configurable: true,\n"
            "              get: function(){ var f = slots.get(this);\n"
            "                  if(!f) throw new TypeError('Illegal invocation');\n"
            "                  return f[n]; } }); }); };\n"
            "  var Event = function(){}, KeyboardEvent = function(){};\n"
            "  KeyboardEvent.prototype = Object.create(Event.prototype);\n"
            "  define(KeyboardEvent, ['keyCode', 'shiftKey', 'ctrlKey', 'altKey',\n"
            "                         'metaKey', 'repeat', 'isComposing']);\n"
            "  define(Event, ['defaultPrevented']);\n"
            "  Event.prototype.composedPath = function(){ return []; };\n"
            "  Event.prototype.preventDefault = function(){ slots.get(this).defaultPrevented = true; };\n"
            "  var Element = function(){}, HTMLElement = function(){}, HTMLInputElement = function(){};\n"
            "  HTMLElement.prototype = Object.create(Element.prototype);\n"
            "  HTMLInputElement.prototype = Object.create(HTMLElement.prototype);\n"
            "  define(Element, ['tagName', 'shadowRoot']);\n"
            "  define(HTMLElement, ['isContentEditable']);\n"
            "  define(HTMLInputElement, ['type']);\n"
            "  var Document = function(){}, ShadowRoot = function(){};\n"
            "  define(Document, ['activeElement']);\n"
            "  define(ShadowRoot, ['activeElement']);\n"
            "  var el = focus === 'text'\n"
            "      ? make(HTMLInputElement.prototype, { tagName: 'INPUT', type: 'text',\n"
            "                                           isContentEditable: false, shadowRoot: null })\n"
            "      : make(HTMLElement.prototype, { tagName: 'DIV', isContentEditable: false,\n"
            "                                      shadowRoot: null });\n"
            "  var handler = null, timers = [];\n"
            "  var document = make(Document.prototype, { activeElement: el });\n"
            "  document.addEventListener = function(t, f){ if(t === 'keydown') handler = f; };\n"
            "  var window = {\n"
            "      chrome: { webview: { postMessage: function(m){\n"
            "          if(m.kind !== 'key') return;\n"
            "          out.reported++; out.code = m.code; out.shift = m.shift; } } },\n"
            "      setTimeout: function(f){ timers.push(f); },\n"
            "      Event: Event, KeyboardEvent: KeyboardEvent, Element: Element,\n"
            "      HTMLElement: HTMLElement, HTMLInputElement: HTMLInputElement,\n"
            "      Document: Document, ShadowRoot: ShadowRoot };\n"
            "  window.top = window;\n"
            "%1\n"
            "  var e = make(KeyboardEvent.prototype, { keyCode: code, shiftKey: false,\n"
            "      ctrlKey: ctrl, altKey: false, metaKey: false, repeat: false,\n"
            "      isComposing: false, defaultPrevented: false });\n"
            "  Object.defineProperty(e, 'isTrusted', { value: true });\n"
            "  tamper(window, e);\n"
            "  handler(e);\n"
            "  while(timers.length) timers.shift()();\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue page = engine.evaluate(QStringLiteral("(") + tamper + QStringLiteral(")"));
        QVERIFY2(!page.isError(),
                 qPrintable(page.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call(QJSValueList() << page << code << ctrl << focus);
        QVERIFY2(!out.isError(),
                 qPrintable(out.property(QStringLiteral("message")).toString()));
        QCOMPARE(out.property(QStringLiteral("reported")).toInt(), reported ? 1 : 0);
        if(reported){
            QCOMPARE(out.property(QStringLiteral("code")).toInt(), reported);
            QCOMPARE(out.property(QStringLiteral("shift")).toBool(), false);
        }
    }

    void theBridgesOutliveTheHiddenWebview(){
        QJSEngine engine;
        const QString script =
            View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>())
            + View::EdgeScrollReportJsCode()
            + View::EdgeHideWebViewJsCode();

        const QString harness = QStringLiteral(
            "(function(){\n"
            "  var window, document, location;\n"
            "  var out = { keys: 0, scrolls: 0 };\n"
            "  var keydown = null, scroll = null;\n"
            "  var de = { scrollWidth: 800, scrollHeight: 2000 };\n"
            "  document = { activeElement: null, documentElement: de, body: null,\n"
            "               addEventListener: function(t, f){\n"
            "                   if(t === 'keydown') keydown = f; } };\n"
            "  location = { href: 'https://a/' };\n"
            "  window = { chrome: { webview: {\n"
            "                 postMessage: function(m){\n"
            "                     if(m.kind === 'key') out.keys++;\n"
            "                     if(m.kind === 'scroll') out.scrolls++; } } },\n"
            "             pageXOffset: 0, pageYOffset: 0,\n"
            "             innerWidth: 800, innerHeight: 600,\n"
            "             addEventListener: function(t, f){\n"
            "                 if(t === 'scroll') scroll = f; } };\n"
            "  window.top = window;\n"
            "  var requestAnimationFrame = function(f){ f(); };\n"
            "  var setInterval = function(){};\n"
            "%1\n"
            "  out.hidden = (window.chrome.webview === undefined);\n"
            "  keydown({ keyCode: 81, shiftKey: false, repeat: false,\n"
            "            isTrusted: true,\n"
            "            isComposing: false, ctrlKey: false,\n"
            "            altKey: false, metaKey: false,\n"
            "            preventDefault: function(){} });\n"
            "  scroll();\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call();
        QVERIFY2(!out.isError(),
                 qPrintable(out.property(QStringLiteral("message")).toString()));
        QVERIFY(out.property(QStringLiteral("hidden")).toBool());
        QCOMPARE(out.property(QStringLiteral("keys")).toInt(), 1);
        QCOMPARE(out.property(QStringLiteral("scrolls")).toInt(), 1);
    }

    void thePageCannotReadOrRewriteAReport(){
#ifndef EDGEWEBVIEW
        QSKIP("the reports are read by 'EdgeMessage', which this build has not.");
#else
        QJSEngine engine;
        const QString script =
            View::EdgeInputBridgeJsCode(QList<int>() << 27 << 81, QList<int>())
            + View::EdgeScrollReportJsCode();

        const QString harness = QStringLiteral(
            "(function(){\n"
            "  var out = { sent: [], seen: 0 };\n"
            "  var keydown = null, scroll = null, timers = [];\n"
            "  var de = { scrollWidth: 800, scrollHeight: 2000 };\n"
            "  var document = { activeElement: null, documentElement: de, body: null,\n"
            "      addEventListener: function(t, f){ if(t === 'keydown') keydown = f; } };\n"
            "  var location = { href: 'https://a/' };\n"
            "  var stringify = JSON.stringify;\n"
            "  var wv = { postMessage: function(m){ out.sent.push(stringify(m)); } };\n"
            "  var window = { chrome: { webview: wv },\n"
            "      pageXOffset: 0, pageYOffset: 0, innerWidth: 800, innerHeight: 600,\n"
            "      setTimeout: function(f){ timers.push(f); },\n"
            "      addEventListener: function(t, f){ if(t === 'scroll') scroll = f; } };\n"
            "  window.top = window;\n"
            "  var requestAnimationFrame = function(f){ f(); };\n"
            "  var setInterval = function(){};\n"
            "%1\n"
            "  var key = function(code, tag){\n"
            "      document.activeElement = { tagName: tag };\n"
            "      keydown({ keyCode: code, shiftKey: false, repeat: false, isTrusted: true,\n"
            "                isComposing: false, ctrlKey: false, altKey: false, metaKey: false,\n"
            "                preventDefault: function(){} }); };\n"
            "  var apply = Reflect.apply;\n"
            "  Object.prototype.toJSON = function(){ out.seen++; return { kind: 'forged' }; };\n"
            "  Reflect.apply = function(){ out.seen++; };\n"
            "  wv.postMessage = function(){ out.seen++; };\n"
            "  try {\n"
            "      key(81, 'BODY'); key(81, 'BUTTON'); key(27, 'BODY');\n"
            "      while(timers.length) timers.shift()();\n"
            "      window.print(); scroll();\n"
            "  } finally { delete Object.prototype.toJSON; Reflect.apply = apply; }\n"
            "  out.sent = out.sent.join('\\n');\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call();
        QVERIFY2(!out.isError(),
                 qPrintable(out.property(QStringLiteral("message")).toString()));
        const QString token = Application::EdgeEventToken();
        QStringList read;
        foreach(const QString &json, out.property(QStringLiteral("sent")).toString().split(QLatin1Char('\n'))){
            const EdgeMessage message = EdgeMessage::Parse(json, token);
            switch(message.GetKind()){
            case EdgeMessage::Kind::Key:
                read << QStringLiteral("key %1 %2").arg(message.GetCode()).arg(message.GetShift()); break;
            case EdgeMessage::Kind::Print:
                read << QStringLiteral("print"); break;
            case EdgeMessage::Kind::Scroll:
                read << QStringLiteral("scroll %1x%2").arg(message.GetContentsSize().width())
                                                      .arg(message.GetContentsSize().height()); break;
            default:
                read << QStringLiteral("refused ") + json; break;
            }
        }
        QCOMPARE(read.join(QLatin1Char(',')),
                 QStringLiteral("key 81 0,key 81 0,key 27 0,print,scroll 800x2000"));
        QCOMPARE(out.property(QStringLiteral("seen")).toInt(), 0);

        const QString tag = View::EdgeBridgeTag();
        QCOMPARE(script.count(tag), 2);
        const QString scroll = View::EdgeScrollReportJsCode();
        QVERIFY(scroll.indexOf(tag) >= 0);
        QVERIFY(scroll.lastIndexOf(tag) < scroll.indexOf(QStringLiteral("function report()")));
#endif
    }

    void theScrollReporterRepeatsItselfWhenTheUrlMoves(){
        QJSEngine engine;
        const QString script = View::EdgeScrollReportJsCode();

        const QString harness = QStringLiteral(
            "(function(){\n"
            "  var window, document, location;\n"
            "  var out = { posted: 0 };\n"
            "  var scroll = null;\n"
            "  var de = { scrollWidth: 800, scrollHeight: 2000 };\n"
            "  document = { documentElement: de, body: null,\n"
            "               addEventListener: function(){} };\n"
            "  location = { href: 'https://a/?q=1' };\n"
            "  window = { chrome: { webview: {\n"
            "                 postMessage: function(m){ out.posted++; } } },\n"
            "             pageXOffset: 0, pageYOffset: 100,\n"
            "             innerWidth: 800, innerHeight: 600,\n"
            "             addEventListener: function(t, f){\n"
            "                 if(t === 'scroll') scroll = f; } };\n"
            "  window.top = window;\n"
            "  var requestAnimationFrame = function(f){ f(); };\n"
            "  var setInterval = function(){};\n"
            "%1\n"
            "  scroll();\n"
            "  out.first = out.posted;\n"
            "  scroll();\n"
            "  out.unchanged = out.posted;\n"
            "  location.href = 'https://a/?q=2';\n"
            "  scroll();\n"
            "  out.moved = out.posted;\n"
            "  window.pageYOffset = 200;\n"
            "  scroll();\n"
            "  out.scrolled = out.posted;\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call();
        QVERIFY2(!out.isError(),
                 qPrintable(out.property(QStringLiteral("message")).toString()));
        QCOMPARE(out.property(QStringLiteral("first")).toInt(), 1);
        QCOMPARE(out.property(QStringLiteral("unchanged")).toInt(), 1);
        QCOMPARE(out.property(QStringLiteral("moved")).toInt(), 2);
        QCOMPARE(out.property(QStringLiteral("scrolled")).toInt(), 3);
    }
#endif

    void theHostsScrollsLandAtOnce(){
        const QString fixture = QStringLiteral(R"JS(
(function(){
    var calls = [];
    function scrollTo(o){ calls.push(o); }
    var document = {
        documentElement: { scrollWidth: 2000, clientWidth: 1000,
                           scrollHeight: 5000, clientHeight: 1000 },
        body: { scrollWidth: 0, clientWidth: 0, scrollHeight: 0, clientHeight: 0 }
    };
    %1
    %2
    return calls;
})()
)JS").arg(View::SetScrollValuePointJsCode(QPoint(30, 40)),
          View::SetScrollRatioPointJsCode(QPointF(0.5, 0.25)));
        QJSEngine engine;
        const QJSValue result = engine.evaluate(fixture);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        const QVariantList calls = result.toVariant().toList();
        QCOMPARE(calls.size(), 2);
        const QVariantMap value = calls.at(0).toMap(), ratio = calls.at(1).toMap();
        QCOMPARE(value.value(QStringLiteral("left")).toInt(), 30);
        QCOMPARE(value.value(QStringLiteral("top")).toInt(), 40);
        QCOMPARE(ratio.value(QStringLiteral("left")).toInt(), 500);
        QCOMPARE(ratio.value(QStringLiteral("top")).toInt(), 1000);
        for(const QVariant &call : calls)
            QCOMPARE(call.toMap().value(QStringLiteral("behavior")).toString(),
                     QStringLiteral("instant"));
    }

    void noPlaceholderSurvives(){
        static const QRegularExpression placeholder
            (QStringLiteral("%[1-9][0-9]*"));
        foreach(const NamedScript &helper, Helpers()){
            const QRegularExpressionMatch match =
                placeholder.match(helper.second);
            QVERIFY2(!match.hasMatch(),
                     qPrintable(helper.first + QStringLiteral(" left ") +
                                match.captured()));
        }
    }

    void textReachesTheElement_data(){
        QTest::addColumn<QString>("value");

        QTest::newRow("plain")           << QStringLiteral("hello");
        QTest::newRow("quote")           << QStringLiteral("a\"b");
        QTest::newRow("tab")             << QStringLiteral("a\tb");
        QTest::newRow("placeholder")     << QStringLiteral("a%1b%2c");
        QTest::newRow("script close")    << QStringLiteral("a</script>b");
        QTest::newRow("japanese")        << QStringLiteral("あいう");

        QTest::newRow("backslash")       << QStringLiteral("a\\b");
        QTest::newRow("trailing back")   << QStringLiteral("a\\");
        QTest::newRow("escaped quote")   << QStringLiteral("a\\\"b");
        QTest::newRow("newline")         << QStringLiteral("a\nb");
        QTest::newRow("carriage return") << QStringLiteral("a\rb");
        QTest::newRow("two urls")        << QStringLiteral("http://a/\nhttp://b/");
        QTest::newRow("line separator")
            << (QString(QChar(0x2028)) + QStringLiteral("b"));
        QTest::newRow("para separator")
            << (QString(QChar(0x2029)) + QStringLiteral("b"));
        QTest::newRow("nul")     << (QString(QChar(0x0000)) + QStringLiteral("b"));
        QTest::newRow("c0 low")  << (QString(QChar(0x0001)) + QStringLiteral("b"));
        QTest::newRow("c0 high") << (QString(QChar(0x001F)) + QStringLiteral("b"));
        QTest::newRow("backspace")   << QStringLiteral("a\bb");
        QTest::newRow("form feed")   << QStringLiteral("a\fb");
    }

    void textReachesTheElement(){
        QFETCH(QString, value);

        QJSEngine engine;
        engine.evaluate(QStringLiteral(
            "var given = null;\n"
            "var asked = [];\n"
            "var elem = { setAttribute: function(name, v){ given = v;},\n"
            "             focus: function(){}, contentDocument: null };\n"
            "var document = { evaluate: function(xpath){\n"
            "    asked.push(xpath);\n"
            "    return { snapshotItem: function(){ return elem;}};\n"
            "}};\n"
            "elem.contentDocument = document;\n"));

        const QJSValue result = engine.evaluate
            (View::SetTextValueJsCode(QStringLiteral("//a[1],//b[2]"), value));

        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QCOMPARE(engine.globalObject().property(QStringLiteral("given")).toString(),
                 value);

        const QJSValue asked = engine.globalObject().property(QStringLiteral("asked"));
        QCOMPARE(asked.property(QStringLiteral("length")).toInt(), 2);
        QCOMPARE(asked.property(0).toString(), QStringLiteral("//a[1]"));
        QCOMPARE(asked.property(1).toString(), QStringLiteral("//b[2]"));
    }

    static QString ShadowTree(){
        return QStringLiteral(
            "var asked = [];\n"
            "var descendants = function(n){\n"
            "    var out = [];\n"
            "    var visit = function(m){\n"
            "        for(var i = 0; i < m.childNodes.length; i++){\n"
            "            out.push(m.childNodes[i]);\n"
            "            visit(m.childNodes[i]);\n"
            "        }\n"
            "    };\n"
            "    visit(n);\n"
            "    return out;\n"
            "};\n"
            "var selectAll = function(n){\n"
            "    return function(sel){\n"
            "        return descendants(n).filter(function(d){\n"
            "            return sel == '*' || d.tagName.toLowerCase() == sel; });\n"
            "    };\n"
            "};\n"
            "var node = function(tag, kids){\n"
            "    var n = { nodeType: 1, tagName: tag, childNodes: kids || [],\n"
            "              parentNode: null, shadowRoot: null, contentDocument: null };\n"
            "    for(var i = 0; i < n.childNodes.length; i++) n.childNodes[i].parentNode = n;\n"
            "    n.querySelectorAll = selectAll(n);\n"
            "    return n;\n"
            "};\n"
            "var shadow = function(host, kids){\n"
            "    var root = { nodeType: 11, host: host, childNodes: kids, parentNode: null };\n"
            "    for(var i = 0; i < kids.length; i++) kids[i].parentNode = root;\n"
            "    root.querySelectorAll = selectAll(root);\n"
            "    host.shadowRoot = root;\n"
            "    return root;\n"
            "};\n"
            "var input = node('INPUT');\n"
            "var innerA = node('A');\n"
            "var svgA = node('a');\n"
            "var bar = node('GR-SEARCH-BAR');\n"
            "shadow(bar, [node('DIV'), node('DIV', [input, innerA, svgA])]);\n"
            "var shadowA = node('A');\n"
            "var inputInFrame = node('INPUT');\n"
            "var innerHtml = node('HTML', [node('BODY', [inputInFrame])]);\n"
            "var innerDoc = { nodeType: 9, childNodes: [innerHtml],\n"
            "                 evaluate: function(xpath){\n"
            "                     asked.push('inner:' + xpath);\n"
            "                     var found = xpath == '//html/body/input' ? inputInFrame : null;\n"
            "                     return { snapshotItem: function(){ return found; } };\n"
            "                 } };\n"
            "innerHtml.parentNode = innerDoc;\n"
            "innerDoc.querySelectorAll = selectAll(innerDoc);\n"
            "var innerFrame = node('IFRAME');\n"
            "innerFrame.contentDocument = innerDoc;\n"
            "innerDoc.defaultView = { frameElement: innerFrame };\n"
            "var app = node('GR-APP');\n"
            "shadow(app, [node('DIV', [shadowA]), node('DIV', [bar]),\n"
            "             node('DIV', [innerFrame, node('iframe')])]);\n"
            "var lowerApp = node('gr-app');\n"
            "var plain = node('A');\n"
            "var plainSvgA = node('a');\n"
            "var frameInput = node('INPUT');\n"
            "var frameApp = node('GR-APP');\n"
            "shadow(frameApp, [node('DIV', [frameInput])]);\n"
            "var frameHtml = node('HTML', [node('BODY', [frameApp])]);\n"
            "var frameDoc = { nodeType: 9, childNodes: [frameHtml],\n"
            "                 evaluate: function(xpath){\n"
            "                     asked.push('frame:' + xpath);\n"
            "                     var found = xpath == '//html/body/gr-app' ? frameApp : null;\n"
            "                     return { snapshotItem: function(){ return found; } };\n"
            "                 } };\n"
            "frameHtml.parentNode = frameDoc;\n"
            "frameDoc.querySelectorAll = selectAll(frameDoc);\n"
            "var frame = node('IFRAME');\n"
            "frame.contentDocument = frameDoc;\n"
            "frameDoc.defaultView = { frameElement: frame };\n"
            "var blind = node('IFRAME');\n"
            "var body = node('BODY', [plain, plainSvgA, app, lowerApp, frame, blind]);\n"
            "var html = node('HTML', [body]);\n"
            "var document = { nodeType: 9, childNodes: [html],\n"
            "                 evaluate: function(xpath){\n"
            "                     asked.push(xpath);\n"
            "                     var found = xpath == '//html/body/gr-app' ? app :\n"
            "                                 xpath == '//html/body/a' ? plain :\n"
            "                                 xpath == '//html/body/iframe[1]' ? frame :\n"
            "                                 xpath == '//html/body/iframe[2]' ? blind : null;\n"
            "                     return { snapshotItem: function(){ return found; } };\n"
            "                 } };\n"
            "html.parentNode = document;\n"
            "document.querySelectorAll = selectAll(document);\n");
    }

    void anElementPathCrossesShadowRoots(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(ShadowTree() + View::ElementPathJsCode());
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(plain)")).toString(),
                 QStringLiteral("//html/body/a"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(shadowA)")).toString(),
                 QStringLiteral("//html/body/gr-app|div[1]/a"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(inputInFrame)")).toString(),
                 QStringLiteral("//html/body/gr-app|div[3]/iframe[1],//html/body/input"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(input)")).toString(),
                 QStringLiteral("//html/body/gr-app|div[2]/gr-search-bar|div[2]/input"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(innerA)")).toString(),
                 QStringLiteral("//html/body/gr-app|div[2]/gr-search-bar|div[2]/a[1]"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(svgA)")).toString(),
                 QStringLiteral("//html/body/gr-app|div[2]/gr-search-bar|div[2]/a[2]"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(plainSvgA)")).toString(),
                 QStringLiteral("//html/body/a"));
        QCOMPARE(engine.evaluate(QStringLiteral("elementPath(frameInput)")).toString(),
                 QStringLiteral("//html/body/iframe[1],//html/body/gr-app|div/input"));
    }

    void aPathIntoAShadowRootResolvesToItsElement(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate
            (ShadowTree() + View::ElementPathJsCode() + View::ResolveElementPathJsCode());
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath('//html/body/a').elem === plain")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath('//html/body/gr-app|div[2]/gr-search-bar|div[2]/input')"
            ".elem === input")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath(elementPath(input)).elem === input")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath(elementPath(shadowA)).elem === shadowA")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath('//html/body/gr-app|div[3]/input').elem === null")).toBool());
        QCOMPARE(engine.evaluate(QStringLiteral("asked.join(' ')")).toString(),
                 QStringLiteral("//html/body/a //html/body/gr-app //html/body/gr-app "
                                "//html/body/gr-app //html/body/gr-app"));

        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath(elementPath(innerA)).elem === innerA")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral(
            "resolveElementPath(elementPath(svgA)).elem === svgA")).toBool());

        QVERIFY(engine.evaluate(QStringLiteral(
            "asked = [];\n"
            "var r = resolveElementPath(elementPath(frameInput));\n"
            "r.elem === frameInput && r.doc === frameDoc")).toBool());
        QCOMPARE(engine.evaluate(QStringLiteral("asked.join(' ')")).toString(),
                 QStringLiteral("//html/body/iframe[1] frame://html/body/gr-app"));
        QVERIFY(engine.evaluate(QStringLiteral(
            "asked = [];\n"
            "var r2 = resolveElementPath(elementPath(inputInFrame));\n"
            "r2.elem === inputInFrame && r2.doc === innerDoc")).toBool());
        QCOMPARE(engine.evaluate(QStringLiteral("asked.join(' ')")).toString(),
                 QStringLiteral("//html/body/gr-app inner://html/body/input"));
        QVERIFY(engine.evaluate(QStringLiteral(
            "asked = [];\n"
            "resolveElementPath('//html/body/iframe[2],//html/body/a').elem === null")).toBool());
        QCOMPARE(engine.evaluate(QStringLiteral("asked.join(' ')")).toString(),
                 QStringLiteral("//html/body/iframe[2]"));
    }

    void aFiredClickLeavesTheShadowTree(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "var init = null, dispatched = null;\n"
            "var MouseEvent = function(type, i){ init = i; this.type = type; };\n"
            "var elem = { contentDocument: null,\n"
            "             dispatchEvent: function(e){ dispatched = e; } };\n"
            "var document = { defaultView: {}, evaluate: function(){\n"
            "    return { snapshotItem: function(){ return elem; } }; } };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        const QJSValue result = engine.evaluate
            (View::FireClickEventJsCode(QStringLiteral("//a[1]"), QPoint(3, 4)));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));

        QVERIFY(engine.evaluate(QStringLiteral("dispatched !== null && dispatched.type == 'click'")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("init.composed === true")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("init.bubbles === true")).toBool());
        QCOMPARE(engine.evaluate(QStringLiteral("init.clientX")).toInt(), 3);
        QCOMPARE(engine.evaluate(QStringLiteral("init.clientY")).toInt(), 4);
    }

    void theHitTestFindsAPlayerUnderItsCover(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "var top = {}, devicePixelRatio = 1;\n"
            "var location = { protocol: 'https:', hostname: 'example.com', port: '' };\n"
            "function el(tag, parent, extra){\n"
            "    var e = { tagName: tag, nodeType: 1, parentNode: parent, childNodes: [],\n"
            "              getBoundingClientRect: function(){ return { left: 0, top: 0, width: 9, height: 9 }; },\n"
            "              getClientRects: function(){ return []; },\n"
            "              getAttribute: function(){ return null; } };\n"
            "    for(var k in extra) e[k] = extra[k];\n"
            "    if(parent) parent.childNodes.push(e);\n"
            "    return e;\n"
            "}\n"
            "var document = { nodeType: 9, childNodes: [], defaultView: top,\n"
            "    documentElement: { scrollLeft: 0, scrollTop: 0 }, body: {},\n"
            "    getElementsByTagName: function(){ return []; } };\n"
            "var box = el('DIV', document, { ownerDocument: document });\n"
            "var video = el('VIDEO', box, { ownerDocument: document, src: '', currentSrc: 'https://example.com/v.mp4' });\n"
            "var cover = el('DIV', box, { ownerDocument: document });\n"
            "var image = el('IMG', box, { ownerDocument: document, src: 'https://example.com/i.png' });\n"
            "var hit = cover, stack = [cover, video, box];\n"
            "document.elementFromPoint = function(){ return hit; };\n"
            "document.elementsFromPoint = function(){ return stack; };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QJSValue data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY2(!data.isError(), qPrintable(data.toString()));
        QCOMPARE(data.property(QStringLiteral("imageUrl")).toString(), QStringLiteral("https://example.com/v.mp4"));
        QVERIFY(data.property(QStringLiteral("isMedia")).toBool());
        QCOMPARE(data.property(QStringLiteral("tagName")).toString(), QStringLiteral("DIV"));

        engine.evaluate(QStringLiteral("stack = [cover, box];"));
        data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY(data.property(QStringLiteral("imageUrl")).isUndefined());
        QVERIFY(!data.property(QStringLiteral("isMedia")).toBool());

        engine.evaluate(QStringLiteral("hit = image; stack = [image, video];"));
        data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QCOMPARE(data.property(QStringLiteral("imageUrl")).toString(), QStringLiteral("https://example.com/i.png"));
        QVERIFY(!data.property(QStringLiteral("isMedia")).toBool());
    }

    void theMediaTogglesTakeThePlayerUnderTheMenu(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "function rect(w, h){ return function(){ return { width: w, height: h }; }; }\n"
            "var small = { tagName: 'VIDEO', paused: true, muted: false, loop: false,\n"
            "              getBoundingClientRect: rect(10, 10) };\n"
            "var large = { tagName: 'VIDEO', paused: true, muted: false, loop: false,\n"
            "              getBoundingClientRect: rect(100, 100) };\n"
            "var cover = { tagName: 'DIV' };\n"
            "var asked = null;\n"
            "var document = {\n"
            "    querySelectorAll: function(){ return [small, large]; },\n"
            "    elementsFromPoint: function(x, y){ asked = [x, y];\n"
            "        return x == 3 ? [cover, small] : [cover]; } };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QJSValue result = engine.evaluate(View::ToggleMediaLoopJsCode(QPoint(3, 4)));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QVERIFY(engine.evaluate(QStringLiteral("small.loop && !large.loop")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("asked[0] == 3 && asked[1] == 4")).toBool());
        engine.evaluate(View::ToggleMediaLoopJsCode(QPoint(5, 5)));
        QVERIFY(engine.evaluate(QStringLiteral("large.loop")).toBool());
        engine.evaluate(QStringLiteral("asked = null;"));
        engine.evaluate(View::ToggleMediaControlsJsCode());
        QVERIFY(engine.evaluate(QStringLiteral("asked === null && large.controls === true")).toBool());

        QVERIFY(engine.evaluate(View::ToggleMediaMuteAtJsCode(QPoint(3, 4))).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("small.muted && !large.muted")).toBool());
        QVERIFY(!engine.evaluate(View::ToggleMediaMuteAtJsCode(QPoint(5, 5))).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("!large.muted")).toBool());
    }

    void thePlayerInAFrameOrAComponentIsTheOneThere(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "function rect(l, t, w, h){ return function(){ return { left: l, top: t, width: w, height: h }; }; }\n"
            "var outer = { tagName: 'VIDEO', paused: true, loop: false, currentSrc: 'https://example.com/o.mp4',\n"
            "              getBoundingClientRect: rect(0, 0, 100, 100) };\n"
            "var inner = { tagName: 'VIDEO', paused: true, loop: false, currentSrc: 'https://example.com/i.mp4',\n"
            "              outerHTML: '<video>', getBoundingClientRect: rect(0, 0, 10, 10) };\n"
            "var cover = { tagName: 'DIV' };\n"
            "var shadow = { elementsFromPoint: function(x, y){ return [cover, inner, host]; } };\n"
            "var host = { tagName: 'X-PLAYER', shadowRoot: shadow };\n"
            "var asked = null;\n"
            "var frameDocument = { elementsFromPoint: function(x, y){ asked = [x, y]; return [inner]; } };\n"
            "var frame = { tagName: 'IFRAME', contentDocument: frameDocument, getBoundingClientRect: rect(20, 30, 50, 50),\n"
            "              clientLeft: 2, clientTop: 3 };\n"
            "var stack = [host];\n"
            "var document = {\n"
            "    querySelectorAll: function(){ return [outer]; },\n"
            "    elementsFromPoint: function(){ return stack; } };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QJSValue result = engine.evaluate(View::ToggleMediaLoopJsCode(QPoint(3, 4)));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
        QVERIFY(engine.evaluate(QStringLiteral("inner.loop && !outer.loop")).toBool());

        engine.evaluate(QStringLiteral("inner.loop = false; stack = [frame];"));
        engine.evaluate(View::ToggleMediaLoopJsCode(QPoint(25, 35)));
        QVERIFY(engine.evaluate(QStringLiteral("inner.loop && !outer.loop")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("asked[0] == 3 && asked[1] == 2")).toBool());

        engine.evaluate(QStringLiteral(
            "inner.loop = false;\n"
            "Object.defineProperty(frame, 'contentDocument', { get: function(){ throw new Error('origin'); } });"));
        engine.evaluate(View::ToggleMediaLoopJsCode(QPoint(25, 35)));
        QVERIFY(engine.evaluate(QStringLiteral("!inner.loop && outer.loop")).toBool());

        const QJSValue page = engine.evaluate(QStringLiteral(
            "var top = {}, devicePixelRatio = 1;\n"
            "var location = { protocol: 'https:', hostname: 'example.com', port: '' };\n"
            "host.ownerDocument = document; host.parentNode = document; host.childNodes = [];\n"
            "host.nodeType = 1; host.getAttribute = function(){ return null; };\n"
            "host.getBoundingClientRect = rect(0, 0, 9, 9); host.getClientRects = function(){ return []; };\n"
            "document.nodeType = 9; document.childNodes = [host]; document.defaultView = top;\n"
            "document.documentElement = { scrollLeft: 0, scrollTop: 0 }; document.body = {};\n"
            "document.getElementsByTagName = function(){ return []; };\n"
            "document.elementFromPoint = function(){ return host; };\n"
            "stack = [host];\n"));
        QVERIFY2(!page.isError(), qPrintable(page.toString()));
        const QJSValue data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY2(!data.isError(), qPrintable(data.toString()));
        QCOMPARE(data.property(QStringLiteral("imageUrl")).toString(), QStringLiteral("https://example.com/i.mp4"));
        QVERIFY(data.property(QStringLiteral("isMedia")).toBool());
        QCOMPARE(data.property(QStringLiteral("tagName")).toString(), QStringLiteral("X-PLAYER"));
    }

    void theLinkAndTheImageInAFrameAreTheOnesThere(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "var asked = null;\n"
            "var anchor = { href: 'https://example.com/a', parentNode: null };\n"
            "var image = { src: 'https://example.com/i.png', parentNode: null };\n"
            "var target = anchor;\n"
            "var frameDocument = { elementFromPoint: function(x, y){ asked = [x, y]; return target; } };\n"
            "var frame = { tagName: 'IFRAME', contentDocument: frameDocument, clientLeft: 2, clientTop: 3,\n"
            "              getBoundingClientRect: function(){ return { left: 20, top: 30 }; } };\n"
            "var document = { elementFromPoint: function(){ return frame; } };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QCOMPARE(engine.evaluate(View::HitLinkUrlJsCode(QPoint(25, 35))).toString(),
                 QStringLiteral("https://example.com/a"));
        QVERIFY(engine.evaluate(QStringLiteral("asked[0] == 3 && asked[1] == 2")).toBool());

        engine.evaluate(QStringLiteral("target = image; asked = null;"));
        QCOMPARE(engine.evaluate(View::HitImageUrlJsCode(QPoint(25, 35))).toString(),
                 QStringLiteral("https://example.com/i.png"));
        QVERIFY(engine.evaluate(QStringLiteral("asked[0] == 3 && asked[1] == 2")).toBool());
    }

    void theHitTestTellsTheFocusedField(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "var top = {}, devicePixelRatio = 1;\n"
            "var location = { protocol: 'https:', hostname: 'example.com', port: '' };\n"
            "function el(tag, parent, extra){\n"
            "    var e = { tagName: tag, nodeType: 1, parentNode: parent, childNodes: [],\n"
            "              getBoundingClientRect: function(){ return { left: 0, top: 0, width: 9, height: 9 }; },\n"
            "              getClientRects: function(){ return []; },\n"
            "              getAttribute: function(){ return null; } };\n"
            "    for(var k in extra) e[k] = extra[k];\n"
            "    if(parent) parent.childNodes.push(e);\n"
            "    return e;\n"
            "}\n"
            "var document = { nodeType: 9, childNodes: [], defaultView: top,\n"
            "    documentElement: { scrollLeft: 0, scrollTop: 0 }, body: {},\n"
            "    getElementsByTagName: function(){ return []; },\n"
            "    elementsFromPoint: function(){ return []; } };\n"
            "var mail = el('INPUT', null, { type: 'email' });\n"
            "var other = el('INPUT', null, { type: 'text' });\n"
            "var shadow = { activeElement: mail, elementFromPoint: function(){ return mail; },\n"
            "               elementsFromPoint: function(){ return [mail]; } };\n"
            "var host = el('X-FIELD', document, { ownerDocument: document, shadowRoot: shadow });\n"
            "document.activeElement = host;\n"
            "document.elementFromPoint = function(){ return host; };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QJSValue data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY2(!data.isError(), qPrintable(data.toString()));
        QVERIFY(data.property(QStringLiteral("isFocusedField")).toBool());
        engine.evaluate(QStringLiteral("shadow.activeElement = other;"));
        data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY(!data.property(QStringLiteral("isFocusedField")).toBool());
        engine.evaluate(QStringLiteral("shadow.activeElement = mail; mail.type = 'submit';"));
        data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY(!data.property(QStringLiteral("isFocusedField")).toBool());

        const QJSValue framed = engine.evaluate(QStringLiteral(
            "mail.type = 'email';\n"
            "var asked = null;\n"
            "var inside = { activeElement: mail,\n"
            "               elementFromPoint: function(x, y){ asked = [x, y]; return mail; } };\n"
            "var frame = el('IFRAME', null, { contentDocument: inside, clientLeft: 2, clientTop: 1,\n"
            "    getBoundingClientRect: function(){ return { left: 1, top: 1, width: 50, height: 50 }; } });\n"
            "shadow.activeElement = frame;\n"
            "shadow.elementFromPoint = function(){ return frame; };\n"));
        QVERIFY2(!framed.isError(), qPrintable(framed.toString()));
        data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY2(!data.isError(), qPrintable(data.toString()));
        QVERIFY(data.property(QStringLiteral("isFocusedField")).toBool());
        QVERIFY(engine.evaluate(QStringLiteral("asked[0] == 0 && asked[1] == 2")).toBool());
        engine.evaluate(QStringLiteral("inside.activeElement = other;"));
        data = engine.evaluate(View::HitElementJsCode(QPoint(3, 4)));
        QVERIFY(!data.property(QStringLiteral("isFocusedField")).toBool());
    }

    void theHitTestGoesIntoAFrameInsideItsBorder(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(QStringLiteral(
            "var top = {}, devicePixelRatio = 1;\n"
            "var location = { protocol: 'https:', hostname: 'example.com', port: '' };\n"
            "var asked = null;\n"
            "var inner = { nodeType: 9, childNodes: [], documentElement: {}, body: {},\n"
            "    elementsFromPoint: function(){ return []; } };\n"
            "var field = { tagName: 'TEXTAREA', nodeType: 1, parentNode: inner, childNodes: [], ownerDocument: inner,\n"
            "    getBoundingClientRect: function(){ return { left: 0, top: 0, width: 9, height: 9 }; },\n"
            "    getClientRects: function(){ return []; }, getAttribute: function(){ return null; } };\n"
            "inner.childNodes.push(field);\n"
            "inner.activeElement = field;\n"
            "inner.elementFromPoint = function(x, y){ asked = [x, y]; return field; };\n"
            "var document = { nodeType: 9, childNodes: [], defaultView: top,\n"
            "    documentElement: { scrollLeft: 0, scrollTop: 0 }, body: {},\n"
            "    getElementsByTagName: function(){ return []; } };\n"
            "var frame = { tagName: 'IFRAME', contentDocument: inner, clientLeft: 2, clientTop: 3,\n"
            "    getBoundingClientRect: function(){ return { left: 20, top: 30, width: 50, height: 50 }; } };\n"
            "inner.defaultView = { frameElement: frame, parent: top };\n"
            "document.elementFromPoint = function(){ return frame; };\n"));
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));
        const QJSValue data = engine.evaluate(View::HitElementJsCode(QPoint(25, 35)));
        QVERIFY2(!data.isError(), qPrintable(data.toString()));
        QVERIFY(engine.evaluate(QStringLiteral("asked[0] == 3 && asked[1] == 2")).toBool());
        QVERIFY(data.property(QStringLiteral("isFocusedField")).toBool());
        QCOMPARE(data.property(QStringLiteral("x")).toInt(), 22);
        QCOMPARE(data.property(QStringLiteral("y")).toInt(), 33);
    }

    void theCollectorWalksShadowRoots(){
        QJSEngine engine;
        const QJSValue setup = engine.evaluate(ShadowTree() + View::CollectElementsJsCode());
        QVERIFY2(!setup.isError(), qPrintable(setup.toString()));

        QCOMPARE(engine.evaluate(QStringLiteral(
            "document.querySelectorAll('a').length")).toInt(), 2);
        QVERIFY(engine.evaluate(QStringLiteral(
            "var concats = 0;\n"
            "var concat = Array.prototype.concat;\n"
            "Array.prototype.concat = function(){ concats++; return concat.apply(this, arguments); };\n"
            "var got = collectElements(document, 'a');\n"
            "Array.prototype.concat = concat;\n"
            "got.length == 5 && got[0] === plain && got[1] === plainSvgA &&\n"
            "got[2] === shadowA && got[3] === innerA && got[4] === svgA")).toBool());
        QCOMPARE(engine.evaluate(QStringLiteral("concats")).toInt(), 0);
    }

    void aPlaceholderInTheXpathDoesNotEatTheText(){
        QJSEngine engine;
        engine.evaluate(QStringLiteral(
            "var given = null;\n"
            "var asked = [];\n"
            "var elem = { setAttribute: function(name, v){ given = v;},\n"
            "             focus: function(){}, contentDocument: null };\n"
            "var document = { evaluate: function(xpath){\n"
            "    asked.push(xpath);\n"
            "    return { snapshotItem: function(){ return elem;}};\n"
            "}};\n"));

        const QJSValue result = engine.evaluate
            (View::SetTextValueJsCode(QStringLiteral("//input[@name=\"%2\"]"),
                                      QStringLiteral("hello")));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));

        QCOMPARE(engine.globalObject().property(QStringLiteral("given")).toString(),
                 QStringLiteral("hello"));
        QCOMPARE(engine.globalObject().property(QStringLiteral("asked"))
                 .property(0).toString(),
                 QStringLiteral("//input[@name=\"%2\"]"));
    }

    void noDropHandlerEscapesTheTextItself(){
        auto read = [](const QString &name){
            QFile file(QStringLiteral(VANILLA_SOURCE_DIR) + name);
            if(!file.open(QFile::ReadOnly | QFile::Text)) return QString();
            return QString::fromUtf8(file.readAll());
        };

        const QString view = read(QStringLiteral("/view/view.cpp"));
        const int begin = view.indexOf(QStringLiteral("void View::DropWithGestures("));
        QVERIFY(begin >= 0);
        const int end = view.indexOf(QStringLiteral("\n}\n"), begin);
        QVERIFY(end > begin);
        const QString body = view.mid(begin, end - begin);
        QVERIFY2(!body.contains(QStringLiteral("text.replace(")),
                 "the drop handler escapes the dropped text itself (A-25)");
        QVERIFY(body.contains(QStringLiteral("SetText(text)")));

        static const QStringList sources = QStringList()
            << QStringLiteral("/view/webengine/webengineview.cpp")
            << QStringLiteral("/view/webengine/quickwebengineview.cpp")
            << QStringLiteral("/view/quicknativewebview.cpp");

        foreach(const QString &name, sources){
            const QString source = read(name);
            QVERIFY2(!source.isEmpty(), qPrintable(name));
            QVERIFY2(source.contains(QStringLiteral("DropWithGestures(ev, hooks)")),
                     qPrintable(name + QStringLiteral(" does not hand its drop to 'View'")));
            QVERIFY2(!source.contains(QStringLiteral("text.replace(")),
                     qPrintable(name + QStringLiteral(" escapes the dropped "
                                                      "text itself (A-25)")));
        }
    }

    void aBindingAskedForIsInTheFragment(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text), qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());
        const int begin = source.indexOf(QStringLiteral("function categoryOfFragment() {"));
        const int end = source.indexOf(QStringLiteral("function showFindOfFragment() {"), begin);
        QVERIFY(begin >= 0);
        QVERIFY(end > begin);

        QJSEngine engine;
        engine.evaluate(QStringLiteral("var window = {location: {hash: ''}};"
                                       "var state = {categories: [{name: 'appearance'}, {name: 'input'}]};"));
        engine.evaluate(source.mid(begin, end - begin));
        const auto at = [&engine](const QString &hash, const QString &code){
            engine.evaluate(QStringLiteral("window.location.hash = '%1';").arg(hash));
            return engine.evaluate(code).toString();
        };
        QCOMPARE(at(QStringLiteral("#input"), QStringLiteral("categoryOfFragment()")), QStringLiteral("input"));
        QCOMPARE(at(QStringLiteral("#input"), QStringLiteral("findOfFragment()")), QString());
        QCOMPARE(at(QStringLiteral("#input?find=ctrl%2Bt%20page"), QStringLiteral("categoryOfFragment()")), QStringLiteral("input"));
        QCOMPARE(at(QStringLiteral("#input?find=ctrl%2Bt%20page"), QStringLiteral("findOfFragment()")), QStringLiteral("ctrl+t page"));
        QCOMPARE(at(QStringLiteral("#input?find=%"), QStringLiteral("findOfFragment()")), QString());
    }

    void anActionIsFoundByEveryWordOfWhatItIsCalled(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text), qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());
        const int begin = source.indexOf(QStringLiteral("function actionWords(query) {"));
        const int end = source.indexOf(QStringLiteral("// what is open now"), begin);
        QVERIFY(begin >= 0);
        QVERIFY(end > begin);

        QJSEngine engine;
        engine.evaluate(source.mid(begin, end - begin));
        const auto matches = [&engine](const QString &query){
            return engine.evaluate(QStringLiteral(
                "actionMatches({label: 'Indent More', name: 'Indent'}, 'Edit', actionWords('%1'))").arg(query)).toBool();
        };
        QVERIFY(matches(QString()));
        QVERIFY(matches(QStringLiteral("more")));
        QVERIFY(matches(QStringLiteral("INDENT")));
        QVERIFY(matches(QStringLiteral("edit")));
        QVERIFY(matches(QStringLiteral("more  ind")));
        QVERIFY(!matches(QStringLiteral("more zzz")));
        QVERIFY(!matches(QStringLiteral("zzz")));
    }

    void anInputIsTheSameInAnyOrderOfItsModifiers(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text), qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());
        const int begin = source.indexOf(QStringLiteral("function inputKey(input) {"));
        const int end = source.indexOf(QStringLiteral("\n}"), begin);
        QVERIFY(begin >= 0);
        QVERIFY(end > begin);
        QJSEngine engine;
        engine.evaluate(source.mid(begin, end + 2 - begin));
        const auto same = [&engine](const char *a, const char *b){
            return engine.evaluate(QStringLiteral("inputKey('%1') === inputKey('%2')")
                                   .arg(QLatin1String(a), QLatin1String(b))).toBool();
        };
        QVERIFY(same("Ctrl+Shift+Meta+X", "Meta+Ctrl+Shift+X"));
        QVERIFY(same("Shift+Ctrl++", "Ctrl+Shift++"));
        QVERIFY(same("+", "+"));
        QVERIFY(same("Shift+Ctrl+RightButton+WheelUp", "Ctrl+Shift+RightButton+WheelUp"));
        QVERIFY(same("U,D", "U,D"));
        QVERIFY(!same("Ctrl+X", "Ctrl+Shift+X"));
        QVERIFY(!same("Ctrl++", "Ctrl+Shift++"));
        QVERIFY(!same("LeftButton+RightButton", "RightButton+LeftButton"));
        QVERIFY(!same("U,D", "D,U"));
    }

    void settingsCategoryIsTheAddressFragment(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text),
                 qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());

        const int nav = source.indexOf(QStringLiteral("function buildNav()"));
        QVERIFY(nav >= 0);
        const int click = source.indexOf(QStringLiteral("button.addEventListener('click'"), nav);
        const int same = source.indexOf
            (QStringLiteral("if (window.location.hash.slice(1) === category.name) showCategory(category.name);"), click);
        const int write = source.indexOf
            (QStringLiteral("else window.location.hash = category.name;"), same);
        const int clickEnd = source.indexOf(QStringLiteral("});"), click);
        QVERIFY(click >= 0);
        QVERIFY(same > click);
        QVERIFY(write > same);
        QVERIFY(write < clickEnd);

        const int listen = source.indexOf(QStringLiteral("window.addEventListener('hashchange'"));
        const int resolve = source.indexOf(QStringLiteral("const name = categoryOfFragment();"), listen);
        const int show = source.indexOf(QStringLiteral("showCategory(name);"), resolve);
        QVERIFY(listen >= 0);
        QVERIFY(resolve > listen);
        QVERIFY(show > resolve);
        QVERIFY(source.contains(QStringLiteral("state.current = categoryOfFragment();")));

        const int begin = source.indexOf(QStringLiteral("function categoryOfFragment() {"));
        const int end = source.indexOf(QStringLiteral("\n}"), begin);
        QVERIFY(begin >= 0);
        QVERIFY(end > begin);
        const QString resolver = source.mid(begin, end + 2 - begin);
        QJSEngine engine;
        const QJSValue harness = engine.evaluate(
            QStringLiteral("(function(){ var state = { categories: [{name:'general'},{name:'network'},"
                           "{name:'hidden', hidden:true}], revealed: false };"
                           " var window = { location: { hash: '' } };\n")
            + resolver +
            QStringLiteral("\n return function(hash, revealed){ window.location.hash = hash;"
                           " state.revealed = !!revealed; return categoryOfFragment(); }; })()"));
        QVERIFY2(!harness.isError(), qPrintable(harness.toString()));
        QCOMPARE(harness.call({QJSValue(QStringLiteral("#network"))}).toString(), QStringLiteral("network"));
        QCOMPARE(harness.call({QJSValue(QStringLiteral("#general"))}).toString(), QStringLiteral("general"));
        QCOMPARE(harness.call({QJSValue(QStringLiteral(""))}).toString(), QStringLiteral("general"));
        QCOMPARE(harness.call({QJSValue(QStringLiteral("#nowhere"))}).toString(), QStringLiteral("general"));
        QCOMPARE(harness.call({QJSValue(QStringLiteral("#hidden"))}).toString(), QStringLiteral("general"));
        QCOMPARE(harness.call({QJSValue(QStringLiteral("#hidden")), QJSValue(true)}).toString(),
                 QStringLiteral("hidden"));
    }

    void settingsNotUsedSentenceReadsInAnyOrder(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text),
                 qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());
        const int begin = source.indexOf(QStringLiteral("function notUsedSentence(clauses, strings) {"));
        const int end = source.indexOf(QStringLiteral("\n}"), begin);
        QVERIFY(begin >= 0);
        QVERIFY(end > begin);
        const QString builder = source.mid(begin, end + 2 - begin);
        QVERIFY(source.contains(QStringLiteral("note.textContent = notUsedSentence(clauses, state.strings);")));

        QJSEngine engine;
        const QJSValue harness = engine.evaluate(
            builder +
            QStringLiteral("\n(function(strings){"
                           " var on  = {value: false, other: {label: 'RHI'}};"
                           " var off = {value: true,  other: {label: 'Ahead'}};"
                           " var api = {value: 'OpenGL', label: 'OpenGL', other: {label: 'API'}};"
                           " return [notUsedSentence([on], strings), notUsedSentence([off], strings),"
                           "         notUsedSentence([api], strings),"
                           "         notUsedSentence([on, api], strings), notUsedSentence([api, on], strings)];"
                           "})"));
        QVERIFY2(!harness.isError(), qPrintable(harness.toString()));

        QJSValue ja = engine.newObject();
        ja.setProperty(QStringLiteral("notUsedWhile"), QStringLiteral("%1の間は使われません。"));
        ja.setProperty(QStringLiteral("clauseOn"),  QStringLiteral("「%1」がオン"));
        ja.setProperty(QStringLiteral("clauseOff"), QStringLiteral("「%1」がオフ"));
        ja.setProperty(QStringLiteral("clauseNot"), QStringLiteral("「%1」が「%2」以外"));
        ja.setProperty(QStringLiteral("clauseJoin"), QStringLiteral("で、"));
        const QJSValue japanese = harness.call({ja});
        QCOMPARE(japanese.property(0).toString(), QStringLiteral("「RHI」がオンの間は使われません。"));
        QCOMPARE(japanese.property(1).toString(), QStringLiteral("「Ahead」がオフの間は使われません。"));
        QCOMPARE(japanese.property(2).toString(), QStringLiteral("「API」が「OpenGL」以外の間は使われません。"));
        QCOMPARE(japanese.property(3).toString(), QStringLiteral("「RHI」がオンで、「API」が「OpenGL」以外の間は使われません。"));
        QCOMPARE(japanese.property(4).toString(), QStringLiteral("「API」が「OpenGL」以外で、「RHI」がオンの間は使われません。"));

        QJSValue en = engine.newObject();
        en.setProperty(QStringLiteral("notUsedWhile"), QStringLiteral("Not used while %1."));
        en.setProperty(QStringLiteral("clauseOn"),  QStringLiteral("'%1' is on"));
        en.setProperty(QStringLiteral("clauseOff"), QStringLiteral("'%1' is off"));
        en.setProperty(QStringLiteral("clauseNot"), QStringLiteral("'%1' is not '%2'"));
        en.setProperty(QStringLiteral("clauseJoin"), QStringLiteral(" and "));
        const QJSValue english = harness.call({en});
        QCOMPARE(english.property(3).toString(), QStringLiteral("Not used while 'RHI' is on and 'API' is not 'OpenGL'."));
    }

    void settingsPickerReleasesItsBusyButton(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text),
                 qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());

        const int busy = source.indexOf
            (QStringLiteral("browse.dataset.busy = 'true';"));
        const int finallyBlock = source.indexOf
            (QStringLiteral("} finally {"), busy);
        const int finallyEnd = source.indexOf
            (QStringLiteral("\n        }\n    });"), finallyBlock);
        const int release = source.indexOf
            (QStringLiteral("delete browse.dataset.busy;"), finallyBlock);
        const int enable = source.indexOf
            (QStringLiteral("browse.disabled = false;"), release);
        const int reapply = source.indexOf
            (QStringLiteral("refreshApplicability();"), enable);

        QVERIFY(busy >= 0);
        QVERIFY(finallyBlock > busy);
        QVERIFY(finallyEnd > finallyBlock);
        QVERIFY(release > finallyBlock);
        QVERIFY(enable > release);
        QVERIFY(reapply > enable);
        QVERIFY(reapply < finallyEnd);
        QVERIFY(source.contains(QStringLiteral(
            "node.disabled = !applies || node.dataset.busy === 'true';")));
    }

    void settingsAncestorsSlideOpenAndShut(){
        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.js"));
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text),
                 qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());

        const int render = source.indexOf(QStringLiteral("function renderDirectory() {"));
        const int summary = source.indexOf(QStringLiteral("above.appendChild(summary);"), render);
        const int handler = source.indexOf(QStringLiteral("summary.addEventListener('click'"), summary);
        const int refuse = source.indexOf(QStringLiteral("e.preventDefault();"), handler);
        const int slide = source.indexOf(QStringLiteral("toggleAnimated(above, summary);"), refuse);
        const int clickEnd = source.indexOf(QStringLiteral("});"), handler);
        QVERIFY(render >= 0);
        QVERIFY(summary > render);
        QVERIFY(handler > summary);
        QVERIFY(refuse > handler);
        QVERIFY(slide > refuse);
        QVERIFY(slide < clickEnd);
        const int tree = source.indexOf(QStringLiteral("outline.className = 'dir-tree';"), render);
        const int treeHandler = source.indexOf(QStringLiteral("heading.addEventListener('click'"), tree);
        const int treeRefuse = source.indexOf(QStringLiteral("e.preventDefault();"), treeHandler);
        const int treeSlide = source.indexOf(QStringLiteral("toggleAnimated(outline, heading);"), treeRefuse);
        const int treeEnd = source.indexOf(QStringLiteral("});"), treeHandler);
        QVERIFY(tree > render);
        QVERIFY(treeHandler > tree);
        QVERIFY(treeHandler < summary);
        QVERIFY(treeRefuse > treeHandler);
        QVERIFY(treeSlide > treeRefuse);
        QVERIFY(treeSlide < treeEnd);
        QFile css(QStringLiteral(VANILLA_RESOURCE_DIR "/settings/settings.css"));
        QVERIFY2(css.open(QFile::ReadOnly | QFile::Text), qPrintable(css.fileName()));
        const QString sheet = QString::fromUtf8(css.readAll());
        QVERIFY(sheet.contains(QStringLiteral(".directory-panel > details[open]:not([data-closing]) .when-closed,")));
        QVERIFY(sheet.contains(QStringLiteral(".directory-panel > details[data-closing] .when-open { display: none; }")));
        const int treeRule = sheet.indexOf(QStringLiteral(".directory-panel .dir-tree {"));
        const int treeRuleEnd = sheet.indexOf(QStringLiteral("}"), treeRule);
        QVERIFY(treeRule >= 0);
        QVERIFY(sheet.mid(treeRule, treeRuleEnd - treeRule).contains(QStringLiteral("overflow: hidden;")));

        const int begin = source.indexOf(QStringLiteral("function toggleAnimated(details, summary) {"));
        const int end = source.indexOf(QStringLiteral("\n}"), begin);
        QVERIFY(begin >= 0);
        QVERIFY(end > begin);
        const QString fn = source.mid(begin, end + 2 - begin);

        QJSEngine engine;
        const QJSValue harness = engine.evaluate(
            QStringLiteral(
                "(function(){\n"
                " var reduced = false;\n"
                " var window = { matchMedia: function(){ return { matches: reduced }; } };\n"
                " var getComputedStyle = function(){ return { borderTopWidth: '1px', borderBottomWidth: '1px' }; };\n"
                " var summary = { getBoundingClientRect: function(){ return { height: 40 }; } };\n"
                " var running = [];\n"
                " var log = [];\n"
                " var tall = 400;\n"
                " var details = {\n"
                "   open: false, dataset: {}, reached: null,\n"
                "   getBoundingClientRect: function(){\n"
                "     return { height: this.reached !== null ? this.reached : (this.open ? tall : 42) }; },\n"
                "   getAnimations: function(){ return running.slice(); },\n"
                "   animate: function(frames, options){\n"
                "     var a = { frames: frames, options: options, cancelled: false,\n"
                "               cancel: function(){ this.cancelled = true; details.reached = null; running = running.filter(function(x){ return x !== a; }); } };\n"
                "     running.push(a); log.push(a); return a; }\n"
                " };\n")
            + fn +
            QStringLiteral(
                "\n return {\n"
                "   click: function(){ toggleAnimated(details, summary); },\n"
                "   finish: function(){ var a = running.pop(); a.onfinish(); },\n"
                "   state: function(){ return JSON.stringify({ open: details.open, closing: details.dataset.closing === '1',\n"
                "                       running: running.length, last: log.length ? log[log.length - 1].frames.height : null,\n"
                "                       duration: log.length ? log[log.length - 1].options.duration : null,\n"
                "                       lastCancelled: log.length ? log[log.length - 1].cancelled : null }); },\n"
                "   reduce: function(on){ reduced = on; },\n"
                "   reach: function(h){ details.reached = h; },\n"
                "   grow: function(h){ tall = h; }\n"
                " }; })()"));
        QVERIFY2(!harness.isError(), qPrintable(harness.toString()));
        auto state = [&](){
            return QJsonDocument::fromJson(harness.property(QStringLiteral("state")).call().toString().toUtf8()).object();
        };
        auto click = [&](){ harness.property(QStringLiteral("click")).call(); };

        click();
        QJsonObject s = state();
        QCOMPARE(s.value(QStringLiteral("open")).toBool(), true);
        QCOMPARE(s.value(QStringLiteral("closing")).toBool(), false);
        QCOMPARE(s.value(QStringLiteral("running")).toInt(), 1);
        QCOMPARE(s.value(QStringLiteral("last")).toArray(), QJsonArray({QStringLiteral("42px"), QStringLiteral("400px")}));
        QCOMPARE(s.value(QStringLiteral("duration")).toDouble(), 150 + (400 - 42) / 4.0);
        harness.property(QStringLiteral("finish")).call();
        QCOMPARE(state().value(QStringLiteral("open")).toBool(), true);

        click();
        s = state();
        QCOMPARE(s.value(QStringLiteral("open")).toBool(), true);
        QCOMPARE(s.value(QStringLiteral("closing")).toBool(), true);
        QCOMPARE(s.value(QStringLiteral("last")).toArray(), QJsonArray({QStringLiteral("400px"), QStringLiteral("42px")}));
        harness.property(QStringLiteral("finish")).call();
        s = state();
        QCOMPARE(s.value(QStringLiteral("open")).toBool(), false);
        QCOMPARE(s.value(QStringLiteral("closing")).toBool(), false);

        click();
        harness.property(QStringLiteral("finish")).call();
        click();
        harness.property(QStringLiteral("reach")).call({QJSValue(200)});
        click();
        s = state();
        QCOMPARE(s.value(QStringLiteral("open")).toBool(), true);
        QCOMPARE(s.value(QStringLiteral("closing")).toBool(), false);
        QCOMPARE(s.value(QStringLiteral("running")).toInt(), 1);
        QCOMPARE(s.value(QStringLiteral("last")).toArray(), QJsonArray({QStringLiteral("200px"), QStringLiteral("400px")}));
        harness.property(QStringLiteral("reach")).call({QJSValue::NullValue});
        harness.property(QStringLiteral("finish")).call();
        QCOMPARE(state().value(QStringLiteral("open")).toBool(), true);

        click();
        harness.property(QStringLiteral("finish")).call();
        harness.property(QStringLiteral("grow")).call({QJSValue(4000)});
        click();
        QCOMPARE(state().value(QStringLiteral("duration")).toDouble(), 300.0);
        harness.property(QStringLiteral("finish")).call();
        QCOMPARE(state().value(QStringLiteral("open")).toBool(), true);

        harness.property(QStringLiteral("reduce")).call({QJSValue(true)});
        const int before = state().value(QStringLiteral("running")).toInt();
        click();
        s = state();
        QCOMPARE(s.value(QStringLiteral("open")).toBool(), false);
        QCOMPARE(s.value(QStringLiteral("running")).toInt(), before);
        click();
        QCOMPARE(state().value(QStringLiteral("open")).toBool(), true);
    }

    void eventFilterInstallsWhatWasAsked_data(){
        QTest::addColumn<QList<QEvent::Type> >("types");
        QTest::addColumn<QStringList>("expected");

        QTest::newRow("none")
            << QList<QEvent::Type>() << QStringList();
        QTest::newRow("key press")
            << (QList<QEvent::Type>() << QEvent::KeyPress)
            << (QStringList() << QStringLiteral("keydown"));
        QTest::newRow("key release")
            << (QList<QEvent::Type>() << QEvent::KeyRelease)
            << (QStringList() << QStringLiteral("keyup"));
        QTest::newRow("mouse move")
            << (QList<QEvent::Type>() << QEvent::MouseMove)
            << (QStringList() << QStringLiteral("mousemove"));
        QTest::newRow("mouse press")
            << (QList<QEvent::Type>() << QEvent::MouseButtonPress)
            << (QStringList() << QStringLiteral("mousedown"));
        QTest::newRow("mouse release")
            << (QList<QEvent::Type>() << QEvent::MouseButtonRelease)
            << (QStringList() << QStringLiteral("mouseup"));
        QTest::newRow("wheel")
            << (QList<QEvent::Type>() << QEvent::Wheel)
            << (QStringList() << QStringLiteral("mousewheel"));
        QTest::newRow("what the views ask for")
            << (QList<QEvent::Type>() << QEvent::KeyPress << QEvent::KeyRelease)
            << (QStringList() << QStringLiteral("keydown") << QStringLiteral("keyup"));
        QTest::newRow("all")
            << (QList<QEvent::Type>()
                << QEvent::KeyPress << QEvent::KeyRelease << QEvent::MouseMove
                << QEvent::MouseButtonPress << QEvent::MouseButtonRelease
                << QEvent::Wheel)
            << (QStringList() << QStringLiteral("keydown") << QStringLiteral("keyup")
                              << QStringLiteral("mousemove") << QStringLiteral("mousedown")
                              << QStringLiteral("mouseup") << QStringLiteral("mousewheel"));
    }

    void eventFilterInstallsWhatWasAsked(){
        QFETCH(QList<QEvent::Type>, types);
        QFETCH(QStringList, expected);

        QJSEngine engine;
        engine.evaluate(QStringLiteral(
            "var registered = [];\n"
            "var doc = { addEventListener: function(name){ registered.push(name);}};\n"
            "var window = { document: doc };\n"
            "var frames = [];\n"));

        const QJSValue result =
            engine.evaluate(View::InstallEventFilterJsCode(types));
        QVERIFY2(!result.isError(), qPrintable(result.toString()));

        const QJSValue registered =
            engine.globalObject().property(QStringLiteral("registered"));
        QStringList installed;
        const int count = registered.property(QStringLiteral("length")).toInt();
        for(int i = 0; i < count; i++)
            installed << registered.property(i).toString();
        QCOMPARE(installed, expected);
    }

    void theEventFilterSeesTheCaretThroughAShadowRoot_data(){
        QTest::addColumn<QString>("focus");
        QTest::addColumn<int>("reported");

        QTest::newRow("body")
            << QStringLiteral("({ active: { tagName: 'BODY' } })") << 1;
        QTest::newRow("input")
            << QStringLiteral("({ active: { tagName: 'INPUT' } })") << 0;
        QTest::newRow("input in a shadow root")
            << QStringLiteral("({ active: { tagName: 'GR-APP', shadowRoot: {\n"
                              "    activeElement: { tagName: 'INPUT' } } } })") << 0;
        QTest::newRow("div in a shadow root")
            << QStringLiteral("({ active: { tagName: 'GR-APP', shadowRoot: {\n"
                              "    activeElement: { tagName: 'DIV' } } } })") << 1;
        QTest::newRow("target named by the composed path")
            << QStringLiteral("({ active: { tagName: 'GR-APP' },\n"
                              "   path: [ { tagName: 'INPUT' } ] })") << 0;
        QTest::newRow("input behind a closed root")
            << QStringLiteral("({ active: { tagName: 'GR-APP' },\n"
                              "   path: [ { tagName: 'GR-APP' } ] })") << 1;
    }

    void theEventFilterSeesTheCaretThroughAShadowRoot(){
        QFETCH(QString, focus);
        QFETCH(int, reported);

        QJSEngine engine;
        const QString script = View::InstallEventFilterJsCode
            (QList<QEvent::Type>() << QEvent::KeyPress << QEvent::KeyRelease);

        const QString harness = QStringLiteral(
            "(function(focus){\n"
            "  var out = { reported: 0, prevented: 0 };\n"
            "  var handlers = [];\n"
            "  var doc = { activeElement: focus.active,\n"
            "              addEventListener: function(t, f){ handlers.push(f); } };\n"
            "  var window = { document: doc };\n"
            "  var frames = [];\n"
            "  var console = { info: function(){ out.reported++; } };\n"
            "%1\n"
            "  for(var i = 0; i < handlers.length; i++){\n"
            "    var e = { keyCode: 81, shiftKey: false, ctrlKey: false,\n"
            "              isTrusted: true,\n"
            "              altKey: false, metaKey: false,\n"
            "              target: { ownerDocument: doc },\n"
            "              preventDefault: function(){ out.prevented++; } };\n"
            "    if(focus.path) e.composedPath = function(){ return focus.path; };\n"
            "    handlers[i](e);\n"
            "  }\n"
            "  out.handlers = handlers.length;\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));
        const QJSValue arg = engine.evaluate(focus);
        QVERIFY2(!arg.isError(),
                 qPrintable(arg.property(QStringLiteral("message")).toString()));
        const QJSValue out = fn.call(QJSValueList() << arg);
        QVERIFY2(!out.isError(),
                 qPrintable(out.property(QStringLiteral("message")).toString()));
        QCOMPARE(out.property(QStringLiteral("handlers")).toInt(), 2);
        QCOMPARE(out.property(QStringLiteral("reported")).toInt(), reported * 2);
        QCOMPARE(out.property(QStringLiteral("prevented")).toInt(), reported * 2);
    }

    void noBridgeReportsAnEventThePageMadeUp_data(){
        QTest::addColumn<QString>("script");
        QTest::addColumn<int>("listeners");

        QTest::newRow("the engine views' filter")
            << View::InstallEventFilterJsCode
                (QList<QEvent::Type>()
                 << QEvent::KeyPress << QEvent::KeyRelease << QEvent::MouseMove
                 << QEvent::MouseButtonPress << QEvent::MouseButtonRelease
                 << QEvent::Wheel)
            << 6;
        QTest::newRow("the Edge bridge")
            << View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>())
            << 1;
    }

    void noBridgeReportsAnEventThePageMadeUp(){
        QFETCH(QString, script);
        QFETCH(int, listeners);

        QJSEngine engine;
        const QString harness = QStringLiteral(
            "(function(trusted){\n"
            "  var out = { reported: 0, prevented: 0 };\n"
            "  var handlers = [];\n"
            "  var document = { activeElement: { tagName: 'BODY' },\n"
            "                   addEventListener: function(t, f){ handlers.push(f); } };\n"
            "  var doc = document;\n"
            "  var window = { document: doc, chrome: { webview: {\n"
            "                 postMessage: function(){ out.reported++; } } } };\n"
            "  window.top = window;\n"
            "  var frames = [];\n"
            "  var console = { info: function(){ out.reported++; } };\n"
            "%1\n"
            "  for(var i = 0; i < handlers.length; i++){\n"
            "    var e = { keyCode: 81, shiftKey: false, ctrlKey: false,\n"
            "              altKey: false, metaKey: false, repeat: false,\n"
            "              isComposing: false, button: 0, clientX: 1, clientY: 1,\n"
            "              wheelDelta: 120,\n"
            "              target: { ownerDocument: doc },\n"
            "              preventDefault: function(){ out.prevented++; } };\n"
            "    if(trusted !== undefined) e.isTrusted = trusted;\n"
            "    handlers[i](e);\n"
            "  }\n"
            "  out.handlers = handlers.length;\n"
            "  return out;\n"
            "})").arg(script);

        const QJSValue fn = engine.evaluate(harness);
        QVERIFY2(!fn.isError(),
                 qPrintable(fn.property(QStringLiteral("message")).toString()));

        const QJSValue users = fn.call(QJSValueList() << QJSValue(true));
        QVERIFY2(!users.isError(),
                 qPrintable(users.property(QStringLiteral("message")).toString()));
        QCOMPARE(users.property(QStringLiteral("handlers")).toInt(), listeners);
        QCOMPARE(users.property(QStringLiteral("reported")).toInt(), listeners);

        foreach(const QJSValue &made, QJSValueList() << QJSValue(false) << QJSValue()){
            const QJSValue pages = fn.call(QJSValueList() << made);
            QVERIFY2(!pages.isError(),
                     qPrintable(pages.property(QStringLiteral("message")).toString()));
            QCOMPARE(pages.property(QStringLiteral("handlers")).toInt(), listeners);
            QCOMPARE(pages.property(QStringLiteral("reported")).toInt(), 0);
            QCOMPARE(pages.property(QStringLiteral("prevented")).toInt(), 0);
        }
    }

    void thePageCannotReadTheMark(){
        struct Installer { const char *file; const char *from; const char *to; };
        static const Installer installers[] = {
            {"/app/networkcontroller.cpp", "InstallEventFilterJsCode", "scripts()->insert"},
            {"/app/networkcontroller.cpp", "static void InstallQuickFrameScript", "\"insert\""},
            {"/view/webengine/quickwebengineview6.qml", "function makeDefaultScript", "return script"},
        };

        for(const Installer &installer : installers){
            QFile file(QStringLiteral(VANILLA_SOURCE_DIR) + QLatin1String(installer.file));
            QVERIFY2(file.open(QFile::ReadOnly | QFile::Text), qPrintable(file.fileName()));
            const QString source = QString::fromUtf8(file.readAll());
            file.close();
            const int from = source.indexOf(QLatin1String(installer.from));
            const int to = source.indexOf(QLatin1String(installer.to), from);
            QVERIFY2(from >= 0 && to > from, installer.from);
            const QString part = source.mid(from, to - from);
            QVERIFY2(part.contains(QStringLiteral("ApplicationWorld")), installer.from);
            QVERIFY2(!part.contains(QStringLiteral("MainWorld")), installer.from);
        }

        const QString edge =
            View::EdgeInputBridgeJsCode(QList<int>() << 81, QList<int>() << 81);
        QVERIFY(!edge.contains(QRegularExpression(QStringLiteral("tag:\\s*[0-9]"))));
        QVERIFY(edge.contains(QStringLiteral("tag: tag")));

        const QString token = Application::EventToken();
        QCOMPARE(token.length(), 32);
        QCOMPARE(token, Application::EventToken());
        QVERIFY(QRegularExpression(QStringLiteral("\\A[0-9a-f]{32}\\z")).match(token).hasMatch());
        QVERIFY(token.mid(0, 8) != token.mid(8, 8) || token.mid(8, 8) != token.mid(16, 8));
        QVERIFY(View::InstallEventFilterJsCode(QList<QEvent::Type>() << QEvent::KeyPress)
                .contains(QStringLiteral("keyPressEvent") + token + QLatin1Char(',')));
    }

    void theApplicationsPagesDrawNothingInAFrame_data(){
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("from");
        QTest::addColumn<QString>("firstDeclaration");
        QTest::newRow("settings") << QStringLiteral("/settings/settings.js") << QString() << QStringLiteral("const state");
        QTest::newRow("start") << QStringLiteral("/start/start.html")
                               << QStringLiteral("// not inside another page's frame")
                               << QStringLiteral("var data = JSON.parse");
    }

    void theApplicationsPagesDrawNothingInAFrame(){
        QFETCH(QString, name);
        QFETCH(QString, from);
        QFETCH(QString, firstDeclaration);

        QFile file(QStringLiteral(VANILLA_RESOURCE_DIR) + name);
        QVERIFY2(file.open(QFile::ReadOnly | QFile::Text), qPrintable(file.fileName()));
        const QString source = QString::fromUtf8(file.readAll());
        file.close();

        const int begin = from.isEmpty() ? 0 : source.indexOf(from);
        QVERIFY(begin >= 0);
        const int end = source.indexOf(firstDeclaration, begin);
        QVERIFY(end > begin);
        const QString head = source.mid(begin, end - begin);
        QVERIFY(!head.contains(QStringLiteral("fetch(")));

        QJSEngine engine;
        const QJSValue fn = engine.evaluate(QStringLiteral(
            "(function(framed){\n"
            "  var document = { documentElement: { textContent: 'the page' } };\n"
            "  var window = { self: null, top: null };\n"
            "  window.self = window; window.top = framed ? {} : window;\n"
            "  var threw = false;\n"
            "  try { (function(){\n%1\n})(); } catch(e){ threw = true; }\n"
            "  return { threw: threw, left: document.documentElement.textContent };\n"
            "})").arg(head));
        QVERIFY2(!fn.isError(), qPrintable(fn.property(QStringLiteral("message")).toString()));

        QJSValue fnCopy = fn;
        const QJSValue top = fnCopy.call(QJSValueList() << QJSValue(false));
        QVERIFY2(!top.isError(), qPrintable(top.toString()));
        QVERIFY(!top.property(QStringLiteral("threw")).toBool());
        QCOMPARE(top.property(QStringLiteral("left")).toString(), QStringLiteral("the page"));

        const QJSValue framed = fnCopy.call(QJSValueList() << QJSValue(true));
        QVERIFY2(!framed.isError(), qPrintable(framed.toString()));
        QVERIFY(framed.property(QStringLiteral("threw")).toBool());
        QCOMPARE(framed.property(QStringLiteral("left")).toString(), QString());
    }

    void theScrollBarAnswerIsReadWithCare(){
        auto answer = [](const QVariantList &list){ return QVariant(list);};

        View::SetScrollBarStateFrom(answer({ 0, 0 }));
        QCOMPARE(View::GetScrollBarState(), View::NoScrollBarEnabled);
        View::SetScrollBarStateFrom(answer({ 120, 0 }));
        QCOMPARE(View::GetScrollBarState(), View::HorizontalScrollBarEnabled);
        View::SetScrollBarStateFrom(answer({ -5, 300 }));
        QCOMPARE(View::GetScrollBarState(), View::VerticalScrollBarEnabled);
        View::SetScrollBarStateFrom(answer({ 1, 1 }));
        QCOMPARE(View::GetScrollBarState(), View::BothScrollBarEnabled);

        View::SetScrollBarStateFrom(QVariant());
        QCOMPARE(View::GetScrollBarState(), View::BothScrollBarEnabled);
        View::SetScrollBarStateFrom(answer({ 0 }));
        QCOMPARE(View::GetScrollBarState(), View::BothScrollBarEnabled);
        View::SetScrollBarStateFrom(answer({}));
        QCOMPARE(View::GetScrollBarState(), View::BothScrollBarEnabled);
        View::SetScrollBarStateFrom(QVariant(QStringLiteral("0,0")));
        QCOMPARE(View::GetScrollBarState(), View::BothScrollBarEnabled);
    }
};

QTEST_MAIN(tst_jscode)
#include "tst_jscode.moc"
