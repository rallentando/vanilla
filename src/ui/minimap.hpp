#ifndef MINIMAP_HPP
#define MINIMAP_HPP

#include "switch.hpp"

#include "devicescale.hpp"

#include <QWidget>
#include <QPointer>
#include <QTimer>
#include <QHash>
#include <QUrl>
#include <QPolygonF>

class TreeBank;
class View;
class QMenu;
class QPainter;
class QFontMetrics;

class MiniMap : public QWidget {
    Q_OBJECT

    friend class tst_minimap;
    friend class tst_receiver;

public:
    explicit MiniMap(TreeBank *parent);

    template <class T> T ScaleByDevice(T t) const {
        return DeviceScale::FromDpi(t, static_cast<int>(logicalDpiY()));
    }

    void SetView(View *view);
    void SetShelved(bool shelved);
    bool IsActive() const;
    int MapWidth() const;
    int StripWidth() const { return m_Width;}
    void SetStripWidth(int width);
    int ShownWidth() const;
    static int ClampWidth(int wanted, int room);
    void ResizeNotify(QSize size);
    void SetSeekTerm(const QString &term);
    int Layout() const { return m_Layout;}
    void SetLayout(int parts);
    bool Whole() const { return m_Whole;}
    void SetWhole(bool whole);

    enum BlockKind {
        TextBlock, MediaBlock, ControlBlock, FrameBlock,
        PositionedBackgroundBlock, MatchBlock,
        CodeBlock, TableBlock, QuoteBlock,
        EmptyFieldBlock, FilledFieldBlock, InvalidFieldBlock, ErrorTextBlock,
        InvalidEmptyFieldBlock,
        FlexRightBlock, FlexLeftBlock, FlexDownBlock, FlexUpBlock,
        FlexItemBlock, GridBlock, GridTrackBlock, ScrollBlock,
        LastBlockKind = ScrollBlock
    };
    enum LayoutPart {
        LayoutFlex = 1, LayoutGrid = 2, LayoutScroll = 4,
        LayoutAll = LayoutFlex | LayoutGrid | LayoutScroll
    };
    static bool IsLayout(int kind){ return kind >= FlexRightBlock && kind <= ScrollBlock;}
    static bool IsFlexBox(int kind){ return kind >= FlexRightBlock && kind <= FlexUpBlock;}
    static int LayoutPartOf(int kind){
        return IsFlexBox(kind) || kind == FlexItemBlock ? LayoutFlex :
               kind == GridBlock || kind == GridTrackBlock ? LayoutGrid :
               kind == ScrollBlock ? LayoutScroll : 0;
    }
    static bool DrawsLayoutBlock(int kind, const QSizeF &size,
                                 int stripWidth, qreal unit);
    static QPolygonF FlexArrow(int kind, const QRectF &r, qreal unit);
    struct Block {
        QRectF rect;
        int kind;
        bool followsViewport;
    };

    static qreal SlideOffset(qreal drawingHeight, qreal stripHeight,
                             qreal scrollRatio);
    static qreal IndicatorTravel(qreal drawingHeight, qreal stripHeight,
                                 qreal indicatorHeight);
    static qreal DragTravel(qreal drawingHeight, qreal stripHeight,
                            qreal indicatorHeight);
    static qreal GrabOffset(qreal y, qreal under, qreal ratio,
                            qreal travel, qreal dragTravel);
    static qreal JumpRatio(qreal y, qreal scale, qreal offset,
                           qreal viewportHeight, qreal contentsHeight);
    static qreal DragRatio(qreal y, qreal grabOffset, qreal travel);
    static qreal IndicatorHeight(qreal viewportHeight, qreal scale,
                                 qreal minimum);
    struct Across {
        qreal scale;
        qreal room;
        qreal offset;
        qreal left;
        qreal width;
    };
    static Across PlaceAcross(qreal contentsWidth, qreal viewportWidth,
                              qreal viewportX, qreal stripWidth,
                              bool whole, qreal least, qreal minimum);
    static QList<Block> ParseBlocks(const QVariant &answer, QSizeF *pageSize,
                                    bool *overflowed);

    struct Scroller {
        bool fixed = false;
        qint64 id = 0;
        QRectF viewport;
    };
    static Scroller ParseScroller(const QVariant &answer);
    struct Fields {
        bool held = false;
        quint32 signature = 0;
    };
    static Fields ParseFields(const QVariant &answer);
    struct Poll {
        bool valid = false;
        bool fixed = false;
        Fields fields;
        qint64 pick = 0;
        qint64 id = 0;
        QRectF viewport;
        QSizeF contents;
    };
    static Poll ParsePoll(const QVariant &answer);

signals:
    void StripWidthChanged();
    void LayoutChanged();
    void WholeChanged();

private slots:
    void OnViewDestroyed(QObject *base);

private:
    static QString CollectBlocksJsCode(const QString &term = QString(),
                                       int layout = 0, bool timed = false);
    static QString ScrollerJsPrelude();
    static QString PollScrollerJsCode(bool scroller = true);
    static QString FieldsJsPrelude();
    static QString SetScrollerJsCode(qint64 id, qreal ratio, qreal across);
    static QString SetDocumentJsCode(qreal ratio, qreal across);
    void AddLayoutActions(QMenu *menu);
    void AddWholeAction(QMenu *menu);
    void StartPoll();
    void StopPoll();
    void RequestPoll();
    void TakePoll(const Poll &poll);
    void TakeScroller(const Scroller &scroller);
    static QRectF PaintedBlockRect(const Block &block, qreal conversion,
                                   qreal scale, const QPointF &offset,
                                   const QPointF &indicator);
    static bool IsOverlay(int kind){
        return kind == MatchBlock || kind == InvalidFieldBlock ||
               kind == InvalidEmptyFieldBlock || kind == ErrorTextBlock;
    }
    struct Snapshot {
        QList<Block> blocks;
        QSizeF pageSize;
        bool overflowed;
        QUrl url;
        Scroller scroller;
        Fields fields;
    };

    static QObject *SupportedBase(View *view);
    void WireCurrentView();

    void WatchCached(QObject *base);
    void ForgetCached(QObject *base);
    void GoDormant();
    void ClearStrip();
    void EndDrag();
    bool OnGrip(const QPointF &pos) const;
    int ResizedWidth(qreal globalX) const;
    int Room() const;
    void DropPage();
    void LoadFinished(bool ok);
    void UrlChanged(const QUrl &url);
    void Grown();
    void Scrolled();
    void GeometryReported();
    void RequestBlocks();
    void ApplyRatio(qreal ratio, const QRectF &viewport,
                    const QSizeF &contents, qreal across);
    qreal AcrossStep(qreal x, qreal room);
    bool Geometry(qreal *scale, QSizeF *contents, QRectF *viewport) const;
    struct Placement {
        qreal scale;
        QSizeF contents;
        QRectF viewport;
        qreal drawingHeight;
        qreal offset;
        qreal offsetX;
        qreal roomX;
        qreal indicatorTop;
        qreal indicatorHeight;
        qreal ratio;
        qreal travel;
        qreal dragTravel;
        qreal indicatorLeft;
        qreal indicatorWidth;
    };
    bool Place(Placement *placement) const;
    qreal DeviceFactor() const;

    struct Timings {
        qreal collect = -1;
        qreal trip = -1;
        qreal parse = -1;
        qreal paint = -1;
        int blocks = -1;
        int visited = -1;
    };
    struct TimingRow {
        QString name;
        QString value;
        bool operator==(const TimingRow &other) const {
            return name == other.name && value == other.value;
        }
    };
    static QList<TimingRow> TimingRows(const Timings &timings);
    static bool TimingRowsSideBySide(const QList<TimingRow> &rows,
                                     const QFontMetrics &metrics, int room);
    void PaintTimings(QPainter *painter);
    Timings m_Timings;

    TreeBank *m_TreeBank;
    View *m_View;
    QPointer<QObject> m_ViewGuard;
    QObject *m_WiredBase;
    QUrl m_PageUrl;
    QList<QMetaObject::Connection> m_Connections;
    QHash<QObject*, QList<QMetaObject::Connection>> m_CacheWatch;

    QTimer m_RecollectTimer;

    quint64 m_Generation;
    quint64 m_Request;

    QList<Block> m_Blocks;
    QString m_SeekTerm;
    int m_Layout;
    bool m_Whole;
    QSizeF m_PageSize;
    bool m_Shelved;
    bool m_Overflowed;
    bool m_Dragging;
    qreal m_GrabOffset;
    bool m_Across;
    qreal m_AcrossX;
    int m_Width;
    bool m_Resizing;
    qreal m_ResizeOrigin;
    int m_ResizeFrom;
    QSizeF m_LastGeometryContents;
    QHash<QObject*, Snapshot> m_Cache;

    Fields m_Fields;
    Scroller m_Scroller;
    QTimer m_PollTimer;
    quint64 m_PollIssued;
    quint64 m_PollApplied;

protected:
    void paintEvent(QPaintEvent *ev) override;
    void mousePressEvent(QMouseEvent *ev) override;
    void mouseMoveEvent(QMouseEvent *ev) override;
    void mouseReleaseEvent(QMouseEvent *ev) override;
    void mouseDoubleClickEvent(QMouseEvent *ev) override;
    void wheelEvent(QWheelEvent *ev) override;
    void contextMenuEvent(QContextMenuEvent *ev) override;
    void hideEvent(QHideEvent *ev) override;
    void showEvent(QShowEvent *ev) override;
};

#endif
