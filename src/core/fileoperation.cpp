#include "fileoperation.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#if defined(Q_OS_WIN)
#include <windows.h>
#define FileOperation ShellFileOperation
#include <shobjidl.h>
#undef FileOperation
#endif

namespace FileOperation {

namespace {

bool IsRealDirectory(const QFileInfo &info){
    return info.isDir() && !info.isSymLink() && !info.isJunction();
}

QFileInfoList EntriesOf(const QString &path){
    return QDir(path).entryInfoList
        (QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
}

#if defined(Q_OS_WIN) || defined(Q_OS_MAC)
const Qt::CaseSensitivity PathCase = Qt::CaseInsensitive;
#else
const Qt::CaseSensitivity PathCase = Qt::CaseSensitive;
#endif

QString ResolvedPath(const QString &path){
    QFileInfo info(QFileInfo(path).absoluteFilePath());
    QString tail;

    for(int i = 0; i < 256; i++){
        const QString canonical = info.canonicalFilePath();
        if(!canonical.isEmpty())
            return tail.isEmpty()
                ? canonical
                : canonical + QLatin1Char('/') + tail;

        const QString parent = info.path();
        if(info.fileName().isEmpty() ||
           parent == info.filePath()) break;

        tail = tail.isEmpty()
            ? info.fileName()
            : info.fileName() + QLatin1Char('/') + tail;
        info = QFileInfo(parent);
    }
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

bool IsLink(const QFileInfo &info){
    return info.isSymLink() || info.isJunction();
}

bool IsDirectoryShapedLink(const QFileInfo &info){
#if defined(Q_OS_WIN)
    return info.isJunction() || (info.isSymbolicLink() && info.isDir());
#else
    Q_UNUSED(info)
    return false;
#endif
}

bool RemoveFile(const QString &path){
    if(QFile::remove(path)) return true;

    const QFile::Permissions permissions = QFile::permissions(path);
    if(permissions & QFile::WriteUser) return false;

    QFile::setPermissions(path, permissions | QFile::WriteUser);
    if(QFile::remove(path)) return true;

    QFile::setPermissions(path, permissions);
    return false;
}

bool IsAtOrUnder(const QString &path, const QString &ancestor){
    return path.compare(ancestor, PathCase) == 0 ||
           path.startsWith(ancestor + QLatin1Char('/'), PathCase);
}

void AddReach(const QFileInfo &info, Reach *reach){
    if(!IsRealDirectory(info)){
        reach->files++;
        return;
    }
    reach->directories++;
    foreach(const QFileInfo &entry, EntriesOf(info.absoluteFilePath()))
        AddReach(entry, reach);
}

QString NumberedName(const QString &name, int n){
    const QFileInfo info(name);
    const QString base = info.baseName();
    const QString suffix = info.completeSuffix();
    if(base.isEmpty() || suffix.isEmpty())
        return QStringLiteral("%1 (%2)").arg(name).arg(n);
    return QStringLiteral("%1 (%2).%3").arg(base).arg(n).arg(suffix);
}

bool IsThere(const QString &path){
    const QFileInfo info(path);
    return info.exists() || IsLink(info);
}

bool NamesItself(const QString &path){
#if defined(Q_OS_WIN)
    for(const QString &name : QDir::fromNativeSeparators(path).split(QLatin1Char('/'))){
        if(name == QStringLiteral(".") || name == QStringLiteral("..")) continue;
        if(name.endsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char(' ')))
            return false;
    }
#else
    Q_UNUSED(path)
#endif
    return true;
}

#if defined(Q_OS_WIN)

class TrashSink : public IFileOperationProgressSink {
public:
    explicit TrashSink(bool onlyAsk) : m_OnlyAsk(onlyAsk){}

    bool Answered() const { return m_Answered;}
    bool HasTrash() const { return m_HasTrash;}
    HRESULT Result() const { return m_Result;}
    QString InTrash() const { return m_InTrash;}

    ULONG STDMETHODCALLTYPE AddRef() override { return 2;}
    ULONG STDMETHODCALLTYPE Release() override { return 1;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
        if(!object) return E_POINTER;
        *object = nullptr;
        if(iid != __uuidof(IUnknown) && iid != __uuidof(IFileOperationProgressSink))
            return E_NOINTERFACE;
        *object = static_cast<IFileOperationProgressSink*>(this);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE PreDeleteItem(DWORD flags, IShellItem*) override {
        m_Answered = true;
        m_HasTrash = flags & TSF_DELETE_RECYCLE_IF_POSSIBLE;
        return m_HasTrash && !m_OnlyAsk ? S_OK : E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE PostDeleteItem(DWORD, IShellItem*, HRESULT result,
                                             IShellItem *created) override {
        m_Result = result;
        LPWSTR name = nullptr;
        if(created && SUCCEEDED(created->GetDisplayName(SIGDN_FILESYSPATH, &name))){
            m_InTrash = QDir::fromNativeSeparators(QString::fromWCharArray(name));
            CoTaskMemFree(name);
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE StartOperations() override { return S_OK;}
    HRESULT STDMETHODCALLTYPE FinishOperations(HRESULT) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PreRenameItem(DWORD, IShellItem*, LPCWSTR) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PostRenameItem(DWORD, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PreMoveItem(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PostMoveItem(DWORD, IShellItem*, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PreCopyItem(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PostCopyItem(DWORD, IShellItem*, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PreNewItem(DWORD, IShellItem*, LPCWSTR) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PostNewItem(DWORD, IShellItem*, LPCWSTR, LPCWSTR, DWORD, HRESULT, IShellItem*) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE UpdateProgress(UINT, UINT) override { return S_OK;}
    HRESULT STDMETHODCALLTYPE ResetTimer() override { return S_OK;}
    HRESULT STDMETHODCALLTYPE PauseTimer() override { return S_OK;}
    HRESULT STDMETHODCALLTYPE ResumeTimer() override { return S_OK;}

private:
    const bool m_OnlyAsk;
    bool m_Answered = false;
    bool m_HasTrash = false;
    HRESULT m_Result = E_FAIL;
    QString m_InTrash;
};

void RunTrash(const QString &path, quintptr window, TrashSink *sink){
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED |
                                                COINIT_DISABLE_OLE1DDE);
    IFileOperation *operation = nullptr;
    IShellItem *item = nullptr;
    const QString native = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath());

    if(SUCCEEDED(CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL,
                                  IID_PPV_ARGS(&operation))) &&
       SUCCEEDED(SHCreateItemFromParsingName(reinterpret_cast<LPCWSTR>(native.utf16()),
                                             nullptr, IID_PPV_ARGS(&item))) &&
       SUCCEEDED(operation->SetOperationFlags
                 (FOF_ALLOWUNDO | FOFX_RECYCLEONDELETE | FOF_WANTNUKEWARNING |
                  FOF_NO_CONNECTED_ELEMENTS |
                  FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT))){

        if(window) operation->SetOwnerWindow(reinterpret_cast<HWND>(window));
        if(SUCCEEDED(operation->DeleteItem(item, sink)))
            operation->PerformOperations();
    }

    if(item) item->Release();
    if(operation) operation->Release();
    if(SUCCEEDED(com)) CoUninitialize();
}

#endif

}

Reach ReachOf(const QStringList &paths){
    Reach reach;
    foreach(const QString &path, paths){
        const QFileInfo info(path);
        if(!info.exists() && !info.isSymLink()) continue;
        AddReach(info, &reach);
    }
    return reach;
}

bool Remove(const QString &path, QStringList *failed){
    if(path.isEmpty()) return false;

    const QFileInfo info(path);
    if(!NamesItself(path) || (!info.exists() && !info.isSymLink())){
        if(failed) *failed << path;
        return false;
    }

    if(!IsRealDirectory(info)){
        const bool ok = IsLink(info)
            ? (IsDirectoryShapedLink(info)
               ? (QDir().rmdir(path) || QFile::remove(path))
               : (QFile::remove(path) || QDir().rmdir(path)))
            : RemoveFile(path);

        if(!ok && failed) *failed << path;
        return ok;
    }

    bool childrenWent = true;
    foreach(const QFileInfo &entry, EntriesOf(path))
        childrenWent = Remove(entry.absoluteFilePath(), failed) && childrenWent;

    const bool ok = QDir().rmdir(path);
    if(!ok && childrenWent && failed) *failed << path;
    return ok && childrenWent;
}

bool HasTrash(const QStringList &paths){
#if defined(Q_OS_WIN)
    for(const QString &path : paths){
        if(path.isEmpty() || !NamesItself(path) || !IsThere(path)) continue;
        TrashSink sink(true);
        RunTrash(path, 0, &sink);
        if(sink.Answered()) return sink.HasTrash();
    }
    return true;
#else
    Q_UNUSED(paths)
    return true;
#endif
}

bool MoveToTrash(const QString &path, quintptr window,
                 QStringList *failed, QString *inTrash){
    if(path.isEmpty()) return false;

    if(!NamesItself(path) || !IsThere(path)){
        if(failed) *failed << path;
        return false;
    }

#if defined(Q_OS_WIN)
    TrashSink sink(false);
    RunTrash(path, window, &sink);
    if(inTrash) *inTrash = sink.InTrash();
    if(!IsThere(path)) return true;

    const bool kept = SUCCEEDED(sink.Result()) ||
        sink.Result() == HRESULT(0x80270000L);
    if(!kept && failed) *failed << path;
    return false;
#else
    Q_UNUSED(window)
    const bool ok = QFile::moveToTrash(path, inTrash);
    if(!ok && failed) *failed << path;
    return ok;
#endif
}

bool Copy(const QString &source, const QString &destination, QStringList *failed){
    if(source.isEmpty() || destination.isEmpty()){
        if(failed && !source.isEmpty()) *failed << source;
        return false;
    }

    const QFileInfo from(source);
    if(!from.exists() && !from.isSymLink()){
        if(failed) *failed << source;
        return false;
    }

    if(IsAtOrUnder(ResolvedPath(destination), ResolvedPath(source))){
        if(failed) *failed << source;
        return false;
    }

    if(from.isSymbolicLink() || from.isJunction()){
        if(failed) *failed << source;
        return false;
    }

    if(!IsRealDirectory(from)){
        const bool ok = QFile::copy(source, destination);
        if(!ok && failed) *failed << source;
        return ok;
    }

    if(!QDir().mkdir(destination)){
        if(failed) *failed << source;
        return false;
    }

    bool ok = true;
    foreach(const QFileInfo &entry, EntriesOf(source)){
        ok = Copy(entry.absoluteFilePath(),
                  destination + QStringLiteral("/") + entry.fileName(),
                  failed) && ok;
    }
    return ok;
}

bool Move(const QString &source, const QString &destination, QStringList *failed){
    if(NamesItself(source) && NamesItself(destination) &&
       IsThere(source) && !IsThere(destination) &&
       QDir().rename(source, destination)) return true;
    if(failed) *failed << source;
    return false;
}

bool CanTakeName(const QString &dir, const QString &name){
    if(name.isEmpty() || name == QStringLiteral(".") || name == QStringLiteral("..") ||
       name.contains(QLatin1Char('/'))) return false;
#if defined(Q_OS_WIN)
    if(name.contains(QLatin1Char('\\')) || name.contains(QLatin1Char(':'))) return false;
#endif
    const QString path = dir + QLatin1Char('/') + name;
    return NamesItself(name) && !IsThere(path);
}

QString UniqueName(const QString &dir, const QString &name){
    if(name.isEmpty()) return QString();

    const QDir directory(dir);
    if(!directory.exists(name)) return name;

    for(int n = 2; n < 10000; n++){
        const QString candidate = NumberedName(name, n);
        if(!directory.exists(candidate)) return candidate;
    }
    return QString();
}

}
