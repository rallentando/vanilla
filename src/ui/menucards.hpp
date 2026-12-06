#ifndef MENUCARDS_HPP
#define MENUCARDS_HPP

#include "switch.hpp"

#include <QString>

class QMenu;
class QAction;
class QWidget;
class QWidgetAction;
class QPainter;

namespace MenuCards {

    void Mark(QMenu *menu);
    bool Marked(const QWidget *widget);

    void InCard(QAction *action);

    QWidgetAction *AddHeading(QMenu *menu, const QString &text);

    void Draw(const QWidget *widget, QPainter *painter);
}

#endif
