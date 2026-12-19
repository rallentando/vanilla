#include "switch.hpp"
#include "const.hpp"

#include "thumbnail.hpp"

#include "abstractnodeitem.hpp"

#include "gadgetsstyle.hpp"
#include "graphicstableview.hpp"
#include "lightnode.hpp"
#include "theme.hpp"

Thumbnail::Thumbnail(Node *nd, int nest, QGraphicsItem *parent)
    : AbstractNodeItem(nd, nest, parent)
{
}

Thumbnail::~Thumbnail(){
}

void Thumbnail::SetNest(int nest){
    AbstractNodeItem::SetNest(nest);
    m_TableView->GetStyle()->OnSetNest(this, nest);
}

void Thumbnail::OnSetPrimary(bool primary){
    m_TableView->GetStyle()->OnSetPrimary(this, primary);
}

bool Thumbnail::IsPrimary() const {
    return m_TableView->IsPrimary(const_cast<Thumbnail* const>(this));
}

bool Thumbnail::IsHovered() const {
    return m_TableView->IsHovered(const_cast<Thumbnail* const>(this));
}

void Thumbnail::SetPrimary(){
    m_TableView->SetPrimaryItem(this);
}

void Thumbnail::SetHovered(){
    m_TableView->SetHoveredItem(this);
}

void Thumbnail::SetSelectionRange(){
    m_TableView->SetSelectionRange(this);
}

void Thumbnail::ClearOtherSectionSelection(){
    m_TableView->ClearNodeTitleSelection();
}

void Thumbnail::ApplyChildrenOrder(QPointF pos){
    m_TableView->ThumbList_ApplyChildrenOrder(GraphicsTableView::ThumbnailArea, pos);
}

void Thumbnail::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget){
    Q_UNUSED(option) Q_UNUSED(widget)
    if(m_TableView->IsTileCard(m_Index)){
        m_TableView->GetStyle()->RenderTile(this, painter);
        return;
    }
    m_TableView->GetStyle()->Render(this, painter);
    if(GetNode() && GetNode()->IsPinned())
        Theme::DrawPinnedMark(painter, m_TableView->GetStyle()->ThumbnailHitRect(this),
                              m_TableView->ScaleByDevice(10.0));
}

QRectF Thumbnail::boundingRect() const {
    if(m_TransitionRect) return *m_TransitionRect;
    if(!m_LockedRect.isNull()) return m_LockedRect;
    return m_TableView->ComputeRect(this, m_Index);
}

QPainterPath Thumbnail::shape() const {
    QPainterPath path;
    if(m_TableView->IsTileCard(m_Index)){
        const qreal margin = m_TableView->ScaleByDevice(3);
        path.addRect(boundingRect().adjusted(margin, margin, -margin, -margin));
        return path;
    }
    path.addRect(m_TableView->GetStyle()->ThumbnailHitRect(this));
    return path;
}

QVariant Thumbnail::itemChange(GraphicsItemChange change, const QVariant &value){
    if(change == ItemPositionChange && scene()){
        LockRect();
    }
    return AbstractNodeItem::itemChange(change, value);
}
