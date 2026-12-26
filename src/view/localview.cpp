#include "const.hpp"
#include "switch.hpp"

#ifdef LOCALVIEW

#include "localview.hpp"

#include "devicescale.hpp"

#include <QNetworkRequest>
#include <QDesktopServices>
#include <QFileSystemModel>
#include <QDir>
#include <QGuiApplication>
#include <QScreen>
#include <QFileIconProvider>
#include <QIcon>
#include <QTimer>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QtAudio>
#include <QMediaMetaData>
#include <QGraphicsVideoItem>
#include <QtConcurrent/QtConcurrent>
#include <QStyle>
#include <QFileInfo>
#include <QClipboard>
#include <QMimeData>
#include <QPointer>

#include "fileoperation.hpp"
#include "mediatype.hpp"
#include "notifier.hpp"
#include "receiver.hpp"
#include "actiontext.hpp"
#include "thumbnail.hpp"
#include "nodetitle.hpp"
#include "networkcontroller.hpp"
#include "mainwindow.hpp"
#include "menukeys.hpp"
#include "menuiconrow.hpp"
#include "treebar.hpp"
#include "toolbar.hpp"
#include "gadgetsstyle.hpp"
#include "dialog.hpp"

int LocalView::m_MediaVolume = 50;
bool LocalView::m_AutoPlayMedia = true;

LocalView::LocalView(TreeBank *parent, QString id, QStringList set)
    : GraphicsTableView(parent, true)
    , View(parent)
{
    Initialize();
    setZValue(COVERING_VIEW_CONTENTS_LAYER);

    SetSortPredicate();

    m_ParentNode = new LocalNode();

    class DummyLocalNode : public LocalNode {
        bool IsDummy() const override { return true;}
    };

    m_DummyLocalNode = new DummyLocalNode();
    m_DummyLocalNode->SetParent(m_ParentNode);

    m_FileOperationRunning = false;
    connect(&m_ReachWatcher, &QFutureWatcher<FileOperation::Reach>::finished,
            this, &LocalView::AskThenDelete, Qt::QueuedConnection);
    connect(&m_WorkWatcher, &QFutureWatcher<QStringList>::finished,
            this, &LocalView::ReportFileOperation);

    m_StillFitsWindow = true;

    m_PixmapItem = new PixmapItem(this);
    m_PixmapItem->setZValue(MULTIMEDIA_LAYER);
    m_PixmapItem->setEnabled(false);
    m_PixmapItem->hide();

    m_VideoItem = new VideoItem(this);
    m_VideoItem->setZValue(MULTIMEDIA_LAYER);
    m_VideoItem->setEnabled(false);
    m_VideoItem->hide();

    m_MediaPlayer = new QMediaPlayer(this);
    m_MediaPlayer->setVideoOutput(m_VideoItem);

    m_AudioOutput = new QAudioOutput(this);
    m_AudioOutput->setVolume(QtAudio::convertVolume(m_MediaVolume / 100.0,
                                                    QtAudio::LogarithmicVolumeScale,
                                                    QtAudio::LinearVolumeScale));
    m_MediaPlayer->setAudioOutput(m_AudioOutput);

    connect(m_MediaPlayer, &QMediaPlayer::metaDataChanged,
            this, &LocalView::OnMediaMetaDataChanged);
    connect(m_MediaPlayer, &QMediaPlayer::errorOccurred,
            this, &LocalView::OnMediaError);

    NetworkAccessManager *nam = NetworkController::GetNetworkAccessManager(id, set);
    m_Page = new Page(this, nam);
    page()->SetView(this);
    ApplySpecificSettings(set);

    if(parent) setParent(parent);

    hide();

}

LocalView::~LocalView(){
    StopImageCollector();
    m_NodesRegister.clear();
    m_ParentNode->Delete();
    m_DummyLocalNode->Delete();
}

QGraphicsObject *LocalView::base(){
    return static_cast<QGraphicsObject*>(this);
}

Page *LocalView::page(){
    return static_cast<Page*>(View::page());
}

TreeBank *LocalView::parent(){
    return View::m_TreeBank;
}

void LocalView::setParent(TreeBank *tb){
    const bool updating = IsAutoUpdating();
    const bool counting = IsCountingFrames();
    StopFrameRateTimer();
    StopAutoUpdateTimer();

    View::SetTreeBank(tb);
    GraphicsTableView::SetTreeBank(tb);
    if(base()->scene()) scene()->removeItem(this);
    if(tb) tb->GetScene()->addItem(this);

    if(scene() && isVisible()){
        if(counting) StartFrameRateTimer();
        if(updating) StartAutoUpdateTimer();
    }
}

void LocalView::Load(const QUrl &url){
    TreeBank::AddToUpdateBox(GetThis().lock());

    StopImageCollector();

    QString path = url.toLocalFile();
    bool supported = false;
    if(IsSupported(url)){
        QStringList splited = path.split(QStringLiteral("/"));
        splited.removeLast();
        path = splited.join(QStringLiteral("/"));
        supported = true;
    }
    QUrl directory = QUrl::fromLocalFile(path);

    m_DisplayType = LocalFolderTree;

    m_NodesRegister.clear();
    foreach(Node *nd, m_ParentNode->GetChildren()) nd->Delete();
    m_ParentNode->ClearChildren();
    m_ParentNode->SetUrl(directory);
    ResetFilter();

    RegisterNodes(directory);

    if(!m_ParentNode->HasNoChildren() && supported){
        NodeList children = m_ParentNode->GetChildren();
        for(int i = 0; i < children.length(); i++){
            if(children[i]->GetUrl() == url){
                CollectNodes(children[i]);
                SwapMediaItem(i);
            }
        }
    } else {
        m_DummyLocalNode->SetParent(m_ParentNode);
        CollectNodes(m_DummyLocalNode);
    }

    m_UpDirectoryButton->SetState(GraphicsButton::NotHovered);

    m_UpDirectoryButton->setVisible(true);
    m_UpDirectoryButton->setEnabled(!UpDirectoryPath(directory.toLocalFile()).isEmpty());
    RelocateHeader();

    emit urlChanged(url);
    emit titleChanged(url.toLocalFile());

    OnLoadFinished(true);

    StartImageCollector(false);
}

void LocalView::Load(const QNetworkRequest &req){
    Load(req.url());
}

void LocalView::Resize(QSizeF size){
    GraphicsTableView::Resize(size);
    StartImageCollector(false);
    Node *nd = m_CurrentNode;
    if(!nd || nd->IsDummy()) return;

    if(!m_StillPixmap.isNull()){
        RelayoutStillPixmap();
        m_PixmapItem->setFocus();
    } else if(
              !m_MediaPlayer->source().isEmpty()
              && IsSupportedVideo(nd->GetUrl())){
        m_VideoItem->setSize(Size());
        m_VideoItem->setOffset(QPointF());
        m_VideoItem->setFocus();
    }
}

QMenu *LocalView::CreateNodeMenu(){
    if(!IsDisplayingNode()) return 0;

    QMenu *menu = new QMenu(GetTreeBank());
    menu->setToolTipsVisible(true);
    (new MenuIconRow(menu))->Install();

    const bool hovered = m_HoveredItemIndex != -1 &&
        m_HoveredItemIndex < m_DisplayThumbnails.length();
    if(hovered){
        menu->addAction(Action(Gadgets::_OpenNode));
        menu->addAction(Action(Gadgets::_OpenNodeOnNewWindow));
        if(GetHoveredNode()->IsDirectory())
            menu->addAction(Action(Gadgets::_DownDirectory));
        menu->addSeparator();
        menu->addAction(Action(Gadgets::_RenameNode));
    }
    if(hovered || !m_NodesRegister.isEmpty()){
        menu->addSeparator();
        menu->addAction(Action(Gadgets::_DeleteNode));
        menu->addAction(Action(Gadgets::_DeleteRightNode));
        menu->addAction(Action(Gadgets::_DeleteLeftNode));
        menu->addAction(Action(Gadgets::_DeleteOtherNode));
    }
    menu->addSeparator();
    if(m_ParentNode &&
       m_ParentNode->GetUrl().toString() != QStringLiteral("file:///")){

        menu->addAction(Action(Gadgets::_UpDirectory));
    }
    menu->addMenu(CreateSortMenu(menu));
    menu->addAction(Action(Gadgets::_Refresh));
    menu->addSeparator();
    menu->addAction(Action(Gadgets::_Close));
    MenuKeys::Show(menu, InputMap::ShownKeys(View::KeyLayers()));

    QAction *card = new QAction(ActionText::MenuLabel(QStringLiteral("OpenCommand")), menu);
    connect(card, &QAction::triggered, this, &LocalView::OpenFileTargetCommand);
    View::AddMenuCommandCell(menu, card);
    return menu;
}

QList<QUrl> LocalView::HeldFiles() const {
    const QSet<Node*> chosen(m_NodesRegister.begin(), m_NodesRegister.end());
    QList<QUrl> files;
    for(Thumbnail *thumb : m_DisplayThumbnails)
        if(chosen.contains(thumb->GetNode())) files << thumb->GetNode()->GetUrl();
    if(files.isEmpty())
        if(Thumbnail *thumb = GetHoveredThumbnail()) files << thumb->GetNode()->GetUrl();
    return files;
}

void LocalView::OpenFileTargetCommand(){
    TreeBank *tb = GetTreeBank();
    if(!tb || !tb->GetReceiver()) return;
    Receiver::TargetArgs target;
    target.files = HeldFiles();
    target.view = GetThis();
    const QPointer<Receiver> receiver = tb->GetReceiver();
    QTimer::singleShot(0, receiver, [receiver, target](){
        if(!receiver) return;
        if(target.files.isEmpty()) receiver->OpenCommand();
        else receiver->OpenTarget(target);
    });
}

bool LocalView::IsSupported(QUrl url){
    return MediaType::IsMedia(url.toLocalFile());
}

bool LocalView::IsSupported(QString path){
    return MediaType::IsMedia(path);
}

bool LocalView::IsSupportedImage(QUrl url){
    return MediaType::IsImage(url.toLocalFile());
}

bool LocalView::IsSupportedImage(QString path){
    return MediaType::IsImage(path);
}

bool LocalView::IsSupportedAudio(QUrl url){
    return MediaType::IsAudio(url.toLocalFile());
}

bool LocalView::IsSupportedAudio(QString path){
    return MediaType::IsAudio(path);
}

bool LocalView::IsSupportedVideo(QUrl url){
    return MediaType::IsVideo(url.toLocalFile());
}

bool LocalView::IsSupportedVideo(QString path){
    return MediaType::IsVideo(path);
}

void LocalView::RegisterNodes(const QUrl &url){
    QString path = url.toLocalFile();

#ifdef Q_OS_WIN
    if(url.toString() == QStringLiteral("file:///")){
        for(char c = 'A'; c <= 'Z'; c++){
            QString rootpath = QString(c) + QStringLiteral(":/");
            QDir rootdir = QDir(rootpath);
            if(rootdir.exists() && rootdir.isReadable()){
                LocalNode *nd = new LocalNode();
                nd->SetUrl(QUrl::fromLocalFile(rootpath));
                nd->SetParent(m_ParentNode);
                m_ParentNode->AppendChild(nd);
            }
        }
    } else
#endif
    {
        QDir dir = QDir(path);
        QStringList list = dir.entryList(QDir::NoDotAndDotDot|QDir::AllEntries|QDir::Hidden);

        int cost = qMin(list.length(), MAXIMUM_LOCALVIEW_MAX_FILEIMAGE);
        LocalNode::RaiseFileImageLimit(cost);

        for(int i = 0; i < list.length(); i++){
            QString file = list[i];
            LocalNode *nd = new LocalNode();
            QString filepath = path.endsWith(QStringLiteral("/")) ?
                path + file : path + QStringLiteral("/") + file;
            nd->SetUrl(QUrl::fromLocalFile(filepath));
            nd->SetParent(m_ParentNode);
            m_ParentNode->AppendChild(nd);
        }
    }
}

void LocalView::Activate(DisplayType type){
    Q_UNUSED(type)
    show();
}

void LocalView::show(){
    setOpacity(1.0);
    QGraphicsObject::show();
    setFocus(Qt::OtherFocusReason);
    setCursor(Qt::ArrowCursor);

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    if(EnableFrameRate()){
        StartFrameRateTimer();
    }
    StartAutoUpdateTimer();

    if(!m_StillPixmap.isNull()){
        RelayoutStillPixmap();
        m_PixmapItem->setEnabled(true);
        m_PixmapItem->show();
        m_PixmapItem->setFocus();
    } else if(
              !m_MediaPlayer->source().isEmpty()
              ){
        m_VideoItem->setEnabled(true);
        m_VideoItem->show();
        m_VideoItem->setFocus();
    }
    if(ViewNode *vn = GetViewNode()) vn->SetLastAccessDateToCurrent();

    RestoreViewState();
    if(!GetTreeBank() || !GetTreeBank()->GetNotifier()) return;
    GetTreeBank()->GetNotifier()->SetScroll(GetScroll());
}

void LocalView::hide(){
    SaveViewState();

    StopFrameRateTimer();
    StopAutoUpdateTimer();
    StopImageCollector();

    QGraphicsObject::hide();
    m_NodesRegister.clear();

}

void LocalView::ClearCache(){
    LocalNode::ClearFileImages();
}

void LocalView::LoadSettings(){
    Settings &s = Application::GlobalSettings();

    m_MediaVolume   = s.value(QStringLiteral("localview/@MediaVolume"),   50)  .value<int>();
    m_AutoPlayMedia = s.value(QStringLiteral("localview/@AutoPlayMedia"), true).value<bool>();

    m_MediaVolume = qBound(0, m_MediaVolume, 100);
}

void LocalView::Connect(TreeBank *tb){
    View::Connect(tb);

    if(tb){
        connect(this, SIGNAL(titleChanged(const QString&)),
                tb->parent(), SLOT(SetWindowTitle(const QString&)), Qt::UniqueConnection);
        if(Notifier *notifier = tb->GetNotifier()){
            connect(this, QOverload<const QString&>::of(&LocalView::statusBarMessage),
                    notifier, QOverload<QString>::of(&Notifier::SetStatus), Qt::UniqueConnection);
            connect(this, QOverload<const QString&, const QString&>::of(&LocalView::statusBarMessage2),
                    notifier, QOverload<QString, QString>::of(&Notifier::SetStatus), Qt::UniqueConnection);
            connect(this, &LocalView::ItemHovered,
                    notifier, &Notifier::SetLink, Qt::UniqueConnection);

            connect(this, &LocalView::ScrollChanged,
                    notifier, &Notifier::SetScroll, Qt::UniqueConnection);
            connect(notifier, &Notifier::ScrollRequest,
                    this, QOverload<QPointF>::of(&LocalView::SetScroll), Qt::UniqueConnection);
        }
        if(Receiver *receiver = tb->GetReceiver()){
            connect(receiver, &Receiver::Download,
                    this, &LocalView::Download, Qt::UniqueConnection);
            connect(receiver, &Receiver::SeekText,
                    this, &LocalView::SeekText, Qt::UniqueConnection);
            connect(receiver, &Receiver::KeyEvent,
                    this, &LocalView::KeyEvent, Qt::UniqueConnection);
            connect(receiver, &Receiver::OpenNodeWithCommand,
                    this, QOverload<QString>::of(&LocalView::ThumbList_OpenNodeWithCommand), Qt::UniqueConnection);

        }
    }

    if(m_VideoItem){
        connect(m_VideoItem, &VideoItem::statusBarMessage,
                this, QOverload<const QString&>::of(&LocalView::statusBarMessage), Qt::UniqueConnection);
    }
}

void LocalView::Disconnect(TreeBank *tb){
    View::Disconnect(tb);

    if(tb){
        disconnect(this, SIGNAL(titleChanged(const QString&)),
                   tb->parent(), SLOT(SetWindowTitle(const QString&)));
        if(Notifier *notifier = tb->GetNotifier()){
            disconnect(this, QOverload<const QString&>::of(&LocalView::statusBarMessage),
                       notifier, QOverload<QString>::of(&Notifier::SetStatus));
            disconnect(this, QOverload<const QString&, const QString&>::of(&LocalView::statusBarMessage2),
                       notifier, QOverload<QString, QString>::of(&Notifier::SetStatus));
            disconnect(this, &LocalView::ItemHovered,
                       notifier, &Notifier::SetLink);

            disconnect(this, &LocalView::ScrollChanged,
                       notifier, &Notifier::SetScroll);
            disconnect(notifier, &Notifier::ScrollRequest,
                       this, QOverload<QPointF>::of(&LocalView::SetScroll));
        }
        if(Receiver *receiver = tb->GetReceiver()){
            disconnect(receiver, &Receiver::Download,
                       this, &LocalView::Download);
            disconnect(receiver, &Receiver::SeekText,
                       this, &LocalView::SeekText);
            disconnect(receiver, &Receiver::KeyEvent,
                       this, &LocalView::KeyEvent);
            disconnect(receiver, &Receiver::OpenNodeWithCommand,
                       this, QOverload<QString>::of(&LocalView::ThumbList_OpenNodeWithCommand));
        }
    }

    if(m_VideoItem){
        disconnect(m_VideoItem, &VideoItem::statusBarMessage,
                   this, QOverload<const QString&>::of(&LocalView::statusBarMessage));
    }
}

void LocalView::UpdateThumbnail(){
    if(GetViewNode()){
        MainWindow *win = Application::GetCurrentWindow();
        const QSize parentsize =
            GetTreeBank() ? GetTreeBank()->size() :
            win ? win->GetTreeBank()->size() :
            !size().isEmpty() ? size() :
            DEFAULT_WINDOW_SIZE;
        const std::optional<QImage> image = RenderedImage(parentsize);
        if(image) SetThumbnailFrom(*image);
    }
}

bool LocalView::TriggerKeyEvent(QKeyEvent *ev){
    QKeySequence seq = Application::MakeKeySequence(ev);
    if(seq.isEmpty()) return false;
    QString str = Gadgets::GetThumbListKeyMap()[seq];
    if(str.isEmpty()) return false;
    TriggerAction(Gadgets::StringToAction(str));
    return true;
}

bool LocalView::TriggerKeyEvent(QString str){
    Application::InputScope key(true);
    QKeySequence seq = Application::MakeKeySequence(str);
    if(seq.isEmpty()) return false;
    str = Gadgets::GetThumbListKeyMap()[seq];
    if(str.isEmpty()) return false;
    TriggerAction(Gadgets::StringToAction(str));
    return true;
}

bool LocalView::TriggerAction(QString str, QVariant data){
    Q_UNUSED(data)
    if(Gadgets::IsValidAction(str))
        TriggerAction(Gadgets::StringToAction(str));
    else return false;
    return true;
}

void LocalView::TriggerAction(Gadgets::GadgetsAction a){
    Action(a)->trigger();
}

QAction *LocalView::Action(QString str, QVariant data){
    Q_UNUSED(data)
    if(Gadgets::IsValidAction(str))
        return Action(Gadgets::StringToAction(str));
    return 0;
}

QAction *LocalView::Action(Gadgets::GadgetsAction a){
    static Gadgets::GadgetsAction previousAction = Gadgets::_NoAction;
    static int sameActionCount = 0;
    a = Gadgets::WithoutRepeat(a, previousAction, sameActionCount);

    QAction *action = m_ActionTable[a];

    if(action){
        switch(a){
        case Gadgets::_Up:
        case Gadgets::_Down:
        case Gadgets::_Right:
        case Gadgets::_Left:
        case Gadgets::_Import:
        case Gadgets::_Export:
        case Gadgets::_AboutVanilla:
        case Gadgets::_AboutQt:
        case Gadgets::_Quit:
        case Gadgets::_ToggleFullScreen:
        case Gadgets::_ToggleMaximized:
        case Gadgets::_ToggleMinimized:
        case Gadgets::_ToggleShaded:
        case Gadgets::_ShadeWindow:
        case Gadgets::_UnshadeWindow:
        case Gadgets::_NewWindow:
        case Gadgets::_CloseWindow:
        case Gadgets::_SwitchWindow:
        case Gadgets::_NextWindow:
        case Gadgets::_PrevWindow:
        case Gadgets::_Close:
        case Gadgets::_Restore:
        case Gadgets::_Recreate:
        case Gadgets::_NextView:
        case Gadgets::_PrevView:
        case Gadgets::_BuryView:
        case Gadgets::_DigView:
        case Gadgets::_FirstView:
        case Gadgets::_SecondView:
        case Gadgets::_ThirdView:
        case Gadgets::_FourthView:
        case Gadgets::_FifthView:
        case Gadgets::_SixthView:
        case Gadgets::_SeventhView:
        case Gadgets::_EighthView:
        case Gadgets::_NinthView:
        case Gadgets::_TenthView:
        case Gadgets::_LastView:
        case Gadgets::_NewViewNode:
        case Gadgets::_CloneViewNode:
        case Gadgets::_TogglePinViewNode:
        case Gadgets::_DisplayViewTree:
        case Gadgets::_DisplayAccessKey:
        case Gadgets::_DisplayTrashTree:
        case Gadgets::_OpenTextSeeker:
        case Gadgets::_OpenQueryEditor:
        case Gadgets::_OpenUrlEditor:
        case Gadgets::_OpenCommand:
        case Gadgets::_ReleaseHiddenView:
            delete action;
            m_ActionTable[a] = action = new QAction(this);
            action->setObjectName(Gadgets::ActionToString(a));
            break;
        default:
            Gadgets::SyncToggle(action, a, GetTreeBank());
            return action;
        }
    } else {
        m_ActionTable[a] = action = new QAction(this);
        action->setObjectName(Gadgets::ActionToString(a));
    }

    switch(a){
    case Gadgets::_Up:          action->setIcon(QApplication::style()->standardIcon(QStyle::SP_ArrowUp));       break;
    case Gadgets::_Down:        action->setIcon(QApplication::style()->standardIcon(QStyle::SP_ArrowDown));     break;
    case Gadgets::_Right:       action->setIcon(QApplication::style()->standardIcon(QStyle::SP_ArrowRight));    break;
    case Gadgets::_Left:        action->setIcon(QApplication::style()->standardIcon(QStyle::SP_ArrowLeft));     break;
    default: break;
    }

    switch(a){
    case Gadgets::_Deactivate:
    case Gadgets::_MakeDirectoryWithSameDomainNode:
    case Gadgets::_RestoreNode:
    case Gadgets::_NewViewNode:
    case Gadgets::_CloneViewNode:
        return action;
    default: break;
    }

    Gadgets::InstallAction(action, a, this, GetTreeBank());

    if(a == Gadgets::_NewNode || a == Gadgets::_CloneNode){
        const QString label = a == Gadgets::_NewNode ? tr("NewNode") : tr("CloneNode");
        action->setText(label);
        action->setToolTip(label);
    }
    return action;
}

VideoItem *LocalView::GetVideoItem(){
    return m_VideoItem;
}

QMediaPlayer *LocalView::GetMediaPlayer(){
    return m_MediaPlayer;
}

void LocalView::ChangeMediaVolume(int diff){
    m_MediaVolume = qBound(0, m_MediaVolume + diff, 100);

    m_AudioOutput->setVolume(QtAudio::convertVolume(m_MediaVolume / 100.0,
                                                    QtAudio::LogarithmicVolumeScale,
                                                    QtAudio::LinearVolumeScale));

    Application::GlobalSettings()
        .setValue(QStringLiteral("localview/@MediaVolume"), m_MediaVolume);
}

bool LocalView::ThumbList_Refresh(){
    if(!IsDisplayingNode()) return false;

    Load(m_ParentNode->GetUrl());
    return true;
}

bool LocalView::ThumbList_RefreshNoScroll(){
    if(!IsDisplayingNode()) return false;

    int scroll = m_CurrentScroll;
    bool hovered = (m_HoveredItemIndex != -1);

    if(!hovered) m_HoveredItemIndex = scroll;

    Load(m_ParentNode->GetUrl());
    return true;
}

bool LocalView::ThumbList_OpenNode(){
    if(!IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){

        if(!ThumbList_DownDirectory()){

            OpenNode(nd);
            return true;
        }
    }
    return false;
}

bool LocalView::ThumbList_OpenNodeOnNewWindow(){
    if(!IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        MainWindow *win = GetTreeBank()->NewWindow();
        if(win->GetTreeBank()->OpenInNewViewNode(nd->GetUrl(), true, GetViewNode()))
            return true;
    }
    return false;
}

bool LocalView::ThumbList_DeleteNode(){
    if(!IsDisplayingNode()) return false;

    if(!m_NodesRegister.isEmpty()){

        m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
        DeleteNodes(m_NodesRegister);
        return true;

    } else if(Node *nd = GetHoveredNode()){

        DeleteNode(nd);
        return true;
    }
    return false;
}

bool LocalView::ThumbList_DeleteRightNode(){
    if(!IsDisplayingNode()) return false;

    if(m_HoveredItemIndex == -1 ||
       m_HoveredItemIndex >= m_DisplayThumbnails.length() - 1) return false;

    NodeList list;
    for(int i = m_HoveredItemIndex + 1; i < m_DisplayThumbnails.length(); i++)
        list << m_DisplayThumbnails[i]->GetNode();

    DeleteNodes(list);
    return true;
}

bool LocalView::ThumbList_DeleteLeftNode(){
    if(!IsDisplayingNode()) return false;

    if(m_HoveredItemIndex <= 0 ||
       m_HoveredItemIndex >= m_DisplayThumbnails.length()) return false;

    NodeList list;
    for(int i = 0; i < m_HoveredItemIndex; i++)
        list << m_DisplayThumbnails[i]->GetNode();

    DeleteNodes(list);
    return true;
}

bool LocalView::ThumbList_DeleteOtherNode(){
    if(!IsDisplayingNode()) return false;

    QSet<Node*> keep(m_NodesRegister.begin(), m_NodesRegister.end());
    if(keep.isEmpty()){
        Node *hovered = GetHoveredNode();
        if(!hovered) return false;
        keep << hovered;
    }

    NodeList list;
    for(int i = 0; i < m_DisplayThumbnails.length(); i++){
        Node *nd = m_DisplayThumbnails[i]->GetNode();
        if(!keep.contains(nd)) list << nd;
    }

    if(list.isEmpty()) return false;

    DeleteNodes(list);
    return true;
}

bool LocalView::ThumbList_PasteNode(){
    if(!IsDisplayingNode() || !m_ParentNode) return false;

    if(m_FileOperationRunning){
        emit statusBarMessage(tr("Another file operation is still running."));
        return false;
    }

    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if(!mime || !mime->hasUrls()) return false;

    const QString directory = m_ParentNode->GetUrl().toLocalFile();
    if(directory.isEmpty()) return false;

    QStringList sources;
    foreach(const QUrl &url, mime->urls()){
        if(url.isLocalFile()) sources << url.toLocalFile();
    }

    if(sources.isEmpty()) return false;

    StartFileOperation
        (tr("Pasting..."),
         [directory, sources](){
             QStringList failed;
             foreach(const QString &source, sources){
                 const QString name = FileOperation::UniqueName
                     (directory, QFileInfo(source).fileName());
                 if(name.isEmpty()){
                     failed << source;
                     continue;
                 }
                 FileOperation::Copy
                     (source, directory + QStringLiteral("/") + name, &failed);
             }
             return failed;
         },
         tr("Could not paste."),
         tr("These could not be copied here:\n%1"));

    return true;
}

bool LocalView::ThumbList_RestoreNode(){
    return false;
}

bool LocalView::ThumbList_NewNode(){
    if(!IsDisplayingNode()) return false;

    if(!GetHoveredNode() || !NewNode()) return false;
    Load(m_ParentNode->GetUrl());
    return true;
}

bool LocalView::ThumbList_CloneNode(){
    if(!IsDisplayingNode()) return false;

    Node *nd = GetHoveredNode();
    return nd && CloneNode(nd);
}

QString LocalView::UpDirectoryPath(const QString &path){
    if(path == QStringLiteral("/")) return QString();
    QDir directory(path);
    if(directory.isRoot()){
#ifdef Q_OS_WIN
        return QStringLiteral("/");
#else
        return QString();
#endif
    }
    if(!directory.cdUp()) return QString();
    QString up = directory.absolutePath();
    if(!up.endsWith(QLatin1Char('/'))) up += QLatin1Char('/');
    return up;
}

QStringList LocalView::PathFolders(const QString &path){
    QStringList folders = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
#ifdef Q_OS_WIN
    folders.prepend(QStringLiteral("/"));
#else
    if(path.startsWith(QLatin1Char('/'))) folders.prepend(QStringLiteral("/"));
#endif
    return folders;
}

QString LocalView::PathOfFolder(const QStringList &folders, int index){
    if(index < 0 || index >= folders.length()) return QString();
    QStringList path = folders.mid(0, index + 1);
#ifdef Q_OS_WIN
    if(path.length() > 1 && path.first() == QStringLiteral("/")) path.removeFirst();
#endif
    QString directory = path.join(QLatin1Char('/'));
    if(directory.startsWith(QStringLiteral("//"))) directory.remove(0, 1);
    if(!directory.endsWith(QLatin1Char('/'))) directory += QLatin1Char('/');
    return directory;
}

QStringList LocalView::BreadcrumbTitles(){
    return PathFolders(m_ParentNode->GetUrl().toLocalFile());
}

void LocalView::BreadcrumbActivated(int index){
    const QStringList folders = PathFolders(m_ParentNode->GetUrl().toLocalFile());
    if(!IsDisplayingNode() || index < 0 || index >= folders.length() - 1) return;

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    Load(QUrl::fromLocalFile(PathOfFolder(folders, index)));
}

bool LocalView::ThumbList_UpDirectory(){
    if(!IsDisplayingNode()) return false;

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    const QString up = UpDirectoryPath(m_ParentNode->GetUrl().toLocalFile());
    if(up.isEmpty()) return false;
    Load(QUrl::fromLocalFile(up));
    return true;
}

bool LocalView::ThumbList_DownDirectory(){
    if(!IsDisplayingNode()) return false;

    Node *nd = GetHoveredNode();
    if(!nd || !nd->IsDirectory()) return false;

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    Load(nd->GetUrl());
    return true;
}

bool LocalView::ThumbList_RenameNode(){
    return GraphicsTableView::ThumbList_RenameNode();
}

bool LocalView::ThumbList_CopyNodeUrl(){
    return GraphicsTableView::ThumbList_CopyNodeUrl();
}

bool LocalView::ThumbList_CopyNodeTitle(){
    return GraphicsTableView::ThumbList_CopyNodeTitle();
}

bool LocalView::ThumbList_CopyNodeAsLink(){
    return GraphicsTableView::ThumbList_CopyNodeAsLink();
}

bool LocalView::ThumbList_OpenNodeWithDefault(){
    return GraphicsTableView::ThumbList_OpenNodeWithDefault();
}

bool LocalView::ThumbList_OpenNodeWithCommand(QString name){
    return GraphicsTableView::ThumbList_OpenNodeWithCommand(name);
}

bool LocalView::ThumbList_MakeLocalNode(){
    return false;
}

bool LocalView::ThumbList_MakeDirectory(){
    if(!IsDisplayingNode()) return false;

    if(!GetHoveredNode() || MakeDirectory().isEmpty()) return false;
    Load(m_ParentNode->GetUrl());
    return true;
}

bool LocalView::ThumbList_MakeDirectoryWithSelectedNode(){
    if(!IsDisplayingNode()) return false;

    QStringList sources;
    for(Node *nd : QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()))
        sources << nd->GetUrl().toLocalFile();
    if(sources.isEmpty()) return false;

    const QString directory = MakeDirectory();
    if(directory.isEmpty()) return false;

    StartFileOperation
        (tr("Moving..."),
         [directory, sources](){
             QStringList failed;
             for(const QString &source : sources)
                 FileOperation::Move
                     (source, directory + QLatin1Char('/') + QFileInfo(source).fileName(), &failed);
             return failed;
         },
         tr("Could not move."),
         tr("These could not be moved:\n%1"));
    return true;
}

bool LocalView::ThumbList_MakeDirectoryWithSameDomainNode(){
    return false;
}

bool LocalView::ThumbList_ToggleTrash(){
    return false;
}

bool LocalView::ThumbList_ApplyChildrenOrder(DisplayArea area, QPointF basepos){
    Q_UNUSED(area) Q_UNUSED(basepos)
    ThumbList_RefreshNoScroll();
    return false;
}

namespace {
    QThreadPool *CollectorPool(){
        static QThreadPool pool;
        return &pool;
    }
    std::atomic_bool g_CollectingEnded(false);
    std::atomic_int g_NewestCollection(0);
}

int LocalView::NewCollection(){
    return ++g_NewestCollection;
}

void LocalView::EndCollecting(){
    g_CollectingEnded.store(true);
    CollectorPool()->waitForDone();
}

void LocalView::StartImageCollector(bool reverse){
    StopImageCollector();
    if(g_CollectingEnded.load()) return;
    if(!isVisible()) return;
    if(GetTreeBank() && GetTreeBank()->GetCurrentView().get() != static_cast<View*>(this)) return;

    const int breath = m_CurrentThumbnailColumnCount * m_CurrentThumbnailLineCount;
    const int scope = static_cast<int>(m_CurrentScroll);
    const int past = qMax(static_cast<int>(breath*0.5), 2 * m_CurrentThumbnailColumnCount);
    const int min = qMax(scope - past, 0);
    const int max = qMin(scope + breath + past,
                         static_cast<int>(m_DisplayThumbnails.length()));
    QStringList paths;
    for(int i = min; i < max; i++){
        const QUrl url = m_DisplayThumbnails[i]->GetNode()->GetUrl();
        if(!url.isEmpty()) paths << url.toLocalFile();
    }
    if(paths.isEmpty()) return;
    if(reverse) std::reverse(paths.begin(), paths.end());

    LocalNode::RaiseFileImageLimit(qMax(2 * breath, max - min));

    m_CollectingCancelled = std::make_shared<std::atomic_bool>(false);
    (void)QtConcurrent::run(CollectorPool(), &LocalView::CollectImages, paths,
                            IconSideFor(m_CurrentThumbnailWidth, m_CurrentThumbnailHeight),
                            NewCollection(),
                            m_CollectingCancelled);
}

void LocalView::StopImageCollector(){
    if(m_CollectingCancelled) m_CollectingCancelled->store(true);
    m_CollectingCancelled.reset();
}

int LocalView::IconSideFor(int cardWidth, int cardHeight){
    const int side = qMin(cardWidth, cardHeight);
    if(side <= MediaType::FileIconSize / 4) return MediaType::FileIconSize / 4;
    if(side <= MediaType::FileIconSize / 2) return MediaType::FileIconSize / 2;
    return MediaType::FileIconSize;
}

bool LocalView::SelectMediaItem(int index, std::function<void()> defaultAction){
    bool result = false;
    TreeBank::AddToUpdateBox(GetThis().lock());

    if(!m_PixmapItem->pixmap().isNull() ||
       !m_MediaPlayer->source().isEmpty()
       ){
        int min = 0;
        int max = m_DisplayThumbnails.length() - 1;
        if(index < min) index = min;
        if(index > max) index = max;
        m_ScrollIndicator->setSelected(false);
        GraphicsTableView::SetScroll(index);
        SwapMediaItem(index);
        m_TargetScroll = index;
        result = true;
    } else {
        defaultAction();
    }
    return result;
}

bool LocalView::ThumbList_ScrollUp(){
    return SelectMediaItem(m_TargetScroll - 1,
                           [this](){ GraphicsTableView::ThumbList_ScrollUp();});
}

bool LocalView::ThumbList_ScrollDown(){
    return SelectMediaItem(m_TargetScroll + 1,
                           [this](){ GraphicsTableView::ThumbList_ScrollDown();});
}

bool LocalView::ThumbList_NextPage(){
    return ThumbList_MoveToNextPage();
}

bool LocalView::ThumbList_PrevPage(){
    return ThumbList_MoveToPrevPage();
}

bool LocalView::ThumbList_MoveToUpperItem(){
    return SelectMediaItem(m_TargetScroll - m_CurrentThumbnailColumnCount,
                           [this](){ GraphicsTableView::ThumbList_MoveToUpperItem();});
}

bool LocalView::ThumbList_MoveToLowerItem(){
    return SelectMediaItem(m_TargetScroll + m_CurrentThumbnailColumnCount,
                           [this](){ GraphicsTableView::ThumbList_MoveToLowerItem();});
}

bool LocalView::ThumbList_MoveToRightItem(){
    return SelectMediaItem(m_TargetScroll + 1,
                           [this](){ GraphicsTableView::ThumbList_MoveToRightItem();});
}

bool LocalView::ThumbList_MoveToLeftItem(){
    return SelectMediaItem(m_TargetScroll - 1,
                           [this](){ GraphicsTableView::ThumbList_MoveToLeftItem();});
}

bool LocalView::ThumbList_MoveToPrevPage(){
    return SelectMediaItem(m_TargetScroll - 1,
                           [this](){ GraphicsTableView::ThumbList_MoveToPrevPage();});
}

bool LocalView::ThumbList_MoveToNextPage(){
    return SelectMediaItem(m_TargetScroll + 1,
                           [this](){ GraphicsTableView::ThumbList_MoveToNextPage();});
}

bool LocalView::ThumbList_MoveToFirstItem(){
    return SelectMediaItem(0,
                           [this](){ GraphicsTableView::ThumbList_MoveToFirstItem();});
}

bool LocalView::ThumbList_MoveToLastItem(){
    return SelectMediaItem(m_DisplayThumbnails.length()-1,
                           [this](){ GraphicsTableView::ThumbList_MoveToLastItem();});
}

bool LocalView::ThumbList_SelectToUpperItem(){
    return GraphicsTableView::ThumbList_SelectToUpperItem();
}

bool LocalView::ThumbList_SelectToLowerItem(){
    return GraphicsTableView::ThumbList_SelectToLowerItem();
}

bool LocalView::ThumbList_SelectToRightItem(){
    return GraphicsTableView::ThumbList_SelectToRightItem();
}

bool LocalView::ThumbList_SelectToLeftItem(){
    return GraphicsTableView::ThumbList_SelectToLeftItem();
}

bool LocalView::ThumbList_SelectToPrevPage(){
    return GraphicsTableView::ThumbList_SelectToPrevPage();
}

bool LocalView::ThumbList_SelectToNextPage(){
    return GraphicsTableView::ThumbList_SelectToNextPage();
}

bool LocalView::ThumbList_SelectToFirstItem(){
    return GraphicsTableView::ThumbList_SelectToFirstItem();
}

bool LocalView::ThumbList_SelectToLastItem(){
    return GraphicsTableView::ThumbList_SelectToLastItem();
}

bool LocalView::ThumbList_SelectItem(){
    return GraphicsTableView::ThumbList_SelectItem();
}

bool LocalView::ThumbList_SelectRange(){
    return GraphicsTableView::ThumbList_SelectRange();
}

bool LocalView::ThumbList_SelectAll(){
    return GraphicsTableView::ThumbList_SelectAll();
}

bool LocalView::ThumbList_ClearSelection(){
    return GraphicsTableView::ThumbList_ClearSelection();
}

bool LocalView::ThumbList_TransferToUpper(){
    return false;
}

bool LocalView::ThumbList_TransferToLower(){
    return false;
}

bool LocalView::ThumbList_TransferToRight(){
    return false;
}

bool LocalView::ThumbList_TransferToLeft(){
    return false;
}

bool LocalView::ThumbList_TransferToPrevPage(){
    return false;
}

bool LocalView::ThumbList_TransferToNextPage(){
    return false;
}

bool LocalView::ThumbList_TransferToFirst(){
    return false;
}

bool LocalView::ThumbList_TransferToLast(){
    return false;
}

bool LocalView::ThumbList_TransferToUpDirectory(){
    return false;
}

bool LocalView::ThumbList_TransferToDownDirectory(){
    return false;
}

bool LocalView::ThumbList_ZoomIn(){
    bool result = GraphicsTableView::ThumbList_ZoomIn();
    GetViewNode()->SetZoom(m_CurrentThumbnailZoomFactor);
    if(result) StartImageCollector(false);
    return result;
}

bool LocalView::ThumbList_ZoomOut(){
    bool result = GraphicsTableView::ThumbList_ZoomOut();
    GetViewNode()->SetZoom(m_CurrentThumbnailZoomFactor);
    if(!result) return false;

    StartImageCollector(false);

    return result;
}

void LocalView::OpenNode(Node *nd){
    if(IsSupported(nd->GetUrl())){
        m_ScrollIndicator->setSelected(false);
        GraphicsTableView::SetScroll(m_HoveredItemIndex);
        SwapMediaItem(m_HoveredItemIndex);
    } else if(nd->IsDirectory() || MediaType::IsPdf(nd->GetUrl().toLocalFile())){
        GetTreeBank()->OpenInNewViewNode(nd->GetUrl(), true, m_ViewNode);
    } else {
        QDesktopServices::openUrl(nd->GetUrl());
    }
}

void LocalView::DeleteNode(Node *nd){
    DeleteNodes(NodeList() << nd);
}

void LocalView::DeleteNodes(NodeList list){
    if(m_FileOperationRunning){
        emit statusBarMessage(tr("Another file operation is still running."));
        return;
    }

    QStringList paths;
    foreach(Node *nd, list){
        if(!nd || nd->IsRoot()) continue;
        const QString path = nd->GetUrl().toLocalFile();
        if(!path.isEmpty()) paths << path;
    }
    if(paths.isEmpty()) return;

    m_PendingPaths = paths;
    m_PendingDirectory = m_ParentNode->GetUrl().toLocalFile();
    m_FileOperationRunning = true;

    emit statusBarMessage(tr("Looking at what would be deleted..."));
    m_ReachWatcher.setFuture
        (QtConcurrent::run([paths](){
            FileOperation::Reach reach = FileOperation::ReachOf(paths);
            reach.trash = FileOperation::HasTrash(paths);
            return reach;
        }));
}

void LocalView::AskThenDelete(){
    const FileOperation::Reach reach = m_ReachWatcher.result();
    emit statusBarMessage(QString());

    if(reach.files == 0 && reach.directories == 0){
        EndFileOperation();
        return;
    }

    const bool trash = reach.trash;
    QString question = trash
        ? tr("Move these to the system trash?")
        : tr("The system trash cannot be used here. Delete these permanently?");
    question += QLatin1Char('\n');
    if(reach.directories != 0)
        question += tr("Directories: %1 (with everything inside them)")
            .arg(reach.directories) + QLatin1Char('\n');
    question += tr("Files: %1").arg(reach.files) + QLatin1Char('\n');
    question += tr("In: %1").arg(m_PendingDirectory);

    ModalDialog *dialog = new ModalDialog();
    dialog->SetTitle(tr("Delete Files."));
    dialog->SetCaption(question);
    dialog->SetButtons(Dialog::Yes | Dialog::No);

    connect(this, &QObject::destroyed, dialog, &ModalDialog::Aborted);

    QPointer<LocalView> self(this);
    const bool ok = dialog->Execute() &&
        dialog->ClickedButton() == Dialog::Yes;
    if(!self) return;

    if(!ok){
        EndFileOperation();
        return;
    }

    if(!m_ParentNode ||
       m_ParentNode->GetUrl().toLocalFile() != m_PendingDirectory){
        EndFileOperation();
        ModelessDialog::Information
            (tr("Nothing was deleted."),
             tr("The listing moved to another directory "
                "while the question was open."), this);
        return;
    }

    const QStringList paths = m_PendingPaths;
    const quintptr window = GetTreeBank() ? GetTreeBank()->window()->effectiveWinId() : 0;
    StartFileOperation
        (tr("Deleting..."),
         [paths, trash, window](){
             QStringList failed;
             for(const QString &path : paths){
                 if(trash) FileOperation::MoveToTrash(path, window, &failed);
                 else FileOperation::Remove(path, &failed);
             }
             return failed;
         },
         tr("Could not delete."),
         tr("These could not be deleted:\n%1"));
}

void LocalView::StartFileOperation(const QString &status,
                                   std::function<QStringList()> work,
                                   const QString &failureTitle,
                                   const QString &failureCaption){
    m_FailureTitle = failureTitle;
    m_FailureCaption = failureCaption;
    m_FileOperationRunning = true;

    emit statusBarMessage(status);
    m_WorkWatcher.setFuture(QtConcurrent::run(work));
}

void LocalView::ReportFileOperation(){
    const QStringList failed = m_WorkWatcher.result();

    EndFileOperation();

    if(m_ParentNode) Load(m_ParentNode->GetUrl());

    if(failed.isEmpty()) return;

    static const int shown = 20;
    QStringList lines = failed.mid(0, shown);
    if(failed.length() > shown)
        lines << tr("...and %1 more.").arg(failed.length() - shown);

    ModelessDialog::Information
        (m_FailureTitle, m_FailureCaption.arg(lines.join(QStringLiteral("\n"))), this);
}

void LocalView::EndFileOperation(){
    m_FileOperationRunning = false;
    m_PendingPaths.clear();
    m_PendingDirectory = QString();
    emit statusBarMessage(QString());
}

bool LocalView::AskName(const QString &title, const QString &caption, const QString &text,
                        QString *name){
#ifdef Q_OS_WIN
    if(m_ParentNode->GetUrl().toString() == QStringLiteral("file:///")) return false;
#endif
    if(m_FileOperationRunning){
        emit statusBarMessage(tr("Another file operation is still running."));
        return false;
    }
    const QPointer<LocalView> self(this);
    const QUrl directory = m_ParentNode->GetUrl();
    bool ok = false;
    *name = ModalDialog::GetText(title, caption, text, &ok);
    return ok && self && !m_FileOperationRunning && m_ParentNode->GetUrl() == directory;
}

bool LocalView::NewNode(){
    const QString parent = m_ParentNode->GetUrl().toLocalFile();
    QString name;
    if(!AskName(tr("Input file name."), tr("Input new file name."), QString(), &name)) return false;
    QFile file(parent + QStringLiteral("/") + name);
    if(!FileOperation::CanTakeName(parent, name) ||
       !file.open(QIODevice::WriteOnly | QIODevice::NewOnly)){
        ModelessDialog::Information
            (tr("Invalid file name."),
             tr("Cannot make file with such name."), this);
        return false;
    }
    file.close();
    return true;
}

bool LocalView::CloneNode(Node *ln){
    const bool directory = ln->IsDirectory();
    const QString parent = m_ParentNode->GetUrl().toLocalFile();
    const QString source = ln->GetUrl().toLocalFile();
    QString name;
    if(!AskName(tr("Input file name."), tr("Input clone file name."),
                QFileInfo(source).fileName(), &name)) return false;
    if(!FileOperation::CanTakeName(parent, name)){
        ModelessDialog::Information
            (directory ? tr("Invalid directory name.") : tr("Invalid file name."),
             directory ? tr("Cannot make directory with such name.")
                       : tr("Cannot make file with such name."), this);
        return false;
    }
    const QString destination = parent + QStringLiteral("/") + name;
    StartFileOperation
        (tr("Copying..."),
         [source, destination](){
             QStringList failed;
             FileOperation::Copy(source, destination, &failed);
             return failed;
         },
         tr("Could not copy."),
         tr("These could not be copied:\n%1"));
    return true;
}

QString LocalView::MakeDirectory(){
    const QString parent = m_ParentNode->GetUrl().toLocalFile();
    QString name;
    if(!AskName(tr("Input directory name."), tr("Input new directory name."), QString(), &name))
        return QString();
    if(!FileOperation::CanTakeName(parent, name) || !QDir(parent).mkdir(name)){
        ModelessDialog::Information
            (tr("Invalid directory name."),
             tr("Cannot make directory with such name."), this);
        return QString();
    }
    return parent + QStringLiteral("/") + name;
}

void LocalView::CollectImages(const QStringList &paths, int iconSide, int collection,
                              std::shared_ptr<std::atomic_bool> cancelled){
    for(const QString &path : paths){
        QMutexLocker locker(&LocalNode::m_DiskAccessMutex);
        if(cancelled->load() || g_CollectingEnded.load()) return;
        CollectImage(path, iconSide, collection == g_NewestCollection.load());
    }
}

void LocalView::CollectImage(const QString &path, int iconSide, bool mayShrink){
    LocalNode::FileImage found = LocalNode::GetFileImage(path);
    if(!found.image.isNull()){
        if(found.iconSide == 0 || found.iconSide == iconSide) return;
        if(found.iconSide > iconSide){
            if(!mayShrink) return;
            LocalNode::SetFileImage(path, { ShrinkIcon(found.image, iconSide), iconSide });
            return;
        }
    } else if(MediaType::IsDecodableImage(path)){
        const QImage image = MediaType::Thumbnail(path, SAVING_THUMBNAIL_SIZE);
        if(!image.isNull()){
            LocalNode::SetFileImage(path, { image, 0 });
            return;
        }
    }

    const QSize size(MediaType::FileIconSize, MediaType::FileIconSize);
    const QIcon icon = QFileIconProvider().icon(QFileInfo(path));
    if(icon.isNull()){
        return;
    }
    const QImage image = MediaType::TrimFileIcon(icon.pixmap(size, 1.0).toImage());
    if(!image.isNull())
        LocalNode::SetFileImage(path, { ShrinkIcon(image, iconSide), iconSide });
}

QImage LocalView::ShrinkIcon(const QImage &icon, int side){
    if(icon.width() <= side && icon.height() <= side) return icon;
    return icon.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

void LocalView::StopPlayback(){
    m_MediaPlayer->stop();
    m_MediaPlayer->setSource(QUrl());
    m_VideoItem->setEnabled(false);
    m_VideoItem->hide();
}

void LocalView::ShowStillPixmap(const QPixmap &pixmap, bool fitToWindow){
    m_StillPixmap = pixmap;
    m_StillFitsWindow = fitToWindow;
    RelayoutStillPixmap();
    m_PixmapItem->setEnabled(true);
    m_PixmapItem->show();
    m_PixmapItem->setFocus();
}

void LocalView::RelayoutStillPixmap(){
    if(m_StillPixmap.isNull()) return;

    const QSize size = Size().toSize();

    if(size.width() <= 0 || size.height() <= 0){
        m_PixmapItem->setPixmap(m_StillPixmap);
        m_PixmapItem->setOffset(QPointF());
        return;
    }

    const bool shrinkOnly =
        !m_StillFitsWindow &&
        m_StillPixmap.width() <= size.width() &&
        m_StillPixmap.height() <= size.height();

    QPixmap scaled = shrinkOnly
        ? m_StillPixmap
        : m_StillPixmap.scaled(size,
                               Qt::KeepAspectRatio,
                               Qt::SmoothTransformation);
    QSizeF diff = (Size() - scaled.size())/2.0;
    m_PixmapItem->setPixmap(scaled);
    m_PixmapItem->setOffset(diff.width(), diff.height());
}

QPixmap LocalView::FileIconPixmap(const QString &path){
    QIcon icon = QFileIconProvider().icon(QFileInfo(path));
    if(icon.isNull()) return QPixmap();
    const int side = DeviceScale::Primary(256);
    return icon.pixmap(QSize(side, side));
}

void LocalView::SwapMediaItem(int index){
    if(m_ParentNode->HasNoChildren()) return;

    if(index == -1){
        m_StillPixmap = QPixmap();
        m_PixmapItem->setPixmap(QPixmap());
        m_PixmapItem->setOffset(QPointF());
        m_PixmapItem->setEnabled(false);
        m_PixmapItem->hide();

        StopPlayback();

        m_CurrentNode = m_ParentNode->GetFirstChild();
        QString path = m_ParentNode->GetUrl().toLocalFile();
        emit urlChanged(QUrl::fromLocalFile(path));
        emit titleChanged(path);
    } else {
        if(index >= m_DisplayThumbnails.length())
            index = m_DisplayThumbnails.length() - 1;

        m_TargetScroll = index;

        Node *nd = m_DisplayThumbnails[index]->GetNode();
        m_CurrentNode = nd;
        emit urlChanged(nd->GetUrl());
        emit titleChanged(nd->GetUrl().toLocalFile());

        QString path = nd->GetUrl().toLocalFile();

        switch(MediaType::KindOfPath(path)){

        case MediaType::Video: {
            if(!m_PixmapItem->pixmap().isNull()){
                m_StillPixmap = QPixmap();
                m_PixmapItem->setPixmap(QPixmap());
                m_PixmapItem->setOffset(QPointF());
                m_PixmapItem->setEnabled(false);
                m_PixmapItem->hide();
            }

            m_MediaPlayer->setSource(nd->GetUrl());
            if(m_AutoPlayMedia) m_MediaPlayer->play();
            m_VideoItem->setSize(Size());
            m_VideoItem->setOffset(QPointF());
            m_VideoItem->setEnabled(true);
            m_VideoItem->show();
            m_VideoItem->setFocus();
            break;
        }
        case MediaType::Audio: {
            m_VideoItem->setEnabled(false);
            m_VideoItem->hide();

            m_MediaPlayer->setSource(nd->GetUrl());
            if(m_AutoPlayMedia) m_MediaPlayer->play();

            QPixmap icon = FileIconPixmap(path);
            if(!icon.isNull()) ShowStillPixmap(icon, false);
            break;
        }
        case MediaType::Image: {
            if(!m_MediaPlayer->source().isEmpty()) StopPlayback();

            QPixmap pixmap = QPixmap(path);
            if(pixmap.isNull()) return;
            ShowStillPixmap(pixmap, true);
            break;
        }
        case MediaType::NotMedia: {
            if(!m_MediaPlayer->source().isEmpty()) StopPlayback();

            QPixmap icon = FileIconPixmap(path);
            if(icon.isNull()) return;
            ShowStillPixmap(icon, false);
            break;
        }
        }
    }
}

void LocalView::OnMediaMetaDataChanged(){
    if(m_MediaPlayer->source().isEmpty()) return;
    if(!m_CurrentNode || m_CurrentNode->IsDummy()) return;
    if(!IsSupportedAudio(m_CurrentNode->GetUrl())) return;

    QVariant art = m_MediaPlayer->metaData().value(QMediaMetaData::CoverArtImage);
    if(!art.isValid())
        art = m_MediaPlayer->metaData().value(QMediaMetaData::ThumbnailImage);
    if(!art.isValid()) return;

    QImage image = art.value<QImage>();
    if(image.isNull()) return;

    ShowStillPixmap(QPixmap::fromImage(image), true);
}

void LocalView::OnMediaError(){
    if(m_MediaPlayer->error() == QMediaPlayer::NoError) return;

    emit statusBarMessage(tr("Cannot play this file.") +
                          QStringLiteral(" ") + m_MediaPlayer->errorString());
    qWarning() << "cannot play" << m_MediaPlayer->source()
               << ":" << m_MediaPlayer->errorString();
}

void LocalView::OnSetViewNode(ViewNode*){}

void LocalView::OnSetThis(WeakView){}

void LocalView::OnLoadStarted(){
    if(!GetViewNode()) return;

    View::OnLoadStarted();
}

void LocalView::OnLoadProgress(int progress){
    View::OnLoadProgress(progress);
}

void LocalView::OnLoadFinished(bool ok){
    View::OnLoadFinished(ok);
}

void LocalView::OnTitleChanged(const QString &title){
    ChangeNodeTitle(title);
}

void LocalView::OnUrlChanged(const QUrl &uri){
    ChangeNodeUrl(uri);
}

void LocalView::OnViewChanged(){
    TreeBank::AddToUpdateBox(GetThis().lock());
}

void LocalView::OnScrollChanged(){
    StartImageCollector();
    SaveScroll();
}

void LocalView::EmitScrollChanged(){
    emit ScrollChanged(GetScroll());
}

QPointF LocalView::GetScroll(){
    return QPointF(0.5,
                   static_cast<double>(m_CurrentScroll) /
                   static_cast<double>(m_DisplayThumbnails.length()));
}

void LocalView::SetScroll(QPointF pos){
    GraphicsTableView::SetScroll(pos);
}

bool LocalView::SaveScroll(){
    if(!GetViewNode()) return false;
    GetViewNode()->SetScrollX(0);
    GetViewNode()->SetScrollY(m_CurrentScroll);
    return true;
}

bool LocalView::RestoreScroll(){
    if(!GetViewNode()) return false;
    GraphicsTableView::SetScroll(GetViewNode()->GetScrollY());
    return true;
}

bool LocalView::SaveZoom(){
    if(!GetViewNode()) return false;
    GetViewNode()->SetZoom(m_CurrentThumbnailZoomFactor);
    return true;
}

bool LocalView::RestoreZoom(){
    if(!GetViewNode()) return false;

    m_CurrentThumbnailZoomFactor = GetViewNode()->GetZoom();
    RelocateContents();
    RelocateScrollBar();

    StartImageCollector(false);

    return true;
}

bool LocalView::SaveHistory(){ return false;}

bool LocalView::RestoreHistory(){ return false;}

void LocalView::Download(QString, QString){}

void LocalView::SeekText(const QString &text, View::FindFlags flags){
    Q_UNUSED(flags)
    SetFilter(text);
}

void LocalView::OnBeforeStartingDisplayGadgets(){
    StopImageCollector();
    for(Thumbnail *thumb : std::as_const(m_DisplayThumbnails)) thumb->setSelected(false);
    for(NodeTitle *title : std::as_const(m_DisplayNodeTitles)) title->setSelected(false);
    m_NodesRegister.clear();
    setOpacity(0.0);
}

void LocalView::OnAfterFinishingDisplayGadgets(){
    setOpacity(1.0);
    StartImageCollector(false);
}

void LocalView::OnFilterChanged(){
    if(!m_CurrentNode) return;
    GraphicsTableView::OnFilterChanged();
    m_NodesRegister.clear();
    StartImageCollector();
}

void LocalView::KeyEvent(QString str){
    TriggerKeyEvent(str);
}

void LocalView::UpKey(){
    UpKeyEvent();
}

void LocalView::DownKey(){
    DownKeyEvent();
}

void LocalView::RightKey(){
    RightKeyEvent();
}

void LocalView::LeftKey(){
    LeftKeyEvent();
}

void LocalView::HomeKey(){
    HomeKeyEvent();
}

void LocalView::EndKey(){
    EndKeyEvent();
}

void LocalView::PageUpKey(){
    PageUpKeyEvent();
}

void LocalView::PageDownKey(){
    PageDownKeyEvent();
}

void LocalView::keyPressEvent(QKeyEvent *ev){
    if(Application::HasAnyModifier(ev) ||
       Application::IsFunctionKey(ev)){

        ev->setAccepted(TriggerKeyEvent(ev));
        return;
    }
    QGraphicsObject::keyPressEvent(ev);

    if(!ev->isAccepted() &&
       !Application::IsOnlyModifier(ev)){

        ev->setAccepted(TriggerKeyEvent(ev));
    }
}

void LocalView::keyReleaseEvent(QKeyEvent *ev){
    Q_UNUSED(ev)
}

void LocalView::dragEnterEvent(QGraphicsSceneDragDropEvent *ev){
    GraphicsTableView::dragEnterEvent(ev);
}

void LocalView::dropEvent(QGraphicsSceneDragDropEvent *ev){
    GraphicsTableView::dropEvent(ev);
}

void LocalView::dragMoveEvent(QGraphicsSceneDragDropEvent *ev){
    GraphicsTableView::dragMoveEvent(ev);
}

void LocalView::dragLeaveEvent(QGraphicsSceneDragDropEvent *ev){
    GraphicsTableView::dragLeaveEvent(ev);
}

void LocalView::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){
    Application::SetCurrentWindow(GetTreeBank()->GetMainWindow());

    if(m_EnableRightGestureLocal &&
       ev->buttons() & Qt::RightButton &&
       !m_GestureStartedPos.isNull()){

        GestureMoved(ev->pos().toPoint());
        emit statusBarMessage(GestureStatusLine(m_RightGestureMap, tr("NoAction")));
        ev->setAccepted(true);
    } else {
        GraphicsTableView::mouseMoveEvent(ev);
    }
}

void LocalView::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    if(!m_PixmapItem->pixmap().isNull() ||
       !m_MediaPlayer->source().isEmpty())
    {
        SwapMediaItem(-1);
    }

    QString mouse;

    Application::AddModifiersToString(mouse, ev->modifiers());
    Application::AddMouseButtonsToString(mouse, ev->buttons() & ~ev->button());
    Application::AddMouseButtonToString(mouse, ev->button());

    if(Gadgets::GetMouseMap().contains(mouse)){

        QString str = Gadgets::GetMouseMap()[mouse];
        if(!str.isEmpty()){

            const QPointer<LocalView> self(this);
            if(!TriggerAction(str, ev->pos().toPoint())){
                ev->setAccepted(false);
                return;
            }
            if(self) GestureAborted();
            ev->setAccepted(true);
            return;
        }
    }

    GestureStarted(ev->pos().toPoint());
    GraphicsTableView::mousePressEvent(ev);
    ev->setAccepted(true);
}

void LocalView::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    emit statusBarMessage(QString());
    if(!m_Gesture.isEmpty()){

        GestureFinished(ev->pos().toPoint(), ev->button());
        ev->setAccepted(true);

    } else {
        GraphicsTableView::mouseReleaseEvent(ev);
    }
    m_GestureStartedPos = QPoint();
}

void LocalView::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *ev){
    if(!ScrollBarAreaRect().contains(ev->pos()))
        ThumbList_UpDirectory();
    ev->setAccepted(true);
}

void LocalView::hoverEnterEvent(QGraphicsSceneHoverEvent *ev){
    GraphicsTableView::hoverEnterEvent(ev);
}

void LocalView::hoverLeaveEvent(QGraphicsSceneHoverEvent *ev){
    GraphicsTableView::hoverLeaveEvent(ev);
}

void LocalView::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    GraphicsTableView::hoverMoveEvent(ev);
}

void LocalView::contextMenuEvent(QGraphicsSceneContextMenuEvent *ev){
    GraphicsTableView::contextMenuEvent(ev);
}

void LocalView::wheelEvent(QGraphicsSceneWheelEvent *ev){
    if(!IsDisplayingNode()) return;

    bool up = ev->delta() > 0;
    bool ignoreStatusBarMessage = true;

    if(!m_PixmapItem->pixmap().isNull() ||
       !m_MediaPlayer->source().isEmpty()
       ){

        if(up) ThumbList_ScrollUp();
        else   ThumbList_ScrollDown();
        ev->setAccepted(true);
        return;
    }

    if(GetTreeBank()->GetView()->MouseEventSource() != Qt::MouseEventSynthesizedBySystem){
        QString wheel;

        Application::AddModifiersToString(wheel, ev->modifiers());
        Application::AddMouseButtonsToString(wheel, ev->buttons());
        Application::AddWheelDirectionToString(wheel, up);

        if(Gadgets::GetMouseMap().contains(wheel)){

            QString str = Gadgets::GetMouseMap()[wheel];
            if(!str.isEmpty()){

                GestureAborted();

                const QPointer<LocalView> self(this);
                if(!TriggerAction(str, ev->pos().toPoint())){
                    ev->setAccepted(false);
                    return;
                }
                if(!self || !scene()){
                    ev->setAccepted(true);
                    return;
                }
            }
            UpdateInPlaceNotifier(ev->pos(), ev->scenePos(), ignoreStatusBarMessage);
            ev->setAccepted(true);
            return;

        }
    }
    ignoreStatusBarMessage = false;
    Scroll(-ev->delta() * m_CurrentThumbnailColumnCount / 120.0);

    UpdateInPlaceNotifier(ev->pos(), ev->scenePos(), ignoreStatusBarMessage);
    ev->setAccepted(true);
}

void LocalView::focusInEvent(QFocusEvent *ev){
    GraphicsTableView::focusInEvent(ev);
    OnFocusIn();
}

void LocalView::focusOutEvent(QFocusEvent *ev){
    GraphicsTableView::focusOutEvent(ev);
    OnFocusOut();
}

void LocalView::KeyPressEvent(QKeyEvent *ev){
    keyPressEvent(ev);
}

void LocalView::KeyReleaseEvent(QKeyEvent *ev){
    keyReleaseEvent(ev);
}

void LocalView::MousePressEvent(QMouseEvent *ev){
    GetTreeBank()->MousePressEvent(ev);
}

void LocalView::MouseReleaseEvent(QMouseEvent *ev){
    GetTreeBank()->MouseReleaseEvent(ev);
}

void LocalView::MouseMoveEvent(QMouseEvent *ev){
    GetTreeBank()->MouseMoveEvent(ev);
}

void LocalView::MouseDoubleClickEvent(QMouseEvent *ev){
    GetTreeBank()->MouseDoubleClickEvent(ev);
}

void LocalView::WheelEvent(QWheelEvent *ev){
    GetTreeBank()->WheelEvent(ev);
}

PixmapItem::PixmapItem(LocalView *parent)
    : QGraphicsPixmapItem(parent)
{
    m_LocalView = parent;
    setFlag(QGraphicsItem::ItemIsFocusable);
}

PixmapItem::~PixmapItem(){}

void PixmapItem::keyPressEvent(QKeyEvent *ev){
    QKeySequence seq = Application::MakeKeySequence(ev);
    if(!seq.isEmpty()){

        if(!m_LocalView->GetMediaPlayer()->source().isEmpty() &&
           m_LocalView->GetVideoItem()->HandleMediaKey(ev)){

        } else if(Application::HasAnyModifier(ev)){
            m_LocalView->TriggerKeyEvent(ev);
            ev->setAccepted(true);

        } else if(ev->key() == Qt::Key_Up ||
                  ev->key() == Qt::Key_Left ||
                  ev->key() == Qt::Key_PageUp ||
                  ev->key() == Qt::Key_Backtab ||
                  ev->key() == Qt::Key_Backspace ||
                  (ev->key() == Qt::Key_Space &&
                   Application::HasShiftModifier(ev))){

            m_LocalView->ThumbList_ScrollUp();

        } else if(ev->key() == Qt::Key_Down ||
                  ev->key() == Qt::Key_Right ||
                  ev->key() == Qt::Key_PageDown ||
                  ev->key() == Qt::Key_Tab ||
                  ev->key() == Qt::Key_Space){

            m_LocalView->ThumbList_ScrollDown();

        } else if(ev->key() == Qt::Key_Home){

            m_LocalView->ThumbList_MoveToFirstItem();

        } else if(ev->key() == Qt::Key_End){

            m_LocalView->ThumbList_MoveToLastItem();

        } else {
            QGraphicsPixmapItem::keyPressEvent(ev);

            if(!ev->isAccepted() &&
               !Application::IsOnlyModifier(ev) &&
               Application::HasNoModifier(ev)){

                m_LocalView->TriggerKeyEvent(ev);
                ev->setAccepted(true);
            }
        }
    }
}

void PixmapItem::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    m_LocalView->SwapMediaItem(-1);
    ev->setAccepted(true);
}

void PixmapItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsPixmapItem::mouseReleaseEvent(ev);
}

void PixmapItem::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsPixmapItem::mouseMoveEvent(ev);
}

VideoItem::VideoItem(LocalView *parent)
    : QGraphicsVideoItem(parent)
{
    m_LocalView = parent;
    setFlag(QGraphicsItem::ItemIsFocusable);
}

VideoItem::~VideoItem(){}

void VideoItem::Play(){
    emit statusBarMessage(tr("play"));
    m_LocalView->GetMediaPlayer()->play();
}

void VideoItem::Pause(){
    emit statusBarMessage(tr("pause"));
    m_LocalView->GetMediaPlayer()->pause();
}

void VideoItem::Stop(){
    emit statusBarMessage(tr("stop"));
    m_LocalView->GetMediaPlayer()->stop();
}

void VideoItem::VolumeUp(){
    emit statusBarMessage(tr("volume up"));
    m_LocalView->ChangeMediaVolume(10);
}

void VideoItem::VolumeDown(){
    emit statusBarMessage(tr("volume down"));
    m_LocalView->ChangeMediaVolume(-10);
}

void VideoItem::SetPositionRelative(qint64 diff){
    QMediaPlayer *player = m_LocalView->GetMediaPlayer();
    player->setPosition(player->position() + diff);
}

bool VideoItem::HandleMediaKey(QKeyEvent *ev){

    if(ev->key() == Qt::Key_Up){

        VolumeUp();

    } else if(ev->key() == Qt::Key_Down){

        VolumeDown();

    } else if(ev->key() == Qt::Key_Left &&
              Application::HasShiftModifier(ev) &&
              Application::HasCtrlModifier(ev)){

        emit statusBarMessage(tr("10 minutes back"));
        SetPositionRelative(-600000);

    } else if(ev->key() == Qt::Key_Right &&
              Application::HasShiftModifier(ev) &&
              Application::HasCtrlModifier(ev)){

        emit statusBarMessage(tr("10 minutes forward"));
        SetPositionRelative(600000);

    } else if(ev->key() == Qt::Key_Left &&
              Application::HasShiftModifier(ev)){

        emit statusBarMessage(tr("5 minutes back"));
        SetPositionRelative(-300000);

    } else if(ev->key() == Qt::Key_Right &&
              Application::HasShiftModifier(ev)){

        emit statusBarMessage(tr("5 minutes forward"));
        SetPositionRelative(300000);

    } else if(ev->key() == Qt::Key_Left &&
              Application::HasCtrlModifier(ev)){

        emit statusBarMessage(tr("1 minute back"));
        SetPositionRelative(-60000);

    } else if(ev->key() == Qt::Key_Right &&
              Application::HasCtrlModifier(ev)){

        emit statusBarMessage(tr("1 minute forward"));
        SetPositionRelative(60000);

    } else if(ev->key() == Qt::Key_Left){

        emit statusBarMessage(tr("10 seconds back"));
        SetPositionRelative(-10000);

    } else if(ev->key() == Qt::Key_Right){

        emit statusBarMessage(tr("10 seconds forward"));
        SetPositionRelative(10000);

    } else if(ev->key() == Qt::Key_Space){

        if(m_LocalView->GetMediaPlayer()->playbackState()
           == QMediaPlayer::PlayingState)
            Pause();
        else
            Play();

    } else {
        return false;
    }

    ev->setAccepted(true);
    return true;
}

void VideoItem::keyPressEvent(QKeyEvent *ev){
    QKeySequence seq = Application::MakeKeySequence(ev);
    if(!seq.isEmpty()){

        if(HandleMediaKey(ev)){

        } else if(ev->key() == Qt::Key_PageDown){

            m_LocalView->ThumbList_MoveToRightItem();
            ev->setAccepted(true);

        } else if(ev->key() == Qt::Key_PageUp){

            m_LocalView->ThumbList_MoveToLeftItem();
            ev->setAccepted(true);

        } else if(ev->key() == Qt::Key_Home){

            m_LocalView->ThumbList_MoveToFirstItem();
            ev->setAccepted(true);

        } else if(ev->key() == Qt::Key_End){

            m_LocalView->ThumbList_MoveToLastItem();
            ev->setAccepted(true);

        } else if(Application::HasAnyModifier(ev)){

            m_LocalView->TriggerKeyEvent(ev);
            ev->setAccepted(true);

        } else {
            QGraphicsVideoItem::keyPressEvent(ev);

            if(!ev->isAccepted() &&
               !Application::IsOnlyModifier(ev) &&
               Application::HasNoModifier(ev)){

                m_LocalView->TriggerKeyEvent(ev);
                ev->setAccepted(true);
            }
        }
    }
}

void VideoItem::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    m_LocalView->SwapMediaItem(-1);
    ev->setAccepted(true);
}

void VideoItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsVideoItem::mouseReleaseEvent(ev);
}

void VideoItem::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsVideoItem::mouseMoveEvent(ev);
}

#endif
