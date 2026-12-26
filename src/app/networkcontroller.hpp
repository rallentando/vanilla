#ifndef NETCONTROL_HPP
#define NETCONTROL_HPP

#include "switch.hpp"
#include "dnrrules.hpp"
#include "permissiontable.hpp"
#include <QSharedPointer>
#include "const.hpp"

#include <QNetworkAccessManager>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QPointer>
#include <QNetworkReply>
#include <QSslConfiguration>
#include <QObject>
#include <QRegularExpression>
#include <QHash>
#include <QSet>
#ifdef WEBENGINEVIEW
#  include <QWebEngineUrlRequestInterceptor>
#endif

#include <QFile>
#include <QStringList>

#include <functional>
#include <memory>
#include <optional>

#ifdef WEBENGINEVIEW
class QWebEngineProfile;
class QQuickWebEngineProfile;
typedef std::shared_ptr<QWebEngineProfile> SharedProfile;
#endif

class NetworkCookieJar : public QNetworkCookieJar {
    Q_OBJECT

public:
    NetworkCookieJar();
    ~NetworkCookieJar();
    void SetAllCookies(const QList<QNetworkCookie> &cookies);
    QList<QNetworkCookie> GetAllCookies();

    QList<QNetworkCookie> cookiesForUrl(const QUrl &url) const override;

    void MirrorCookie(const QString &source, const QNetworkCookie &cookie);
    void UnmirrorCookie(const QString &source, const QNetworkCookie &cookie);

    quint64 BeginMirrorScope(const QString &source, const QUrl &url);
    void MirrorScope(const QString &source, const QUrl &url, quint64 ticket,
                     const QList<QNetworkCookie> &fresh);

    QList<QNetworkCookie> GetPersistableCookies();
    QList<QNetworkCookie> MirroredFrom(const QString &source);
    static QList<QNetworkCookie> Refreshed(const QList<QNetworkCookie> &mirrored, const QUrl &url,
                                           const QList<QNetworkCookie> &fresh);

    static QString Identity(const QNetworkCookie &cookie);

    static bool IsSameSite(const QUrl &a, const QUrl &b);

protected:

    friend class tst_cookiefilter;

    bool insertCookie(const QNetworkCookie &cookie) override;
    bool updateCookie(const QNetworkCookie &cookie) override;
    bool deleteCookie(const QNetworkCookie &cookie) override;

private:
    QHash<QString, QString> m_Mirrored;
    QHash<QString, quint64> m_ScopeTicket;
};

#ifdef WEBENGINEVIEW

class RequestInterceptor : public QWebEngineUrlRequestInterceptor {
    Q_OBJECT

public:
    RequestInterceptor(QObject *parent = nullptr);
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;
    void AskExtensionRules(QWebEngineUrlRequestInfo &info);
    static Dnr::ResourceType DnrTypeOf(QWebEngineUrlRequestInfo::ResourceType type);

    static RequestInterceptor *Instance();
    static RequestInterceptor *PrivateInstance();
    static RequestInterceptor *For(bool offTheRecord){
        return offTheRecord ? PrivateInstance() : Instance();
    }

private:
    bool m_AsksExtensionRules = true;
    Dnr::Framed m_Framed;
};
#endif

class UrlBlockRules {

public:
    static void ReloadRules();

    static bool SendDoNotTrack();
    static bool IsBlocked(const QString &url);

    static QList<QRegularExpression> Compile(const QStringList &patterns);
    static bool Matches(const QList<QRegularExpression> &rules, const QString &url);

private:
    static QList<QRegularExpression> m_Blocked;
    static bool m_SendDoNotTrack;
};

class ExtensionNetRules {

public:
    struct Source {
        QString id;
        QStringList files;
        QByteArray session;
        QByteArray dynamic;
        QStringList hostPermissions;
        bool hostAccessAlways = true;
    };

    static void Reload();
    static void Load(const QList<Source> &sources, bool async = true);
    static QSharedPointer<const Dnr::Rules> Current(quint64 *generation = nullptr);
    static void WaitForLoads();
};

class NetworkAccessManager : public QNetworkAccessManager {
    Q_OBJECT

public:
    NetworkAccessManager(QString id);
    ~NetworkAccessManager() override;
    QNetworkReply* createRequest(Operation op, const QNetworkRequest &req, QIODevice *out = nullptr) override;
    void SetNetworkCookieJar(NetworkCookieJar *);
    NetworkCookieJar *GetNetworkCookieJar() const;
    void SetUserAgent(QString ua);
    QString GetUserAgent() const;

    QString ResolvedUserAgent() const;

    static QNetworkRequest CompletedRequest(const QNetworkRequest &request,
                                            const QString &userAgent);

    enum RequestPurpose {
        Subresource = 0,
        Navigation  = 1,
    };
    static void SetRequestPurpose(QNetworkRequest &request, RequestPurpose purpose);
    static RequestPurpose PurposeOf(const QNetworkRequest &request);
    static void SetRequestOffTheRecord(QNetworkRequest &request, bool offTheRecord);
    static bool IsOffTheRecord(const QNetworkRequest &request);

    struct EdgeAccess {
        QString userAgent;
        QUrl from;
        QList<QNetworkCookie> cookies;
    };
    static void SetEdgeAccess(QNetworkRequest &request, const EdgeAccess &access);
    static bool EdgeAccessOf(const QNetworkRequest &request, EdgeAccess *access = nullptr);
    QNetworkReply *Fetch(const QNetworkRequest &request);
#ifdef WEBENGINEVIEW
    QString StorageName() const { return m_StorageName;}
    void MakeDiskProfile();

    QWebEngineProfile *GetProfile(bool offTheRecord);
    SharedProfile GetSharedProfile(bool offTheRecord);
    QList<QWebEngineProfile*> Profiles() const;
#endif

private:
    void AnswerFor(QNetworkAccessManager *manager);
    void AnswerFor(QNetworkReply *reply);

private slots:
    void HandleError(QNetworkReply::NetworkError code);
    void HandleSslErrors(const QList<QSslError> &errors);

    void HandleAuthentication(QNetworkReply *reply,
                              QAuthenticator *authenticator);
#ifndef QT_NO_NETWORKPROXY
    void HandleProxyAuthentication(const QNetworkProxy &proxy,
                                   QAuthenticator *authenticator);
#endif
public slots:
    void HandleDownload(QObject *download);

private:
    QString m_Id;
    QString m_UserAgent;
    QString m_UserAgentBrand;
    QString m_UserAgentFullVersion;
#ifdef WEBENGINEVIEW
    QString m_StorageName;
    SharedProfile m_Profile;
    SharedProfile m_PrivateProfile;
    void SetupProfile(QWebEngineProfile *profile);
    static void SetupClientHints(QWebEngineProfile *profile,
                                 const QString &browser, const QString &ua,
                                 const QString &full);
#endif
    static const QList<QEvent::Type> m_EventTypes;
};

Q_DECLARE_METATYPE(NetworkAccessManager::EdgeAccess)

class DownloadItem : public QObject {
    Q_OBJECT

public:

    DownloadItem(QNetworkReply *reply, QString defaultfilename);
    DownloadItem(QObject *object);
    ~DownloadItem();
    void SetRemoteUrl(QUrl url);
    QUrl GetRemoteUrl() const;
    QUrl GetLocalUrl() const;
    QList<QUrl> GetUrls() const;

    QString GetPath() const;
    void SetPath(QString name);
    void SetPathAndReady(QString name);

    void Record(bool hideUrl = false);
    void SetSource(const QUrl &page, bool offTheRecord);

    static int Running(){ return Counted::count;}
    struct Counted {
        static inline int count = 0;
        Counted(){ count++;}
        ~Counted(){ count--;}
        Counted(const Counted&) = delete;
    };

private:
    Counted m_Counted;

    friend class tst_downloaditem;

    QByteArray HeaderOfReplyOrRequest(QNetworkRequest::KnownHeaders known,
                                      const char *name,
                                      const char *lowercase) const;
    QString ContentTypeOfReplyOrRequest() const;
    QString CreateDefaultFromReplyOrRequest();

    QPointer<QNetworkReply> m_DownloadReply = nullptr;

    QPointer<QObject> m_DownloadItem = nullptr;

    bool       m_GettingPath = false;
    QString    m_Path;
    QString    m_DefaultFileName;
    QFile      m_FileOut;
    QByteArray m_BAOut;
    QUrl       m_RemoteUrl;
    bool       m_FinishedFlag = false;

    int        m_HistoryId = 0;
    void EndRecord(int state);
    QUrl       m_SourcePage;
    bool       m_SourceOffTheRecord = false;

private slots:
#if defined(WEBENGINEVIEW) || defined(EDGEWEBVIEW)

    void StateChanged();
    void ReceivedBytesChanged();
#endif

    void ReadyRead();
    void Finished();
    void DownloadProgress(qint64 received, qint64 total);

public slots:
    void Stop();

signals:
    void Progress(QString, qint64, qint64);
    void DownloadResult(const QByteArray&);
};

class EdgeFetchWait {
public:
    EdgeFetchWait(const QNetworkRequest &dressed, const std::function<bool()> &mayUse,
                  const std::function<void(const QNetworkRequest&)> &then)
        : m_Request(dressed), m_MayUse(mayUse), m_Then(then), m_Counted(std::in_place) {}

    void Settle(const QList<QNetworkCookie> *fresh);

private:
    QNetworkRequest m_Request;
    std::function<bool()> m_MayUse;
    std::function<void(const QNetworkRequest&)> m_Then;
    std::optional<DownloadItem::Counted> m_Counted;
};

class NetworkController : public QObject {
    Q_OBJECT

public:
    NetworkController() = delete;
    static void Initialize();

    enum DownloadType {
        SelectedDirectory,
        TemporaryDirectory,
        ToVariable
    };

    static bool MadeOffTheRecord(QObject *request);

    static DownloadItem* Download(NetworkAccessManager *nam,
                                  const QNetworkRequest &request,
                                  DownloadType type = SelectedDirectory);
    static void RemoveItem(DownloadItem *item);

    static void SetUserAgent(NetworkAccessManager *nam, QStringList set);

#ifdef WEBENGINEVIEW
    static QWebEngineProfile* InspectorProfile();

    static QQuickWebEngineProfile* QuickInspectorProfile();

    static QQuickWebEngineProfile* QuickProfile(const QString &id);
    static QQuickWebEngineProfile* QuickPrivateProfile(const QString &id);
    static void ApplyQuickBlockRules(QQuickWebEngineProfile *profile);
    static void ApplyQuickCommonSettings(QQuickWebEngineProfile *profile);
    static void ApplyAcceptLanguage();
    static void ConnectQuickNotifications(QQuickWebEngineProfile *profile);

    static QString ProfileKey(const QObject *profile);

    static QString CredentialSpace(const QObject *profile);

#endif
    static void ClearCookies();
    static void ClearHttpCache();
    static void ClearVisitedLinks();
    static void ClearPasswords();

    static void MirrorPermissions(const QList<PermissionTable::Row> &delta);
#ifdef WEBENGINEVIEW
    static void AdoptPermissions(QWebEngineProfile *profile);
    static void AdoptPermissions(QQuickWebEngineProfile *profile);
    static QStringList PermissionKindsOfType(int type);
    static QStringList PermissionKindsOfFeature(int feature);
#endif

    static void PutOffEngine();
#ifdef WEBENGINEVIEW
    static bool EngineIsUp(){ return !s_EnginePutOff;}
    enum EngineFor { ForAnything, ForPage };
    static void BringUpEngine(EngineFor what = ForAnything);
#endif

    static QString ProfileStorageName(const QString &id);
    static QString ProfileStorageName(const QString &applicationDir, const QString &id);

    static NetworkAccessManager* GetNetworkAccessManager(QString id, QStringList set = QStringList());
    static NetworkAccessManager* FindNetworkAccessManager(const QString &id);
    static NetworkAccessManager* CopyNetworkAccessManager(QString bef, QString aft, QStringList set);
    static NetworkAccessManager* MoveNetworkAccessManager(QString bef, QString aft, QStringList set);
    static NetworkAccessManager* MergeNetworkAccessManager(QString bef, QString aft, QStringList set);
    static NetworkAccessManager* KillNetworkAccessManager(QString id);
    static QMap<QString, NetworkAccessManager*> AllNetworkAccessManager();
    static QList<NetworkAccessManager*> LiveNetworkAccessManagers();

    static QList<QObject*> SpaceProfiles(const QString &id);
    static void ReleaseSpace(const QString &id);
    static bool StorageInUse(const QString &id);
    static void NoteReleasing(const QString &id, QObject *object);
    static void DropHeldCookies(const QString &id);
    static QStringList KnownSpaceNames();
    static NetworkAccessManager* PlaceSpace(const QString &from, const QString &to, QStringList set);
    static NetworkAccessManager* JoinSpace(const QString &from, const QString &to, QStringList set, bool release);
    static QString WidgetStorageDirectory();

    static void InitializeNetworkAccessManager(QString id, const QList<QNetworkCookie> &cookies);
    static bool LoadCookieFile(QString path);
    static void LoadAllCookies();
    static QByteArray CookieSnapshot();
    static bool SaveCookieSnapshot(const QByteArray &snapshot);
    static bool ShouldSaveCookie(const QNetworkCookie &cookie,
                                 bool saveSessionCookie, const QDateTime &now);

private:
    friend class tst_downloaditem;

    static DownloadItem* Download(QNetworkReply *reply,
                                  QString filename = QString(),
                                  DownloadType type = SelectedDirectory);

    static QMap<QString, NetworkAccessManager*> m_NetworkAccessManagerTable;
    static QList<NetworkAccessManager*> m_RetiredNetworkAccessManagers;
    static void RetireNetworkAccessManager(NetworkAccessManager *nam);
    static QList<NetworkAccessManager*> SpaceManagers(const QString &id);
    static QMap<QString, QList<QNetworkCookie>> m_HeldCookies;
    static bool s_EnginePutOff;
    static bool s_RulesOwed;
    static QMap<QString, QList<QPointer<QObject>>> m_Releasing;
    static QList<DownloadItem*> m_DownloadList;
};

#endif
