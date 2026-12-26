#ifndef NODEPREVIEW_HPP
#define NODEPREVIEW_HPP

#include "switch.hpp"

#include <QWidget>
#include <QImage>
#include <QString>
#include <QStringList>
#include <QRect>
#include <QPoint>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>

class QPropertyAnimation;

class NodePreview : public QWidget {
    Q_OBJECT

public:
    static NodePreview *Instance();

    void Request(const QImage &image, const QString &title,
                 const QString &host,
                 const QRect &itemRect, const QRect &barRect, Qt::Edge side,
                 const QPoint &pointer, QObject *owner,
                 const QStringList &items = QStringList(), int more = 0);
    void LeaveItem();
    void Dismiss();
    void HoldUntilPointerMoves(const QPoint &pointer);
    bool IsAbout(const QString &title, const QRect &itemRect) const;

    static QRect Place(const QRect &itemRect, const QRect &barRect, Qt::Edge side,
                       const QSize &size, const QRect &screen, int gap);

    static QSize SizeFor(bool hasImage, bool hasHost, int itemLines = 0);

signals:
    void Taken(QObject *from);

protected:
    void paintEvent(QPaintEvent *ev) override;

private:
    NodePreview();

    void Appear();
    int ItemLines() const { return m_Items.length() + (m_More > 0 ? 1 : 0);}

    QImage m_Image;
    QString m_Title;
    QString m_Host;
    QStringList m_Items;
    int m_More = 0;
    QRect m_ItemRect;
    QRect m_BarRect;
    Qt::Edge m_Side = Qt::BottomEdge;
    QPointer<QObject> m_Owner;
    QTimer m_Timer;
    QPropertyAnimation *m_Slide;
    bool m_Held = false;
    QPoint m_HeldAt;
    QElapsedTimer m_SinceShown;
};

#endif
