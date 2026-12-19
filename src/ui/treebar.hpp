#ifndef TREEBAR_HPP
#define TREEBAR_HPP

#include "switch.hpp"
#include "const.hpp"

#include "lightnode.hpp"
#include "devicescale.hpp"

#include "view.hpp"

#include <float.h>

#include <QToolBar>
#include <QGraphicsView>
#include <QGraphicsObject>
#include <QTimer>

class Node;
class TreeBank;
class NodeItem;
class LayerItem;
class QPaintEvent;
class QResizeEvent;
class QGraphicsScene;
class QGraphicsLineItem;
class QPropertyAnimation;

class TreeBar : public QToolBar {
    Q_OBJECT

public:
    TreeBar(TreeBank *tb, QWidget *parent = nullptr);
    ~TreeBar() override;

    enum LastAction {
        None,
        TreeStructureChanged,
        NodeCreated,
        NodeDeleted,
        FoldedChanged,
        CurrentChanged,
    };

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
        QSize minimumSizeHint() const override {
            return QSize(0, 0);
        }
        Qt::MouseEventSource MouseEventSource() const {
            return m_MouseEventSource;
        }
    private:
        Qt::MouseEventSource m_MouseEventSource;
    };

    static void Initialize();

    static void LoadSettings();
    static void SaveSettings();

    void ApplyTheme();

    static bool EnableFrameRate();
    static bool EnableAnimation();
    static bool EnableCloseButton();
    static bool EnableCloneButton();
    static bool ScrollToSwitchNode();
    static bool WheelClickToClose();
    static void ToggleEnableAnimation();
    static void ToggleEnableCloseButton();
    static void ToggleEnableCloneButton();

    void SetHorizontalNodeWidth(int width);
    void SetVerticalNodeHeight(int height);

    int GetHorizontalNodeWidth() const;
    int GetHorizontalNodeHeight() const;
    int GetVerticalNodeHeight() const;
    int GetVerticalNodeWidth() const;

    int MaxWidth() const;
    int MinWidth() const;
    int MaxHeight() const;
    int MinHeight() const;

    void SetStat(QStringList);
    QStringList GetStat() const;

    void ShowTabWindow(const QPoint &cursorPos, Node *node);
    void MoveTabWindow(const QPoint &cursorPos);
    void HideTabWindow();
    void ClearTabWindow();
    bool TabWindowVisible();

    void Adjust();

    void ClearLowerLayer(int index);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    GraphicsView *GetView(){ return m_View;}

    QList<LayerItem*> &GetLayerList(){ return m_LayerList;}

    int CurrentFrameRate(){ return m_CurrentFrameRate;}

    template <class T> T ScaleByDevice(T t) const {
        return DeviceScale::FromDpi(t, static_cast<int>(logicalDpiY()));
    }

    void AddTreeBarMenu(QMenu *menu);
    QMenu *TreeBarMenu();

public slots:
    void CollectNodes();
    void CollectNodesSliding();
    QHash<Node*, QRectF> SeenRects() const;
    void SlideFrom(const QHash<Node*, QRectF> &seen);
    void RetargetTiles();
    void OnTreeStructureChanged();
    void OnNodeCreated(NodeList &nds);
    void OnNodeDeleted(NodeList &nds);

    void ForgetNodes(NodeList &nds);
    bool RefersToAny(const QSet<Node*> &going) const;
    void LetGoOf(const QSet<Node*> &going);
    void OnFoldedChanged(NodeList &nds);
    void OnCurrentChanged(Node *nd);

    void IncrementFrame(const QList<QRectF> &region);

    void SyncFrameRateTimer();

    void StartFrameRateTimer();
    void StopFrameRateTimer();

    void ScheduleRepaint();

protected:
    void paintEvent(QPaintEvent *ev) override;
    void resizeEvent(QResizeEvent *ev) override;

    void timerEvent(QTimerEvent *ev) override;
    void showEvent(QShowEvent *ev) override;
    void hideEvent(QHideEvent *ev) override;
    void leaveEvent(QEvent *ev) override;

private:
    QRect HandlePaintRect(const QRect &rect) const;
    typedef QPair<Node*, int> VisibleNode;
    static QList<VisibleNode> VisibleSubtree(Node *root, int nest, const NodeList &currentPath);

    TreeBank *m_TreeBank;
    GraphicsView *m_View;
    friend class tst_treebaritem;

    QGraphicsScene *m_Scene;
    QWidget *m_ResizeGrip;
    QSize m_OverrideSize;
    QList<LayerItem*> m_LayerList;
    QTimer m_RepaintTimer;
    int m_Frame;
    int m_FrameRateTimerId;
    int m_CurrentFrameRate;
    int m_HorizontalNodeWidth;
    int m_HorizontalNodeHeight;
    int m_VerticalNodeHeight;
    int m_VerticalNodeWidth;
    LastAction m_LastAction;
    MainWindow *m_TabWindow;
    QPoint m_HotSpot;

    static bool m_EnableFrameRate;
    static bool m_EnableAnimation;
    static bool m_EnableCloseButton;
    static bool m_EnableCloneButton;
    static bool m_ScrollToSwitchNode;
    static bool m_WheelClickToClose;
};

class LayerItem : public QGraphicsObject {
    Q_OBJECT
    Q_PROPERTY(qreal scroll READ GetScroll WRITE SetScroll)

public:
    LayerItem(TreeBank *tb, TreeBar *bar, Node *nd, Node *pnd = nullptr, QGraphicsItem *parent = nullptr);
    ~LayerItem() override;

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    QRectF boundingRect() const override;

    void ApplyTheme();

    int Index() const;

    Node *RawNode() const { return m_Node;}
    Node *EmptyPlaceParent() const;
    NodeItem *InsertTarget() const;
    void SetInsertTarget(NodeItem *item);

    int GetNest() const;
    void SetNest(int);

    QPropertyAnimation *GetAnimation() const;
    bool IsLocked() const;

    qreal MaxScroll() const;
    qreal MinScroll() const;
    qreal GetScroll() const;
    void SetScroll(qreal scroll);
    void Scroll(qreal delta);
    void ScrollForDelete(const QList<NodeItem*> &leaving);
    void ScrollWithTheItems(qreal delta);
    void ScrollToTheEndWithTheItems(bool keepingStart);
    void LockWhileAnimating();
    bool FinishAnimations();
    void ResetTargetScroll();
    void AutoScrollDown();
    void AutoScrollUp();
    void AutoScrollStop();
    void AutoScrollStopOrScroll(qreal delta);

    void StartScrollDownTimer();
    void StartScrollUpTimer();
    void StopScrollDownTimer();
    void StopScrollUpTimer();

    void Adjust(qreal scroll = -DBL_MAX);
    void OnScrolled();

    void PlaceItems(bool moving = false);
    bool HasPinnedItem() const;
    bool OverOwnRun(NodeItem *item, int *start = nullptr, int *end = nullptr,
                    const QPointF *at = nullptr) const;
    void RunAround(int index, int &first, int &last) const;
    void MoveToFrameOf(NodeItem *item, int index);
    int FrameCount() const;
    int FrameOf(int index) const;
    QRectF FrameRect(int frame, int nest = 0) const;
    int FrameSize() const;
    qreal FrameStart(qreal frame) const;
    qreal FrameAt(qreal along) const;
    qreal CentringScroll(int index) const;
    QRectF Seen(const QRectF &rect) const;
    QRectF Unseen(const QRectF &rect) const;
    QSizeF LeastTile() const;

    NodeItem *GetFocusedNode() const;
    void SetFocusedNode(NodeItem *item);
    void CorrectOrder();

    void SetNode(Node *nd);
    Node *GetNode() const;

    void SetLine(qreal x1, qreal y1, qreal x2, qreal y2);

    void ApplyChildrenOrder();

    void TransferNodeItem(NodeItem *item, LayerItem *other);

    NodeItem *CreateNodeItem(Node *nd, int i, int j, int nest, int size);
    bool HasItemOf(Node *nd) const;
    QList<NodeItem*> &GetNodeItems();
    void AppendToNodeItems(NodeItem *item);
    void RemoveFromNodeItems(NodeItem *item);
    void SwapWithNext(int index);
    void SwapWithPrev(int index);

public slots:
    void NewViewNode();

protected:
    void timerEvent(QTimerEvent *ev) override;
    void dropEvent(QGraphicsSceneDragDropEvent *ev) override;
    void dragMoveEvent(QGraphicsSceneDragDropEvent *ev) override;
    void dragLeaveEvent(QGraphicsSceneDragDropEvent *ev) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *ev) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *ev) override;
    void wheelEvent(QGraphicsSceneWheelEvent *ev) override;

private:
    TreeBank *m_TreeBank;
    TreeBar *m_TreeBar;
    Node *m_Node;
    NodeItem *m_FocusedNode;
    int m_Nest;
    int m_ScrollUpTimerId;
    int m_ScrollDownTimerId;
    qreal m_CurrentScroll;
    qreal m_TargetScroll;
    friend class tst_treebaritem;
    QGraphicsItem *m_PrevScrollButton;
    QGraphicsItem *m_NextScrollButton;
    QGraphicsItem *m_InsertPosition;
    QList<NodeItem*> m_NodeItems;
    QList<int> m_ItemFrame;
    int m_FrameCount = 0;
    QGraphicsLineItem *m_Line;
    QPropertyAnimation *m_Animation;

    Node *m_DummyNode;
};

class NodeItem : public QGraphicsObject {
    Q_OBJECT
    Q_PROPERTY(QRectF rect READ GetRect WRITE SetRect)

public:
    NodeItem(TreeBank *tb, TreeBar *bar, Node *nd, QGraphicsItem *parent = nullptr);
    ~NodeItem() override;

    enum ButtonState {
        NotHovered,
        CloseHovered,
        ClosePressed,
        CloneHovered,
        ClonePressed,
        SoundHovered,
        SoundPressed,
    } m_ButtonState;

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    QRectF boundingRect() const override;
    QRectF CloseButtonRect() const;
    QRectF CloneButtonRect() const;
    QRectF SoundButtonRect() const;
    QRect CloseIconRect() const;
    QRect CloneIconRect() const;
    QRect SoundIconRect() const;

    int GetNest() const;
    void SetNest(int);
    bool IsTile() const { return m_IsTile;}
    bool IsLeaving() const;
    void AnimateRect(const QRectF &from, const QRectF &to);
    void SetTile(bool tile);
    void UpdateTileToolTip();
    bool TileDropOrder(const QPointF &at, Node *&dir, NodeList &list) const;
    QRectF TileSlot() const { return m_TileSlot;}
    void SetTileSlot(const QRectF &slot){ m_TileSlot = slot;}

    void SetFocused(bool);

    QRectF GetRect() const;
    void SetRect(QRectF rect);

    void SetTargetPosition(QPointF pos);

    LayerItem *Layer() const;
    Node *GetNode() const;

    QPropertyAnimation *GetAnimation() const;
    bool IsLocked() const;

    void SetButtonState(ButtonState state);
    void SetHoveredWithItem(bool hovered);

    void UnfoldDirectory();

    void OnCreated(QRectF target, QRectF start = QRectF());
    void StayUnderWhileGrowing();
    void OnDeleted(QRectF target, QRectF start = QRectF());
    qreal TransitionRatio() const;

    void ForgetNode();
    void OnNestChanged();
    void OnUngrabbed();
    void Slide(int step);
    bool OutOfSight(const QRectF &rect, bool alongTheScroll = true) const;

    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

    QRect GlobalRect() const;
    void RequestPreview();

    void timerEvent(QTimerEvent *ev) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *ev) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *ev) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *ev) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent *ev) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *ev) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent *ev) override;
    QPointF ScheduledPosition();

    QMenu *NodeMenu();

public slots:
    void NewViewNode();
    void CloneViewNode();
    void TogglePinViewNode();
    void RenameViewNode();
    void ReloadViewNode();
    void OpenViewNode();
    void OpenViewNodeOnNewWindow();
    void DeleteViewNode();
    void DeleteRightViewNode();
    void DeleteLeftViewNode();
    void DeleteOtherViewNode();
    void MakeDirectory();
    void MakeDirectoryWithSelectedNode();
    void MakeDirectoryWithSameDomainNode();

    void OpenViewNodeWithDefault();
    void OpenViewNodeWithCommand();
    void CopyViewNodeUrl();
    void OpenTargetCommand();

    void ResetTargetPosition();

    void ApplySiblingsOrder();

private:
    QRectF ThumbnailRect(const QRectF &bound) const;
    QRect TitleBandRect(const QRectF &bound) const;
    QRectF TitleTextRect(const QRectF &bound, const QRect &titleBand) const;
    static int CloneSlot();
    QRectF RightChipRect(int slot) const;
    QRect RightIconRect(int slot) const;
    QRectF SoundChipRect() const;
    static QRect IconInChip(const QRectF &chip, const QSize &size);

    static QRect CenteredIconRect(const QRect &area, const QSize &size);
    friend class tst_treebaritem;

    TreeBank *m_TreeBank;
    TreeBar *m_TreeBar;
    Node *m_Node;
    int m_Nest;
    bool m_IsTile = false;
    QRectF m_TileSlot;
    QRectF m_Rect;
    bool m_IsFocused;
    bool m_IsHovered;
    int m_HoveredTimerId;
    QPropertyAnimation *m_Animation;
    QPointF m_TargetPosition;
};

#endif
