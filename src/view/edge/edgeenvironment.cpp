#include "switch.hpp"
#include "const.hpp"

#ifdef EDGEWEBVIEW

#include "edgewebview_p.hpp"
#include "extensionhostwire.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QTimer>
#ifdef WEBENGINEVIEW
#  include <QWebEngineSettings>
#  include <QWebEngineProfile>
#endif

#include "application.hpp"
#include "spacerename.hpp"

namespace {

    LPWSTR CoString(const QString &value){
        const size_t bytes = (static_cast<size_t>(value.length()) + 1) * sizeof(wchar_t);
        LPWSTR copy = static_cast<LPWSTR>(CoTaskMemAlloc(bytes));
        if(!copy) return nullptr;
        value.toWCharArray(copy);
        copy[value.length()] = L'\0';
        return copy;
    }

    class EdgeSchemeRegistration : public ICoreWebView2CustomSchemeRegistration {

    public:
        EdgeSchemeRegistration(const QString &scheme, const QString &origin)
            : m_Ref(1), m_Scheme(scheme), m_Origin(origin) {}

        ULONG STDMETHODCALLTYPE AddRef() override {
            return static_cast<ULONG>(InterlockedIncrement(&m_Ref));
        }
        ULONG STDMETHODCALLTYPE Release() override {
            const LONG count = InterlockedDecrement(&m_Ref);
            if(!count) delete this;
            return static_cast<ULONG>(count);
        }
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override {
            if(!out) return E_POINTER;
            if(id == IID_IUnknown || id == IID_ICoreWebView2CustomSchemeRegistration){
                *out = static_cast<ICoreWebView2CustomSchemeRegistration*>(this);
                AddRef();
                return S_OK;
            }
            *out = nullptr;
            return E_NOINTERFACE;
        }

        HRESULT STDMETHODCALLTYPE get_SchemeName(LPWSTR *value) override {
            if(!value) return E_POINTER;
            *value = CoString(m_Scheme);
            return *value ? S_OK : E_OUTOFMEMORY;
        }
        HRESULT STDMETHODCALLTYPE get_TreatAsSecure(BOOL *value) override {
            if(!value) return E_POINTER;
            *value = TRUE;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE put_TreatAsSecure(BOOL) override { return S_OK;}

        HRESULT STDMETHODCALLTYPE GetAllowedOrigins(UINT32 *count,
                                                    LPWSTR **origins) override {
            if(!count || !origins) return E_POINTER;
            *count = 0;
            *origins = static_cast<LPWSTR*>(CoTaskMemAlloc(sizeof(LPWSTR)));
            if(!*origins) return E_OUTOFMEMORY;
            (*origins)[0] = CoString(m_Origin);
            if(!(*origins)[0]){
                CoTaskMemFree(*origins);
                *origins = nullptr;
                return E_OUTOFMEMORY;
            }
            *count = 1;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE SetAllowedOrigins(UINT32, LPCWSTR*) override {
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE get_HasAuthorityComponent(BOOL *value) override {
            if(!value) return E_POINTER;
            *value = TRUE;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE put_HasAuthorityComponent(BOOL) override { return S_OK;}

    private:
        LONG m_Ref;
        const QString m_Scheme;
        const QString m_Origin;
    };

    class EdgeEnvironmentOptions : public ICoreWebView2EnvironmentOptions,
                                   public ICoreWebView2EnvironmentOptions4,
                                   public ICoreWebView2EnvironmentOptions6 {

    public:
        EdgeEnvironmentOptions() : m_Ref(1) {}

        ULONG STDMETHODCALLTYPE AddRef() override {
            return static_cast<ULONG>(InterlockedIncrement(&m_Ref));
        }
        ULONG STDMETHODCALLTYPE Release() override {
            const LONG count = InterlockedDecrement(&m_Ref);
            if(!count) delete this;
            return static_cast<ULONG>(count);
        }
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override {
            if(!out) return E_POINTER;
            if(id == IID_IUnknown || id == IID_ICoreWebView2EnvironmentOptions){
                *out = static_cast<ICoreWebView2EnvironmentOptions*>(this);
                AddRef();
                return S_OK;
            }
            if(id == IID_ICoreWebView2EnvironmentOptions4){
                *out = static_cast<ICoreWebView2EnvironmentOptions4*>(this);
                AddRef();
                return S_OK;
            }
            if(id == IID_ICoreWebView2EnvironmentOptions6){
                *out = static_cast<ICoreWebView2EnvironmentOptions6*>(this);
                AddRef();
                return S_OK;
            }
            *out = nullptr;
            return E_NOINTERFACE;
        }

        HRESULT STDMETHODCALLTYPE get_AdditionalBrowserArguments(LPWSTR *value) override {
            if(!value) return E_POINTER;
            const bool gesture = Application::GlobalSettings().value
                (QStringLiteral("webview/preferences/PlaybackRequiresUserGesture"),
                 true).value<bool>();
            QStringList switches;
            switches << (gesture
                         ? QStringLiteral("--autoplay-policy=user-gesture-required")
                         : QStringLiteral("--autoplay-policy=no-user-gesture-required"));
            switches << Application::ChromiumSwitchesIn
                (Application::GlobalSettings().value
                 (QStringLiteral("application/@ChromiumFlags"), QStringList()).value<QStringList>());
            *value = CoString(Application::JoinChromiumSwitches(switches, true));
            return *value ? S_OK : E_OUTOFMEMORY;
        }
        HRESULT STDMETHODCALLTYPE put_AdditionalBrowserArguments(LPCWSTR) override {
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE get_Language(LPWSTR *value) override {
            return Empty(value);
        }
        HRESULT STDMETHODCALLTYPE put_Language(LPCWSTR) override { return S_OK;}
        HRESULT STDMETHODCALLTYPE get_TargetCompatibleBrowserVersion(LPWSTR *value) override {
            if(!value) return E_POINTER;
            *value = CoString(QStringLiteral("151.0.4129.50"));
            return *value ? S_OK : E_OUTOFMEMORY;
        }
        HRESULT STDMETHODCALLTYPE put_TargetCompatibleBrowserVersion(LPCWSTR) override {
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE get_AllowSingleSignOnUsingOSPrimaryAccount(BOOL *value) override {
            if(!value) return E_POINTER;
            *value = FALSE;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE put_AllowSingleSignOnUsingOSPrimaryAccount(BOOL) override {
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetCustomSchemeRegistrations(
            UINT32 *count, ICoreWebView2CustomSchemeRegistration ***registrations) override {
            if(!count || !registrations) return E_POINTER;
            *count = 0;
            *registrations = static_cast<ICoreWebView2CustomSchemeRegistration**>
                (CoTaskMemAlloc(2 * sizeof(ICoreWebView2CustomSchemeRegistration*)));
            if(!*registrations) return E_OUTOFMEMORY;

            EdgeSchemeRegistration *registration = new EdgeSchemeRegistration
                (VANILLA_SCHEME, VANILLA_SCHEME + QStringLiteral("://*"));
            (*registrations)[0] = registration;
            (*registrations)[1] = new EdgeSchemeRegistration
                (QString::fromLatin1(ExtensionHostWire::SCHEME), QStringLiteral("*"));
            *count = 2;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE SetCustomSchemeRegistrations(
            UINT32, ICoreWebView2CustomSchemeRegistration**) override {
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE get_AreBrowserExtensionsEnabled(BOOL *value) override {
            if(!value) return E_POINTER;
            *value = TRUE;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE put_AreBrowserExtensionsEnabled(BOOL) override { return S_OK; }

    private:
        static HRESULT Empty(LPWSTR *value){
            if(!value) return E_POINTER;
            *value = CoString(QString());
            return *value ? S_OK : E_OUTOFMEMORY;
        }

        LONG m_Ref;
    };
}

EdgeEnvironment::EdgeEnvironment()
    : QObject(Application::GetInstance())
    , m_State(EdgeEnvironmentState())
    , m_Environment(nullptr)
    , m_Waiters(QHash<int, QPointer<EdgeWebView>>())
{
}

EdgeEnvironment::~EdgeEnvironment(){
    DropWarm();
}

EdgeEnvironment *EdgeEnvironment::Instance(){
    static EdgeEnvironment *instance = nullptr;
    if(!instance) instance = new EdgeEnvironment();
    return instance;
}

QString EdgeEnvironment::UserDataFolder(){
    return QDir::toNativeSeparators
        (Application::DataDirectory() + QStringLiteral("edgewebview"));
}

QString EdgeWebView::RuntimeVersion(){
    static const QString version = [](){
        LPWSTR text = nullptr;
        const HRESULT hr = GetAvailableCoreWebView2BrowserVersionString(nullptr, &text);
        const QString found = SUCCEEDED(hr) && text ? QString::fromWCharArray(text) : QString();
        if(text) CoTaskMemFree(text);
        return found;
    }();
    return version;
}

bool EdgeWebView::RuntimeAvailable(){
    return !RuntimeVersion().isEmpty();
}

void EdgeWebView::PrewarmBrowser(){
    if(!RuntimeAvailable()) return;
    EdgeEnvironment::Instance()->Prewarm();
}

void EdgeWebView::DropWarmBrowser(){
    EdgeEnvironment::Instance()->DropWarm();
}

QString EdgeEnvironment::WarmProfileName(){
    return QStringLiteral("vanilla-warm");
}

void EdgeEnvironment::Prewarm(){
    if(m_WarmWanted) return;
    m_WarmWanted = true;
    QTimer::singleShot(15000, this, [this](){ DropWarm();});
    if(m_State.Prewarm()) StartCreation();
}

void EdgeEnvironment::DropWarm(){
    const HWND window = m_WarmWindow;
    if(m_Warm.Stop() == EdgeWarmControllerOf<ICoreWebView2Controller>::Window::Destroy){
        m_WarmWindow = nullptr;
        DestroyWarmWindow(window);
    }
}

bool EdgeEnvironment::WarmRequested() const {
    return m_Warm.IsRequesting();
}

void EdgeEnvironment::DropWarmLater(){
    if(!m_WarmWanted || m_Warm.IsStopped()) return;
    QTimer::singleShot(0, this, [this](){ DropWarm();});
}

void EdgeEnvironment::DestroyWarmWindow(HWND window){
    if(window) DestroyWindow(window);
}

void EdgeEnvironment::RequestWarmController(){
    if(!m_Warm.Begin()) return;

    ComPtr<ICoreWebView2Environment10> environment10;
    ComPtr<ICoreWebView2ControllerOptions> options;
    const QString name = WarmProfileName();
    HRESULT hr = m_Environment.As(&environment10);
    if(SUCCEEDED(hr)) hr = environment10->CreateCoreWebView2ControllerOptions(&options);
    if(SUCCEEDED(hr)) hr = options->put_ProfileName(reinterpret_cast<LPCWSTR>(name.utf16()));
    if(SUCCEEDED(hr)) hr = options->put_IsInPrivateModeEnabled(FALSE);
    if(SUCCEEDED(hr)){
        m_WarmWindow = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", nullptr,
                                       WS_POPUP, -32000, -32000, 1, 1,
                                       nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        if(!m_WarmWindow) hr = HRESULT_FROM_WIN32(GetLastError());
    }
    if(SUCCEEDED(hr)){
        QPointer<EdgeEnvironment> self(this);
        const HWND window = m_WarmWindow;
        hr = environment10->CreateCoreWebView2ControllerWithOptions
            (window, options.Get(),
             Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>
             ([self, window](HRESULT result, ICoreWebView2Controller *controller) -> HRESULT {
                 const bool arrived = SUCCEEDED(result) && controller;
                 if(!self){
                     if(arrived) controller->Close();
                     DestroyWarmWindow(window);
                     return S_OK;
                 }
                 EdgeWarmControllerOf<ICoreWebView2Controller>::Window answer;
                 {
                     EdgeUnadoptedController made(arrived ? controller : nullptr);
                     answer = self->m_Warm.Arrived(made);
                 }
                 if(answer == EdgeWarmControllerOf<ICoreWebView2Controller>::Window::Destroy){
                     if(self) self->m_WarmWindow = nullptr;
                     DestroyWarmWindow(window);
                 }
                 return S_OK;
             }).Get());
    }
    if(FAILED(hr)){
        qWarning() << "edge: the browser could not be started ahead" << Qt::hex << static_cast<uint>(hr);
        if(m_Warm.RequestFailed() == EdgeWarmControllerOf<ICoreWebView2Controller>::Window::Destroy){
            DestroyWarmWindow(m_WarmWindow);
            m_WarmWindow = nullptr;
        }
    }
}

void EdgeEnvironment::Request(int token, EdgeWebView *view){
    if(!token || !view) return;

    m_Waiters.insert(token, QPointer<EdgeWebView>(view));

    switch(m_State.AddWaiter(token)){
    case EdgeEnvironmentState::Effect::StartCreation:
        StartCreation();
        break;
    case EdgeEnvironmentState::Effect::NotifyReady:
        m_Waiters.remove(token);
        QTimer::singleShot(0, view, [view](){ view->EnvironmentReady();});
        break;
    case EdgeEnvironmentState::Effect::None:
        break;
    }
}

void EdgeEnvironment::Forget(int token){
    m_State.RemoveWaiter(token);
    m_Waiters.remove(token);
}

void EdgeEnvironment::StartCreation(){
    const QString folder = UserDataFolder();
    ForgetMissingProfiles();
    PinExtensionCopies();

    ComPtr<ICoreWebView2EnvironmentOptions> options;
    options.Attach(static_cast<ICoreWebView2EnvironmentOptions*>
                   (new EdgeEnvironmentOptions()));

    QPointer<EdgeEnvironment> self(this);
    const HRESULT hr = CreateCoreWebView2EnvironmentWithOptions
        (nullptr,
         reinterpret_cast<PCWSTR>(folder.utf16()),
         options.Get(),
         Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>
         ([self](HRESULT result, ICoreWebView2Environment *environment) -> HRESULT {
             if(self) self->Finish(result, environment);
             return S_OK;
         }).Get());

    if(FAILED(hr)){
        QTimer::singleShot(0, this, [this, hr](){ Finish(hr, nullptr);});
    }
}

void EdgeEnvironment::ForgetMissingProfiles(){
    const QString folder = QDir::fromNativeSeparators(UserDataFolder()) + QStringLiteral("/EBWebView/");
    if(SpaceRename::BrowserHoldsFolder(folder)) return;
    QFile file(folder + QStringLiteral("Local State"));
    if(!file.open(QIODevice::ReadOnly)) return;
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    file.close();
    if(error.error != QJsonParseError::NoError || !document.isObject()) return;
    QJsonObject state = document.object();
    if(!SpaceRename::ForgetMissingProfiles(state, [folder](const QString &name){
        return QFileInfo::exists(folder + name);})) return;
    QSaveFile save(folder + QStringLiteral("Local State"));
    if(!save.open(QIODevice::WriteOnly)) return;
    save.write(QJsonDocument(state).toJson(QJsonDocument::Compact));
    save.commit();
}

QObject *EdgeEnvironment::BrowserExit(){
    if(!m_Environment || !HookBrowserExit()) return nullptr;
    QObject *mark = new QObject(this);
    m_ExitMarks << QPointer<QObject>(mark);
    return mark;
}

bool EdgeEnvironment::HookBrowserExit(){
    if(!m_Environment) return false;
    if(!m_ExitHooked){
        ComPtr<ICoreWebView2Environment5> environment5;
        if(FAILED(m_Environment.As(&environment5)) || !environment5) return false;
        EventRegistrationToken token{};
        QPointer<EdgeEnvironment> self(this);
        const HRESULT hr = environment5->add_BrowserProcessExited(
            Callback<ICoreWebView2BrowserProcessExitedEventHandler>(
                [self](ICoreWebView2Environment*, ICoreWebView2BrowserProcessExitedEventArgs*) -> HRESULT {
                    if(self) QTimer::singleShot(0, self, [self](){
                        if(!self) return;
                        ForgetMissingProfiles();
                        foreach(const QPointer<QObject> &mark, self->m_ExitMarks) if(mark) mark->deleteLater();
                        self->m_ExitMarks.clear();
                    });
                    return S_OK;
                }).Get(), &token);
        if(FAILED(hr)) return false;
        m_ExitHooked = true;
    }
    return true;
}

void EdgeEnvironment::Finish(HRESULT result, ICoreWebView2Environment *environment){
    const bool ok = SUCCEEDED(result) && environment;
    if(!ok && m_State.RetryAfterPrewarm()){
        qWarning() << "edge: the environment started ahead failed; making it again";
        QTimer::singleShot(0, this, [this](){ StartCreation();});
        return;
    }
    if(ok) m_Environment = environment;
    if(ok) HookBrowserExit();

    const QList<int> waiters = ok
        ? m_State.CreationSucceeded()
        : m_State.CreationFailed();

    bool answered = false;
    for(int token : waiters){
        const QPointer<EdgeWebView> view = m_Waiters.take(token);
        if(!view) continue;
        answered = true;
        if(ok) view->EnvironmentReady();
        else   view->EnvironmentFailed(result);
    }

    if(ok && m_WarmWanted){
        if(answered) DropWarm();
        else RequestWarmController();
    }
}

#endif
