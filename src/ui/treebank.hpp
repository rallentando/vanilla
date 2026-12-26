#ifndef TREEBANK_HPP
#define TREEBANK_HPP

#include "switch.hpp"

#include "lightnode.hpp"

#include "actionmapper.hpp"
#include "inputmap.hpp"
#include "view.hpp"
#include "mainwindow.hpp"

#include <QList>
#include <QMap>
#include <QSet>
#include <QPointer>
#include <QGraphicsView>

#include <functional>

class QString;
class QUrl;
class QNetworkRequest;
class QMenu;
class QAction;

class NetworkAccessManager;
class View;
class Notifier;
class Receiver;
class Gadgets;
class MainWindow;
class MiniMap;

class TreeBank : public QWidget {
    Q_OBJECT
    INSTALL_ACTION_MAP(TREEBANK, TreeBankAction)

public:
    TreeBank(QWidget *parent = nullptr);
    ~TreeBank() override;

    class GraphicsView : public QGraphicsView {
    public:
        GraphicsView(QGraphicsScene *scene, QWidget *parent = nullptr)
            : QGraphicsView(scene, parent)
            , m_MouseEventSource(Qt::MouseEventNotSynthesized)
        {
        }
        void wheelEvent(QWheelEvent *ev) override {
            m_MouseEventSource = ev->source();
            QGraphicsView::wheelEvent(ev);
            m_MouseEventSource = Qt::MouseEventNotSynthesized;
        }
        Qt::MouseEventSource MouseEventSource() const {
            return m_MouseEventSource;
        }
        void MousePressEvent(QMouseEvent *ev){ QGraphicsView::mousePressEvent(ev);}
        void MouseReleaseEvent(QMouseEvent *ev){ QGraphicsView::mouseReleaseEvent(ev);}
    private:
        Qt::MouseEventSource m_MouseEventSource;
    };

    static void Initialize();

    static inline ViewNode *GetViewRoot() { return m_ViewRoot;}
    static ViewNode *TabOfSerial(quint64 serial);
    static inline ViewNode *GetTrashRoot(){ return m_TrashRoot;}
    static QStringList SettingsOf(ViewNode *vn);
    static QString NetworkSpaceOf(ViewNode *vn);
    static bool IsOffTheRecord(ViewNode *vn);
    static void MarkOffDisk(ViewNode *vn);
    static void SweepOffDisk();

    static inline void AppendToAllViews(SharedView view){ m_AllViews.append(view);}
    static inline void PrependToAllViews(SharedView view){ m_AllViews.prepend(view);}
    static inline void RemoveFromAllViews(SharedView view){ m_AllViews.removeOne(view);}
    static inline SharedViewList AllViews(){ return m_AllViews;}

    inline MainWindow *GetMainWindow() const { return static_cast<MainWindow*>(parentWidget());}
    inline Notifier *GetNotifier() const { return m_Notifier;}
    inline Receiver *GetReceiver() const { return m_Receiver;}
    QSize ViewSize() const;
    int MiniMapStripWidth() const;
    void SetMiniMapShelved(bool shelved);
    inline MiniMap *GetMiniMap() const { return m_MiniMap;}
    inline int MiniMapWidth() const { return m_MiniMapWidth;}
    void SetMiniMapWidth(int width);
    inline int MiniMapLayout() const { return m_MiniMapLayout;}
    void SetMiniMapLayout(int parts);
    inline bool MiniMapWhole() const { return m_MiniMapWhole;}
    void SetMiniMapWhole(bool whole);
    static bool CanHaveMiniMap(){ return !m_PurgeView;}
    inline Gadgets  *GetGadgets()  const { return m_Gadgets;}
    inline QGraphicsScene *GetScene() const { return m_Scene;}
    inline GraphicsView *GetView() const { return m_View;}

    inline SharedView GetCurrentView()     const { return m_CurrentView;}
    inline ViewNode *GetCurrentViewNode()  const { return m_CurrentViewNode;}
    static ViewNode *GetViewIterForward()  { return m_ViewIterForward;}
    static ViewNode *GetViewIterBackward() { return m_ViewIterBackward;}
    static bool GetViewIterForwardPending()  { return m_ViewIterForwardPending;}
    static bool GetViewIterBackwardPending() { return m_ViewIterBackwardPending;}

    inline void SetCurrentView(SharedView view){ m_CurrentView = view;}
    inline void SetCurrentViewNode(ViewNode *vn){ m_CurrentViewNode = vn;}
    static void SetViewIterForward(ViewNode *vn){ m_ViewIterForward = vn; m_ViewIterForwardPending = false;}
    static void SetViewIterBackward(ViewNode *vn){ m_ViewIterBackward = vn; m_ViewIterBackwardPending = false;}

signals:
    void TreeStructureChanged();
    void NodeCreated(NodeList &nds);
    void NodeDeleted(NodeList &nds);
    void FoldedChanged(NodeList &nds);
    void CurrentChanged(Node *nd);

public:
    static void WhenSomethingChanges(std::function<void()> told);
    static void SomethingChanged();

    static void TabsLookChanged();
    static void StopTellingTabs();

    static void EmitTreeStructureChanged();
    static void EmitNodeCreated(NodeList &nds);
    static void EmitNodeDeleted(NodeList &nds);

    static void ForgetNodeItems(NodeList &nds);
    static void EmitFoldedChanged(NodeList &nds);

private:
    void ConnectToNotifier();
    void ConnectToReceiver();

public:
    bool RenameNode(Node*);
    static bool ReconfigureDirectory(ViewNode*, QString, QString);
    static bool IsMovingSpace(){ return m_MovingSpace;}
    static QStringList SpaceNamesInUse();
    static QSet<QString> StoragesOfViews();
    static QSet<QObject*> ProfilesOfViews();
private:
    static bool RenameSpace(ViewNode *vn, const QString &before, const QString &after,
                            bool removing = false);
    static bool MergeSpace(ViewNode *vn, const QString &before, const QString &after);
    static void LetGoOfViews(const QSet<QObject*> &profiles, const QSet<QString> &edgeNames,
                             QList<QPair<QPointer<TreeBank>, ViewNode*>> &current,
                             QList<QPointer<QObject>> &going);
    static void FinishRenameSpace(ViewNode *vn, const QString &from, const QString &to,
                                  const QStringList &set,
                                  const QList<QPair<QPointer<TreeBank>, ViewNode*>> &current,
                                  QObject *progress);
    static bool m_MovingSpace;
    static QString m_MovingFrom;
    static QString m_MovingTo;
    static void ApplySpecificSettings(ViewNode *vn);

    static void ReapplySpecificSettings(ViewNode*);

private:
    static void DoUpdate();
public:

    static void Discard(Node *nd, Node *formerParent);
    static void DoDelete();
    static void PassDeleteBarrier(bool mayFree);
    static NodeList m_ClipboardNodes;
    static bool m_ClipboardIsCut;
    static int FreshDeleteCount(){ return m_FreshDeleteBox.length();}
    static int RipeDeleteCount(){ return m_NodeDeleteBox.length();}
    static void AddToUpdateBox(SharedView);
    static void RemoveFromUpdateBox(SharedView);

public:
    static void AutoLoad();
    enum AutoLoadWalk { AutoLoadLoaded, AutoLoadExhausted, AutoLoadBudgetSpent };
    static AutoLoadWalk WalkToAutoLoad(ViewNode *&iter, bool forward,
                                       const std::function<bool(ViewNode*)> &load,
                                       int budget);
    static AutoLoadWalk WalkToAutoLoad(ViewNode *&iter, bool forward,
                                       const std::function<bool(ViewNode*)> &load,
                                       int budget, bool &pending);
    static void SteerAutoLoadWalk(Node *node, bool reorder, ViewNode *&iter, bool &pending, bool forward);
    static void SteerAutoLoadWalks(Node *node, bool reorder);
    static bool AutoLoadRestsIn(Node *node);
    static void RewalkAutoLoadFromCurrent();
    static bool AutoLoadStops(bool forwardLeft, bool backwardLeft, int views, int maxViews);
    static int AutoLoadNextCondition(AutoLoadWalk walk, int condition);

    static void SetKeepPinnedViews(bool keep){ m_KeepPinnedViews = keep;}
    static bool HeldByPin(const ViewNode *vn);
    static int CountedViews();
    static int CountedCurrents();
    static void WakeHeldLater(WeakView view);

    enum EvictionKeep { EvictionDroppable, EvictionProtected, EvictionHeld };
    template<class T, class HeldOf, class KeepOf, class LetGo>
    static int Evict(QList<T> &list, int maxViews, HeldOf heldOf, KeepOf keepOf, LetGo letGo){
        if(maxViews <= 0) return maxViews;
        auto counted = [&](){
            int n = 0;
            for(const T &t : std::as_const(list)) if(!heldOf(t)) n++;
            return n;
        };
        T first = list.isEmpty() ? T() : list.first();
        while(!list.isEmpty() && counted() > maxViews){
            if(!list.contains(first)) first = list.first();
            T t = list.takeLast();
            if(t == first) maxViews++;
            if(keepOf(t) == EvictionDroppable) letGo(t);
            else list.prepend(t);
        }
        return maxViews;
    }
    static void ReleaseAutoLoadIterators(ViewNode *vn);
private:
    static AutoLoadWalk LoadViewForward();
    static AutoLoadWalk LoadViewBackward();
    void OpenDirectorySection(ViewNode *directory, std::function<void(const QUrl&)> place);

public:
    static Node* GetRoot(Node*);
    static bool  IsTrash(Node*);
    bool IsDisplayingTableView();
    void ConnectSeekToMiniMap();
    void LayOutBesideMiniMap();
    bool IsCurrent(Node*);
    bool IsCurrent(SharedView);

    int WinIndex();
    static int WinIndex(Node*);
    static int WinIndex(SharedView);
    static void LiftMaxViewCountIfNeed(int now);

    typedef QMap<ViewNode*, int> WindowIndexMap;
    struct Restoration {
        QSet<int> windowIds;
        MainWindow *lastWindow = nullptr;
    };
    static Restoration LoadTree();
    static MainWindow *RestoreIntoWindow(ViewNode *nd, int id);
    static WindowIndexMap WindowIndexSnapshot();
    static Application::StartHint KindsAtNextStart(const WindowIndexMap &windowIndices,
                                                   const QSet<quint64> &leftOut);
    static void LeaveOutOfSaves(quint64 serial);
    static void PutBackIntoSaves(quint64 serial);
    static QSet<quint64> LeftOutOfSaves();
    static bool SaveTree(const WindowIndexMap &windowIndices,
                         const QSet<quint64> &leftOut = QSet<quint64>());
    static void SaveMediaTimesForQuit(VoidCallBack finished);
    static void UpdateCurrentThumbnails();

    static void LoadSettings();
    static void SaveSettings();
    static bool DrawsOnOpenGL();

    static void RebuildViewForOffTheRecord(ViewNode *vn);

private:
    static void QuarantineViewNode(ViewNode *vn);
    static void DisownNode(Node *nd);
    static void DislinkView(ViewNode *vn);
    static bool MoveToTrash(ViewNode *vn);
public:
    static bool DiscardFromTrash(Node *nd);
    static void DiscardFromTrashAsked(const QList<quint64> &serials, int tabs, const QString &title,
                                      std::function<void()> settled = nullptr,
                                      const QList<quint64> &kept = QList<quint64>());
    static void SetDiscardConfirmer(std::function<bool(int)> confirmer);
private:
    static void DiscardFromTree(ViewNode *vn);
    static bool WhollyOffTheRecord(ViewNode *vn, bool off);
    static int PruneOffTheRecord(ViewNode *vn, bool off);
    static bool IsDiscarded(Node *nd);
    static void StripSubTree(Node *nd);
    static void ReleaseView(SharedView view);
public:
    static void ReleaseAllView();

    SharedView ExtractDownloadCarrier(ViewNode *vn);

    class ChangeScope {
    public:
        ChangeScope(){ m_Depth++;}
        ~ChangeScope(){ m_Depth--;}
        ChangeScope(const ChangeScope&) = delete;
        ChangeScope &operator=(const ChangeScope&) = delete;
        static int Depth(){ return m_Depth;}
    private:
        static int m_Depth;
    };
    static bool MayChangeFromOutside();
    static bool InNestedLoop();
    static void WhenItMayChange(std::function<void()> action, int milliseconds = 0);
    static bool IsLive(TreeBank *bank);

    ViewNode *FindCurrentAfterDelete(Node *prevparent, ViewNode *leaving);
    bool SelectCurrentAfterDelete(Node *prevparent);
    static Node *ChooseCurrentAfterDelete(const NodeList &views,
                                          Node *prevparent,
                                          ViewNode *leaving,
                                          const std::function<bool(Node*)> &refused);

private:
    static void RaiseDisplayedViewPriority();

public:
    bool DeleteNode(Node *nd);
    bool DeleteNode(NodeList list);
    bool CloseWithoutTrash(ViewNode *vn);
    static int KeptInTrash(int moved, int keep);
    static bool NoticesTrash(int moved, int keep);
private:
    void NoticeTrash(int moved);
public:

    static bool MoveNode(Node *nd, Node *dir, int n = -1);
    static bool SetChildrenOrder(Node *parent, NodeList children);
    static bool SetPinned(Node *nd, bool pinned);
    static void ClearPins(const NodeList &nodes);
    static void TogglePinned(const NodeList &nodes);

    bool SetCurrent(Node *nd);
    bool SetCurrent(SharedView view);

    void NthView(int n, ViewNode *vn = nullptr);

    void GoBackOrCloseForDownload(View *view);

public:
    void BeforeStartingDisplayGadgets();
    void AfterFinishingDisplayGadgets(bool showCurrentView = true);
private:
    void PaintGadgetsNow();
public:

    void MousePressEvent(QMouseEvent *ev);
    void MouseReleaseEvent(QMouseEvent *ev);
    void MouseMoveEvent(QMouseEvent *ev);
    void MouseDoubleClickEvent(QMouseEvent *ev);
    void WheelEvent(QWheelEvent *ev);
    void KeyPressEvent(QKeyEvent *ev);
    void KeyReleaseEvent(QKeyEvent *ev);

    SharedView OpenInNewViewNode  (QNetworkRequest         req, bool activate, ViewNode *older  = nullptr);
    SharedView OpenInNewViewNode  (QUrl                    url, bool activate, ViewNode *older  = nullptr);
    SharedView OpenInNewViewNode  (QList<QNetworkRequest> reqs, bool activate, ViewNode *older  = nullptr);
    SharedView OpenInNewViewNode  (QList<QUrl>            urls, bool activate, ViewNode *older  = nullptr);
    SharedView OpenInNewDirectory (QNetworkRequest         req, bool activate, ViewNode *parent = nullptr);
    SharedView OpenInNewDirectory (QUrl                    url, bool activate, ViewNode *parent = nullptr);
    SharedView OpenInNewDirectory (QList<QNetworkRequest> reqs, bool activate, ViewNode *parent = nullptr);
    SharedView OpenInNewDirectory (QList<QUrl>            urls, bool activate, ViewNode *parent = nullptr);
    SharedView OpenOnSuitableNode (QNetworkRequest         req, bool activate, ViewNode *parent = nullptr, int position = -1);
    SharedView OpenOnSuitableNode (QUrl                    url, bool activate, ViewNode *parent = nullptr, int position = -1);
    SharedView OpenOnSuitableNode (QList<QNetworkRequest> reqs, bool activate, ViewNode *parent = nullptr, int position = -1);
    SharedView OpenOnSuitableNode (QList<QUrl>            urls, bool activate, ViewNode *parent = nullptr, int position = -1);
    void OpenByCommandOperation(const QUrl &url);

    QMenu *NodeMenu();
    QMenu *DisplayMenu();
    QMenu *WindowMenu();
    QMenu *PageMenu();
    QMenu *ApplicationMenu(bool expanded = false);

    QMenu *GlobalContextMenu();
    QMenu *ClassicMenu();
    InputMap::KeyLayers KeyLayers() const;
    void ShowKeys(QMenu *menu) const;

    void PurgeChildWidgetsIfNeed();
    void JoinChildWidgetsIfNeed();

    enum OverviewState { OverviewAsIs, OverviewUp, OverviewDown };
    void RestackChildWidgets(OverviewState overview = OverviewAsIs);

protected:
    void resizeEvent(QResizeEvent *ev) override;
    void timerEvent(QTimerEvent *ev) override;
    void wheelEvent(QWheelEvent *ev) override;
    void mouseMoveEvent(QMouseEvent *ev) override;
    void mousePressEvent(QMouseEvent *ev) override;
    void dragEnterEvent(QDragEnterEvent *ev) override;
    void dragMoveEvent(QDragMoveEvent *ev) override;
    void dragLeaveEvent(QDragLeaveEvent *ev) override;
    void dropEvent(QDropEvent *ev) override;
    void mouseReleaseEvent(QMouseEvent *ev) override;
    void contextMenuEvent(QContextMenuEvent *ev) override;
    void keyPressEvent(QKeyEvent *ev) override;

public slots:
    void OpenInNewIfNeed(QUrl);
    void OpenInNewIfNeed(QList<QUrl>);
    void OpenInNewIfNeed(QString);
    void OpenInNewIfNeed(QString, QString);

    void Reconfigure();

    void Up                   (SharedView view = nullptr);
    void Down                 (SharedView view = nullptr);
    void Right                (SharedView view = nullptr);
    void Left                 (SharedView view = nullptr);
    void PageUp               (SharedView view = nullptr);
    void PageDown             (SharedView view = nullptr);
    void Home                 (SharedView view = nullptr);
    void End                  (SharedView view = nullptr);

    void Import();
    void Export();
    void AboutVanilla();
    void OpenSettings(const QString &category = QString());
    void OpenDirectorySettings();
    void OpenDirectorySettings(ViewNode *subject);
    void AboutQt();
    void Quit();

    void ClearCookies();
    void ClearHttpCache();
    void ClearVisitedLinks();
    void ClearPasswords();
    void OpenPasswords();
    void OpenDownloads();
    void ShowDownloads();

    void ToggleMenuBar();
    void ToggleTreeBar();
    void ToggleToolBar();
    void ToggleMiniMap();
    void ToggleFullScreen();
    void ToggleMaximized();
    void ToggleMinimized();
    void ToggleShaded();

    MainWindow *ShadeWindow(MainWindow *win = nullptr);
    MainWindow *UnshadeWindow(MainWindow *win = nullptr);
    MainWindow *NewWindow(int id = 0);
    MainWindow *CloseWindow(MainWindow *win = nullptr);
    MainWindow *SwitchWindow(bool next = true);
    MainWindow *NextWindow();
    MainWindow *PrevWindow();

    void Back                 ();
    void Forward              ();
    void Rewind               ();
    void FastForward          ();
    void UpDirectory          ();
    void Close                (ViewNode *vn = nullptr);
    void Restore              (ViewNode *vn = nullptr, ViewNode *dir = nullptr);
    static bool RestoreBeside (ViewNode *vn, ViewNode *beside);
    void Recreate             (ViewNode *vn = nullptr);
    void NextView             (ViewNode *vn = nullptr);
    void PrevView             (ViewNode *vn = nullptr);
    void BuryView             (ViewNode *vn = nullptr);
    void DigView              (ViewNode *vn = nullptr);
    void FirstView            (ViewNode *vn = nullptr);
    void SecondView           (ViewNode *vn = nullptr);
    void ThirdView            (ViewNode *vn = nullptr);
    void FourthView           (ViewNode *vn = nullptr);
    void FifthView            (ViewNode *vn = nullptr);
    void SixthView            (ViewNode *vn = nullptr);
    void SeventhView          (ViewNode *vn = nullptr);
    void EighthView           (ViewNode *vn = nullptr);
    void NinthView            (ViewNode *vn = nullptr);
    void TenthView            (ViewNode *vn = nullptr);
    void LastView             (ViewNode *vn = nullptr);
    ViewNode *NewViewNode     (ViewNode *vn = nullptr);
    ViewNode *CloneViewNode   (ViewNode *vn = nullptr);
    void TogglePinViewNode    (ViewNode *vn = nullptr);

    static void SetClipboardNodes(const NodeList &nodes, bool cut);
    static bool HasClipboardNodes();
    static bool ClipboardHolds(const NodeList &nodes);
    static bool PasteClipboardNodes(Node *parent, Node *anchor, bool before = false);
    ViewNode *MakeLocalNode   (ViewNode *vn = nullptr);
    ViewNode *MakeChildDirectory(ViewNode *vn = nullptr);
    ViewNode *MakeSiblingDirectory(ViewNode *vn = nullptr);

    void DisplayViewTree      (ViewNode *vn = nullptr);
    void DisplayTrashTree     (ViewNode *vn = nullptr);
    void DisplayAccessKey     (SharedView view = nullptr);

    void OpenTextSeeker       (SharedView view = nullptr);
    void OpenQueryEditor      (SharedView view = nullptr);
    void OpenUrlEditor        (SharedView view = nullptr);
    void OpenCommand          (SharedView view = nullptr);
    void OpenCommandAtField(QWidget *field);
    bool WantsReceiverJoined() const;
    void ReleaseHiddenView    (SharedView view = nullptr);
    void Load                 (SharedView view = nullptr);

    void Copy                 (SharedView view = nullptr);
    void Cut                  (SharedView view = nullptr);
    void Paste                (SharedView view = nullptr);

#define VANILLA_EDIT_ACTION(name) void name(SharedView view = nullptr);
    FOR_EACH_EDIT_EVENTS(VANILLA_EDIT_ACTION)
#undef VANILLA_EDIT_ACTION

    void Undo                 (SharedView view = nullptr);
    void Redo                 (SharedView view = nullptr);
    void SelectAll            (SharedView view = nullptr);
    void Unselect             (SharedView view = nullptr);
    void Reload               (SharedView view = nullptr);
    void ReloadAndBypassCache (SharedView view = nullptr);
    void Stop                 (SharedView view = nullptr);
    void StopAndUnselect      (SharedView view = nullptr);

    void Print                (SharedView view = nullptr);
    void Save                 (SharedView view = nullptr);
    void ZoomIn               (SharedView view = nullptr);
    void ZoomOut              (SharedView view = nullptr);
    void ViewSource           (SharedView view = nullptr);
    void ApplySource          (SharedView view = nullptr);

    void InspectElement       (SharedView view = nullptr);

    void CopyUrl              (SharedView view = nullptr);
    void CopyTitle            (SharedView view = nullptr);
    void CopyPageAsLink       (SharedView view = nullptr);
    void CopySelectedHtml     (SharedView view = nullptr);
    void OpenWithDefault      (SharedView view = nullptr);
    void OpenWithCommand      (QString name, SharedView view = nullptr);

private slots:
    void UpKey()       { Up();}
    void DownKey()     { Down();}
    void RightKey()    { Right();}
    void LeftKey()     { Left();}
    void HomeKey()     { Home();}
    void EndKey()      { End();}
    void PageUpKey()   { PageUp();}
    void PageDownKey() { PageDown();}

public:
    void UpdateAction();
    bool TriggerAction(QString str);
    void TriggerAction(TreeBankAction a);
    void SetActionIcon(QAction *action, TreeBankAction a);
    void ApplyTheme();
    QAction *Action(QString str);
    QAction *Action(TreeBankAction a);
    bool TriggerKeyEvent(QKeyEvent *ev);
    bool TriggerKeyEvent(QString str);

private:
    void ResizeViewArea(QSize size);

    QGraphicsScene *m_Scene;
    GraphicsView *m_View;
    Notifier *m_Notifier;
    Receiver *m_Receiver;
    MiniMap *m_MiniMap;
    int m_MiniMapWidth;
    int m_MiniMapLayout;
    bool m_MiniMapWhole;
    Gadgets  *m_Gadgets;
    SharedView m_Gadgets_;

    SharedView m_CurrentView;
    ViewNode *m_CurrentViewNode;

    QMap<TreeBankAction, QAction*> m_ActionTable;

    static QString m_RootName;
    static ViewNode *m_ViewRoot;
    static ViewNode *m_TrashRoot;

    static SharedViewList m_AllViews;
    static View *m_ExtractingDownloadCarrier;
    static SharedViewList m_ViewUpdateBox;
    static NodeList m_NodeDeleteBox;
    static bool m_ViewIterForwardPending;
    static bool m_ViewIterBackwardPending;
    static QHash<quint64, int> m_LeftOutOfSaves;
    static NodeList m_FreshDeleteBox;
    static QList<QPair<NodeList, Node*>> m_Leaving;
    static bool m_DeleteBarrierBooked;

    static int m_TraverseCondition;
    static ViewNode *m_ViewIterForward;
    static ViewNode *m_ViewIterBackward;

    static bool m_TraverseAllView;
    static bool m_PurgeNotifier;
    static bool m_PurgeReceiver;
    static bool m_PurgeView;
    static bool m_EnableNotifierScrollArea;
    static int  m_MaxViewCount;
    static bool m_KeepPinnedViews;
    static int  m_MaxTrashEntryCount;
    static enum Viewport {
        Widget, OpenGLWidget
    } m_Viewport;

    static QMap<QKeySequence, QString> m_KeyMap;
    static QMap<QString, QString> m_MouseMap;

public:
    static bool TakesKey(const QKeySequence &seq){ return !KeyAction(seq).isEmpty(); }
    static QString KeyAction(const QKeySequence &seq);
    static QMap<QKeySequence, QString> GetKeyMap(){ return m_KeyMap;}
    static void DeleteView(View *view);
    static SharedView CreateView(QNetworkRequest req, ViewNode *vn);
    static bool NeedsEngineForVanillaPage(const QUrl &url, const QStringList &set);
    static bool LeavesForItsOwnKind(ViewNode *vn, const QUrl &url);
    void RecreateAt(ViewNode *vn, const QUrl &url);
    enum ViewKind { NoView, LocalKind, WebEngineKind, QuickWebEngineKind, QuickNativeKind, EdgeKind };
    static ViewKind ViewKindFor(const QUrl &url, const QStringList &set);
    static ViewKind ViewKindNamedIn(const QStringList &set);
    static ViewKind KindOf(View *view);
    static bool IsWebView(View *view){
        const ViewKind kind = KindOf(view);
        return kind != NoView && kind != LocalKind;
    }
    static bool HasWindowOfItsOwn(View *view){
        const ViewKind kind = KindOf(view);
        return kind == QuickNativeKind || kind == EdgeKind;
    }
    static bool DrawsViewSource(View *view){
        const ViewKind kind = KindOf(view);
        return kind == WebEngineKind || kind == QuickWebEngineKind || kind == EdgeKind;
    }
    static bool PurgeView(){ return m_PurgeView;}
    static bool EnableNotifierScrollArea(){ return m_EnableNotifierScrollArea;}
};

#endif
