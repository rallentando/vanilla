#include "switch.hpp"
#include "const.hpp"

#include "minimap.hpp"

#include <QPainter>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMenu>
#include <QtMath>
#include <QElapsedTimer>

#include "treebank.hpp"
#include "mainwindow.hpp"
#include "view.hpp"
#include "webengineview.hpp"
#include "quickwebengineview.hpp"
#include "edgewebview.hpp"
#include "theme.hpp"

#include <limits>

namespace {

    const int RecollectDelay = 300;
    const int ScrollerPollInterval = 100;
    const int FieldsPollInterval = 250;

    const int IndicatorMinimumSize = 3;
    const int AcrossMinimumRoom = 2;
    const int AcrossPlay = 8;
    const qreal BlockMinimumHeight = 1.0;
    const int OverlayMinimumSize = 3;
    const int OutlineMinimumSize = 4;
    const int QuoteBarWidth = 2;
    const int LayoutBoxMinimumWidth = 12;
    const int LayoutBoxMinimumHeight = 6;
    const int LayoutDetailMinimumSize = 4;
    const int FlexArrowSize = 4;
    const int FlexArrowMinimumSize = 2;
    const int FlexArrowInset = 2;

    const int TimingsFontSize = 10;
    const int TimingsPadding = 4;
    const int TimingsBoxAlpha = 192;
    const qreal NanosecondsPerMillisecond = 1e6;

    const int BlockRowLength = 6;
    const int ScrollerRowLength = 5;
    const int PollScrollerRowLength = 7;
}

MiniMap::MiniMap(TreeBank *parent)
    : QWidget(parent)
    , m_TreeBank(parent)
    , m_View(nullptr)
    , m_WiredBase(nullptr)
    , m_Generation(0)
    , m_Request(0)
    , m_Layout(0)
    , m_Whole(true)
    , m_Shelved(false)
    , m_Overflowed(false)
    , m_Dragging(false)
    , m_GrabOffset(0.0)
    , m_Across(false)
    , m_AcrossX(0.0)
    , m_Width(MINIMAP_WIDTH)
    , m_Resizing(false)
    , m_ResizeOrigin(0.0)
    , m_ResizeFrom(MINIMAP_WIDTH)
{
    setMouseTracking(true);
    if(Application::EnableTransparentWindow())
        setAttribute(Qt::WA_TranslucentBackground);

    m_RecollectTimer.setSingleShot(true);
    m_RecollectTimer.setInterval(RecollectDelay);
    connect(&m_RecollectTimer, &QTimer::timeout, this, [this](){
        if(m_Dragging) m_RecollectTimer.start();
        else RequestBlocks();
    });
    m_PollIssued = 0;
    m_PollApplied = 0;
    m_PollTimer.setInterval(ScrollerPollInterval);
    connect(&m_PollTimer, &QTimer::timeout,
            this, [this](){ RequestPoll();});
    hide();
}

QObject *MiniMap::SupportedBase(View *view){
    QObject *base = view->base();
#ifdef WEBENGINEVIEW
    if(qobject_cast<WebEngineView*>(base)) return base;
    if(qobject_cast<QuickWebEngineView*>(base)) return base;
#endif
#ifdef EDGEWEBVIEW
    if(qobject_cast<EdgeWebView*>(base)) return base;
#endif
    Q_UNUSED(base)
    return nullptr;
}

void MiniMap::SetView(View *view){
    QObject *base = view ? SupportedBase(view) : nullptr;
    if(!base) view = nullptr;

    if(base && m_ViewGuard == base){
        setVisible(!m_Shelved);
        return;
    }

    foreach(const QMetaObject::Connection &connection, m_Connections){
        disconnect(connection);
    }
    m_Connections.clear();
    EndDrag();
    m_View = view;
    m_ViewGuard = base;
    m_WiredBase = base;
    m_PageUrl = view ? view->url() : QUrl();
    m_SeekTerm.clear();
    ClearStrip();

    if(!view){
        hide();
        return;
    }

    WatchCached(base);

    const auto it = m_Cache.constFind(base);
    if(it != m_Cache.constEnd() && it->url == view->url()){
        m_Blocks = it->blocks;
        m_Blocks.removeIf([](const Block &block){ return block.kind == MatchBlock;});
        m_PageSize = it->pageSize;
        m_Overflowed = it->overflowed;
        m_Scroller = it->scroller;
        m_Fields = it->fields;
    }

    WireCurrentView();
    if(!m_Shelved) show();
    StartPoll();
    RequestBlocks();
}

void MiniMap::SetShelved(bool shelved){
    if(m_Shelved == shelved) return;
    m_Shelved = shelved;
    if(shelved){
        EndDrag();
        hide();
    }
    else if(m_ViewGuard) show();
}

void MiniMap::EndDrag(){
    m_Dragging = false;
    m_GrabOffset = 0.0;
    m_Across = false;
    m_Resizing = false;
}

bool MiniMap::OnGrip(const QPointF &pos) const {
    return pos.x() < ScaleByDevice(MINIMAP_GRIP_WIDTH);
}

int MiniMap::ClampWidth(int wanted, int room){
    if(room < 0) return qMax(MINIMAP_MIN_WIDTH, wanted);
    const int widest = qMax(MINIMAP_MIN_WIDTH, room / 2);
    return qBound(MINIMAP_MIN_WIDTH, wanted, widest);
}

qreal MiniMap::DeviceFactor() const {
    return ScaleByDevice(1000) / 1000.0;
}

int MiniMap::Room() const {
    const QWidget *parent = parentWidget();
    return parent ? qRound(parent->width() / DeviceFactor()) : -1;
}

int MiniMap::ShownWidth() const {
    return ClampWidth(m_Width, Room());
}

int MiniMap::ResizedWidth(qreal globalX) const {
    const int wanted =
        qRound(m_ResizeFrom + (m_ResizeOrigin - globalX) / DeviceFactor());
    return ClampWidth(wanted, Room());
}

void MiniMap::SetStripWidth(int width){
    if(width == m_Width) return;
    m_Width = width;
    emit StripWidthChanged();
}

void MiniMap::WireCurrentView(){
    QObject *base = m_ViewGuard;

    Q_UNUSED(base)
#ifdef WEBENGINEVIEW
    if(WebEngineView *w = qobject_cast<WebEngineView*>(base)){
        m_Connections
            << connect(w, &QWebEngineView::loadStarted,
                       this, [this](){ DropPage();})
            << connect(w, &QWebEngineView::urlChanged,
                       this, &MiniMap::UrlChanged)
            << connect(w, &QWebEngineView::loadFinished,
                       this, &MiniMap::LoadFinished)
            << connect(w->page(), &QWebEnginePage::contentsSizeChanged,
                       this, [this](const QSizeF&){ Grown();})
            << connect(w->page(), &QWebEnginePage::scrollPositionChanged,
                       this, [this](const QPointF&){ Scrolled();});
        return;
    }
    if(QuickWebEngineView *q = qobject_cast<QuickWebEngineView*>(base)){
        m_Connections
            << connect(q, &QuickWebEngineView::loadStarted,
                       this, [this](){ DropPage();})
            << connect(q, &QuickWebEngineView::urlChanged,
                       this, &MiniMap::UrlChanged)
            << connect(q, &QuickWebEngineView::loadFinished,
                       this, &MiniMap::LoadFinished)
            << connect(q, &QuickWebEngineView::contentsSizeChanged,
                       this, [this](const QSizeF&){ Grown();})
            << connect(q, &QuickWebEngineView::scrollPositionChanged,
                       this, [this](const QPointF&){ Scrolled();});
        return;
    }
#endif
#ifdef EDGEWEBVIEW
    if(EdgeWebView *e = qobject_cast<EdgeWebView*>(base)){
        m_Connections
            << connect(e, &EdgeWebView::loadStarted,
                       this, [this](){ DropPage();})
            << connect(e, &EdgeWebView::urlChanged,
                       this, &MiniMap::UrlChanged)
            << connect(e, &EdgeWebView::loadFinished,
                       this, &MiniMap::LoadFinished)
            << connect(e, &EdgeWebView::PageGeometryChanged,
                       this, [this](){ GeometryReported();});
        return;
    }
#endif
}

bool MiniMap::IsActive() const {
    return m_ViewGuard && !m_Shelved;
}

int MiniMap::MapWidth() const {
    return ScaleByDevice(ShownWidth());
}

void MiniMap::ResizeNotify(QSize size){
    m_Dragging = false;
    m_GrabOffset = 0.0;
    m_Across = false;
    setGeometry(size.width() - MapWidth(), 0, MapWidth(), size.height());
    update();
}

void MiniMap::SetSeekTerm(const QString &term){
    if(term == m_SeekTerm) return;
    m_SeekTerm = term;
    ++m_Request;
    m_Blocks.removeIf([](const Block &block){ return block.kind == MatchBlock;});
    update();
    if(m_ViewGuard) m_RecollectTimer.start();
}

void MiniMap::SetLayout(int parts){
    parts &= LayoutAll;
    if(parts == m_Layout) return;
    const int hidden = m_Layout & ~parts;
    const int shown = parts & ~m_Layout;
    m_Layout = parts;
    if(hidden)
        m_Blocks.removeIf([hidden](const Block &block){
            return LayoutPartOf(block.kind) & hidden;});
    update();
    if(shown && m_ViewGuard){
        m_RecollectTimer.stop();
        RequestBlocks();
    }
    emit LayoutChanged();
}

void MiniMap::SetWhole(bool whole){
    if(whole == m_Whole) return;
    m_Whole = whole;
    EndDrag();
    update();
    emit WholeChanged();
}

QPolygonF MiniMap::FlexArrow(int kind, const QRectF &r, qreal unit){
    if(!IsFlexBox(kind)) return QPolygonF();
    const qreal s = qMin(FlexArrowSize * unit, qMin(r.width(), r.height()) / 3);
    if(s < FlexArrowMinimumSize * unit) return QPolygonF();
    const QPointF c = r.center();
    const qreal in = FlexArrowInset * unit;
    switch(kind){
    case FlexRightBlock:{
        const qreal x = r.right() - in;
        return QPolygonF{QPointF(x - s, c.y() - s), QPointF(x, c.y()), QPointF(x - s, c.y() + s)};
    }
    case FlexLeftBlock:{
        const qreal x = r.left() + in;
        return QPolygonF{QPointF(x + s, c.y() - s), QPointF(x, c.y()), QPointF(x + s, c.y() + s)};
    }
    case FlexDownBlock:{
        const qreal y = r.bottom() - in;
        return QPolygonF{QPointF(c.x() - s, y - s), QPointF(c.x(), y), QPointF(c.x() + s, y - s)};
    }
    default:{
        const qreal y = r.top() + in;
        return QPolygonF{QPointF(c.x() - s, y + s), QPointF(c.x(), y), QPointF(c.x() + s, y + s)};
    }
    }
}

bool MiniMap::DrawsLayoutBlock(int kind, const QSizeF &size,
                               int stripWidth, qreal unit){
    if(IsFlexBox(kind) || kind == GridBlock || kind == ScrollBlock)
        return size.width() >= LayoutBoxMinimumWidth * unit &&
               size.height() >= LayoutBoxMinimumHeight * unit;
    if(kind == FlexItemBlock || kind == GridTrackBlock)
        return stripWidth >= MINIMAP_LAYOUT_DETAIL_WIDTH &&
               size.width() >= LayoutDetailMinimumSize * unit &&
               size.height() >= LayoutDetailMinimumSize * unit;
    return false;
}

void MiniMap::ClearStrip(){
    ++m_Generation;
    m_RecollectTimer.stop();
    StopPoll();
    m_Scroller = Scroller();
    m_Fields = Fields();
    m_Blocks.clear();
    m_PageSize = QSizeF();
    m_Overflowed = false;
    m_LastGeometryContents = QSizeF();
    const qreal paint = m_Timings.paint;
    m_Timings = Timings();
    m_Timings.paint = paint;
    update();
}

void MiniMap::DropPage(){
    if(QObject *base = m_ViewGuard) m_Cache.remove(base);
    ClearStrip();
}

void MiniMap::LoadFinished(bool ok){
    if(!ok) return;
    if(m_Dragging && !m_PageSize.isEmpty()){
        m_RecollectTimer.start();
        return;
    }
    m_RecollectTimer.stop();
    RequestBlocks();
}

void MiniMap::UrlChanged(const QUrl &url){
    if(url == m_PageUrl) return;
    m_PageUrl = url;
    DropPage();
    m_RecollectTimer.start();
}

void MiniMap::Grown(){
    if(m_PageSize.isEmpty()) RequestBlocks();
    else m_RecollectTimer.start();
    update();
}

void MiniMap::Scrolled(){
    m_RecollectTimer.start();
    update();
}

void MiniMap::GeometryReported(){
    qreal scale; QSizeF contents; QRectF viewport;
    if(Geometry(&scale, &contents, &viewport) &&
       contents != m_LastGeometryContents){
        m_LastGeometryContents = contents;
        Grown();
        return;
    }
    Scrolled();
}

void MiniMap::WatchCached(QObject *base){
    if(!base || m_CacheWatch.contains(base)) return;

    QList<QMetaObject::Connection> watch;
    watch << connect(base, &QObject::destroyed,
                     this, &MiniMap::OnViewDestroyed, Qt::UniqueConnection);

#ifdef WEBENGINEVIEW
    if(WebEngineView *w = qobject_cast<WebEngineView*>(base)){
        watch << connect(w, &QWebEngineView::loadStarted,
                         this, [this, base](){ ForgetCached(base);})
              << connect(w, &QWebEngineView::urlChanged,
                         this, [this, base](const QUrl&){ ForgetCached(base);});
    } else if(QuickWebEngineView *q = qobject_cast<QuickWebEngineView*>(base)){
        watch << connect(q, &QuickWebEngineView::loadStarted,
                         this, [this, base](){ ForgetCached(base);})
              << connect(q, &QuickWebEngineView::urlChanged,
                         this, [this, base](const QUrl&){ ForgetCached(base);});
    }
#endif
#ifdef EDGEWEBVIEW
    if(EdgeWebView *e = qobject_cast<EdgeWebView*>(base)){
        watch << connect(e, &EdgeWebView::loadStarted,
                         this, [this, base](){ ForgetCached(base);})
              << connect(e, &EdgeWebView::urlChanged,
                         this, [this, base](const QUrl&){ ForgetCached(base);});
    }
#endif

    m_CacheWatch.insert(base, watch);
}

void MiniMap::ForgetCached(QObject *base){
    if(!base) return;
    m_Cache.remove(base);

    if(base == m_WiredBase) return;

    foreach(const QMetaObject::Connection &connection, m_CacheWatch.value(base)){
        disconnect(connection);
    }
    m_CacheWatch.remove(base);
}

void MiniMap::GoDormant(){
    EndDrag();

    foreach(const QMetaObject::Connection &connection, m_Connections){
        disconnect(connection);
    }
    m_Connections.clear();
    m_View = nullptr;
    m_ViewGuard = nullptr;
    m_WiredBase = nullptr;
    m_PageUrl = QUrl();
    ClearStrip();
    hide();
}

void MiniMap::OnViewDestroyed(QObject *base){
    m_Cache.remove(base);
    m_CacheWatch.remove(base);

    if(base == m_WiredBase) GoDormant();
}

void MiniMap::RequestBlocks(){
    if(!m_ViewGuard || !m_View) return;
    const quint64 generation = m_Generation;
    const quint64 request = ++m_Request;
    QPointer<MiniMap> self = this;
    const bool timed = Application::ShowMiniMapTimings();
    QElapsedTimer trip;
    if(timed) trip.start();
    m_View->CallWithEvaluatedJavaScriptResult
        (CollectBlocksJsCode(m_SeekTerm, m_Layout, timed),
         [self, generation, request, timed, trip](QVariant answer){
            if(!self || self->m_Generation != generation ||
               self->m_Request != request) return;
            const qreal tripTime = timed ? trip.nsecsElapsed() / NanosecondsPerMillisecond : -1;
            QElapsedTimer parse;
            if(timed) parse.start();
            QSizeF pageSize;
            bool overflowed = false;
            const QList<Block> blocks =
                ParseBlocks(answer, &pageSize, &overflowed);
            if(pageSize.isEmpty()) return;
            const Fields fields = ParseFields(answer);
            const Scroller scroller = ParseScroller(answer);
            const QVariantMap map = answer.toMap();
            Timings &timings = self->m_Timings;
            timings.parse = timed ? parse.nsecsElapsed() / NanosecondsPerMillisecond : -1;
            timings.trip = tripTime;
            timings.collect = map.value(QStringLiteral("t"), -1).toReal();
            timings.visited = map.value(QStringLiteral("n"), -1).toInt();
            timings.blocks = blocks.size();
            self->m_Blocks = blocks;
            self->m_PageSize = pageSize;
            self->m_Overflowed = overflowed;
            self->m_Fields = fields;
            self->TakeScroller(scroller);
            if(QObject *base = self->m_ViewGuard){
                Snapshot snapshot;
                snapshot.blocks = blocks;
                snapshot.pageSize = pageSize;
                snapshot.overflowed = overflowed;
                snapshot.url = self->m_View->url();
                snapshot.scroller = self->m_Scroller;
                snapshot.fields = self->m_Fields;
                self->m_Cache.insert(base, snapshot);
                self->WatchCached(base);
            }
            self->update();
        });
}

QList<MiniMap::Block> MiniMap::ParseBlocks(const QVariant &answer,
                                           QSizeF *pageSize,
                                           bool *overflowed){
    QList<Block> blocks;
    *pageSize = QSizeF();
    *overflowed = false;
    if(!answer.isValid() || !answer.canConvert<QVariantMap>())
        return blocks;
    const QVariantMap map = answer.toMap();
    const qreal w = map.value(QStringLiteral("w")).toReal();
    const qreal h = map.value(QStringLiteral("h")).toReal();
    if(w <= 0 || h <= 0) return blocks;
    *pageSize = QSizeF(w, h);
    *overflowed = map.value(QStringLiteral("over")).toBool();
    const QVariantList list = map.value(QStringLiteral("blocks")).toList();
    blocks.reserve(list.size() / BlockRowLength);
    for(int row = 0; row + BlockRowLength <= list.size(); row += BlockRowLength){
        bool ok = false;
        const int kind = list.at(row).toInt(&ok);
        if(!ok || kind < TextBlock || kind > LastBlockKind)
            continue;
        if(!list.at(row + 1).canConvert<bool>()) continue;
        const bool followsViewport = list.at(row + 1).toBool();
        qreal number[4];
        for(int i = 0; i < 4; i++){
            number[i] = list.at(row + i + 2).toDouble(&ok);
            if(!ok) break;
        }
        if(!ok) continue;
        const QRectF rect(number[0], number[1], number[2], number[3]);
        if(rect.width() <= 0 || rect.height() <= 0) continue;
        blocks << Block{ rect, kind, followsViewport };
    }
    return blocks;
}

MiniMap::Scroller MiniMap::ParseScroller(const QVariant &answer){
    Scroller scroller;
    if(!answer.isValid() || !answer.canConvert<QVariantMap>())
        return scroller;
    const QVariantMap map = answer.toMap();
    scroller.fixed = map.value(QStringLiteral("fixed")).toBool();
    const QVariantList s = map.value(QStringLiteral("s")).toList();
    if(!scroller.fixed || s.size() < ScrollerRowLength) return scroller;
    bool ok = false;
    const qint64 id = s.at(0).toLongLong(&ok);
    if(!ok || id <= 0) return scroller;
    qreal number[4];
    for(int i = 0; i < 4; i++){
        number[i] = s.at(i + 1).toDouble(&ok);
        if(!ok || !qIsFinite(number[i])) return scroller;
    }
    if(number[2] <= 0 || number[3] <= 0) return scroller;
    scroller.id = id;
    scroller.viewport = QRectF(number[0], number[1], number[2], number[3]);
    return scroller;
}

MiniMap::Fields MiniMap::ParseFields(const QVariant &answer){
    Fields fields;
    if(!answer.isValid() || !answer.canConvert<QVariantMap>()) return fields;
    const QVariantList f = answer.toMap().value(QStringLiteral("f")).toList();
    if(f.size() != 2) return fields;
    bool ok = false;
    const qint64 count = f.at(0).toLongLong(&ok);
    if(!ok || count <= 0) return fields;
    const qint64 signature = f.at(1).toLongLong(&ok);
    if(!ok || signature < 0 ||
       signature > std::numeric_limits<quint32>::max()) return fields;
    fields.held = true;
    fields.signature = static_cast<quint32>(signature);
    return fields;
}

MiniMap::Poll MiniMap::ParsePoll(const QVariant &answer){
    Poll poll;
    if(!answer.isValid() || !answer.canConvert<QVariantMap>()) return poll;
    const QVariantMap map = answer.toMap();
    bool ok = false;
    poll.pick = map.value(QStringLiteral("pick")).toLongLong(&ok);
    if(!ok) return poll;
    poll.fixed = map.value(QStringLiteral("fixed")).toBool();
    poll.fields = ParseFields(answer);
    const QVariantList s = map.value(QStringLiteral("s")).toList();
    if(s.size() >= PollScrollerRowLength){
        const qint64 id = s.at(0).toLongLong(&ok);
        qreal number[6];
        for(int i = 0; ok && i < 6; i++){
            number[i] = s.at(i + 1).toDouble(&ok);
            if(ok && !qIsFinite(number[i])) ok = false;
        }
        if(ok && id > 0 && number[2] > 0 && number[3] > 0 &&
           number[4] > 0 && number[5] > 0){
            poll.id = id;
            poll.viewport = QRectF(number[0], number[1], number[2], number[3]);
            poll.contents = QSizeF(number[4], number[5]);
        }
    }
    poll.valid = true;
    return poll;
}

void MiniMap::TakeScroller(const Scroller &scroller){
    m_Scroller = scroller;
    m_PollApplied = m_PollIssued;
    if(m_Scroller.fixed || m_Fields.held) StartPoll();
    else StopPoll();
}

void MiniMap::StartPoll(){
    if(!(m_Scroller.fixed || m_Fields.held) ||
       !m_ViewGuard || !m_View || !isVisible()) return;
    const int interval =
        m_Scroller.fixed ? ScrollerPollInterval : FieldsPollInterval;
    if(m_PollTimer.interval() != interval) m_PollTimer.setInterval(interval);
    if(!m_PollTimer.isActive()) m_PollTimer.start();
}

void MiniMap::StopPoll(){
    m_PollTimer.stop();
    m_PollApplied = m_PollIssued;
}

void MiniMap::RequestPoll(){
    if(!m_ViewGuard || !m_View) return;
    const quint64 generation = m_Generation;
    const quint64 poll = ++m_PollIssued;
    QPointer<MiniMap> self = this;
    m_View->CallWithEvaluatedJavaScriptResult
        (PollScrollerJsCode(m_Scroller.fixed), [self, generation, poll](QVariant answer){
            if(!self || self->m_Generation != generation ||
               poll <= self->m_PollApplied) return;
            self->m_PollApplied = poll;
            const Poll parsed = ParsePoll(answer);
            if(parsed.valid) self->TakePoll(parsed);
        });
}

void MiniMap::TakePoll(const Poll &poll){
    if(poll.fields.held &&
       (!m_Fields.held || poll.fields.signature != m_Fields.signature)){
        m_Fields = poll.fields;
        m_RecollectTimer.start();
    }
    if(!m_Scroller.fixed) return;
    const qint64 drawn = m_Scroller.id;
    if(!poll.fixed || poll.pick != drawn ||
       (drawn && poll.id != drawn)){
        StopPoll();
        m_RecollectTimer.stop();
        RequestBlocks();
        return;
    }
    if(!drawn) return;
    if(poll.contents != m_PageSize ||
       poll.viewport.size() != m_Scroller.viewport.size()){
        m_PageSize = poll.contents;
        m_Scroller.viewport = poll.viewport;
        Grown();
        return;
    }
    if(poll.viewport.topLeft() != m_Scroller.viewport.topLeft()){
        m_Scroller.viewport = poll.viewport;
        Scrolled();
    }
}

QRectF MiniMap::PaintedBlockRect(const Block &block, qreal conversion,
                                 qreal scale, const QPointF &offset,
                                 const QPointF &indicator){
    const qreal factor = conversion * scale;
    const QPointF corner = block.rect.topLeft() * factor +
        (block.followsViewport ? indicator : -offset);
    return QRectF(corner.x(), corner.y(),
                  block.rect.width() * factor,
                  qMax<qreal>(BlockMinimumHeight, block.rect.height() * factor));
}

qreal MiniMap::SlideOffset(qreal drawingHeight, qreal stripHeight,
                           qreal scrollRatio){
    const qreal spare = drawingHeight - stripHeight;
    if(spare <= 0) return 0.0;
    return spare * qBound<qreal>(0.0, scrollRatio, 1.0);
}

qreal MiniMap::IndicatorTravel(qreal drawingHeight, qreal stripHeight,
                               qreal indicatorHeight){
    return qMin(drawingHeight, stripHeight) - indicatorHeight;
}

qreal MiniMap::DragTravel(qreal drawingHeight, qreal stripHeight,
                          qreal indicatorHeight){
    return qMax(IndicatorTravel(drawingHeight, stripHeight, indicatorHeight),
                qMin(drawingHeight - indicatorHeight, stripHeight / 2));
}

qreal MiniMap::GrabOffset(qreal y, qreal under, qreal ratio,
                          qreal travel, qreal dragTravel){
    return dragTravel > travel ? y - ratio * dragTravel : under;
}

qreal MiniMap::JumpRatio(qreal y, qreal scale, qreal offset,
                         qreal viewportHeight, qreal contentsHeight){
    const qreal room = contentsHeight - viewportHeight;
    if(room <= 0 || scale <= 0) return 0.5;
    const qreal top = (y + offset) / scale - viewportHeight / 2;
    return qBound<qreal>(0.0, top / room, 1.0);
}

qreal MiniMap::DragRatio(qreal y, qreal grabOffset, qreal travel){
    if(travel <= 0) return 0.5;
    return qBound<qreal>(0.0, (y - grabOffset) / travel, 1.0);
}

qreal MiniMap::IndicatorHeight(qreal viewportHeight, qreal scale,
                               qreal minimum){
    return qMax<qreal>(minimum, viewportHeight * scale);
}

MiniMap::Across MiniMap::PlaceAcross(qreal contentsWidth, qreal viewportWidth,
                                     qreal viewportX, qreal stripWidth,
                                     bool whole, qreal least, qreal minimum){
    const qreal fit = stripWidth / contentsWidth;
    const qreal room = contentsWidth - viewportWidth;
    if(viewportWidth <= 0 || room * fit < least)
        return { fit, 0.0, 0.0, 0.0, stripWidth };
    Across a;
    a.room = room;
    a.scale = whole ? fit : stripWidth / viewportWidth;
    a.offset = SlideOffset(contentsWidth * a.scale, stripWidth,
                           viewportX / room);
    a.width = qMin(stripWidth, qMax(minimum, viewportWidth * a.scale));
    a.left = qBound<qreal>(0.0, viewportX * a.scale - a.offset,
                           stripWidth - a.width);
    return a;
}

bool MiniMap::Geometry(qreal *scale, QSizeF *contents,
                       QRectF *viewport) const {
    if(!m_ViewGuard || !m_View) return false;
    if(width() <= 0 || height() <= 0) return false;

    if(m_Scroller.id && !m_PageSize.isEmpty()){
        *scale = width() / m_PageSize.width();
        *contents = m_PageSize;
        *viewport = m_Scroller.viewport;
        return true;
    }

    QSizeF whole; QRectF port;
    if(!m_View->PageGeometry(&whole, &port)) return false;
    if(whole.width() <= 0 || whole.height() <= 0) return false;

    *scale = width() / whole.width();
    *contents = whole;
    *viewport = port;
    return true;
}

bool MiniMap::Place(Placement *p) const {
    if(!Geometry(&p->scale, &p->contents, &p->viewport)) return false;
    const Across across =
        PlaceAcross(p->contents.width(), p->viewport.width(),
                    p->viewport.x(), width(), m_Whole,
                    ScaleByDevice(AcrossMinimumRoom),
                    ScaleByDevice(IndicatorMinimumSize));
    p->scale = across.scale;
    p->offsetX = across.offset;
    p->roomX = across.room;
    p->indicatorLeft = across.left;
    p->indicatorWidth = across.width;
    const qreal room = p->contents.height() - p->viewport.height();
    const qreal ratio =
        room > 0 ? qBound<qreal>(0.0, p->viewport.y() / room, 1.0) : 0.0;
    p->drawingHeight = p->contents.height() * p->scale;
    p->offset = SlideOffset(p->drawingHeight, height(), ratio);
    p->indicatorTop = p->viewport.y() * p->scale - p->offset;
    p->indicatorHeight =
        IndicatorHeight(p->viewport.height(), p->scale,
                        ScaleByDevice(IndicatorMinimumSize));
    p->ratio = ratio;
    p->travel = IndicatorTravel(p->drawingHeight, height(),
                                p->indicatorHeight);
    p->dragTravel = DragTravel(p->drawingHeight, height(),
                               p->indicatorHeight);
    return true;
}

void MiniMap::paintEvent(QPaintEvent *ev){
    Q_UNUSED(ev)
    const bool timed = Application::ShowMiniMapTimings();
    QElapsedTimer clock;
    if(timed) clock.start();
    QPainter painter(this);
    painter.fillRect(rect(), Theme::Brush(Application::EnableTransparentWindow()
                                          ? Theme::MiniMapBackgroundTranslucent
                                          : Theme::MiniMapBackground));

    auto finish = [this, &painter, &clock, timed](){
        if(timed) PaintTimings(&painter);
        m_Timings.paint = timed ? clock.nsecsElapsed() / NanosecondsPerMillisecond : -1;
    };
    Placement place;
    if(!Place(&place)){
        finish();
        return;
    }
    const qreal scale = place.scale;
    const QSizeF &contents = place.contents;
    const QPointF offset(place.offsetX, place.offset);
    const QRectF window(place.indicatorLeft, place.indicatorTop,
                        place.indicatorWidth, place.indicatorHeight);
    auto outside = [this](const QRectF &r){
        return r.bottom() < 0 || r.top() > height() ||
               r.right() < 0 || r.left() > width();
    };

    if(!m_Blocks.isEmpty() && m_PageSize.width() > 0){
        const qreal k = contents.width() / m_PageSize.width();
        const QBrush text = Theme::Brush(Theme::MiniMapText);
        const QBrush control = Theme::Brush(Theme::MiniMapControl);
        const QBrush media = Theme::Brush(Theme::MiniMapMedia);
        const QBrush frame = Theme::Brush(Theme::MiniMapFrame);
        const QBrush positioned =
            Theme::Brush(Theme::MiniMapPositionedBackground);
        const QBrush code = Theme::Brush(Theme::MiniMapCode);
        const QBrush table = Theme::Brush(Theme::MiniMapTable);
        const QBrush quote = Theme::Brush(Theme::MiniMapQuote);
        const QBrush fieldEmpty = Theme::Brush(Theme::MiniMapFieldEmpty);
        const QColor outline = Theme::Color(Theme::MiniMapControl);
        const qreal bar = ScaleByDevice(QuoteBarWidth);
        const qreal outlined = ScaleByDevice(OutlineMinimumSize);
        auto paintBlock = [&](const Block &block, const QRectF &r){
            const QBrush &brush =
                block.kind == PositionedBackgroundBlock ? positioned :
                block.kind == FrameBlock ? frame :
                block.kind == MediaBlock ? media :
                block.kind == ControlBlock ? control :
                block.kind == FilledFieldBlock ? control :
                block.kind == EmptyFieldBlock ? fieldEmpty :
                block.kind == CodeBlock ? code :
                block.kind == TableBlock ? table :
                block.kind == QuoteBlock ? quote : text;
            painter.fillRect(r, brush);
            if(block.kind == QuoteBlock)
                painter.fillRect(QRectF(r.left(), r.top(),
                                        qMin(r.width(), bar), r.height()),
                                 brush);
            if(block.kind == EmptyFieldBlock &&
               r.height() >= outlined && r.width() >= outlined){
                painter.save();
                painter.setPen(QPen(outline, 1));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
                painter.restore();
            }
        };
        const qreal unit = ScaleByDevice(1.0);
        const QColor flexLine = Theme::Color(Theme::MiniMapFlex);
        const QColor gridLine = Theme::Color(Theme::MiniMapGrid);
        const QColor scrollLine = Theme::Color(Theme::MiniMapScroll);
        QColor flexItemLine = flexLine, gridTrackLine = gridLine;
        flexItemLine.setAlpha(flexLine.alpha() / 2);
        gridTrackLine.setAlpha(gridLine.alpha() / 2);
        const int stripWidth = ShownWidth();
        auto paintLayout = [&](bool followsViewport){
            if(!m_Layout) return;
            painter.save();
            painter.setBrush(Qt::NoBrush);
            foreach(const Block &block, m_Blocks){
                if(!(LayoutPartOf(block.kind) & m_Layout) ||
                   block.followsViewport != followsViewport) continue;
                const QRectF r = PaintedBlockRect(block, k, scale, offset,
                                                   window.topLeft());
                if(outside(r)) continue;
                if(!DrawsLayoutBlock(block.kind, r.size(), stripWidth, unit))
                    continue;
                painter.setPen(QPen(IsFlexBox(block.kind) ? flexLine :
                                    block.kind == GridBlock ? gridLine :
                                    block.kind == FlexItemBlock ? flexItemLine :
                                    block.kind == ScrollBlock ? scrollLine :
                                    gridTrackLine, 1,
                                    block.kind == ScrollBlock ? Qt::DashLine
                                                              : Qt::SolidLine));
                painter.drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
                const QPolygonF arrow = FlexArrow(block.kind, r, unit);
                if(!arrow.isEmpty()) painter.drawPolyline(arrow);
            }
            painter.restore();
        };
        foreach(const Block &block, m_Blocks){
            if(block.followsViewport || IsOverlay(block.kind) ||
               IsLayout(block.kind)) continue;
            const QRectF r = PaintedBlockRect(block, k, scale, offset,
                                               window.topLeft());
            if(outside(r)) continue;
            paintBlock(block, r);
        }
        paintLayout(false);

        painter.fillRect(window, Theme::Brush(Theme::MiniMapViewport));
        painter.save();
        painter.setClipRect(window);
        foreach(const Block &block, m_Blocks){
            if(!block.followsViewport || IsOverlay(block.kind) ||
               IsLayout(block.kind)) continue;
            const QRectF r = PaintedBlockRect(block, k, scale, offset,
                                               window.topLeft());
            paintBlock(block, r);
        }
        paintLayout(true);
        painter.restore();
    } else {
        painter.fillRect(window, Theme::Brush(Theme::MiniMapViewport));
    }

    painter.setPen(Theme::Pen(Theme::MiniMapViewportBorder));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(window.adjusted(0, 0, -1, -1));

    if(m_PageSize.width() > 0){
        const qreal k = contents.width() / m_PageSize.width();
        const QBrush match = Theme::Brush(Theme::MiniMapMatch);
        const QBrush error = Theme::Brush(Theme::MiniMapError);
        const QBrush fieldEmpty = Theme::Brush(Theme::MiniMapFieldEmpty);
        const QColor errorLine = Theme::Color(Theme::MiniMapError);
        const qreal least = ScaleByDevice(OverlayMinimumSize);
        const qreal outlined = ScaleByDevice(OutlineMinimumSize);
        for(int pass = 0; pass < 2; pass++)
        foreach(const Block &block, m_Blocks){
            if(!IsOverlay(block.kind) ||
               (block.kind == MatchBlock) != (pass == 1)) continue;
            QRectF r = PaintedBlockRect(block, k, scale, offset, window.topLeft());
            if(r.width() < least)
                r.adjust(-(least - r.width()) / 2, 0, (least - r.width()) / 2, 0);
            if(r.height() < least)
                r.adjust(0, -(least - r.height()) / 2, 0, (least - r.height()) / 2);
            if(outside(r)) continue;
            if(block.kind == InvalidEmptyFieldBlock &&
               r.height() >= outlined && r.width() >= outlined){
                painter.fillRect(r, fieldEmpty);
                painter.save();
                painter.setPen(QPen(errorLine, 1));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
                painter.restore();
                continue;
            }
            painter.fillRect(r, pass == 0 ? error : match);
        }
    }

    finish();
}

QList<MiniMap::TimingRow> MiniMap::TimingRows(const Timings &timings){
    auto ms = [](qreal value){
        return (value < 0 ? QStringLiteral("-") : QString::number(value, 'f', 1)) +
            QStringLiteral(" ms");
    };
    auto count = [](int value){
        return value < 0 ? QStringLiteral("-") : QString::number(value);
    };
    return QList<TimingRow>{
        { tr("Collect"), ms(timings.collect) },
        { tr("Trip"), ms(timings.trip) },
        { tr("Parse"), ms(timings.parse) },
        { tr("Paint"), ms(timings.paint) },
        { tr("Blocks"), count(timings.blocks) },
        { tr("Nodes"), count(timings.visited) },
    };
}

bool MiniMap::TimingRowsSideBySide(const QList<TimingRow> &rows,
                                   const QFontMetrics &metrics, int room){
    const int gap = metrics.horizontalAdvance(QLatin1Char(' '));
    for(const TimingRow &row : rows)
        if(metrics.horizontalAdvance(row.name) + gap +
           metrics.horizontalAdvance(row.value) > room) return false;
    return true;
}

void MiniMap::PaintTimings(QPainter *painter){
    QFont font = painter->font();
    font.setPixelSize(ScaleByDevice(TimingsFontSize));
    const int pad = ScaleByDevice(TimingsPadding);
    const int room = qMax(1, width() - 2 * pad);
    const QList<TimingRow> rows = TimingRows(m_Timings);
    const bool side = TimingRowsSideBySide(rows, QFontMetrics(font), room);
    if(!side){
        int widest = 0;
        for(const TimingRow &row : rows){
            widest = qMax(widest, QFontMetrics(font).horizontalAdvance(row.name));
            widest = qMax(widest, QFontMetrics(font).horizontalAdvance(row.value));
        }
        if(widest > room)
            font.setPixelSize(qMax(1, font.pixelSize() * room / widest));
    }
    const QFontMetrics metrics(font);
    const int lineCount = rows.size() * (side ? 1 : 2);
    const int boxHeight = metrics.lineSpacing() * lineCount + 2 * pad;
    const QRect box(0, height() - boxHeight, width(), boxHeight);
    painter->save();
    painter->setClipping(false);
    QColor under = Theme::Brush(Theme::MiniMapBackground).color();
    under.setAlpha(TimingsBoxAlpha);
    painter->fillRect(box, under);
    painter->setFont(font);
    painter->setPen(Theme::Pen(Theme::NotifierTextStrong));
    const int right = width() - pad;
    int y = box.top() + pad + metrics.ascent();
    for(const TimingRow &row : rows){
        painter->drawText(pad, y, row.name);
        if(!side) y += metrics.lineSpacing();
        painter->drawText(right - metrics.horizontalAdvance(row.value), y, row.value);
        y += metrics.lineSpacing();
    }
    painter->restore();
}

void MiniMap::ApplyRatio(qreal ratio, const QRectF &viewport,
                         const QSizeF &contents, qreal across){
    if(!m_ViewGuard || !m_View) return;
    if(m_Scroller.id){
        across *= contents.width();
        m_View->CallWithEvaluatedJavaScriptResult
            (SetScrollerJsCode(m_Scroller.id, ratio, across), [](QVariant){});
        m_PollApplied = m_PollIssued;
        const qreal room = contents.height() - viewport.height();
        if(room > 0)
            m_Scroller.viewport.moveTop(room * qBound<qreal>(0.0, ratio, 1.0));
        const qreal roomX =
            qMax<qreal>(0.0, contents.width() - viewport.width());
        if(across != 0)
            m_Scroller.viewport.moveLeft(qBound<qreal>
                (0.0, m_Scroller.viewport.x() + across, roomX));
        if(room > 0 || across != 0) Scrolled();
        return;
    }
    if(m_View->url().isEmpty() || m_View->url() == BLANK_URL){
        const qreal maxX = qMax<qreal>(0.0, contents.width() - viewport.width());
        m_View->SetScroll(QPointF(
            maxX > 0 ? qBound<qreal>(0.0, viewport.x() / maxX, 1.0) : 0.5,
            ratio));
        return;
    }
    m_View->CallWithEvaluatedJavaScriptResult
        (SetDocumentJsCode(ratio, across), [](QVariant){});
}

qreal MiniMap::AcrossStep(qreal x, qreal room){
    if(!m_Across){
        if(room <= 0 || qAbs(x - m_AcrossX) < ScaleByDevice(AcrossPlay))
            return 0.0;
        m_Across = true;
        m_AcrossX = x;
        return 0.0;
    }
    const qreal step = x - m_AcrossX;
    m_AcrossX = x;
    return room > 0 ? step : 0.0;
}

void MiniMap::mousePressEvent(QMouseEvent *ev){
    if(ev->button() == Qt::LeftButton && OnGrip(ev->position())){
        m_Resizing = true;
        m_ResizeOrigin = mapToGlobal(ev->position()).x();
        m_ResizeFrom = ShownWidth();
        ev->setAccepted(true);
        return;
    }
    if(ev->button() == Qt::LeftButton){
        Placement place;
        if(Place(&place)){
            const qreal top = place.indicatorTop;
            const qreal y = ev->pos().y();
            m_Dragging = true;
            m_Across = false;
            m_AcrossX = ev->position().x();
            if(y >= top && y < top + place.indicatorHeight){
                m_GrabOffset = GrabOffset(y, y - top, place.ratio,
                                          place.travel, place.dragTravel);
            } else {
                const qreal jump = JumpRatio(y, place.scale, place.offset,
                                             place.viewport.height(),
                                             place.contents.height());
                ApplyRatio(jump, place.viewport, place.contents, 0.0);
                m_GrabOffset = GrabOffset(y, place.indicatorHeight / 2, jump,
                                          place.travel, place.dragTravel);
            }
        }
        ev->setAccepted(true);
        return;
    }
    QWidget::mousePressEvent(ev);
}

void MiniMap::mouseMoveEvent(QMouseEvent *ev){

    if((m_Dragging || m_Resizing) && !(ev->buttons() & Qt::LeftButton)) EndDrag();

    if(m_Resizing){
        SetStripWidth(ResizedWidth(mapToGlobal(ev->position()).x()));
        ev->setAccepted(true);
        return;
    }
    if(!m_Dragging){
        if(OnGrip(ev->position())) setCursor(Qt::SizeHorCursor);
        else unsetCursor();
    }

    if(m_Dragging){
        Placement place;
        if(Place(&place)){
            const qreal across =
                AcrossStep(ev->position().x(), place.roomX) /
                (place.scale * place.contents.width());
            ApplyRatio(DragRatio(ev->pos().y(), m_GrabOffset,
                                 place.dragTravel),
                       place.viewport, place.contents, across);
        }
        ev->setAccepted(true);
        return;
    }
    QWidget::mouseMoveEvent(ev);
}

void MiniMap::mouseReleaseEvent(QMouseEvent *ev){
    EndDrag();
    QWidget::mouseReleaseEvent(ev);
}

void MiniMap::mouseDoubleClickEvent(QMouseEvent *ev){
    if(ev->button() == Qt::LeftButton && OnGrip(ev->position())){
        EndDrag();
        SetStripWidth(ClampWidth(MINIMAP_WIDTH, Room()));
        ev->setAccepted(true);
        return;
    }
    QWidget::mouseDoubleClickEvent(ev);
}

void MiniMap::wheelEvent(QWheelEvent *ev){
    QWidget *widget = qobject_cast<QWidget*>(m_ViewGuard.data());
    if(widget && m_View){
        const QPointF pos(widget->width() / 2.0, widget->height() / 2.0);
        QWheelEvent turned(pos, widget->mapToGlobal(pos),
                           ev->pixelDelta(), ev->angleDelta(),
                           ev->buttons(), ev->modifiers(), ev->phase(),
                           ev->inverted(), ev->source(),
                           ev->pointingDevice());
        turned.setTimestamp(ev->timestamp());
        m_View->WheelEvent(&turned);
    }
    ev->setAccepted(true);
}

void MiniMap::contextMenuEvent(QContextMenuEvent *ev){
    ev->setAccepted(true);
    if(ev->reason() == QContextMenuEvent::Mouse &&
       View::TakeRightButtonConsumed())
        return;
    if(!m_TreeBank) return;
    QMenu *menu = new QMenu(m_TreeBank);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    m_TreeBank->GetMainWindow()->AddDisplayMenuActions(menu);
    m_TreeBank->ShowKeys(menu);
    menu->addSeparator();
    AddLayoutActions(menu);
    menu->addSeparator();
    AddWholeAction(menu);
    menu->popup(ev->globalPos());
}

void MiniMap::AddLayoutActions(QMenu *menu){
    QPointer<MiniMap> self = this;
    auto part = [&](const QString &text, int bits){
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked((m_Layout & bits) == bits);
        connect(action, &QAction::triggered, menu, [self, bits](){
            if(!self) return;
            self->SetLayout(bits != LayoutAll ? self->m_Layout ^ bits :
                            self->m_Layout == LayoutAll ? 0 : LayoutAll);
        });
    };
    part(tr("Flex boxes"), LayoutFlex);
    part(tr("Grids"), LayoutGrid);
    part(tr("Scroll areas"), LayoutScroll);
    part(tr("All layout"), LayoutAll);
}

void MiniMap::AddWholeAction(QMenu *menu){
    QPointer<MiniMap> self = this;
    QAction *action = menu->addAction(tr("Whole page width"));
    action->setCheckable(true);
    action->setChecked(m_Whole);
    connect(action, &QAction::triggered, menu, [self](bool checked){
        if(self) self->SetWhole(checked);
    });
}

void MiniMap::hideEvent(QHideEvent *ev){
    EndDrag();
    StopPoll();
    QWidget::hideEvent(ev);
}

void MiniMap::showEvent(QShowEvent *ev){
    QWidget::showEvent(ev);
    StartPoll();
}
