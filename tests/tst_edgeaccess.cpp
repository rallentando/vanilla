#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>

#ifdef WEBENGINEVIEW
#  include <QtWebEngineQuick>
#  include "settingspage.hpp"
#  include "extensionhost.hpp"
#endif

#include "networkcontroller.hpp"
#include "edgewebviewstate.hpp"

namespace {

    const QString EDGE = QStringLiteral("edge:test");
    const QString WEB  = QStringLiteral("web:test");

    class Server : public QTcpServer {
        Q_OBJECT
    public:
        struct Seen { QByteArray host, path, cookie, agent; };
        QList<Seen> seen;

        Server(){
            connect(this, &QTcpServer::newConnection, this, [this](){
                while(QTcpSocket *socket = nextPendingConnection()){
                    connect(socket, &QTcpSocket::readyRead, socket, [this, socket](){ Answer(socket);});
                    connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                }
            });
        }
        QUrl At(const QString &host, const QString &path) const {
            return QUrl(QStringLiteral("http://%1:%2%3").arg(host).arg(serverPort()).arg(path));
        }

    private:
        void Answer(QTcpSocket *socket){
            const QByteArray all = socket->property("got").toByteArray() + socket->readAll();
            socket->setProperty("got", all);
            if(!all.contains("\r\n\r\n")) return;
            Seen one;
            const QList<QByteArray> lines = all.split('\n');
            one.path = lines.first().split(' ').value(1);
            for(const QByteArray &line : lines){
                const int colon = line.indexOf(':');
                const QByteArray name = line.left(colon).toLower();
                const QByteArray value = line.mid(colon + 1).trimmed();
                if(name == "host") one.host = value.split(':').first();
                if(name == "cookie") one.cookie = value;
                if(name == "user-agent") one.agent = value;
            }
            seen << one;
            if(one.path == "/hop")
                socket->write("HTTP/1.1 302 Found\r\nLocation: " + At(QStringLiteral("localhost"), QStringLiteral("/there")).toEncoded()
                              + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
            else if(one.path == "/strict-gate")
                socket->write("HTTP/1.1 302 Found\r\nSet-Cookie: pass=1; Path=/; SameSite=Strict\r\nLocation: /file\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
            else if(one.path == "/deep/hop")
                socket->write("HTTP/1.1 302 Found\r\nLocation: /file\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
            else if(one.path == "/gate")
                socket->write("HTTP/1.1 302 Found\r\nSet-Cookie: pass=1; Path=/\r\nLocation: /file\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
            else
                socket->write("HTTP/1.1 200 OK\r\nSet-Cookie: given=1; Path=/\r\nContent-Length: 2\r\nConnection: close\r\n\r\nok");
            socket->disconnectFromHost();
        }
    };

    QNetworkCookie Cookie(const QByteArray &name, const QByteArray &value, const QString &domain){
        QNetworkCookie cookie(name, value);
        cookie.setDomain(domain);
        cookie.setPath(QStringLiteral("/"));
        return cookie;
    }

    QNetworkRequest Dressed(const QUrl &url, const QString &agent, const QList<QNetworkCookie> &cookies){
        QNetworkRequest request(url);
        NetworkAccessManager::EdgeAccess access;
        access.userAgent = agent;
        access.cookies = cookies;
        NetworkAccessManager::SetEdgeAccess(request, access);
        return request;
    }
}

class tst_edgeaccess : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void onlyTheEdgeCookiesAndItsUserAgentAreSent();
    void aRedirectDoesNotCarryThemToAnotherHost();
    void theSpacesJarIsNeitherReadNorWritten();
    void anotherRequestIsAsItWas();
    void norDoesAnotherRequestCarryItsOwnToAnotherHost();
    void aClearingMeanwhileLeavesNoneForARedirect();
    void theManagerOfTheRequestGoesWithItsReply();
    void anAnswerReplacesWhatItSpeaksFor();
    void whatARedirectGivesGoesNoFurtherThanTheRequest();
    void whichAddressesAreOneSite_data();
    void whichAddressesAreOneSite();
    void aStrictCookieGoesOnlyWhereThePageIsOfTheSite();
    void theBackendsWordOnSameSiteIsCarriedOver();
    void aWaitIsSettledOnceAndCountsMeanwhile();
    void aClearingMeanwhileTakesTheCookiesAtHand();
    void theUserAgentOfAVersion();

private:
    void Fetch(const QNetworkRequest &request);
    Server *m_Server = nullptr;
    NetworkAccessManager *m_Manager = nullptr;
};

void tst_edgeaccess::init(){
    m_Server = new Server;
    QVERIFY(m_Server->listen(QHostAddress::LocalHost));
    m_Manager = new NetworkAccessManager(QStringLiteral("edgeaccess-test"));
    m_Manager->SetNetworkCookieJar(new NetworkCookieJar());
    NetworkCookieJar *jar = m_Manager->GetNetworkCookieJar();
    jar->MirrorCookie(WEB, Cookie("web", "1", QStringLiteral("127.0.0.1")));
    jar->SetAllCookies(jar->GetAllCookies() << Cookie("own", "1", QStringLiteral("127.0.0.1")));
    jar->MirrorCookie(EDGE, Cookie("edge", "1", QStringLiteral("127.0.0.1")));
}

void tst_edgeaccess::cleanup(){
    delete m_Manager;
    m_Manager = nullptr;
    delete m_Server;
    m_Server = nullptr;
}

void tst_edgeaccess::Fetch(const QNetworkRequest &request){
    QNetworkReply *reply = m_Manager->Fetch(request);
    QSignalSpy finished(reply, &QNetworkReply::finished);
    QVERIFY(finished.count() || finished.wait(10000));
    QCOMPARE(reply->error(), QNetworkReply::NoError);
    reply->deleteLater();
}

void tst_edgeaccess::onlyTheEdgeCookiesAndItsUserAgentAreSent(){
    Fetch(Dressed(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/file")), QStringLiteral("Edge/1"),
                  m_Manager->GetNetworkCookieJar()->MirroredFrom(EDGE)));
    QCOMPARE(m_Server->seen.size(), 1);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray("edge=1"));
    QCOMPARE(m_Server->seen[0].agent, QByteArray("Edge/1"));
}

void tst_edgeaccess::aRedirectDoesNotCarryThemToAnotherHost(){
    const QUrl hop = m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/hop"));
    Fetch(Dressed(hop, QStringLiteral("Edge/1"), {Cookie("edge", "1", QStringLiteral("127.0.0.1"))}));
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray("edge=1"));
    QCOMPARE(m_Server->seen[1].host, QByteArray("localhost"));
    QCOMPARE(m_Server->seen[1].cookie, QByteArray());

    m_Server->seen.clear();
    Fetch(Dressed(hop, QStringLiteral("Edge/1"), {Cookie("edge", "1", QStringLiteral("127.0.0.1")),
                                                  Cookie("there", "2", QStringLiteral("localhost"))}));
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[1].cookie, QByteArray("there=2"));

    m_Server->seen.clear();
    m_Manager->GetNetworkCookieJar()->MirrorCookie(WEB, Cookie("web", "1", QStringLiteral("localhost")));
    Fetch(Dressed(hop, QStringLiteral("Edge/1"), {Cookie("edge", "1", QStringLiteral("127.0.0.1"))}));
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[1].cookie, QByteArray());
}

void tst_edgeaccess::theSpacesJarIsNeitherReadNorWritten(){
    NetworkCookieJar *jar = m_Manager->GetNetworkCookieJar();
    const QList<QNetworkCookie> before = jar->GetAllCookies();
    QCOMPARE(before.size(), 3);
    Fetch(Dressed(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/file")), QString(), {}));
    QCOMPARE(m_Server->seen.size(), 1);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray());
    QCOMPARE(jar->GetAllCookies(), before);
}

void tst_edgeaccess::anotherRequestIsAsItWas(){
    QNetworkRequest request(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/file")));
    request.setRawHeader("User-Agent", "Plain/1");
    QVERIFY(!NetworkAccessManager::EdgeAccessOf(request));
    Fetch(request);
    QCOMPARE(m_Server->seen.size(), 1);
    QList<QByteArray> sent = m_Server->seen[0].cookie.split(';');
    for(QByteArray &one : sent) one = one.trimmed();
    std::sort(sent.begin(), sent.end());
    QCOMPARE(sent, QList<QByteArray>({"edge=1", "own=1", "web=1"}));
    QCOMPARE(m_Manager->GetNetworkCookieJar()->GetAllCookies().size(), 4);
}

void tst_edgeaccess::norDoesAnotherRequestCarryItsOwnToAnotherHost(){
    NetworkCookieJar *jar = m_Manager->GetNetworkCookieJar();
    jar->SetAllCookies({Cookie("own", "1", QStringLiteral("127.0.0.1"))});
    QNetworkRequest request(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/hop")));
    request.setRawHeader("User-Agent", "Plain/1");
    Fetch(request);
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray("own=1"));
    QCOMPARE(m_Server->seen[1].host, QByteArray("localhost"));
    QCOMPARE(m_Server->seen[1].cookie, QByteArray());

    m_Server->seen.clear();
    Fetch(request);
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray("own=1"));
    QCOMPARE(m_Server->seen[1].cookie, QByteArray("given=1"));

    m_Server->seen.clear();
    request.setUrl(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/gate")));
    Fetch(request);
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray("own=1"));
    QVERIFY(m_Server->seen[1].cookie.contains("own=1"));
    QVERIFY(m_Server->seen[1].cookie.contains("pass=1"));

    m_Server->seen.clear();
    QNetworkCookie deep = Cookie("deep", "1", QStringLiteral("127.0.0.1"));
    deep.setPath(QStringLiteral("/deep"));
    jar->SetAllCookies({deep});
    request.setUrl(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/deep/hop")));
    Fetch(request);
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray("deep=1"));
    QCOMPARE(m_Server->seen[1].cookie, QByteArray());

    m_Server->seen.clear();
    jar->SetAllCookies({});
    request.setUrl(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/file")));
    Fetch(request);
    QCOMPARE(m_Server->seen.size(), 1);
    QVERIFY(m_Server->seen[0].cookie.isNull());
}

void tst_edgeaccess::aClearingMeanwhileLeavesNoneForARedirect(){
    QNetworkRequest request(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/hop")));
    request.setRawHeader("User-Agent", "Plain/1");
    NetworkCookieJar *jar = m_Manager->GetNetworkCookieJar();
    jar->MirrorCookie(WEB, Cookie("there", "1", QStringLiteral("localhost")));
    QNetworkReply *reply = m_Manager->Fetch(request);
    jar->SetAllCookies({});
    QSignalSpy finished(reply, &QNetworkReply::finished);
    QVERIFY(finished.wait(10000));
    reply->deleteLater();
    QCOMPARE(m_Server->seen.size(), 2);
    QVERIFY(m_Server->seen[0].cookie.contains("own=1"));
    QCOMPARE(m_Server->seen[1].cookie, QByteArray());
}

void tst_edgeaccess::theManagerOfTheRequestGoesWithItsReply(){
    QNetworkReply *reply = m_Manager->Fetch(Dressed(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/file")),
                                                  QStringLiteral("Edge/1"), {}));
    const QPointer<QNetworkAccessManager> one = reply->manager();
    QVERIFY(one);
    QVERIFY(one != m_Manager);
    QSignalSpy finished(reply, &QNetworkReply::finished);
    QVERIFY(finished.wait(10000));
    QVERIFY(one);
    reply->deleteLater();
    QTRY_VERIFY(!one);
}

void tst_edgeaccess::anAnswerReplacesWhatItSpeaksFor(){
    const QUrl url(QStringLiteral("https://files.example.com/a"));
    const QList<QNetworkCookie> held = {Cookie("old", "1", QStringLiteral(".example.com")),
                                        Cookie("kept", "1", QStringLiteral("elsewhere.test"))};
    const auto names = [](const QList<QNetworkCookie> &cookies){
        QStringList list;
        for(const QNetworkCookie &cookie : cookies)
            list << QString::fromLatin1(cookie.name() + '=' + cookie.value());
        list.sort();
        return list;
    };
    QCOMPARE(names(NetworkCookieJar::Refreshed(held, url, {Cookie("new", "2", QStringLiteral(".example.com"))})),
             QStringList({QStringLiteral("kept=1"), QStringLiteral("new=2")}));
    QNetworkCookie bare = Cookie("twice", "3", QStringLiteral("elsewhere.test"));
    bare.setPath(QString());
    const QList<QNetworkCookie> twice = {Cookie("twice", "1", QStringLiteral(".elsewhere.test")),
                                         Cookie("kept", "1", QStringLiteral("elsewhere.test")),
                                         Cookie("twice", "2", QStringLiteral("other.test")), bare,
                                         Cookie("after", "1", QStringLiteral("elsewhere.test"))};
    const QList<QNetworkCookie> once = NetworkCookieJar::Refreshed(twice, url, {Cookie("new", "2", QStringLiteral(".example.com"))});
    QByteArrayList inOrder;
    for(const QNetworkCookie &cookie : once) inOrder << cookie.name() + '=' + cookie.value();
    QCOMPARE(inOrder, QByteArrayList({"kept=1", "twice=2", "twice=3", "after=1", "new=2"}));
    QCOMPARE(names(NetworkCookieJar::Refreshed(held, url, {})), QStringList({QStringLiteral("kept=1")}));
}

void tst_edgeaccess::whichAddressesAreOneSite_data(){
    QTest::addColumn<QString>("a");
    QTest::addColumn<QString>("b");
    QTest::addColumn<bool>("same");
    const auto row = [](const char *a, const char *b, bool same){ QTest::addRow("%s %s", a, b) << QString(a) << QString(b) << same;};
    row("https://example.com/", "https://files.example.com/x", true);
    row("https://a.example.com/", "https://b.c.example.com/", true);
    row("https://example.com:8443/", "https://example.com/", true);
    row("https://EXAMPLE.com/", "https://example.com/", true);
    row("https://example.com./", "https://example.com/", false);
    row("https://a.example.com./", "https://example.com./", true);
    row("https://example.com/", "http://example.com/", false);
    row("https://example.com/", "https://example.net/", false);
    row("https://example.com/", "https://notexample.com/", false);
    row("https://a.example.co.jp/", "https://example.co.jp/", true);
    row("https://one.co.jp/", "https://two.co.jp/", false);
    row("https://one.github.io/", "https://two.github.io/", false);
    row("https://one.github.io/", "https://www.one.github.io/", true);
    row("https://one.s3.amazonaws.com/", "https://two.s3.amazonaws.com/", false);
    row("https://one.s3.amazonaws.com/", "https://a.one.s3.amazonaws.com/", true);
    row("https://www.amazonaws.com/", "https://amazonaws.com/", true);
    row("https://one.s3.amazonaws.com/", "https://amazonaws.com/", false);
    row("https://s3.amazonaws.com/", "https://amazonaws.com/", false);
    row("https://s3.amazonaws.com/", "https://one.s3.amazonaws.com/", false);
    row("https://github.io/", "https://one.github.io/", false);
    row("https://one.foo.ck/", "https://two.foo.ck/", false);
    row("https://a.www.ck/", "https://www.ck/", true);
    row("https://www.mythic-beasts.com/", "https://mythic-beasts.com/", true);
    row("https://one.x.mythic-beasts.com/", "https://two.x.mythic-beasts.com/", false);
    row("https://city.kawasaki.jp/", "https://kawasaki.jp/", false);
    row("https://www.city.kawasaki.jp/", "https://city.kawasaki.jp/", true);
    row("https://one.ward.kawasaki.jp/", "https://two.ward.kawasaki.jp/", false);
    row("https://www.city.kawasaki.jp/", "https://one.ward.kawasaki.jp/", false);
    row("https://www.city.kawasaki.jp/", "https://www.city.kobe.jp/", false);
    row("https://one.unlisted/", "https://two.unlisted/", false);
    row("https://a.one.unlisted/", "https://one.unlisted/", true);
    row("http://127.0.0.1/", "http://127.0.0.1:8080/", true);
    row("http://127.0.0.1/", "http://10.0.0.1/", false);
    row("http://localhost/", "http://127.0.0.1/", false);
    row("http://[::1]/", "http://[::1]:1/", true);
    row("data:text/html,x", "data:text/html,x", false);
}

void tst_edgeaccess::whichAddressesAreOneSite(){
    QFETCH(QString, a);
    QFETCH(QString, b);
    QTEST(NetworkCookieJar::IsSameSite(QUrl(a), QUrl(b)), "same");
    QTEST(NetworkCookieJar::IsSameSite(QUrl(b), QUrl(a)), "same");
}

void tst_edgeaccess::aStrictCookieGoesOnlyWhereThePageIsOfTheSite(){
    const QString here = QStringLiteral("127.0.0.1"), there = QStringLiteral("localhost");
    QList<QNetworkCookie> cookies;
    for(const QString &host : {here, there}){
        const QByteArray tail = host == here ? "here" : "there";
        QNetworkCookie strict = Cookie("strict-" + tail, "1", host), lax = Cookie("lax-" + tail, "1", host);
        strict.setSameSitePolicy(QNetworkCookie::SameSite::Strict);
        lax.setSameSitePolicy(QNetworkCookie::SameSite::Lax);
        cookies << strict << lax;
    }
    const auto sent = [&](const QUrl &from, const QString &path){
        m_Server->seen.clear();
        QNetworkRequest request(m_Server->At(here, path));
        NetworkAccessManager::EdgeAccess access;
        access.from = from;
        access.cookies = cookies;
        NetworkAccessManager::SetEdgeAccess(request, access);
        Fetch(request);
        QStringList all;
        for(const Server::Seen &one : std::as_const(m_Server->seen)){
            QStringList names;
            for(const QByteArray &part : one.cookie.split(';'))
                if(!part.trimmed().isEmpty()) names << QString::fromLatin1(part.trimmed().split('=').first());
            names.sort();
            all << names.join(QLatin1Char(' '));
        }
        return all;
    };
    const QString file = QStringLiteral("/file"), hop = QStringLiteral("/hop");
    QCOMPARE(sent(m_Server->At(here, QStringLiteral("/page")), file), QStringList({QStringLiteral("lax-here strict-here")}));
    QCOMPARE(sent(m_Server->At(there, QStringLiteral("/page")), file), QStringList({QStringLiteral("lax-here")}));
    QCOMPARE(sent(QUrl(QStringLiteral("data:text/html,x")), file), QStringList({QStringLiteral("lax-here")}));
    QCOMPARE(sent(QUrl(), file), QStringList({QStringLiteral("lax-here strict-here")}));
    QCOMPARE(sent(START_URL, file), QStringList({QStringLiteral("lax-here strict-here")}));
    QCOMPARE(sent(m_Server->At(here, QStringLiteral("/page")), QStringLiteral("/strict-gate")),
             QStringList({QStringLiteral("lax-here strict-here"), QStringLiteral("lax-here pass strict-here")}));
    QCOMPARE(sent(m_Server->At(there, QStringLiteral("/page")), QStringLiteral("/strict-gate")),
             QStringList({QStringLiteral("lax-here"), QStringLiteral("lax-here")}));
    QCOMPARE(sent(m_Server->At(here, QStringLiteral("/page")), hop),
             QStringList({QStringLiteral("lax-here strict-here"), QStringLiteral("lax-there")}));
    QCOMPARE(sent(m_Server->At(there, QStringLiteral("/page")), hop),
             QStringList({QStringLiteral("lax-here"), QStringLiteral("lax-there strict-there")}));
}

void tst_edgeaccess::theBackendsWordOnSameSiteIsCarriedOver(){
#ifdef EDGEWEBVIEW
    const auto made = [](QNetworkCookie::SameSite kind){
        return EdgeCookieFromParts(QStringLiteral("a"), QStringLiteral("1"), QStringLiteral("example.com"), QStringLiteral("/"),
                                   -1, false, true, kind).sameSitePolicy();
    };
    QCOMPARE(made(QNetworkCookie::SameSite::Strict), QNetworkCookie::SameSite::Strict);
    QCOMPARE(made(QNetworkCookie::SameSite::None), QNetworkCookie::SameSite::None);
#endif
    QNetworkCookie strict = Cookie("strict", "1", QStringLiteral("127.0.0.1"));
    strict.setSameSitePolicy(QNetworkCookie::SameSite::Strict);
    m_Manager->GetNetworkCookieJar()->MirrorCookie(EDGE, strict);
    const QList<QNetworkCookie> held = m_Manager->GetNetworkCookieJar()->MirroredFrom(EDGE);
    QVERIFY(held.contains(strict));
    QVERIFY(NetworkCookieJar::Refreshed({}, QUrl(QStringLiteral("http://127.0.0.1/")), held).contains(strict));
}

void tst_edgeaccess::whatARedirectGivesGoesNoFurtherThanTheRequest(){
    NetworkCookieJar *jar = m_Manager->GetNetworkCookieJar();
    const QList<QNetworkCookie> before = jar->GetAllCookies();
    Fetch(Dressed(m_Server->At(QStringLiteral("127.0.0.1"), QStringLiteral("/gate")), QStringLiteral("Edge/1"), {}));
    QCOMPARE(m_Server->seen.size(), 2);
    QCOMPARE(m_Server->seen[0].cookie, QByteArray());
    QCOMPARE(m_Server->seen[1].cookie, QByteArray("pass=1"));
    QCOMPARE(jar->GetAllCookies(), before);
}

namespace {
    QStringList Names(const QNetworkRequest &request){
        NetworkAccessManager::EdgeAccess access;
        QStringList names;
        if(!NetworkAccessManager::EdgeAccessOf(request, &access)) return {QStringLiteral("none")};
        for(const QNetworkCookie &cookie : access.cookies) names << QString::fromLatin1(cookie.name());
        names.sort();
        return names;
    }
}

void tst_edgeaccess::aWaitIsSettledOnceAndCountsMeanwhile(){
    const QUrl url(QStringLiteral("https://files.example.com/a"));
    const QNetworkRequest dressed = Dressed(url, QStringLiteral("Edge/1"), {Cookie("held", "1", QStringLiteral(".example.com"))});
    const QList<QNetworkCookie> fresh = {Cookie("fresh", "1", QStringLiteral(".example.com"))};
    for(bool answerFirst : {true, false}){
        const int before = DownloadItem::Running();
        QList<QStringList> handed;
        EdgeFetchWait wait(dressed, [](){ return true;}, [&](const QNetworkRequest &request){
            QCOMPARE(DownloadItem::Running(), before + 1);
            handed << Names(request);
        });
        QCOMPARE(DownloadItem::Running(), before + 1);
        wait.Settle(answerFirst ? &fresh : nullptr);
        QCOMPARE(DownloadItem::Running(), before);
        wait.Settle(answerFirst ? nullptr : &fresh);
        QCOMPARE(handed, QList<QStringList>({{answerFirst ? QStringLiteral("fresh") : QStringLiteral("held")}}));
    }
}

void tst_edgeaccess::aClearingMeanwhileTakesTheCookiesAtHand(){
#ifndef EDGEWEBVIEW
    QSKIP("the ledger is the Edge backend's");
#else
    const QNetworkRequest dressed = Dressed(QUrl(QStringLiteral("https://files.example.com/a")), QStringLiteral("Edge/1"),
                                            {Cookie("held", "1", QStringLiteral(".example.com"))});
    EdgeCookieClearLedger ledger;
    const int ticket = ledger.Ticket();
    QList<QStringList> handed;
    EdgeFetchWait wait(dressed, [&](){ return ledger.MayWrite(ticket, QStringLiteral("profile"));},
                       [&](const QNetworkRequest &request){ handed << Names(request);});
    ledger.ClearStarted();
    wait.Settle(nullptr);
    QCOMPARE(handed, QList<QStringList>({QStringList()}));

    const QString key = QStringLiteral("profile");
    const QList<QNetworkCookie> fresh = {Cookie("fresh", "1", QStringLiteral(".example.com"))};
    ledger.AskPlaced();
    const int during = ledger.Ticket();
    handed.clear();
    EdgeFetchWait second(dressed, [&](){ return ledger.MayWrite(during, key);},
                         [&](const QNetworkRequest &request){
                             handed << Names(request);
                             second.Settle(&fresh);
                         });
    ledger.AskSettled(key, true);
    second.Settle(&fresh);
    QCOMPARE(handed, QList<QStringList>({QStringList()}));
#endif
}

void tst_edgeaccess::theUserAgentOfAVersion(){
#ifndef EDGEWEBVIEW
    QSKIP("the user agent is the Edge backend's");
#else
    QCOMPARE(EdgeUserAgentOf(QStringLiteral("159.0.4402.55")),
             QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
                            "Chrome/159.0.0.0 Safari/537.36 Edg/159.0.0.0"));
    QCOMPARE(EdgeUserAgentOf(QString()), QString());
#endif
}

#ifdef WEBENGINEVIEW
int main(int argc, char **argv){
    SettingsSchemeHandler::RegisterScheme();
    ExtensionHost::RegisterScheme();
    QtWebEngineQuick::initialize();
    QApplication application(argc, argv);
    tst_edgeaccess test;
    return QTest::qExec(&test, argc, argv);
}
#else
QTEST_MAIN(tst_edgeaccess)
#endif
#include "tst_edgeaccess.moc"
