#include "switch.hpp"
#include "application.hpp"
#include "panelwindow.hpp"

#include <QtTest>
#include <QMenu>
#include <QWidget>
#include <QPointer>
#include <QPushButton>

class tst_popupclose : public QObject {
    Q_OBJECT

    class Refusing : public QWidget {
    public:
        int asked = 0;
        Refusing() : QWidget(nullptr, Qt::Popup) {}
    protected:
        void closeEvent(QCloseEvent *ev) override { ++asked; ev->ignore(); }
    };

private slots:
    void nothingOpenIsNoop(){
        QVERIFY(!QApplication::activePopupWidget());
        Application::CloseAllPopups();
        QVERIFY(!QApplication::activePopupWidget());
    }

    void menuCloses(){
        QMenu menu;
        menu.addAction(QStringLiteral("one"));
        menu.popup(QPoint(10, 10));
        QTRY_COMPARE(QApplication::activePopupWidget(), &menu);
        Application::CloseAllPopups();
        QVERIFY(!QApplication::activePopupWidget());
        QVERIFY(!menu.isVisible());
    }

    void stackedPopupsAllClose(){
        QWidget panel(nullptr, Qt::Popup);
        panel.show();
        QTRY_COMPARE(QApplication::activePopupWidget(), &panel);
        QMenu menu;
        menu.addAction(QStringLiteral("one"));
        menu.popup(QPoint(10, 10));
        QTRY_COMPARE(QApplication::activePopupWidget(), &menu);
        Application::CloseAllPopups();
        QVERIFY(!QApplication::activePopupWidget());
        QVERIFY(!menu.isVisible());
        QVERIFY(!panel.isVisible());
    }

    void refusingPopupStopsTheLoop(){
        Refusing popup;
        popup.show();
        QTRY_COMPARE(QApplication::activePopupWidget(), &popup);
        Application::CloseAllPopups();
        QCOMPARE(popup.asked, 1);
        QCOMPARE(QApplication::activePopupWidget(), &popup);
        popup.hide();
        QVERIFY(!QApplication::activePopupWidget());
    }

    void aPressOnTheOpenerIsNotReplayed_data(){
        QTest::addColumn<bool>("onOpener");
        QTest::newRow("on the opener") << true;
        QTest::newRow("on another button") << false;
    }
    void aPressOnTheOpenerIsNotReplayed(){
        QFETCH(bool, onOpener);
        QWidget window;
        window.resize(240, 120);
        QPushButton *opener = new QPushButton(QStringLiteral("opener"), &window);
        opener->setGeometry(10, 10, 80, 30);
        QPushButton *other = new QPushButton(QStringLiteral("other"), &window);
        other->setGeometry(120, 10, 80, 30);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QWidget popup(nullptr, Qt::Popup);
        popup.setGeometry(QRect(window.mapToGlobal(QPoint(10, 70)), QSize(80, 30)));
        PopupOpener::Install(&popup, opener);
        popup.show();
        QTRY_COMPARE(QApplication::activePopupWidget(), &popup);

        const QPoint at = (onOpener ? opener : other)->geometry().center();
        QTest::mousePress(window.windowHandle(), Qt::LeftButton, Qt::NoModifier, at);
        QTRY_VERIFY(!popup.isVisible());
        QCOMPARE(popup.testAttribute(Qt::WA_NoMouseReplay), onOpener);
        QTest::mouseRelease(window.windowHandle(), Qt::LeftButton, Qt::NoModifier, at);
    }
};

QTEST_MAIN(tst_popupclose)
#include "tst_popupclose.moc"
