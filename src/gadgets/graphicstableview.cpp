#include "switch.hpp"
#include "const.hpp"
#include "theme.hpp"
#include "menuloop.hpp"

#include "graphicstableview.hpp"

#include <tuple>

#include <QCursor>
#include <QGraphicsView>

#include <QtCore>
#include <QGraphicsObject>
#include <QPropertyAnimation>
#include <QtWidgets>
#include <QtMath>
#include <utility>

#include "dialog.hpp"
#include "application.hpp"
#include "treebank.hpp"
#include "mainwindow.hpp"
#include "view.hpp"
#include "gadgetsstyle.hpp"
#include "webengineview.hpp"

namespace {
    QRectF FoldOrigin(const QRectF &directory, const QRectF &rect, bool title){
        QRectF origin(0, 0, title ? rect.width() : 1, 1);
        origin.moveCenter(QPointF(title ? rect.center().x() : directory.center().x(),
                                  directory.center().y()));
        return origin;
    }
}

NodeList GraphicsTableView::m_SharedSelection = NodeList();

GadgetsStyle *GraphicsTableView::m_Style = nullptr;

GraphicsTableView::NodeCollectionType
GraphicsTableView::m_DefaultNodeCollectionType = GraphicsTableView::Flat;

bool GraphicsTableView::m_EnableCloseButton       = false;
bool GraphicsTableView::m_EnableCloneButton       = false;
QString GraphicsTableView::m_SelectionOperation   = QStringLiteral("None");
bool GraphicsTableView::m_EnableAnimation         = false;
bool GraphicsTableView::m_EnableFrameRate         = false;

GraphicsTableView::GraphicsTableView(TreeBank *parent, bool ownSelection)
    : QGraphicsObject(nullptr)
    , m_NodesRegister(ownSelection ? m_OwnSelection : m_SharedSelection)
{
    m_TreeBank = parent;

    setAcceptHoverEvents(true);
    setAcceptDrops(true);
    setEnabled(true);
    setFlag(QGraphicsItem::ItemIsFocusable);
    setFlag(QGraphicsItem::ItemContainsChildrenInShape);

    setZValue(MAIN_CONTENTS_LAYER);

    class DummyViewNode : public ViewNode {
        bool IsDummy() const override { return true;}
    };

    m_Frame = 0;
    m_FrameRateTimerId = 0;
    m_CurrentFrameRate = 0;

    m_AutoUpdateTimerId = 0;
    m_RepaintTimer.setSingleShot(true);
    m_RepaintTimer.setInterval(0);
    connect(&m_RepaintTimer, &QTimer::timeout, this, [this](){ Update();});

    m_DummyViewNode = new DummyViewNode();

    m_HoveredSpotLight = new SpotLight(this);
    m_InPlaceNotifier = new InPlaceNotifier(this);
    m_CloseButton =
        m_EnableCloseButton ? new CloseButton(this) : nullptr;
    m_CloneButton =
        m_EnableCloneButton ? new CloneButton(this) : nullptr;
    m_SoundButton = new SoundButton(this);

    m_ScrollIndicator = new ScrollIndicator(this);
    m_DisplayType = OtherTree;
    m_TableHeader = new TableHeader(this);
    m_HeaderFilter = new HeaderFilter(this);
    m_FilterDirectory = nullptr;
    m_UpDirectoryButton = new UpDirectoryButton(this);
    m_ToggleTrashButton = new ToggleTrashButton(this);
    m_CloseTableButton = new CloseTableButton(this);
    m_UpDirectoryButton->setZValue(HEADER_BUTTON_LAYER);
    m_ToggleTrashButton->setZValue(HEADER_BUTTON_LAYER);
    m_CloseTableButton->setZValue(HEADER_BUTTON_LAYER);
    m_CloseTableButton->setToolTip(tr("Close the tab list"));

    m_CurrentThumbnailZoomFactor = 1.0f;
    m_ScrollAnimation = new QPropertyAnimation(this, "scroll");
    m_FoldAnimation = new QVariantAnimation(this);
    m_FoldAnimation->setObjectName(QStringLiteral("foldAnimation"));
    m_FoldAnimation->setDuration(200);
    m_FoldAnimation->setStartValue(0.0);
    m_FoldAnimation->setEndValue(1.0);
    m_FoldAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_FoldAnimation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value){
        const qreal progress = value.toReal();
        for(const FoldTransition &entry : m_FoldTransitions){
            const QRectF rect(entry.from.topLeft() * (1 - progress) + entry.to.topLeft() * progress,
                              entry.from.size() * (1 - progress) + entry.to.size() * progress);
            if(entry.ghost){
                const QRectF base = entry.item->boundingRect();
                QTransform transform;
                transform.translate(rect.x(), rect.y());
                transform.scale(rect.width() / base.width(), rect.height() / base.height());
                transform.translate(-base.x(), -base.y());
                entry.item->setTransform(transform);
            } else {
                static_cast<AbstractNodeItem*>(entry.item)->SetTransitionRect(rect);
            }
            entry.item->setOpacity(entry.opacity * (entry.ghost ? 1 - progress :
                                                    entry.entering ? progress : 1));
        }
        Update();
    });
    connect(m_FoldAnimation, &QVariantAnimation::finished,
            this, &GraphicsTableView::FinishFoldAnimation);
    connect(m_ScrollAnimation, &QPropertyAnimation::finished,
            this, &GraphicsTableView::ResetTargetScroll);
    m_ScrollPump.setTimerType(Qt::PreciseTimer);
    connect(&m_ScrollPump, &QTimer::timeout,
            this, &GraphicsTableView::StepScrollAnimation);
    m_CurrentScroll = 0;
    m_TargetScroll = 0;
    m_SelectRect = nullptr;
    m_CurrentNode = nullptr;
    m_StatusBarMessageIsSuspended = false;

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    m_SortFlags = NoSort;
    m_ToggleSortReverseAction = nullptr;
    m_ToggleSortByUrlAction = nullptr;
    m_ToggleSortByTitleAction = nullptr;
    m_ToggleSortByCreateDateAction = nullptr;
    m_ToggleSortByLastUpdateDateAction = nullptr;
    m_ToggleSortByLastAccessDateAction = nullptr;
    SetSortPredicate();
}

GraphicsTableView::~GraphicsTableView(){
    FinishFoldAnimation();
    m_DummyViewNode->Delete();

}

void GraphicsTableView::LoadSettings(){
    Settings &s = Application::GlobalSettings();

    QString style = s.value(QStringLiteral("gadgets/@Style"), QStringLiteral("PlainStyle")).value<QString>();
    GadgetsStyle *style_ = m_Style;

    if(style == QStringLiteral("FlatStyle"))       m_Style = new FlatStyle;
    else if(style == QStringLiteral("GlassStyle")) m_Style = new GlassStyle;
    else                                           m_Style = new PlainStyle;
    if(style_) delete style_;

    m_DefaultNodeCollectionType = NodeCollectionTypeFromName
        (s.value(QStringLiteral("gadgets/thumblist/@NodeCollectionType"), QStringLiteral("Flat")).value<QString>());

    m_EnableCloseButton       = s.value(QStringLiteral("gadgets/thumblist/@EnableCloseButton"),        true).value<bool>();
    m_EnableCloneButton       = s.value(QStringLiteral("gadgets/thumblist/@EnableCloneButton"),        true).value<bool>();
    m_SelectionOperation      = s.value(QStringLiteral("gadgets/thumblist/@SelectionOperation"), QStringLiteral("None")).value<QString>();
    m_EnableAnimation         = s.value(QStringLiteral("gadgets/thumblist/@EnableAnimation"),         true ).value<bool>();
    m_EnableFrameRate         = s.value(QStringLiteral("gadgets/thumblist/@EnableFrameRate"),         false).value<bool>();
}

void GraphicsTableView::SaveSettings(){
    Settings &s = Application::GlobalSettings();

    s.setValue(QStringLiteral("gadgets/@Style"), GetStyle()->StyleName());

    s.setValue(QStringLiteral("gadgets/thumblist/@EnableCloseButton"),       m_EnableCloseButton);
    s.setValue(QStringLiteral("gadgets/thumblist/@EnableCloneButton"),       m_EnableCloneButton);
    s.setValue(QStringLiteral("gadgets/thumblist/@SelectionOperation"),      m_SelectionOperation);
    s.setValue(QStringLiteral("gadgets/thumblist/@EnableAnimation"),         m_EnableAnimation);
}

void GraphicsTableView::Activate(DisplayType type){
    m_DisplayType = type;
    show();
    if(m_TreeBank){
        m_TreeBank->BeforeStartingDisplayGadgets();
    }
    setFocus(Qt::OtherFocusReason);

    QTimer::singleShot(0, this, [this](){
        if(!isVisible()) return;

        if(m_TreeBank && m_TreeBank->GetView() && !m_TreeBank->GetView()->hasFocus()){
            QWidget *holder = QApplication::focusWidget();
            if(!holder || !holder->testAttribute(Qt::WA_InputMethodEnabled))
                m_TreeBank->GetView()->setFocus(Qt::OtherFocusReason);
        }
        if(!hasFocus()) setFocus(Qt::OtherFocusReason);
    });
    setCursor(Qt::ArrowCursor);

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    if(m_EnableFrameRate){
        StartFrameRateTimer();
    }
}

void GraphicsTableView::Deactivate(){
    Close(true);
}

void GraphicsTableView::DeactivateLeavingViewHidden(){
    Close(false);
}

void GraphicsTableView::Close(bool showCurrentView){
    SetHoveredItem(-1);
    FinishFoldAnimation();
    if(m_EnableFrameRate){
        StopFrameRateTimer();
    }
    StopAutoUpdateTimer();
    m_RepaintTimer.stop();
    ResetFilter();
    m_FilterDirectory = nullptr;

    foreach(QGraphicsItem *item, childItems()){
        item->setSelected(false);
        item->setVisible(false);
        item->setEnabled(false);
    }
    m_NodesRegister.clear();

    if(m_TreeBank){
        m_TreeBank->AfterFinishingDisplayGadgets(showCurrentView);
    }
    hide();
}

void GraphicsTableView::IncrementFrame(const QList<QRectF> &region){
    if(!region.isEmpty()) m_Frame++;
}

void GraphicsTableView::StartFrameRateTimer(){
    if(m_FrameRateTimerId) killTimer(m_FrameRateTimerId);
    m_FrameRateTimerId = startTimer(1000);
    connect(scene(), &QGraphicsScene::changed, this, &GraphicsTableView::IncrementFrame,
            Qt::UniqueConnection);
}

void GraphicsTableView::StopFrameRateTimer(){
    if(scene())
        disconnect(scene(), &QGraphicsScene::changed, this, &GraphicsTableView::IncrementFrame);
    if(m_FrameRateTimerId) killTimer(m_FrameRateTimerId);
    m_FrameRateTimerId = 0;
}

void GraphicsTableView::StartAutoUpdateTimer(){
    if(m_AutoUpdateTimerId) killTimer(m_AutoUpdateTimerId);
    m_AutoUpdateTimerId = startTimer(200);
    connect(scene(), &QGraphicsScene::changed, this, &GraphicsTableView::RestartAutoUpdateTimer,
            Qt::UniqueConnection);
}

void GraphicsTableView::StopAutoUpdateTimer(){
    if(scene())
        disconnect(scene(), &QGraphicsScene::changed, this, &GraphicsTableView::RestartAutoUpdateTimer);
    if(m_AutoUpdateTimerId) killTimer(m_AutoUpdateTimerId);
    m_AutoUpdateTimerId = 0;
}

void GraphicsTableView::RestartAutoUpdateTimer(){
    if(m_AutoUpdateTimerId) killTimer(m_AutoUpdateTimerId);
    if(scene()) m_AutoUpdateTimerId = startTimer(scene()->hasFocus() ? 200 : 1000);
    else m_AutoUpdateTimerId = 0;
}

void GraphicsTableView::SetCurrent(Node *nd){
    if(!nd || !nd->GetParent()){
        if(IsDisplayingViewNode() && (!nd || nd->IsViewNode())){
            m_DummyViewNode->SetParent(TreeBank::GetViewRoot());
            nd = m_DummyViewNode;
        } else {
            return;
        }
    }
    CollectNodes(nd);
}

void GraphicsTableView::CollectNodes(Node *nd){
    FinishFoldAnimation();
    if(!nd) return;

    foreach(QGraphicsItem *item, childItems()){
        if(item == m_TableHeader || item == m_HeaderFilter) continue;
        item->setSelected(false);
        item->setVisible(false);
        item->setEnabled(false);
    }
    m_DisplayThumbnails.clear();
    m_DisplayNodeTitles.clear();

    if(!nd->GetParent()){
        if(nd->GetPrimary()){
            nd = nd->GetPrimary();
        } else if(!nd->HasNoChildren()){
            nd = nd->GetFirstChild();
        } else if(nd->IsViewNode()){
            m_DummyViewNode->SetParent(nd);
            nd = m_DummyViewNode;
        } else {
            return;
        }
    }

    if(!nd->IsDummy())
        nd->ResetPrimaryPath();

    if(nd->GetParent() != m_FilterDirectory) ResetFilter();
    m_FilterDirectory = nd->GetParent();
    const QString filter = m_FilterText;

    QString title = nd->GetParent()->GetTitle();
    if(!title.isEmpty()){
        emit titleChanged(tr("Dir - %1").arg(title.split(QStringLiteral(";")).first()));
    }

    QUrl url = nd->GetParent()->GetUrl();
    if(!url.isEmpty()){
        emit urlChanged(url);
    }

    const bool filterIsPattern =
        filter.startsWith(QStringLiteral("/")) && filter.endsWith(QStringLiteral("/"));
    const QRegularExpression filterPattern(filterIsPattern ? filter.mid(1, filter.length() - 2) : QString());
    QStringList filterKeys;
    if(!filter.isEmpty() && !filterIsPattern)
        filterKeys = filter.toLower().split(QRegularExpression(QStringLiteral("[\n\r\t ]+")));

    std::function<void(Node*, int)> convertOneNode = [&](Node *nd, int nest){
        if(filterIsPattern){
            if(!nd->GetTitle().contains(filterPattern))
                return;
        } else if(!filterKeys.isEmpty()){
            const QString title = nd->GetTitle().toLower();
            for(const QString &key : std::as_const(filterKeys)){
                if(!title.contains(key))
                    return;
            }
        }
        Thumbnail *thumb = nullptr;
        NodeTitle *title = nullptr;

        if(m_ThumbnailCache.contains(nd)){
            thumb = m_ThumbnailCache[nd];
            thumb->SetNest(nest);
        } else {
            thumb = new Thumbnail(nd, nest, this);
            m_ThumbnailCache[nd] = thumb;
        }

        if(m_NodeTitleCache.contains(nd)){
            title = m_NodeTitleCache[nd];
            title->SetNest(nest);
        } else {
            title = new NodeTitle(nd, nest, this);
            m_NodeTitleCache[nd] = title;
        }

        thumb->OnSetPrimary(nd->IsPrimaryOfParent());

        m_DisplayThumbnails << thumb;
        m_DisplayNodeTitles << title;
    };

    NodeCollectionType type = GetNodeCollectionType();

    switch (type){
    case Flat:{

        foreach(Node *nd, nd->GetSiblings()){
            convertOneNode(nd, 0);
        }
        break;
    }
    case Recursive:{

        std::function<void (Node*, int)> convertNodeRec;

        convertNodeRec = [&](Node *nd, int nest){
            convertOneNode(nd, nest);
            foreach(Node *n, nd->GetChildren()){
                convertNodeRec(n, nest + 1);
            }
        };

        if(IsDisplayingViewNode()){
            foreach(Node *nd, nd->GetSiblings()){
                convertNodeRec(nd, 0);
            }
        }
        break;
    }
    case Foldable:{
        std::function<void (Node*, int)> convertNodeRec;

        convertNodeRec = [&](Node *nd, int nest){
            convertOneNode(nd, nest);
            if(!nd->GetFolded()){
                foreach(Node *n, nd->GetChildren()){
                    convertNodeRec(n, nest + 1);
                }
            }
        };

        if(IsDisplayingViewNode()){
            foreach(Node *nd, nd->GetSiblings()){
                convertNodeRec(nd, 0);
            }
        }
        break;
    }
    }

    bool hasSuspended = StatusBarMessageIsSuspended();
    if(!hasSuspended) SuspendStatusBarMessage();

    SetHoveredItem(m_HoveredItemIndex);

    if(m_SortFlags & (ByUrl | ByTitle | ByCreateDate | ByLastUpdateDate | ByLastAccessDate)){
        std::sort(m_DisplayThumbnails.begin(), m_DisplayThumbnails.end(),
                  [this](Thumbnail *t1, Thumbnail *t2) -> bool {
                      return m_SortPredicate(t1->GetNode(), t2->GetNode());});

        std::sort(m_DisplayNodeTitles.begin(), m_DisplayNodeTitles.end(),
                  [this](NodeTitle *t1, NodeTitle *t2) -> bool {
                      return m_SortPredicate(t1->GetNode(), t2->GetNode());});
    } else {
        if(m_SortFlags & Reverse){
            std::reverse(m_DisplayThumbnails.begin(), m_DisplayThumbnails.end());
            std::reverse(m_DisplayNodeTitles.begin(), m_DisplayNodeTitles.end());
        }
        if(DirectoriesFirst()){
            std::stable_partition(m_DisplayThumbnails.begin(), m_DisplayThumbnails.end(),
                                  [](Thumbnail *t){ return t->GetNode()->IsDirectory();});
            std::stable_partition(m_DisplayNodeTitles.begin(), m_DisplayNodeTitles.end(),
                                  [](NodeTitle *t){ return t->GetNode()->IsDirectory();});
        }
    }

    LayoutCardSlots();

    m_PrimaryItemIndex = -1;
    Node *primaryNode = nd;
    if((type == Recursive || type == Foldable) && m_DisplayType == ViewTree){
        primaryNode = DisplayedViewNode();
        QSet<Node*> visibleNodes;
        for(Thumbnail *thumb : m_DisplayThumbnails)
            visibleNodes.insert(thumb->GetNode());
        while(primaryNode && !visibleNodes.contains(primaryNode))
            primaryNode = primaryNode->GetParent();
    }

    for(int i = 0; i < m_DisplayThumbnails.length(); i++){
        Thumbnail *thumb = m_DisplayThumbnails[i];
        thumb->setParentItem(this);
        thumb->setVisible(true);
        thumb->setEnabled(true);
        thumb->setPos(0,0);
        thumb->SetIndex(i);
        thumb->UnlockRect();
        NodeTitle *title = m_DisplayNodeTitles[i];
        title->setParentItem(this);
        title->setEnabled(true);
        title->setVisible(true);
        title->setPos(0,0);
        title->SetIndex(i);
        title->UnlockRect();

        switch (type){
        case Flat:
            if(thumb->GetNode()->IsPrimaryOfParent())
                m_PrimaryItemIndex = i;
            break;
        case Recursive:
        case Foldable:
            if(thumb->GetNode() == primaryNode)
                m_PrimaryItemIndex = i;
            break;
        }
    }

    if(m_HoveredSpotLight){
        m_HoveredSpotLight->setEnabled(true);
        m_HoveredSpotLight->setVisible(true);
    }

    m_ScrollIndicator->setEnabled(true);
    m_ScrollIndicator->setVisible(true);

    m_UpDirectoryButton->SetState(GraphicsButton::NotHovered);
    m_ToggleTrashButton->SetState(GraphicsButton::NotHovered);
    m_CloseTableButton->SetState(GraphicsButton::NotHovered);

    if(IsDisplayingViewNode()){
        m_ToggleTrashButton->setEnabled(true);
        m_ToggleTrashButton->setVisible(true);
        m_CloseTableButton->setEnabled(true);
        m_CloseTableButton->setVisible(true);
    } else {
        m_ToggleTrashButton->setEnabled(false);
        m_ToggleTrashButton->setVisible(false);
        m_CloseTableButton->setEnabled(false);
        m_CloseTableButton->setVisible(false);
    }

    m_UpDirectoryButton->setVisible(IsDisplayingViewNode());
    m_UpDirectoryButton->setEnabled(IsDisplayingViewNode() && nd && nd->GetParent() && nd->GetParent()->GetParent());

    RelocateHeader();

    RelocateContents();
    RelocateScrollBar();

    if(m_HoveredItemIndex == -1){
        SetHoveredItem(m_PrimaryItemIndex);
        SetScroll(ScrollForCard(m_PrimaryItemIndex));
    } else if(m_CurrentNode != nd){
        SetScrollToItem(m_CurrentScroll);
    } else {
    }
    m_CurrentNode = nd;
    ResetTargetScroll();

    if(!hasSuspended) ResumeStatusBarMessage();

    if(!StatusBarMessageIsSuspended())
        emit statusBarMessage(tr("Displaying %1 nodes.").arg(m_DisplayThumbnails.length()));
}

void GraphicsTableView::LetGoOf(const QSet<Node*> &going, Node *formerParent){
    if(going.isEmpty()) return;

    m_NodesRegister.removeIf([&going](Node *nd){ return going.contains(nd);});

    Node *landing = formerParent ? formerParent : TreeBank::GetViewRoot();
    bool moved = false;
    if(m_DummyViewNode && going.contains(m_DummyViewNode->GetParent())){
        m_DummyViewNode->SetParent(landing);
        moved = true;
    }
    if(m_CurrentNode && going.contains(m_CurrentNode)){
        if(m_DummyViewNode){
            m_DummyViewNode->SetParent(landing);
            m_CurrentNode = m_DummyViewNode;
        } else {
            m_CurrentNode = nullptr;
        }
        moved = true;
    }

    if(m_CloseButton && going.contains(m_CloseButton->GetNode())) m_CloseButton->UnsetItem();
    if(m_CloneButton && going.contains(m_CloneButton->GetNode())) m_CloneButton->UnsetItem();
    if(m_SoundButton && going.contains(m_SoundButton->GetNode())) m_SoundButton->UnsetItem();
    if(m_InPlaceNotifier && going.contains(m_InPlaceNotifier->GetNode())){
        m_InPlaceNotifier->SetNode(nullptr);
        m_InPlaceNotifier->hide();
    }

    QSet<QGraphicsItem*> dead;
    for(auto it = m_ThumbnailCache.begin(); it != m_ThumbnailCache.end();){
        if(going.contains(it.key())){ dead << it.value(); it = m_ThumbnailCache.erase(it);}
        else ++it;
    }
    for(auto it = m_NodeTitleCache.begin(); it != m_NodeTitleCache.end();){
        if(going.contains(it.key())){ dead << it.value(); it = m_NodeTitleCache.erase(it);}
        else ++it;
    }
    if(!dead.isEmpty() || moved) FinishFoldAnimation();

    const int shown = m_DisplayThumbnails.length() + m_DisplayNodeTitles.length();
    m_DisplayThumbnails.removeIf([&dead](Thumbnail *t){ return dead.contains(t);});
    m_DisplayNodeTitles.removeIf([&dead](NodeTitle *t){ return dead.contains(t);});
    LayoutCardSlots();
    const bool displayed = shown != m_DisplayThumbnails.length() + m_DisplayNodeTitles.length();

    if(displayed || moved){
        if(IsDisplayingNode()){
            ThumbList_RefreshNoScroll();
        } else {
            m_HoveredItemIndex = -1;
        }
    }
    qDeleteAll(dead);
}

bool GraphicsTableView::DeleteNodes(NodeList list){
    FinishFoldAnimation();

    if(m_DisplayThumbnails.isEmpty()) return false;
    if(m_DisplayType == TrashTree){
        const QSet<Node*> asked(list.begin(), list.end());
        QSet<Node*> holding;
        QList<quint64> kept;
        foreach(Thumbnail *thumb, m_DisplayThumbnails){
            Node *nd = thumb->GetNode();
            if(asked.contains(nd) || nd == m_DummyViewNode) continue;
            kept << nd->GetSerial();
            for(Node *above = nd->GetParent(); above; above = above->GetParent())
                holding << above;
        }
        QList<quint64> serials;
        QSet<Node*> tabs;
        foreach(Node *nd, list){
            if(nd == m_DummyViewNode || !TreeBank::IsTrash(nd) || holding.contains(nd)) continue;
            serials << nd->GetSerial();
            foreach(Node *one, NodeList() << nd << nd->GetDescendants())
                if(!one->IsDirectory()) tabs << one;
        }
        if(serials.isEmpty()) return false;
        TreeBank::DiscardFromTrashAsked(serials, tabs.isEmpty() ? serials.size() : tabs.size(),
                                        tr("Trash"), nullptr, kept);
        return true;
    }

    Node::NodeType type;
    Node *parent = m_CurrentNode->GetParent();
    qreal scroll = m_CurrentScroll;
    bool success = false;

    type = m_DisplayThumbnails.first()->GetNode()->GetType();

    foreach(Thumbnail *thumb, m_DisplayThumbnails){
        thumb->setEnabled(false);
        thumb->setVisible(false);
    }
    foreach(NodeTitle *title, m_DisplayNodeTitles){
        title->setEnabled(false);
        title->setVisible(false);
    }
    m_DisplayThumbnails.clear();
    m_DisplayNodeTitles.clear();
    LayoutCardSlots();

    Node *backup = m_CurrentNode;
    m_CurrentNode = nullptr;

    success = m_TreeBank->DeleteNode(list);

    if(!success){
        m_CurrentNode = backup;
        ThumbList_RefreshNoScroll();
        return false;
    }

    if(type == Node::ViewTypeNode){
        m_DummyViewNode->SetParent(parent);
        SetCurrent(m_DummyViewNode);
    }

    SetScroll(scroll);
    ResetTargetScroll();
    if(NearlyEqual(scroll, m_CurrentScroll)) Update();
    m_NodesRegister.clear();
    return true;
}

QMenu *GraphicsTableView::CreateSortMenu(QWidget *parent){
    QMenu *menu = new QMenu(parent ? parent : static_cast<QWidget*>(m_TreeBank));
    menu->setTitle(tr("Sort"));

    if(!m_ToggleSortReverseAction){
        m_ToggleSortReverseAction = new QAction(this);
        m_ToggleSortReverseAction->setText(tr("Reverse"));
        m_ToggleSortReverseAction->setCheckable(true);
        connect(m_ToggleSortReverseAction, &QAction::triggered,
                this, &GraphicsTableView::ToggleSortReverse);
    }
    if(!m_ToggleSortByUrlAction){
        m_ToggleSortByUrlAction = new QAction(this);
        m_ToggleSortByUrlAction->setText(tr("SortByUrl"));
        m_ToggleSortByUrlAction->setCheckable(true);
        connect(m_ToggleSortByUrlAction, &QAction::triggered,
                this, &GraphicsTableView::ToggleSortByUrl);
    }
    if(!m_ToggleSortByTitleAction){
        m_ToggleSortByTitleAction = new QAction(this);
        m_ToggleSortByTitleAction->setText(tr("SortByTitle"));
        m_ToggleSortByTitleAction->setCheckable(true);
        connect(m_ToggleSortByTitleAction, &QAction::triggered,
                this, &GraphicsTableView::ToggleSortByTitle);
    }
    if(!m_ToggleSortByCreateDateAction){
        m_ToggleSortByCreateDateAction = new QAction(this);
        m_ToggleSortByCreateDateAction->setText(tr("SortByCreateDate"));
        m_ToggleSortByCreateDateAction->setCheckable(true);
        connect(m_ToggleSortByCreateDateAction, &QAction::triggered,
                this, &GraphicsTableView::ToggleSortByCreateDate);
    }
    if(!m_ToggleSortByLastUpdateDateAction){
        m_ToggleSortByLastUpdateDateAction = new QAction(this);
        m_ToggleSortByLastUpdateDateAction->setText(tr("SortByLastUpdateDate"));
        m_ToggleSortByLastUpdateDateAction->setCheckable(true);
        connect(m_ToggleSortByLastUpdateDateAction, &QAction::triggered,
                this, &GraphicsTableView::ToggleSortByLastUpdateDate);
    }
    if(!m_ToggleSortByLastAccessDateAction){
        m_ToggleSortByLastAccessDateAction = new QAction(this);
        m_ToggleSortByLastAccessDateAction->setText(tr("SortByLastAccessDate"));
        m_ToggleSortByLastAccessDateAction->setCheckable(true);
        connect(m_ToggleSortByLastAccessDateAction, &QAction::triggered,
                this, &GraphicsTableView::ToggleSortByLastAccessDate);
    }

    m_ToggleSortReverseAction->setChecked(m_SortFlags & Reverse);
    m_ToggleSortByUrlAction->setChecked(m_SortFlags & ByUrl);
    m_ToggleSortByTitleAction->setChecked(m_SortFlags & ByTitle);
    m_ToggleSortByCreateDateAction->setChecked(m_SortFlags & ByCreateDate);
    m_ToggleSortByLastUpdateDateAction->setChecked(m_SortFlags & ByLastUpdateDate);
    m_ToggleSortByLastAccessDateAction->setChecked(m_SortFlags & ByLastAccessDate);

    menu->addAction(m_ToggleSortReverseAction);
    menu->addAction(m_ToggleSortByUrlAction);
    menu->addAction(m_ToggleSortByTitleAction);
    menu->addAction(m_ToggleSortByCreateDateAction);
    menu->addAction(m_ToggleSortByLastUpdateDateAction);
    menu->addAction(m_ToggleSortByLastAccessDateAction);
    return menu;
}

void GraphicsTableView::SetSortPredicate(){
    if(m_SortFlags & ByUrl){
        if(m_SortFlags & Reverse){
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetUrl().toString() > n2->GetUrl().toString();};
        } else {
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetUrl().toString() < n2->GetUrl().toString();};
        }
    } else if(m_SortFlags & ByTitle){
        if(m_SortFlags & Reverse){
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetTitle() > n2->GetTitle();};
        } else {
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetTitle() < n2->GetTitle();};
        }
    } else if(m_SortFlags & ByCreateDate){
        if(m_SortFlags & Reverse){
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetCreateDate() < n2->GetCreateDate();};
        } else {
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetCreateDate() > n2->GetCreateDate();};
        }
    } else if(m_SortFlags & ByLastUpdateDate){
        if(m_SortFlags & Reverse){
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetLastUpdateDate() < n2->GetLastUpdateDate();};
        } else {
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetLastUpdateDate() > n2->GetLastUpdateDate();};
        }
    } else if(m_SortFlags & ByLastAccessDate){
        if(m_SortFlags & Reverse){
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetLastAccessDate() < n2->GetLastAccessDate();};
        } else {
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                return n1->GetLastAccessDate() > n2->GetLastAccessDate();};
        }
    } else {
        if(m_SortFlags & Reverse){
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                if(n1->GetParent() == n2->GetParent())
                    return n1->Index() > n2->Index();
                if(n1->IsAncestorOf(n2)) return false;
                if(n2->IsAncestorOf(n1)) return true;

                NodeList l1 = NodeList() << n1 << n1->GetAncestors();
                NodeList l2 = NodeList() << n2 << n2->GetAncestors();
                while(l1.last() == l2.last()){
                    l1.takeLast();
                    l2.takeLast();
                }
                n1 = l1.last();
                n2 = l2.last();

                return n1->Index() > n2->Index();
            };
        } else {
            m_SortPredicate = [](Node *n1, Node *n2) -> bool {
                if(n1->GetParent() == n2->GetParent())
                    return n1->Index() < n2->Index();
                if(n1->IsAncestorOf(n2)) return true;
                if(n2->IsAncestorOf(n1)) return false;

                NodeList l1 = NodeList() << n1 << n1->GetAncestors();
                NodeList l2 = NodeList() << n2 << n2->GetAncestors();
                while(l1.last() == l2.last()){
                    l1.takeLast();
                    l2.takeLast();
                }
                n1 = l1.last();
                n2 = l2.last();

                return n1->Index() < n2->Index();
            };
        }
    }

    if(DirectoriesFirst()){
        std::function<bool(Node*, Node*)> pred = m_SortPredicate;
        m_SortPredicate = [pred](Node *n1, Node *n2) -> bool {
            if(n1->IsDirectory() != n2->IsDirectory())
                return n1->IsDirectory();
            return pred(n1, n2);
        };
    }
}

void GraphicsTableView::SortNodesByDisplayOrder(NodeList &list){
    if(list.length() < 2) return;

    QHash<Node*, int> order;
    order.reserve(m_DisplayThumbnails.length());
    for(int i = 0; i < m_DisplayThumbnails.length(); i++){
        order.insert(m_DisplayThumbnails[i]->GetNode(), i);
    }
    foreach(Node *nd, list){
        if(!order.contains(nd)){
            std::sort(list.begin(), list.end(), m_SortPredicate);
            return;
        }
    }
    std::sort(list.begin(), list.end(),
              [&order](Node *n1, Node *n2) -> bool {
                  return order.value(n1) < order.value(n2);});
}

void GraphicsTableView::ApplySort(){
    SetSortPredicate();
    ThumbList_RefreshNoScroll();
}

void GraphicsTableView::ToggleSortReverse(){
    m_SortFlags ^= Reverse;
    ApplySort();
}

void GraphicsTableView::ToggleSortByUrl(){
    m_SortFlags ^= ByUrl;
    m_SortFlags &= (ByUrl | Reverse);
    ApplySort();
}

void GraphicsTableView::ToggleSortByTitle(){
    m_SortFlags ^= ByTitle;
    m_SortFlags &= (ByTitle | Reverse);
    ApplySort();
}

void GraphicsTableView::ToggleSortByCreateDate(){
    m_SortFlags ^= ByCreateDate;
    m_SortFlags &= (ByCreateDate | Reverse);
    ApplySort();
}

void GraphicsTableView::ToggleSortByLastUpdateDate(){
    m_SortFlags ^= ByLastUpdateDate;
    m_SortFlags &= (ByLastUpdateDate | Reverse);
    ApplySort();
}

void GraphicsTableView::ToggleSortByLastAccessDate(){
    m_SortFlags ^= ByLastAccessDate;
    m_SortFlags &= (ByLastAccessDate | Reverse);
    ApplySort();
}

void GraphicsTableView::ScheduleRepaint(){
    if(!scene() || !isVisible()) return;
    if(!m_RepaintTimer.isActive()) m_RepaintTimer.start();
}

void GraphicsTableView::Update(QRectF rect){
    if(!scene()) return;
    if(rect.isNull()) rect = scene()->sceneRect();
    update(rect);
}

SpotLight *GraphicsTableView::GetHoveredSpotLight() const {
    return m_HoveredSpotLight;
}

void GraphicsTableView::SetHoveredItem(int index){
    const int len = m_DisplayThumbnails.length();

    if(index >= len) index = len - 1;
    if(index < -1)   index = -1;

    if(m_HoveredItemIndex >= len) m_HoveredItemIndex = len - 1;
    if(m_HoveredItemIndex < -1)   m_HoveredItemIndex = -1;

    if(m_HoveredItemIndex == index) return;

    QList<QRectF> list;
    QList<QGraphicsItem*> glist;

    if(m_HoveredItemIndex != -1){
        if(m_HoveredSpotLight) list << m_HoveredSpotLight->boundingRect();
        if(GetStyle()->UseGraphicsItemUpdate()){
            glist << GetHoveredThumbnail();
            glist << GetHoveredNodeTitle();
        } else {
            list << GetHoveredThumbnail()->boundingRect();
            list << GetHoveredNodeTitle()->boundingRect();
        }
    }

    m_HoveredItemIndex = index;

    if(m_HoveredItemIndex != -1){
        if(m_HoveredSpotLight) list << m_HoveredSpotLight->boundingRect();
        if(GetStyle()->UseGraphicsItemUpdate()){
            glist << GetHoveredThumbnail();
            glist << GetHoveredNodeTitle();
        } else {
            list << GetHoveredThumbnail()->boundingRect();
            list << GetHoveredNodeTitle()->boundingRect();
        }
    }

    foreach(QRectF rect, list){
        update(rect);
    }
    foreach(QGraphicsItem *item, glist){
        item->update();
    }

    if(Node *nd = GetHoveredNode()){
        QString title = nd->GetTitle();
        QString url = nd->GetUrl().toString();

        if(!StatusBarMessageIsSuspended()){

            if(nd->IsDirectory())
                emit ItemHovered(tr("Directory"),
                                 tr("Dir - %1").arg(title.split(QStringLiteral(";")).first()),
                                 QString());
            else
                emit ItemHovered(url, title, QString());
        }
        setCursor(Qt::PointingHandCursor);
    } else {
        emit ItemHovered(QString(), QString(), QString());
        setCursor(Qt::ArrowCursor);
    }
}

void GraphicsTableView::SetHoveredItem(Thumbnail *thumb){
    if(thumb && IsTileCard(m_DisplayThumbnails.indexOf(thumb))){
        if(m_CloseButton) m_CloseButton->UnsetItem();
        if(m_CloneButton) m_CloneButton->UnsetItem();
        if(m_SoundButton) m_SoundButton->UnsetItem();
    } else {
        if(m_CloseButton) m_CloseButton->SetItem(thumb);
        if(m_CloneButton) m_CloneButton->SetItem(thumb);
        if(m_SoundButton) m_SoundButton->SetItem(thumb);
    }
    SetHoveredItem(m_DisplayThumbnails.indexOf(thumb));
}

void GraphicsTableView::SetHoveredItem(NodeTitle *title){
    if(m_CloseButton) m_CloseButton->SetItem(title);
    if(m_CloneButton) m_CloneButton->SetItem(title);
    if(m_SoundButton) m_SoundButton->SetItem(title);
    SetHoveredItem(m_DisplayNodeTitles.indexOf(title));
}

void GraphicsTableView::SetPrimaryItem(int index){
    const int len = m_DisplayThumbnails.length();

    if(index >= len) index = len - 1;
    if(index < -1)   index = -1;

    if(m_PrimaryItemIndex >= len) m_PrimaryItemIndex = len - 1;
    if(m_PrimaryItemIndex < -1)   m_PrimaryItemIndex = -1;

    if(m_PrimaryItemIndex != index) return;

    QList<QRectF> list;

    if(m_PrimaryItemIndex != -1){
        list << GetPrimaryThumbnail()->boundingRect();
        list << GetPrimaryNodeTitle()->boundingRect();
    }

    m_PrimaryItemIndex = index;

    if(m_PrimaryItemIndex != -1){
        list << GetPrimaryThumbnail()->boundingRect();
        list << GetPrimaryNodeTitle()->boundingRect();
    }

    for(QRectF rect : std::as_const(list)){
        update(rect);
    }
}

void GraphicsTableView::SetPrimaryItem(Thumbnail *thumb){
    SetPrimaryItem(m_DisplayThumbnails.indexOf(thumb));
}

void GraphicsTableView::SetPrimaryItem(NodeTitle *title){
    SetPrimaryItem(m_DisplayNodeTitles.indexOf(title));
}

void GraphicsTableView::SetInPlaceNotifierContent(Node *nd){
    if(!m_InPlaceNotifier) return;
    m_InPlaceNotifier->SetNode(nd);
    if(nd){
        m_InPlaceNotifier->setVisible(true);
        m_InPlaceNotifier->setEnabled(true);
    } else {
        m_InPlaceNotifier->setVisible(false);
        m_InPlaceNotifier->setEnabled(false);
    }
}

void GraphicsTableView::SetInPlaceNotifierPosition(QPointF after){
    if(!m_InPlaceNotifier) return;

    QRectF nrect = m_InPlaceNotifier->rect();
    QRectF rect = boundingRect();

    if(after.x() > ScrollBarAreaRect().center().x()){

        after = after - QPointF(nrect.width(), 0);

        if(rect.width() > nrect.width()){
            if(after.x() < rect.left())
                after.setX(rect.left());
        } else {
            after.setX(rect.left());
        }
    } else {

        if(rect.width() > nrect.width()){
            if(after.x() > rect.right() - nrect.width())
                after.setX(rect.right() - nrect.width());
        } else {
            after.setX(rect.left());
        }
    }
    if(rect.height() > nrect.height()){
        if(after.y() > rect.bottom() - nrect.height())
            after.setY(rect.bottom() - nrect.height());
    } else {
        after.setY(rect.top());
    }

    QPointF before = m_InPlaceNotifier->pos();
    m_InPlaceNotifier->setPos(after);

    update(QRectF(before, m_InPlaceNotifier->rect().size()));
}

void GraphicsTableView::UpdateInPlaceNotifier(QPointF pos, QPointF scenePos, bool ignoreStatusBarMessage){
    bool hasSuspended = StatusBarMessageIsSuspended();

    if(ignoreStatusBarMessage && !hasSuspended) SuspendStatusBarMessage();

    if(ThumbnailAreaRect().contains(pos)){
        SetInPlaceNotifierContent(nullptr);
        if(QGraphicsItem *item = scene()->itemAt(pos, transform())){
            if(Thumbnail* thumb = dynamic_cast<Thumbnail*>(item)){
                SetHoveredItem(thumb);
                SetInPlaceNotifierContent(thumb->GetNode());
                SetInPlaceNotifierPosition(scenePos);
                if(ignoreStatusBarMessage && !hasSuspended) ResumeStatusBarMessage();
                return;
            }
        }
    } else if(NodeTitleAreaRect().contains(pos)){
        SetInPlaceNotifierContent(nullptr);
        if(QGraphicsItem *item = scene()->itemAt(pos, transform())){
            if(NodeTitle* title = dynamic_cast<NodeTitle*>(item)){
                SetHoveredItem(title);
                SetInPlaceNotifierContent(title->GetNode());
                SetInPlaceNotifierPosition(scenePos);
                if(ignoreStatusBarMessage && !hasSuspended) ResumeStatusBarMessage();
                return;
            }
        }
    }
    SetHoveredItem(-1);
    SetInPlaceNotifierContent(nullptr);
    if(ignoreStatusBarMessage && !hasSuspended) ResumeStatusBarMessage();
}

void GraphicsTableView::ClearThumbnailSelection(){
    if(scene()->selectedItems().length() < m_DisplayThumbnails.length()){
        foreach(QGraphicsItem *item, scene()->selectedItems()){
            if(Thumbnail *thumb = dynamic_cast<Thumbnail*>(item)){
                if(thumb->isSelected()){
                    RemoveFromSelection(thumb->GetNode());
                    thumb->setSelected(false);
                }
            }
        }
    } else {
        foreach(Thumbnail *thumb, m_DisplayThumbnails){
            if(thumb->isSelected()){
                RemoveFromSelection(thumb->GetNode());
                thumb->setSelected(false);
            }
        }
    }
}

void GraphicsTableView::ClearNodeTitleSelection(){
    if(scene()->selectedItems().length() < m_DisplayNodeTitles.length()){
        foreach(QGraphicsItem *item, scene()->selectedItems()){
            if(NodeTitle *title = dynamic_cast<NodeTitle*>(item)){
                if(title->isSelected()){
                    RemoveFromSelection(title->GetNode());
                    title->setSelected(false);
                }
            }
        }
    } else {
        foreach(NodeTitle *title, m_DisplayNodeTitles){
            if(title->isSelected()){
                RemoveFromSelection(title->GetNode());
                title->setSelected(false);
            }
        }
    }
}

void GraphicsTableView::ClearScrollIndicatorSelection(){
    m_ScrollIndicator->setSelected(false);
}

void GraphicsTableView::ResizeNotify(QSize size){
    Resize(QSizeF(size));
}

void GraphicsTableView::Resize(QSizeF size){
    FinishFoldAnimation();
    if(!scene()) return;
    scene()->setSceneRect(0.0, 0.0, size.width(), size.height());
    prepareGeometryChange();
    m_Size = size;
    RelocateHeader();
    if(IsDisplayingNode()){
        RelocateContents();
        RelocateScrollBar();
        Update();
    }
}

QSizeF GraphicsTableView::Size(){
    return m_Size;
}

QRectF GraphicsTableView::CellRect(int slot) const {
    const int dpi = m_TreeBank ? m_TreeBank->logicalDpiY() : DeviceScale::BaseDpi;
    return QRectF(DeviceScale::FromDpi(DISPLAY_PADDING_LEFT, dpi) + (slot % m_CurrentThumbnailColumnCount) * m_CurrentThumbnailWidth,
                  DeviceScale::FromDpi(DISPLAY_PADDING_Y, dpi)
                  + (HasHeader() ? DeviceScale::FromDpi(GADGETS_HEADER_HEIGHT, dpi) : 0)
                  + (slot / m_CurrentThumbnailColumnCount) * m_CurrentThumbnailHeight
                  - round(m_CurrentScroll
                          / m_CurrentThumbnailColumnCount
                          * m_CurrentThumbnailHeight),
                  m_CurrentThumbnailWidth,
                  m_CurrentThumbnailHeight);
}

QRectF GraphicsTableView::ComputeRect(const Thumbnail *thumb, const int index) const {
    Q_UNUSED(thumb)
    if(index == -1) return QRectF();
    const int slot = SlotOfCard(index);
    const QRectF cell = CellRect(slot);
    const int tile = m_CardTile.value(index, -1);
    if(tile < 0) return cell;
    return Theme::TileRect(cell, m_TileColumns, m_TileLines,
                           m_SlotTileCount.value(slot, m_TileColumns * m_TileLines), tile);
}

static void CellTileGrid(const GraphicsTableView *gtv, int width, int height, int &columns, int &lines){
    Theme::TileGrid(QSizeF(width, height),
                    QSizeF(gtv->ScaleByDevice(PINNED_CARD_TILE_MIN_WIDTH),
                           gtv->ScaleByDevice(PINNED_CARD_TILE_MIN_HEIGHT)),
                    columns, lines);
}

static void CardCells(const QList<Thumbnail*> &cards, int capacity,
                      QVector<int> &cardSlot, QVector<int> &cardTile, QVector<int> &slotFirst){
    cardSlot.clear();
    cardTile.clear();
    slotFirst.clear();
    const int len = cards.length();
    bool any = false;
    for(int i = 0; i < len && !any; i++)
        any = cards[i]->GetNode()->IsPinned();
    if(!any) return;

    cardSlot.resize(len);
    cardTile.resize(len);
    int slot = -1;
    int tile = -1;
    Node *runParent = nullptr;
    for(int i = 0; i < len; i++){
        Node *nd = cards[i]->GetNode();
        if(nd->IsPinned()){
            if(tile >= 0 && tile < capacity - 1 && nd->GetParent() == runParent){
                tile++;
            } else {
                slot++;
                tile = 0;
                slotFirst << i;
            }
            runParent = nd->GetParent();
            cardTile[i] = tile;
        } else {
            slot++;
            tile = -1;
            runParent = nullptr;
            slotFirst << i;
            cardTile[i] = -1;
        }
        cardSlot[i] = slot;
    }
}

void GraphicsTableView::LayoutCardSlots(){
    CellTileGrid(this, m_CurrentThumbnailWidth, m_CurrentThumbnailHeight, m_TileColumns, m_TileLines);
    CardCells(m_DisplayThumbnails, m_TileColumns * m_TileLines,
              m_CardSlot, m_CardTile, m_SlotFirstCard);
    m_SlotTileCount.clear();
    if(m_CardSlot.isEmpty()) return;
    m_SlotTileCount.fill(m_TileColumns * m_TileLines, m_SlotFirstCard.length());
    for(int slot = 0; slot < m_SlotFirstCard.length(); slot++){
        const int first = m_SlotFirstCard[slot];
        if(m_CardTile[first] < 0) continue;
        const bool continued = first > 0 && m_CardTile[first - 1] >= 0
            && m_DisplayThumbnails[first - 1]->GetNode()->GetParent()
               == m_DisplayThumbnails[first]->GetNode()->GetParent();
        if(continued) continue;
        m_SlotTileCount[slot] = CardOfSlot(slot + 1) - first;
    }
}

int GraphicsTableView::CardSlotCount() const {
    return m_CardSlot.isEmpty() ? m_DisplayThumbnails.length() : m_SlotFirstCard.length();
}

int GraphicsTableView::SlotOfCard(int index) const {
    if(m_CardSlot.isEmpty() || index < 0) return index;
    if(index >= m_CardSlot.length()) return CardSlotCount() + index - m_CardSlot.length();
    return m_CardSlot[index];
}

int GraphicsTableView::CardOfSlot(int slot) const {
    if(m_CardSlot.isEmpty() || slot < 0) return slot;
    if(slot >= m_SlotFirstCard.length()) return m_CardSlot.length() + slot - m_SlotFirstCard.length();
    return m_SlotFirstCard[slot];
}

qreal GraphicsTableView::ScrollOfTitle(qreal item) const {
    if(m_CardSlot.isEmpty()) return item;
    if(item <= 0) return 0.0;
    const int whole = static_cast<int>(floor(item));
    const int slot = SlotOfCard(whole);
    const int from = CardOfSlot(slot);
    const int to = CardOfSlot(slot + 1);
    return slot + (to > from ? (item - from) / (to - from) : 0.0);
}

qreal GraphicsTableView::TitleScroll(qreal scroll) const {
    if(m_CardSlot.isEmpty()) return scroll;
    const int whole = static_cast<int>(floor(scroll));
    const int from = CardOfSlot(whole);
    return from + (scroll - whole) * (CardOfSlot(whole + 1) - from);
}

QRectF GraphicsTableView::ComputeRect(const NodeTitle *title, const int index) const {
    Q_UNUSED(title)
    int height = GetStyle()->NodeTitleHeight(const_cast<GraphicsTableView* const>(this));
    if(index == -1) return QRectF();
    const int dpi = m_TreeBank ? m_TreeBank->logicalDpiY() : DeviceScale::BaseDpi;
    const int paddingX = DeviceScale::FromDpi(DISPLAY_PADDING_X, dpi);
    const int paddingLeft = DeviceScale::FromDpi(DISPLAY_PADDING_LEFT, dpi);
    const int scrollBar = DeviceScale::FromDpi(GADGETS_SCROLL_BAR_MARGIN, dpi) * 2
                        + DeviceScale::FromDpi(GADGETS_SCROLL_BAR_WIDTH, dpi);
    return QRectF(paddingLeft
                  + m_CurrentThumbnailWidth * m_CurrentThumbnailColumnCount
                  + scrollBar,
                  DeviceScale::FromDpi(DISPLAY_PADDING_Y, dpi)
                  + (HasHeader() ? DeviceScale::FromDpi(GADGETS_HEADER_HEIGHT, dpi) : 0)
                  + height * index
                  - round(TitleScroll(m_CurrentScroll) * height),

                  m_Size.width()
                  - paddingLeft
                  - (GetStyle()->NodeTitleDrawBorder() ? paddingX : 0)
                  - m_CurrentThumbnailWidth * m_CurrentThumbnailColumnCount
                  - scrollBar,
                  height);
}

void GraphicsTableView::RelocateContents(){
    FinishFoldAnimation();
    GetStyle()->ComputeContentsLayout
        (this,
         m_CurrentThumbnailColumnCount,
         m_CurrentThumbnailLineCount,
         m_CurrentThumbnailWidth,
         m_CurrentThumbnailHeight);
    if(!m_CardSlot.isEmpty()){
        int columns, lines;
        CellTileGrid(this, m_CurrentThumbnailWidth, m_CurrentThumbnailHeight, columns, lines);
        if(columns != m_TileColumns || lines != m_TileLines) LayoutCardSlots();
    }
}

void GraphicsTableView::RelocateScrollBar(){
    QRectF back = ScrollBarAreaRect();
    const int inset = ScaleByDevice(3);
    int height = ScaleByDevice(GADGETS_SCROLL_CONTROLER_HEIGHT);
    if(height > back.height() - ScaleByDevice(5))
        height = static_cast<int>(back.height()) - ScaleByDevice(5);

    const QRectF rect = ScrollIndicatorRect(back, inset, height);

    m_ScrollIndicator->setRect(rect);

    if(!m_ScrollIndicator->isSelected()){

        if(m_DisplayThumbnails.length()){

            const qreal maxY = ScrollIndicatorTravel
                (back.height(), rect.height(), inset);

            m_ScrollIndicator->setPos
                (0, ScrollIndicatorY(maxY, m_CurrentScroll, MaxScroll()));

        } else {

            m_ScrollIndicator->setPos(0, 0);
        }
    }
}

void GraphicsTableView::AppendToSelection(Node *nd){
    m_NodesRegister << nd;
}

void GraphicsTableView::RemoveFromSelection(Node *nd){
    if(m_NodesRegister.contains(nd))
        m_NodesRegister.removeOne(nd);
}

void GraphicsTableView::SetSelectedByIndex(int i){
    if(i < 0 || i >= m_DisplayThumbnails.length()) return;

    Q_ASSERT(m_DisplayThumbnails[i]->GetNode() ==
             m_DisplayNodeTitles[i]->GetNode());

    m_DisplayThumbnails[i]->setSelected(true);
    AppendToSelection(m_DisplayThumbnails[i]->GetNode());

    m_DisplayNodeTitles[i]->setSelected(true);
    AppendToSelection(m_DisplayNodeTitles[i]->GetNode());
}

void GraphicsTableView::SetSelectionRange(Thumbnail* thumb){

    bool selected = false;
    Node *pivot =
        m_NodesRegister.isEmpty() ? thumb->GetNode() : m_NodesRegister.first();

    ClearThumbnailSelection();
    ClearNodeTitleSelection();
    ClearScrollIndicatorSelection();

    AppendToSelection(pivot);
    AppendToSelection(pivot);

    for(int i = 0; i < m_DisplayThumbnails.length(); i++){

        if(m_DisplayThumbnails[i]->GetNode() == pivot){

            m_DisplayThumbnails[i]->setSelected(true);
            m_DisplayNodeTitles[i]->setSelected(true);
            if(m_DisplayThumbnails[i] == thumb) break;

        } else {

            if(m_DisplayThumbnails[i] == thumb || selected)
                SetSelectedByIndex(i);
            if(m_DisplayThumbnails[i] != thumb) continue;
        }
        if(selected) break;
        selected = true;
    }
}

void GraphicsTableView::SetSelectionRange(NodeTitle *title){

    bool selected = false;
    Node *pivot =
        m_NodesRegister.isEmpty() ? title->GetNode() : m_NodesRegister.first();

    ClearThumbnailSelection();
    ClearNodeTitleSelection();
    ClearScrollIndicatorSelection();

    AppendToSelection(pivot);
    AppendToSelection(pivot);

    for(int i = 0; i < m_DisplayNodeTitles.length(); i++){

        if(m_DisplayNodeTitles[i]->GetNode() == pivot){

            m_DisplayThumbnails[i]->setSelected(true);
            m_DisplayNodeTitles[i]->setSelected(true);
            if(m_DisplayNodeTitles[i] == title) break;

        } else {

            if(m_DisplayNodeTitles[i] == title || selected)
                SetSelectedByIndex(i);
            if(m_DisplayNodeTitles[i] != title) continue;
        }
        if(selected) break;
        selected = true;
    }
}

bool GraphicsTableView::MoveTo(bool basedOnScroll, std::function<int(int, int)> compute){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    qreal cur = basedOnScroll ? m_TargetScroll : m_HoveredItemIndex;
    int len = m_DisplayThumbnails.length();

    SetHoveredItem(compute(static_cast<int>(cur), len));
    ClearScrollIndicatorSelection();

    if(basedOnScroll)
        Scroll(SlotOfCard(m_HoveredItemIndex) - m_TargetScroll);
    else
        Scroll(ScrollForCard(m_HoveredItemIndex) - m_TargetScroll);

    return true;
}

bool GraphicsTableView::SelectTo(std::function<void()> move){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(m_NodesRegister.isEmpty()) SetSelectedByIndex(m_HoveredItemIndex);
    move();
    SetSelectionRange(GetHoveredThumbnail());
    return true;
}

bool GraphicsTableView::TransferTo(bool toRight, bool basedOnScroll,
                                   std::function<int(Thumbnail*, int, int)> compute,
                                   bool byLine){
    if(!m_CurrentNode ||
       !IsDisplayingViewNode() ||
       m_NodesRegister.isEmpty()){
        return false;
    }

    m_NodesRegister.clear();

    Thumbnail *thumb = basedOnScroll ? GetScrolledThumbnail() : GetHoveredThumbnail();

    if(!thumb) return false;

    Thumbnail *neighbor = nullptr;
    QList<Thumbnail*> &thumbs = m_DisplayThumbnails;
    QList<Thumbnail*> selected = QList<Thumbnail*>();
    foreach(QGraphicsItem *item, scene()->selectedItems()){
        if(Thumbnail *t = dynamic_cast<Thumbnail*>(item)){
            selected << t;
        } else if(NodeTitle *n = dynamic_cast<NodeTitle*>(item)){
            selected << thumbs[m_DisplayNodeTitles.indexOf(n)];
        }
    }

    if(toRight){
        for(int i = thumbs.indexOf(thumb); i < thumbs.length(); i++){
            if(!selected.contains(thumbs[i])){
                neighbor = thumbs[i];
                break;
            }
        }
    } else {
        for(int i = thumbs.indexOf(thumb); i >= 0; i--){
            if(!selected.contains(thumbs[i])){
                neighbor = thumbs[i];
                break;
            }
        }
    }

    foreach(Thumbnail *t, selected){
        if(thumbs.contains(t))
            thumbs.removeOne(t);
        else
            selected.removeOne(t);
    }

    std::sort(selected.begin(), selected.end(),
              [](Thumbnail *t1, Thumbnail *t2) -> bool {
                  return t1->GetIndex() < t2->GetIndex();});

    int cur = thumbs.indexOf(neighbor);
    int len = thumbs.length();

    int insertPoint;
    QVector<int> cardSlot, cardTile, slotFirst;
    if(byLine) CardCells(thumbs, m_TileColumns * m_TileLines, cardSlot, cardTile, slotFirst);
    if(!slotFirst.isEmpty()){
        const int cells = slotFirst.length();
        const int at = compute(neighbor, cur < 0 ? cur : cardSlot[cur], cells);
        insertPoint = at < 0 ? 0 : at >= cells ? len : slotFirst[at];
    } else {
        insertPoint = compute(neighbor, cur, len);
    }

    Node *parent = nullptr;
    NodeList children1;
    NodeList children2;
    NodeList reg;
    NodeList list;
    foreach(Thumbnail *t, thumbs.mid(0, insertPoint)){
        children1 << t->GetNode();
    }
    foreach(Thumbnail *t, thumbs.mid(insertPoint)){
        children2 << t->GetNode();
    }
    foreach(Thumbnail *t, selected){
        reg << t->GetNode();
    }
    if(reg.isEmpty()) return false;

    if(!children2.isEmpty())
        parent = children2.first()->GetParent();
    else if(!children1.isEmpty())
        parent = children1.last()->GetParent();

    if(GetNodeCollectionType() == Flat){

        if(!parent) parent = reg[0]->GetParent();
        list = children1 + reg + children2;

        m_SortFlags = NoSort;
        SetSortPredicate();

    } else if(parent && m_SortFlags == NoSort){

        foreach(Node *nd, children1){
            if(nd->GetParent() == parent) list << nd;
        }

        list << reg;

        foreach(Node *nd, children2){
            if(nd->GetParent() == parent) list << nd;
        }
    } else {
        return false;
    }

    bool success = m_TreeBank->SetChildrenOrder(parent, list);

    bool hasSuspended = StatusBarMessageIsSuspended();
    if(!hasSuspended) SuspendStatusBarMessage();

    ThumbList_Refresh();

    if(!hasSuspended) ResumeStatusBarMessage();

    const QSet<Node*> regSet(reg.begin(), reg.end());
    QList<int> moved;
    for(int i = 0; i < m_DisplayThumbnails.length(); i++)
        if(regSet.contains(m_DisplayThumbnails[i]->GetNode())) moved << i;

    if(success){
        SetHoveredItem(moved.isEmpty() ? insertPoint : moved.first());
        ClearScrollIndicatorSelection();

        if(basedOnScroll)
            Scroll(SlotOfCard(m_HoveredItemIndex) - m_TargetScroll);
        else
            Scroll(ScrollForCard(m_HoveredItemIndex) - m_TargetScroll);
    }

    foreach(int i, moved) SetSelectedByIndex(i);
    return true;
}

std::optional<QImage> GraphicsTableView::RenderedImage(QSize size){
    QImage image(size, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    paint(&painter);

    int count = 0;
    foreach(QGraphicsItem *item, childItems()){
        if(item->isVisible()){
            if(item->zValue() > SPOT_LIGHT_LAYER) break;

            item->paint(&painter, nullptr);
            count++;
        }
    }

    painter.end();

    if(!count) return std::nullopt;
    return image;
}

void GraphicsTableView::RenderBackground(QPainter *painter){
    GetStyle()->RenderBackground(this, painter);
}

QRectF GraphicsTableView::boundingRect() const {
    return QRectF(QPointF(), m_Size);
}

void GraphicsTableView::paint(QPainter *painter,
                              const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(option) Q_UNUSED(widget)

    if(m_ScrollAnimation->state() == QAbstractAnimation::Paused && !m_ScrollStepQueued){
        m_ScrollStepQueued = true;
        QMetaObject::invokeMethod(this, [this](){
            m_ScrollStepQueued = false;
            StepScrollAnimation();
        }, Qt::QueuedConnection);
    }

    painter->setRenderHint(QPainter::Antialiasing, false);

    RenderBackground(painter);
    if(!IsDisplayingNode()) return;

    painter->save();

    if(GADGETS_SCROLL_BAR_DRAW_BORDER || GetStyle()->NodeTitleDrawBorder())
        painter->setRenderHint(QPainter::Antialiasing, false);

    if(GADGETS_SCROLL_BAR_DRAW_BORDER && GetStyle()->DrawsScrollBarTrack()){
        const QColor white(255,255,255,255);
        const QPen pen(white);
        painter->setPen(pen);

        const QColor gray(127,127,127,170);
        const QBrush brush(gray);
        painter->setBrush(brush);

        painter->drawRect(ScrollBarAreaRect());
    }

    if(GetStyle()->NodeTitleDrawBorder()){
        const QColor white(255,255,255,255);
        const QPen pen(white);
        painter->setPen(pen);

        const QColor black(0,0,0,50);
        const QBrush brush(black);
        painter->setBrush(brush);

        const QRectF rect = NodeTitleAreaRect();

        if(rect.isValid()){
            painter->drawRect(rect);
        }
    }
    painter->restore();
}

int GraphicsTableView::ContentsTop() const {
    return ScaleByDevice(DISPLAY_PADDING_Y)
        + (HasHeader() ? ScaleByDevice(GADGETS_HEADER_HEIGHT) : 0);
}

QRectF GraphicsTableView::HeaderRect() const {
    return QRectF(0.0, 0.0, m_Size.width(), ScaleByDevice(GADGETS_HEADER_HEIGHT));
}

QString GraphicsTableView::HeaderButtonLabel(const GraphicsButton *button) const {
    if(button == m_UpDirectoryButton) return tr("Up");
    if(button == m_ToggleTrashButton)
        return m_DisplayType == TrashTree ? tr("Tab list") : tr("Trash");
    return QString();
}

QRectF GraphicsTableView::HeaderButtonRect(const GraphicsButton *button) const {
    const qreal height = ScaleByDevice(GADGETS_HEADER_BUTTON_HEIGHT);
    const qreal top = (ScaleByDevice(GADGETS_HEADER_HEIGHT) - height) / 2.0;
    const qreal chrome = ScaleByDevice(8) * 2
                       + ScaleByDevice(GADGETS_HEADER_ICON_SIZE)
                       + ScaleByDevice(5);
    const QFontMetricsF metrics(GadgetsHeaderFont());
    const GraphicsButton *buttons[] = { m_UpDirectoryButton, m_ToggleTrashButton };

    qreal left = ScaleByDevice(DISPLAY_PADDING_X);
    QRectF rect;
    for(const GraphicsButton *b : buttons){
        if(b == m_ToggleTrashButton && m_DisplayType != ViewTree && m_DisplayType != TrashTree)
            continue;
        rect = QRectF(left, top, chrome + metrics.horizontalAdvance(HeaderButtonLabel(b)), height);
        if(b == button) return rect;
        left = rect.right() + ScaleByDevice(6);
    }
    return button ? QRectF() : rect;
}

QRectF GraphicsTableView::HeaderCloseRect() const {
    if(m_DisplayType != ViewTree && m_DisplayType != TrashTree) return QRectF();
    const qreal side = ScaleByDevice(GADGETS_HEADER_BUTTON_HEIGHT);
    const qreal top = (ScaleByDevice(GADGETS_HEADER_HEIGHT) - side) / 2.0;
    const qreal right = m_Size.width() - ScaleByDevice(6);
    return QRectF(right - side, top, side, side);
}

namespace {
    NodeList BreadcrumbNodes(Node *current){
        NodeList nodes;
        if(!current) return nodes;
        for(Node *nd = current->GetParent(); nd; nd = nd->GetParent())
            nodes.prepend(nd);
        return nodes;
    }
}

QStringList GraphicsTableView::BreadcrumbTitles(){
    QStringList titles;
    const NodeList nodes = BreadcrumbNodes(m_CurrentNode);
    for(int i = 0; i < nodes.length(); i++){
        if(i == 0) titles << (m_DisplayType == TrashTree ? tr("Trash") : tr("Tab list"));
        else titles << nodes[i]->ReadableTitle();
    }
    return titles;
}

void GraphicsTableView::BreadcrumbActivated(int index){
    const NodeList nodes = BreadcrumbNodes(m_CurrentNode);
    if(!IsDisplayingNode() || index < 0 || index >= nodes.length() - 1) return;

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    qreal scroll = m_CurrentScroll;
    SetCurrent(nodes[index + 1]);
    if(NearlyEqual(scroll, m_CurrentScroll)) Update();
}

QRectF GraphicsTableView::HeaderFilterRect() const {
    const qreal height = ScaleByDevice(GADGETS_HEADER_BUTTON_HEIGHT);
    const qreal top = (ScaleByDevice(GADGETS_HEADER_HEIGHT) - height) / 2.0;
    const QRectF close = HeaderCloseRect();
    const qreal right = close.isNull()
        ? m_Size.width() - ScaleByDevice(DISPLAY_PADDING_X)
        : close.left() - ScaleByDevice(6);
    const qreal width = qMin<qreal>(ScaleByDevice(GADGETS_HEADER_FILTER_WIDTH), m_Size.width() / 4.0);
    return QRectF(right - width, top, width, height);
}

QString GraphicsTableView::HeaderFilterPlaceholder() const {
    return tr("Filter");
}

void GraphicsTableView::SetFilter(const QString &text){
    if(m_FilterText == text) return;
    m_FilterText = text;
    if(m_HeaderFilter->Text() != text) m_HeaderFilter->SetText(text);
    OnFilterChanged();
}

void GraphicsTableView::ResetFilter(){
    m_FilterText.clear();
    if(!m_HeaderFilter->Text().isEmpty()) m_HeaderFilter->SetText(QString());
}

void GraphicsTableView::OnFilterChanged(){
    if(!m_CurrentNode) return;
    CollectNodes(m_CurrentNode);
    ThumbList_MoveToFirstItem();
    update();
}

void GraphicsTableView::RelocateHeader(){
    m_TableHeader->setVisible(HasHeader());
    m_TableHeader->setEnabled(HasHeader());
    m_TableHeader->SetRect(HeaderRect());
    m_UpDirectoryButton->SetRect(HeaderButtonRect(m_UpDirectoryButton));
    m_ToggleTrashButton->SetRect(HeaderButtonRect(m_ToggleTrashButton));
    m_CloseTableButton->SetRect(HeaderCloseRect());
    m_HeaderFilter->setVisible(HasHeader());
    m_HeaderFilter->setEnabled(HasHeader());
    m_HeaderFilter->SetRect(HeaderFilterRect());
}

QRectF GraphicsTableView::ThumbnailAreaRect(){
    return GetStyle()->ThumbnailAreaRect(this);
}

QRectF GraphicsTableView::NodeTitleAreaRect(){
    return GetStyle()->NodeTitleAreaRect(this);
}

QRectF GraphicsTableView::ScrollBarAreaRect(){
    return GetStyle()->ScrollBarAreaRect(this);
}

GadgetsStyle *GraphicsTableView::GetStyle(){
    return m_Style;
}

GraphicsTableView::NodeCollectionType GraphicsTableView::DefaultNodeCollectionType(){
    return m_DefaultNodeCollectionType;
}

QString GraphicsTableView::NodeCollectionTypeName(NodeCollectionType type){
    switch(type){
    case Recursive: return QStringLiteral("Recursive");
    case Foldable:  return QStringLiteral("Foldable");
    case Flat:      break;
    }
    return QStringLiteral("Flat");
}

GraphicsTableView::NodeCollectionType
GraphicsTableView::NodeCollectionTypeFromName(const QString &name){
    if(name == QStringLiteral("Recursive")) return Recursive;
    if(name == QStringLiteral("Foldable"))  return Foldable;
    return Flat;
}

bool GraphicsTableView::EnableCloseButton(){
    return m_EnableCloseButton;
}

bool GraphicsTableView::EnableCloneButton(){
    return m_EnableCloneButton;
}

bool GraphicsTableView::EnableAnimation(){
    return m_EnableAnimation;
}

bool GraphicsTableView::EnableFrameRate(){
    return m_EnableFrameRate;
}

void GraphicsTableView::dragEnterEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsObject::dragEnterEvent(ev);
}

void GraphicsTableView::dropEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsObject::dropEvent(ev);
}

void GraphicsTableView::dragMoveEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsObject::dragMoveEvent(ev);
}

void GraphicsTableView::dragLeaveEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsObject::dragLeaveEvent(ev);
}

void GraphicsTableView::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    ForgetSpentPress(ev->button());
    FinishFoldAnimation();
    switch(ev->button()){
    case Qt::LeftButton:
        if(m_SelectRect){
            GetStyle()->OnReshow(m_SelectRect);
            m_SelectRect->setRect(QRectF(ev->pos(), ev->pos()));
            m_SelectRect->show();
        } else {
            m_SelectRect = GetStyle()->CreateSelectRect(this, ev->pos());
        }
        m_SelectRect->setParentItem(this);
        m_SelectRect->setZValue(SELECT_RECT_LAYER);
        ev->setAccepted(true);
        return;
    case Qt::RightButton:
        ev->setAccepted(true);
        return;
    default:
        QGraphicsObject::mousePressEvent(ev);
        return;
    }
}

void GraphicsTableView::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    if(SettleSpentPress(ev->button())){
        if(m_SelectRect && m_SelectRect->isVisible()){
            update(m_SelectRect->rect().normalized());
            m_SelectRect->hide();
        }
        ev->setAccepted(true);
        return;
    }
    if(ev->button() == Qt::LeftButton){
        QRectF rect;
        QList<QGraphicsItem*> collidings;
        if(m_SelectRect){
            rect = m_SelectRect->rect().normalized();
            collidings = scene()->items(rect);
        }

        if(collidings.isEmpty() &&
           (Application::HasCtrlModifier(ev) ||
            Application::HasShiftModifier(ev))){

            ThumbList_UpDirectory();

        } else if(Application::HasCtrlModifier(ev)){
            foreach(QGraphicsItem *item, collidings){
                if(item->parentItem() != this) continue;
                if(Thumbnail *thumb = dynamic_cast<Thumbnail*>(item)){
                    thumb->setSelected(!thumb->isSelected());

                    if(thumb->isSelected()){
                        AppendToSelection(thumb->GetNode());
                    } else {
                        RemoveFromSelection(thumb->GetNode());
                    }
                } else if(NodeTitle *title = dynamic_cast<NodeTitle*>(item)){
                    title->setSelected(!title->isSelected());

                    if(title->isSelected()){
                        AppendToSelection(title->GetNode());
                    } else {
                        RemoveFromSelection(title->GetNode());
                    }
                }
            }
        } else {
            m_NodesRegister.clear();
            ClearThumbnailSelection();
            ClearNodeTitleSelection();
            ClearScrollIndicatorSelection();

            foreach(QGraphicsItem *item, collidings){
                if(item->parentItem() != this) continue;
                if(Thumbnail *thumb = dynamic_cast<Thumbnail*>(item)){
                    thumb->setSelected(true);
                    AppendToSelection(thumb->GetNode());
                } else if(NodeTitle *title = dynamic_cast<NodeTitle*>(item)){
                    title->setSelected(true);
                    AppendToSelection(title->GetNode());
                }
            }

            if(rect.isNull() && ScrollBarAreaRect().contains(ev->pos())){

                if(ev->pos().y() <
                   (m_ScrollIndicator->rect().center().y() +
                    m_ScrollIndicator->pos().y()))

                    ThumbList_ScrollUp();
                else
                    ThumbList_ScrollDown();
            }
        }
        if(m_SelectRect) m_SelectRect->hide();
        update(rect);
        ev->setAccepted(true);

    } else if(ev->button() == Qt::RightButton){
        QMenu *menu = nullptr;

        if(Application::HasCtrlModifier(ev))
            menu = CreateSortMenu();
        else
            menu = CreateNodeMenu();

        if(!menu)
            menu = m_TreeBank->GlobalContextMenu();

        if(menu){
            m_MenuPos = ev->pos();
            const QPointer<GraphicsTableView> self(this);
            const QPointer<QMenu> shown(menu);
            MenuLoop::Exec(menu, ev->screenPos());
            if(self) m_MenuPos.reset();
            delete shown;
            ev->setAccepted(true);
        }

    } else if(
              ev->button() == Qt::MiddleButton
              ){

        if(IsDisplayingViewNode()){
            SetHoveredItem(-1);
            ev->setAccepted(PasteNodeAt(ev->pos()));
        } else {
            ev->setAccepted(ThumbList_PasteNode());
        }
    }
}

void GraphicsTableView::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){
    if(m_SelectRect){
        QRectF rect1 = m_SelectRect->rect().normalized();

        m_SelectRect->setRect(QRectF(m_SelectRect->rect().topLeft(), ev->pos()));

        QRectF rect2 = m_SelectRect->rect().normalized();

        if(rect1.contains(rect2)){
            update(rect1);
        } else if(rect2.contains(rect1)){
            update(rect2);
        } else {
            update(rect1);
            update(rect2);
        }

        ev->setAccepted(true);
    }
}

void GraphicsTableView::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *ev){
    if(!ScrollBarAreaRect().contains(ev->pos())){

        if(!ThumbList_UpDirectory()){

            Deactivate();
        }
    }
    ev->setAccepted(true);
}

void GraphicsTableView::hoverEnterEvent(QGraphicsSceneHoverEvent *ev){
    SetHoveredItem(-1);
    SetInPlaceNotifierContent(nullptr);
    ev->setAccepted(true);
}

void GraphicsTableView::hoverLeaveEvent(QGraphicsSceneHoverEvent *ev){
    ev->setAccepted(true);
}

void GraphicsTableView::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    SetHoveredItem(-1);
    SetInPlaceNotifierContent(nullptr);
    ev->setAccepted(true);
}

void GraphicsTableView::contextMenuEvent(QGraphicsSceneContextMenuEvent *ev){
    ev->setAccepted(true);
}

void GraphicsTableView::wheelEvent(QGraphicsSceneWheelEvent *ev){
    if(!IsDisplayingNode()) return;

    Scroll(-ev->delta() * m_CurrentThumbnailColumnCount / 120.0);

    UpdateInPlaceNotifier(ev->pos(), ev->scenePos(), false);
    ev->setAccepted(true);
}

void GraphicsTableView::focusInEvent(QFocusEvent *ev){
    QGraphicsObject::focusInEvent(ev);
}

void GraphicsTableView::focusOutEvent(QFocusEvent *ev){
    QGraphicsObject::focusOutEvent(ev);
}

void GraphicsTableView::timerEvent(QTimerEvent *ev){
    QGraphicsObject::timerEvent(ev);
    if(!scene() || !isVisible()) return;
    if(m_FrameRateTimerId && ev->timerId() == m_FrameRateTimerId){
        m_CurrentFrameRate = m_Frame;
        m_Frame = 0;
        ScheduleRepaint();
    }
    if(m_TreeBank && m_TreeBank->parentWidget()->isActiveWindow() &&
       m_AutoUpdateTimerId && ev->timerId() == m_AutoUpdateTimerId){
        Update();
    }
}

bool GraphicsTableView::ThumbList_Refresh(){
    if(!IsDisplayingNode()) return false;

    qreal scroll = m_CurrentScroll;
    SetCurrent(m_CurrentNode);
    if(NearlyEqual(scroll, m_CurrentScroll)) Update();

    m_NodesRegister.clear();
    return true;
}

bool GraphicsTableView::ThumbList_RefreshNoScroll(){
    if(!IsDisplayingNode()) return false;

    qreal scroll = m_CurrentScroll;
    bool hovered = m_HoveredItemIndex != -1;

    if(!hovered) m_HoveredItemIndex = CardOfSlot(static_cast<int>(scroll));

    SetCurrent(m_CurrentNode);

    if(!hovered) SetHoveredItem(-1);
    if(NearlyEqual(scroll, m_CurrentScroll)) Update();

    m_NodesRegister.clear();
    return true;
}

void GraphicsTableView::FinishFoldAnimation(){
    m_FoldAnimation->stop();
    if(m_FoldTransitions.isEmpty()) return;
    const auto entries = std::exchange(m_FoldTransitions, {});
    for(const FoldTransition &entry : entries){
        if(entry.ghost){
            delete entry.item;
        } else {
            static_cast<AbstractNodeItem*>(entry.item)->SetTransitionRect(std::nullopt);
            entry.item->setOpacity(entry.opacity);
        }
    }
    Update();
}

void GraphicsTableView::OnFoldedChanged(const NodeList &nodes){
    FinishFoldAnimation();
    if(!isVisible() || !IsDisplayingViewNode() || GetNodeCollectionType() != Foldable ||
       !m_CurrentNode || nodes.isEmpty()){
        ThumbList_RefreshNoScroll();
        return;
    }
    m_ScrollAnimation->stop();
    ResetTargetScroll();

    struct Before {
        AbstractNodeItem *item;
        QRectF rect;
        QPixmap image;
        AbstractNodeItem *anchor;
        bool title;
    };
    QList<Before> before;
    QHash<QGraphicsItem*, QRectF> oldRects;
    const QRectF viewport(QPointF(), Size());
    qreal dpr = 1;
    if(scene() && !scene()->views().isEmpty())
        dpr = scene()->views().first()->devicePixelRatioF();
    QSet<Node*> folding;
    QSet<Node*> unfolding;
    for(Node *node : nodes){
        if(!node) continue;
        if(node->GetFolded()) folding.insert(node);
        else unfolding.insert(node);
    }

    auto capture = [&](const auto &items, bool title){
        QHash<Node*, AbstractNodeItem*> byNode;
        for(auto *item : items) byNode.insert(item->GetNode(), item);
        for(auto *item : items){
            const QRectF rect = item->boundingRect().translated(item->pos());
            oldRects.insert(item, rect);
            AbstractNodeItem *anchor = nullptr;
            for(Node *parent = item->GetNode()->GetParent(); parent; parent = parent->GetParent()){
                if(folding.contains(parent) && byNode.contains(parent))
                    anchor = byNode.value(parent);
            }
            QPixmap image;
            const QRectF clipped = rect.intersected(viewport);
            if(anchor && !clipped.isEmpty()){
                image = QPixmap((clipped.size() * dpr).toSize());
                image.setDevicePixelRatio(dpr);
                image.fill(Qt::transparent);
                QPainter painter(&image);
                painter.translate(-clipped.topLeft() + item->pos());
                item->paint(&painter, nullptr, nullptr);
            }
            before.append({item, rect, image, anchor, title});
        }
    };
    capture(m_DisplayThumbnails, false);
    capture(m_DisplayNodeTitles, true);

    ThumbList_RefreshNoScroll();

    QHash<QGraphicsItem*, QRectF> newRects;
    auto collect = [&](const auto &items){
        for(auto *item : items)
            newRects.insert(item, item->boundingRect());
    };
    collect(m_DisplayThumbnails);
    collect(m_DisplayNodeTitles);
    auto enter = [&](const auto &items, const auto &cache, bool title){
        for(auto *item : items){
            const QRectF to = newRects.value(item);
            const bool entering = !oldRects.contains(item);
            QRectF from = oldRects.value(item, to);
            if(entering){
                from = FoldOrigin(to, to, title);
                for(Node *parent = item->GetNode()->GetParent(); parent; parent = parent->GetParent()){
                    auto *anchor = cache.value(parent, nullptr);
                    if(unfolding.contains(parent) && anchor && oldRects.contains(anchor)){
                        from = FoldOrigin(oldRects.value(anchor), to, title);
                        break;
                    }
                }
            }
            const bool shown = entering ? to.intersects(viewport) :
                               from.intersects(viewport) || to.intersects(viewport);
            if(shown && (from != to || entering))
                m_FoldTransitions.append({item, from, to, item->opacity(), entering, false});
        }
    };
    enter(m_DisplayThumbnails, m_ThumbnailCache, false);
    enter(m_DisplayNodeTitles, m_NodeTitleCache, true);
    for(const Before &old : before){
        if(newRects.contains(old.item) || old.image.isNull()) continue;
        auto *ghost = new QGraphicsPixmapItem(old.image, this);
        ghost->setAcceptedMouseButtons(Qt::NoButton);
        ghost->setAcceptHoverEvents(false);
        ghost->setEnabled(false);
        ghost->setZValue(MAIN_CONTENTS_LAYER);
        const QRectF from = old.rect.intersected(viewport);
        ghost->setOffset(from.topLeft());
        const QRectF to = FoldOrigin(newRects.value(old.anchor, oldRects.value(old.anchor)),
                                     from, old.title);
        m_FoldTransitions.append({ghost, from, to, old.item->opacity(), false, true});
    }
    if(!m_FoldTransitions.isEmpty()){
        for(const FoldTransition &entry : m_FoldTransitions){
            if(!entry.ghost)
                static_cast<AbstractNodeItem*>(entry.item)->SetTransitionRect(entry.from);
            entry.item->setOpacity(entry.entering ? 0 : entry.opacity);
        }
        m_FoldAnimation->start();
        m_FoldAnimation->setCurrentTime(16);
    }
}

bool GraphicsTableView::ThumbList_OpenNode(){
    if(!IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        if(GetNodeCollectionType() == Foldable && nd->IsDirectory()){

            nd->SetFolded(!nd->GetFolded());
            TreeBank::EmitFoldedChanged(NodeList() << nd);
            if(!m_TreeBank) OnFoldedChanged(NodeList() << nd);
            return true;
        }

        if(!nd->IsDirectory() ||
           !ThumbList_DownDirectory()){

            if(TreeBank::IsTrash(nd))
                TreeBank::RestoreBeside(nd->ToViewNode(), m_TreeBank->GetCurrentViewNode());

            if(m_TreeBank->SetCurrent(nd)){
                Deactivate();
                return true;
            }
        }
    }
    return false;
}

bool GraphicsTableView::ThumbList_OpenNodeOnNewWindow(){
    if(!IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        if(!nd->IsDirectory() && !m_TreeBank->IsCurrent(nd)){
            if(TreeBank::IsTrash(nd))
                TreeBank::RestoreBeside(nd->ToViewNode(), m_TreeBank->GetCurrentViewNode());
            MainWindow *win = m_TreeBank->NewWindow();
            return win->GetTreeBank()->SetCurrent(nd);
        }
    }
    return false;
}

bool GraphicsTableView::ThumbList_DeleteNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    SetInPlaceNotifierContent(nullptr);

    if(!m_NodesRegister.isEmpty()){

        m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
        SortNodesByDisplayOrder(m_NodesRegister);
        return DeleteNodes(m_NodesRegister);

    } else if(Node *nd = GetHoveredNode()){

        return DeleteNodes(NodeList() << nd);
    }
    return false;
}

bool GraphicsTableView::ThumbList_DeleteRightNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(m_HoveredItemIndex != -1 &&
       m_HoveredItemIndex < m_DisplayThumbnails.length() - 1){

        NodeList list;
        for(int i = m_HoveredItemIndex + 1; i < m_DisplayThumbnails.length(); i++){
            list << m_DisplayThumbnails[i]->GetNode();
        }
        return DeleteNodesTogether(list);
    }
    return false;
}

bool GraphicsTableView::ThumbList_DeleteLeftNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(m_HoveredItemIndex > 0 &&
       m_HoveredItemIndex < m_DisplayThumbnails.length()){

        NodeList list;
        for(int i = 0; i < m_HoveredItemIndex; i++){
            list << m_DisplayThumbnails[i]->GetNode();
        }
        SetInPlaceNotifierContent(nullptr);
        return DeleteNodesTogether(list);
    }
    return false;
}

bool GraphicsTableView::ThumbList_DeleteOtherNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    SetInPlaceNotifierContent(nullptr);

    NodeList list;

    if(!m_NodesRegister.isEmpty()){
        m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
        SortNodesByDisplayOrder(m_NodesRegister);
        for(int i = 0; i < m_DisplayThumbnails.length(); i++){
            Node *nd = m_DisplayThumbnails[i]->GetNode();
            if(!m_NodesRegister.contains(nd)) list << nd;
        }
    } else if(Node *hovered = GetHoveredNode()){
        for(int i = 0; i < m_DisplayThumbnails.length(); i++){
            Node *nd = m_DisplayThumbnails[i]->GetNode();
            if(nd != hovered) list << nd;
        }
    }
    return DeleteNodesTogether(list);
}

bool GraphicsTableView::DeleteNodesTogether(NodeList list){
    if(m_DisplayType != TrashTree) list = Node::DropPinned(list);
    if(list.isEmpty()) return false;
    return DeleteNodes(list);
}

NodeList GraphicsTableView::NodesToPutAside(){
    NodeList list;
    if(!m_CurrentNode || !IsDisplayingViewNode() || m_DisplayType == TrashTree)
        return list;

    if(!m_NodesRegister.isEmpty()){
        list = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
        list.removeIf([](Node *nd){ return !nd->IsViewNode() || nd->IsDummy();});
        SortNodesByDisplayOrder(list);
    } else if(Node *nd = GetHoveredNode()){
        if(!nd->IsDummy()) list << nd;
    }
    return list;
}

bool GraphicsTableView::ThumbList_CutNode(){
    const NodeList list = NodesToPutAside();
    if(list.isEmpty()) return false;
    TreeBank::SetClipboardNodes(list, true);
    emit statusBarMessage(tr("Cut %1 nodes.").arg(list.length()));
    return true;
}

bool GraphicsTableView::ThumbList_CopyNode(){
    const NodeList list = NodesToPutAside();
    if(list.isEmpty()) return false;
    TreeBank::SetClipboardNodes(list, false);
    emit statusBarMessage(tr("Copied %1 nodes.").arg(list.length()));
    return true;
}

bool GraphicsTableView::PasteTakesSelection() const {
    return !m_NodesRegister.isEmpty() &&
        (m_SelectionOperation == QStringLiteral("Copy") ||
         m_SelectionOperation == QStringLiteral("Cut"));
}

void GraphicsTableView::TakeSelectionForPaste(){
    if(!PasteTakesSelection()) return;
    const NodeList selected = NodesToPutAside();
    if(!selected.isEmpty() && !TreeBank::ClipboardHolds(selected))
        TreeBank::SetClipboardNodes(selected, m_SelectionOperation == QStringLiteral("Cut"));
}

QPointF GraphicsTableView::PastePosition() const {
    if(m_MenuPos) return *m_MenuPos;
    if(scene() && !scene()->views().isEmpty()){
        QGraphicsView *view = scene()->views().first();
        return mapFromScene(view->mapToScene(view->mapFromGlobal(QCursor::pos())));
    }
    return QPointF(-1.0, -1.0);
}

bool GraphicsTableView::PasteNodeAt(const QPointF &pos){
    if(!m_CurrentNode || !IsDisplayingViewNode() || m_DisplayType == TrashTree)
        return false;

    FinishFoldAnimation();
    TakeSelectionForPaste();

    Node *anchor = GetHoveredNode();
    bool before = false;
    if(!anchor && ThumbnailAreaRect().contains(pos) && !m_DisplayThumbnails.isEmpty()){
        const qreal row = ceil((pos.y() - ContentsTop()) / m_CurrentThumbnailHeight);
        for(Thumbnail *thumb : std::as_const(m_DisplayThumbnails)){
            const QPointF center = thumb->boundingRect().center() + thumb->pos();
            const qreal itemRow = ceil((center.y() - ContentsTop()) / m_CurrentThumbnailHeight);
            if(row < itemRow || (row == itemRow && pos.x() < center.x())){
                anchor = thumb->GetNode();
                before = true;
                break;
            }
        }
        if(!anchor) anchor = m_DisplayThumbnails.last()->GetNode();
    } else if(!anchor && NodeTitleAreaRect().contains(pos) && !m_DisplayNodeTitles.isEmpty()){
        for(NodeTitle *title : std::as_const(m_DisplayNodeTitles)){
            if(pos.y() < title->boundingRect().center().y() + title->pos().y()){
                anchor = title->GetNode();
                before = true;
                break;
            }
        }
        if(!anchor) anchor = m_DisplayNodeTitles.last()->GetNode();
    }

    Node *parent = anchor ? anchor->GetParent() : m_CurrentNode->GetParent();
    if(!TreeBank::PasteClipboardNodes(parent, anchor, before))
        return false;

    ThumbList_RefreshNoScroll();
    return true;
}

bool GraphicsTableView::ThumbList_PasteNode(){
    return PasteNodeAt(PastePosition());
}

bool GraphicsTableView::ThumbList_RestoreNode(){
    if(!m_CurrentNode || !IsDisplayingViewNode()) return false;

    if(m_DisplayType == TrashTree){
        Node *shown = m_CurrentNode->GetParent();
        NodeList list = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
        m_NodesRegister.clear();
        if(list.isEmpty()){
            if(Node *nd = GetHoveredNode()) list << nd;
            else list << m_CurrentNode;
        }
        SortNodesByDisplayOrder(list);
        foreach(Node *nd, list){
            if(nd != m_DummyViewNode && TreeBank::IsTrash(nd) && nd->IsViewNode())
                m_TreeBank->Restore(nd->ToViewNode(), nullptr);
        }
        if(!TreeBank::IsTrash(m_CurrentNode)){
            m_HoveredItemIndex = -1;
            m_PrimaryItemIndex = -1;
            if(shown && TreeBank::IsTrash(shown) && !shown->HasNoChildren()){
                SetCurrent(shown->GetFirstChild());
            } else if(!TreeBank::GetTrashRoot()->HasNoChildren()){
                SetCurrent(TreeBank::GetTrashRoot()->GetFirstChild());
            } else {
                m_DummyViewNode->SetParent(TreeBank::GetTrashRoot());
                SetCurrent(m_DummyViewNode);
            }
        }
        ThumbList_RefreshNoScroll();
        return true;
    }

    ViewNode *vn = GetHoveredViewNode();
    if(!vn && m_CurrentNode)
        vn = m_CurrentNode->ToViewNode();

    m_TreeBank->Restore(vn, vn ? vn->GetParent()->ToViewNode() : nullptr);

    ThumbList_RefreshNoScroll();

    if(m_HoveredItemIndex == -1){
        ThumbList_MoveToLastItem();
    }
    return true;
}

bool GraphicsTableView::ThumbList_NewNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(IsDisplayingViewNode()){
        ViewNode *vn = GetHoveredViewNode();
        if(!vn && m_CurrentNode)
            vn = m_CurrentNode->ToViewNode();
        m_TreeBank->NewViewNode(vn);
    }
    ThumbList_RefreshNoScroll();
    return true;
}

bool GraphicsTableView::ThumbList_CloneNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(IsDisplayingViewNode()){
        if(!m_NodesRegister.isEmpty()){
            m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
            SortNodesByDisplayOrder(m_NodesRegister);
            foreach(Node *nd, m_NodesRegister){
                ViewNode *vn = nd->ToViewNode();
                if(vn) m_TreeBank->CloneViewNode(vn);
            }
        } else if(ViewNode *vn = GetHoveredViewNode()){
            if(!vn && m_CurrentNode)
                vn = m_CurrentNode->ToViewNode();
            m_TreeBank->CloneViewNode(vn);
        }
    }
    ThumbList_RefreshNoScroll();
    return true;
}

bool GraphicsTableView::ThumbList_UpDirectory(){
    if(!IsDisplayingNode() ||
       !m_CurrentNode ||
       !m_CurrentNode->GetParent() ||
       !m_CurrentNode->GetParent()->GetParent())
        return false;

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    qreal scroll = m_CurrentScroll;
    SetCurrent(m_CurrentNode->GetParent());
    if(NearlyEqual(scroll, m_CurrentScroll)) Update();
    return true;
}

bool GraphicsTableView::ThumbList_DownDirectory(){
    if(!IsDisplayingNode() ||
       !m_CurrentNode ||
       m_HoveredItemIndex == -1 ||
       m_HoveredItemIndex >= m_DisplayThumbnails.length())
        return false;

    Node *nd = GetHoveredNode();
    if(!nd) return false;
    if(nd->IsViewNode() && !nd->IsDirectory()) return false;

    Node *target = nullptr;

    if(nd->HasNoChildren()){
        if(IsDisplayingViewNode()){
            m_DummyViewNode->SetParent(nd);
            target = m_DummyViewNode;
        }
    } else if(nd->GetPrimary()){
        target = nd->GetPrimary();
    } else {
        target = nd->GetFirstChild();
    }

    m_HoveredItemIndex = -1;
    m_PrimaryItemIndex = -1;

    qreal scroll = m_CurrentScroll;
    SetCurrent(target);
    if(NearlyEqual(scroll, m_CurrentScroll)) Update();
    return true;
}

bool GraphicsTableView::ThumbList_MakeLocalNode(){
    if(!m_CurrentNode || !IsDisplayingViewNode()) return false;

    Deactivate();
    ViewNode *vn = GetHoveredViewNode();
    if(!vn && m_CurrentNode)
        vn = m_CurrentNode->ToViewNode();

    m_TreeBank->MakeLocalNode(vn);

    return true;
}

bool GraphicsTableView::ThumbList_MakeDirectory(){
    if(!m_CurrentNode || !IsDisplayingViewNode()) return false;

    if(ViewNode *vn = GetHoveredViewNode()){
        m_TreeBank->MakeSiblingDirectory(vn);
    } else {
        m_TreeBank->MakeChildDirectory(m_CurrentNode->GetParent()->ToViewNode());
    }

    ThumbList_RefreshNoScroll();

    if(m_HoveredItemIndex == -1){
        ThumbList_MoveToLastItem();
    }
    return true;
}

bool GraphicsTableView::ThumbList_MakeDirectoryWithSelectedNode(){
    if(!m_CurrentNode || !IsDisplayingViewNode()) return false;

    Node *nd = GetHoveredNode() ? GetHoveredNode() : m_CurrentNode;
    Node *parent = nullptr;

    m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();

    if(m_NodesRegister.isEmpty())
        return false;

    foreach(Node *nd, nd->GetAncestors()){
        if(m_NodesRegister.contains(nd)){
            m_NodesRegister.removeOne(nd);
        }
    }

    SortNodesByDisplayOrder(m_NodesRegister);

    if(ViewNode *vn = GetHoveredViewNode()){
        parent = m_TreeBank->MakeSiblingDirectory(vn);
    } else {
        parent = m_TreeBank->MakeChildDirectory(m_CurrentNode->GetParent()->ToViewNode());
    }

    m_TreeBank->SetChildrenOrder(parent, m_NodesRegister);

    ThumbList_RefreshNoScroll();

    if(m_HoveredItemIndex == -1){
        ThumbList_MoveToLastItem();
    }
    return true;
}

bool GraphicsTableView::ThumbList_MakeDirectoryWithSameDomainNode(){
    if(!m_CurrentNode || !IsDisplayingViewNode()) return false;

    ViewNode *parent = m_CurrentNode->GetParent()->ToViewNode();
    QMap<QString, NodeList> groups;

    foreach(Node *nd, m_CurrentNode->GetSiblings()){
        if(!nd->IsDirectory()) groups[nd->GetUrl().host()] << nd;
    }

    if(groups.count() <= 1){
        ModelessDialog::Information
            (tr("Invalid directory contents."),
             tr("This directory has no contents or all nodes have same domain."));
        return false;
    }

    for(QString domain : groups.keys()){
        Node *directory = parent->MakeChild();
        directory->SetTitle(domain);
        m_TreeBank->SetChildrenOrder(directory, groups[domain]);
    }

    m_CurrentNode = parent->GetFirstChild();

    ThumbList_RefreshNoScroll();

    if(m_HoveredItemIndex == -1){
        ThumbList_MoveToLastItem();
    }
    return true;
}

bool GraphicsTableView::ThumbList_RenameNode(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        if(nd->TitleEditable()){
            int hovered = m_HoveredItemIndex;

            if(m_TreeBank->RenameNode(nd)){

            }
            SetHoveredItem(hovered);
            return true;
        }
    }
    m_NodesRegister.clear();
    return false;
}

bool GraphicsTableView::ThumbList_CopyNodeUrl(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        Application::clipboard()->setText(QString::fromUtf8(nd->GetUrl().toEncoded()));
        return true;
    }
    return false;
}

bool GraphicsTableView::ThumbList_CopyNodeTitle(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        Application::clipboard()->setText(nd->GetTitle());
        return true;
    }
    return false;
}

NodeList GraphicsTableView::PinTargets(){
    NodeList list;
    if(!m_CurrentNode || !IsDisplayingViewNode() || m_DisplayType == TrashTree) return list;
    if(!m_NodesRegister.isEmpty()){
        list = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();
        SortNodesByDisplayOrder(list);
    } else if(Node *nd = GetHoveredNode()){
        list << nd;
    }
    list.removeIf([](Node *nd){ return !nd->HoldsView();});
    return list;
}

QHash<QGraphicsItem*, QRectF> GraphicsTableView::ShownRects() const {
    QHash<QGraphicsItem*, QRectF> rects;
    auto capture = [&](const auto &items){
        for(auto *item : items)
            rects.insert(item, item->boundingRect().translated(item->pos()));
    };
    capture(m_DisplayThumbnails);
    capture(m_DisplayNodeTitles);
    return rects;
}

void GraphicsTableView::SlideFrom(const QHash<QGraphicsItem*, QRectF> &oldRects, int mostCards){
    if(!isVisible()) return;

    const QRectF viewport(QPointF(), Size());
    auto slide = [&](const auto &items){
        for(auto *item : items){
            const auto it = oldRects.constFind(item);
            if(it == oldRects.constEnd()) continue;
            const QRectF from = it.value().translated(-item->pos());
            const QRectF to = item->boundingRect();
            if(from != to && (from.intersects(viewport) || to.intersects(viewport)))
                m_FoldTransitions.append({item, from, to, item->opacity(), false, false});
        }
    };
    slide(m_DisplayThumbnails);
    if(mostCards >= 0 && m_FoldTransitions.length() > mostCards){
        m_FoldTransitions.clear();
        return;
    }
    slide(m_DisplayNodeTitles);
    if(m_FoldTransitions.isEmpty()) return;
    for(const FoldTransition &entry : m_FoldTransitions)
        static_cast<AbstractNodeItem*>(entry.item)->SetTransitionRect(entry.from);
    m_FoldAnimation->start();
    m_FoldAnimation->setCurrentTime(16);
}

void GraphicsTableView::RefreshSliding(const std::function<void()> &change){
    FinishFoldAnimation();
    const auto oldRects = ShownRects();
    change();
    ThumbList_RefreshNoScroll();
    SlideFrom(oldRects);
}

bool GraphicsTableView::ThumbList_TogglePinNode(){
    const NodeList list = PinTargets();
    if(list.isEmpty()) return false;
    const bool chosen = !m_NodesRegister.isEmpty();
    Node *hovered = GetHoveredNode();
    RefreshSliding([&list](){ TreeBank::TogglePinned(list);});
    const QSet<Node*> chosenSet = chosen ? QSet<Node*>(list.begin(), list.end()) : QSet<Node*>();
    for(int i = 0; i < m_DisplayThumbnails.length(); i++){
        Node *nd = m_DisplayThumbnails[i]->GetNode();
        if(nd == hovered) SetHoveredItem(i);
        if(chosenSet.contains(nd)) SetSelectedByIndex(i);
    }
    return true;
}

bool GraphicsTableView::ThumbList_CopyNodeAsLink(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(!m_NodesRegister.isEmpty()){

        m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();

        SortNodesByDisplayOrder(m_NodesRegister);

        QString html;
        foreach(Node *nd, m_NodesRegister){
            QString title = nd->GetTitle();
            QString url = QString::fromUtf8(nd->GetUrl().toEncoded());
            html += QStringLiteral("<a href=\"%1\">%2</a>\n").arg(url, title);
        }
        Application::clipboard()->setText(html);
        return true;

    } else if(Node *nd = GetHoveredNode()){

        QString title = nd->GetTitle();
        QString url = QString::fromUtf8(nd->GetUrl().toEncoded());
        Application::clipboard()->setText(QStringLiteral("<a href=\"%1\">%2</a>").arg(url, title));
        return true;
    }
    return false;
}

bool GraphicsTableView::ThumbList_OpenNodeWithDefault(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(Node *nd = GetHoveredNode()){
        return Application::OpenUrlWithDefaultBrowser(nd->GetUrl());
    }
    return false;
}

bool GraphicsTableView::ThumbList_OpenNodeWithCommand(QString name){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(name.isEmpty()){
        if(QAction *action = qobject_cast<QAction*>(sender()))
            name = action->property(EXTERNAL_COMMAND_PROPERTY).toString();
    }
    if(name.isEmpty()) return false;

    if(Node *nd = GetHoveredNode()){
        return Application::RunExternalCommand(name, nd->GetUrl());
    }
    return false;
}

bool GraphicsTableView::ThumbList_ToggleTrash(){
    m_NodesRegister.clear();
    switch (m_DisplayType){
    case TrashTree:{
        m_HoveredItemIndex = -1;
        m_PrimaryItemIndex = -1;

        m_DisplayType = ViewTree;

        if(TreeBank::GetViewRoot()->GetPrimary()){
            SetCurrent(TreeBank::GetViewRoot()->GetPrimary());
        } else if(!TreeBank::GetViewRoot()->HasNoChildren()){
            SetCurrent(TreeBank::GetViewRoot()->GetFirstChild());
        } else {
            m_DummyViewNode->SetParent(TreeBank::GetViewRoot());
            SetCurrent(m_DummyViewNode);
        }
        return true;
    }
    case ViewTree:{
        m_HoveredItemIndex = -1;
        m_PrimaryItemIndex = -1;

        m_DisplayType = TrashTree;

        if(TreeBank::GetTrashRoot()->GetPrimary()){
            SetCurrent(TreeBank::GetTrashRoot()->GetPrimary());
        } else if(!TreeBank::GetTrashRoot()->HasNoChildren()){
            SetCurrent(TreeBank::GetTrashRoot()->GetFirstChild());
        } else {
            m_DummyViewNode->SetParent(TreeBank::GetTrashRoot());
            SetCurrent(m_DummyViewNode);
        }
        return true;
    }
    case AccessKey: break;
    default: break;
    }
    return false;
}

bool GraphicsTableView::ThumbList_ApplyChildrenOrder(DisplayArea area, QPointF basepos){
    if(!m_CurrentNode ||
       !IsDisplayingViewNode()){
        ThumbList_RefreshNoScroll();
        return false;
    }

    FinishFoldAnimation();

    m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();

    bool success = false;
    bool notOnlyOneNode = m_NodesRegister.length() > 1;
    m_NodesRegister.clear();

    NodeList list;
    switch (area){
    case ThumbnailArea:{
        const QPointF origin = CellRect(0).topLeft();
        const auto cellKey = [this, origin](QPointF p){
            const qreal w = m_CurrentThumbnailWidth, h = m_CurrentThumbnailHeight;
            const int row = static_cast<int>(floor((p.y() - origin.y()) / h));
            const int column = static_cast<int>(floor((p.x() - origin.x()) / w));
            const qreal inX = p.x() - origin.x() - column * w;
            const qreal inY = p.y() - origin.y() - row * h;
            const int tileColumn = qBound(0, static_cast<int>(inX / (w / m_TileColumns)), m_TileColumns - 1);
            const int tileLine = qBound(0, static_cast<int>(inY / (h / m_TileLines)), m_TileLines - 1);
            return std::make_tuple(row, column, tileLine, tileColumn);
        };
        std::function<bool(Thumbnail*, Thumbnail*)> lessThan =
            [this, basepos, notOnlyOneNode, cellKey]
            (Thumbnail *t1, Thumbnail *t2) -> bool {
            QPointF p1 = t1->boundingRect().center() + t1->pos();
            QPointF p2 = t2->boundingRect().center() + t2->pos();

            if((t1->isSelected() != t2->isSelected()) && notOnlyOneNode){
                if(t1->isSelected()) p1 = basepos;
                if(t2->isSelected()) p2 = basepos;
            }

            if(!m_CardSlot.isEmpty()){
                const auto k1 = cellKey(p1), k2 = cellKey(p2);
                if(k1 != k2) return k1 < k2;
                return p1.x() < p2.x();
            }

            if(ceil((p1.y() - ContentsTop()) / m_CurrentThumbnailHeight) ==
               ceil((p2.y() - ContentsTop()) / m_CurrentThumbnailHeight)){
                return p1.x() < p2.x();
            } else {
                return p1.y() < p2.y();
            }
        };

        std::sort(m_DisplayThumbnails.begin(),
                  m_DisplayThumbnails.end(), lessThan);

        if(GetNodeCollectionType() == Flat){

            foreach(Thumbnail *thumb, m_DisplayThumbnails){
                list << thumb->GetNode();
            }
            success = m_TreeBank->SetChildrenOrder(m_CurrentNode->GetParent(), list);

            m_SortFlags = NoSort;
            SetSortPredicate();

        } else if(m_SortFlags == NoSort){

            Thumbnail *thumb = nullptr;
            foreach(QGraphicsItem *item, scene()->selectedItems()){
                thumb = dynamic_cast<Thumbnail*>(item);
                if(thumb) break;
            }
            if(!thumb) break;

            int index = m_DisplayThumbnails.indexOf(thumb);
            while(index != m_DisplayThumbnails.length() &&
                  m_DisplayThumbnails[index]->isSelected()){
                index++;
            }
            if(index == m_DisplayThumbnails.length()){
                index = m_DisplayThumbnails.indexOf(thumb);
                while(index != -1 &&
                      m_DisplayThumbnails[index]->isSelected()){
                    index--;
                }
            }
            if(index == -1) break;

            Node *parent = m_DisplayThumbnails[index]->GetNode()->GetParent();

            foreach(Thumbnail *thumb, m_DisplayThumbnails){
                if(thumb->GetNode()->GetParent() == parent || thumb->isSelected())
                    list << thumb->GetNode();
            }
            success = m_TreeBank->SetChildrenOrder(parent, list);
        }
        break;
    }
    case NodeTitleArea:{
        std::function<bool(NodeTitle*, NodeTitle*)> lessThan =
            [basepos, notOnlyOneNode]
            (NodeTitle *n1, NodeTitle *n2) -> bool {
            QPointF p1 = n1->boundingRect().center() + n1->pos();
            QPointF p2 = n2->boundingRect().center() + n2->pos();

            if((n1->isSelected() != n2->isSelected()) && notOnlyOneNode){
                if(n1->isSelected()) p1 = basepos;
                if(n2->isSelected()) p2 = basepos;
            }
            return p1.y() < p2.y();
        };

        std::sort(m_DisplayNodeTitles.begin(),
                  m_DisplayNodeTitles.end(), lessThan);

        if(GetNodeCollectionType() == Flat){

            foreach(NodeTitle *title, m_DisplayNodeTitles){
                list << title->GetNode();
            }
            success = m_TreeBank->SetChildrenOrder(m_CurrentNode->GetParent(), list);

            m_SortFlags = NoSort;
            SetSortPredicate();

        } else if(m_SortFlags == NoSort){

            NodeTitle *title = nullptr;
            foreach(QGraphicsItem *item, scene()->selectedItems()){
                title = dynamic_cast<NodeTitle*>(item);
                if(title) break;
            }
            if(!title) break;

            int index = m_DisplayNodeTitles.indexOf(title);
            while(index != m_DisplayNodeTitles.length() &&
                  m_DisplayNodeTitles[index]->isSelected()){
                index++;
            }
            if(index == m_DisplayNodeTitles.length()){
                index = m_DisplayNodeTitles.indexOf(title);
                while(index != -1 &&
                      m_DisplayNodeTitles[index]->isSelected()){
                    index--;
                }
            }
            if(index == -1) break;

            Node *parent = m_DisplayNodeTitles[index]->GetNode()->GetParent();

            foreach(NodeTitle *title, m_DisplayNodeTitles){
                if(title->GetNode()->GetParent() == parent || title->isSelected())
                    list << title->GetNode();
            }
            success = m_TreeBank->SetChildrenOrder(parent, list);
        }
        break;
    }
    default: break;
    }

    ThumbList_RefreshNoScroll();
    return success;
}

qreal GraphicsTableView::ScrollIndicatorY(qreal maxY, qreal scroll, qreal maxScroll){
    if(!(maxScroll > 0.0) || !(maxY > 0.0)) return 0.0;
    if(!qIsFinite(scroll)) return 0.0;
    return qBound(0.0, maxY * scroll / maxScroll, maxY);
}

qreal GraphicsTableView::ScrollFromIndicatorY(qreal y, qreal maxY, qreal maxScroll){
    if(!(maxY > 0.0) || !qIsFinite(y)) return 0.0;
    return qBound(0.0, maxScroll * y / maxY, maxScroll < 0.0 ? 0.0 : maxScroll);
}

QRectF GraphicsTableView::ScrollIndicatorRect(const QRectF &bar, qreal inset, qreal height){
    return QRectF(bar.topLeft() + QPointF(inset, inset),
                  QSizeF(bar.width() - inset * 2.0, height));
}

qreal GraphicsTableView::ScrollIndicatorTravel(qreal barHeight,
                                                qreal indicatorHeight,
                                                qreal inset){
    return qMax(0.0, barHeight - indicatorHeight - inset * 2.0);
}

qreal GraphicsTableView::MaxScrollOf(int count, int columns, int lines, int titles){
    if(count <= 0 || columns <= 0) return 0.0;

    const int last = (count - 1) / columns * columns;

    const int cards = last - columns * (qMax(1, lines) - 1);

    const int names = titles > 0 ? count - titles : 0;

    return qMax(0, qMax(cards, names));
}

int GraphicsTableView::NodeTitleCountInScreen() const {
    const int height = GetStyle()->NodeTitleHeight(const_cast<GraphicsTableView* const>(this));
    if(height <= 0) return 0;
    return (static_cast<int>(m_Size.height()) - ContentsTop()) / height;
}

qreal GraphicsTableView::MaxScroll() const {
    if(m_CardSlot.isEmpty())
        return MaxScrollOf(m_DisplayThumbnails.length(),
                           m_CurrentThumbnailColumnCount,
                           m_CurrentThumbnailLineCount,
                           NodeTitleCountInScreen());
    const int count = m_DisplayThumbnails.length();
    const int titles = NodeTitleCountInScreen();
    const qreal cards = MaxScrollOf(CardSlotCount(),
                                    m_CurrentThumbnailColumnCount,
                                    m_CurrentThumbnailLineCount, 0);
    const qreal names = titles > 0 && count > titles ? ScrollOfTitle(count - titles) : 0.0;
    return qMax(cards, names);
}

qreal GraphicsTableView::MinScroll() const {
    return 0.0;
}

qreal GraphicsTableView::GetScroll() const {
    return m_CurrentScroll;
}

void GraphicsTableView::Scroll(qreal delta){

    if(!m_CurrentNode || !IsDisplayingNode()) return;

    const qreal min = MinScroll();
    const qreal max = MaxScroll();
    if(max < min) return;

    ClearScrollIndicatorSelection();

    if(m_EnableAnimation && m_TreeBank
       && m_TreeBank->GetView()->MouseEventSource() != Qt::MouseEventSynthesizedBySystem){

        qreal orig = m_TargetScroll;
        m_TargetScroll += delta;
        if(m_TargetScroll > max) m_TargetScroll = max;
        if(m_TargetScroll < min) m_TargetScroll = min;

        if(m_TargetScroll == m_CurrentScroll)
            return;

        if(m_ScrollAnimation->state() != QAbstractAnimation::Stopped &&
           m_ScrollAnimation->easingCurve() == QEasingCurve::OutCubic){

            if(m_TargetScroll == orig) return;

        } else {
            m_ScrollAnimation->setEasingCurve(QEasingCurve::OutCubic);
            m_ScrollAnimation->setDuration(400);
        }
        m_ScrollAnimation->setStartValue(m_CurrentScroll);
        m_ScrollAnimation->setEndValue(m_TargetScroll);
        m_ScrollAnimation->start();
        m_ScrollAnimation->setCurrentTime(16);
        PumpScrollAnimation();
    } else {
        m_ScrollAnimation->stop();
        SetScroll(m_CurrentScroll + delta);
        ResetTargetScroll();
    }
}

void GraphicsTableView::PumpScrollAnimation(){
    if(m_ScrollAnimation->state() != QAbstractAnimation::Running){
        m_ScrollPump.stop();
        return;
    }
    m_ScrollAnimation->pause();
    m_ScrollClock.start();
    m_ScrollPump.start(ScrollPumpInterval());
}

void GraphicsTableView::StepScrollAnimation(){
    if(m_ScrollAnimation->state() != QAbstractAnimation::Paused){
        m_ScrollPump.stop();
        return;
    }
    m_ScrollAnimation->setCurrentTime
        (16 + static_cast<int>(qMin<qint64>(m_ScrollClock.elapsed(),
                                            m_ScrollAnimation->duration())));
    if(m_ScrollAnimation->state() != QAbstractAnimation::Paused)
        m_ScrollPump.stop();
}

int GraphicsTableView::ScrollPumpInterval() const {
    QScreen *screen = nullptr;
    if(scene() && !scene()->views().isEmpty())
        screen = scene()->views().first()->screen();
    if(!screen) screen = QGuiApplication::primaryScreen();
    const qreal rate = screen ? screen->refreshRate() : 60.0;
    return qBound(1, qFloor(1000.0 / qMax<qreal>(rate, 1.0)), 16);
}

qreal GraphicsTableView::ScrollForItem(qreal target) const {

    target = static_cast<int>(target)
        / m_CurrentThumbnailColumnCount
        * m_CurrentThumbnailColumnCount;

    if(target > m_CurrentScroll){

        int nodetitlecount = NodeTitleCountInScreen();

        int thumbnailscroll = target -
            m_CurrentThumbnailColumnCount *
            (m_CurrentThumbnailLineCount - 1);
        if(thumbnailscroll < 0) thumbnailscroll = 0;

        int nodetitlescroll = target + m_CurrentThumbnailColumnCount -
            nodetitlecount;
        if(nodetitlescroll < 0) nodetitlescroll = 0;

        int thumbnailcount =
            m_CurrentThumbnailColumnCount *
            m_CurrentThumbnailLineCount;

        return qMax(static_cast<int>(m_CurrentScroll),
                    thumbnailcount  < nodetitlecount ?
                    thumbnailscroll : nodetitlescroll);
    }
    return target;
}

qreal GraphicsTableView::ScrollForCard(int index) const {
    if(m_CardSlot.isEmpty() || index < 0) return ScrollForItem(index);
    const int columns = m_CurrentThumbnailColumnCount;
    const qreal line = SlotOfCard(index) / columns * columns;
    if(line <= m_CurrentScroll) return line;
    const qreal cards = qMax(0.0, line - columns * (m_CurrentThumbnailLineCount - 1));
    const int titles = NodeTitleCountInScreen();
    const qreal names = titles > 0 ? qMax(0.0, ScrollOfTitle(index + 1 - titles)) : 0.0;
    return qMax(m_CurrentScroll, qMin(line, qMax(cards, names)));
}

void GraphicsTableView::ResetTargetScroll(){
    m_TargetScroll = m_CurrentScroll;
}

void GraphicsTableView::SetScroll(QPointF pos){
    ClearScrollIndicatorSelection();
    SetScroll(MaxScroll() * pos.y());
    ResetTargetScroll();
}

void GraphicsTableView::SetScroll(qreal target){
    FinishFoldAnimation();
    if(!isVisible()) return;

    const qreal min = MinScroll();
    const qreal max = MaxScroll();
    if(max < min) return;

    if(target > max) target = max;
    if(target < min) target = min;

    if(target != m_CurrentScroll){
        if(m_SelectRect && !m_SelectRect->rect().isNull()){
            qreal delta = m_CurrentScroll - target;
            qreal unit = 0;
            QRectF rect = m_SelectRect->rect();

            if(rect.left() <= GetStyle()->ThumbnailAreaRect(this).right())
                unit = static_cast<qreal>(m_CurrentThumbnailHeight)
                    / static_cast<qreal>(m_CurrentThumbnailColumnCount);

            if(rect.left() >= GetStyle()->NodeTitleAreaRect(this).left()){
                unit = GetStyle()->NodeTitleHeight(this);
                delta = TitleScroll(m_CurrentScroll) - TitleScroll(target);
            }

            rect.setTop(rect.top() + delta * unit);
            m_SelectRect->setRect(rect);
        }
        m_CurrentScroll = target;
        RelocateContents();
        RelocateScrollBar();
        Update();
        emit ScrollChanged(QPointF(0.5, target / max));
    }
}

void GraphicsTableView::SetScrollToItem(QPointF pos){
    ClearScrollIndicatorSelection();
    SetScrollToItem(MaxScroll() * pos.y());
}

void GraphicsTableView::SetScrollToItem(qreal target){
    SetScroll(ScrollForItem(target));
}

bool GraphicsTableView::ThumbList_ScrollUp(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;
    ClearScrollIndicatorSelection();
    Scroll(-m_CurrentThumbnailColumnCount);
    return true;
}

bool GraphicsTableView::ThumbList_ScrollDown(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;
    ClearScrollIndicatorSelection();
    Scroll(m_CurrentThumbnailColumnCount);
    return true;
}

bool GraphicsTableView::ThumbList_NextPage(){
    return ThumbList_MoveToNextPage();
}

bool GraphicsTableView::ThumbList_PrevPage(){
    return ThumbList_MoveToPrevPage();
}

static const int ZOOM_ANIMATION_MOST_CARDS = 300;

void GraphicsTableView::ZoomTo(float zoom){
    m_CurrentThumbnailZoomFactor = zoom;
    int columns = 0, lines = 0, width = 0, height = 0;
    GetStyle()->ComputeContentsLayout(this, columns, lines, width, height);
    if(columns != m_CurrentThumbnailColumnCount || lines != m_CurrentThumbnailLineCount ||
       width != m_CurrentThumbnailWidth || height != m_CurrentThumbnailHeight){
        const auto oldRects = ShownRects();
        RelocateContents();
        RelocateScrollBar();
        SlideFrom(oldRects, ZOOM_ANIMATION_MOST_CARDS);
        Update();
    }
    if(!StatusBarMessageIsSuspended())
        emit statusBarMessage(tr("Zoom factor changed to %1 percent").arg(zoom*100.0));
}

bool GraphicsTableView::ThumbList_ZoomIn(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;
    static const float eps = 0.01f;
    int len   = View::GetZoomFactorLevels().length();
    int level = View::GetZoomFactorLevels().indexOf(m_CurrentThumbnailZoomFactor);
    float zoom = 0;
    if(level == -1){
        for(int i = 0; i < len; i++){
            zoom = View::GetZoomFactorLevels()[i];
            if(fabs(zoom - m_CurrentThumbnailZoomFactor) > eps) break;
        }
    } else if(level < len - 1){
        zoom = View::GetZoomFactorLevels()[level + 1];
    } else {
        zoom = View::GetZoomFactorLevels()[level];
    }
    ZoomTo(zoom);
    return true;
}

bool GraphicsTableView::ThumbList_ZoomOut(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;
    static const float eps = 0.01f;
    int len   = View::GetZoomFactorLevels().length();
    int level = View::GetZoomFactorLevels().indexOf(m_CurrentThumbnailZoomFactor);
    float zoom = 0;
    if(level == -1){
        for(int i = len - 1; i >= 0; i--){
            zoom = View::GetZoomFactorLevels()[i];
            if((m_CurrentThumbnailZoomFactor - zoom) > eps) break;
        }
    } else if(level > 0){
        zoom = View::GetZoomFactorLevels()[level - 1];
    } else {
        zoom = View::GetZoomFactorLevels()[level];
    }
    ZoomTo(zoom);
    return true;
}

bool GraphicsTableView::ThumbList_MoveToUpperItem(){
    return MoveTo(false, [this](int item, int){

        int cur = SlotOfCard(item);
        int len = CardSlotCount();
        int col = m_CurrentThumbnailColumnCount;
        int index = cur - col;
        int base = (len / col * col) + cur;

        if     (cur == -1)  return CardOfSlot(len - 1);
        else if(index >= 0) return CardOfSlot(index);
        else if((len % col) <= cur) return CardOfSlot(base - col);
        else                return CardOfSlot(base);
    });
}

bool GraphicsTableView::ThumbList_MoveToLowerItem(){
    return MoveTo(false, [this](int item, int){

        int cur = SlotOfCard(item);
        int len = CardSlotCount();
        int col = m_CurrentThumbnailColumnCount;
        int index = cur + col;

        if     (cur == -1)    return 0;
        else if(index >= len) return CardOfSlot(cur % col);
        else                  return CardOfSlot(index);
    });
}

bool GraphicsTableView::ThumbList_MoveToRightItem(){
    return MoveTo(false, [](int cur, int len){

        int index = cur + 1;

        if(index >= len) return 0;
        else             return index;
    });
}

bool GraphicsTableView::ThumbList_MoveToLeftItem(){
    return MoveTo(false, [](int cur, int len){

        int index = cur - 1;

        if(index < 0) return len - 1;
        else          return index;
    });
}

bool GraphicsTableView::ThumbList_MoveToPrevPage(){
    return MoveTo(true, [this](int cur, int len){
        Q_UNUSED(len)

        int col = m_CurrentThumbnailColumnCount;
        int line = m_CurrentThumbnailLineCount;
        int index = cur - col * line;

        if(index < 0) return 0;
        else          return CardOfSlot(index);
    });
}

bool GraphicsTableView::ThumbList_MoveToNextPage(){
    return MoveTo(true, [this](int cur, int len){

        int col = m_CurrentThumbnailColumnCount;
        int line = m_CurrentThumbnailLineCount;
        int index = cur + col * line;

        if(index >= CardSlotCount()) return len - 1;
        else                         return CardOfSlot(index);
    });
}

bool GraphicsTableView::ThumbList_MoveToFirstItem(){
    return MoveTo(false, [](int cur, int len){
        Q_UNUSED(cur) Q_UNUSED(len)
        return 0;
    });
}

bool GraphicsTableView::ThumbList_MoveToLastItem(){
    return MoveTo(false, [](int cur, int len){
        Q_UNUSED(cur)
        return len - 1;
    });
}

bool GraphicsTableView::ThumbList_SelectToUpperItem(){
    return SelectTo([this](){ ThumbList_MoveToUpperItem();});
}

bool GraphicsTableView::ThumbList_SelectToLowerItem(){
    return SelectTo([this](){ ThumbList_MoveToLowerItem();});
}

bool GraphicsTableView::ThumbList_SelectToRightItem(){
    return SelectTo([this](){ ThumbList_MoveToRightItem();});
}

bool GraphicsTableView::ThumbList_SelectToLeftItem(){
    return SelectTo([this](){ ThumbList_MoveToLeftItem();});
}

bool GraphicsTableView::ThumbList_SelectToPrevPage(){
    return SelectTo([this](){ ThumbList_MoveToPrevPage();});
}

bool GraphicsTableView::ThumbList_SelectToNextPage(){
    return SelectTo([this](){ ThumbList_MoveToNextPage();});
}

bool GraphicsTableView::ThumbList_SelectToFirstItem(){
    return SelectTo([this](){ ThumbList_MoveToFirstItem();});
}

bool GraphicsTableView::ThumbList_SelectToLastItem(){
    return SelectTo([this](){ ThumbList_MoveToLastItem();});
}

bool GraphicsTableView::ThumbList_SelectItem(){
    if(!m_CurrentNode || !IsDisplayingNode() || !GetHoveredNode()) return false;

    if(GetHoveredThumbnail()->isSelected())
        RemoveFromSelection(GetHoveredNode());
    if(GetHoveredNodeTitle()->isSelected())
        RemoveFromSelection(GetHoveredNode());

    if(GetHoveredThumbnail()->isSelected() ||
       GetHoveredNodeTitle()->isSelected()){

        GetHoveredThumbnail()->setSelected(false);
        GetHoveredNodeTitle()->setSelected(false);

    } else {

        GetHoveredThumbnail()->setSelected(true);
        AppendToSelection(GetHoveredNode());

        GetHoveredNodeTitle()->setSelected(true);
        AppendToSelection(GetHoveredNode());
    }
    return true;
}

bool GraphicsTableView::ThumbList_SelectRange(){
    if(!m_CurrentNode || !IsDisplayingNode() || !GetHoveredNode()) return false;

    SetSelectionRange(GetHoveredThumbnail());
    return true;
}

bool GraphicsTableView::ThumbList_SelectAll(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    if(m_NodesRegister.length() ==
       (m_DisplayThumbnails.length() + m_DisplayNodeTitles.length())){
        ClearThumbnailSelection();
        ClearNodeTitleSelection();
        ClearScrollIndicatorSelection();
        return true;
    }

    foreach(Thumbnail *thumb, m_DisplayThumbnails){
        if(!thumb->isSelected()){
            thumb->setSelected(true);
            AppendToSelection(thumb->GetNode());
        }
    }
    foreach(NodeTitle *title, m_DisplayNodeTitles){
        if(!title->isSelected()){
            title->setSelected(true);
            AppendToSelection(title->GetNode());
        }
    }
    return true;
}

bool GraphicsTableView::ThumbList_ClearSelection(){
    if(!m_CurrentNode || !IsDisplayingNode()) return false;

    ClearThumbnailSelection();
    ClearNodeTitleSelection();
    ClearScrollIndicatorSelection();
    return true;
}

bool GraphicsTableView::ThumbList_TransferToUpper(){
    return TransferTo(false, false, [this](Thumbnail *neighbor, int cur, int len){

        int col = m_CurrentThumbnailColumnCount;
        int index = neighbor ? cur - col : -1;
        int base = neighbor ? (len / col * col) + cur : -1;

        if     (!neighbor)   return len / col * col;
        else if(cur == -1)   return len;
        else if(index >= 0)  return index + 1;
        else if(index == -1) return 0;
        else if((len % col) <= cur) return base - col + 1;
        else                 return base + 1;
    }, true);
}

bool GraphicsTableView::ThumbList_TransferToLower(){
    return TransferTo(true, false, [this](Thumbnail *neighbor, int cur, int len){

        int col = m_CurrentThumbnailColumnCount;
        int index = neighbor ? cur + col : -1;

        if     (!neighbor)    return len % col;
        else if(cur == -1)    return 0;
        else if(index == len) return index;
        else if(index >= len) return cur % col;
        else                  return index;
    }, true);
}

bool GraphicsTableView::ThumbList_TransferToRight(){
    return TransferTo(true, false, [](Thumbnail *neighbor, int cur, int len){
        Q_UNUSED(len)

        if(!neighbor) return 0;
        else          return cur + 1;
    });
}

bool GraphicsTableView::ThumbList_TransferToLeft(){
    return TransferTo(false, false, [](Thumbnail *neighbor, int cur, int len){

        if(!neighbor) return len;
        else          return cur;
    });
}

bool GraphicsTableView::ThumbList_TransferToPrevPage(){
    return TransferTo(false, true, [this](Thumbnail *neighbor, int cur, int len){
        Q_UNUSED(len)

        int col = m_CurrentThumbnailColumnCount;
        int line = m_CurrentThumbnailLineCount;
        int index = neighbor ? cur - col * line : -1;

        if     (!neighbor) return 0;
        else if(index < 0) return 0;
        else               return index + 1;
    }, true);
}

bool GraphicsTableView::ThumbList_TransferToNextPage(){
    return TransferTo(true, true, [this](Thumbnail *neighbor, int cur, int len){

        int col = m_CurrentThumbnailColumnCount;
        int line = m_CurrentThumbnailLineCount;
        int index = neighbor ? cur + col * line : -1;

        if     (!neighbor)   return len;
        else if(index > len) return len;
        else                 return index;
    }, true);
}

bool GraphicsTableView::ThumbList_TransferToFirst(){
    return TransferTo(false, false, [](Thumbnail *neighbor, int cur, int len){
        Q_UNUSED(neighbor) Q_UNUSED(cur) Q_UNUSED(len)
        return 0;
    });
}

bool GraphicsTableView::ThumbList_TransferToLast(){
    return TransferTo(true, false, [](Thumbnail *neighbor, int cur, int len){
        Q_UNUSED(neighbor) Q_UNUSED(cur) Q_UNUSED(len)
        return len;
    });
}

bool GraphicsTableView::ThumbList_TransferToUpDirectory(){
    return TransferToDirectory(true);
}

bool GraphicsTableView::ThumbList_TransferToDownDirectory(){
    return TransferToDirectory(false);
}

bool GraphicsTableView::TransferToDirectory(bool up){
    if(!m_CurrentNode || !IsDisplayingNode() || m_NodesRegister.isEmpty())
        return false;

    m_NodesRegister = QSet<Node*>(m_NodesRegister.begin(), m_NodesRegister.end()).values();

    Node *nd = GetHoveredNode() ? GetHoveredNode() : m_CurrentNode;
    if(up){
        const NodeList sibling = nd->GetSiblings();
        m_NodesRegister.removeIf([&sibling](Node *registered){ return !sibling.contains(registered);});
    } else {
        const NodeList ancestors = nd->GetAncestors();
        m_NodesRegister.removeIf([nd, &ancestors](Node *registered){
            return registered == nd || registered->GetParent() == nd || ancestors.contains(registered);
        });
    }

    SortNodesByDisplayOrder(m_NodesRegister);

    const NodeList moving = m_NodesRegister;

    Node *from = nd->GetParent();
    const bool viewMoves = !up || from == m_CurrentNode->GetParent();
    if(up && (!from || !from->GetParent())) return false;
    if(viewMoves && !(up ? ThumbList_UpDirectory() : ThumbList_DownDirectory())) return false;

    Node *beside = up ? from : (GetHoveredNode() ? GetHoveredNode() : m_CurrentNode);
    TreeBank::SetChildrenOrder(beside->GetParent(), beside->GetSiblings() + moving);

    bool hasSuspended = StatusBarMessageIsSuspended();
    if(!hasSuspended) SuspendStatusBarMessage();

    if(viewMoves) ThumbList_Refresh();
    else ThumbList_RefreshNoScroll();

    if(!hasSuspended) ResumeStatusBarMessage();

    for(int i = 0; i < m_DisplayThumbnails.length(); i++){
        if(moving.contains(m_DisplayThumbnails[i]->GetNode())) SetSelectedByIndex(i);
    }
    return true;
}

bool GraphicsTableView::ThumbList_SetNodeCollectionType(NodeCollectionType type){
    if(!IsDisplayingNode()) return false;

    SetNodeCollectionType(type);

    bool hasSuspended = StatusBarMessageIsSuspended();

    if(!hasSuspended){
        SuspendStatusBarMessage();
    }

    ThumbList_Refresh();

    if(!hasSuspended){
        ResumeStatusBarMessage();

        QString s = tr("Displaying %1 nodes.").arg(m_DisplayThumbnails.length());
        QStringList types;
        for(NodeCollectionType candidate : { Flat, Recursive, Foldable }){
            QString label;
            switch(candidate){
            case Flat:      label = tr("Normal"); break;
            case Recursive: label = tr("Recursive"); break;
            case Foldable:  label = tr("Expandable"); break;
            }
            types << (candidate == GetNodeCollectionType()
                      ? QStringLiteral("[%1]").arg(label) : label);
        }
        emit statusBarMessage2(s, types.join(QStringLiteral("  ")));
    }
    return true;
}

bool GraphicsTableView::ThumbList_SwitchNodeCollectionType(){
    if(!IsDisplayingNode()) return false;

    NodeCollectionType next = Flat;
    switch (GetNodeCollectionType()){
    case Flat:      next = Recursive; break;
    case Recursive: next = Foldable;  break;
    case Foldable:  next = Flat;      break;
    }
    return ThumbList_SetNodeCollectionType(next);
}

bool GraphicsTableView::ThumbList_SwitchNodeCollectionTypeReverse(){
    if(!IsDisplayingNode()) return false;

    NodeCollectionType next = Flat;
    switch (GetNodeCollectionType()){
    case Flat:      next = Foldable;  break;
    case Foldable:  next = Recursive; break;
    case Recursive: next = Flat;      break;
    }
    return ThumbList_SetNodeCollectionType(next);
}

QMenu *GraphicsTableView::CreateNodeCollectionTypeMenu(QWidget *parent){
    QMenu *menu = new QMenu(parent ? parent : static_cast<QWidget*>(m_TreeBank));
    menu->setTitle(tr("DisplayType"));

    struct Entry { NodeCollectionType type; const char *text; const char *tip;};
    static const Entry entries[] = {
        { Flat,      QT_TR_NOOP("Normal"),
                     QT_TR_NOOP("The nodes beside this one, and nothing below them.")},
        { Recursive, QT_TR_NOOP("Recursive"),
                     QT_TR_NOOP("Everything below, however deep. A large tree puts a "
                                "great many thumbnails on the screen at once.")},
        { Foldable,  QT_TR_NOOP("Expandable"),
                     QT_TR_NOOP("As above, but a folded directory hides what is under "
                                "it. Opening a directory folds and unfolds it instead "
                                "of entering it.")},
    };

    QActionGroup *group = new QActionGroup(menu);
    group->setExclusive(true);

    const NodeCollectionType current = GetNodeCollectionType();

    for(uint i = 0; i < sizeof(entries) / sizeof(entries[0]); i++){
        QAction *action = menu->addAction(tr(entries[i].text));
        action->setToolTip(tr(entries[i].tip));
        action->setCheckable(true);
        action->setChecked(entries[i].type == current);
        action->setData(static_cast<int>(entries[i].type));
        group->addAction(action);
        connect(action, &QAction::triggered,
                this, &GraphicsTableView::OnNodeCollectionTypeChosen);
    }
    return menu;
}

void GraphicsTableView::OnNodeCollectionTypeChosen(){
    QAction *action = qobject_cast<QAction*>(sender());
    if(!action) return;
    ThumbList_SetNodeCollectionType
        (static_cast<NodeCollectionType>(action->data().toInt()));
}

SpotLight::SpotLight(QGraphicsItem *parent)
    : QGraphicsItem(parent)
{
    setZValue(SPOT_LIGHT_LAYER);
    setAcceptHoverEvents(false);
    setAcceptDrops(false);
    hide();
}

SpotLight::~SpotLight(){
}

QRectF SpotLight::boundingRect() const {

    const GraphicsTableView* parent = static_cast<GraphicsTableView*>(parentItem());

    const int index = parent->m_HoveredItemIndex;

    if(index == -1 ||
       index >= parent->m_DisplayThumbnails.length())
        return QRectF();

    const Thumbnail *thumb = parent->m_DisplayThumbnails[index];
    const NodeTitle *title = parent->m_DisplayNodeTitles[index];

    const int x1  = thumb->RealRight() - 1;
    const int x2  = title->RealLeft();

    const int y1b = thumb->RealTop();
    const int y1e = thumb->RealBottom();

    const int y2b = title->RealTop();
    const int y2e = title->RealBottom();

    return parent->boundingRect().
        intersected(QRectF(qMin(x1,  x2 ),  qMin(y1b, y2b),
                           qMax(x1,  x2 ) - qMin(x1,  x2 ),
                           qMax(y1e, y2e) - qMin(y1b, y2b)));
}

QPainterPath SpotLight::shape() const {

    const GraphicsTableView* parent = static_cast<GraphicsTableView*>(parentItem());

    const int index = parent->m_HoveredItemIndex;

    if(index == -1 ||
       index >= parent->m_DisplayThumbnails.length())
        return QPainterPath();

    const Thumbnail *thumb = parent->m_DisplayThumbnails[index];
    const NodeTitle *title = parent->m_DisplayNodeTitles[index];

    const int x1  = thumb->RealRight() - 1;
    const int x2  = title->RealLeft();

    const int y1b = thumb->RealTop();
    const int y1e = thumb->RealBottom();

    const int y2b = title->RealTop();
    const int y2e = title->RealBottom();

    QPainterPath path;
    QPolygonF polygon;

    polygon
        << QPointF(x1, y1b) << QPointF(x2, y2b)
        << QPointF(x2, y2e) << QPointF(x1, y1e);

    polygon = QPolygonF(parent->boundingRect()).intersected(polygon);

    path.addPolygon(polygon);

    return path;
}

void SpotLight::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(option) Q_UNUSED(widget)
    static_cast<GraphicsTableView*>(parentItem())->GetStyle()->Render(this, painter);
}

ScrollIndicator::ScrollIndicator(QGraphicsItem *parent)
    : QGraphicsRectItem(parent)
{
    m_TableView = static_cast<GraphicsTableView*>(parent);
    setAcceptHoverEvents(true);
    setFlag(QGraphicsItem::ItemIsSelectable);
    setFlag(QGraphicsItem::ItemIsMovable);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges);
    setPen(Theme::Pen(Theme::Transparent));
    setBrush(Theme::Brush(Theme::Transparent));
    setZValue(MAIN_CONTENTS_LAYER);
    hide();
}

ScrollIndicator::~ScrollIndicator(){}

void ScrollIndicator::paint(QPainter *painter,
                             const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(option) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

QVariant ScrollIndicator::itemChange(GraphicsItemChange change, const QVariant &value){
    if(change == ItemPositionChange && scene()){
        QPointF newPos = value.toPointF();
        const int minY = 0;
        const qreal maxY = GraphicsTableView::ScrollIndicatorTravel
            (m_TableView->ScrollBarAreaRect().height(), rect().height(),
             m_TableView->ScaleByDevice(3));
        if(!qIsFinite(newPos.y()) || newPos.y() < minY) newPos.setY(minY);
        if(newPos.y() > maxY) newPos.setY(maxY < minY ? minY : maxY);
        newPos.setX(0);

        const qreal target = GraphicsTableView::ScrollFromIndicatorY
            (newPos.y(), maxY, m_TableView->MaxScroll());

        if(isSelected()){
            m_TableView->SetScroll(target);
            m_TableView->ResetTargetScroll();
        }
        return newPos;
    }
    return QGraphicsRectItem::itemChange(change, value);
}

void ScrollIndicator::dragEnterEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsRectItem::dragEnterEvent(ev);
}

void ScrollIndicator::dropEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsRectItem::dropEvent(ev);
}

void ScrollIndicator::dragMoveEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsRectItem::dragMoveEvent(ev);
}

void ScrollIndicator::dragLeaveEvent(QGraphicsSceneDragDropEvent *ev){
    QGraphicsRectItem::dragLeaveEvent(ev);
}

void ScrollIndicator::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    m_TableView->m_ScrollAnimation->stop();
    m_TableView->ResetTargetScroll();
    m_TableView->ClearThumbnailSelection();
    m_TableView->ClearNodeTitleSelection();
    QGraphicsRectItem::mousePressEvent(ev);
    setCursor(Qt::ClosedHandCursor);
}

void ScrollIndicator::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    m_TableView->ClearScrollIndicatorSelection();
    QGraphicsRectItem::mouseReleaseEvent(ev);
    setCursor(Qt::OpenHandCursor);
}

void ScrollIndicator::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){
    QRectF rect1 = rect().translated(pos());

    setPos(0, ev->scenePos().y() - rect().top() - rect().height()/2.0);

    QRectF rect2 = rect().translated(pos());

    m_TableView->update(rect1);
    m_TableView->update(rect2);
}

void ScrollIndicator::hoverEnterEvent(QGraphicsSceneHoverEvent *ev){
    QGraphicsRectItem::hoverMoveEvent(ev);
    setCursor(Qt::OpenHandCursor);
}

void ScrollIndicator::hoverLeaveEvent(QGraphicsSceneHoverEvent *ev){
    QGraphicsRectItem::hoverLeaveEvent(ev);
    setCursor(Qt::ArrowCursor);
}

void ScrollIndicator::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    QGraphicsRectItem::hoverMoveEvent(ev);
}

InPlaceNotifier::InPlaceNotifier(QGraphicsItem *parent)
    : QGraphicsRectItem(parent)
{
    m_TableView = static_cast<GraphicsTableView*>(parent);
    setPen(Theme::Pen(Theme::Transparent));
    setBrush(Theme::Brush(Theme::Transparent));
    setZValue(IN_PLACE_NOTIFIER_LAYER);
    setAcceptHoverEvents(false);
    setAcceptDrops(false);
    setRect(QRectF(QPoint(0, 0),
                   QSize(m_TableView->ScaleByDevice(m_TableView->GetStyle()->InPlaceNotifierWidth()),
                         m_TableView->ScaleByDevice(m_TableView->GetStyle()->InPlaceNotifierHeight()))));
    hide();
}

InPlaceNotifier::~InPlaceNotifier(){
}

void InPlaceNotifier::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(option) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void InPlaceNotifier::SetNode(Node *nd){
    m_Node = nd;
}

QVariant InPlaceNotifier::itemChange(GraphicsItemChange change, const QVariant &value){
    return QGraphicsRectItem::itemChange(change, value);
}

void InPlaceNotifier::wheelEvent        (QGraphicsSceneWheelEvent *ev){ ev->setAccepted(false);}
void InPlaceNotifier::mousePressEvent   (QGraphicsSceneMouseEvent *ev){ ev->setAccepted(false);}
void InPlaceNotifier::mouseReleaseEvent (QGraphicsSceneMouseEvent *ev){ ev->setAccepted(false);}
void InPlaceNotifier::mouseMoveEvent    (QGraphicsSceneMouseEvent *ev){ ev->setAccepted(false);}
void InPlaceNotifier::hoverEnterEvent   (QGraphicsSceneHoverEvent *ev){ ev->setAccepted(false);}
void InPlaceNotifier::hoverLeaveEvent   (QGraphicsSceneHoverEvent *ev){ ev->setAccepted(false);}
void InPlaceNotifier::hoverMoveEvent    (QGraphicsSceneHoverEvent *ev){ ev->setAccepted(false);}

GraphicsButton::GraphicsButton(QGraphicsItem *parent)
    : QGraphicsItem(parent)
{
    m_TableView = static_cast<GraphicsTableView*>(parent);
    m_Item = nullptr;
    m_ButtonState = NotHovered;
    setZValue(BUTTON_LAYER);
    setAcceptHoverEvents(true);
}

GraphicsButton::~GraphicsButton(){}

GraphicsButton::ButtonState GraphicsButton::GetState() const {
    return m_ButtonState;
}

void GraphicsButton::SetState(ButtonState state){
    m_TableView->SetInPlaceNotifierContent(nullptr);
    m_ButtonState = state;
    m_TableView->GetStyle()->OnSetState(this, state);
}

void GraphicsButton::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsItem::mousePressEvent(ev);
    SetState(Pressed);
    ev->setAccepted(true);
}

void GraphicsButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsItem::mouseReleaseEvent(ev);

    if(boundingRect().contains(ev->scenePos()))
        SetState(Hovered);
    else
        SetState(NotHovered);

    ev->setAccepted(true);
}

void GraphicsButton::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){
    QGraphicsItem::mouseMoveEvent(ev);

    if(boundingRect().contains(ev->scenePos())){
        if(m_ButtonState != Pressed) SetState(Hovered);
    } else {
        SetState(NotHovered);
    }
    ev->setAccepted(true);
}

void GraphicsButton::HoverItem(){
    if(AbstractNodeItem *item = dynamic_cast<AbstractNodeItem*>(m_Item))
        item->SetHovered();
}

void GraphicsButton::hoverEnterEvent(QGraphicsSceneHoverEvent *ev){
    QGraphicsItem::hoverEnterEvent(ev);
    HoverItem();
    SetState(Hovered);
    ev->setAccepted(true);
}

void GraphicsButton::hoverLeaveEvent(QGraphicsSceneHoverEvent *ev){
    QGraphicsItem::hoverLeaveEvent(ev);
    SetState(NotHovered);
    ev->setAccepted(true);
}

void GraphicsButton::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    QGraphicsItem::hoverMoveEvent(ev);
    HoverItem();
    SetState(Hovered);
    ev->setAccepted(true);
}

CloseButton::CloseButton(QGraphicsItem *parent)
    : GraphicsButton(parent)
{
    m_Node = nullptr;
}

CloseButton::~CloseButton(){}

QRectF CloseButton::boundingRect() const {
    if(!m_Item) return QRectF();
    QRectF rect = m_Item->boundingRect();
    rect.translate(m_Item->pos());
    rect.setLeft(rect.right() - m_TableView->ScaleByDevice(20));
    rect.setWidth(m_TableView->ScaleByDevice(16));
    rect.setBottom(rect.top() + m_TableView->ScaleByDevice(19));
    rect.setTop(rect.top() + m_TableView->ScaleByDevice(3));
    return rect;
}

void CloseButton::UnsetItem(){
    setVisible(false);
    setEnabled(false);
    setZValue(BUTTON_LAYER);
    m_Item = nullptr;
    m_Node = nullptr;
    m_ButtonState = NotHovered;
}

void CloseButton::SetItem(Thumbnail *thumb){
    m_Item = thumb;
    m_Node = thumb->GetNode();
    setVisible(true);
    setEnabled(true);
    SetState(NotHovered);
    if(m_Item->isSelected())
        setZValue(BUTTON_ON_DRAGGING_LAYER);
    else setZValue(BUTTON_LAYER);
}

void CloseButton::SetItem(NodeTitle *title){
    m_Item = title;
    m_Node = title->GetNode();
    setVisible(true);
    setEnabled(true);
    SetState(NotHovered);
    if(m_Item->isSelected())
        setZValue(BUTTON_ON_DRAGGING_LAYER);
    else setZValue(BUTTON_LAYER);
}

void CloseButton::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void CloseButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool pressed = m_ButtonState == Pressed;
    GraphicsButton::mouseReleaseEvent(ev);
    if(pressed) m_TableView->ThumbList_DeleteNode();
    ev->setAccepted(true);
}

CloneButton::CloneButton(QGraphicsItem *parent)
    : GraphicsButton(parent)
{
    m_Node = nullptr;
}

CloneButton::~CloneButton(){}

QRectF CloneButton::boundingRect() const {
    if(!m_Item) return QRectF();
    QRectF rect = m_Item->boundingRect();
    rect.translate(m_Item->pos());
    rect.setLeft(rect.right() - m_TableView->ScaleByDevice(20));
    if(GraphicsTableView::EnableCloseButton())
        rect.setLeft(rect.left() - m_TableView->ScaleByDevice(20));
    rect.setWidth(m_TableView->ScaleByDevice(16));
    rect.setBottom(rect.top() + m_TableView->ScaleByDevice(19));
    rect.setTop(rect.top() + m_TableView->ScaleByDevice(3));
    return rect;
}

void CloneButton::UnsetItem(){
    setVisible(false);
    setEnabled(false);
    setZValue(BUTTON_LAYER);
    m_Item = nullptr;
    m_Node = nullptr;
    m_ButtonState = NotHovered;
}

void CloneButton::SetItem(Thumbnail *thumb){
    m_Item = thumb;
    m_Node = thumb->GetNode();
    setVisible(true);
    setEnabled(true);
    SetState(NotHovered);
    if(m_Item->isSelected())
        setZValue(BUTTON_ON_DRAGGING_LAYER);
    else setZValue(BUTTON_LAYER);
}

void CloneButton::SetItem(NodeTitle *title){
    m_Item = title;
    m_Node = title->GetNode();
    setVisible(true);
    setEnabled(true);
    SetState(NotHovered);
    if(m_Item->isSelected())
        setZValue(BUTTON_ON_DRAGGING_LAYER);
    else setZValue(BUTTON_LAYER);
}

void CloneButton::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void CloneButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool pressed = m_ButtonState == Pressed;
    GraphicsButton::mouseReleaseEvent(ev);
    if(pressed){
        if(m_TableView->IsDisplayingTrashTree()) m_TableView->ThumbList_RestoreNode();
        else m_TableView->ThumbList_CloneNode();
    }
    ev->setAccepted(true);
}

SoundButton::SoundButton(QGraphicsItem *parent)
    : GraphicsButton(parent)
{
    m_Node = nullptr;
}

SoundButton::~SoundButton(){}

QRectF SoundButton::boundingRect() const {
    if(!m_Item) return QRectF();
    QRectF rect = m_Item->boundingRect();
    rect.translate(m_Item->pos());
    rect.setLeft(rect.right() - m_TableView->ScaleByDevice(20));
    if(GraphicsTableView::EnableCloseButton())
        rect.setLeft(rect.left() - m_TableView->ScaleByDevice(20));
    if(GraphicsTableView::EnableCloneButton())
        rect.setLeft(rect.left() - m_TableView->ScaleByDevice(20));
    rect.setWidth(m_TableView->ScaleByDevice(16));
    rect.setBottom(rect.top() + m_TableView->ScaleByDevice(19));
    rect.setTop(rect.top() + m_TableView->ScaleByDevice(3));
    return rect;
}

void SoundButton::UnsetItem(){
    setVisible(false);
    setEnabled(false);
    setZValue(BUTTON_LAYER);
    m_Item = nullptr;
    m_Node = nullptr;
    m_ButtonState = NotHovered;
}

void SoundButton::SetItem(Thumbnail *thumb){
    m_Item = thumb;
    m_Node = thumb->GetNode();
    setVisible(true);
    setEnabled(true);
    SetState(NotHovered);
    if(m_Item->isSelected())
        setZValue(BUTTON_ON_DRAGGING_LAYER);
    else setZValue(BUTTON_LAYER);
}

void SoundButton::SetItem(NodeTitle *title){
    m_Item = title;
    m_Node = title->GetNode();
    setVisible(true);
    setEnabled(true);
    SetState(NotHovered);
    if(m_Item->isSelected())
        setZValue(BUTTON_ON_DRAGGING_LAYER);
    else setZValue(BUTTON_LAYER);
}

void SoundButton::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void SoundButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool pressed = m_ButtonState == Pressed;
    GraphicsButton::mouseReleaseEvent(ev);
    if(pressed){
        if(View *view = m_Node->GetView()){
            if(view->IsAudioMuted() || view->RecentlyAudible())
                view->SetAudioMuted(!view->IsAudioMuted());
        }
    }
    ev->setAccepted(true);
}

UpDirectoryButton::UpDirectoryButton(QGraphicsItem *parent)
    : HeaderButton(parent)
{
}

UpDirectoryButton::~UpDirectoryButton(){}

void UpDirectoryButton::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void UpDirectoryButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool pressed = m_ButtonState == Pressed;
    GraphicsButton::mousePressEvent(ev);
    if(pressed) m_TableView->ThumbList_UpDirectory();
    ev->setAccepted(true);
}

ToggleTrashButton::ToggleTrashButton(QGraphicsItem *parent)
    : HeaderButton(parent)
{
}

ToggleTrashButton::~ToggleTrashButton(){}

void ToggleTrashButton::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void ToggleTrashButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool pressed = m_ButtonState == Pressed;
    GraphicsButton::mousePressEvent(ev);
    if(pressed) m_TableView->ThumbList_ToggleTrash();
    ev->setAccepted(true);
}

CloseTableButton::CloseTableButton(QGraphicsItem *parent)
    : HeaderButton(parent)
{
}

CloseTableButton::~CloseTableButton(){}

void CloseTableButton::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

void CloseTableButton::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool pressed = m_ButtonState == Pressed;
    GraphicsButton::mouseReleaseEvent(ev);
    if(pressed) m_TableView->Deactivate();
    ev->setAccepted(true);
}

TableHeader::TableHeader(GraphicsTableView *parent)
    : QGraphicsItem(parent)
{
    m_TableView = parent;
    m_HoveredSegment = -1;
    m_PressedSegment = -1;
    setZValue(HEADER_LAYER);
    setAcceptHoverEvents(true);
}

TableHeader::~TableHeader(){}

void TableHeader::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

QFont TableHeader::SegmentFont(bool last){
    QFont font = GadgetsHeaderFont();
    font.setBold(last);
    return font;
}

qreal TableHeader::TextShift(const QFont &font){
    const QFontMetricsF metrics(font);
    return metrics.height() / 2.0 - metrics.ascent()
         - metrics.tightBoundingRect(QStringLiteral("H")).center().y();
}

qreal TableHeader::SegmentPadding() const {
    return m_TableView->ScaleByDevice(8);
}

qreal TableHeader::SeparatorWidth() const {
    return QFontMetricsF(SegmentFont(false)).horizontalAdvance(QChar(0x203A))
        + m_TableView->ScaleByDevice(4) * 2;
}

qreal TableHeader::EllipsisWidth() const {
    return QFontMetricsF(SegmentFont(false)).horizontalAdvance(QChar(0x2026));
}

qreal TableHeader::BreadcrumbLeft() const {
    return m_TableView->HeaderButtonRect(nullptr).right() + m_TableView->ScaleByDevice(14);
}

qreal TableHeader::BreadcrumbRight() const {
    return m_TableView->HeaderFilterRect().left() - m_TableView->ScaleByDevice(14);
}

QList<QRectF> TableHeader::SegmentRects(const QStringList &titles) const {
    QList<QRectF> rects;
    const int count = titles.length();
    if(!count) return rects;

    const qreal height = m_TableView->ScaleByDevice(GADGETS_HEADER_BUTTON_HEIGHT);
    const qreal top = (boundingRect().height() - height) / 2.0;
    const qreal left = BreadcrumbLeft();
    const qreal right = BreadcrumbRight();
    const qreal separator = SeparatorWidth();
    const qreal ellipsis = EllipsisWidth() + separator;

    QList<qreal> widths;
    for(int i = 0; i < count; i++)
        widths << QFontMetricsF(SegmentFont(i == count - 1)).horizontalAdvance(titles[i])
                + SegmentPadding() * 2;

    auto widthFrom = [&](int first){
        qreal width = first ? ellipsis : 0.0;
        for(int i = first; i < count; i++)
            width += widths[i] + (i < count - 1 ? separator : 0.0);
        return width;
    };
    int first = 0;
    while(first < count - 1 && widthFrom(first) > right - left) first++;

    qreal x = left + (first ? ellipsis : 0.0);
    for(int i = 0; i < count; i++){
        if(i < first){
            rects << QRectF();
            continue;
        }
        QRectF rect(x, top, widths[i], height);
        if(rect.right() > right) rect.setRight(qMax(x, right));
        rects << rect;
        x += widths[i] + separator;
    }
    return rects;
}

int TableHeader::SegmentAt(QPointF pos) const {
    const QList<QRectF> rects = SegmentRects(m_TableView->BreadcrumbTitles());
    for(int i = 0; i < rects.length() - 1; i++){
        if(!rects[i].isEmpty() && rects[i].contains(pos)) return i;
    }
    return -1;
}

void TableHeader::SetHoveredSegment(int index){
    if(m_HoveredSegment == index) return;
    m_HoveredSegment = index;
    setCursor(index == -1 ? Qt::ArrowCursor : Qt::PointingHandCursor);
    update();
}

void TableHeader::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    m_PressedSegment = ev->button() == Qt::LeftButton ? SegmentAt(ev->pos()) : -1;
    ev->setAccepted(true);
}

void TableHeader::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    const int pressed = m_PressedSegment;
    m_PressedSegment = -1;
    if(ev->button() == Qt::LeftButton && pressed != -1 && SegmentAt(ev->pos()) == pressed){
        SetHoveredSegment(-1);
        m_TableView->BreadcrumbActivated(pressed);
    }
    ev->setAccepted(true);
}

HeaderFilter::HeaderFilter(GraphicsTableView *parent)
    : QGraphicsItem(parent)
{
    m_TableView = parent;
    m_Silent = false;
    setZValue(HEADER_BUTTON_LAYER);
    setAcceptHoverEvents(true);
    setFlag(QGraphicsItem::ItemClipsChildrenToShape);

    m_TextItem = new HeaderFilterText(this);
    m_TextItem->setFont(GadgetsHeaderFont());
    m_TextItem->setTextInteractionFlags(Qt::TextEditorInteraction);
    m_TextItem->setTabChangesFocus(true);
    m_TextItem->document()->setDocumentMargin(0);
    QObject::connect(m_TextItem->document(), &QTextDocument::contentsChanged,
                     m_TextItem, [this](){ OnContentsChanged();});
}

HeaderFilter::~HeaderFilter(){}

void HeaderFilter::SetRect(const QRectF &rect){
    prepareGeometryChange();
    m_Rect = rect;
    const qreal padding = m_TableView->ScaleByDevice(8);
    m_TextItem->setPos(rect.left() + padding,
                       rect.center().y() - m_TextItem->boundingRect().height() / 2.0
                       + TableHeader::TextShift(m_TextItem->font()));
    update();
}

void HeaderFilter::paint(QPainter *painter, const QStyleOptionGraphicsItem *item, QWidget *widget){
    Q_UNUSED(item) Q_UNUSED(widget)
    m_TableView->GetStyle()->Render(this, painter);
}

QString HeaderFilter::Text() const {
    return m_TextItem->toPlainText();
}

void HeaderFilter::SetText(const QString &text){
    m_Silent = true;
    m_TextItem->setPlainText(text);
    m_Silent = false;
    update();
}

bool HeaderFilter::IsEditing() const {
    return m_TextItem->hasFocus();
}

QRectF HeaderFilter::ClearRect() const {
    if(Text().isEmpty()) return QRectF();
    const qreal side = m_TableView->ScaleByDevice(GADGETS_HEADER_ICON_SIZE);
    const qreal padding = m_TableView->ScaleByDevice(7);
    return QRectF(m_Rect.right() - padding - side, m_Rect.center().y() - side / 2.0, side, side);
}

void HeaderFilter::OnContentsChanged(){
    const QString text = Text();
    if(text.contains(QLatin1Char('\n')) || text.contains(QChar::ParagraphSeparator)){
        QString line = text;
        line.replace(QLatin1Char('\n'), QLatin1Char(' ')).replace(QChar::ParagraphSeparator, QLatin1Char(' '));
        m_TextItem->setPlainText(line);
        QTextCursor cursor = m_TextItem->textCursor();
        cursor.movePosition(QTextCursor::End);
        m_TextItem->setTextCursor(cursor);
        return;
    }
    update();
    if(!m_Silent) m_TableView->SetFilter(text);
}

void HeaderFilter::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    if(ev->button() == Qt::LeftButton && ClearRect().adjusted(-4, -4, 4, 4).contains(ev->pos())){
        m_TextItem->setPlainText(QString());
    }
    m_TextItem->setFocus(Qt::MouseFocusReason);
    QTextCursor cursor = m_TextItem->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_TextItem->setTextCursor(cursor);
    ev->setAccepted(true);
}

void HeaderFilter::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    m_TableView->SetHoveredItem(-1);
    setCursor(ClearRect().adjusted(-4, -4, 4, 4).contains(ev->pos())
              ? Qt::PointingHandCursor : Qt::IBeamCursor);
    ev->setAccepted(true);
}

HeaderFilterText::HeaderFilterText(HeaderFilter *parent)
    : QGraphicsTextItem(parent)
{
    m_Filter = parent;
}

void HeaderFilterText::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget){
    QStyleOptionGraphicsItem plain(*option);
    plain.state &= ~(QStyle::State_HasFocus | QStyle::State_Selected);
    QGraphicsTextItem::paint(painter, &plain, widget);
}

void HeaderFilterText::keyPressEvent(QKeyEvent *ev){
    switch(ev->key()){
    case Qt::Key_Escape:
        if(!toPlainText().isEmpty()) setPlainText(QString());
        m_Filter->GetTableView()->setFocus(Qt::OtherFocusReason);
        ev->setAccepted(true);
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Down:
        m_Filter->GetTableView()->setFocus(Qt::OtherFocusReason);
        ev->setAccepted(true);
        return;
    default:
        QGraphicsTextItem::keyPressEvent(ev);
        return;
    }
}

void HeaderFilterText::focusInEvent(QFocusEvent *ev){
    QGraphicsTextItem::focusInEvent(ev);
    m_Filter->update();
}

void HeaderFilterText::focusOutEvent(QFocusEvent *ev){
    QGraphicsTextItem::focusOutEvent(ev);
    m_Filter->update();
}

void TableHeader::hoverEnterEvent(QGraphicsSceneHoverEvent *ev){
    m_TableView->SetHoveredItem(-1);
    SetHoveredSegment(SegmentAt(ev->pos()));
    ev->setAccepted(true);
}

void TableHeader::hoverLeaveEvent(QGraphicsSceneHoverEvent *ev){
    SetHoveredSegment(-1);
    ev->setAccepted(true);
}

void TableHeader::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    m_TableView->SetHoveredItem(-1);
    SetHoveredSegment(SegmentAt(ev->pos()));
    ev->setAccepted(true);
}
