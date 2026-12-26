#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QDir>
#include <QDirIterator>
#include <QTemporaryDir>
#include <QUuid>

#ifdef WEBENGINEVIEW
#  include <QtWebEngineQuick>
#  include <QWebEngineProfile>
#  include <QWebEngineSettings>
#  include <QQuickWebEngineProfile>
#  include "settingspage.hpp"
#  include "extensionhost.hpp"
#endif

#include "application.hpp"
#include "networkcontroller.hpp"
#include "profiles.hpp"
#include "treebank.hpp"
#include "view.hpp"

class tst_engineputoff : public QObject {
    Q_OBJECT

private slots:
#ifdef WEBENGINEVIEW
    void init();
    void cleanup();
    void nothingOfAnEdgeRunMakesAProfile();
    void theDefaultProfileIsAskedForInOnePlace();
    void theRulesAreInForceForTheFirstPage();
    void theFirstToWantOneHasAllOfThemMade();
    void whoeverAsksBringsItUp_data();
    void whoeverAsksBringsItUp();
    void clearingReachesARequestUnderWay();
    void theSettingsArePutToItWhenItComes();
    void savingWithoutItKeepsWhatTheSettingsSay();
    void theDefaultsReadFromTheSettingsAreTheEngines();
    void aMovedManagerKeepsTheNameItWasMadeFor();
    void aSpaceDeletedWithoutAProfileTakesItsCookies();
    void aSpaceRenamedWithoutAProfileTakesItsDataAlong();
private:
    int Made() const;
#endif
};

#ifdef WEBENGINEVIEW
namespace {
    const QString A = QStringLiteral("putoff-a"), B = QStringLiteral("putoff-b");
}

int tst_engineputoff::Made() const {
    int made = 0;
    for(const QString &id : {A, B})
        if(NetworkAccessManager *nam = NetworkController::FindNetworkAccessManager(id)) made += nam->Profiles().size();
    return made;
}

void tst_engineputoff::init(){
    QVERIFY(NetworkController::AllNetworkAccessManager().isEmpty());
    NetworkController::PutOffEngine();
    QVERIFY(!NetworkController::EngineIsUp());
    NetworkController::GetNetworkAccessManager(A);
    NetworkController::GetNetworkAccessManager(B);
}

void tst_engineputoff::cleanup(){
    for(const QString &id : NetworkController::AllNetworkAccessManager().keys()){
        NetworkController::ReleaseSpace(id);
        NetworkController::DropHeldCookies(id);
    }
    QTRY_VERIFY(!NetworkController::StorageInUse(A) && !NetworkController::StorageInUse(B));
}

void tst_engineputoff::nothingOfAnEdgeRunMakesAProfile(){
    NetworkAccessManager *nam = NetworkController::FindNetworkAccessManager(A);
    delete nam->Fetch(QNetworkRequest(BLANK_URL));
    QNetworkRequest edge(QUrl(QStringLiteral("http://127.0.0.1:1/")));
    NetworkAccessManager::SetEdgeAccess(edge, NetworkAccessManager::EdgeAccess());
    delete nam->Fetch(edge);
    QNetworkRequest said(QUrl(QStringLiteral("http://127.0.0.1:1/")));
    said.setRawHeader("User-Agent", "Said/1");
    delete nam->Fetch(said);
    nam->SetUserAgent(QStringLiteral("ua Firefox"));
    View::LoadSettings();
    View::SaveSettings();
    NetworkController::ApplyAcceptLanguage();
    QVERIFY(NetworkController::SpaceProfiles(A).isEmpty());
    QVERIFY(!NetworkController::StorageInUse(A));
    QVERIFY(!NetworkController::EngineIsUp());
    QCOMPARE(Made(), 0);
}

void tst_engineputoff::theDefaultProfileIsAskedForInOnePlace(){
    QStringList asking;
    QDirIterator it(QStringLiteral(VANILLA_SOURCE_DIR), {QStringLiteral("*.cpp"), QStringLiteral("*.hpp")},
                    QDir::Files, QDirIterator::Subdirectories);
    while(it.hasNext()){
        QFile file(it.next());
        QVERIFY(file.open(QIODevice::ReadOnly));
        for(int n = QString::fromUtf8(file.readAll()).count(QStringLiteral("QWebEngineProfile::defaultProfile()")); n > 0; n--)
            asking << it.fileName();
    }
    QCOMPARE(asking, QStringList({QStringLiteral("view.cpp"), QStringLiteral("view.cpp"), QStringLiteral("view.cpp")}));
}

void tst_engineputoff::theRulesAreInForceForTheFirstPage(){
    QTemporaryDir dir;
    const auto write = [&dir](const QString &name, const QByteArray &bytes){
        QFile file(dir.filePath(name));
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
    };
    QVERIFY(write(QStringLiteral("manifest.json"),
                  R"({"manifest_version": 3, "name": "putoff", "version": "1", "permissions": ["declarativeNetRequest"],
                      "declarative_net_request": {"rule_resources": [{"id": "one", "enabled": true, "path": "rules.json"}]}})"));
    QByteArray rules = "[";
    for(int i = 1; i <= 20000; i++)
        rules += (i > 1 ? "," : "") + QByteArray("{\"id\":") + QByteArray::number(i)
            + ",\"action\":{\"type\":\"block\"},\"condition\":{\"urlFilter\":\"||blocked" + QByteArray::number(i) + ".test^\"}}";
    QVERIFY(write(QStringLiteral("rules.json"), rules + "]"));
    Settings &s = Application::GlobalSettings();
    const QString key = QStringLiteral("network/@Extensions");
    s.setValue(key, QStringList(dir.path()));
    const auto restore = qScopeGuard([&](){ s.remove(key); ExtensionNetRules::Reload(); ExtensionNetRules::WaitForLoads();});

    QVERIFY(!ExtensionNetRules::Current() || !ExtensionNetRules::Current()->Count());
    NetworkController::BringUpEngine();
    NetworkController::FindNetworkAccessManager(A)->GetProfile(false);
    QVERIFY(ExtensionNetRules::Current());
    QCOMPARE(ExtensionNetRules::Current()->Count(), 20000);
}

void tst_engineputoff::theFirstToWantOneHasAllOfThemMade(){
    QWebEngineProfile *profile = NetworkController::FindNetworkAccessManager(A)->GetProfile(false);
    QVERIFY(profile);
    QVERIFY(NetworkController::EngineIsUp());
    QCOMPARE(Made(), 2);
    QCOMPARE(profile->storageName(), NetworkController::ProfileStorageName(A));
    QCOMPARE(NetworkController::FindNetworkAccessManager(A)->GetProfile(false), profile);
    NetworkController::BringUpEngine();
    QCOMPARE(Made(), 2);
    QCOMPARE(NetworkController::GetNetworkAccessManager(QStringLiteral("putoff-later"))->Profiles().size(), 1);
}

void tst_engineputoff::whoeverAsksBringsItUp_data(){
    QTest::addColumn<int>("who");
    QTest::newRow("a private view") << 0;
    QTest::newRow("a quick view") << 1;
    QTest::newRow("a private quick view") << 2;
    QTest::newRow("the developer tools") << 3;
    QTest::newRow("a request which says nothing") << 4;
    QTest::newRow("clearing the cookies") << 5;
    QTest::newRow("clearing the cache") << 6;
    QTest::newRow("clearing the visited links") << 7;
}

void tst_engineputoff::whoeverAsksBringsItUp(){
    QFETCH(int, who);
    NetworkAccessManager *nam = NetworkController::FindNetworkAccessManager(A);
    switch(who){
    case 0: QVERIFY(nam->GetProfile(true)->isOffTheRecord()); break;
    case 1: QVERIFY(NetworkController::QuickProfile(A)); break;
    case 2: QVERIFY(NetworkController::QuickPrivateProfile(A)); break;
    case 3: QVERIFY(NetworkController::InspectorProfile()); break;
    case 4: delete nam->Fetch(QNetworkRequest(QUrl(QStringLiteral("http://127.0.0.1:1/")))); break;
    case 5: NetworkController::ClearCookies(); break;
    case 6: {
        NetworkController::ClearHttpCache();
        QSignalSpy cleared(nam->Profiles().first(), &QWebEngineProfile::clearHttpCacheCompleted);
        QVERIFY(cleared.wait(10000));
        QTest::qWait(300);
        break;
    }
    case 7: NetworkController::ClearVisitedLinks(); break;
    }
    QVERIFY(NetworkController::EngineIsUp());
    QCOMPARE(Made(), who == 0 ? 3 : 2);
}

void tst_engineputoff::clearingReachesARequestUnderWay(){
    NetworkAccessManager *nam = NetworkController::FindNetworkAccessManager(A);
    const QUrl url(QStringLiteral("http://127.0.0.1:1/"));
    QNetworkCookie cookie("held", "1");
    cookie.setDomain(QStringLiteral("127.0.0.1"));
    cookie.setPath(QStringLiteral("/"));
    QNetworkRequest edge(url);
    NetworkAccessManager::EdgeAccess access;
    access.cookies << cookie;
    NetworkAccessManager::SetEdgeAccess(edge, access);
    QNetworkReply *reply = nam->Fetch(edge);
    QNetworkCookieJar *jar = reply->manager()->cookieJar();
    QVERIFY(jar != nam->cookieJar());
    QVERIFY(jar->cookiesForUrl(url).contains(cookie));
    NetworkController::ClearCookies();
    QVERIFY(!jar->cookiesForUrl(url).contains(cookie));
    delete reply;
}

void tst_engineputoff::theSettingsArePutToItWhenItComes(){
    QWebEngineSettings *engine = QWebEngineProfile::defaultProfile()->settings();
    Settings &s = Application::GlobalSettings();
    const QString key = QStringLiteral("webview/preferences/AutoLoadImages");
    engine->setAttribute(QWebEngineSettings::AutoLoadImages, true);
    s.setValue(key, false);
    const auto restore = qScopeGuard([&](){ s.remove(key); View::LoadEngineSettings();});
    View::LoadSettings();
    QVERIFY(engine->testAttribute(QWebEngineSettings::AutoLoadImages));
    NetworkController::BringUpEngine();
    QVERIFY(!engine->testAttribute(QWebEngineSettings::AutoLoadImages));
}

void tst_engineputoff::savingWithoutItKeepsWhatTheSettingsSay(){
    Settings &s = Application::GlobalSettings();
    const QString encoding = QStringLiteral("webview/detail/DefaultTextEncoding");
    const QString policy = QStringLiteral("webview/detail/UnknownUrlSchemePolicy");
    s.setValue(encoding, QStringLiteral("EUC-JP"));
    s.setValue(policy, QStringLiteral("DisallowUnknownUrlSchemes"));
    const auto restore = qScopeGuard([&](){ s.remove(encoding); s.remove(policy); View::LoadEngineSettings();});
    View::LoadSettings();
    View::SaveSettings();
    QCOMPARE(s.value(encoding).toString(), QStringLiteral("EUC-JP"));
    QCOMPARE(s.value(policy).toString(), QStringLiteral("DisallowUnknownUrlSchemes"));
}

void tst_engineputoff::theDefaultsReadFromTheSettingsAreTheEngines(){
    Settings &s = Application::GlobalSettings();
    for(const char *name : {"JavascriptEnabled", "ErrorPageEnabled", "LocalStorageEnabled", "AutoLoadImages", "PluginsEnabled"})
        s.remove(QStringLiteral("webview/preferences/") + QLatin1String(name));
    NetworkController::BringUpEngine();
    const QWebEngineSettings *engine = QWebEngineProfile::defaultProfile()->settings();
    QVERIFY(engine->testAttribute(QWebEngineSettings::JavascriptEnabled));
    QVERIFY(engine->testAttribute(QWebEngineSettings::ErrorPageEnabled));
    QVERIFY(engine->testAttribute(QWebEngineSettings::LocalStorageEnabled));
    QVERIFY(engine->testAttribute(QWebEngineSettings::AutoLoadImages));
    QVERIFY(engine->testAttribute(QWebEngineSettings::PluginsEnabled));
}

void tst_engineputoff::aMovedManagerKeepsTheNameItWasMadeFor(){
    const QString to = QStringLiteral("putoff-moved");
    NetworkAccessManager *nam = NetworkController::MoveNetworkAccessManager(A, to, QStringList());
    QCOMPARE(NetworkController::FindNetworkAccessManager(A), nullptr);
    QVERIFY(NetworkController::StorageInUse(A));
    QCOMPARE(nam->GetProfile(false)->storageName(), NetworkController::ProfileStorageName(A));
    NetworkController::ReleaseSpace(A);
}

void tst_engineputoff::aSpaceDeletedWithoutAProfileTakesItsCookies(){
    if(!TreeBank::GetViewRoot()) TreeBank::Initialize();
    QVERIFY(!NetworkController::EngineIsUp());
    QNetworkCookie cookie("session", "1");
    cookie.setDomain(QStringLiteral("example.com"));
    cookie.setExpirationDate(QDateTime::currentDateTimeUtc().addDays(1));
    NetworkController::FindNetworkAccessManager(A)->GetNetworkCookieJar()->SetAllCookies({cookie});
    QVERIFY(NetworkController::CookieSnapshot().contains("session"));
    const QString storage = NetworkController::ProfileStorageName(A);
    const QString path = Application::DataDirectory() + QStringLiteral("webenginecache/") + storage;
    QVERIFY(QDir().mkpath(path));

    QCOMPARE(Profiles::Remove(storage), QString());
    QTRY_VERIFY_WITH_TIMEOUT(!Profiles::Removing(), 15000);
    QVERIFY(!QFileInfo::exists(path));
    QCOMPARE(NetworkController::FindNetworkAccessManager(A), nullptr);
    QVERIFY(!NetworkController::CookieSnapshot().contains("session"));
    QVERIFY(!NetworkController::KnownSpaceNames().contains(A));
    QVERIFY(!NetworkController::EngineIsUp());
}

void tst_engineputoff::aSpaceRenamedWithoutAProfileTakesItsDataAlong(){
    if(!TreeBank::GetViewRoot()) TreeBank::Initialize();
    const QString from = QStringLiteral("putoff-from-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString to = QStringLiteral("putoff-to-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const auto paths = [](const QString &id){
        const QString name = NetworkController::ProfileStorageName(id);
        return QStringList{NetworkController::WidgetStorageDirectory() + name,
                           Application::DataDirectory() + QStringLiteral("webenginecache/") + name};
    };
    for(const QString &path : paths(from)){
        QVERIFY(QDir().mkpath(path));
        QFile file(path + QStringLiteral("/kept"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("kept");
    }
    const auto remove = qScopeGuard([&](){ for(const QString &path : paths(from) + paths(to)) QDir(path).removeRecursively();});
    ViewNode *node = TreeBank::GetViewRoot()->MakeChild();
    const QString before = from + QStringLiteral(";ID"), after = to + QStringLiteral(";ID");
    node->SetTitle(before);
    QNetworkCookie cookie("session", "1");
    cookie.setDomain(QStringLiteral("example.com"));
    NetworkController::GetNetworkAccessManager(from)->GetNetworkCookieJar()->SetAllCookies({cookie});

    node->SetTitle(after);
    QVERIFY(TreeBank::ReconfigureDirectory(node, before, after));
    QTRY_VERIFY_WITH_TIMEOUT(!TreeBank::IsMovingSpace(), 15000);
    QCOMPARE(node->GetTitle(), after);
    QVERIFY(!NetworkController::EngineIsUp());
    for(const QString &path : paths(from)) QVERIFY2(!QFileInfo::exists(path), qPrintable(path));
    for(const QString &path : paths(to)) QVERIFY2(QFileInfo::exists(path + QStringLiteral("/kept")), qPrintable(path));
    QCOMPARE(NetworkController::FindNetworkAccessManager(from), nullptr);
    NetworkAccessManager *nam = NetworkController::FindNetworkAccessManager(to);
    QVERIFY(nam);
    QCOMPARE(nam->GetNetworkCookieJar()->GetPersistableCookies().size(), 1);

    QWebEngineProfile *profile = nam->GetProfile(false);
    QCOMPARE(profile->storageName(), NetworkController::ProfileStorageName(to));
    QCOMPARE(QFileInfo(profile->persistentStoragePath()).absoluteFilePath(), QFileInfo(paths(to).first()).absoluteFilePath());
    QVERIFY(!QFileInfo::exists(paths(from).first()));
    NetworkController::ReleaseSpace(to);
    NetworkController::DropHeldCookies(to);
    QTRY_VERIFY(!NetworkController::StorageInUse(to));
}

int main(int argc, char **argv){
    SettingsSchemeHandler::RegisterScheme();
    ExtensionHost::RegisterScheme();
    QtWebEngineQuick::initialize();
    QApplication application(argc, argv);
    tst_engineputoff test;
    return QTest::qExec(&test, argc, argv);
}
#else
QTEST_MAIN(tst_engineputoff)
#endif

#include "tst_engineputoff.moc"
