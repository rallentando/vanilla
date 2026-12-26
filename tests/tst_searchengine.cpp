#include "switch.hpp"

#include <limits>

#include <QtTest>

#include "page.hpp"
#include "application.hpp"

#include "testsupport.hpp"

class tst_searchengine : public QObject {
    Q_OBJECT

private slots:
    void initTestCase(){ TestSupport::SilenceDebugOutput(); }
    void init(){ Page::ClearSearchEngine(); }
    void cleanupTestCase(){ Page::ClearSearchEngine(); Page::RegisterDefaultSearchEngines(); }

    void theOneMarkedPrimaryIsIt();
    void withoutAMarkGoogleIsItAndWithoutGoogleTheFirstIs();
    void anEmptyOneIsNotRegistered();
    void choosingWritesNothingAndAsksTwiceTheSame();
    void withNoEngineNothingIsAnswered();
    void theAddressIsTheTemplateWithTheQueryEncodedIn();
    void theDefaultsAreSecureTemplatesWithGooglePrimary();
    void aTemplateIsAnAddressOfTheWebWithTheWordsInIt();
    void changingOneLeavesTheRestOfItAndTheOthers();
    void aNameWhichCouldNotBeTypedIsRefused();
    void theLastOneIsNotRemoved();
    void markingOnePrimaryUnmarksTheOthers();
    void storingTakesTheRemovedOnesOut();
    void theOrderIsTheOneGivenThenByName();
    void movingOneKeepsTheOthersInTheirOrder();
};

void tst_searchengine::theOneMarkedPrimaryIsIt(){
    Page::RegisterSearchEngine(QStringLiteral("bing"), SearchEngine() << QStringLiteral("https://www.bing.com/search?q=%1") << QStringLiteral("UTF-8") << QStringLiteral("true"));
    Page::RegisterSearchEngine(QStringLiteral("google"), SearchEngine() << QStringLiteral("https://www.google.com/search?q=%1") << QStringLiteral("UTF-8") << QStringLiteral("false"));
    QCOMPARE(Page::PrimarySearchEngine().at(0), QStringLiteral("https://www.bing.com/search?q=%1"));
}

void tst_searchengine::withoutAMarkGoogleIsItAndWithoutGoogleTheFirstIs(){
    Page::RegisterSearchEngine(QStringLiteral("yahoo"), SearchEngine() << QStringLiteral("https://search.yahoo.com/search?p=%1") << QStringLiteral("UTF-8") << QStringLiteral("false"));
    Page::RegisterSearchEngine(QStringLiteral("google"), SearchEngine() << QStringLiteral("https://www.google.com/search?q=%1") << QStringLiteral("UTF-8"));
    QCOMPARE(Page::PrimarySearchEngine().at(0), QStringLiteral("https://www.google.com/search?q=%1"));
    Page::RemoveSearchEngine(QStringLiteral("google"));
    QCOMPARE(Page::PrimarySearchEngine().at(0), QStringLiteral("https://search.yahoo.com/search?p=%1"));
}

void tst_searchengine::anEmptyOneIsNotRegistered(){
    const QString key = QStringLiteral("x");
    Page::RegisterSearchEngine(key, SearchEngine() << QString());
    Page::RegisterSearchEngine(key, SearchEngine());
    QVERIFY(!Page::GetSearchEngineMap().contains(key));
    QVERIFY(Page::GetSearchEngine(key).isEmpty());
    QVERIFY(!Page::GetSearchEngineMap().contains(key));

    Page::RegisterBookmarklet(key, Bookmarklet() << QString());
    Page::RegisterBookmarklet(key, Bookmarklet());
    QVERIFY(!Page::GetBookmarkletMap().contains(key));
    QVERIFY(Page::GetBookmarklet(key).isEmpty());
    QVERIFY(!Page::GetBookmarkletMap().contains(key));
}

void tst_searchengine::choosingWritesNothingAndAsksTwiceTheSame(){
    Page::RegisterSearchEngine(QStringLiteral("yahoo"), SearchEngine() << QStringLiteral("https://search.yahoo.com/search?p=%1") << QStringLiteral("UTF-8") << QStringLiteral("false"));
    const SearchEngine first = Page::PrimarySearchEngine();
    const SearchEngine second = Page::PrimarySearchEngine();
    QCOMPARE(first, second);
    QCOMPARE(first.size(), 3);
    QCOMPARE(first.at(0), QStringLiteral("https://search.yahoo.com/search?p=%1"));
    QCOMPARE(Page::GetSearchEngineMap().keys(), QStringList() << QStringLiteral("yahoo"));
    QCOMPARE(Page::CreateQueryUrl(QStringLiteral("a")), QUrl(QStringLiteral("https://search.yahoo.com/search?p=a")));
    Page::RegisterSearchEngine(QStringLiteral("short"), SearchEngine() << QStringLiteral("https://s.example/?q=%1"));
    Page::PrimarySearchEngine();
    QCOMPARE(Page::GetSearchEngineMap().value(QStringLiteral("short")).size(), 2);
    Page::PrimarySearchEngine();
    QCOMPARE(Page::GetSearchEngineMap().value(QStringLiteral("short")).size(), 3);
}

void tst_searchengine::withNoEngineNothingIsAnswered(){
    QVERIFY(Page::PrimarySearchEngine().isEmpty());
    QVERIFY(Page::GetSearchEngineMap().isEmpty());
    QVERIFY(Page::CreateQueryUrl(SearchEngine(), QStringLiteral("a")).isEmpty());
}

void tst_searchengine::theAddressIsTheTemplateWithTheQueryEncodedIn(){
    const SearchEngine engine = SearchEngine() << QStringLiteral("https://x.example/s?q=%1&x=1") << QStringLiteral("UTF-8") << QStringLiteral("true");
    QCOMPARE(Page::CreateQueryUrl(engine, QString::fromUtf8("a b&c#d=e/\u30d6")).toString(QUrl::FullyEncoded),
             QStringLiteral("https://x.example/s?q=a%20b%26c%23d%3De%2F%E3%83%96&x=1"));
    Page::RegisterSearchEngine(QStringLiteral("x"), engine);
    QCOMPARE(Page::CreateQueryUrl(QStringLiteral("a b")), QUrl(QStringLiteral("https://x.example/s?q=a%20b&x=1")));
    QCOMPARE(Page::CreateQueryUrl(QStringLiteral("a b"), QStringLiteral("x")), QUrl(QStringLiteral("https://x.example/s?q=a%20b&x=1")));
}

void tst_searchengine::theDefaultsAreSecureTemplatesWithGooglePrimary(){
    Page::RegisterDefaultSearchEngines();
    const QMap<QString, SearchEngine> engines = Page::GetSearchEngineMap();
    QCOMPARE(engines.keys(), QStringList() << QStringLiteral("amazon") << QStringLiteral("bing")
             << QStringLiteral("brave") << QStringLiteral("ddg") << QStringLiteral("ecosia")
             << QStringLiteral("google") << QStringLiteral("wiki") << QStringLiteral("yahoo")
             << QStringLiteral("yt"));
    for(const QString &key : engines.keys()){
        const SearchEngine engine = engines[key];
        QVERIFY2(engine.length() == 3, qPrintable(key));
        QVERIFY2(engine[0].startsWith(QStringLiteral("https://")), qPrintable(key));
        QVERIFY2(engine[0].contains(QStringLiteral("%1")), qPrintable(key));
        QCOMPARE(engine[2], key == QStringLiteral("google") ? QStringLiteral("true") : QStringLiteral("false"));
    }
}

void tst_searchengine::aTemplateIsAnAddressOfTheWebWithTheWordsInIt(){
    const auto made = [](const char *text){ return Page::SearchTemplate(QString::fromUtf8(text));};
    QCOMPARE(made(" https://x.example/?q=%1&a=%20b "), QStringLiteral("https://x.example/?q=%1&a=%20b"));
    QCOMPARE(made("http://x.example/#q=%s"), QStringLiteral("http://x.example/#q=%1"));
    QCOMPARE(made("https://x.example/\u30d6/%1"), QStringLiteral("https://x.example/%E3%83%96/%1"));
    Page::RegisterDefaultSearchEngines();
    for(const SearchEngine &engine : Page::GetSearchEngineMap())
        QCOMPARE(Page::SearchTemplate(engine[0]), engine[0]);

    for(const char *bad : { "", "x", "%1", "https://x.example/", "x.example/?q=%1", "https:///?q=%1",
                            "javascript:alert(%1)", "file:///c:/%1", "https://%1.example/", "https://%1@x.example/",
                            "https://x.example/?q=a%20b", "https://x.example/vanillawords", "https://x.example/%12",
                            "https://x.example/%0A?q=%1" })
        QVERIFY2(made(bad).isEmpty(), bad);
}

void tst_searchengine::changingOneLeavesTheRestOfItAndTheOthers(){
    const SearchEngine old = SearchEngine() << QStringLiteral("ftp://a.example/%1") << QStringLiteral("EUC-JP") << QStringLiteral("true");
    const SearchEngine other = SearchEngine() << QStringLiteral("https://b.example/%1");
    Page::RegisterSearchEngine(QStringLiteral("a"), old);
    Page::RegisterSearchEngine(QStringLiteral("b"), other);

    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral("a"), QStringLiteral("c"), old[0]), QString());
    QCOMPARE(Page::GetSearchEngineMap().keys(), QStringList() << QStringLiteral("b") << QStringLiteral("c"));
    QCOMPARE(Page::GetSearchEngine(QStringLiteral("c")), old);

    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral("c"), QStringLiteral("c"), QStringLiteral("https://c.example/%s")), QString());
    QCOMPARE(Page::GetSearchEngine(QStringLiteral("c")),
             SearchEngine() << QStringLiteral("https://c.example/%1") << old[1] << old[2]);

    QCOMPARE(Page::ChangeSearchEngine(QString(), QStringLiteral("d"), QStringLiteral("https://d.example/%1")), QString());
    QCOMPARE(Page::GetSearchEngine(QStringLiteral("d")).size(), 3);

    Page::RegisterSearchEngine(QStringLiteral(" old "), other);
    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral(" old "), QStringLiteral(" old "), QStringLiteral("https://o.example/%1")), QString());
    QCOMPARE(Page::GetSearchEngine(QStringLiteral(" old ")).value(0), QStringLiteral("https://o.example/%1"));

    const QMap<QString, SearchEngine> before = Page::GetSearchEngineMap();
    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("https://c.example/%1")), QStringLiteral("taken"));
    QCOMPARE(Page::ChangeSearchEngine(QString(), QStringLiteral("b"), QStringLiteral("https://c.example/%1")), QStringLiteral("taken"));
    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral("c"), QStringLiteral("e"), QStringLiteral("nowhere")), QStringLiteral("badUrl"));
    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral("z"), QStringLiteral("e"), QStringLiteral("https://c.example/%1")), QStringLiteral("unknown"));
    QCOMPARE(Page::GetSearchEngineMap(), before);
}

void tst_searchengine::aNameWhichCouldNotBeTypedIsRefused(){
    for(const char *bad : { "", " ", "a b", "a/b", "a\\b", "open", "blank" })
        QVERIFY2(Page::ChangeSearchEngine(QString(), QString::fromLatin1(bad), QStringLiteral("https://x.example/%1"))
                 == QStringLiteral("badName"), bad);
    QVERIFY(Page::GetSearchEngineMap().isEmpty());
    QCOMPARE(Page::ChangeSearchEngine(QString(), QString::fromUtf8("\u8f9e\u66f8"), QStringLiteral("https://x.example/%1")), QString());
}

void tst_searchengine::theLastOneIsNotRemoved(){
    Page::RegisterSearchEngine(QStringLiteral("a"), SearchEngine() << QStringLiteral("https://a.example/%1"));
    Page::RegisterSearchEngine(QStringLiteral("b"), SearchEngine() << QStringLiteral("https://b.example/%1"));
    QCOMPARE(Page::DropSearchEngine(QStringLiteral("z")), QStringLiteral("unknown"));
    QCOMPARE(Page::DropSearchEngine(QStringLiteral("a")), QString());
    QCOMPARE(Page::DropSearchEngine(QStringLiteral("b")), QStringLiteral("last"));
    QCOMPARE(Page::GetSearchEngineMap().keys(), QStringList() << QStringLiteral("b"));
}

void tst_searchengine::markingOnePrimaryUnmarksTheOthers(){
    Page::RegisterDefaultSearchEngines();
    Page::RegisterSearchEngine(QStringLiteral("short"), SearchEngine() << QStringLiteral("https://s.example/%1"));
    QCOMPARE(Page::MarkPrimarySearchEngine(QStringLiteral("z")), QStringLiteral("unknown"));
    QCOMPARE(Page::MarkPrimarySearchEngine(QStringLiteral("short")), QString());
    const QMap<QString, SearchEngine> engines = Page::GetSearchEngineMap();
    for(auto it = engines.cbegin(); it != engines.cend(); ++it)
        QCOMPARE(it.value().value(2), it.key() == QStringLiteral("short") ? QStringLiteral("true") : QStringLiteral("false"));
    QCOMPARE(Page::PrimarySearchEngine().at(0), QStringLiteral("https://s.example/%1"));
}

void tst_searchengine::storingTakesTheRemovedOnesOut(){
    Settings settings;
    settings.setValue(QStringLiteral("webview/searchengine/gone"), QStringList() << QStringLiteral("https://g.example/%1"));
    settings.setValue(QStringLiteral("webview/bookmarklet/kept"), QStringLiteral("javascript:1"));
    const SearchEngine engine = SearchEngine() << QStringLiteral("https://a.example/%1") << QStringLiteral("UTF-8") << QStringLiteral("true");
    Page::RegisterSearchEngine(QStringLiteral("a"), engine);
    Page::StoreSearchEngines(settings);
    QCOMPARE(settings.keys(), QStringList() << QStringLiteral("webview/@SearchEngineOrder")
             << QStringLiteral("webview/bookmarklet/kept") << QStringLiteral("webview/searchengine/a"));
    QCOMPARE(settings.value(QStringLiteral("webview/@SearchEngineOrder")).toStringList(), QStringList() << QStringLiteral("a"));
    QCOMPARE(settings.value(QStringLiteral("webview/searchengine/a")).toStringList(), QStringList(engine));
}

void tst_searchengine::theOrderIsTheOneGivenThenByName(){
    for(const char *name : { "a", "b", "c", "d" })
        Page::RegisterSearchEngine(QString::fromLatin1(name), SearchEngine() << QStringLiteral("https://x.example/%1"));
    const auto names = [](){ return Page::SearchEngineNames().join(QString());};
    QCOMPARE(names(), QStringLiteral("abcd"));
    Page::OrderSearchEngines(QStringList() << QStringLiteral("d") << QStringLiteral("z") << QStringLiteral("b") << QStringLiteral("d"));
    QCOMPARE(names(), QStringLiteral("dbac"));
    Page::ClearSearchEngine();
    Page::RegisterSearchEngine(QStringLiteral("d"), SearchEngine() << QStringLiteral("https://x.example/%1"));
    Page::RegisterSearchEngine(QStringLiteral("a"), SearchEngine() << QStringLiteral("https://x.example/%1"));
    QCOMPARE(names(), QStringLiteral("ad"));
}

void tst_searchengine::movingOneKeepsTheOthersInTheirOrder(){
    const QString url = QStringLiteral("https://x.example/%1");
    for(const char *name : { "a", "b", "c" })
        Page::RegisterSearchEngine(QString::fromLatin1(name), SearchEngine() << url);
    const auto names = [](){ return Page::SearchEngineNames().join(QString());};
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("c"), -1), QString());
    QCOMPARE(names(), QStringLiteral("acb"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("a"), 1), QString());
    QCOMPARE(names(), QStringLiteral("cab"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("c"), -1), QString());
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("b"), 1), QString());
    QCOMPARE(names(), QStringLiteral("cab"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("z"), 1), QStringLiteral("unknown"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("a"), 0), QStringLiteral("unknown"));
    QCOMPARE(Page::ChangeSearchEngine(QStringLiteral("a"), QStringLiteral("z"), url), QString());
    QCOMPARE(Page::ChangeSearchEngine(QString(), QStringLiteral("0"), url), QString());
    QCOMPARE(names(), QStringLiteral("czb0"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("0"), -2), QString());
    QCOMPARE(names(), QStringLiteral("c0zb"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("c"), 2), QString());
    QCOMPARE(names(), QStringLiteral("0zcb"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("z"), std::numeric_limits<int>::max()), QString());
    QCOMPARE(names(), QStringLiteral("0cbz"));
    QCOMPARE(Page::MoveSearchEngine(QStringLiteral("b"), std::numeric_limits<int>::min()), QString());
    QCOMPARE(names(), QStringLiteral("b0cz"));
}

QTEST_MAIN(tst_searchengine)
#include "tst_searchengine.moc"
