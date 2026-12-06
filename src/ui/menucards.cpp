#include "switch.hpp"

#include "menucards.hpp"
#include "devicescale.hpp"
#include "theme.hpp"
#include "const.hpp"

#include <QMenu>
#include <QAction>
#include <QWidgetAction>
#include <QPainter>
#include <QVariant>
#include <QEvent>
#include <QCoreApplication>

namespace MenuCards {

namespace {

const char *const MenuProperty = "vanilla_menuCards";
const char *const ActionProperty = "vanilla_inCard";

const int TextInset = 8;

class Heading : public QWidget {
public:
    Heading(const QString &text, QWidget *parent) : QWidget(parent), m_Text(text){
        QFont bold = font();
        bold.setBold(true);
        setFont(bold);
    }
    QSize sizeHint() const override {
        return QSize(2 * TextInset + fontMetrics().horizontalAdvance(m_Text),
                     fontMetrics().height() + DeviceScale::FromDpi(12, logicalDpiY()));
    }
    QSize minimumSizeHint() const override { return sizeHint(); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setPen(palette().color(QPalette::Active, QPalette::Text));
        const QRect text = rect().adjusted(TextInset, 0, -TextInset, -DeviceScale::FromDpi(2, logicalDpiY()));
        painter.drawText(text, Qt::AlignLeft | Qt::AlignBottom | Qt::TextSingleLine, m_Text);
    }
private:
    QString m_Text;
};

}

void Mark(QMenu *menu){
    menu->setProperty(MenuProperty, true);
    QEvent changed(QEvent::StyleChange);
    QCoreApplication::sendEvent(menu, &changed);
}

bool Marked(const QWidget *widget){
    return widget && widget->property(MenuProperty).toBool();
}

void InCard(QAction *action){
    action->setProperty(ActionProperty, true);
}

QWidgetAction *AddHeading(QMenu *menu, const QString &text){
    QWidgetAction *action = new QWidgetAction(menu);
    action->setDefaultWidget(new Heading(text, menu));
    action->setEnabled(false);
    menu->addAction(action);
    return action;
}

void Draw(const QWidget *widget, QPainter *painter){
    const QMenu *menu = qobject_cast<const QMenu*>(widget);
    if(!menu || !Marked(menu)) return;
    const int radius = DeviceScale::FromDpi(DIALOG_CORNER_RADIUS, menu->logicalDpiY());
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(Theme::Brush(Theme::MenuCard));
    QRect card;
    auto flush = [&](){
        if(!card.isEmpty()) painter->drawRoundedRect(card, radius, radius);
        card = QRect();
    };
    for(QAction *action : menu->actions()){
        if(!action->isVisible()) continue;
        const QRect rect = menu->actionGeometry(action);
        if(!action->property(ActionProperty).toBool() || rect.isEmpty()){
            flush();
            continue;
        }
        if(!card.isEmpty() && rect.left() != card.left()) flush();
        card = card.united(rect);
    }
    flush();
    painter->restore();
}

}
