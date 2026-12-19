#include "switch.hpp"
#include "const.hpp"
#include "theme.hpp"

#include "treebar.hpp"

#include "treebank.hpp"
#include "directorypage.hpp"
#include "gadgets.hpp"
#include "nodepreview.hpp"
#include "plaintooltip.hpp"
#include "webengineview.hpp"
#include "menuschema.hpp"
#include "actiontext.hpp"
#include "receiver.hpp"
#include "view.hpp"
#include "menuiconrow.hpp"
#include "application.hpp"

#include <QScopeGuard>
#include <QPainter>
#include <QFontMetricsF>
#include <QGraphicsScene>
#include <QGraphicsObject>
#include <QPropertyAnimation>
#include <QWidgetAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QCheckBox>
#include <QStyle>
#include <QStyleOptionToolBar>
#include <QUrl>
#include <QCursor>
#include <QClipboard>

#include <math.h>

#define DELETED_NODE_LAYER 5.0
#define UNFOLDING_NODE_LAYER 7.0
#define NORMAL_NODE_LAYER 10.0
#define BORDER_LINE_LAYER 15.0
#define FOCUSED_NODE_LAYER 20.0
#define DRAGGING_NODE_LAYER 30.0
#define FRINGE_BUTTON_LAYER 40.0

#define FRINGE_BUTTON_SIZE 19

#define SCROLL_INDICATOR_SIZE 35

#define TREEBAR_HORIZONTAL_DEFAULT_WIDTH 300
#define TREEBAR_VERTICAL_DEFAULT_HEIGHT 500

#define TREEBAR_HORIZONTAL_NODE_DEFAULT_WIDTH 150
#define TREEBAR_HORIZONTAL_NODE_DEFAULT_HEIGHT 28

#define TREEBAR_HORIZONTAL_NODE_MAXIMUM_HEIGHT 135
#define TREEBAR_HORIZONTAL_NODE_MINIMUM_WIDTH 50
#define TREEBAR_HORIZONTAL_NODE_MAXIMUM_WIDTH 300

#define TREEBAR_VERTICAL_NODE_DEFAULT_WIDTH 250
#define TREEBAR_VERTICAL_NODE_DEFAULT_HEIGHT 28

#define TREEBAR_VERTICAL_NODE_MINIMUM_WIDTH 70
#define TREEBAR_VERTICAL_NODE_MAXIMUM_HEIGHT 135

#define TREEBAR_LAYER_GAP 3
#define TREEBAR_GRIP_THICKNESS 4
#define TREEBAR_VIEW_END_SLACK 12

bool TreeBar::m_EnableFrameRate    = false;
bool TreeBar::m_EnableAnimation    = false;
bool TreeBar::m_EnableCloseButton  = false;
bool TreeBar::m_EnableCloneButton  = false;
bool TreeBar::m_ScrollToSwitchNode = false;
bool TreeBar::m_WheelClickToClose  = false;

namespace {

    template <class T>
    bool Cramp(T &value, const T min, const T max){
        if(max < min) return false;
        if(value > max) value = max;
        if(value < min) value = min;
        return true;
    }

    bool IsClick(QGraphicsSceneMouseEvent *ev){
        return (ev->buttonDownScreenPos(ev->button()) - ev->screenPos()).manhattanLength() < 4;
    }

    int NestToOffset(int nest){
        return static_cast<int>(32.0 * (1.0 - pow(0.5, nest)) + nest * 2);
    }

    void SetFade(QLinearGradient &gradient, Theme::Role role){
        gradient.setColorAt(static_cast<qreal>(0),   Theme::Color(role));
        gradient.setColorAt(static_cast<qreal>(0.5), Theme::Color(role));
        gradient.setColorAt(static_cast<qreal>(1),   Theme::Color(role, 0));
    }

    class ResizeGrip : public QWidget {
    public:
        ResizeGrip(QWidget *parent = nullptr)
            : QWidget(parent)
        {
        }
    protected:
        void paintEvent(QPaintEvent *ev) override {
            Q_UNUSED(ev)
            QPainter painter(this);
            painter.setPen(Qt::NoPen);
            painter.setBrush(Theme::Brush(Theme::BarBackgroundGhost));
            painter.drawRect(-1, -1, width()+1, height()+1);
        }
        void enterEvent(QEnterEvent *ev) override
        {
            QWidget::enterEvent(ev);
            TreeBar *bar = static_cast<TreeBar*>(parentWidget());
            switch(bar->orientation()){
            case Qt::Horizontal: setCursor(Qt::SizeVerCursor); break;
            case Qt::Vertical:   setCursor(Qt::SizeHorCursor); break;
            }
        }
        void leaveEvent(QEvent *ev) override {
            QWidget::leaveEvent(ev);
            setCursor(Qt::ArrowCursor);
        }
        void mouseMoveEvent(QMouseEvent *ev) override {
            QWidget::mouseMoveEvent(ev);

            TreeBar *bar = static_cast<TreeBar*>(parentWidget());
            MainWindow *win = static_cast<MainWindow*>(bar->parentWidget());

            int width  = bar->width();
            int height = bar->height();

            switch(win->toolBarArea(bar)){
            case Qt::TopToolBarArea:    height =          mapToParent(ev->pos()).y(); break;
            case Qt::BottomToolBarArea: height = height - mapToParent(ev->pos()).y(); break;
            case Qt::LeftToolBarArea:   width  =          mapToParent(ev->pos()).x(); break;
            case Qt::RightToolBarArea:  width  = width  - mapToParent(ev->pos()).x(); break;
            default: break;
            }
            switch(bar->orientation()){
            case Qt::Horizontal:
                Cramp(height, bar->MinHeight(), bar->MaxHeight());
                setCursor(Qt::SizeVerCursor);
                break;
            case Qt::Vertical:
                Cramp(width, bar->MinWidth(), bar->MaxWidth());
                setCursor(Qt::SizeHorCursor);
                break;
            }
            bar->resize(width, height);
            bar->Adjust();
        }
        void mouseDoubleClickEvent(QMouseEvent *ev) override {
            QWidget::mouseDoubleClickEvent(ev);

            TreeBar *bar = static_cast<TreeBar*>(parentWidget());

            switch(bar->orientation()){

            case Qt::Horizontal:
                if(bar->height() == bar->MinHeight())
                    bar->resize(bar->width(), bar->MaxHeight());
                else
                    bar->resize(bar->width(), bar->MinHeight());
                break;
            case Qt::Vertical:
                if(bar->width() == bar->MinWidth())
                    bar->resize(bar->MaxWidth(), bar->height());
                else
                    bar->resize(bar->MinWidth(), bar->height());
                break;
            }
            bar->Adjust();
        }
    };

    class GraphicsButton : public QGraphicsItem {
    public:
        GraphicsButton(TreeBank *tb, TreeBar *bar, QGraphicsItem *parent = nullptr)
            : QGraphicsItem(parent)
        {
            m_TreeBank = tb;
            m_TreeBar = bar;
            m_ButtonState = NotHovered;
            setZValue(FRINGE_BUTTON_LAYER);
            setAcceptHoverEvents(true);
        }

        enum ButtonState {
            NotHovered,
            Hovered,
            Pressed,
        } m_ButtonState;

        void SetButtonState(ButtonState state){
            if(m_ButtonState != state){
                m_ButtonState = state;
                update();
            }
        }

    protected:
        QRect Centred(const QSize &size) const {
            const QPointF centre = boundingRect().center();
            return QRect(qRound(centre.x() - size.width() / 2.0),
                         qRound(centre.y() - size.height() / 2.0),
                         size.width(), size.height());
        }

        void PaintFringe(QPainter *painter) const {
            if(Application::EnableTransparentWindow()){
                QPainter::CompositionMode mode = painter->compositionMode();
                painter->setCompositionMode(QPainter::CompositionMode_Clear);
                painter->fillRect(boundingRect(), Qt::BrushStyle::SolidPattern);
                painter->setCompositionMode(mode);

                painter->setBrush(Theme::Brush(Theme::BarBackgroundTranslucent));
            } else {
                painter->setBrush(Theme::Brush(Theme::BarBackground));
            }
            painter->setPen(Qt::NoPen);
            painter->drawRect(boundingRect());

            if(m_ButtonState == Hovered || m_ButtonState == Pressed){
                painter->setBrush(Theme::Brush(m_ButtonState == Hovered
                                               ? Theme::BarButtonHovered
                                               : Theme::BarButtonPressed));
                painter->setPen(Qt::NoPen);
                painter->setRenderHint(QPainter::Antialiasing, true);
                const int chip = m_TreeBar->ScaleByDevice(13);
                painter->drawRoundedRect(Centred(QSize(chip, chip)),
                                         MARKER_CORNER_RADIUS, MARKER_CORNER_RADIUS);
            }
        }

        virtual void mousePressEvent(QGraphicsSceneMouseEvent *ev) override {
            Q_UNUSED(ev)
            SetButtonState(Pressed);
        }
        virtual void mouseReleaseEvent(QGraphicsSceneMouseEvent *ev) override {
            if(boundingRect().contains(ev->pos()))
                SetButtonState(Hovered);
            else SetButtonState(NotHovered);
        }
        virtual void mouseMoveEvent(QGraphicsSceneMouseEvent *ev) override {
            QGraphicsItem::mouseMoveEvent(ev);
            SetButtonState(Hovered);
        }
        virtual void hoverEnterEvent(QGraphicsSceneHoverEvent *ev) override {
            QGraphicsItem::hoverEnterEvent(ev);
            SetButtonState(Hovered);
        }
        virtual void hoverLeaveEvent(QGraphicsSceneHoverEvent *ev) override {
            QGraphicsItem::hoverLeaveEvent(ev);
            SetButtonState(NotHovered);
        }
        virtual void hoverMoveEvent(QGraphicsSceneHoverEvent *ev) override {
            QGraphicsItem::hoverMoveEvent(ev);
            SetButtonState(Hovered);
        }

        TreeBank *m_TreeBank;
        TreeBar *m_TreeBar;
    };

    class TableButton : public GraphicsButton {
    public:
        TableButton(TreeBank *tb, TreeBar *bar, QGraphicsItem *parent = nullptr)
            : GraphicsButton(tb, bar, parent)
        {
        }
        QRectF boundingRect() const override {
            QRectF rect = scene()->sceneRect();
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal: rect.setWidth(m_TreeBar->ScaleByDevice(17));  break;
            case Qt::Vertical:   rect.setHeight(m_TreeBar->ScaleByDevice(17)); break;
            }
            return rect;
        }

        void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
            Q_UNUSED(option) Q_UNUSED(widget)

            painter->save();

            PaintFringe(painter);

            const QPixmap &table = Theme::Pixmap(QStringLiteral(":/resources/treebar/table.png"),
                                       Theme::BarIcon);
            const QRectF bound = boundingRect();
            const bool horizontal = m_TreeBar->orientation() == Qt::Horizontal;
            const QRect icon = Centred(table.size());

            const bool showRate = m_TreeBar->EnableFrameRate();
            bool drawIcon = true;
            QString rate;
            QRectF rateRect;
            int rateAlign = Qt::AlignVCenter;

            if(showRate){
                rate = QStringLiteral("%1fps").arg(m_TreeBar->CurrentFrameRate());

                const qreal head  = horizontal ? icon.top() - bound.top() : icon.left() - bound.left();
                const qreal tail  = horizontal ? bound.bottom() - icon.bottom() : bound.right() - icon.right();
                const qreal along = horizontal ? bound.height() : bound.width();
                const qreal across = horizontal ? bound.width() : bound.height();

                qreal begin = 0.0;
                qreal room = along;
                if(QFontMetricsF(painter->font()).horizontalAdvance(rate) <= qMax(head, tail)){
                    if(head >= tail){
                        room = head;
                        rateAlign |= Qt::AlignLeft;
                    } else {
                        begin = along - tail;
                        room = tail;
                        rateAlign |= Qt::AlignRight;
                    }
                } else {
                    drawIcon = false;
                    rateAlign |= Qt::AlignHCenter;
                }
                rateRect = horizontal
                    ? QRectF(bound.top() + begin, -bound.right(), room, across)
                    : QRectF(bound.left() + begin, bound.top(), room, across);
            }

            if(drawIcon)
                painter->drawPixmap(icon, table, QRect(QPoint(), table.size()));

            if(showRate){
                painter->setPen(Theme::Pen(Theme::BarTitleText));
                if(horizontal) painter->rotate(90);
                painter->drawText(rateRect, rateAlign, rate);
            }

            painter->restore();
        }

    protected:
        void mouseReleaseEvent(QGraphicsSceneMouseEvent *ev) override {
            GraphicsButton::mouseReleaseEvent(ev);
            if(!IsClick(ev)) return;

            if(ev->button() == Qt::LeftButton){
                Gadgets *g = m_TreeBank->GetGadgets();
                if(g && g->IsActive()) g->Deactivate();
                else m_TreeBank->DisplayViewTree();
            } else if(ev->button() == Qt::RightButton){
                QMenu *menu = m_TreeBar->TreeBarMenu();
                menu->exec(ev->screenPos());
                delete menu;
            }
        }
    };

    class PlusButton : public GraphicsButton {
    public:
        PlusButton(TreeBank *tb, TreeBar *bar, QGraphicsItem *parent = nullptr)
            : GraphicsButton(tb, bar, parent)
        {
        }
        QRectF boundingRect() const override {
            QRectF rect = parentItem()->boundingRect();
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal: rect.setLeft(rect.right() - m_TreeBar->ScaleByDevice(17)); break;
            case Qt::Vertical:   rect.setTop(rect.bottom() - m_TreeBar->ScaleByDevice(17)); break;
            }
            return rect;
        }

        void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
            Q_UNUSED(option) Q_UNUSED(widget)

            painter->save();

            PaintFringe(painter);

            const QPixmap &plus = Theme::Pixmap(QStringLiteral(":/resources/treebar/plus.png"),
                                      Theme::BarIcon);
            painter->drawPixmap(Centred(plus.size()), plus, QRect(QPoint(), plus.size()));

            painter->restore();
        }
    protected:
        void mouseReleaseEvent(QGraphicsSceneMouseEvent *ev) override {
            GraphicsButton::mouseReleaseEvent(ev);
            if(!IsClick(ev)) return;

            if(ev->button() == Qt::LeftButton){
                static_cast<LayerItem*>(parentItem())->NewViewNode();
                return;
            }
            if(ev->button() != Qt::RightButton) return;
            QMenu *menu = m_TreeBar->TreeBarMenu();
            if(!menu) return;
            menu->exec(ev->screenPos());
            delete menu;
        }
    };

    class ScrollButton : public GraphicsButton {
    public:
        enum Direction { Prev, Next };

        ScrollButton(TreeBank *tb, TreeBar *bar, Direction direction, QGraphicsItem *parent = nullptr)
            : GraphicsButton(tb, bar, parent)
            , m_Direction(direction)
        {
            SetFade(m_Gradient,        Theme::BarScrollFade);
            SetFade(m_HoveredGradient, Theme::BarScrollFadeHovered);
            SetFade(m_PressedGradient, Theme::BarScrollFadePressed);
        }

        LayerItem *Layer() const {
            return static_cast<LayerItem*>(parentItem());
        }

        QRectF boundingRect() const override {
            QRectF rect = parentItem()->boundingRect();
            const int length = m_TreeBar->ScaleByDevice(15);
            const int fringe = m_TreeBar->ScaleByDevice(17);
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal:
                rect.setLeft(m_Direction == Prev ? fringe : rect.right() - length - fringe);
                rect.setWidth(length);
                break;
            case Qt::Vertical:
                rect.setTop(m_Direction == Prev ? fringe : rect.bottom() - length - fringe);
                rect.setHeight(length);
                break;
            }
            return rect;
        }

        void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
            Q_UNUSED(option) Q_UNUSED(widget)
            SetFade(m_Gradient,        Theme::BarScrollFade);
            SetFade(m_HoveredGradient, Theme::BarScrollFadeHovered);
            SetFade(m_PressedGradient, Theme::BarScrollFadePressed);

            const QRectF bound = boundingRect();
            const bool horizontal = m_TreeBar->orientation() == Qt::Horizontal;

            QPointF outer, inner;
            if(horizontal){
                outer = QPointF(m_Direction == Prev ? bound.left() : bound.right(), 0);
                inner = QPointF(m_Direction == Prev ? bound.right() : bound.left(), 0);
            } else {
                outer = QPointF(0, m_Direction == Prev ? bound.top() : bound.bottom());
                inner = QPointF(0, m_Direction == Prev ? bound.bottom() : bound.top());
            }

            painter->setPen(Qt::NoPen);
            m_Gradient.setStart(outer);
            m_Gradient.setFinalStop(inner);
            if(Application::EnableTransparentWindow()){
                QPainter::CompositionMode mode = painter->compositionMode();
                painter->setCompositionMode(QPainter::CompositionMode_DestinationOut);
                painter->setBrush(QBrush(m_Gradient));
                painter->drawRect(bound);
                painter->setCompositionMode(mode);

                SetFade(m_TranslucentGradient, Theme::BarBackgroundTranslucent);
                m_TranslucentGradient.setStart(outer);
                m_TranslucentGradient.setFinalStop(inner);
                painter->setBrush(QBrush(m_TranslucentGradient));
                painter->drawRect(bound);
            } else {
                painter->setBrush(QBrush(m_Gradient));
                painter->drawRect(bound);
            }
            SetFGBrush(painter, outer, inner);

            const int across = m_TreeBar->ScaleByDevice(13);
            const QRect chip = Centred(horizontal
                                       ? QSize(bound.toRect().width(), across)
                                       : QSize(across, bound.toRect().height()));
            painter->drawRect(chip);

            const QString path = horizontal
                ? (m_Direction == Prev ? QStringLiteral(":/resources/treebar/left.png")
                                       : QStringLiteral(":/resources/treebar/right.png"))
                : (m_Direction == Prev ? QStringLiteral(":/resources/treebar/up.png")
                                       : QStringLiteral(":/resources/treebar/down.png"));
            const QPixmap &arrow = Theme::Pixmap(path, Theme::BarIcon);
            painter->drawPixmap(Centred(arrow.size()), arrow, QRect(QPoint(), arrow.size()));
        }

    protected:
        void mousePressEvent(QGraphicsSceneMouseEvent *ev) override {
            GraphicsButton::mousePressEvent(ev);
            if(m_Direction == Prev) Layer()->StartScrollUpTimer();
            else                    Layer()->StartScrollDownTimer();
        }
        void mouseReleaseEvent(QGraphicsSceneMouseEvent *ev) override {
            GraphicsButton::mouseReleaseEvent(ev);
            const qreal step = m_TreeBar->orientation() == Qt::Horizontal
                ? m_TreeBar->GetHorizontalNodeWidth()
                : m_TreeBar->GetVerticalNodeHeight() * 3.0;
            Layer()->AutoScrollStopOrScroll(m_Direction == Prev ? -step : step);
        }

    private:
        void SetFGBrush(QPainter *painter, QPointF start, QPointF stop){
            QLinearGradient *gradient = nullptr;
            switch(m_ButtonState){
            case NotHovered: painter->setBrush(Qt::NoBrush); return;
            case Hovered:    gradient = &m_HoveredGradient; break;
            case Pressed:    gradient = &m_PressedGradient; break;
            }
            gradient->setStart(start);
            gradient->setFinalStop(stop);
            painter->setBrush(QBrush(*gradient));
        }

        const Direction m_Direction;
        QLinearGradient m_Gradient;
        QLinearGradient m_TranslucentGradient;
        QLinearGradient m_HoveredGradient;
        QLinearGradient m_PressedGradient;
    };

    class LayerScroller : public GraphicsButton {
    public:
        LayerScroller(TreeBank *tb, TreeBar *bar, QGraphicsItem *parent = nullptr)
            : GraphicsButton(tb, bar, parent)
        {
            setZValue(FRINGE_BUTTON_LAYER);
        }

        QRectF boundingRect() const override {
            const LayerItem *layer = static_cast<LayerItem*>(parentItem());
            const qreal cur = layer->GetScroll();
            const qreal min = layer->MinScroll();
            const qreal max = layer->MaxScroll();
            if(max <= min) return QRectF();

            QRectF rect = layer->boundingRect();
            qreal rate = qBound(0.0, (cur - min) / (max - min), 1.0);

            const qreal fringe    = m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE);
            const qreal indicator = m_TreeBar->ScaleByDevice(SCROLL_INDICATOR_SIZE);

            switch(m_TreeBar->orientation()){
            case Qt::Horizontal:
                if(m_ButtonState == NotHovered)
                    rect.setTop(rect.bottom() - m_TreeBar->ScaleByDevice(8));
                else rect.setTop(rect.bottom() - m_TreeBar->ScaleByDevice(10));
                rect.setBottom(rect.bottom() - 1);

                rect.setLeft((rect.width()
                              - fringe * 2.0 - indicator) * rate
                             + fringe - 1);
                rect.setWidth(indicator);
                break;
            case Qt::Vertical:
                int width = m_TreeBar->GetVerticalNodeWidth();
                if(m_ButtonState == NotHovered)
                    rect.setLeft(width - m_TreeBar->ScaleByDevice(8));
                else rect.setLeft(width - m_TreeBar->ScaleByDevice(10));
                rect.setRight(width + 2);

                rect.setTop((rect.height()
                             - fringe * 2.0 - indicator) * rate
                            + fringe - 1);
                rect.setHeight(indicator);
                break;
            }
            return rect;
        }

        void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
            Q_UNUSED(option) Q_UNUSED(widget)
            const QRectF rect = boundingRect();
            if(!rect.isValid()) return;
            const qreal thickness = m_TreeBar->ScaleByDevice(m_ButtonState == NotHovered ? 5 : 7);
            const qreal gap = m_TreeBar->ScaleByDevice(2);
            const QRectF thumb = m_TreeBar->orientation() == Qt::Horizontal
                ? QRectF(rect.left(), rect.bottom() - gap - thickness, rect.width(), thickness)
                : QRectF(m_TreeBar->GetVerticalNodeWidth() - gap - thickness, rect.top(), thickness, rect.height());
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            QPen rim = Theme::Pen(Theme::BarScrollThumbRim);
            rim.setWidthF(1.0);
            painter->setPen(rim);
            painter->setBrush(Theme::Brush(m_ButtonState == NotHovered ? Theme::BarScrollThumb
                                                                       : Theme::BarScrollThumbActive));
            painter->drawRoundedRect(thumb, thickness / 2.0, thickness / 2.0);
            painter->restore();
        }
    protected:
        void mouseMoveEvent(QGraphicsSceneMouseEvent *ev) override {
            GraphicsButton::mouseMoveEvent(ev);
            LayerItem *layer = static_cast<LayerItem*>(parentItem());
            const qreal min = layer->MinScroll();
            const qreal max = layer->MaxScroll();
            if(max <= min) return;
            const qreal fringe    = m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE);
            const qreal indicator = m_TreeBar->ScaleByDevice(SCROLL_INDICATOR_SIZE);
            qreal rate;
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal:
                rate = (ev->scenePos().x() - fringe - m_TreeBar->ScaleByDevice(10)) /
                    (layer->boundingRect().width() - fringe * 2.0 - indicator);
                break;
            case Qt::Vertical:
                rate = (ev->scenePos().y() - fringe - m_TreeBar->ScaleByDevice(10)) /
                    (layer->boundingRect().height() - fringe * 2.0 - indicator);
                break;
            }
            layer->SetScroll(min + (max - min) * rate);
            layer->ResetTargetScroll();
        }
        void hoverLeaveEvent(QGraphicsSceneHoverEvent *ev) override {
            QRectF rect = boundingRect();
            GraphicsButton::hoverLeaveEvent(ev);
            scene()->update(rect);
        }
    };

    class InsertPosition : public QGraphicsItem {
    public:
        InsertPosition(TreeBar *bar, QGraphicsItem *parent = nullptr)
            : QGraphicsItem(parent)
        {
            setZValue(DRAGGING_NODE_LAYER);
            m_TreeBar = bar;
            m_Target = nullptr;
            m_Where = NoWhere;
        }

        enum Where {
            NoWhere,
            LeftOfTarget,
            RightOfTarget,
        } m_Where;

        void SetTarget(NodeItem *item, Where where = NoWhere){
            if(m_TreeBar->orientation() == Qt::Horizontal && item != m_Target){
                if(m_Target) m_Target->SetHoveredWithItem(false);
                if(item) item->SetHoveredWithItem(true);
            }
            QRectF rect = boundingRect();
            m_Target = item;
            m_Where = where;
            if(rect != boundingRect()){
                scene()->update(rect);
                scene()->update(boundingRect());
            }
        }
        NodeItem *GetTarget(){
            return m_Target;
        }
        Where GetWhere(){
            return m_Where;
        }

        QRectF boundingRect() const override {
            if(!m_Target || m_Where == NoWhere) return QRectF();
            QRectF rect = m_Target->boundingRect();
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal:
                if(m_Where == LeftOfTarget)
                    rect.moveRight(rect.center().x());
                else rect.moveLeft(rect.center().x());
                break;
            case Qt::Vertical:
                if(m_Where == LeftOfTarget)
                    rect.moveBottom(rect.center().y());
                else rect.moveTop(rect.center().y());
                break;
            }
            return rect;
        }
        void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
            Q_UNUSED(option) Q_UNUSED(widget)
            if(!m_Target) return;
            painter->setBrush(Theme::Brush(Theme::BarInsertMarker));
            painter->setPen(Qt::NoPen);
            painter->drawRect(boundingRect());
        }
    private:
        TreeBar *m_TreeBar;
        NodeItem *m_Target;
    };
}

TreeBar::TreeBar(TreeBank *tb, QWidget *parent)
    : QToolBar(tr("TreeBar"), parent)
{
    m_TreeBank = tb;
    m_Scene = new QGraphicsScene(this);
    m_Scene->setSceneRect(QRect(0, 0, width(), height()));
    m_View = new GraphicsView(m_Scene, this);
    m_View->setFrameShape(QGraphicsView::NoFrame);
    m_View->setAcceptDrops(true);
    m_ResizeGrip = new ResizeGrip(this);
    m_OverrideSize = QSize();
    m_LayerList = QList<LayerItem*>();
    m_Frame = 0;
    m_FrameRateTimerId = 0;
    m_CurrentFrameRate = 0;
    m_RepaintTimer.setSingleShot(true);
    m_RepaintTimer.setInterval(0);
    connect(&m_RepaintTimer, &QTimer::timeout, this, [this](){ m_Scene->update();});
    m_HorizontalNodeWidth = 0;
    m_HorizontalNodeHeight = 0;
    m_VerticalNodeHeight = 0;
    m_VerticalNodeWidth = 0;
    m_LastAction = None;
    m_TabWindow = nullptr;
    m_HotSpot = QPoint();

    addWidget(m_View);
    setObjectName(QStringLiteral("TreeBar"));
    setContextMenuPolicy(Qt::PreventContextMenu);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    setAcceptDrops(true);
    setMouseTracking(true);

    if(Application::EnableTransparentWindow()){
        m_View->setStyleSheet("QGraphicsView{ background: transparent}");
        setAttribute(Qt::WA_TranslucentBackground);
    }
    ApplyTheme();
}

TreeBar::~TreeBar(){}

void TreeBar::ApplyTheme(){
    m_View->setBackgroundBrush(Application::EnableTransparentWindow()
                               ? QBrush(Qt::transparent)
                               : Theme::Brush(Theme::BarBackground));
    foreach(LayerItem *layer, m_LayerList) layer->ApplyTheme();
    if(m_Scene) m_Scene->update();
    m_View->update();
    update();
}

void TreeBar::Initialize(){
    LoadSettings();
}

void TreeBar::LoadSettings(){
    Settings &s = Application::GlobalSettings();

    m_EnableFrameRate     = s.value(QStringLiteral("treebar/@EnableFrameRate"),    false).value<bool>();
    m_EnableAnimation     = s.value(QStringLiteral("treebar/@EnableAnimation"),    true ).value<bool>();
    m_EnableCloseButton   = s.value(QStringLiteral("treebar/@EnableCloseButton"),  true ).value<bool>();
    m_EnableCloneButton   = s.value(QStringLiteral("treebar/@EnableCloneButton"),  true ).value<bool>();
    m_ScrollToSwitchNode  = s.value(QStringLiteral("treebar/@ScrollToSwitchNode"), false).value<bool>();
    m_WheelClickToClose   = s.value(QStringLiteral("treebar/@WheelClickToClose"),  true ).value<bool>();

    for(MainWindow *win : Application::GetMainWindows().values()){
        if(TreeBar *bar = win->GetTreeBar()) bar->SyncFrameRateTimer();
    }
    TreeBank::TabsLookChanged();
}

void TreeBar::SaveSettings(){
    Settings &s = Application::GlobalSettings();

    s.setValue(QStringLiteral("treebar/@EnableAnimation"),     m_EnableAnimation);
    s.setValue(QStringLiteral("treebar/@EnableCloseButton"),   m_EnableCloseButton);
    s.setValue(QStringLiteral("treebar/@EnableCloneButton"),   m_EnableCloneButton);
    s.setValue(QStringLiteral("treebar/@ScrollToSwitchNode"),  m_ScrollToSwitchNode);
    s.setValue(QStringLiteral("treebar/@WheelClickToClose"),   m_WheelClickToClose);
}

bool TreeBar::EnableFrameRate(){
    return m_EnableFrameRate;
}

bool TreeBar::EnableAnimation(){
    return m_EnableAnimation;
}

bool TreeBar::EnableCloseButton(){
    return m_EnableCloseButton;
}

bool TreeBar::EnableCloneButton(){
    return m_EnableCloneButton;
}

bool TreeBar::ScrollToSwitchNode(){
    return m_ScrollToSwitchNode;
}

bool TreeBar::WheelClickToClose(){
    return m_WheelClickToClose;
}

void TreeBar::ToggleEnableAnimation(){
    m_EnableAnimation = !m_EnableAnimation;
}

void TreeBar::ToggleEnableCloseButton(){
    m_EnableCloseButton = !m_EnableCloseButton;
    TreeBank::TabsLookChanged();
}

void TreeBar::ToggleEnableCloneButton(){
    m_EnableCloneButton = !m_EnableCloneButton;
    TreeBank::TabsLookChanged();
}

void TreeBar::SetHorizontalNodeWidth(int width){
    m_HorizontalNodeWidth = width;
    CollectNodes();
}

void TreeBar::SetVerticalNodeHeight(int height){
    m_VerticalNodeHeight = height;
    CollectNodes();
}

int TreeBar::GetHorizontalNodeWidth() const {
    return m_HorizontalNodeWidth;
}

int TreeBar::GetHorizontalNodeHeight() const {
    if(orientation() == Qt::Horizontal && m_LayerList.length())
        return (height() - ScaleByDevice(TREEBAR_GRIP_THICKNESS)) / m_LayerList.length()
            - ScaleByDevice(TREEBAR_LAYER_GAP);
    return 0;
}

int TreeBar::GetVerticalNodeHeight() const {
    return m_VerticalNodeHeight;
}

int TreeBar::GetVerticalNodeWidth() const {
    if(orientation() == Qt::Vertical && m_LayerList.length())
        return width() - ScaleByDevice(TREEBAR_LAYER_GAP) - ScaleByDevice(TREEBAR_GRIP_THICKNESS);
    return 0;
}

int TreeBar::MaxWidth() const {
    return parentWidget()->width();
}

int TreeBar::MinWidth() const {
    return ScaleByDevice(TREEBAR_VERTICAL_NODE_MINIMUM_WIDTH)
        + ScaleByDevice(TREEBAR_LAYER_GAP) + ScaleByDevice(TREEBAR_GRIP_THICKNESS);
}

int TreeBar::MaxHeight() const {
    return qMin((ScaleByDevice(TREEBAR_HORIZONTAL_NODE_MAXIMUM_HEIGHT) + ScaleByDevice(TREEBAR_LAYER_GAP))
                * m_LayerList.length() + ScaleByDevice(TREEBAR_GRIP_THICKNESS),
                parentWidget()->height());
}

int TreeBar::MinHeight() const {
    return (ScaleByDevice(TREE_BAR_TAB_MINIMUM_HEIGHT) + ScaleByDevice(TREEBAR_LAYER_GAP))
        * m_LayerList.length() + ScaleByDevice(TREEBAR_GRIP_THICKNESS);
}

void TreeBar::SetStat(QStringList list){
    if(list.length() == 4){
        m_HorizontalNodeWidth = list[0].toInt();
        m_HorizontalNodeHeight = list[1].toInt();
        m_VerticalNodeHeight = list[2].toInt();
        m_VerticalNodeWidth = list[3].toInt();
    } else if(list.length() == 2){
        m_HorizontalNodeWidth = ScaleByDevice(TREEBAR_HORIZONTAL_NODE_DEFAULT_WIDTH);
        m_HorizontalNodeHeight = list[0].toInt();
        m_VerticalNodeHeight = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_HEIGHT);
        m_VerticalNodeWidth = list[1].toInt();
    }
    if(!m_HorizontalNodeWidth)
        m_HorizontalNodeWidth = ScaleByDevice(TREEBAR_HORIZONTAL_NODE_DEFAULT_WIDTH);
    if(!m_HorizontalNodeHeight)
        m_HorizontalNodeHeight = ScaleByDevice(TREEBAR_HORIZONTAL_NODE_DEFAULT_HEIGHT);
    if(!m_VerticalNodeHeight)
        m_VerticalNodeHeight = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_HEIGHT);
    if(!m_VerticalNodeWidth)
        m_VerticalNodeWidth = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_WIDTH);
}

QStringList TreeBar::GetStat() const {
    return QStringList()
        << QStringLiteral("%1").arg(m_HorizontalNodeWidth)
        << QStringLiteral("%1").arg(m_HorizontalNodeHeight)
        << QStringLiteral("%1").arg(m_VerticalNodeHeight)
        << QStringLiteral("%1").arg(m_VerticalNodeWidth);
}

void TreeBar::ShowTabWindow(const QPoint &cursorPos, Node *node){
    QPoint pos = parentWidget()->pos();
    m_HotSpot = cursorPos - pos;
    if(m_TabWindow){
        m_TabWindow->move(pos);
        m_TabWindow->show();
    } else {
        m_TabWindow = Application::NewWindow(0, pos);

        View *view = node->GetView();
        if(view && view->visible()){
            TreeBank *tb = view->GetTreeBank();
            NodeList list = node->GetSiblings();
            std::sort(list.begin(), list.end(), [](Node *n1, Node *n2){
                return n1->GetLastAccessDate() > n2->GetLastAccessDate();
            });
            tb->blockSignals(true);
            for(Node *nd : std::as_const(list)){
                if(nd != node && !nd->IsDirectory())
                    if(tb->SetCurrent(nd)) break;
            }
            tb->blockSignals(false);
        }
        m_Scene->update();
        m_TabWindow->GetTreeBank()->SetCurrent(node);
    }
    foreach(LayerItem *layer, GetLayerList()){
        layer->AutoScrollStop();
    }
}

void TreeBar::MoveTabWindow(const QPoint &cursorPos){
    if(m_TabWindow) m_TabWindow->move(cursorPos - m_HotSpot);
}

void TreeBar::HideTabWindow(){
    if(m_TabWindow) m_TabWindow->hide();
}

void TreeBar::ClearTabWindow(){
    if(m_TabWindow){
        if(m_TabWindow->isVisible()){
            m_TabWindow = nullptr;
        } else {
            MainWindow *win = static_cast<MainWindow*>(parentWidget());
            Application::CloseWindow(m_TabWindow);
            Application::SetCurrentWindow(win);
            m_TabWindow = nullptr;
            win->raise();
            win->activateWindow();
            setFocus();
        }
    }
}

bool TreeBar::TabWindowVisible(){
    return m_TabWindow && m_TabWindow->isVisible();
}

void TreeBar::Adjust(){
    m_OverrideSize = size();
    switch(orientation()){
    case Qt::Horizontal:
        if(GetHorizontalNodeHeight() != ScaleByDevice(TREEBAR_VERTICAL_DEFAULT_HEIGHT)
           - ScaleByDevice(TREEBAR_LAYER_GAP) - ScaleByDevice(TREEBAR_GRIP_THICKNESS))
            m_HorizontalNodeHeight = GetHorizontalNodeHeight();
        break;
    case Qt::Vertical:
        if(GetVerticalNodeWidth() != ScaleByDevice(TREEBAR_HORIZONTAL_DEFAULT_WIDTH)
           - ScaleByDevice(TREEBAR_LAYER_GAP) - ScaleByDevice(TREEBAR_GRIP_THICKNESS))
            m_VerticalNodeWidth = GetVerticalNodeWidth();
        break;
    }
    updateGeometry();
}

void TreeBar::ClearLowerLayer(int index){
    int i = 0;
    foreach(LayerItem *layer, m_LayerList){
        if(i > index){
            layer->hide();
            layer->deleteLater();
            m_LayerList.removeOne(layer);
        }
        i++;
    }
}

QSize TreeBar::sizeHint() const {
    if(isFloating()){
        switch(orientation()){
        case Qt::Horizontal:{
            int height = m_HorizontalNodeHeight;
            if(!height) height = ScaleByDevice(TREEBAR_HORIZONTAL_NODE_DEFAULT_HEIGHT);
            return QSize(ScaleByDevice(TREEBAR_HORIZONTAL_DEFAULT_WIDTH),
                         (height + ScaleByDevice(TREEBAR_LAYER_GAP)) * m_LayerList.length()
                         + ScaleByDevice(TREEBAR_GRIP_THICKNESS));
        }
        case Qt::Vertical:{
            int width = m_VerticalNodeWidth;
            if(!width) width = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_WIDTH);
            return QSize(width + ScaleByDevice(TREEBAR_LAYER_GAP) + ScaleByDevice(TREEBAR_GRIP_THICKNESS),
                         ScaleByDevice(TREEBAR_VERTICAL_DEFAULT_HEIGHT));
        }
        }
    }

    if(m_OverrideSize.isValid()){
        int width  = m_OverrideSize.width();
        int height = m_OverrideSize.height();
        Cramp(width,  MinWidth(),  MaxWidth());
        Cramp(height, MinHeight(), MaxHeight());
        return QSize(width, height);
    }

    return QSize(ScaleByDevice(TREEBAR_VERTICAL_NODE_MINIMUM_WIDTH)
                 + ScaleByDevice(TREEBAR_LAYER_GAP) + ScaleByDevice(TREEBAR_GRIP_THICKNESS),
                 (ScaleByDevice(TREE_BAR_TAB_MINIMUM_HEIGHT) + ScaleByDevice(TREEBAR_LAYER_GAP))
                 * m_LayerList.length() + ScaleByDevice(TREEBAR_GRIP_THICKNESS));
}

QSize TreeBar::minimumSizeHint() const {
    return QSize(0, 0);
}

static QMenu *HoldingPreviewWhenHidden(QMenu *menu){
    QObject::connect(menu, &QMenu::aboutToHide, menu, [](){
        NodePreview::Instance()->HoldUntilPointerMoves(QCursor::pos());
    });
    return menu;
}

QMenu *TreeBar::TreeBarMenu(){
    QMenu *menu = HoldingPreviewWhenHidden(new QMenu(this));
    AddTreeBarMenu(menu);
    return menu;
}

void TreeBar::AddTreeBarMenu(QMenu *menu){
    m_TreeBank->GetMainWindow()->AddDisplayMenuActions(menu);

    menu->addSeparator();

    QMenu *settings = new QMenu(tr("TreeBarSettings"), menu);

    QWidgetAction *resizer = new QWidgetAction(settings);
    QWidget *widget = new QWidget(settings);
    QHBoxLayout *layout = new QHBoxLayout();
    QSlider *slider = new QSlider(Qt::Horizontal);
    QLabel *label = nullptr;

    switch(orientation()){
    case Qt::Horizontal:{
        label = new QLabel(tr("Width"));
        slider->setMinimum(ScaleByDevice(TREEBAR_HORIZONTAL_NODE_MINIMUM_WIDTH));
        slider->setMaximum(ScaleByDevice(TREEBAR_HORIZONTAL_NODE_MAXIMUM_WIDTH));
        slider->setValue(GetHorizontalNodeWidth());
        connect(slider, &QSlider::valueChanged, [this](int i){
            m_HorizontalNodeWidth = i;
            CollectNodes();
        });
        break;
    }
    case Qt::Vertical:{
        label = new QLabel(tr("Height"));
        slider->setMinimum(ScaleByDevice(TREE_BAR_TAB_MINIMUM_HEIGHT));
        slider->setMaximum(ScaleByDevice(TREEBAR_VERTICAL_NODE_MAXIMUM_HEIGHT));
        slider->setValue(GetVerticalNodeHeight());
        connect(slider, &QSlider::valueChanged, [this](int i){
            m_VerticalNodeHeight = i;
            CollectNodes();
        });
        break;
    }
    }

    layout->addWidget(slider);
    layout->addWidget(label);
    widget->setLayout(layout);
    resizer->setDefaultWidget(widget);
    settings->addAction(resizer);

    QAction *animation = new QAction(settings);
    animation->setText(tr("EnableAnimation"));
    animation->setCheckable(true);
    animation->setChecked(m_EnableAnimation);
    connect(animation, &QAction::triggered, &TreeBar::ToggleEnableAnimation);
    settings->addAction(animation);

    QAction *closeButton = new QAction(settings);
    closeButton->setText(tr("EnableCloseButton"));
    closeButton->setCheckable(true);
    closeButton->setChecked(m_EnableCloseButton);
    connect(closeButton, &QAction::triggered, &TreeBar::ToggleEnableCloseButton);
    settings->addAction(closeButton);

    QAction *cloneButton = new QAction(settings);
    cloneButton->setText(tr("EnableCloneButton"));
    cloneButton->setCheckable(true);
    cloneButton->setChecked(m_EnableCloneButton);
    connect(cloneButton, &QAction::triggered, &TreeBar::ToggleEnableCloneButton);
    settings->addAction(cloneButton);

    menu->addMenu(settings);
}

QList<TreeBar::VisibleNode> TreeBar::VisibleSubtree(Node *root, int nest,
                                                    const NodeList &currentPath){
    QList<VisibleNode> visible;
    std::function<void(Node*, int)> collect;
    collect = [&](Node *node, int depth){
        if(!node) return;
        visible.append(qMakePair(node, depth));
        if(!node->IsDirectory()) return;
        if(node->GetFolded()){
            if(currentPath.contains(node) && node->GetPrimary())
                collect(node->GetPrimary(), depth + 1);
            return;
        }
        foreach(Node *child, node->GetChildren()) collect(child, depth + 1);
    };
    collect(root, nest);
    return visible;
}

void TreeBar::CollectNodes(){
    int previousHeight = GetHorizontalNodeHeight();
    int previousWidth  = GetVerticalNodeWidth();
    QList<qreal> previousScroll;
    QList<Node*> previousEnd;
    const auto folderOf = [](LayerItem *layer) -> Node* {
        const QList<NodeItem*> &items = layer->GetNodeItems();
        Node *nd = items.isEmpty() ? nullptr : items.first()->GetNode();
        return nd ? nd->GetParent() : nullptr;
    };
    foreach(LayerItem *layer, m_LayerList){
        previousScroll << layer->GetScroll();
        const bool atEnd = !NearlyEqual(layer->GetScroll(), layer->MinScroll()) &&
                           NearlyEqual(layer->GetScroll(), layer->MaxScroll());
        previousEnd << (atEnd ? folderOf(layer) : nullptr);
    }
    m_LayerList.clear();
    m_Scene->clear();
    m_Scene->addItem(new TableButton(m_TreeBank, this));

    Node *cur = m_TreeBank->GetCurrentViewNode();

    switch(orientation()){
    case Qt::Horizontal:{
        if(!previousHeight) previousHeight = m_HorizontalNodeHeight;
        if(!previousHeight) previousHeight = ScaleByDevice(TREEBAR_HORIZONTAL_NODE_DEFAULT_HEIGHT);

        if(!cur || TreeBank::IsTrash(cur)){
            LayerItem *layer = new LayerItem(m_TreeBank, this, nullptr);
            m_LayerList << layer;
            m_Scene->addItem(layer);
            NodeList children = TreeBank::GetViewRoot()->GetChildren();
            for(int i = 0; i < children.length(); i++){
                layer->CreateNodeItem(children[i], 0, i, 0, previousHeight);
            }
        } else {
            Node *nd = cur;
            NodeList path;
            while(nd && nd->GetParent()){
                path.prepend(nd);
                nd = nd->GetParent();
            }
            for(int i = 0; i < path.length(); i++){
                LayerItem *layer = new LayerItem(m_TreeBank, this, path[i]);
                m_LayerList << layer;
                m_Scene->addItem(layer);
                NodeList siblings = layer->GetNode()->GetSiblings();
                for(int j = 0; j < siblings.length(); j++){
                    layer->CreateNodeItem(siblings[j], i, j, 0, previousHeight);
                }
            }
        }

        resize(width(), (previousHeight + ScaleByDevice(TREEBAR_LAYER_GAP)) * m_LayerList.length()
               + ScaleByDevice(TREEBAR_GRIP_THICKNESS));
        QSize size = QSize(width() - ScaleByDevice(TREEBAR_VIEW_END_SLACK),
                           height() - ScaleByDevice(TREEBAR_GRIP_THICKNESS));
        if(m_View->size() != size) m_View->resize(size);
        m_Scene->setSceneRect(0.0, 0.0, size.width(), size.height());
        break;
    }
    case Qt::Vertical:{
        if(!previousWidth) previousWidth = m_VerticalNodeWidth;
        if(!previousWidth) previousWidth = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_WIDTH);

        Node *nd = cur;
        NodeList path;
        if(!cur || TreeBank::IsTrash(cur)){
            cur = nd = nullptr;
        } else {
            cur->ResetPrimaryPath();
            while(nd && nd->GetParent()){
                path.prepend(nd);
                nd = nd->GetParent();
            }
        }
        LayerItem *layer = new LayerItem(m_TreeBank, this, cur);
        m_LayerList << layer;
        m_Scene->addItem(layer);

        int i = 0;
        foreach(Node *nd, TreeBank::GetViewRoot()->GetChildren()){
            foreach(const VisibleNode &entry, VisibleSubtree(nd, 0, path)){
                layer->CreateNodeItem(entry.first, i, 0, entry.second, previousWidth);
                i++;
            }
        }
        resize(previousWidth + ScaleByDevice(TREEBAR_LAYER_GAP) + ScaleByDevice(TREEBAR_GRIP_THICKNESS),
               height());
        QSize size = QSize(width() - ScaleByDevice(TREEBAR_GRIP_THICKNESS),
                           height() - ScaleByDevice(TREEBAR_VIEW_END_SLACK));
        if(m_View->size() != size) m_View->resize(size);
        m_Scene->setSceneRect(0.0, 0.0, size.width(), size.height());
        break;
    }
    }

    Adjust();

    if(m_LastAction != None && previousScroll.length() == m_LayerList.length()){
        for(int i = 0; i < m_LayerList.length(); i++){
            LayerItem *layer = m_LayerList[i];
            layer->Adjust(previousScroll[i]);
            if(previousEnd[i] && previousEnd[i] == folderOf(layer) && !layer->IsLocked()){
                layer->SetScroll(layer->MaxScroll());
                layer->ResetTargetScroll();
            }
        }
    } else {
        foreach(LayerItem *layer, m_LayerList){ layer->Adjust();}
    }
}

void TreeBar::CollectNodesSliding(){
    const QHash<Node*, QRectF> seen = SeenRects();
    CollectNodes();
    SlideFrom(seen);
}

QHash<Node*, QRectF> TreeBar::SeenRects() const {
    QHash<Node*, QRectF> seen;
    if(!EnableAnimation() || !m_Scene) return seen;
    QGraphicsItem *grabber = m_Scene->mouseGrabberItem();
    for(LayerItem *layer : m_LayerList){
        for(NodeItem *item : layer->GetNodeItems()){
            if(item == grabber || !item->GetNode() || item->IsLeaving()) continue;
            seen.insert(item->GetNode(), layer->Seen(item->GetRect().translated(item->pos())));
        }
    }
    return seen;
}

void TreeBar::SlideFrom(const QHash<Node*, QRectF> &seen){
    if(seen.isEmpty() || !EnableAnimation()) return;
    for(LayerItem *layer : std::as_const(m_LayerList)){
        for(NodeItem *item : layer->GetNodeItems()){
            const auto it = seen.constFind(item->GetNode());
            if(it == seen.constEnd()) continue;
            const QRectF from = layer->Unseen(*it);
            const QRectF to = item->GetRect();
            if(from == to || (item->OutOfSight(from) && item->OutOfSight(to))) continue;
            item->SetRect(from);
            item->SetTargetPosition(to.topLeft());
            item->AnimateRect(from, to);
        }
    }
}

void TreeBar::OnTreeStructureChanged(){
    CollectNodesSliding();
    m_LastAction = TreeStructureChanged;
}

void TreeBar::RetargetTiles(){
    for(LayerItem *layer : std::as_const(m_LayerList)){
        layer->PlaceItems(true);
        if(!layer->IsLocked() && layer->GetScroll() > layer->MaxScroll())
            layer->ScrollWithTheItems(layer->MaxScroll() - layer->GetScroll());
    }
}

void TreeBar::OnNodeCreated(NodeList &nds){
    const auto retarget = qScopeGuard([this, &nds]{
        RetargetTiles();
        for(LayerItem *layer : std::as_const(m_LayerList))
            for(NodeItem *item : layer->GetNodeItems())
                if(item->IsTile() && nds.contains(item->GetNode()) &&
                   item->GetAnimation()->state() == QAbstractAnimation::Running)
                    item->OnCreated(item->TileSlot());
    });
    switch(orientation()){
    case Qt::Horizontal:{
        int previousHeight = GetHorizontalNodeHeight();
        if(!previousHeight) previousHeight = m_HorizontalNodeHeight;
        if(!previousHeight) previousHeight = ScaleByDevice(TREEBAR_HORIZONTAL_NODE_DEFAULT_HEIGHT);

        for(int i = 0; i < m_LayerList.length(); i++){
            LayerItem *layer = m_LayerList[i];
            QList<NodeItem*> items = layer->GetNodeItems();
            if(items.length()){
                for(NodeItem *item : std::as_const(items)){
                    item->setSelected(false);
                }
                foreach(Node *nd, nds){
                    if(layer->HasItemOf(nd)) continue;
                    if(nd->IsSiblingOf(items.first()->GetNode())){
                        int j = nd->Index();
                        NodeItem *item = layer->CreateNodeItem(nd, i, j, 0, previousHeight);
                        layer->MoveToFrameOf(item, j);
                        layer->SetFocusedNode(item);
                        layer->CorrectOrder();
                        item->OnCreated(item->GetRect());
                    }
                }
            } else {
                int j = 0;
                foreach(Node *nd, nds){
                    if(layer->HasItemOf(nd)) continue;
                    if(i && m_LayerList[i-1]->GetNode() == nd->GetParent()){
                        NodeItem *item = layer->CreateNodeItem(nd, i, j, 0, previousHeight);
                        layer->SetFocusedNode(item);
                        layer->CorrectOrder();
                        item->OnCreated(item->GetRect());
                        j++;
                    } else {
                        CollectNodes();
                        m_LastAction = NodeCreated;
                        return;
                    }
                }
            }
            layer->SetFocusedNode(nullptr);
        }
        m_LastAction = NodeCreated;
        return;
    }
    case Qt::Vertical:{
        int previousWidth = GetVerticalNodeWidth();
        if(!previousWidth) previousWidth = m_VerticalNodeWidth;
        if(!previousWidth) previousWidth = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_WIDTH);

        LayerItem *layer = m_LayerList.first();
        if(layer->GetNodeItems().isEmpty()) break;
        foreach(NodeItem *item, layer->GetNodeItems()){
            item->setSelected(false);
        }

        int i = 0;
        std::function<void(Node*, int)> collectNode;

        collectNode = [&](Node *nd, int nest){
            NodeItem *item = layer->CreateNodeItem(nd, i, 0, nest, previousWidth);
            layer->MoveToFrameOf(item, i);
            layer->SetFocusedNode(item);
            layer->CorrectOrder();
            item->SetNest(nest);
            QRectF rect = item->GetRect();
            rect.setLeft(ScaleByDevice(NestToOffset(nest)) + 1);
            item->OnCreated(rect);
            i++;
            if(nd->IsDirectory()){
                if(!nd->GetFolded()){
                    foreach(Node *child, nd->GetChildren()){
                        collectNode(child, nest + 1);
                    }
                }
            }
        };

        foreach(Node *nd, nds){
            if(layer->HasItemOf(nd)) continue;
            Node *parent = nd->GetParent();
            if(parent && !parent->IsRoot() && parent->GetFolded()) continue;
            NodeList siblings = nd->GetSiblings();
            if(siblings.length() == 1){
                CollectNodes();
                m_LastAction = NodeCreated;
                return;
            }
            const int index = nd->Index();
            Node *upper = (index >= 1 && index < siblings.length()) ? siblings[index-1] : nullptr;
            Node *lower = (index >= 0 && index < siblings.length() - 1) ? siblings[index+1] : nullptr;

            const QList<NodeItem*> items = layer->GetNodeItems();
            bool placed = false;
            i = 0;
            if(lower){
                for(NodeItem *item : items){
                    if(item->GetNode() == lower){
                        collectNode(nd, item->GetNest());
                        placed = true;
                        break;
                    }
                    i++;
                }
            } else if(upper){
                bool found = false;
                int nest = 0;
                for(NodeItem *item : items){
                    if(found && !(upper->IsDirectory() && item->GetNode()->IsDescendantOf(upper))) break;
                    i++;
                    if(item->GetNode() == upper){
                        found = true;
                        nest = item->GetNest();
                    }
                }
                if(found){
                    collectNode(nd, nest);
                    placed = true;
                }
            }
            if(!placed){
                CollectNodes();
                m_LastAction = NodeCreated;
                return;
            }
        }
        m_LastAction = NodeCreated;
        return;
    }
    }
    CollectNodes();
    m_LastAction = NodeCreated;
}

void TreeBar::OnNodeDeleted(NodeList &nds){
    const auto retarget = qScopeGuard([this]{ RetargetTiles();});
    const QSet<Node*> gone(nds.begin(), nds.end());
    foreach(LayerItem *layer, m_LayerList){
        QList<NodeItem*> rem;
        foreach(NodeItem *item, layer->GetNodeItems()){
            Node *nd = item->GetNode();
            switch(orientation()){
            case Qt::Horizontal:
                if(gone.contains(nd)){
                    rem << item;
                }
                break;
            case Qt::Vertical:
                for(Node *n = nd; n; n = n->IsRoot() ? nullptr : n->GetParent()){
                    if(gone.contains(n)){
                        rem << item;
                        break;
                    }
                }
                break;
            }
        }
        layer->ScrollForDelete(rem);
        if(!rem.isEmpty()){
            const QSet<NodeItem*> leaving(rem.begin(), rem.end());
            QList<NodeItem*> &items = layer->GetNodeItems();
            QList<NodeItem*> staying;
            staying.reserve(items.length() - rem.length());
            int above = 0;
            for(NodeItem *item : std::as_const(items)){
                if(leaving.contains(item)){
                    ++above;
                } else {
                    if(above) item->Slide(-above);
                    staying << item;
                }
            }
            items = staying + rem;
        }
        foreach(NodeItem *item, rem){
            item->setSelected(false);
            item->SetTargetPosition(QPointF(DBL_MAX, DBL_MAX));
            QRectF rect = item->GetRect();
            switch(orientation()){
            case Qt::Horizontal: rect.setWidth(0);  break;
            case Qt::Vertical:   rect.setHeight(0); break;
            }
            item->OnDeleted(rect);
        }
        layer->SetFocusedNode(nullptr);
    }
    m_LastAction = NodeDeleted;
}

void TreeBar::ForgetNodes(NodeList &nds){
    const QSet<Node*> going = QSet<Node*>(nds.begin(), nds.end());

    foreach(LayerItem *layer, m_LayerList){
        const QList<NodeItem*> items = layer->GetNodeItems();
        for(NodeItem *item : items){
            Node *nd = item->GetNode();
            if(!nd) continue;
            if(going.contains(nd)){
                item->ForgetNode();
                continue;
            }
            const NodeList ancestors = nd->GetAncestors();
            if(going.intersects(QSet<Node*>(ancestors.begin(), ancestors.end())))
                item->ForgetNode();
        }
    }

    if(m_Scene){
        const QList<QGraphicsItem*> all = m_Scene->items();
        for(QGraphicsItem *gi : all){
            NodeItem *item = dynamic_cast<NodeItem*>(gi);
            if(!item) continue;
            Node *nd = item->GetNode();
            if(!nd) continue;
            if(going.contains(nd)){
                item->ForgetNode();
                continue;
            }
            const NodeList ancestors = nd->GetAncestors();
            if(going.intersects(QSet<Node*>(ancestors.begin(), ancestors.end())))
                item->ForgetNode();
        }
    }
}

bool TreeBar::RefersToAny(const QSet<Node*> &going) const {
    if(going.isEmpty()) return false;
    foreach(LayerItem *layer, m_LayerList){
        if(going.contains(layer->RawNode()) || going.contains(layer->EmptyPlaceParent()))
            return true;
        foreach(NodeItem *item, layer->GetNodeItems())
            if(going.contains(item->GetNode())) return true;
    }
    if(m_Scene){
        foreach(QGraphicsItem *gi, m_Scene->items())
            if(NodeItem *item = dynamic_cast<NodeItem*>(gi))
                if(going.contains(item->GetNode())) return true;
    }
    return false;
}

void TreeBar::LetGoOf(const QSet<Node*> &going){
    if(RefersToAny(going)) CollectNodes();
}

void TreeBar::OnFoldedChanged(NodeList &nds){
    if(orientation() == Qt::Horizontal) return;
    if(m_LayerList.isEmpty()) return;
    QPointer<TreeBar> alive(this);
    bool toEnd = false;
    QList<QPointer<NodeItem>> unfolded;
    const auto retarget = qScopeGuard([alive, &toEnd, &unfolded]{
        if(!alive) return;
        alive->RetargetTiles();
        if(toEnd && !alive->m_LayerList.isEmpty())
            alive->m_LayerList.first()->ScrollToTheEndWithTheItems(true);
        for(const QPointer<NodeItem> &item : std::as_const(unfolded))
            if(item && item->zValue() == NORMAL_NODE_LAYER) item->StayUnderWhileGrowing();
    });
    QPointer<LayerItem> finishing = m_LayerList.first();
    QList<QMetaObject::Connection> cleanup;
    for(LayerItem *layer : m_LayerList){
        cleanup.append(connect(layer, &QObject::destroyed, this, [this, layer]{
            m_LayerList.removeAll(layer);
        }));
    }
    const bool finished = finishing->FinishAnimations();
    for(const auto &connection : cleanup) QObject::disconnect(connection);
    if(!alive || !finishing) return;
    if(!finished){
        CollectNodes();
        m_LastAction = FoldedChanged;
        return;
    }
    if(!alive || m_LayerList.isEmpty()) return;
    int previousWidth = GetVerticalNodeWidth();
    if(!previousWidth) previousWidth = m_VerticalNodeWidth;
    if(!previousWidth) previousWidth = ScaleByDevice(TREEBAR_VERTICAL_NODE_DEFAULT_WIDTH);
    LayerItem *layer = m_LayerList.first();
    QList<NodeItem*> &items = layer->GetNodeItems();
    foreach(NodeItem *item, items){
        item->setSelected(false);
    }
    foreach(Node *nd, nds){
        NodeList children = nd->GetChildren();
        if(nd->GetFolded()){

            QList<NodeItem*> rem;
            foreach(NodeItem *item, items){
                if(!item->IsLeaving() &&
                   item->GetNode()->GetAncestors().contains(nd))
                    rem << item;
            }
            if(rem.isEmpty()) continue;
            qreal line = rem.first()->GetRect().top();
            foreach(NodeItem *item, items){
                if(item->GetNode() == nd && !item->IsLeaving()){
                    line = item->GetRect().center().y();
                    break;
                }
            }
            layer->ScrollForDelete(rem);
            const QSet<NodeItem*> leaving(rem.begin(), rem.end());
            int above = 0;
            for(NodeItem *item : QList<NodeItem*>(items)){
                if(leaving.contains(item)) ++above;
                else if(above) item->Slide(-above);
            }
            for(NodeItem *item : std::as_const(rem)){
                item->setSelected(false);
                QRectF target = item->GetRect();
                target.moveTop(line);
                target.setHeight(0);
                item->OnDeleted(target);
            }
            if(leaving.contains(layer->GetFocusedNode()))
                layer->SetFocusedNode(nullptr);
        } else {

            toEnd = toEnd ||
                (!NearlyEqual(layer->GetScroll(), layer->MinScroll()) &&
                 NearlyEqual(layer->GetScroll(), layer->MaxScroll()));

            NodeItem *parent = nullptr;
            foreach(NodeItem *item, items){
                if(item->GetNode() == nd && !item->IsLeaving()){
                    parent = item;
                    break;
                }
            }
            if(!parent) continue;

            NodeList currentPath;
            if(m_TreeBank){
                Node *current = m_TreeBank->GetCurrentViewNode();
                if(current && !TreeBank::IsTrash(current)){
                    current->ResetPrimaryPath();
                    while(current && current->GetParent()){
                        currentPath.prepend(current);
                        current = current->GetParent();
                    }
                }
            }

            const int nest = parent->GetNest() + 1;
            QList<VisibleNode> visible;
            foreach(Node *child, children)
                visible.append(VisibleSubtree(child, nest, currentPath));

            OnNodeDeleted(children);

            const int base = items.indexOf(parent) + 1;
            const int len = visible.length();
            QList<NodeItem*> created;
            created.reserve(len);
            for(int i = 0; i < len; i++){
                const VisibleNode &entry = visible[i];
                created << layer->CreateNodeItem(entry.first, base + i, 0,
                                                 entry.second, previousWidth);
            }
            items.remove(items.length() - len, len);
            items.insert(base, len, nullptr);
            std::copy(created.cbegin(), created.cend(), items.begin() + base);
            for(int i = base + len; i < items.length(); i++){
                items[i]->Slide(len);
            }
            if(toEnd) layer->ScrollToTheEndWithTheItems(false);
            const qreal line = parent->GetRect().center().y();
            for(int i = 0; i < len; i++){
                QRectF rect = created[i]->GetRect();
                rect.setLeft(ScaleByDevice(NestToOffset(visible[i].second)) + 1);
                QRectF start = rect;
                start.moveTop(line);
                start.setHeight(0);
                created[i]->OnCreated(rect, start);
                created[i]->StayUnderWhileGrowing();
                unfolded << created[i];
            }
        }
    }

    m_LastAction = FoldedChanged;
}

void TreeBar::OnCurrentChanged(Node *nd){
    auto indexOn = [](LayerItem *layer, Node *node){
        QList<NodeItem*> &items = layer->GetNodeItems();
        for(int i = 0; i < items.length(); i++){
            if(items[i]->GetNode() == node) return i;
        }
        return -1;
    };
    auto keepingRunningScroll = [this](LayerItem *layer, qreal target){
        QPropertyAnimation *animation = layer->GetAnimation();
        if(animation->state() == QAbstractAnimation::Running && animation->endValue().isValid()){
            const qreal end = animation->endValue().toReal();
            if(m_LastAction == NodeCreated) target = qMax(target, end);
            if(m_LastAction == NodeDeleted) target = qMin(target, end);
        }
        return target;
    };

    switch(orientation()){
    case Qt::Horizontal:{
        if(!nd) break;
        int previousHeight = GetHorizontalNodeHeight();
        NodeList path;
        while(nd && nd->GetParent()){
            path.prepend(nd);
            nd = nd->GetParent();
        }
        int i = 0;
        bool branched = false;
        for(; i < path.length() && i < m_LayerList.length(); i++){
            LayerItem *layer = m_LayerList[i];
            Node *node = path[i];
            branched = layer->GetNode() != node;
            const int index = indexOn(layer, node);
            foreach(NodeItem *item, layer->GetNodeItems()){
                item->SetFocused(item->GetNode() == node);
                item->setSelected(false);
            }
            layer->SetNode(node);
            layer->ResetTargetScroll();
            const qreal target = keepingRunningScroll
                (layer, layer->CentringScroll(index));
            layer->Scroll(target - layer->GetScroll());
            if(branched) break;
        }

        ClearLowerLayer(i);

        for(i = i < m_LayerList.length() ? i + 1 : i; i < path.length(); i++){
            LayerItem *layer = new LayerItem(m_TreeBank, this, path[i]);
            m_LayerList << layer;
            m_Scene->addItem(layer);
            NodeList siblings = layer->GetNode()->GetSiblings();
            for(int j = 0; j < siblings.length(); j++){
                layer->CreateNodeItem(siblings[j], i, j, 0, previousHeight);
            }
            layer->Adjust();
        }
        resize(width(), (previousHeight + ScaleByDevice(TREEBAR_LAYER_GAP)) * m_LayerList.length()
               + ScaleByDevice(TREEBAR_GRIP_THICKNESS));
        Adjust();
        m_LastAction = CurrentChanged;
        return;
    }
    case Qt::Vertical:{
        if(!nd) break;

        LayerItem *layer = m_LayerList.first();
        int index = indexOn(layer, nd);
        if(index == -1){
            CollectNodes();
            m_LastAction = CurrentChanged;
            layer = m_LayerList.first();
            index = indexOn(layer, nd);
            if(index == -1) return;
            layer->ResetTargetScroll();
            layer->Scroll(layer->CentringScroll(index) - layer->GetScroll());
            return;
        }
        foreach(NodeItem *item, layer->GetNodeItems()){
            item->SetFocused(item->GetNode() == nd);
            item->setSelected(false);
        }
        layer->SetNode(nd);
        layer->ResetTargetScroll();
        const qreal target = keepingRunningScroll
            (layer, layer->CentringScroll(index));
        layer->Scroll(target - layer->GetScroll());
        m_LastAction = CurrentChanged;
        return;
    }
    }
    CollectNodes();
    m_LastAction = CurrentChanged;
}

void TreeBar::IncrementFrame(const QList<QRectF> &region){
    if(!region.isEmpty()) m_Frame++;
}

void TreeBar::SyncFrameRateTimer(){
    if(!isVisible()) return;

    if(m_EnableFrameRate){
        if(!m_FrameRateTimerId) StartFrameRateTimer();
    } else if(m_FrameRateTimerId){
        StopFrameRateTimer();
        m_Frame = 0;
        m_CurrentFrameRate = 0;
    }
}

void TreeBar::StartFrameRateTimer(){
    if(m_FrameRateTimerId) killTimer(m_FrameRateTimerId);
    m_FrameRateTimerId = startTimer(1000);
    connect(m_Scene, &QGraphicsScene::changed, this, &TreeBar::IncrementFrame);
}

void TreeBar::StopFrameRateTimer(){
    disconnect(m_Scene, &QGraphicsScene::changed, this, &TreeBar::IncrementFrame);
    if(m_FrameRateTimerId) killTimer(m_FrameRateTimerId);
    m_FrameRateTimerId = 0;
}

void TreeBar::ScheduleRepaint(){
    if(!isVisible()) return;
    if(!m_RepaintTimer.isActive()) m_RepaintTimer.start();
}

void TreeBar::paintEvent(QPaintEvent *ev){
    QPainter painter(this);

    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Brush(Application::EnableTransparentWindow()
                                  ? Theme::BarBackgroundTranslucent
                                  : Theme::BarBackground));
    foreach(QRect rect, ev->region()){
        painter.drawRect(rect);
    }
    QStyleOptionToolBar opt;
    initStyleOption(&opt);
    const QRect handle = HandlePaintRect(style()->subElementRect(QStyle::SE_ToolBarHandle, &opt, this));
    if(handle.isValid() && ev->region().intersects(handle)){
        int length = ScaleByDevice(BAR_HANDLE_LENGTH);
        const int icon = Theme::Pixmap(QStringLiteral(":/resources/treebar/table.png"),
                                       Theme::BarIcon).width();
        if((length & 1) != (icon & 1)) length++;
        Theme::DrawBarHandle(&painter, handle, orientation(),
                             ScaleByDevice(BAR_HANDLE_THICKNESS), length);
    }
}

QRect TreeBar::HandlePaintRect(const QRect &rect) const {
    const int margin = ScaleByDevice(TOOL_BAR_PADDING);
    QRect handle = rect;
    if(orientation() == Qt::Horizontal){
        handle.moveLeft(margin);
        handle.setRight(qMin(handle.right(), rect.right()));
        handle.setTop(margin);
        handle.setBottom(height() - margin - 1);
    } else {
        handle.moveTop(margin);
        handle.setBottom(qMin(handle.bottom(), rect.bottom()));
        handle.setLeft(margin);
        handle.setRight(width() - margin - 1);
    }
    return handle;
}

void TreeBar::resizeEvent(QResizeEvent *ev){
    int width = ev->size().width();
    int height = ev->size().height();

    const int grip = ScaleByDevice(TREEBAR_GRIP_THICKNESS);
    switch(static_cast<MainWindow*>(parentWidget())->toolBarArea(this)){
    case Qt::TopToolBarArea:
        m_ResizeGrip->setGeometry(0, height-grip, width, grip);
        break;
    case Qt::BottomToolBarArea:
        m_ResizeGrip->setGeometry(0, 0, width, grip);
        break;
    case Qt::LeftToolBarArea:
        m_ResizeGrip->setGeometry(width-grip, 0, grip, height);
        break;
    case Qt::RightToolBarArea:
        m_ResizeGrip->setGeometry(0, 0, grip, height);
        break;
    default: break;
    }
    m_ResizeGrip->show();
    m_ResizeGrip->raise();
    QToolBar::resizeEvent(ev);
    m_Scene->setSceneRect(0.0, 0.0, m_View->width(), m_View->height());
    foreach(LayerItem *layer, m_LayerList){ layer->Adjust();}
}

void TreeBar::timerEvent(QTimerEvent *ev){
    QToolBar::timerEvent(ev);
    if(!isVisible()) return;
    if(m_FrameRateTimerId && ev->timerId() == m_FrameRateTimerId){
        m_CurrentFrameRate = m_Frame;
        m_Frame = 0;
        ScheduleRepaint();
    }
}

void TreeBar::showEvent(QShowEvent *ev){
    QToolBar::showEvent(ev);
    connect(m_TreeBank, &TreeBank::TreeStructureChanged, this, &TreeBar::OnTreeStructureChanged);
    connect(m_TreeBank, &TreeBank::NodeCreated,          this, &TreeBar::OnNodeCreated);
    connect(m_TreeBank, &TreeBank::NodeDeleted,          this, &TreeBar::OnNodeDeleted);
    connect(m_TreeBank, &TreeBank::FoldedChanged,        this, &TreeBar::OnFoldedChanged);
    connect(m_TreeBank, &TreeBank::CurrentChanged,       this, &TreeBar::OnCurrentChanged);
    connect(this,       &QToolBar::orientationChanged,   this, &TreeBar::CollectNodes);
    if(m_LayerList.isEmpty()) CollectNodes();
    if(m_EnableFrameRate){
        StartFrameRateTimer();
    }
}

void TreeBar::hideEvent(QHideEvent *ev){
    QToolBar::hideEvent(ev);
    disconnect(m_TreeBank, &TreeBank::TreeStructureChanged, this, &TreeBar::OnTreeStructureChanged);
    disconnect(m_TreeBank, &TreeBank::NodeCreated,          this, &TreeBar::OnNodeCreated);
    disconnect(m_TreeBank, &TreeBank::NodeDeleted,          this, &TreeBar::OnNodeDeleted);
    disconnect(m_TreeBank, &TreeBank::FoldedChanged,        this, &TreeBar::OnFoldedChanged);
    disconnect(m_TreeBank, &TreeBank::CurrentChanged,       this, &TreeBar::OnCurrentChanged);
    disconnect(this,       &QToolBar::orientationChanged,   this, &TreeBar::CollectNodes);
    m_LayerList.clear();
    m_Scene->clear();
    if(m_EnableFrameRate){
        StopFrameRateTimer();
    }
    m_RepaintTimer.stop();
}

void TreeBar::leaveEvent(QEvent *ev){
    NodePreview::Instance()->Dismiss();
    QToolBar::leaveEvent(ev);
}

LayerItem::LayerItem(TreeBank *tb, TreeBar *bar, Node *nd, Node *pnd, QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    m_TreeBank = tb;
    m_TreeBar = bar;
    m_Node = nd;
    m_FocusedNode = nullptr;
    m_Nest = 0;
    m_ScrollUpTimerId = 0;
    m_ScrollDownTimerId = 0;
    m_CurrentScroll = 0.0;
    m_TargetScroll = 0.0;
    m_NodeItems = QList<NodeItem*>();

    new PlusButton(tb, bar, this);
    new LayerScroller(tb, bar, this);

    m_PrevScrollButton = nullptr;
    m_NextScrollButton = nullptr;

    m_InsertPosition = new InsertPosition(bar, this);

    m_Line = new QGraphicsLineItem(this);
    ApplyTheme();
    m_Line->setZValue(BORDER_LINE_LAYER);

    m_Animation = new QPropertyAnimation(this, "scroll", this);
    connect(m_Animation, &QPropertyAnimation::finished,
            this, &LayerItem::ResetTargetScroll);
    connect(m_Animation, &QAbstractAnimation::stateChanged, this,
            [this](QAbstractAnimation::State now, QAbstractAnimation::State){
                if(now == QAbstractAnimation::Stopped) SetScroll(GetScroll());
            });

    class DummyNode : public ViewNode {
        bool IsDummy() const override { return true;}
    };

    m_DummyNode = new DummyNode();
    if(!nd) m_Node = m_DummyNode;
    if(pnd) m_DummyNode->SetParent(pnd);

    setAcceptDrops(true);
}

LayerItem::~LayerItem(){
    QObject::disconnect(m_Animation, nullptr, this, nullptr);
    foreach(QGraphicsItem *child, childItems()){
        if(NodeItem *item = dynamic_cast<NodeItem*>(child)){
            QObject::disconnect(item, nullptr, this, nullptr);
            QObject::disconnect(item->GetAnimation(), nullptr, this, nullptr);
        }
    }
    m_DummyNode->Delete();
}

void LayerItem::ApplyTheme(){
    if(!m_Line) return;
    m_Line->setPen(Application::EnableTransparentWindow()
                   ? QPen(Qt::NoPen)
                   : Theme::Pen(Theme::BarBorder));
}

void LayerItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(painter) Q_UNUSED(option) Q_UNUSED(widget)
}

QRectF LayerItem::boundingRect() const {
    if(!scene()) return QRectF();
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:{
        int height = m_TreeBar->GetHorizontalNodeHeight() + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP);
        return QRectF(0, Index() * height,
                      scene()->sceneRect().width(), height);
    }
    case Qt::Vertical:
        return QRectF(QPointF(), scene()->sceneRect().size());
    }
    return QRectF();
}

int LayerItem::Index() const {
    return m_TreeBar->GetLayerList().indexOf(const_cast<LayerItem* const>(this));
}

int LayerItem::GetNest() const {
    return m_Nest;
}

void LayerItem::SetNest(int nest){
    m_Nest = nest;
}

QPropertyAnimation *LayerItem::GetAnimation() const {
    return m_Animation;
}

bool LayerItem::IsLocked() const {
    return m_Animation->state() == QAbstractAnimation::Running;
}

qreal LayerItem::MaxScroll() const {
    if(!scene()) return 0.0;
    qreal scroll = 0.0;
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:
        scroll = m_TreeBar->GetHorizontalNodeWidth() * FrameCount()
            - scene()->sceneRect().width()
            + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE) * 2;
        break;
    case Qt::Vertical:
        scroll = m_TreeBar->GetVerticalNodeHeight() * FrameCount()
            - scene()->sceneRect().height()
            + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE) * 2;
        break;
    }
    if(scroll < 0.0) scroll = 0.0;
    return scroll;
}

qreal LayerItem::MinScroll() const {
    if(!scene()) return 0.0;
    return 0.0;
}

qreal LayerItem::GetScroll() const {
    return m_CurrentScroll;
}

void LayerItem::SetScroll(qreal scroll){
    qreal max = MaxScroll();
    if(m_Animation->state() == QAbstractAnimation::Running)
        max = qMax(max, qMax(m_Animation->startValue().toReal(), m_Animation->endValue().toReal()));
    if(!Cramp(scroll, MinScroll(), max)) return;
    if(NearlyEqual(m_CurrentScroll, scroll)){ OnScrolled(); return;}
    m_CurrentScroll = scroll;
    OnScrolled();
    update();
}

void LayerItem::Scroll(qreal delta){
    if(TreeBar::EnableAnimation()
       && m_TreeBar->GetView()->MouseEventSource() != Qt::MouseEventSynthesizedBySystem){

        qreal orig = m_TargetScroll;
        m_TargetScroll += delta;

        if(!Cramp(m_TargetScroll, MinScroll(), MaxScroll())) return;

        if(NearlyEqual(m_TargetScroll, m_CurrentScroll)) return;

        if(m_Animation->state() == QAbstractAnimation::Running &&
           m_Animation->easingCurve() == QEasingCurve::OutCubic){

            if(NearlyEqual(m_TargetScroll, orig)) return;

        } else {
            m_Animation->setEasingCurve(QEasingCurve::OutCubic);
            m_Animation->setDuration(300);
        }
        m_Animation->setStartValue(m_CurrentScroll);
        m_Animation->setEndValue(m_TargetScroll);
        m_Animation->start();
        m_Animation->setCurrentTime(16);
    } else {
        const qreal to = m_CurrentScroll + delta;
        m_Animation->stop();
        SetScroll(to);
        ResetTargetScroll();
    }
}

void LayerItem::ScrollForDelete(const QList<NodeItem*> &leaving){
    int count = leaving.length();
    if(!m_ItemFrame.isEmpty()){
        const QSet<NodeItem*> going(leaving.begin(), leaving.end());
        QHash<int, bool> emptied;
        for(int i = 0; i < m_NodeItems.length(); i++){
            NodeItem *item = m_NodeItems[i];
            if(item->IsLeaving()) continue;
            const int frame = FrameOf(i);
            const bool goes = going.contains(item);
            emptied[frame] = emptied.value(frame, true) && goes;
        }
        count = 0;
        for(bool all : std::as_const(emptied)) if(all) count++;
    }
    int size =
        m_TreeBar->orientation() == Qt::Horizontal ? m_TreeBar->GetHorizontalNodeWidth() :
        m_TreeBar->orientation() == Qt::Vertical   ? m_TreeBar->GetVerticalNodeHeight() :
        0;
    if(GetScroll() > MaxScroll() - size * count){
        ResetTargetScroll();
        ScrollWithTheItems(MaxScroll() - GetScroll() - size * count);
    }
}

void LayerItem::ScrollWithTheItems(qreal delta){
    Scroll(delta);
    if(IsLocked()) m_Animation->setDuration(200);
}

void LayerItem::ScrollToTheEndWithTheItems(bool keepingStart){
    qreal end = MaxScroll();
    if(m_ItemFrame.isEmpty()){
        int leaving = 0;
        for(NodeItem *item : std::as_const(m_NodeItems)) if(item->IsLeaving()) leaving++;
        end = qMax(MinScroll(), end - leaving *
                   (m_TreeBar->orientation() == Qt::Horizontal
                    ? m_TreeBar->GetHorizontalNodeWidth()
                    : m_TreeBar->GetVerticalNodeHeight()));
    }
    if(keepingStart && IsLocked()){
        m_TargetScroll = end;
        m_Animation->setEndValue(m_TargetScroll);
        return;
    }
    ResetTargetScroll();
    ScrollWithTheItems(end - GetScroll());
}

void LayerItem::LockWhileAnimating(){
    if(m_Animation->state() != QAbstractAnimation::Running){
        qreal scroll = GetScroll();
        m_TargetScroll = scroll;
        m_Animation->setEasingCurve(QEasingCurve::OutCubic);
        m_Animation->setDuration(300);
        m_Animation->setStartValue(scroll);
        m_Animation->setEndValue(scroll);
        m_Animation->start();
    }
}

bool LayerItem::FinishAnimations(){
    for(NodeItem *item : m_NodeItems)
        if(item->IsLocked() && item->zValue() == DRAGGING_NODE_LAYER) return false;

    QPointer<LayerItem> alive(this);
    QList<QPointer<NodeItem>> items;
    for(NodeItem *item : m_NodeItems) items.append(item);
    for(const QPointer<NodeItem> &item : items){
        if(!item) continue;
        if(item->IsLocked())
            item->GetAnimation()->setCurrentTime(item->GetAnimation()->duration());
        if(!alive) return false;
        if(item && item->IsLeaving()){
            item->setVisible(false);
            item->setEnabled(false);
            RemoveFromNodeItems(item);
            item->deleteLater();
        }
    }
    if(IsLocked()) m_Animation->setCurrentTime(m_Animation->duration());
    if(!alive) return false;
    SetScroll(GetScroll());
    ResetTargetScroll();
    return true;
}

void LayerItem::ResetTargetScroll(){
    m_TargetScroll = m_CurrentScroll;
}

void LayerItem::AutoScrollDown(){
    if(MaxScroll() <= MinScroll() || NearlyEqual(GetScroll(), MaxScroll()) ||
       (m_Animation->state() == QAbstractAnimation::Running &&
        m_Animation->easingCurve() == QEasingCurve::Linear))
        return;

    m_Animation->setEasingCurve(QEasingCurve::Linear);
    m_Animation->setStartValue(GetScroll());
    m_Animation->setEndValue(MaxScroll());
    m_Animation->setDuration(static_cast<int>((MaxScroll() - GetScroll()) * 2));
    m_Animation->start();
}

void LayerItem::AutoScrollUp(){
    if(MaxScroll() <= MinScroll() || NearlyEqual(GetScroll(), MinScroll()) ||
       (m_Animation->state() == QAbstractAnimation::Running &&
        m_Animation->easingCurve() == QEasingCurve::Linear))
        return;

    m_Animation->setEasingCurve(QEasingCurve::Linear);
    m_Animation->setStartValue(GetScroll());
    m_Animation->setEndValue(MinScroll());
    m_Animation->setDuration(static_cast<int>((GetScroll() - MinScroll()) * 2));
    m_Animation->start();
}

void LayerItem::AutoScrollStop(){
    m_Animation->stop();
    ResetTargetScroll();
    StopScrollDownTimer();
    StopScrollUpTimer();
}

void LayerItem::AutoScrollStopOrScroll(qreal delta){
    if(delta > 0)
        StopScrollDownTimer();
    else
        StopScrollUpTimer();

    if(m_Animation->state() == QAbstractAnimation::Running){
        m_Animation->stop();
        ResetTargetScroll();
    }
    else Scroll(delta);
}

void LayerItem::StartScrollDownTimer(){
    if(!m_ScrollDownTimerId){
        m_ScrollDownTimerId = startTimer(200);
    }
}

void LayerItem::StartScrollUpTimer(){
    if(!m_ScrollUpTimerId){
        m_ScrollUpTimerId = startTimer(200);
    }
}

void LayerItem::StopScrollDownTimer(){
    if(m_ScrollDownTimerId){
        killTimer(m_ScrollDownTimerId);
        m_ScrollDownTimerId = 0;
    }
}

void LayerItem::StopScrollUpTimer(){
    if(m_ScrollUpTimerId){
        killTimer(m_ScrollUpTimerId);
        m_ScrollUpTimerId = 0;
    }
}

void LayerItem::Adjust(qreal scroll){
    int i = 0;
    if(m_Node && !m_Node->IsDummy()){
        for(; i < m_NodeItems.length(); i++){
            if(m_NodeItems[i]->GetNode() == m_Node) break;
        }
    }
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:{
        int width = static_cast<int>(boundingRect().width());
        int height = m_TreeBar->GetHorizontalNodeHeight();

        if(m_Animation->state() != QAbstractAnimation::Running){

            foreach(NodeItem *item, m_NodeItems){
                QRectF rect = item->GetRect();
                rect.moveTop(Index() * (height + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP)) + 1);
                rect.setHeight(height);
                item->SetRect(rect);
                item->setSelected(false);
            }
            PlaceItems();

            if(MinScroll() <= scroll && scroll <= MaxScroll())
                SetScroll(scroll);
            else
                SetScroll(CentringScroll(i));
            ResetTargetScroll();
        }

        SetLine(0.0,   (height + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP)) * (Index() + 1) - 2,
                width, (height + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP)) * (Index() + 1) - 2);
        break;
    }
    case Qt::Vertical:{
        int width = m_TreeBar->GetVerticalNodeWidth();
        int height = static_cast<int>(boundingRect().height());

        if(m_Animation->state() != QAbstractAnimation::Running){

            foreach(NodeItem *item, m_NodeItems){
                QRectF rect = item->GetRect();
                rect.setRight(width + 1);
                item->SetRect(rect);
                item->setSelected(false);
            }
            PlaceItems();

            if(MinScroll() <= scroll && scroll <= MaxScroll())
                SetScroll(scroll);
            else
                SetScroll(CentringScroll(i));
            ResetTargetScroll();
        }

        SetLine(width + 1, 0,
                width + 1, height);
        break;
    }
    }
}

void LayerItem::OnScrolled(){
    if(MaxScroll() > MinScroll() && GetScroll() > MinScroll()){
        if(!m_PrevScrollButton)
            m_PrevScrollButton = new ScrollButton(m_TreeBank, m_TreeBar, ScrollButton::Prev, this);
    } else if(m_PrevScrollButton){
        scene()->removeItem(m_PrevScrollButton);
        m_PrevScrollButton = nullptr;
    }
    if(MaxScroll() > MinScroll() && GetScroll() < MaxScroll()){
        if(!m_NextScrollButton)
            m_NextScrollButton = new ScrollButton(m_TreeBank, m_TreeBar, ScrollButton::Next, this);
    } else if(m_NextScrollButton){
        scene()->removeItem(m_NextScrollButton);
        m_NextScrollButton = nullptr;
    }
    CorrectOrder();
}

NodeItem *LayerItem::GetFocusedNode() const {
    return m_FocusedNode;
}

void LayerItem::SetFocusedNode(NodeItem *item){
    m_FocusedNode = item;
}

void LayerItem::CorrectOrder(){
    if(!m_FocusedNode || m_NodeItems.length() < 2) return;

    int i = m_NodeItems.indexOf(m_FocusedNode);
    if(i == -1) return;
    const int from = i;
    bool moved = false;

    const int halfWidth  = static_cast<int>(m_TreeBar->GetHorizontalNodeWidth() / 2.5);
    const int halfHeight = static_cast<int>(m_TreeBar->GetVerticalNodeHeight()  / 2.5);

    if(m_FocusedNode->IsTile()){
        int start, end;
        if(OverOwnRun(m_FocusedNode, &start, &end)){
            const QPointF centre = m_FocusedNode->boundingRect().center() + m_FocusedNode->pos();
            QList<QRectF> places;
            for(int k = start; k <= end; k++) places << m_NodeItems[k]->TileSlot();
            int nearest = i - start;
            qreal best = DBL_MAX;
            for(int k = 0; k < places.length(); k++){
                const QPointF d = Seen(places[k]).center() - centre;
                const qreal distance = d.x() * d.x() + d.y() * d.y();
                if(distance < best){ best = distance; nearest = k;}
            }
            if(nearest == i - start) return;
            m_NodeItems.move(i, start + nearest);
            for(int k = 0; k < places.length(); k++){
                NodeItem *item = m_NodeItems[start + k];
                item->SetTileSlot(places[k]);
                if(item == m_FocusedNode) continue;
                if(TreeBar::EnableAnimation()){
                    item->GetAnimation()->stop();
                    item->AnimateRect(item->GetRect(), places[k]);
                } else {
                    item->SetRect(places[k]);
                }
            }
            return;
        }
        return;
    }

    const bool horizontal = m_TreeBar->orientation() == Qt::Horizontal;
    const int half = horizontal ? halfWidth : halfHeight;
    const auto at = [&](int k){
        const QPointF p = m_NodeItems[k]->ScheduledPosition();
        return horizontal ? p.x() : p.y();
    };
    const auto takeNest = [&](int nest){
        if(horizontal || at(i) == DBL_MAX) return;
        if(m_NodeItems[i]->GetNest() != nest){
            m_NodeItems[i]->SetNest(nest);
            m_NodeItems[i]->OnNestChanged();
        }
    };

    bool passed = false;
    if(i+1 < m_NodeItems.length() && m_NodeItems[i+1]->IsTile()){
        int start, end;
        RunAround(i+1, start, end);
        if(half >= at(end) - at(i)){
            takeNest(m_NodeItems[end]->GetNest());
            for(int k = i+1; k <= end; k++) m_NodeItems[k]->Slide(-1);
            m_NodeItems.move(i, end);
            passed = true;
        }
    } else if(i > 0 && m_NodeItems[i-1]->IsTile()){
        int start, end;
        RunAround(i-1, start, end);
        if(half >= at(i) - at(start)){
            takeNest(m_NodeItems[start]->GetNest());
            for(int k = start; k < i; k++) m_NodeItems[k]->Slide(1);
            m_NodeItems.move(i, start);
            passed = true;
        }
    }
    if(passed){ CorrectOrder(); return;}
    if((i+1 < m_NodeItems.length() && m_NodeItems[i+1]->IsTile() &&
        half >= at(i+1) - at(i)) ||
       (i > 0 && m_NodeItems[i-1]->IsTile() && half >= at(i) - at(i-1)))
        return;

    while(i+1 < m_NodeItems.length() && !m_NodeItems[i+1]->IsTile() &&
          half >= at(i+1) - at(i)){
        moved = true;
        NodeItem *next = m_NodeItems[i+1];
        takeNest(next->GetNode()->IsDirectory() ? next->GetNest() + 1 : next->GetNest());
        SwapWithPrev(i+1);
        i++;
    }
    if(!moved){
        while(i > 0 && !m_NodeItems[i-1]->IsTile() &&
              half >= at(i) - at(i-1)){
            takeNest(m_NodeItems[i-1]->GetNest());
            SwapWithNext(i-1);
            i--;
        }
    }
    if(i != from && !m_ItemFrame.isEmpty() &&
       ((i > 0 && m_NodeItems[i-1]->IsTile()) ||
        (i+1 < m_NodeItems.length() && m_NodeItems[i+1]->IsTile())))
        CorrectOrder();
}

void LayerItem::SetNode(Node *nd){
    m_Node = nd;
}

Node *LayerItem::GetNode() const {
    return (!m_Node || m_Node->IsDummy()) ? nullptr : m_Node;
}

void LayerItem::SetLine(qreal x1, qreal y1, qreal x2, qreal y2){
    m_Line->setLine(x1, y1, x2, y2);
}

void LayerItem::ApplyChildrenOrder(){
    Node *parent = nullptr;
    NodeList list;
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:{
        foreach(NodeItem *item, m_NodeItems){
            list << item->GetNode();
        }
        parent = m_Node->GetParent();
        break;
    }
    case Qt::Vertical:{
        Node *nd = nullptr;
        int i = 0;
        for(; i < m_NodeItems.length(); i++){
            if(m_NodeItems[i]->isSelected()){
                nd = m_NodeItems[i]->GetNode();
                break;
            }
        }
        if(!nd) return;
        Node *above = nullptr;
        Node *below = nullptr;
        if(i > 0){
            above = m_NodeItems[i-1]->GetNode();
        }
        if(i < m_NodeItems.length() - 1){
            below = m_NodeItems[i+1]->GetNode();
        }
        if(above && m_NodeItems[i]->GetNest() == m_NodeItems[i-1]->GetNest()){
            list = above->GetSiblings();
            if(list.contains(nd)) list.removeOne(nd);
            list.insert(list.indexOf(above) + 1, nd);
            parent = above->GetParent();
            break;
        }
        if(below && m_NodeItems[i]->GetNest() == m_NodeItems[i+1]->GetNest()){
            list = below->GetSiblings();
            if(list.contains(nd)) list.removeOne(nd);
            list.insert(list.indexOf(below), nd);
            parent = below->GetParent();
            break;
        }
        if(above && m_NodeItems[i-1]->GetNode()->IsDirectory() &&
           m_NodeItems[i]->GetNest() == m_NodeItems[i-1]->GetNest()+1){
            list = above->GetChildren();
            if(list.contains(nd)) list.removeOne(nd);
            list.prepend(nd);
            parent = above;
            break;
        }
        m_NodeItems[i]->setSelected(false);
        m_NodeItems[i]->setPos(QPointF());
        if(HasPinnedItem()){
            QPointer<TreeBar> bar = m_TreeBar;
            QTimer::singleShot(0, bar, [bar]{ if(bar) bar->CollectNodesSliding();});
        }
        return;
    }
    }
    QPointer<TreeBar> bar = m_TreeBar;
    if(!m_TreeBank->SetChildrenOrder(parent, list)){
        if(bar) bar->CollectNodes();
    }
}

void LayerItem::TransferNodeItem(NodeItem *item, LayerItem *other){
    int index = m_NodeItems.indexOf(item);
    int len = m_NodeItems.length();
    for(int i = 0; i < len; i++){
        m_NodeItems[i]->SetHoveredWithItem(false);
        if(i > index) SwapWithPrev(i);
    }
    other->m_FocusedNode = item;
    m_FocusedNode = nullptr;
    m_NodeItems.removeOne(item);
    item->setParentItem(other);
    other->m_NodeItems.append(item);
    QRectF rect = item->GetRect();
    rect.moveTop(other->Index()
                 * (m_TreeBar->GetHorizontalNodeHeight() + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP))
                 + 1);
    item->SetRect(rect);
}

QRectF LayerItem::FrameRect(int frame, int nest) const {
    if(m_TreeBar->orientation() == Qt::Horizontal){
        const int width = m_TreeBar->GetHorizontalNodeWidth();
        const int height = m_TreeBar->GetHorizontalNodeHeight();
        return QRectF(FrameStart(frame),
                      Index() * (height + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP)) + 1,
                      width, height);
    }
    const int left = m_TreeBar->ScaleByDevice(NestToOffset(nest)) + 1;
    return QRectF(left, FrameStart(frame),
                  m_TreeBar->GetVerticalNodeWidth() + 1 - left, m_TreeBar->GetVerticalNodeHeight());
}

int LayerItem::FrameSize() const {
    return m_TreeBar->orientation() == Qt::Horizontal
        ? m_TreeBar->GetHorizontalNodeWidth() : m_TreeBar->GetVerticalNodeHeight();
}

qreal LayerItem::FrameStart(qreal frame) const {
    return frame * FrameSize() + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE);
}

qreal LayerItem::FrameAt(qreal along) const {
    const int size = FrameSize();
    if(size <= 0) return 0;
    return floor((along - m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE)) / size + 0.001);
}

qreal LayerItem::CentringScroll(int index) const {
    const qreal extent = m_TreeBar->orientation() == Qt::Horizontal
        ? scene()->sceneRect().width() : scene()->sceneRect().height();
    return FrameSize() * (FrameOf(index) + 0.5) - extent / 2.0
        + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE);
}

QRectF LayerItem::Seen(const QRectF &rect) const {
    return m_TreeBar->orientation() == Qt::Horizontal
        ? rect.translated(-GetScroll(), 0) : rect.translated(0, -GetScroll());
}

QRectF LayerItem::Unseen(const QRectF &rect) const {
    return m_TreeBar->orientation() == Qt::Horizontal
        ? rect.translated(GetScroll(), 0) : rect.translated(0, GetScroll());
}

QSizeF LayerItem::LeastTile() const {
    return QSizeF(m_TreeBar->ScaleByDevice(PINNED_TILE_MIN_WIDTH),
                  m_TreeBar->ScaleByDevice(PINNED_TILE_MIN_HEIGHT));
}

void LayerItem::RunAround(int index, int &first, int &last) const {
    first = last = index;
    Node *parent = m_NodeItems[index]->GetNode()->GetParent();
    const auto sibling = [&](int k){
        return m_NodeItems[k]->IsTile() && m_NodeItems[k]->GetNode()->GetParent() == parent;
    };
    while(first > 0 && sibling(first-1)) first--;
    while(last+1 < m_NodeItems.length() && sibling(last+1)) last++;
}

bool LayerItem::HasPinnedItem() const {
    for(NodeItem *item : m_NodeItems)
        if(!item->IsLeaving() &&
           item->GetNode() && item->GetNode()->IsPinned()) return true;
    return false;
}

int LayerItem::FrameCount() const {
    return m_ItemFrame.isEmpty() ? m_NodeItems.length() : m_FrameCount;
}

int LayerItem::FrameOf(int index) const {
    if(m_ItemFrame.isEmpty() || index < 0) return index;
    if(index >= m_ItemFrame.length()) return m_FrameCount + index - m_ItemFrame.length();
    return m_ItemFrame[index];
}

bool LayerItem::OverOwnRun(NodeItem *item, int *start, int *end, const QPointF *at) const {
    const int i = m_NodeItems.indexOf(item);
    if(i == -1 || !item->IsTile()) return false;
    int first, last;
    RunAround(i, first, last);
    QRectF area;
    for(int k = first; k <= last; k++) area |= Seen(m_NodeItems[k]->TileSlot());
    const QSizeF least = LeastTile();
    QRectF reach = area.adjusted(-least.width() / 2, -least.height() / 2,
                                 least.width() / 2, least.height() / 2);
    const int frames = FrameOf(last) - FrameOf(first) + 1;
    const QRectF head = Seen(FrameRect(FrameOf(first), item->GetNest()));
    if(m_TreeBar->orientation() == Qt::Horizontal){
        reach &= QRectF(head.left(), head.top(), frames * head.width(), head.height());
    } else {
        reach.setTop(qMax(reach.top(), head.top()));
        reach.setBottom(qMin(reach.bottom(), head.top() + frames * head.height()));
    }
    const QPointF centre = at ? *at : item->boundingRect().center() + item->pos();
    if(start) *start = first;
    if(end) *end = last;
    return reach.contains(centre);
}

void LayerItem::PlaceItems(bool moving){
    const bool had = !m_ItemFrame.isEmpty();
    m_ItemFrame.clear();
    m_FrameCount = m_NodeItems.length();
    const bool any = HasPinnedItem();
    for(NodeItem *item : m_NodeItems) if(item->IsTile() && !any) item->SetTile(false);
    if(!any && !(moving && had)) return;

    const auto endOf = [](NodeItem *item){
        QPropertyAnimation *animation = item->GetAnimation();
        if(animation->state() == QAbstractAnimation::Running && animation->endValue().isValid())
            return animation->endValue().toRectF();
        return item->GetRect();
    };
    const auto send = [moving, &endOf](NodeItem *item, const QRectF &to){
        if(!moving){ item->SetRect(to); return;}
        if(item->isSelected() || endOf(item) == to) return;
        QPropertyAnimation *animation = item->GetAnimation();
        if(animation->state() == QAbstractAnimation::Running){
            animation->setEndValue(to);
        } else if(TreeBar::EnableAnimation()){
            item->AnimateRect(item->GetRect(), to);
        } else {
            item->SetRect(to);
        }
        if(animation->state() == QAbstractAnimation::Running)
            item->SetTargetPosition(to.topLeft());
    };

    const bool horizontal = m_TreeBar->orientation() == Qt::Horizontal;

    const int len = m_NodeItems.length();
    m_ItemFrame.resize(len);
    const auto leaving = [this](int k){ return m_NodeItems[k]->IsLeaving();};
    int frame = 0;
    for(int i = 0; i < len;){
        NodeItem *first = m_NodeItems[i];
        Node *nd = first->GetNode();
        if(leaving(i)){
            m_ItemFrame[i++] = frame;
            continue;
        }
        if(!nd || !nd->IsPinned()){
            const QRectF rect = FrameRect(frame, first->GetNest());
            QRectF now = endOf(first);
            if(horizontal) now.moveLeft(rect.left()); else now.moveTop(rect.top());
            if(first->IsTile()){ now = rect; first->SetTile(false);}
            send(first, now);
            m_ItemFrame[i++] = frame++;
            continue;
        }
        int end = i;
        QList<int> run;
        while(end < len && (leaving(end) ||
                            (m_NodeItems[end]->GetNode()
                             && m_NodeItems[end]->GetNode()->IsPinned()
                             && m_NodeItems[end]->GetNode()->GetParent() == nd->GetParent()))){
            if(leaving(end)) m_ItemFrame[end] = frame;
            else run << end;
            end++;
        }
        const int n = run.length();

        int columns, lines;
        Theme::TileGrid(FrameRect(frame, first->GetNest()).size(), LeastTile(), columns, lines);
        const int room = columns * lines;
        for(int k = 0; k < n; k++){
            NodeItem *item = m_NodeItems[run[k]];
            const int f = frame + k / room;
            const QRectF slot = Theme::TileRect(FrameRect(f, item->GetNest()), columns, lines, n, k % room);
            item->SetTile(true);
            item->SetTileSlot(slot);
            send(item, slot);
            m_ItemFrame[run[k]] = f;
        }
        frame += (n + room - 1) / room;
        i = end;
    }
    m_FrameCount = frame;
    if(!any) m_ItemFrame.clear();
}

NodeItem *LayerItem::CreateNodeItem(Node *nd, int i, int j, int nest, int size){
    NodeItem *item = new NodeItem(m_TreeBank, m_TreeBar, nd, this);
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:
        item->SetRect(QRectF(j * m_TreeBar->GetHorizontalNodeWidth()
                             + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE),
                             i * (size + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP)) + 1,
                             m_TreeBar->GetHorizontalNodeWidth(),
                             size));
        break;
    case Qt::Vertical:
        item->SetNest(nest);
        item->SetRect(QRectF(m_TreeBar->ScaleByDevice(NestToOffset(nest)) + 1,
                             i * m_TreeBar->GetVerticalNodeHeight()
                             + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE),
                             size - m_TreeBar->ScaleByDevice(NestToOffset(nest)),
                             m_TreeBar->GetVerticalNodeHeight()));
        break;
    }
    AppendToNodeItems(item);
    return item;
}

bool LayerItem::HasItemOf(Node *nd) const {
    foreach(NodeItem *item, m_NodeItems){
        if(item->GetNode() == nd) return true;
    }
    return false;
}

QList<NodeItem*> &LayerItem::GetNodeItems(){
    return m_NodeItems;
}

void LayerItem::AppendToNodeItems(NodeItem *item){
    m_NodeItems.append(item);
    if(!m_ItemFrame.isEmpty()) m_ItemFrame.append(m_FrameCount++);
}

void LayerItem::MoveToFrameOf(NodeItem *item, int index){
    if(m_ItemFrame.isEmpty()) return;
    const bool horizontal = m_TreeBar->orientation() == Qt::Horizontal;
    if(FrameSize() <= 0) return;
    const auto frameStart = [&](NodeItem *other){
        const QPointF at = other->ScheduledPosition();
        return FrameStart(FrameAt((horizontal ? at.x() : at.y()) + GetScroll()));
    };
    NodeItem *there = index >= 0 && index < m_NodeItems.length() ? m_NodeItems[index] : nullptr;
    qreal start;
    if(there && there != item){
        start = frameStart(there);
    } else {
        NodeItem *last = nullptr;
        for(int k = m_NodeItems.length() - 1; k >= 0 && !last; k--)
            if(m_NodeItems[k] != item && !m_NodeItems[k]->IsLeaving()) last = m_NodeItems[k];
        if(!last) return;
        start = frameStart(last) + FrameSize();
    }
    QRectF rect = item->GetRect();
    if(horizontal) rect.moveLeft(start); else rect.moveTop(start);
    item->SetRect(rect);
}

void LayerItem::RemoveFromNodeItems(NodeItem *item){
    if(m_FocusedNode == item) m_FocusedNode = nullptr;
    if(InsertTarget() == item) SetInsertTarget(nullptr);
    const int index = m_NodeItems.indexOf(item);
    if(index == -1) return;
    m_NodeItems.removeAt(index);
    if(index < m_ItemFrame.length()) m_ItemFrame.removeAt(index);
}

Node *LayerItem::EmptyPlaceParent() const {
    return m_DummyNode ? m_DummyNode->GetParent() : nullptr;
}

NodeItem *LayerItem::InsertTarget() const {
    InsertPosition *position = static_cast<InsertPosition*>(m_InsertPosition);
    return position ? position->GetTarget() : nullptr;
}

void LayerItem::SetInsertTarget(NodeItem *item){
    if(InsertPosition *position = static_cast<InsertPosition*>(m_InsertPosition))
        position->SetTarget(item, item ? InsertPosition::LeftOfTarget : InsertPosition::NoWhere);
}

void LayerItem::SwapWithNext(int index){
    m_NodeItems[index]->Slide(1);
    m_NodeItems.swapItemsAt(index, index+1);
}

void LayerItem::SwapWithPrev(int index){
    m_NodeItems[index]->Slide(-1);
    m_NodeItems.swapItemsAt(index-1, index);
}

static void AddTrashEntries(QMenu *menu, TreeBank *tb,
                            const std::function<void(ViewNode*)> &place){
    NodeList trash = TreeBank::GetTrashRoot()->GetChildren();

    QMenu *restoreMenu = menu;

    int max = 20;
    int i = 0;
    int j = 0;

    for(; j < 10; j++, max+=20){
        for(; i < qMin(max, trash.length()); i++){
            ViewNode *t = trash[i]->ToViewNode();
            QAction *restore = new QAction(restoreMenu);
            QString title = t->ReadableTitle();

            restore->setToolTip(PlainToolTip(title));

            if(title.length() > 25)
                title = title.left(25) + QStringLiteral("...");
            restore->setText(title);

            restore->connect
                (restore, &QAction::triggered,
                 [t, tb, place](){
                    place(t);
                    tb->SetCurrent(t);
                });
            restoreMenu->addAction(restore);
        }
        if(i >= trash.length()) break;
        if(j < 9){
            QMenu *child = new QMenu(QObject::tr("More"), restoreMenu);
            restoreMenu->addMenu(child);
            restoreMenu = child;
        }
    }
    QAction *displayTrashTree = new QAction(restoreMenu);
    displayTrashTree->setText(QObject::tr("DisplayTrashTree"));
    displayTrashTree->connect(displayTrashTree, &QAction::triggered,
                              [tb](){ tb->DisplayTrashTree();});
    restoreMenu->addAction(displayTrashTree);
}

void LayerItem::NewViewNode(){
    if(Node *nd = GetNode())
        m_TreeBank->NewViewNode(nd->ToViewNode());
    else if(Node *nd = m_DummyNode->GetParent())
        m_TreeBank->OpenOnSuitableNode(START_URL, true, nd->ToViewNode());
    else
        m_TreeBank->OpenOnSuitableNode(START_URL, true);
}

void LayerItem::timerEvent(QTimerEvent *ev){
    QGraphicsObject::timerEvent(ev);
    if(ev->timerId() == m_ScrollDownTimerId){
        killTimer(m_ScrollDownTimerId);
        m_ScrollDownTimerId = 0;
        AutoScrollDown();
    }
    if(ev->timerId() == m_ScrollUpTimerId){
        killTimer(m_ScrollUpTimerId);
        m_ScrollUpTimerId = 0;
        AutoScrollUp();
    }
}

void LayerItem::dropEvent(QGraphicsSceneDragDropEvent *ev){
    InsertPosition *position = static_cast<InsertPosition*>(m_InsertPosition);
    if(NodeItem *item = position->GetTarget()){
        if(item->boundingRect().intersects(scene()->sceneRect())){
            if(const QMimeData *mime = ev->mimeData()){
                QList<QUrl> urls = Page::MimeDataToUrls(mime, ev->source());
                Node *nd = item->GetNode();
                ViewNode *parent = nd->GetParent()->ToViewNode();
                int index = nd->Index();

                if(position->GetWhere() == InsertPosition::RightOfTarget){
                    index++;
                }
                if(!urls.isEmpty()){
                    m_TreeBank->OpenOnSuitableNode(urls, true, parent, index);
                    ev->setAccepted(true);
                }
            }
        }
    }
    position->SetTarget(nullptr);
    QGraphicsObject::dropEvent(ev);
}

void LayerItem::dragMoveEvent(QGraphicsSceneDragDropEvent *ev){
    InsertPosition *position = static_cast<InsertPosition*>(m_InsertPosition);
    NodeItem *node = nullptr;
    foreach(QGraphicsItem *item, scene()->items(ev->scenePos())){
        node = dynamic_cast<NodeItem*>(item);
        if(node) break;
    }
    if(!node && !m_NodeItems.isEmpty()){
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            if(ev->scenePos().x() < m_NodeItems.first()->boundingRect().center().x())
                node = m_NodeItems.first();
            else if(ev->scenePos().x() > m_NodeItems.last()->boundingRect().center().x())
                node = m_NodeItems.last();
            break;
        case Qt::Vertical:
            if(ev->scenePos().y() < m_NodeItems.first()->boundingRect().center().y())
                node = m_NodeItems.first();
            else if(ev->scenePos().y() > m_NodeItems.last()->boundingRect().center().y())
                node = m_NodeItems.last();
            break;
        }
    }
    if(node){
        InsertPosition::Where where = InsertPosition::NoWhere;
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:

            if(ev->scenePos().x() < node->boundingRect().center().x())
                where = InsertPosition::LeftOfTarget;
            else where = InsertPosition::RightOfTarget;

            if(ev->scenePos().x() < scene()->sceneRect().left()
               + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
                AutoScrollUp();
            else if(ev->scenePos().x() > scene()->sceneRect().right()
                    - m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
                AutoScrollDown();
            else
                AutoScrollStop();
            break;

        case Qt::Vertical:

            if(ev->scenePos().y() < node->boundingRect().center().y())
                where = InsertPosition::LeftOfTarget;
            else where = InsertPosition::RightOfTarget;

            if(ev->scenePos().y() < scene()->sceneRect().top()
               + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
                AutoScrollUp();
            else if(ev->scenePos().y() > scene()->sceneRect().bottom()
                    - m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
                AutoScrollDown();
            else
                AutoScrollStop();
            break;
        }
        position->SetTarget(node, where);
        QGraphicsObject::dragMoveEvent(ev);
        ev->setAccepted(true);
    } else {
        position->SetTarget(nullptr);
        QGraphicsObject::dragMoveEvent(ev);
    }
}

void LayerItem::dragLeaveEvent(QGraphicsSceneDragDropEvent *ev){
    AutoScrollStop();
    static_cast<InsertPosition*>(m_InsertPosition)->SetTarget(nullptr);
    QGraphicsObject::dragLeaveEvent(ev);
}

void LayerItem::mousePressEvent(QGraphicsSceneMouseEvent *ev){
    Q_UNUSED(ev)
}

void LayerItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    if(ev->button() == Qt::RightButton && IsClick(ev)){
        QMenu *menu = m_TreeBar->TreeBarMenu();
        menu->exec(ev->screenPos());
        delete menu;
    }
}

void LayerItem::wheelEvent(QGraphicsSceneWheelEvent *ev){

    const int delta = ev->delta();
    const QPoint pixel = ev->pixelDelta();
    if(!delta && pixel.isNull()) return;
    bool up = delta > 0;

    if(m_TreeBar->GetView()->MouseEventSource() != Qt::MouseEventSynthesizedBySystem){

        if(Application::HasCtrlModifier(ev)){
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal:{
                int width = m_TreeBar->GetHorizontalNodeWidth();
                if(up) width += 5;
                else   width -= 5;
                Cramp(width,
                      m_TreeBar->ScaleByDevice(TREEBAR_HORIZONTAL_NODE_MINIMUM_WIDTH),
                      m_TreeBar->ScaleByDevice(TREEBAR_HORIZONTAL_NODE_MAXIMUM_WIDTH));
                m_TreeBar->SetHorizontalNodeWidth(width);
                break;
            }
            case Qt::Vertical:{
                int height = m_TreeBar->GetVerticalNodeHeight();
                if(up) height += 5;
                else   height -= 5;
                Cramp(height,
                      m_TreeBar->ScaleByDevice(TREE_BAR_TAB_MINIMUM_HEIGHT),
                      m_TreeBar->ScaleByDevice(TREEBAR_VERTICAL_NODE_MAXIMUM_HEIGHT));
                m_TreeBar->SetVerticalNodeHeight(height);
                break;
            }
            }
            return;

        } else if(TreeBar::ScrollToSwitchNode()){
            NodeList siblings = m_Node->GetSiblings();
            int index = siblings.indexOf(m_Node);
            if(up){
                if(index >= 1)
                    m_TreeBank->SetCurrent(siblings[index-1]);
            } else {
                if(index < siblings.length()-1)
                    m_TreeBank->SetCurrent(siblings[index+1]);
            }
            return;
        }
    }

    if(!TreeBar::EnableAnimation()){

        const qreal notches = delta / 120.0;
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            Scroll(-m_TreeBar->GetHorizontalNodeWidth() * notches);
            break;
        case Qt::Vertical:
            Scroll(-m_TreeBar->GetVerticalNodeHeight() * 3.0 * notches);
            break;
        }
    } else {

        Scroll(pixel.isNull() ? -delta
               : m_TreeBar->ScaleByDevice(static_cast<qreal>
                     (qAbs(pixel.x()) > qAbs(pixel.y()) ? -pixel.x() : -pixel.y())));
    }
}

NodeItem::NodeItem(TreeBank *tb, TreeBar *bar, Node *nd, QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    m_TreeBank = tb;
    m_TreeBar = bar;
    m_Node = nd;
    m_Nest = 0;
    m_IsFocused = static_cast<LayerItem*>(parent)->GetNode() == nd;
    m_IsHovered = false;
    m_HoveredTimerId = 0;
    m_ButtonState = NotHovered;
    m_TargetPosition = QPoint();
    m_Animation = new QPropertyAnimation(this, "rect", this);
    m_Animation->setDuration(200);
    m_Animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_Animation, &QPropertyAnimation::finished,
            this, &NodeItem::ResetTargetPosition);

    setFlag(QGraphicsItem::ItemIsSelectable);
    setFlag(QGraphicsItem::ItemIsMovable);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges);
    setAcceptHoverEvents(true);
    if(m_IsFocused)
        setZValue(FOCUSED_NODE_LAYER);
    else
        setZValue(NORMAL_NODE_LAYER);

}

NodeItem::~NodeItem(){}

QRectF NodeItem::ThumbnailRect(const QRectF &bound) const {
    QRectF rect = bound;
    rect.setLeft(rect.left() + m_TreeBar->ScaleByDevice(3));
    rect.setRight(rect.right() - m_TreeBar->ScaleByDevice(3));
    rect.setTop(rect.top() + m_TreeBar->ScaleByDevice(3));
    rect.setBottom(rect.bottom() - m_TreeBar->ScaleByDevice(3)
                   - m_TreeBar->ScaleByDevice(22));
    return rect;
}

QRect NodeItem::TitleBandRect(const QRectF &bound) const {
    const QRectF thumbnail = ThumbnailRect(bound);
    const bool showImage =
        thumbnail.isValid() &&
        thumbnail.height() >= m_TreeBar->ScaleByDevice(TREE_BAR_TAB_MINIMUM_IMAGE_HEIGHT);

    QRect rect = bound.toRect();
    if(showImage)
        rect.setTop(qMax(rect.top() + 2,
                         rect.bottom() - m_TreeBar->ScaleByDevice(21)));
    else
        rect.setTop(rect.top() + 2);
    rect.setBottom(rect.bottom() - 2);
    const int padding = m_TreeBar->ScaleByDevice(TREE_BAR_TAB_PADDING);
    rect.setLeft(rect.left() + padding);
    rect.setRight(rect.right() - padding);
    return rect;
}

QRectF NodeItem::TitleTextRect(const QRectF &bound, const QRect &titleBand) const {
    QRectF rect = bound.intersected(QRectF(titleBand));
    rect.translate(0, -m_TreeBar->ScaleByDevice(1));
    return bound.intersected(rect);
}

QRect NodeItem::CenteredIconRect(const QRect &area, const QSize &size){
    return area.intersected
        (QRect(QPoint(area.left(),
                      area.top() + (area.height() - size.height()) / 2),
               size));
}

void NodeItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(option) Q_UNUSED(widget)

    if(!m_Node) return;

    QRectF bound = boundingRect();
    QRectF realRect = bound.translated(pos());

    if(!scene() || !realRect.intersects(scene()->sceneRect()) ||
       (isSelected() && m_TreeBar->TabWindowVisible())) return;

    const qreal ratio = TransitionRatio();
    if(ratio <= 0) return;

    painter->save();

    if(ratio < 1) painter->setOpacity(painter->opacity() * ratio);
    const qreal baseOpacity = painter->opacity();

    View *view = m_Node->GetView();
    bool isDir = m_Node->IsDirectory();
    const bool isCurrent = m_TreeBank && m_Node == m_TreeBank->GetCurrentViewNode();
    bool contrast = Application::EnableTransparentWindow() && m_IsFocused && !isCurrent;
    const auto drawCurrentAccent = [&]{
        if(!isCurrent) return;
        QRectF accent = bound;
        const qreal thickness = m_TreeBar->ScaleByDevice(3);
        if(m_TreeBar->orientation() == Qt::Horizontal)
            accent.setHeight(qMin(thickness, bound.height()));
        else
            accent.setWidth(qMin(thickness, bound.width()));
        painter->fillRect(accent, Theme::Brush(Theme::BarTabCurrentAccent));
    };

    const QRectF image_rect = ThumbnailRect(bound);
    const bool showImage =
        image_rect.isValid() &&
        image_rect.height() >= m_TreeBar->ScaleByDevice(TREE_BAR_TAB_MINIMUM_IMAGE_HEIGHT);

    QRect title_rect = TitleBandRect(bound);

    if(m_IsHovered){
        if(TreeBar::EnableCloseButton())
            title_rect.setRight(title_rect.right() - m_TreeBar->ScaleByDevice(18));
        if(TreeBar::EnableCloneButton())
            title_rect.setRight(title_rect.right() - m_TreeBar->ScaleByDevice(18));
    }

    bool muted = false;
    bool audible = false;
    if(view){
        muted = view->IsAudioMuted();
        audible = view->RecentlyAudible();
    }

    const auto pickIcon = [&](bool &internal) -> QIcon {
        QIcon icon;

        static QIcon blank    = Theme::Icon(QStringLiteral(":/resources/blank.png"));
        static QIcon page     = Theme::Icon(QStringLiteral(":/resources/page.png"));
        static QIcon folder   = Theme::Icon(QStringLiteral(":/resources/folder.png"));
        static QIcon folded   = Theme::Icon(QStringLiteral(":/resources/folded.png"));
        static QIcon unfolded = Theme::Icon(QStringLiteral(":/resources/unfolded.png"));

        static QIcon blankw    = Theme::Icon(QStringLiteral(":/resources/blankw.png"));
        static QIcon pagew     = Theme::Icon(QStringLiteral(":/resources/pagew.png"));
        static QIcon folderw   = Theme::Icon(QStringLiteral(":/resources/folderw.png"));
        static QIcon foldedw   = Theme::Icon(QStringLiteral(":/resources/foldedw.png"));
        static QIcon unfoldedw = Theme::Icon(QStringLiteral(":/resources/unfoldedw.png"));

        bool foldable = m_TreeBar->orientation() == Qt::Vertical;
        bool isFolded = m_Node->GetFolded();
        internal = false;
        if(view){
            icon = view->GetIcon();
        }
        if(Theme::IsNoIcon(icon)){
            icon = m_Node->GetIcon();
        }
        if(Theme::IsNoIcon(icon)){
            if(contrast != Theme::IsDark())
                icon  = !isDir ? (view ? pagew : blankw) : !foldable ? folderw : isFolded ? foldedw : unfoldedw;
            else icon = !isDir ? (view ? page  : blank)  : !foldable ? folder  : isFolded ? folded  : unfolded;
            internal = true;
        }
        return icon;
    };

    if(m_IsTile){
        const qreal margin = m_TreeBar->ScaleByDevice(2);
        const QRectF plate = bound.adjusted(margin, margin, -margin, -margin);
        const qreal radius = m_TreeBar->ScaleByDevice(TILE_CORNER_RADIUS);
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(Theme::Brush(isCurrent ? Theme::BarTabCurrentBackground
                                       : m_IsHovered ? Theme::BarTabTranslucentHovered
                                       : Theme::BarPlaceholderPage));
        painter->drawRoundedRect(plate, radius, radius);
        if(isCurrent){
            painter->setPen(QPen(Theme::Color(Theme::BarTabCurrentAccent), m_TreeBar->ScaleByDevice(2)));
            painter->setBrush(Qt::NoBrush);
            const QRectF ring = plate.adjusted(1, 1, -1, -1);
            painter->drawRoundedRect(ring, radius, radius);
        }
        bool internal = false;
        const QIcon icon = pickIcon(internal);
        const int side = qBound(m_TreeBar->ScaleByDevice(16),
                                static_cast<int>(qMin(plate.width(), plate.height()) / 2),
                                m_TreeBar->ScaleByDevice(24));
        const QPixmap pixmap = icon.pixmap(QSize(side, side), (view || isDir) ? QIcon::Normal : QIcon::Disabled);
        if(pixmap.width() > 2){
            const QRect at(qRound(plate.center().x() - side / 2.0), qRound(plate.center().y() - side / 2.0), side, side);
            painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
            if(muted || audible) painter->setOpacity(baseOpacity * 0.66);
            painter->drawPixmap(at, pixmap, QRect(QPoint(), pixmap.size()));
        }
        painter->restore();
        return;
    }

    {
        if(isCurrent){
            painter->setBrush(Theme::Brush(Theme::BarTabCurrentBackground));
            painter->setPen(Qt::NoPen);
        } else if(Application::EnableTransparentWindow()){
            painter->setBrush(Theme::Brush(m_IsFocused
                                           ? (m_IsHovered ? Theme::BarTabTranslucentFocusedHovered
                                                          : Theme::BarTabTranslucentFocused)
                                           : (m_IsHovered ? Theme::BarTabTranslucentHovered
                                                          : Theme::BarTabTranslucent)));
            painter->setPen(Qt::NoPen);
        } else {
            painter->setBrush(Theme::Brush(Theme::BarBackground));
            painter->setPen(Qt::NoPen);
        }
        QRectF rect = bound;
        if(!Application::EnableTransparentWindow()){
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal: rect.setBottom(rect.bottom() + 1); break;
            case Qt::Vertical:   rect.setRight(rect.right() + 1);   break;
            }
        }
        painter->drawRect(rect);
    }

    if(!title_rect.isValid()){ drawCurrentAccent(); painter->restore(); return;}

    if(showImage){
        QImage image = m_Node->VisibleImage();

        if(!image.isNull()){
            QRectF source = QRectF(0, 0,
                                   image.width(),
                                   image.width() * image_rect.height() / image_rect.width());
            painter->drawImage(image_rect, image, source);
        } else {
            Theme::DrawEmptyThumbnail(painter, image_rect,
                                      isDir ? Theme::BarPlaceholderDirectory
                                            : Theme::BarPlaceholderPage,
                                      Theme::BarPlaceholderText, isDir);
        }
    }

    {
        bool internal = false;
        QIcon icon = pickIcon(internal);

        QSize iconSize = m_TreeBar->ScaleByDevice(QSize(16, 16));
        QPixmap pixmap = icon.pixmap(iconSize, (view || isDir) ? QIcon::Normal : QIcon::Disabled);

        if(title_rect.isValid() && pixmap.width() > 2){
            QRect iconRect = CenteredIconRect(title_rect, iconSize);
            if(contrast && !internal){
                painter->setBrush(Theme::Brush(Theme::BarIconBackdrop));
                painter->setPen(Qt::NoPen);
                painter->drawRect(QRect(iconRect.topLeft() - QPoint(1, 1),
                                        iconRect.size() + QSize(2, 2)));
            }
            if(muted || audible) painter->setOpacity(baseOpacity * 0.66);
            painter->drawPixmap(iconRect, pixmap, QRect(QPoint(), pixmap.size()));
            if(muted || audible) painter->setOpacity(baseOpacity);
            title_rect.setLeft(title_rect.left() + m_TreeBar->ScaleByDevice(20));
        }
    }

    {
        painter->setPen(Theme::Pen(contrast ? Theme::BarTitleTextContrast
                                           : Theme::BarTitleText));
        painter->setBrush(Qt::NoBrush);
        painter->setFont(TreeBarTitleFont());
        if(title_rect.isValid()){
            painter->drawText(TitleTextRect(bound, title_rect),
                              Qt::AlignLeft | Qt::AlignVCenter,
                              m_Node->ReadableTitle());
        }
    }

    if(m_IsHovered){
        painter->setBrush(Theme::Brush(Application::EnableTransparentWindow() && !isCurrent
                                       ? (m_IsFocused ? Theme::BarTabHoverOverlayTranslucentFocused
                                                      : Theme::BarTabHoverOverlayTranslucent)
                                       : Theme::BarTabHoverOverlay));
        painter->setPen(Qt::NoPen);
        QRectF rect = bound;
        if(!Application::EnableTransparentWindow()){
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal: rect.setBottom(rect.bottom() + 1); break;
            case Qt::Vertical:   rect.setRight(rect.right() + 1);   break;
            }
        }
        painter->drawRect(rect);
    }

    const auto drawButton = [&](const QString &path, ButtonState hovered, ButtonState pressed,
                                const QRectF &chip, const QRect &icon){
        const QPixmap &pixmap = Theme::Pixmap(path, Theme::BarIcon);

        if(m_ButtonState == hovered || m_ButtonState == pressed || contrast){
            painter->setBrush(Theme::Brush(m_ButtonState == hovered ? Theme::BarButtonHovered :
                                           m_ButtonState == pressed ? Theme::BarButtonPressed :
                                                                      Theme::BarButtonBackdrop));
            painter->setPen(Qt::NoPen);
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->drawRoundedRect(bound.intersected(chip),
                                     m_TreeBar->ScaleByDevice(CHIP_CORNER_RADIUS),
                                     m_TreeBar->ScaleByDevice(CHIP_CORNER_RADIUS));
            painter->setRenderHint(QPainter::Antialiasing, false);
        }
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter->drawPixmap(bound.intersected(icon),
                            pixmap, QRect(QPoint(), pixmap.size()));
        painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    };

    if(m_Node->IsPinned()) Theme::DrawPinnedMark(painter, bound, m_TreeBar->ScaleByDevice(8.0));

    if(TreeBar::EnableCloseButton() && m_IsHovered)
        drawButton(QStringLiteral(":/resources/treebar/close.png"), CloseHovered, ClosePressed,
                   CloseButtonRect(), CloseIconRect());

    if(TreeBar::EnableCloneButton() && m_IsHovered)
        drawButton(QStringLiteral(":/resources/treebar/clone.png"), CloneHovered, ClonePressed,
                   CloneButtonRect(), CloneIconRect());

    if(muted || audible){
        if(m_ButtonState == SoundHovered || m_ButtonState == SoundPressed){
            painter->setBrush(Theme::Brush(m_ButtonState == SoundHovered ? Theme::BarButtonHovered :
                                           Theme::BarButtonPressed, 100));
            painter->setPen(Qt::NoPen);
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->drawRoundedRect(bound.intersected(SoundButtonRect()),
                                     m_TreeBar->ScaleByDevice(CHIP_CORNER_RADIUS),
                                     m_TreeBar->ScaleByDevice(CHIP_CORNER_RADIUS));
            painter->setRenderHint(QPainter::Antialiasing, false);
        }
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        if(muted){
            const QPixmap &muted_ = Theme::Pixmap(QStringLiteral(":/resources/treebar/muted.png"),
                                        Theme::BarIcon);
            painter->drawPixmap(bound.intersected(SoundIconRect()),
                                muted_, QRect(QPoint(), muted_.size()));
        } else if(audible){
            const QPixmap &audible_ = Theme::Pixmap(QStringLiteral(":/resources/treebar/audible.png"),
                                          Theme::BarIcon);
            painter->drawPixmap(bound.intersected(SoundIconRect()),
                                audible_, QRect(QPoint(), audible_.size()));
        }
        painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    }

    if(!Application::EnableTransparentWindow() && m_IsFocused && !isCurrent){
        painter->setPen(Theme::Pen(Theme::BarBorder));
        painter->setBrush(Qt::NoBrush);
        QRectF rect = bound;
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            rect.setRight(rect.right() - 1);
            painter->drawLine(rect.bottomLeft(),
                              rect.topLeft());
            painter->drawLine(rect.topLeft(),
                              rect.topRight());
            painter->drawLine(rect.topRight(),
                              rect.bottomRight());
            break;
        case Qt::Vertical:
            rect.setBottom(rect.bottom() - 1);
            painter->drawLine(rect.topRight(),
                              rect.topLeft());
            painter->drawLine(rect.topLeft(),
                              rect.bottomLeft());
            painter->drawLine(rect.bottomLeft(),
                              rect.bottomRight());
            break;
        }
    }

    drawCurrentAccent();
    painter->restore();
}

QRectF NodeItem::boundingRect() const {
    if(isSelected() || !Layer()) return m_Rect;
    QRectF rect = m_Rect;
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:
        rect.moveLeft(rect.left() - static_cast<int>(Layer()->GetScroll()));
        return rect;
    case Qt::Vertical:
        rect.moveTop(rect.top() - static_cast<int>(Layer()->GetScroll()));
        return rect;
    }
    return m_Rect;
}

int NodeItem::CloneSlot(){
    return TreeBar::EnableCloseButton() ? 1 : 0;
}

QRectF NodeItem::RightChipRect(int slot) const {
    const QRectF bound = boundingRect();
    const int size = m_TreeBar->ScaleByDevice(16);
    const QRect centred = CenteredIconRect(TitleBandRect(bound), QSize(size, size));
    return QRectF(QPointF(bound.right() - m_TreeBar->ScaleByDevice(19)
                          - slot * m_TreeBar->ScaleByDevice(18),
                          centred.top()),
                  QSizeF(size, size));
}

QRectF NodeItem::CloseButtonRect() const {
    if(!TreeBar::EnableCloseButton() || m_IsTile) return QRectF();
    return RightChipRect(0);
}

QRectF NodeItem::CloneButtonRect() const {
    if(!TreeBar::EnableCloneButton() || m_IsTile) return QRectF();
    return RightChipRect(CloneSlot());
}

QRectF NodeItem::SoundButtonRect() const {
    if(m_IsTile) return QRectF();
    View *view = m_Node->GetView();
    if(!view || (!view->IsAudioMuted() && !view->RecentlyAudible())) return QRectF();
    return SoundChipRect();
}

QRectF NodeItem::SoundChipRect() const {
    const QRectF bound = boundingRect();
    const int size = m_TreeBar->ScaleByDevice(16);
    const QRect centred = CenteredIconRect(TitleBandRect(bound), QSize(size, size));
    return QRectF(QPointF(bound.left() + m_TreeBar->ScaleByDevice(4),
                          centred.top()),
                  QSizeF(size, size));
}

QRect NodeItem::IconInChip(const QRectF &chip, const QSize &size){
    const QRect area = chip.toRect();
    return QRect(QPoint(area.left() + (area.width() - size.width()) / 2,
                        area.top() + (area.height() - size.height()) / 2),
                 size);
}

QRect NodeItem::RightIconRect(int slot) const {
    const QSize size(m_TreeBar->ScaleByDevice(10),
                     m_TreeBar->ScaleByDevice(10));
    return IconInChip(RightChipRect(slot), size);
}

QRect NodeItem::CloseIconRect() const {
    return RightIconRect(0);
}

QRect NodeItem::CloneIconRect() const {
    return RightIconRect(CloneSlot());
}

QRect NodeItem::SoundIconRect() const {
    const QSize size(m_TreeBar->ScaleByDevice(10),
                     m_TreeBar->ScaleByDevice(10));
    return IconInChip(SoundChipRect(), size);
}

int NodeItem::GetNest() const {
    return m_Nest;
}

void NodeItem::SetNest(int nest){
    m_Nest = nest;
}

void NodeItem::SetFocused(bool focused){
    m_IsFocused = focused;
    if(IsLeaving()) return;
    if(focused) Layer()->SetFocusedNode(this);
    if(zValue() == DRAGGING_NODE_LAYER && IsLocked()) return;

    if(focused){
        setZValue(FOCUSED_NODE_LAYER);
    } else if(zValue() != DRAGGING_NODE_LAYER){
        setZValue(NORMAL_NODE_LAYER);
    }
}

QRectF NodeItem::GetRect() const {
    return m_Rect;
}

void NodeItem::AnimateRect(const QRectF &from, const QRectF &to){
    m_Animation->setStartValue(from);
    m_Animation->setEndValue(to);
    m_Animation->start();
    m_Animation->setCurrentTime(16);
}

bool NodeItem::IsLeaving() const {
    return zValue() == DELETED_NODE_LAYER;
}

void NodeItem::SetTile(bool tile){
    if(m_IsTile == tile) return;
    m_IsTile = tile;
    UpdateTileToolTip();
    update();
}

void NodeItem::UpdateTileToolTip(){
    const QString tip = m_IsTile && m_Node ? m_Node->GetTitle().split(QStringLiteral(";")).first() : QString();
    if(toolTip() != tip) setToolTip(tip);
}

void NodeItem::SetRect(QRectF rect){
    m_Rect = rect;
    if(Layer()) Layer()->update();
}

void NodeItem::SetTargetPosition(QPointF pos){
    m_TargetPosition = pos;
}

LayerItem *NodeItem::Layer() const {
    return static_cast<LayerItem*>(parentItem());
}

Node *NodeItem::GetNode() const {
    return m_Node;
}

QPropertyAnimation *NodeItem::GetAnimation() const {
    return m_Animation;
}

bool NodeItem::IsLocked() const {
    return m_Animation->state() == QAbstractAnimation::Running;
}

void NodeItem::SetButtonState(ButtonState state){
    if(m_ButtonState != state){
        m_ButtonState = state;
        update();
    }
}

void NodeItem::SetHoveredWithItem(bool hovered){
    if(m_Node && m_Node->IsDirectory() && m_IsHovered != hovered){
        m_IsHovered = hovered;
        if(m_IsHovered){
            m_HoveredTimerId = startTimer(500);
        } else {
            killTimer(m_HoveredTimerId);
            m_HoveredTimerId = 0;
        }
        update();
    }
}

void NodeItem::UnfoldDirectory(){
    int previousHeight = m_TreeBar->GetHorizontalNodeHeight();
    NodeItem *focused = Layer()->GetFocusedNode();
    NodeItem *selected = nullptr;

    QList<LayerItem*> &layers = m_TreeBar->GetLayerList();
    int index = layers.indexOf(Layer());
    m_TreeBar->ClearLowerLayer(index);
    Layer()->SetNode(GetNode());
    foreach(NodeItem *item, Layer()->GetNodeItems()){
        if(item->isSelected()){
            selected = item;
            item->setSelected(false);
        }
        item->SetFocused(item == this);
    }
    Node *primary = m_Node->GetPrimary();
    if(focused && primary == focused->GetNode()) primary = nullptr;
    LayerItem *layer = new LayerItem(m_TreeBank, m_TreeBar, primary, m_Node);
    layers << layer;
    scene()->addItem(layer);
    NodeList list = m_Node->GetChildren();
    int i = index + 1;
    bool skipped = false;
    for(int j = 0; j < list.length(); j++){
        if(selected && selected->GetNode() == list[j]){
            skipped = true;
        } else if(skipped){
            layer->CreateNodeItem(list[j], i, j-1, 0, previousHeight);
        } else {
            layer->CreateNodeItem(list[j], i, j, 0, previousHeight);
        }
    }
    layer->Adjust();
    if(selected) Layer()->SetFocusedNode(selected);
    m_TreeBar->resize(m_TreeBar->width(),
                      (previousHeight + m_TreeBar->ScaleByDevice(TREEBAR_LAYER_GAP)) * layers.length()
                      + m_TreeBar->ScaleByDevice(TREEBAR_GRIP_THICKNESS));
    m_TreeBar->Adjust();
    layer->SetFocusedNode(focused);
    if(selected) selected->setSelected(true);
}

bool NodeItem::OutOfSight(const QRectF &rect, bool alongTheScroll) const {
    if(!Layer() || !scene()) return false;
    QRectF sight = scene()->sceneRect();
    qreal from = Layer()->GetScroll();
    qreal to = from;
    if(alongTheScroll && Layer()->IsLocked() &&
       Layer()->GetAnimation()->easingCurve() == QEasingCurve::OutCubic){
        const qreal end = Layer()->GetAnimation()->endValue().toReal();
        from = qMin(from, end);
        to = qMax(to, end);
    }
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:
        sight.adjust(from - sight.width(), 0, to + sight.width(), 0);
        return rect.right() < sight.left() || rect.left() > sight.right();
    case Qt::Vertical:
        sight.adjust(0, from - sight.height(), 0, to + sight.height());
        return rect.bottom() < sight.top() || rect.top() > sight.bottom();
    }
    return false;
}

void NodeItem::OnCreated(QRectF target, QRectF start){
    if(TreeBar::EnableAnimation() && !OutOfSight(target)){
        m_Animation->setEndValue(target);
        if(start.isNull()){
            switch(m_TreeBar->orientation()){
            case Qt::Horizontal: target.setWidth(0);  break;
            case Qt::Vertical:   target.setHeight(0); break;
            }
        }
        m_Animation->setStartValue(start.isNull() ? target : start);
        m_Animation->start();
        m_Animation->setCurrentTime(16);
    } else {
        m_Animation->stop();
        SetRect(target);
    }
}

void NodeItem::StayUnderWhileGrowing(){
    if(m_Animation->state() != QAbstractAnimation::Running) return;
    setZValue(UNFOLDING_NODE_LAYER);
    connect(m_Animation, &QPropertyAnimation::finished, this, [this](){
        if(zValue() == UNFOLDING_NODE_LAYER)
            setZValue(m_IsFocused ? FOCUSED_NODE_LAYER : NORMAL_NODE_LAYER);
    }, Qt::SingleShotConnection);
}

qreal NodeItem::TransitionRatio() const {
    if(m_Animation->state() != QAbstractAnimation::Running) return 1;
    qreal extent = 0;
    qreal whole = 0;
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:
        extent = m_Rect.width();
        whole = m_TreeBar->GetHorizontalNodeWidth();
        break;
    case Qt::Vertical:
        extent = m_Rect.height();
        whole = m_TreeBar->GetVerticalNodeHeight();
        break;
    }
    if(m_IsTile && !m_TileSlot.isNull())
        whole = m_TreeBar->orientation() == Qt::Horizontal ? m_TileSlot.width() : m_TileSlot.height();
    if(whole <= 0) return 1;
    return qBound(0.0, extent / whole, 1.0);
}

void NodeItem::OnDeleted(QRectF target, QRectF start){
    NodeItem *item = this;
    LayerItem *layer = Layer();
    if(IsLeaving()) return;
    setZValue(DELETED_NODE_LAYER);
    if(TreeBar::EnableAnimation() &&
       (m_Animation->state() == QAbstractAnimation::Running ||
        !OutOfSight(start.isNull() ? m_Rect : start, false))){

        m_Animation->setStartValue(start.isNull() ? m_Rect : start);
        if(m_Animation->state() == QAbstractAnimation::Running &&
           m_Animation->endValue().isValid()){
            target.moveTopLeft(m_Animation->endValue().toRectF().topLeft());
        }
        m_Animation->setEndValue(target);
        m_Animation->start();
        m_Animation->setCurrentTime(16);
        connect(m_Animation, &QPropertyAnimation::finished,
                this, &QObject::deleteLater);
        connect(m_Animation, &QPropertyAnimation::finished,
                layer, [item, layer](){
                    layer->RemoveFromNodeItems(item);
                    layer->SetScroll(layer->GetScroll());
                });
    } else {
        SetRect(target);
        deleteLater();
        connect(this, &QObject::destroyed,
                layer, [item, layer](){
                    layer->RemoveFromNodeItems(item);
                    layer->SetScroll(layer->GetScroll());
                });
    }
}

void NodeItem::ForgetNode(){
    if(!m_Node) return;
    if(LayerItem *layer = Layer()) layer->RemoveFromNodeItems(this);
    m_Node = nullptr;

    if(m_Animation){
        m_Animation->stop();
        m_Animation->disconnect();
    }
    disconnect(this, &QObject::destroyed, nullptr, nullptr);
    if(m_HoveredTimerId){
        killTimer(m_HoveredTimerId);
        m_HoveredTimerId = 0;
    }

    setSelected(false);
    setAcceptHoverEvents(false);
    hide();

    deleteLater();
}

void NodeItem::OnNestChanged(){
    QRectF rect = m_Rect;

    if(TreeBar::EnableAnimation()){
        const QRectF from = rect;
        rect.setLeft(m_TreeBar->ScaleByDevice(NestToOffset(m_Nest)) + 1);
        AnimateRect(from, rect);
    } else {
        rect.setLeft(m_TreeBar->ScaleByDevice(NestToOffset(m_Nest)) + 1);
        SetRect(rect);
    }
}

void NodeItem::OnUngrabbed(){
    QPointF centre = m_Rect.center() + pos();
    if(m_TreeBar->orientation() == Qt::Horizontal) centre.rx() -= static_cast<int>(Layer()->GetScroll());
    else                                           centre.ry() -= static_cast<int>(Layer()->GetScroll());
    bool toSlot = false;
    if(m_IsTile && !m_TileSlot.isNull() && Layer()->OverOwnRun(this, nullptr, nullptr, &centre)){
        toSlot = true;
    } else if(m_IsTile && m_Node){
        Layer()->setZValue(0);
        Node *dir = nullptr;
        NodeList list;
        if(TileDropOrder(Layer()->mapToScene(centre), dir, list)){
            ungrabMouse();
            if(TreeBank::SetChildrenOrder(dir, list)) return;
        }
        toSlot = !m_TileSlot.isNull();
    }

    if(!TreeBar::EnableAnimation()){
        Layer()->ApplyChildrenOrder();
        return;
    }

    QList<NodeItem*> items = Layer()->GetNodeItems();
    int index = items.indexOf(this);
    QRectF target = m_Rect;
    const bool afterTile = index >= 1 && items[index-1]->IsTile();
    if(toSlot){
        target = m_TileSlot;
    } else if(afterTile){
        NodeItem *item = items[index-1];
        const QPointF at = item->m_TargetPosition.isNull() ? item->m_Rect.topLeft() : item->m_TargetPosition;
        if(m_TreeBar->orientation() == Qt::Horizontal)
            target.moveLeft(Layer()->FrameStart(Layer()->FrameAt(at.x()) + 1));
        else
            target.moveTop(Layer()->FrameStart(Layer()->FrameAt(at.y()) + 1));
    } else if(index >= 1){
        NodeItem *item = items[index-1];
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            target.moveLeft((item->m_TargetPosition.isNull()
                             ? item->m_Rect.left()
                             : item->m_TargetPosition.x())
                            + m_TreeBar->GetHorizontalNodeWidth());
            break;
        case Qt::Vertical:
            target.moveTop((item->m_TargetPosition.isNull()
                            ? item->m_Rect.top()
                            : item->m_TargetPosition.y())
                           + m_TreeBar->GetVerticalNodeHeight());
            break;
        }
    } else if(index < items.length()-1){
        NodeItem *item = items[index+1];
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            target.moveLeft((item->m_TargetPosition.isNull()
                             ? item->m_Rect.left()
                             : item->m_TargetPosition.x())
                            - m_TreeBar->GetHorizontalNodeWidth());
            break;
        case Qt::Vertical:
            target.moveTop((item->m_TargetPosition.isNull()
                            ? item->m_Rect.top()
                            : item->m_TargetPosition.y())
                           - m_TreeBar->GetVerticalNodeHeight());
            break;
        }
    }

    if(m_TreeBar->orientation() == Qt::Vertical &&
       m_Animation->state() == QAbstractAnimation::Running &&
       m_Animation->endValue().isValid()){
        target.setLeft(m_Animation->endValue().toRectF().left());
    }
    m_Rect.translate(pos());
    setSelected(false);
    setPos(QPointF());
    setZValue(DRAGGING_NODE_LAYER);
    AnimateRect(m_Rect, target);
    connect(m_Animation, &QPropertyAnimation::finished,
            this, &NodeItem::ApplySiblingsOrder);

    Layer()->LockWhileAnimating();
}

bool NodeItem::TileDropOrder(const QPointF &at, Node *&dir, NodeList &list) const {
    if(!m_Node) return false;
    const auto atEndOf = [&](Node *folder){
        dir = folder;
        list = folder->GetChildren();
        list.removeOne(m_Node);
        list.append(m_Node);
        return true;
    };
    NodeItem *over = nullptr;
    LayerItem *layer = nullptr;
    for(QGraphicsItem *item : scene()->items(at)){
        NodeItem *other = dynamic_cast<NodeItem*>(item);
        if(!over && other && other != this && other->GetNode() && !other->IsLeaving())
            over = other;
        if(!layer) layer = dynamic_cast<LayerItem*>(item);
    }
    if(!over && m_TreeBar->orientation() == Qt::Vertical){
        LayerItem *own = Layer();
        if(own && own->FrameSize() > 0){
            const int frame = static_cast<int>(own->FrameAt(own->mapFromScene(at).y() + own->GetScroll()));
            const QList<NodeItem*> &items = own->GetNodeItems();
            for(int k = 0; k < items.length(); k++){
                NodeItem *other = items[k];
                if(other == this || !other->GetNode() || other->IsLeaving() ||
                   own->FrameOf(k) != frame) continue;
                if(!other->IsTile()){ over = other; break;}
                Node *folder = other->GetNode()->GetParent();
                if(!folder || folder == m_Node->GetParent()) return false;
                return atEndOf(folder);
            }
        }
    }
    if(!over){
        Node *folder = nullptr;
        if(layer && layer != Layer())
            folder = layer->GetNode() ? layer->GetNode()->GetParent() : layer->EmptyPlaceParent();
        if(!folder || folder == m_Node->GetParent() || TreeBank::IsTrash(folder)) return false;
        return atEndOf(folder);
    }
    Node *target = over->GetNode();
    if(!over->IsTile() && target->IsDirectory()){
        dir = target;
        list = target->GetChildren();
        list.removeOne(m_Node);
        list.prepend(m_Node);
        return true;
    }
    if(target->GetParent() && target->GetParent() != m_Node->GetParent()){
        dir = target->GetParent();
        list = target->GetSiblings();
        list.insert(list.indexOf(target) + 1, m_Node);
        return true;
    }
    return false;
}

void NodeItem::Slide(int step){
    if(TreeBar::EnableAnimation()){
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            if(m_TargetPosition.isNull()) m_TargetPosition = m_Rect.topLeft();
            m_TargetPosition.rx() += m_TreeBar->GetHorizontalNodeWidth() * step;
            break;
        case Qt::Vertical:
            if(m_TargetPosition.isNull()) m_TargetPosition = m_Rect.topLeft();
            m_TargetPosition.ry() += m_TreeBar->GetVerticalNodeHeight() * step;
            break;
        }
        QRectF rect = QRectF(m_TargetPosition, m_Rect.size());
        if(m_Animation->state() != QAbstractAnimation::Running &&
           OutOfSight(m_Rect) && OutOfSight(rect)){
            m_TargetPosition = QPointF();
            SetRect(rect);
            return;
        }
        m_Animation->setStartValue(m_Rect);
        if(m_Animation->state() == QAbstractAnimation::Running &&
           m_Animation->endValue().isValid()){
            rect.setSize(m_Animation->endValue().toRectF().size());
            if(rect.top() == DBL_MAX || rect.left() == DBL_MAX)
                rect.moveTopLeft(m_Animation->endValue().toRectF().topLeft());
        }
        m_Animation->setEndValue(rect);
        m_Animation->start();
        m_Animation->setCurrentTime(16);
    } else {
        QRectF rect = m_Rect;
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            rect.moveLeft(rect.left() + m_TreeBar->GetHorizontalNodeWidth() * step);
            SetRect(rect);
            break;
        case Qt::Vertical:
            rect.moveTop(rect.top() + m_TreeBar->GetVerticalNodeHeight() * step);
            SetRect(rect);
            break;
        }
    }
}

QVariant NodeItem::itemChange(GraphicsItemChange change, const QVariant &value){
    if(change == ItemPositionChange && scene()){
        QPointF newPos = value.toPointF();
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            Cramp(newPos.rx(),
                  -boundingRect().left() + qreal(m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE)),
                  -boundingRect().left() - qreal(m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
                  + scene()->sceneRect().width()
                  - (m_IsTile ? m_Rect.width() : m_TreeBar->GetHorizontalNodeWidth()));
            if(m_IsTile){
                const QRectF bar = scene()->sceneRect();
                Cramp(newPos.ry(), bar.top() - m_Rect.top(), bar.bottom() - m_Rect.bottom());
            } else {
                newPos.setY(0);
            }
            break;
        case Qt::Vertical:
            Cramp(newPos.ry(),
                  -boundingRect().top() + qreal(m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE)),
                  -boundingRect().top() - qreal(m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
                  + scene()->sceneRect().height()
                  - (m_IsTile ? m_Rect.height() : m_TreeBar->GetVerticalNodeHeight()));
            if(m_IsTile){
                Cramp(newPos.rx(), -m_Rect.left(),
                      m_TreeBar->GetVerticalNodeWidth() + 1 - m_Rect.right());
            } else {
                newPos.setX(0);
            }
            break;
        }
        return newPos;
    }
    if(change == ItemSelectedChange && scene() && !IsLeaving() &&
       !(zValue() == DRAGGING_NODE_LAYER && IsLocked())){
        if(value.toBool()){
            setZValue(DRAGGING_NODE_LAYER);
        } else if(m_IsFocused){
            setZValue(FOCUSED_NODE_LAYER);
        } else {
            setZValue(NORMAL_NODE_LAYER);
        }
    }
    return QGraphicsObject::itemChange(change, value);
}

void NodeItem::timerEvent(QTimerEvent *ev){
    if(ev->timerId() == m_HoveredTimerId){

        killTimer(m_HoveredTimerId);
        m_HoveredTimerId = 0;

        UnfoldDirectory();
    }
}

void NodeItem::mousePressEvent(QGraphicsSceneMouseEvent *ev){

    NodePreview::Instance()->HoldUntilPointerMoves(QCursor::pos());

    if(!m_Node || IsLeaving()){
        ev->setAccepted(false);
        return;
    }

    if(Layer()->IsLocked() || IsLocked()){
        bool layoutAnimating = false;
        for(NodeItem *item : Layer()->GetNodeItems())
            layoutAnimating |= item->IsLocked();
        const bool foldClick = m_TreeBar->orientation() == Qt::Vertical &&
            m_Node->IsDirectory() && ev->button() == Qt::LeftButton &&
            !CloseButtonRect().contains(ev->pos()) && !CloneButtonRect().contains(ev->pos()) &&
            !SoundButtonRect().contains(ev->pos());
        QPointer<NodeItem> alive(this);
        QPointer<LayerItem> layer(Layer());
        if(!foldClick || !layoutAnimating || !layer->FinishAnimations() || !alive || !layer ||
           !layer->GetNodeItems().contains(this) || !boundingRect().contains(ev->pos()) ||
           CloseButtonRect().contains(ev->pos()) || CloneButtonRect().contains(ev->pos()) ||
           SoundButtonRect().contains(ev->pos())){
            ev->setAccepted(false);
            return;
        }
    }

    if(ev->button() == Qt::LeftButton){

        Layer()->SetFocusedNode(this);

        if     (CloseButtonRect().contains(ev->pos())) SetButtonState(ClosePressed);
        else if(CloneButtonRect().contains(ev->pos())) SetButtonState(ClonePressed);
        else if(SoundButtonRect().contains(ev->pos())) SetButtonState(SoundPressed);

        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            m_Rect.moveLeft(m_Rect.left() - static_cast<int>(Layer()->GetScroll()));
            break;
        case Qt::Vertical:
            m_Rect.moveTop(m_Rect.top() - static_cast<int>(Layer()->GetScroll()));
            break;
        }
        if(Application::HasCtrlModifier(ev))
            setSelected(true);
    }
    QGraphicsObject::mousePressEvent(ev);
}

void NodeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *ev){
    bool windowCreated = m_TreeBar->TabWindowVisible();
    m_TreeBar->ClearTabWindow();

    if(ev->button() == Qt::LeftButton){

        Layer()->AutoScrollStop();
        Layer()->SetFocusedNode(nullptr);

        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            m_Rect.moveLeft(m_Rect.left() + static_cast<int>(Layer()->GetScroll()));
            break;
        case Qt::Vertical:
            m_Rect.moveTop(m_Rect.top() + static_cast<int>(Layer()->GetScroll()));
            break;
        }

        if(IsClick(ev)){
            switch(m_ButtonState){

            case ClosePressed:
                m_TreeBank->DeleteNode(m_Node);
                break;

            case ClonePressed:
                m_TreeBank->CloneViewNode(m_Node->ToViewNode());
                break;

            case SoundPressed:
                setSelected(false);
                setPos(QPointF());
                if(View *view = m_Node->GetView()){
                    if(view->IsAudioMuted() || view->RecentlyAudible())
                        view->SetAudioMuted(!view->IsAudioMuted());
                }
                break;

            default:
                setSelected(false);
                setPos(QPointF());
                if(m_TreeBar->orientation() == Qt::Vertical && m_Node->IsDirectory()){
                    m_Node->SetFolded(!m_Node->GetFolded());
                    TreeBank::EmitFoldedChanged(NodeList() << m_Node);
                } else if(!m_TreeBank->SetCurrent(m_Node)){
                    if(m_Node->IsDirectory()){
                        UnfoldDirectory();
                    }
                }
            }
            return;
        }

        if(windowCreated){
            m_TreeBar->CollectNodes();
        } else {
            OnUngrabbed();
        }

    } else if(ev->button() == Qt::RightButton){
        if(IsClick(ev)){
            ungrabMouse();
            QMenu *menu = NodeMenu();
            menu->exec(ev->screenPos());
            delete menu;
            return;
        }
    } else
    if(ev->button() == Qt::MiddleButton && TreeBar::WheelClickToClose()){
        if(IsClick(ev)){
            m_TreeBank->DeleteNode(m_Node);
            return;
        }
    }
}

void NodeItem::mouseMoveEvent(QGraphicsSceneMouseEvent *ev){

    if(m_ButtonState == ClosePressed ||
       m_ButtonState == ClonePressed ||
       m_ButtonState == SoundPressed){

        return;
    }

    QGraphicsObject::mouseMoveEvent(ev);

    if(!(ev->buttons() & Qt::LeftButton)) return;

    if(this != Layer()->GetFocusedNode())
        Layer()->SetFocusedNode(this);

    LayerItem *newLayer = nullptr;

    foreach(QGraphicsItem *item, scene()->items(ev->scenePos())){
        newLayer = dynamic_cast<LayerItem*>(item);
        if(newLayer) break;
    }
    if(!newLayer){
        switch(m_TreeBar->orientation()){
        case Qt::Horizontal:
            if(ev->scenePos().y() < scene()->sceneRect().top())
                newLayer = m_TreeBar->GetLayerList().first();
            else if(ev->scenePos().y() > scene()->sceneRect().bottom())
                newLayer = m_TreeBar->GetLayerList().last();
            break;
        case Qt::Vertical:
            if(ev->scenePos().x() < scene()->sceneRect().left())
                newLayer = m_TreeBar->GetLayerList().first();
            else if(ev->scenePos().x() > scene()->sceneRect().right())
                newLayer = m_TreeBar->GetLayerList().last();
            break;
        }
    }
    if(m_IsTile){
        Layer()->setZValue(1);
    } else if(newLayer && Layer() != newLayer){
        Layer()->AutoScrollStop();
        Layer()->TransferNodeItem(this, newLayer);
    }

    if(!m_Node->IsDirectory()){
        if(scene()->sceneRect().contains(ev->scenePos())){
            m_TreeBar->HideTabWindow();
        } else if(m_TreeBar->TabWindowVisible()){
            m_TreeBar->MoveTabWindow(ev->scenePos().toPoint());
            return;
        } else {
            m_TreeBar->ShowTabWindow(ev->scenePos().toPoint(), m_Node);
            return;
        }
    }

    switch(m_TreeBar->orientation()){
    case Qt::Horizontal:
        if(ev->scenePos().x() < scene()->sceneRect().left()
           + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
            Layer()->AutoScrollUp();
        else if(ev->scenePos().x() > scene()->sceneRect().right()
                - m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
            Layer()->AutoScrollDown();
        else
            Layer()->AutoScrollStop();
        break;
    case Qt::Vertical:
        if(ev->scenePos().y() < scene()->sceneRect().top()
           + m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
            Layer()->AutoScrollUp();
        else if(ev->scenePos().y() > scene()->sceneRect().bottom()
                - m_TreeBar->ScaleByDevice(FRINGE_BUTTON_SIZE))
            Layer()->AutoScrollDown();
        else
            Layer()->AutoScrollStop();
        break;
    }

    if(m_TreeBar->orientation() == Qt::Horizontal){
        foreach(NodeItem *item, Layer()->GetNodeItems()){
            if(item != this){
                QRectF r1 = item->boundingRect().translated(item->pos());
                QRectF r2 = r1.intersected(boundingRect().translated(pos()));
                item->SetHoveredWithItem(r2.width() > r1.width() / 4.0);
            }
        }
    }
    Layer()->CorrectOrder();
}

QRect NodeItem::GlobalRect() const {
    TreeBar::GraphicsView *view = m_TreeBar ? m_TreeBar->GetView() : nullptr;
    if(!view) return QRect();
    const QRect inViewport = view->mapFromScene(sceneBoundingRect()).boundingRect();
    return QRect(view->viewport()->mapToGlobal(inViewport.topLeft()),
                 inViewport.size());
}

void NodeItem::RequestPreview(){
    if(!m_Node) return;
    const QString title = m_Node->ReadableTitle();
    const QRect rect = GlobalRect();
    if(NodePreview::Instance()->IsAbout(title, rect)) return;
    Qt::Edge side;
    switch(static_cast<MainWindow*>(m_TreeBar->parentWidget())->toolBarArea(m_TreeBar)){
    case Qt::BottomToolBarArea: side = Qt::TopEdge;    break;
    case Qt::LeftToolBarArea:   side = Qt::RightEdge;  break;
    case Qt::RightToolBarArea:  side = Qt::LeftEdge;   break;
    default:                    side = Qt::BottomEdge; break;
    }
    QString host;
    if(!m_Node->IsDirectory()){
        const QUrl url = m_Node->GetUrl();
        host = url.host().isEmpty()
            ? url.toDisplayString(QUrl::RemoveQuery | QUrl::RemoveFragment)
            : url.host();
    }
    NodePreview::Instance()->Request(m_Node->VisibleLargeImage(),
                                     title, host, rect,
                                     QRect(m_TreeBar->mapToGlobal(QPoint(0, 0)),
                                           m_TreeBar->size()),
                                     side,
                                     QCursor::pos(), m_TreeBar);
}

void NodeItem::hoverEnterEvent(QGraphicsSceneHoverEvent *ev){
    m_IsHovered = true;
    UpdateTileToolTip();
    if     (CloseButtonRect().contains(ev->pos())) SetButtonState(CloseHovered);
    else if(CloneButtonRect().contains(ev->pos())) SetButtonState(CloneHovered);
    else if(SoundButtonRect().contains(ev->pos())) SetButtonState(SoundHovered);
    else SetButtonState(NotHovered);
    RequestPreview();
    QGraphicsObject::hoverEnterEvent(ev);
}

void NodeItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *ev){
    m_IsHovered = false;
    SetButtonState(NotHovered);
    NodePreview::Instance()->LeaveItem();
    QGraphicsObject::hoverLeaveEvent(ev);
}

void NodeItem::hoverMoveEvent(QGraphicsSceneHoverEvent *ev){
    m_IsHovered = true;
    UpdateTileToolTip();
    if     (CloseButtonRect().contains(ev->pos())) SetButtonState(CloseHovered);
    else if(CloneButtonRect().contains(ev->pos())) SetButtonState(CloneHovered);
    else if(SoundButtonRect().contains(ev->pos())) SetButtonState(SoundHovered);
    else SetButtonState(NotHovered);
    RequestPreview();
    QGraphicsObject::hoverMoveEvent(ev);
}

QPointF NodeItem::ScheduledPosition(){
    if(m_TargetPosition.isNull()) return boundingRect().topLeft() + pos();
    switch(m_TreeBar->orientation()){
    case Qt::Horizontal: return m_TargetPosition - QPointF(Layer()->GetScroll(), 0);
    case Qt::Vertical:   return m_TargetPosition - QPointF(0, Layer()->GetScroll());
    }
    return m_TargetPosition;
}

QMenu *NodeItem::NodeMenu(){
    QMenu *menu = HoldingPreviewWhenHidden(new QMenu(m_TreeBar));

    TreeBank *tb = m_TreeBank;
    ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr;
    if(!vn) return menu;

    const bool current = tb->IsCurrent(vn);
    const bool directory = vn->IsDirectory();

    auto named = [current](QAction *action, const QString &name){
        if(current) action->setObjectName(name);
    };
    auto add = [this](QMenu *into, const QString &text, void (NodeItem::*slot)()){
        QAction *action = new QAction(into);
        action->setText(text);
        action->connect(action, &QAction::triggered, this, slot);
        into->addAction(action);
        return action;
    };

    const MenuSchema::Table *table = MenuSchema::Find(QStringLiteral("TreeBarNodeMenu"));
    const QStringList names = MenuSchema::Current(Application::GlobalSettings(), *table);

    const MenuSchema::Table *iconTable = MenuSchema::IconsOf(QStringLiteral("TreeBarNodeMenu"));
    const QStringList icons = MenuSchema::Current(Application::GlobalSettings(), *iconTable);
    MenuIconRow *row = new MenuIconRow(menu);
    for(const QString &name : icons){
        void (NodeItem::*slot)() = nullptr;
        QString text, key;
        bool enabled = true;
        if(name == QStringLiteral("NewNode")){
            slot = &NodeItem::NewViewNode; text = QObject::tr("NewViewNode"); key = QStringLiteral("NewViewNode");
        } else if(name == QStringLiteral("CloneNode")){
            slot = &NodeItem::CloneViewNode; text = QObject::tr("CloneViewNode"); key = QStringLiteral("CloneViewNode");
        } else if(name == QStringLiteral("DeleteNode")){
            slot = &NodeItem::DeleteViewNode; text = QObject::tr("DeleteViewNode"); key = QStringLiteral("Close");
        } else if(name == QStringLiteral("ReloadNode")){
            slot = &NodeItem::ReloadViewNode; text = QObject::tr("ReloadViewNode"); key = QStringLiteral("Reload");
            enabled = !directory;
        } else continue;
        QAction *action = new QAction(text, menu);
        action->connect(action, &QAction::triggered, this, slot);
        named(action, key);
        row->AddCell(name, action, MenuIconRow::IconOf(name), enabled);
    }
    row->Install();

    for(const QString &name : names){
        if(name != QStringLiteral("Separator") && row->Holds(name)) continue;
        if(name == QStringLiteral("Separator")){
            menu->addSeparator();
        } else if(name == QStringLiteral("OpenNode")){
            if(!directory && !current) add(menu, QObject::tr("OpenViewNode"), &NodeItem::OpenViewNode);
        } else if(name == QStringLiteral("OpenNodeOnNewWindow")){
            if(!directory && !current)
                add(menu, QObject::tr("OpenViewNodeOnNewWindow"), &NodeItem::OpenViewNodeOnNewWindow);
        } else if(name == QStringLiteral("OpenNodeWithDefault")){
            if(!directory) add(menu, tr("OpenViewNodeWithDefault"), &NodeItem::OpenViewNodeWithDefault);
        } else if(name == QStringLiteral("OpenNodeWithOtherBrowser")){
            if(directory) continue;
            QMenu *m = new QMenu(tr("OpenViewNodeWithOtherBrowser"), menu);
            add(m, tr("OpenViewNodeWithDefault"), &NodeItem::OpenViewNodeWithDefault);
            const QList<QPair<QString, QString> > commands = Application::ExternalCommands();
            for(int i = 0; i < commands.length(); i++){
                QAction *a = add(m, commands[i].first, &NodeItem::OpenViewNodeWithCommand);
                a->setProperty(EXTERNAL_COMMAND_PROPERTY, commands[i].first);
            }
            menu->addMenu(m);
        } else if(name == QStringLiteral("RenameNode")){
            if(directory) add(menu, QObject::tr("RenameViewNode"), &NodeItem::RenameViewNode);
        } else if(name == QStringLiteral("DirectorySettings")){
            if(directory)
                menu->addMenu(DirectoryPage::CreateSettingsMenu
                              (vn, [tb, vn](){ tb->OpenDirectorySettings(vn); }, menu));
        } else if(name == QStringLiteral("ReloadNode")){
            if(!directory) named(add(menu, QObject::tr("ReloadViewNode"), &NodeItem::ReloadViewNode),
                                 QStringLiteral("Reload"));
        } else if(name == QStringLiteral("CopyNodeUrl")){
            if(!directory) add(menu, MenuSchema::Label(name), &NodeItem::CopyViewNodeUrl);
        } else if(name == QStringLiteral("CloneNode")){
            named(add(menu, QObject::tr("CloneViewNode"), &NodeItem::CloneViewNode), QStringLiteral("CloneViewNode"));
        } else if(name == QStringLiteral("TogglePinNode")){
            if(!directory) add(menu, vn->IsPinned() ? QObject::tr("UnpinNode") : QObject::tr("PinNode"),
                               &NodeItem::TogglePinViewNode);
        } else if(name == QStringLiteral("NewNode")){
            named(add(menu, QObject::tr("NewViewNode"), &NodeItem::NewViewNode), QStringLiteral("NewViewNode"));
        } else if(name == QStringLiteral("MakeDirectory")){
            add(menu, QObject::tr("MakeDirectory"), &NodeItem::MakeDirectory);
        } else if(name == QStringLiteral("MakeDirectoryWithSelectedNode")){
            add(menu, QObject::tr("MakeDirectoryWithSelectedNode"), &NodeItem::MakeDirectoryWithSelectedNode);
        } else if(name == QStringLiteral("MakeDirectoryWithSameDomainNode")){
            add(menu, QObject::tr("MakeDirectoryWithSameDomainNode"), &NodeItem::MakeDirectoryWithSameDomainNode);
        } else if(name == QStringLiteral("DeleteNode")){
            named(add(menu, QObject::tr("DeleteViewNode"), &NodeItem::DeleteViewNode), QStringLiteral("Close"));
        } else if(name == QStringLiteral("DeleteRightNode")){
            add(menu, m_TreeBar->orientation() == Qt::Horizontal
                ? QObject::tr("DeleteRightViewNode") : QObject::tr("DeleteLowerViewNode"),
                &NodeItem::DeleteRightViewNode);
        } else if(name == QStringLiteral("DeleteLeftNode")){
            add(menu, m_TreeBar->orientation() == Qt::Horizontal
                ? QObject::tr("DeleteLeftViewNode") : QObject::tr("DeleteUpperViewNode"),
                &NodeItem::DeleteLeftViewNode);
        } else if(name == QStringLiteral("DeleteOtherNode")){
            add(menu, QObject::tr("DeleteOtherViewNode"), &NodeItem::DeleteOtherViewNode);
        } else if(name == QStringLiteral("DeleteNodesTogether")){
            QMenu *together = new QMenu(QObject::tr("DeleteViewNodesTogether"), menu);
            add(together, m_TreeBar->orientation() == Qt::Horizontal
                ? QObject::tr("DeleteRightViewNode") : QObject::tr("DeleteLowerViewNode"),
                &NodeItem::DeleteRightViewNode);
            add(together, m_TreeBar->orientation() == Qt::Horizontal
                ? QObject::tr("DeleteLeftViewNode") : QObject::tr("DeleteUpperViewNode"),
                &NodeItem::DeleteLeftViewNode);
            add(together, QObject::tr("DeleteOtherViewNode"), &NodeItem::DeleteOtherViewNode);
            menu->addMenu(together);
        } else if(name == QStringLiteral("RecentlyClosed")){
            if(TreeBank::GetTrashRoot()->HasNoChildren()) continue;
            QMenu *recent = new QMenu(QObject::tr("RecentlyClosedViewNode"), menu);
            AddTrashEntries(recent, tb, [tb, vn](ViewNode *t){
                if(vn->IsDirectory())
                    tb->MoveNode(t, vn);
                else
                    tb->MoveNode(t, vn->GetParent(), vn->Index() + 1);
            });
            menu->addMenu(recent);
        } else if(name == QStringLiteral("TreeBarMenu")){
            QMenu *treeBarMenu = m_TreeBar->TreeBarMenu();
            treeBarMenu->setParent(menu, treeBarMenu->windowFlags());
            treeBarMenu->setTitle(m_TreeBar->windowTitle());
            menu->addMenu(treeBarMenu);
        }
    }

    tb->ShowKeys(menu);

    QAction *action = new QAction(ActionText::MenuLabel(QStringLiteral("OpenCommand")), menu);
    action->connect(action, &QAction::triggered, this, &NodeItem::OpenTargetCommand);
    View::AddMenuCommandCell(menu, action);

    return menu;
}

void NodeItem::CopyViewNodeUrl(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        QApplication::clipboard()->setText(vn->GetUrl().toString());
}

void NodeItem::OpenTargetCommand(){
    ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr;
    if(!vn || !m_TreeBank || !m_TreeBank->GetReceiver()) return;
    Receiver::TargetArgs target;
    target.nodes << vn->GetSerial();
    target.nodeTable = QStringLiteral("TreeBarNodeMenu");
    m_TreeBank->GetReceiver()->OpenTarget(target);
}

void NodeItem::NewViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->NewViewNode(vn);
}

void NodeItem::CloneViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->CloneViewNode(vn);
}

void NodeItem::RenameViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->RenameNode(vn);
}

void NodeItem::ReloadViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        if(View *view = vn->GetView())
            view->TriggerAction(Page::_Reload);
}

void NodeItem::OpenViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->SetCurrent(vn);
}

void NodeItem::OpenViewNodeOnNewWindow(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->NewWindow()->GetTreeBank()->SetCurrent(vn);
}

void NodeItem::TogglePinViewNode(){
    if(Node *nd = GetNode()) TreeBank::TogglePinned(NodeList() << nd);
}

void NodeItem::DeleteViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->DeleteNode(vn);
}

void NodeItem::DeleteRightViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->DeleteNode(Node::SiblingsToClose(vn, 1));
}

void NodeItem::DeleteLeftViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->DeleteNode(Node::SiblingsToClose(vn, -1));
}

void NodeItem::DeleteOtherViewNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->DeleteNode(Node::SiblingsToClose(vn, 0));
}

void NodeItem::MakeDirectory(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        m_TreeBank->MakeSiblingDirectory(vn);
}

void NodeItem::MakeDirectoryWithSelectedNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr){
        Node *parent = m_TreeBank->MakeSiblingDirectory(vn->ToViewNode());
        m_TreeBank->SetChildrenOrder(parent, NodeList() << vn);
    }
}

void NodeItem::MakeDirectoryWithSameDomainNode(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr){
        ViewNode *parent = vn->GetParent()->ToViewNode();
        QMap<QString, NodeList> groups;
        foreach(Node *nd, vn->GetSiblings()){
            if(!nd->IsDirectory()) groups[nd->GetUrl().host()] << nd;
        }
        if(groups.count() <= 1) return;
        for(QString domain : groups.keys()){
            Node *directory = parent->MakeChild();
            directory->SetTitle(domain);
            m_TreeBank->SetChildrenOrder(directory, groups[domain]);
        }
    }
}

void NodeItem::OpenViewNodeWithDefault(){
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        Application::OpenUrlWithDefaultBrowser(vn->GetUrl());
}

void NodeItem::OpenViewNodeWithCommand(){
    QAction *action = qobject_cast<QAction*>(sender());
    if(!action) return;
    if(ViewNode *vn = GetNode() ? GetNode()->ToViewNode() : nullptr)
        Application::RunExternalCommand
            (action->property(EXTERNAL_COMMAND_PROPERTY).toString(), vn->GetUrl());
}

void NodeItem::ResetTargetPosition(){
    m_TargetPosition = QPointF();
}

void NodeItem::ApplySiblingsOrder(){
    disconnect(m_Animation, &QPropertyAnimation::finished,
               this, &NodeItem::ApplySiblingsOrder);
    setSelected(true);
    Layer()->ApplyChildrenOrder();
}
