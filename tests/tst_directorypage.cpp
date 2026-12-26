#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QRegularExpression>

#include "directorypage.hpp"
#include "application.hpp"
#include "view.hpp"
#include "treebank.hpp"
#include "lightnode.hpp"
#include <QJsonArray>
#include <QScopeGuard>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QUuid>
#include <QNetworkCookie>
#include <QDateTime>
#include <QPointer>
#include "networkcontroller.hpp"
#include "profiles.hpp"
#ifdef WEBENGINEVIEW
#  include <QWebEngineProfile>
#  include <QWebEngineSettings>
#  include <QtWebEngineQuick/qtwebenginequickglobal.h>
#endif

using namespace DirectoryPage;

namespace {
    const Token &TokenOf(const char *key){
        foreach(const Token &token, Tokens()){
            if(qstrcmp(token.key, key) == 0) return token;
        }
        Q_ASSERT(false);
        return Tokens().first();
    }
}

class tst_directorypage : public QObject {
    Q_OBJECT

private slots:
    void idIsTheFirstToken();
    void everyDefaultIsResolved();
    void mouseGesturesComeBeforeSuperDrag();

    void takesATitleApart();
    void takesATitleApart_data();

    void composesWhatItTookApart();
    void aRenameOfTheNameAloneKeepsTheTokens();

    void readsTheStateOfAToken();
    void readsTheStateOfAToken_data();

    void theNegationWinsWhenBothArePresent();
    void theAutoLoadRowIsTurnedRound();
    void theAutoLoadRowIsBlockedByEitherSwitch();
    void onlyTheProfileRowIsAboutItsOwnDirectory();

    void writesATokenWithoutDisturbingTheOthers();
    void togglingOffWritesTheNegationWhenThereIsOne();
    void togglingOffRemovesTheTokenWhenThereIsNot();
    void aHandTypedSpellingIsRecognizedAndCanonicalized();

    void acceptsATitleTheRenameDialogWouldAccept();
    void acceptsATitleTheRenameDialogWouldAccept_data();

    void saysWhereAProfileBegins();
    void saysWhereAProfileBegins_data();
    void namesWrittenInTheIdSpelling();
    void aRefusedRenameReturnsAnError();
#ifdef WEBENGINEVIEW
    void aRenameWaitsForTheProfile_data();
    void aRenameWaitsForTheProfile();
    void takingAnIdOffLetsTheSpaceGo();
    void takingAnIdOffKeepsASpaceAnotherDirectoryIs();
    void puttingAnIdOnJoinsTheSpaceOfThatName();
    void aStorageStillOpenIsNotOpenedAgain();
    void anUnusedProfileIsDeletedAndAUsedOneIsNot();
    void aMergedSpaceIsLetGoOfAndItsJarJoins();
    void aMergeLeavesASpaceAnotherDirectoryIs();
#endif

    void everyTokenHasALabel();

    void namesWhatATokenIsAbout();
    void namesWhatATokenIsAbout_data();
    void theKindOfViewRowReadsTheWordsItWrites();
    void aRowNoKindHereReadsIsTakenOutOfUse();
    void aRowIsInUseWhileAKindBelowReadsIt();

    void inheritsSettingBySetting();
    void inheritsSettingBySetting_data();

    void aDirectoryKeepsBothWordsOfItsOwn();

    void readsOneSettingOutOfTheWholeSet();
    void readsOneSettingOutOfTheWholeSet_data();

    void saysWhichSettingsAnEditChanged();
    void saysWhichSettingsAnEditChanged_data();

    void takesOutOnlyWhatWouldStopTheChange();
    void takesOutOnlyWhatWouldStopTheChange_data();

    void theSectionShowsASubjectAndTheWayDown();
    void whatWasLeftToShowIsTakenOnce();
    void scriptsRunByTheNearestWordOrTheSetting();
};

class DirectoryDefaultsHarness : public View {
public:
    static void SetGestures(bool right, bool drag){
        m_EnableMouseGesture = right;
        m_EnableDragGesture = drag;
    }
    static void SetSuspendHiddenViews(const QString &word){
        m_SuspendHiddenViews = word;
    }
};

void tst_directorypage::everyDefaultIsResolved(){
    const bool oldRight = View::EnableRightGesture();
    const bool oldDrag = View::EnableDragGesture();
    const auto restoreGestures = qScopeGuard([=](){
        DirectoryDefaultsHarness::SetGestures(oldRight, oldDrag);
    });
    Settings &settings = Application::GlobalSettings();
    const QStringList keys = {QStringLiteral("webview/preferences/AutoLoadImages"),
                              QStringLiteral("webview/preferences/JavascriptEnabled"),
                              QStringLiteral("webview/preferences/PluginsEnabled")};
    const auto restoreKeys = qScopeGuard([&](){ for(const QString &key : keys) settings.remove(key);});
    for(bool enabled : {false, true}){
        DirectoryDefaultsHarness::SetGestures(enabled, !enabled);
        settings.setValue(keys[0], enabled);
        settings.setValue(keys[1], !enabled);
        settings.setValue(keys[2], enabled);
        QMap<QString, int> defaults;
        for(const QJsonValue &value : Describe().value("switches").toArray()){
            const auto object = value.toObject();
            const int absence = object.value("absence").toInt(-1);
            QVERIFY2(absence == 0 || absence == 1, qPrintable(object.value("key").toString()));
            defaults[object.value("key").toString()] = absence;
        }
        QCOMPARE(defaults.value("private", -1), 0);
        QCOMPARE(defaults.value("autoload", -1), 0);
        QCOMPARE(defaults.value("rightgesture", -1), int(enabled));
        QCOMPARE(defaults.value("draggesture", -1), int(!enabled));
        QCOMPARE(defaults.value("image", -1), int(enabled));
        QCOMPARE(defaults.value("javascript", -1), int(!enabled));
        QCOMPARE(defaults.value("plugins", -1), int(enabled));
    }
}

void tst_directorypage::scriptsRunByTheNearestWordOrTheSetting(){
    Settings &settings = Application::GlobalSettings();
    const QString key = QStringLiteral("webview/preferences/JavascriptEnabled");
    const auto restore = qScopeGuard([&](){ settings.remove(key);});
    settings.remove(key);
    QVERIFY(JavascriptEnabled({}));
    for(bool global : {false, true}){
        settings.setValue(key, global);
        QCOMPARE(JavascriptEnabled({}), global);
        QCOMPARE(JavascriptEnabled({QStringLiteral("Image"), QStringLiteral("javascripts")}), global);
        QVERIFY(JavascriptEnabled({QStringLiteral("js")}));
        QVERIFY(!JavascriptEnabled({QStringLiteral("!Javascript")}));
        QVERIFY(!JavascriptEnabled({QStringLiteral("js"), QStringLiteral("!Javascript")}));
        QVERIFY(!JavascriptEnabled({QStringLiteral("!Javascript"), QStringLiteral("js")}));
        QVERIFY(JavascriptEnabled(InheritTokens({QStringLiteral("a;js"), QStringLiteral("b;!js")})));
    }
}

void tst_directorypage::idIsTheFirstToken(){
    QCOMPARE(QString::fromLatin1(Tokens().first().key), QStringLiteral("id"));
}

void tst_directorypage::mouseGesturesComeBeforeSuperDrag(){
    QStringList keys;
    foreach(const Token &token, Tokens())
        keys << QString::fromLatin1(token.key);

    const int mouse = keys.indexOf(QStringLiteral("rightgesture"));
    const int drag = keys.indexOf(QStringLiteral("draggesture"));
    QVERIFY(mouse != -1);
    QVERIFY(drag != -1);
    QVERIFY(mouse < drag);

    const Token &token = TokenOf("rightgesture");
    QCOMPARE(TokenState(QStringLiteral("work;RightGesture"), token), 1);
    QCOMPARE(TokenState(QStringLiteral("work;!RightGesture"), token), 0);
    QCOMPARE(TokenState(QStringLiteral("work;MouseGesture"), token), 1);
    QCOMPARE(WithTokenState(QStringLiteral("work;MouseGesture"), token, 0),
             QStringLiteral("work;!RightGesture"));

    const QString pattern = QString::fromLatin1(token.pattern);
    const QRegularExpression on(QStringLiteral("^") + pattern + QStringLiteral("$"));
    const QRegularExpression off(QStringLiteral("^!") + pattern + QStringLiteral("$"));
    QVERIFY(on.match(QStringLiteral("MouseGesture")).hasMatch());
    QVERIFY(!off.match(QStringLiteral("MouseGesture")).hasMatch());
    QVERIFY(off.match(QStringLiteral("!MouseGesture")).hasMatch());
}

void tst_directorypage::takesATitleApart_data(){
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QStringList>("tokens");

    QTest::newRow("bare name")
        << "work" << "work" << QStringList();
    QTest::newRow("one token")
        << "work;ID" << "work" << (QStringList() << "ID");
    QTest::newRow("several tokens")
        << "work;ID;Private;!Javascript" << "work"
        << (QStringList() << "ID" << "Private" << "!Javascript");
    QTest::newRow("a token with a space in it")
        << "work;Encoding EUC-JP" << "work"
        << (QStringList() << "Encoding EUC-JP");
    QTest::newRow("an empty run of separators is not a token")
        << "work;;ID" << "work" << (QStringList() << "ID");
    QTest::newRow("the trash root's title")
        << "trash;noload" << "trash" << (QStringList() << "noload");
    QTest::newRow("empty")
        << "" << "" << QStringList();
}

void tst_directorypage::takesATitleApart(){
    QFETCH(QString, title);
    QFETCH(QString, name);
    QFETCH(QStringList, tokens);

    QCOMPARE(TitleName(title), name);
    QCOMPARE(TitleTokens(title), tokens);
}

void tst_directorypage::composesWhatItTookApart(){
    const QString title = QStringLiteral("work;ID;Private;Encoding EUC-JP");
    QCOMPARE(ComposeTitle(TitleName(title), TitleTokens(title)), title);
    QCOMPARE(ComposeTitle(QStringLiteral("work"), QStringList()),
             QStringLiteral("work"));
}

void tst_directorypage::aRenameOfTheNameAloneKeepsTheTokens(){
    const QString before = QStringLiteral("work;ID;!Javascript;Encoding EUC-JP");

    QCOMPARE(TitleName(before), QStringLiteral("work"));
    QCOMPARE(ComposeTitle(QStringLiteral("play"), TitleTokens(before)),
             QStringLiteral("play;ID;!Javascript;Encoding EUC-JP"));
    QCOMPARE(ComposeTitle(QStringLiteral("play"),
                          TitleTokens(QStringLiteral("work"))),
             QStringLiteral("play"));
    QVERIFY(IsValidTitle(ComposeTitle(TitleName(before), TitleTokens(before))));
}

void tst_directorypage::readsTheStateOfAToken_data(){
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("key");
    QTest::addColumn<int>("state");

    QTest::newRow("absent")            << "work"             << "id"         << -1;
    QTest::newRow("canonical")         << "work;ID"          << "id"         <<  1;
    QTest::newRow("long spelling")     << "work;Identifier"  << "id"         <<  1;
    QTest::newRow("lower case")        << "work;id"          << "id"         <<  1;
    QTest::newRow("offtherecord")      << "work;OffTheRecord"<< "private"    <<  1;
    QTest::newRow("negated private")   << "work;!Private"    << "private"    <<  0;
    QTest::newRow("negated")           << "work;!Javascript" << "javascript" <<  0;
    QTest::newRow("short js")          << "work;js"          << "javascript" <<  1;
    QTest::newRow("right gesture")     << "work;RightGesture" << "rightgesture" << 1;
    QTest::newRow("mouse gesture spelling")
        << "work;!MouseGesture" << "rightgesture" << 0;
    QTest::newRow("the id is not an image")
        << "work;ID"    << "image" << -1;
    QTest::newRow("the image is not an id")
        << "work;Image" << "id"    << -1;
    QTest::newRow("noload, as the trash spells it")
        << "trash;noload" << "autoload" << 0;
    QTest::newRow("the negation is auto load on")
        << "work;!noload" << "autoload" << 1;
}

void tst_directorypage::readsTheStateOfAToken(){
    QFETCH(QString, title);
    QFETCH(QString, key);
    QFETCH(int, state);

    QCOMPARE(TokenState(title, TokenOf(key.toLatin1().constData())), state);
}

void tst_directorypage::theNegationWinsWhenBothArePresent(){
    QCOMPARE(TokenState(QStringLiteral("work;Javascript;!Javascript"),
                        TokenOf("javascript")), 0);
    QCOMPARE(TokenState(QStringLiteral("work;!Javascript;Javascript"),
                        TokenOf("javascript")), 0);
}

void tst_directorypage::theAutoLoadRowIsTurnedRound(){
    const Token &autoload = TokenOf("autoload");

    QCOMPARE(WithTokenState(QStringLiteral("work"), autoload, 1),
             QStringLiteral("work;!NoAutoLoad"));
    QCOMPARE(WithTokenState(QStringLiteral("work"), autoload, 0),
             QStringLiteral("work;NoAutoLoad"));

    QCOMPARE(TokenState(QStringLiteral("work;!NoAutoLoad"), autoload),  1);
    QCOMPARE(TokenState(QStringLiteral("work;NoAutoLoad"),  autoload),  0);
    QCOMPARE(TokenState(QStringLiteral("work"),             autoload), -1);

    QCOMPARE(StateIn(TitleTokens(QStringLiteral("work;NoAutoLoad")),
                     QLatin1String(autoload.pattern)), 1);
    QCOMPARE(StateIn(TitleTokens(QStringLiteral("work;!NoAutoLoad")),
                     QLatin1String(autoload.pattern)), 0);

    QCOMPARE(autoload.absence, 0);
    QVERIFY(autoload.inverted);
    foreach(const Token &token, Tokens()){
        if(qstrcmp(token.key, "autoload") == 0) continue;
        QCOMPARE(token.absence, -1);
        QVERIFY(!token.inverted);
    }
}

void tst_directorypage::theAutoLoadRowIsBlockedByEitherSwitch(){
    const QString oldSuspend = View::SuspendHiddenViews();
    const bool oldAutoLoad = Application::m_EnableAutoLoad;
    const auto restore = qScopeGuard([=](){
        DirectoryDefaultsHarness::SetSuspendHiddenViews(oldSuspend);
        Application::m_EnableAutoLoad = oldAutoLoad;
    });
    const Token &autoload = TokenOf("autoload");

    for(bool global : {false, true}){
        for(const char *suspend : {"Active", "Frozen", "Discarded"}){
            Application::m_EnableAutoLoad = global;
            DirectoryDefaultsHarness::SetSuspendHiddenViews(QLatin1String(suspend));
            const bool usable = global && qstrcmp(suspend, "Active") == 0;
            QCOMPARE(TokenBlocked(autoload), !usable);
        }
    }
    Application::m_EnableAutoLoad = false;
    DirectoryDefaultsHarness::SetSuspendHiddenViews(QStringLiteral("Frozen"));
    foreach(const Token &token, Tokens()){
        if(qstrcmp(token.key, "autoload") == 0) continue;
        QVERIFY(!TokenBlocked(token));
    }
}

void tst_directorypage::onlyTheProfileRowIsAboutItsOwnDirectory(){
    QVERIFY(TokenOf("id").ownOnly);
    foreach(const Token &token, Tokens()){
        if(qstrcmp(token.key, "id") == 0) continue;
        QVERIFY2(!token.ownOnly, QByteArray("not own only: ") + token.key);
    }
}

void tst_directorypage::writesATokenWithoutDisturbingTheOthers(){
    const QString before = QStringLiteral("work;Private;Encoding EUC-JP");
    const QString after = WithTokenState(before, TokenOf("id"), 1);
    QCOMPARE(after, QStringLiteral("work;Private;Encoding EUC-JP;ID"));
    QCOMPARE(WithTokenState(after, TokenOf("id"), 0), before);
}

void tst_directorypage::togglingOffWritesTheNegationWhenThereIsOne(){
    QCOMPARE(WithTokenState(QStringLiteral("work;Javascript"),
                            TokenOf("javascript"), 0),
             QStringLiteral("work;!Javascript"));
    QCOMPARE(WithTokenState(QStringLiteral("work;Private"),
                            TokenOf("private"), 0),
             QStringLiteral("work;!Private"));
}

void tst_directorypage::togglingOffRemovesTheTokenWhenThereIsNot(){
    QCOMPARE(WithTokenState(QStringLiteral("work;ID"), TokenOf("id"), 0),
             QStringLiteral("work"));
}

void tst_directorypage::aHandTypedSpellingIsRecognizedAndCanonicalized(){
    const QString before = QStringLiteral("work;identification");
    QCOMPARE(TokenState(before, TokenOf("id")), 1);
    QCOMPARE(WithTokenState(before, TokenOf("id"), 1),
             QStringLiteral("work;ID"));
}

void tst_directorypage::acceptsATitleTheRenameDialogWouldAccept_data(){
    QTest::addColumn<QString>("title");
    QTest::addColumn<bool>("valid");

    QTest::newRow("plain")            << "work"        << true;
    QTest::newRow("with tokens")      << "work;ID"     << true;
    QTest::newRow("empty")            << ""            << true;
    QTest::newRow("tokens without a name")  << ";edge" << true;
    QTest::newRow("a nameless negated id")  << ";!ID"  << true;
    QTest::newRow("a nameless id")          << ";ID"        << false;
    QTest::newRow("a nameless id, spelled long") << ";Identify" << false;
    QTest::newRow("a nameless contradiction")    << ";ID;!ID"  << false;
    QTest::newRow("a slash")          << "a/b"         << false;
    QTest::newRow("a backslash")      << "a\\b"        << false;
    QTest::newRow("a question mark")  << "a?"          << false;
    QTest::newRow("an asterisk")      << "a*"          << false;
    QTest::newRow("angle brackets")   << "<a>"         << false;
    QTest::newRow("a quote")          << "a\"b"        << false;
    QTest::newRow("a colon")          << "a:b"         << false;
    QTest::newRow("a pipe")           << "a|b"         << false;
}

void tst_directorypage::acceptsATitleTheRenameDialogWouldAccept(){
    QFETCH(QString, title);
    QFETCH(bool, valid);

    QCOMPARE(IsValidTitle(title), valid);
}

void tst_directorypage::saysWhereAProfileBegins_data(){
    QTest::addColumn<QString>("title");
    QTest::addColumn<bool>("says");

    QTest::newRow("empty")                 << ""                     << false;
    QTest::newRow("a bare name")           << "work"                 << false;
    QTest::newRow("nameless tokens")       << ";edge"                << false;
    QTest::newRow("the canonical word")    << "work;ID"              << true;
    QTest::newRow("a hand-typed spelling") << "work;identification"  << true;
    QTest::newRow("nameless id")           << ";ID"                  << true;
    QTest::newRow("negated only")          << "work;!ID"             << false;
    QTest::newRow("the contradiction is still a boundary")
        << "work;ID;!ID" << true;
    QTest::newRow("a value with a colon is not an id")
        << "work;Proxy 127.0.0.1:8080" << false;
    QTest::newRow("a directory merely named id") << "id" << false;
}

void tst_directorypage::saysWhereAProfileBegins(){
    QFETCH(QString, title);
    QFETCH(bool, says);

    QCOMPARE(SaysId(title), says);
}

void tst_directorypage::namesWrittenInTheIdSpelling(){
    QVERIFY(NameSpellsId(QStringLiteral("id")));
    QVERIFY(NameSpellsId(QStringLiteral("ID")));
    QVERIFY(NameSpellsId(QStringLiteral("Identify")));
    QVERIFY(NameSpellsId(QStringLiteral("identification")));
    QVERIFY(!NameSpellsId(QStringLiteral("work")));
    QVERIFY(!NameSpellsId(QStringLiteral("ids")));
    QVERIFY(!NameSpellsId(QString()));
}

void tst_directorypage::everyTokenHasALabel(){
    foreach(const Token &token, Tokens()){
        QVERIFY2(token.label && token.label[0],
                 QByteArray("no label: ") + token.key);
        QVERIFY2(token.hint, QByteArray("null hint: ") + token.key);
    }
}

void tst_directorypage::namesWhatATokenIsAbout_data(){
    QTest::addColumn<QString>("token");
    QTest::addColumn<QString>("subject");

    QTest::newRow("canonical")     << "Javascript"  << "javascript";
    QTest::newRow("short")         << "js"          << "javascript";
    QTest::newRow("negated")       << "!JavaScript" << "javascript";
    QTest::newRow("the other name")<< "OffTheRecord"<< "private";
    QTest::newRow("noload short")  << "nl"          << "autoload";
    QTest::newRow("right gesture") << "RightGesture" << "rightgesture";
    QTest::newRow("mouse gesture spelling")
        << "!MouseGesture" << "rightgesture";

    QTest::newRow("an encoding")   << "Encoding EUC-JP"      << "encoding";
    QTest::newRow("another encoding") << "Encoding Shift_JIS" << "encoding";
    QTest::newRow("a user agent")  << "UserAgent Chrome"     << "useragent";

    QTest::newRow("a view kind")       << "WebEngine" << "viewkind";
    QTest::newRow("another view kind") << "Local"     << "viewkind";
    QTest::newRow("a short view kind") << "nwv"       << "viewkind";
    QTest::newRow("the native view kind") << "NativeWeb"          << "viewkind";
    QTest::newRow("its quick spelling")   << "QuickNativeWebView" << "viewkind";
    QTest::newRow("the edge view kind") << "Edge"        << "viewkind";
    QTest::newRow("its long spelling")  << "EdgeWebView" << "viewkind";
    QTest::newRow("the shortest edge")  << "e"           << "viewkind";
    QTest::newRow("a short edge")       << "ev"          << "viewkind";

    QTest::newRow("webgl")         << "WebGL"     << "webgl";
    QTest::newRow("spatial navigation") << "Spatial" << "spatialnavigation";

    QTest::newRow("unknown")       << "Frobnicate" << "frobnicate";
    QTest::newRow("unknown negated") << "!Frobnicate" << "frobnicate";
}

void tst_directorypage::namesWhatATokenIsAbout(){
    QFETCH(QString, token);
    QFETCH(QString, subject);

    QCOMPARE(TokenSubject(token), subject);
}

void tst_directorypage::aRowNoKindHereReadsIsTakenOutOfUse(){
    QStringList keys;
    for(const Token &token : Tokens()) keys << QLatin1String(token.key);

    const QStringList edgeSkips = { "image", "plugins", "draggesture" };
    const QStringList nativeSkips = { "id", "private", "rightgesture", "draggesture", "image", "plugins" };
    for(const QString &key : edgeSkips + nativeSkips) QVERIFY2(keys.contains(key), qPrintable(key));

    for(const QString &key : keys){
        QCOMPARE(KindReads(QStringLiteral("Edge"), key), !edgeSkips.contains(key));
        QCOMPARE(KindReads(QStringLiteral("NativeWeb"), key), !nativeSkips.contains(key));
        QVERIFY(KindReads(QStringLiteral("WebEngine"), key));
        QVERIFY(KindReads(QStringLiteral("QuickWebEngine"), key));
        QVERIFY(KindReads(QStringLiteral("Frobnicate"), key));
    }
}

void tst_directorypage::aRowIsInUseWhileAKindBelowReadsIt(){
#if defined(EDGEWEBVIEW) && defined(WEBENGINEVIEW)
    TreeBank::Initialize();
    ViewNode *a = TreeBank::GetViewRoot()->MakeChild();
    a->SetTitle(QStringLiteral("a;Edge"));
    ViewNode *alone = TreeBank::GetViewRoot()->MakeChild();
    alone->SetTitle(QStringLiteral("alone;Edge"));
    ViewNode *b = a->MakeChild();
    b->SetTitle(QStringLiteral("b"));
    ViewNode *c = b->MakeChild();
    c->SetTitle(QStringLiteral("c;WebEngine"));

    auto unreadOf = [](ViewNode *subject){
        const QJsonObject last = Describe(subject).value(QStringLiteral("chain")).toArray().last().toObject();
        QStringList keys;
        for(const QJsonValue &value : last.value(QStringLiteral("unread")).toArray()) keys << value.toString();
        return keys;
    };
    const QStringList edgeSkips = { "draggesture", "image", "plugins" };

    QStringList got = unreadOf(alone);
    got.sort();
    QCOMPARE(got, edgeSkips);
    QVERIFY(Describe(alone).value(QStringLiteral("chain")).toArray().last().toObject()
            .value(QStringLiteral("unreadNote")).toString().contains(QStringLiteral("Edge")));
    QVERIFY(unreadOf(a).isEmpty());
    QVERIFY(unreadOf(b).isEmpty());
    QVERIFY(unreadOf(c).isEmpty());
    const QJsonArray chain = Describe(c).value(QStringLiteral("chain")).toArray();
    for(const QJsonValue &value : chain)
        QVERIFY(!value.toObject().contains(QStringLiteral("unread")));
#else
    QSKIP("needs both Edge and the engine view");
#endif
}

void tst_directorypage::theKindOfViewRowReadsTheWordsItWrites(){
    const QStringList words = ViewKindWords();
    QVERIFY(!words.isEmpty());
    for(const QString &word : words){
        QCOMPARE(ViewKindWordIn(QStringList() << QStringLiteral("ID") << word), word);
        QCOMPARE(ViewKindTokenIn(QStringList() << QStringLiteral("ID") << word), word);
        QCOMPARE(TokenSubject(word), QStringLiteral("viewkind"));
    }
#ifdef WEBENGINEVIEW
    QCOMPARE(ViewKindWordIn(QStringList() << QStringLiteral("Javascript") << QStringLiteral("wev")),
             QStringLiteral("WebEngine"));
    QCOMPARE(ViewKindTokenIn(QStringList() << QStringLiteral("Javascript") << QStringLiteral("wev")),
             QStringLiteral("wev"));
#endif
    foreach(const QStringList &tokens, QList<QStringList>()
            << QStringList()
            << (QStringList() << QStringLiteral("Javascript") << QStringLiteral("Private"))
            << (QStringList() << QStringLiteral("!Edge"))
            << (QStringList() << QStringLiteral("Trident"))){
        QCOMPARE(ViewKindWordIn(tokens), QString());
        QCOMPARE(ViewKindTokenIn(tokens), QString());
    }
}

void tst_directorypage::inheritsSettingBySetting_data(){
    QTest::addColumn<QStringList>("titles");
    QTest::addColumn<QStringList>("tokens");

    QTest::newRow("nothing said anywhere")
        << (QStringList() << "inner" << "outer")
        << QStringList();
    QTest::newRow("only the far one speaks")
        << (QStringList() << "inner" << "outer;!NoAutoLoad")
        << (QStringList() << "!NoAutoLoad");
    QTest::newRow("the near one has the last word on what it mentions")
        << (QStringList() << "inner;NoAutoLoad" << "outer;!NoAutoLoad")
        << (QStringList() << "NoAutoLoad");
    QTest::newRow("a word about something else costs nothing")
        << (QStringList() << "inner;Private" << "outer;!NoAutoLoad")
        << (QStringList() << "Private" << "!NoAutoLoad");
    QTest::newRow("spelling variations still shadow")
        << (QStringList() << "inner;!js" << "outer;Javascript")
        << (QStringList() << "!js");
    QTest::newRow("one kind of view shadows another")
        << (QStringList() << "inner;Local" << "outer;WebEngine")
        << (QStringList() << "Local");
    QTest::newRow("the edge view shadows another kind")
        << (QStringList() << "inner;Edge" << "outer;WebEngine")
        << (QStringList() << "Edge");
    QTest::newRow("the shortest edge still shadows")
        << (QStringList() << "inner;e" << "outer;WebEngine")
        << (QStringList() << "e");
    QTest::newRow("three deep, each about its own")
        << (QStringList() << "a;Private" << "b;!Image" << "c;ID")
        << (QStringList() << "Private" << "!Image" << "ID");
}

void tst_directorypage::inheritsSettingBySetting(){
    QFETCH(QStringList, titles);
    QFETCH(QStringList, tokens);

    QCOMPARE(InheritTokens(titles), tokens);
}

void tst_directorypage::aDirectoryKeepsBothWordsOfItsOwn(){
    const QStringList titles = QStringList()
        << "inner;Javascript;!Javascript" << "outer;js";
    QCOMPARE(InheritTokens(titles),
             QStringList() << "Javascript" << "!Javascript");
}

void tst_directorypage::readsOneSettingOutOfTheWholeSet_data(){
    QTest::addColumn<QStringList>("set");
    QTest::addColumn<QString>("pattern");
    QTest::addColumn<int>("state");

    const QString js = QStringLiteral("[jJ](?:ava)?[sS](?:cript)?");

    QTest::newRow("not mentioned")
        << (QStringList() << "Private") << js << -1;
    QTest::newRow("in force")
        << (QStringList() << "Javascript") << js << 1;
    QTest::newRow("turned off")
        << (QStringList() << "!js") << js << 0;
    QTest::newRow("the negation wins")
        << (QStringList() << "!Javascript" << "Javascript") << js << 0;
    QTest::newRow("and in the other order too")
        << (QStringList() << "Javascript" << "!Javascript") << js << 0;
    QTest::newRow("words about other things are stepped over")
        << (QStringList() << "Private" << "!Image" << "js") << js << 1;
    QTest::newRow("either spelling answers")
        << (QStringList() << "!DragHack")
        << QStringLiteral("[dD](?:rag)?[hH](?:ack)?|[dD](?:rag)?[gG](?:esture)?")
        << 0;
}

void tst_directorypage::readsOneSettingOutOfTheWholeSet(){
    QFETCH(QStringList, set);
    QFETCH(QString, pattern);
    QFETCH(int, state);

    QCOMPARE(StateIn(set, pattern), state);
}

void tst_directorypage::saysWhichSettingsAnEditChanged_data(){
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    QTest::addColumn<QStringList>("changed");

    QTest::newRow("nothing changed")
        << "work;Private" << "work;Private" << QStringList();
    QTest::newRow("only the name changed")
        << "work;Private" << "home;Private" << QStringList();
    QTest::newRow("a setting turned on")
        << "work" << "work;!Javascript" << (QStringList() << "!Javascript");
    QTest::newRow("a setting turned round")
        << "work;Javascript" << "work;!Javascript"
        << (QStringList() << "!Javascript");
    QTest::newRow("a setting let go")
        << "work;!Javascript" << "work" << QStringList();
    QTest::newRow("one changed, one left alone")
        << "work;Private;Javascript" << "work;Private;!Javascript"
        << (QStringList() << "!Javascript");
    QTest::newRow("respelled")
        << "work;js" << "work;Javascript" << QStringList();
    QTest::newRow("a value changed")
        << "work;Encoding EUC-JP" << "work;Encoding Shift_JIS"
        << (QStringList() << "Encoding Shift_JIS");
}

void tst_directorypage::saysWhichSettingsAnEditChanged(){
    QFETCH(QString, before);
    QFETCH(QString, after);
    QFETCH(QStringList, changed);

    QCOMPARE(ChangedWords(before, after), changed);
}

void tst_directorypage::takesOutOnlyWhatWouldStopTheChange_data(){
    QTest::addColumn<QString>("title");
    QTest::addColumn<QStringList>("changed");
    QTest::addColumn<QString>("after");

    const QStringList jsOff = QStringList() << "!Javascript";

    QTest::newRow("says nothing about it")
        << "inner" << jsOff << "inner";
    QTest::newRow("says something else entirely")
        << "inner;Private" << jsOff << "inner;Private";
    QTest::newRow("says the same thing")
        << "inner;!Javascript" << jsOff << "inner;!Javascript";
    QTest::newRow("says it in another spelling")
        << "inner;!js" << jsOff << "inner;!js";

    QTest::newRow("says the opposite")
        << "inner;Javascript" << jsOff << "inner";
    QTest::newRow("keeps everything else it says")
        << "inner;Private;Javascript;Image" << jsOff << "inner;Private;Image";
    QTest::newRow("another word for a setting answered by a word")
        << "inner;Local" << (QStringList() << "WebEngine") << "inner";
}

void tst_directorypage::takesOutOnlyWhatWouldStopTheChange(){
    QFETCH(QString, title);
    QFETCH(QStringList, changed);
    QFETCH(QString, after);

    QCOMPARE(TitleFollowing(title, changed), after);
}

void tst_directorypage::theSectionShowsASubjectAndTheWayDown(){
    TreeBank::Initialize();
    ViewNode *a = TreeBank::GetViewRoot()->MakeChild();
    a->SetTitle(QStringLiteral("a"));
    ViewNode *b = a->MakeChild();
    b->SetTitle(QStringLiteral("b;!Images"));
    ViewNode *tab = b->MakeChild();
    tab->SetHoldView(true);

    const QJsonObject aboutA = Describe(a);
    const QJsonArray chainA = aboutA.value(QStringLiteral("chain")).toArray();
    QCOMPARE(chainA.last().toObject().value(QStringLiteral("name")).toString(), QStringLiteral("a"));
    QCOMPARE(aboutA.value(QStringLiteral("current")).toString(),
             chainA.last().toObject().value(QStringLiteral("id")).toString());
    const QJsonArray children = aboutA.value(QStringLiteral("children")).toArray();
    QCOMPARE(children.size(), 1);
    QCOMPARE(children.first().toObject().value(QStringLiteral("name")).toString(), QStringLiteral("b"));

    const QJsonObject aboutTab = Describe(tab);
    QCOMPARE(aboutTab.value(QStringLiteral("chain")).toArray().last().toObject()
             .value(QStringLiteral("name")).toString(), QStringLiteral("b"));
    QVERIFY(aboutTab.value(QStringLiteral("children")).toArray().isEmpty());

    QStringList outline;
    for(const QJsonValue &value : aboutTab.value(QStringLiteral("tree")).toArray()){
        const QJsonObject entry = value.toObject();
        outline << QString::number(entry.value(QStringLiteral("depth")).toInt()) +
                   entry.value(QStringLiteral("name")).toString();
    }
    QVERIFY(outline.size() >= 3);
    QVERIFY(outline.contains(QStringLiteral("1a")));
    QVERIFY(outline.contains(QStringLiteral("2b")));
    QCOMPARE(outline.indexOf(QStringLiteral("2b")), outline.indexOf(QStringLiteral("1a")) + 1);

    const QString idOfB = children.first().toObject().value(QStringLiteral("id")).toString();
    QCOMPARE(FindDirectory(idOfB), b);
    QVERIFY(!FindDirectory(Describe(TreeBank::GetTrashRoot()).value(QStringLiteral("current")).toString()));
    QVERIFY(!FindDirectory(QStringLiteral("ffffffff")));
}

void tst_directorypage::whatWasLeftToShowIsTakenOnce(){
    TreeBank::Initialize();
    ViewNode *a = TreeBank::GetViewRoot()->MakeChild();
    a->SetTitle(QStringLiteral("a"));

    SetPendingSubject(a);
    QCOMPARE(TakePendingSubject(), a);
    QVERIFY(!TakePendingSubject());

    SetPendingSubject(a);
    ClearPendingSubject();
    QVERIFY(!TakePendingSubject());
}

void tst_directorypage::aRefusedRenameReturnsAnError(){
    TreeBank::Initialize();
    ViewNode *a = TreeBank::GetViewRoot()->MakeChild();
    ViewNode *b = TreeBank::GetViewRoot()->MakeChild();
    const QString title = QStringLiteral("duplicate-test;ID");
    a->SetTitle(title);
    b->SetTitle(title);
    const QString id = Describe(a).value(QStringLiteral("current")).toString();
    const QByteArray reply = HandleSet(QJsonObject{
        {QStringLiteral("node"), id}, {QStringLiteral("name"), QStringLiteral("refused-new")},
        {QStringLiteral("tokens"), QJsonArray{QStringLiteral("ID")}}});
    QVERIFY(QJsonDocument::fromJson(reply).object().contains(QStringLiteral("error")));
    QCOMPARE(a->GetTitle(), title);
}

#ifdef WEBENGINEVIEW
void tst_directorypage::aRenameWaitsForTheProfile_data(){
    QTest::addColumn<QString>("before");
    QTest::newRow("explicit ID") << QStringLiteral("rename-wait-test;ID");
    QTest::newRow("ID in the name") << QStringLiteral("Identify");
}

void tst_directorypage::aRenameWaitsForTheProfile(){
    QFETCH(QString, before);
    TreeBank::Initialize();
    ViewNode *node = TreeBank::GetViewRoot()->MakeChild();
    const QString from = TitleName(before);
    const QString to = QStringLiteral("rename-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    QTemporaryDir dir;
    const QString oldPath = dir.filePath(NetworkController::ProfileStorageName(from));
    const QString newPath = dir.filePath(NetworkController::ProfileStorageName(to));
    NetworkAccessManager *old = NetworkController::GetNetworkAccessManager(from);
    QWebEngineProfile *profile = old->GetProfile(false);
    profile->setPersistentStoragePath(dir.filePath(QStringLiteral("engine-storage")));
    connect(profile, &QObject::destroyed, [oldPath](){
        QDir().mkpath(oldPath);
        QFile file(oldPath + QStringLiteral("/last-state"));
        if(file.open(QIODevice::WriteOnly)) file.write("last");
    });
    const QString after = to + QStringLiteral(";ID");
    node->SetTitle(after);
    QVERIFY(TreeBank::ReconfigureDirectory(node, before, after));
    QTRY_VERIFY(!TreeBank::IsMovingSpace());
    QVERIFY(!NetworkController::FindNetworkAccessManager(from));
    QVERIFY(NetworkController::FindNetworkAccessManager(to));
    QVERIFY(QFileInfo::exists(newPath + QStringLiteral("/last-state")));
    QVERIFY(!QFileInfo::exists(oldPath));
}

namespace {
    int DiskProfilesOf(const QString &id){
        int count = 0;
        foreach(QObject *object, NetworkController::SpaceProfiles(id))
            if(QWebEngineProfile *profile = qobject_cast<QWebEngineProfile*>(object))
                if(!profile->isOffTheRecord()) count++;
        return count;
    }
}

void tst_directorypage::takingAnIdOffLetsTheSpaceGo(){
    TreeBank::Initialize();
    ViewNode *node = TreeBank::GetViewRoot()->MakeChild();
    const QString name = QStringLiteral("kill-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString with = name + QStringLiteral(";ID");
    node->SetTitle(with);
    QPointer<NetworkAccessManager> old(NetworkController::GetNetworkAccessManager(name));
    QPointer<QWebEngineProfile> profile(old->GetProfile(false));

    node->SetTitle(name);
    QVERIFY(TreeBank::ReconfigureDirectory(node, with, name));
    QTRY_VERIFY(!TreeBank::IsMovingSpace());
    QVERIFY(!NetworkController::FindNetworkAccessManager(name));
    QTRY_VERIFY(!old && !profile);
    QTRY_VERIFY(!NetworkController::StorageInUse(name));

    node->SetTitle(with);
    QVERIFY(TreeBank::ReconfigureDirectory(node, name, with));
    QVERIFY(NetworkController::FindNetworkAccessManager(name));
    QCOMPARE(DiskProfilesOf(name), 1);
}

void tst_directorypage::takingAnIdOffKeepsASpaceAnotherDirectoryIs(){
    TreeBank::Initialize();
    const QString name = QStringLiteral("kept-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString with = name + QStringLiteral(";ID");
    ViewNode *a = TreeBank::GetViewRoot()->MakeChild();
    ViewNode *b = TreeBank::GetViewRoot()->MakeChild();
    a->SetTitle(with);
    b->SetTitle(with);
    NetworkAccessManager *nam = NetworkController::GetNetworkAccessManager(name);

    a->SetTitle(name);
    QVERIFY(TreeBank::ReconfigureDirectory(a, with, name));
    QVERIFY(!TreeBank::IsMovingSpace());
    QCOMPARE(NetworkController::FindNetworkAccessManager(name), nam);
    QVERIFY(!NetworkController::StorageInUse(name));
}

void tst_directorypage::puttingAnIdOnJoinsTheSpaceOfThatName(){
    TreeBank::Initialize();
    const QString name = QStringLiteral("join-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString with = name + QStringLiteral(";ID");
    ViewNode *a = TreeBank::GetViewRoot()->MakeChild();
    ViewNode *b = TreeBank::GetViewRoot()->MakeChild();
    a->SetTitle(with);
    b->SetTitle(name);
    NetworkAccessManager *nam = NetworkController::GetNetworkAccessManager(name);

    b->SetTitle(with);
    QVERIFY(TreeBank::ReconfigureDirectory(b, name, with));
    QCOMPARE(NetworkController::FindNetworkAccessManager(name), nam);
    QVERIFY(!NetworkController::StorageInUse(name));
    QCOMPARE(DiskProfilesOf(name), 1);
}

void tst_directorypage::aStorageStillOpenIsNotOpenedAgain(){
    TreeBank::Initialize();
    const QString name = QStringLiteral("open-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString with = name + QStringLiteral(";ID");
    NetworkController::GetNetworkAccessManager(name);
    NetworkController::KillNetworkAccessManager(name);
    QVERIFY(NetworkController::StorageInUse(name));

    ViewNode *node = TreeBank::GetViewRoot()->MakeChild();
    node->SetTitle(with);
    QVERIFY(!TreeBank::ReconfigureDirectory(node, name, with));
    QCOMPARE(node->GetTitle(), name);
    QVERIFY(!NetworkController::FindNetworkAccessManager(name));
    QCOMPARE(DiskProfilesOf(name), 1);
}

void tst_directorypage::aMergedSpaceIsLetGoOfAndItsJarJoins(){
    TreeBank::Initialize();
    const QString a = QStringLiteral("merge-a-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString b = QStringLiteral("merge-b-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    ViewNode *from = TreeBank::GetViewRoot()->MakeChild();
    ViewNode *into = TreeBank::GetViewRoot()->MakeChild();
    from->SetTitle(a + QStringLiteral(";ID"));
    into->SetTitle(b + QStringLiteral(";ID"));
    QNetworkCookie cookie(QByteArrayLiteral("carried"), QByteArrayLiteral("1"));
    cookie.setDomain(QStringLiteral("example.com"));
    cookie.setExpirationDate(QDateTime::currentDateTime().addDays(1));
    QPointer<NetworkAccessManager> old(NetworkController::GetNetworkAccessManager(a));
    old->GetNetworkCookieJar()->SetAllCookies(QList<QNetworkCookie>() << cookie);
    NetworkAccessManager *target = NetworkController::GetNetworkAccessManager(b);

    from->SetTitle(b + QStringLiteral(";ID"));
    QVERIFY(TreeBank::ReconfigureDirectory(from, a + QStringLiteral(";ID"), b + QStringLiteral(";ID")));
    QTRY_VERIFY(!TreeBank::IsMovingSpace());
    QCOMPARE(NetworkController::FindNetworkAccessManager(b), target);
    QVERIFY(!NetworkController::FindNetworkAccessManager(a));
    QCOMPARE(target->GetNetworkCookieJar()->GetAllCookies().size(), 1);
    QTRY_VERIFY(!old);
    QTRY_VERIFY(!NetworkController::StorageInUse(a));
}

void tst_directorypage::aMergeLeavesASpaceAnotherDirectoryIs(){
    TreeBank::Initialize();
    const QString a = QStringLiteral("merge-kept-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString b = QStringLiteral("merge-into-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    ViewNode *from = TreeBank::GetViewRoot()->MakeChild();
    ViewNode *other = TreeBank::GetViewRoot()->MakeChild();
    ViewNode *into = TreeBank::GetViewRoot()->MakeChild();
    from->SetTitle(a + QStringLiteral(";ID"));
    other->SetTitle(a + QStringLiteral(";ID"));
    into->SetTitle(b + QStringLiteral(";ID"));
    NetworkAccessManager *kept = NetworkController::GetNetworkAccessManager(a);
    NetworkController::GetNetworkAccessManager(b);

    from->SetTitle(b + QStringLiteral(";ID"));
    QVERIFY(TreeBank::ReconfigureDirectory(from, a + QStringLiteral(";ID"), b + QStringLiteral(";ID")));
    QTRY_VERIFY(!TreeBank::IsMovingSpace());
    QCOMPARE(NetworkController::FindNetworkAccessManager(a), kept);
    QVERIFY(!NetworkController::StorageInUse(a));
}

void tst_directorypage::anUnusedProfileIsDeletedAndAUsedOneIsNot(){
    TreeBank::Initialize();
    const QString lost = NetworkController::ProfileStorageName(QStringLiteral("profile-test-lost"));
    const QString lostPath = Application::DataDirectory() + QStringLiteral("webengine/") + lost;
    QDir().mkpath(lostPath + QStringLiteral("/inner"));
    { QFile file(lostPath + QStringLiteral("/inner/data")); QVERIFY(file.open(QIODevice::WriteOnly)); file.write("x");}

    ViewNode *node = TreeBank::GetViewRoot()->MakeChild();
    node->SetTitle(QStringLiteral("profile-test-used;ID"));
    const QString used = NetworkController::ProfileStorageName(QStringLiteral("profile-test-used"));
    const QString usedPath = Application::DataDirectory() + QStringLiteral("webenginecache/") + used;
    QDir().mkpath(usedPath);

    QCOMPARE(Profiles::Remove(used), QStringLiteral("in use"));
    QVERIFY(QFileInfo::exists(usedPath));
    QVERIFY(!Profiles::Remove(QStringLiteral("../") + lost).isEmpty());
    {
        DownloadItem *running = new DownloadItem(static_cast<QObject*>(nullptr));
        QCOMPARE(Profiles::Remove(lost), QStringLiteral("busy"));
        delete running;
        QVERIFY(QFileInfo::exists(lostPath));
    }
    {
        const QString name = QStringLiteral("profile-test-going");
        const QString going = NetworkController::ProfileStorageName(name);
        const QString goingPath = Application::DataDirectory() + QStringLiteral("webenginecache/") + going;
        QDir().mkpath(goingPath);
        QObject *still = new QObject();
        NetworkController::NoteReleasing(name, still);
        QCOMPARE(Profiles::Remove(going), QStringLiteral("closing"));
        QVERIFY(QFileInfo::exists(goingPath));
        delete still;
        QVERIFY(NetworkController::StorageInUse(name) == false);
        QDir(goingPath).removeRecursively();
    }
    QVERIFY(Profiles::Remove(lost).isEmpty());
    QTRY_VERIFY_WITH_TIMEOUT(!Profiles::Removing(), 15000);
    QVERIFY(!QFileInfo::exists(lostPath));

    QVERIFY2(!QDir::fromNativeSeparators(NetworkController::WidgetStorageDirectory()).contains(QStringLiteral("/vanilla/")),
             qPrintable(NetworkController::WidgetStorageDirectory()));
    const QString closing = QStringLiteral("profile-test-closing");
    const QString closingPath = Application::DataDirectory() + QStringLiteral("webenginecache/")
        + NetworkController::ProfileStorageName(closing);
    QDir().mkpath(closingPath);
    QObject *still = new QObject();
    NetworkController::NoteReleasing(closing, still);
    QStringList many;
    for(int i = 0; i < 3; i++){
        const QString path = Application::DataDirectory() + QStringLiteral("webengine/")
            + NetworkController::ProfileStorageName(QStringLiteral("profile-test-many-%1").arg(i));
        QDir().mkpath(path);
        many << path;
    }
    QVERIFY(Profiles::RemoveAll().isEmpty());
    QVERIFY(Profiles::Removing());
    QCOMPARE(Profiles::Remove(NetworkController::ProfileStorageName(QStringLiteral("profile-test-many-2"))),
             QStringLiteral("busy"));
    QTRY_VERIFY_WITH_TIMEOUT(!Profiles::Removing(), 15000);
    for(const QString &path : std::as_const(many)) QVERIFY(!QFileInfo::exists(path));
    QVERIFY(QFileInfo::exists(closingPath));
    delete still;
    QDir(closingPath).removeRecursively();
    QVERIFY(QFileInfo::exists(usedPath));
    QDir(usedPath).removeRecursively();
}

int main(int argc, char **argv){
    QtWebEngineQuick::initialize();
    QApplication application(argc, argv);
    tst_directorypage test;
    return QTest::qExec(&test, argc, argv);
}
#else
QTEST_MAIN(tst_directorypage)
#endif
#include "tst_directorypage.moc"
