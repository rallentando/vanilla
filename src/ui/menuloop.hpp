#ifndef MENULOOP_HPP
#define MENULOOP_HPP

#include "switch.hpp"

#include <QList>
#include <QMenu>
#include <QPointer>

class MenuLoop {
public:
    static QAction *Exec(QMenu *menu, const QPoint &pos){
        const MenuLoop running(menu);
        return menu->exec(pos);
    }
    static bool Running(){ return !m_Running.isEmpty();}
    static void CloseAll(){
        const QList<QPointer<QMenu>> running = m_Running;
        for(qsizetype i = running.length() - 1; i >= 0; --i)
            if(running[i]) running[i]->close();
    }

private:
    explicit MenuLoop(QMenu *menu){ m_Running << menu;}
    ~MenuLoop(){ m_Running.removeLast();}
    Q_DISABLE_COPY(MenuLoop)
    inline static QList<QPointer<QMenu>> m_Running;
};

#endif
