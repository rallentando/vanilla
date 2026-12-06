#include <QtTest>

#include <QMetaEnum>
#include <QSet>
#include <QAccessible>
#include <QProgressBar>
#include <QAbstractButton>

#include <type_traits>

#include "application.hpp"
#include "dialog.hpp"
#include "const.hpp"
#include "plaintooltip.hpp"

#include <memory>

class tst_dialogbuttons : public QObject {
    Q_OBJECT

private slots:
    void everyButtonInTheEnumerationHasAWordOnIt();
    void noTwoButtonsShareABitOrAWord();
    void theTableSaysEachButtonOnceAndSaysWhatAClickMeans();
    void returnAnswersOnlyWhereAnAnswerIsSafeToGiveWithAKey();
    void escapeWalksAwayRatherThanAnswering();
    void quittingRefusesEveryRunningDialogAndWaitsForAllOfThem();
    void aDialogStopsCountingOnlyWhenItIsDeleted();
    void aDialogThatCameAndWentLeavesAMarkBehindIt();
    void aDialogSitsAtTheTopOfItsViewAcrossTheMiddle();
    void aPagesDialogIsHeadedByItsHost();
    void nothingIsNotAButton();
    void theWordsOnADialogAreNotReadAsMarkup();
    void aTitleInAToolTipIsNotReadAsMarkup();
    void aPasswordIsAskedForInTheNameOfWhoAsks();
    void aDiscardedModelessDialogIsNeverAnsweredAndLeavesItsFrame();
    void aModelessDialogDeletedByAnotherHandLeavesItsFrame();
    void aModelessDialogGoesWithItsDestroyedSignalIntact();
    void aFrameGoingFirstTakesItsDialogsWithoutReachingBack();
    void anEmptyFrameDrawsNothingUntilTheNextDialog();
    void aRenewedDialogStaysUpAndADiscardedOneDoesNotComeBack();
    void aLongPieceOfWorkIsTheDialogsCard();
    void aDialogIsDraggedOnlyByItsOwnCard();

private:
    static ModelessDialogFrame *TakeTemporaryFrame(){
        ModelessDialogFrame *frame = Application::GetTemporaryDialogFrame();
        Application::SetTemporaryDialogFrame(nullptr);
        return frame;
    }

    static QMetaEnum Enumeration(){
        return QMetaEnum::fromType<Dialog::Button>();
    }

    static QList<Dialog::Button> Buttons(){
        const QMetaEnum meta = Enumeration();
        QList<Dialog::Button> buttons;
        for(int i = 0; i < meta.keyCount(); i++){
            const Dialog::Button button = static_cast<Dialog::Button>(meta.value(i));
            if(button != Dialog::NoButton) buttons << button;
        }
        return buttons;
    }

    static QString Name(Dialog::Button button){
        return QStringLiteral("Dialog::") +
            QString::fromLatin1(Enumeration().valueToKey(button));
    }
};

void tst_dialogbuttons::everyButtonInTheEnumerationHasAWordOnIt(){
    QVERIFY2(Enumeration().isValid(),
             "'Dialog::Button' is not registered; is its 'Q_ENUM' still there?");

    QVERIFY2(Enumeration().keyCount() >= 9,
             qPrintable(QStringLiteral("only %1 enumerators were found")
                        .arg(Enumeration().keyCount())));

    foreach(const Dialog::Button button, Buttons()){
        QVERIFY2(!Dialog::Text(button).isEmpty(),
                 qPrintable(QStringLiteral("'%1' has no row in 'ButtonSpecs', so no "
                                           "dialog builds it: a caller asking for it "
                                           "gets a dialog without that button and "
                                           "never hears the answer")
                            .arg(Name(button))));
    }
}

void tst_dialogbuttons::noTwoButtonsShareABitOrAWord(){
    int seen = 0;
    QSet<QString> words;

    foreach(const Dialog::Button button, Buttons()){
        const int value = static_cast<int>(button);

        QVERIFY2(value != 0 && (value & (value - 1)) == 0,
                 qPrintable(QStringLiteral("'%1' is not a single bit")
                            .arg(Name(button))));
        QVERIFY2((seen & value) == 0,
                 qPrintable(QStringLiteral("'%1' shares a bit with a button before it")
                            .arg(Name(button))));
        seen |= value;

        const QString word = Dialog::Text(button);
        QVERIFY2(!words.contains(word),
                 qPrintable(QStringLiteral("'%1' is written '%2', which another "
                                           "button is written too")
                            .arg(Name(button), word)));
        words << word;
    }
}

void tst_dialogbuttons::theTableSaysEachButtonOnceAndSaysWhatAClickMeans(){
    struct Expected { Dialog::Button button; bool returns; };
    const QList<Expected> expected = {
        { Dialog::Ok,     true  },
        { Dialog::Allow,  true  },
        { Dialog::Block,  true  },
        { Dialog::Yes,    true  },
        { Dialog::No,     false },
        { Dialog::Never,  false },
        { Dialog::Cancel, false },
        { Dialog::Open,   true  },
        { Dialog::Close,  false },
        { Dialog::OpenTrash, true },
        { Dialog::Restart, true }
    };

    const QList<Dialog::Row> rows = Dialog::Table();

    QCOMPARE(rows.size(), Buttons().size());
    QCOMPARE(rows.size(), expected.size());

    QSet<int> seen;
    for(int i = 0; i < rows.size(); i++){
        const Dialog::Row &row = rows.at(i);
        const QString name = Name(row.button);

        QVERIFY2(!seen.contains(static_cast<int>(row.button)),
                 qPrintable(QStringLiteral("'%1' has more than one row in "
                                           "'ButtonSpecs'").arg(name)));
        seen << static_cast<int>(row.button);

        QVERIFY2(row.button == expected.at(i).button,
                 qPrintable(QStringLiteral("row %1 is '%2', and it is meant to "
                                           "be '%3'")
                            .arg(QString::number(i), name,
                                 Name(expected.at(i).button))));
        QVERIFY2(Dialog::Returns(row.button) == row.returns,
                 qPrintable(QStringLiteral("'Dialog::Returns' and the table "
                                           "disagree about '%1'").arg(name)));
        QVERIFY2(row.returns == expected.at(i).returns,
                 qPrintable(QStringLiteral("clicking '%1' is meant to %2 the "
                                           "dialog")
                            .arg(name, expected.at(i).returns
                                 ? QStringLiteral("answer ('Returned')")
                                 : QStringLiteral("refuse ('Aborted')"))));
        QVERIFY2(!row.text.isEmpty(),
                 qPrintable(QStringLiteral("'%1' has no word on it").arg(name)));
    }
}

void tst_dialogbuttons::returnAnswersOnlyWhereAnAnswerIsSafeToGiveWithAKey(){
    const Dialog::Buttons okCancel     = Dialog::Ok | Dialog::Cancel;
    const Dialog::Buttons yesNo        = Dialog::Yes | Dialog::No;
    const Dialog::Buttons yesNoCancel  = Dialog::Yes | Dialog::No | Dialog::Cancel;
    const Dialog::Buttons allowBlock   = Dialog::Allow | Dialog::Block;
    const Dialog::Buttons allowBlockC  = allowBlock | Dialog::Cancel;
    const Dialog::Buttons openClose    = Dialog::Open | Dialog::Close;

    QCOMPARE(Dialog::Default(okCancel, Dialog::NoButton), Dialog::Ok);
    QCOMPARE(Dialog::Default(Dialog::Ok, Dialog::NoButton), Dialog::Ok);

    QCOMPARE(Dialog::Default(yesNoCancel, Dialog::NoButton), Dialog::NoButton);
    QCOMPARE(Dialog::Default(allowBlock, Dialog::NoButton), Dialog::NoButton);
    QCOMPARE(Dialog::Default(allowBlockC, Dialog::NoButton), Dialog::NoButton);
    QCOMPARE(Dialog::Default(openClose, Dialog::NoButton), Dialog::NoButton);

    QCOMPARE(Dialog::Default(yesNo, Dialog::Yes), Dialog::Yes);
    QCOMPARE(Dialog::Default(yesNoCancel, Dialog::Yes), Dialog::Yes);

    QCOMPARE(Dialog::Default(yesNo, Dialog::Allow), Dialog::NoButton);
    QCOMPARE(Dialog::Default(allowBlock, Dialog::Ok), Dialog::NoButton);
    QCOMPARE(Dialog::Default(Dialog::NoButton, Dialog::Ok), Dialog::NoButton);
}

void tst_dialogbuttons::escapeWalksAwayRatherThanAnswering(){
    QCOMPARE(Dialog::Refusal(Dialog::Yes | Dialog::No | Dialog::Cancel), Dialog::Cancel);
    QCOMPARE(Dialog::Refusal(Dialog::Allow | Dialog::Block | Dialog::Cancel), Dialog::Cancel);
    QCOMPARE(Dialog::Refusal(Dialog::Ok | Dialog::Cancel), Dialog::Cancel);
    QCOMPARE(Dialog::Refusal(Dialog::Open | Dialog::Close), Dialog::Close);
    QCOMPARE(Dialog::Refusal(Dialog::Yes | Dialog::No), Dialog::No);

    QCOMPARE(Dialog::Refusal(Dialog::Allow | Dialog::Block), Dialog::NoButton);
    QCOMPARE(Dialog::Refusal(Dialog::Ok), Dialog::NoButton);
    QCOMPARE(Dialog::Refusal(Dialog::NoButton), Dialog::NoButton);

    foreach(const Dialog::Button button, Buttons()){
        const Dialog::Button refusal = Dialog::Refusal(button);
        if(refusal == Dialog::NoButton) continue;
        QVERIFY2(!Dialog::Returns(refusal),
                 qPrintable(QStringLiteral("Escape on a dialog offering '%1' lands "
                                           "on '%2', which answers the dialog "
                                           "instead of refusing it")
                            .arg(Name(button), Name(refusal))));
    }
}

void tst_dialogbuttons::quittingRefusesEveryRunningDialogAndWaitsForAllOfThem(){
    QVERIFY2(!ModalDialog::AnyRunning(),
             "a dialog was left in the running list by an earlier test");

    ModalDialog outer;
    ModalDialog inner;
    int outerAborted = 0, innerAborted = 0;
    int outerReturned = 0, innerReturned = 0;
    QObject::connect(&outer, &ModalDialog::Aborted,  [&](){ outerAborted++;});
    QObject::connect(&inner, &ModalDialog::Aborted,  [&](){ innerAborted++;});
    QObject::connect(&outer, &ModalDialog::Returned, [&](){ outerReturned++;});
    QObject::connect(&inner, &ModalDialog::Returned, [&](){ innerReturned++;});

    ModalDialog::AbortAll();
    QCOMPARE(outerAborted, 0);
    QCOMPARE(innerAborted, 0);

    {
        ModalDialog::Running outerRunning(&outer);
        QVERIFY(ModalDialog::AnyRunning());
        {
            ModalDialog::Running innerRunning(&inner);
            QVERIFY(ModalDialog::AnyRunning());

            ModalDialog::AbortAll();
            QCOMPARE(outerAborted, 1);
            QCOMPARE(innerAborted, 1);

            QCOMPARE(outerReturned, 0);
            QCOMPARE(innerReturned, 0);

            QVERIFY(ModalDialog::AnyRunning());
        }
        QVERIFY(ModalDialog::AnyRunning());
    }

    QVERIFY(ModalDialog::AnyRunning());
}

void tst_dialogbuttons::aDialogStopsCountingOnlyWhenItIsDeleted(){
    static_assert(!std::is_copy_constructible<ModalDialog::Running>::value,
                  "ModalDialog::Running must not be copyable");
    static_assert(!std::is_copy_assignable<ModalDialog::Running>::value,
                  "ModalDialog::Running must not be copy assignable");
    static_assert(!std::is_move_constructible<ModalDialog::Running>::value,
                  "ModalDialog::Running must not be movable");

    QVERIFY(!ModalDialog::AnyRunning());
    {
        ModalDialog dialog;
        { ModalDialog::Running running(&dialog); }
        QVERIFY2(ModalDialog::AnyRunning(),
                 "the loop ended, but the dialog is still on the stack");
    }
    QVERIFY2(!ModalDialog::AnyRunning(),
             "a deleted dialog was left counting, and quitting would wait for ever");
}

void tst_dialogbuttons::aPagesDialogIsHeadedByItsHost(){
    QCOMPARE(ModalDialog::SiteTitle(QUrl(QStringLiteral("https://www.youtube.com/watch?v=1"))),
             QStringLiteral("www.youtube.com"));
    QCOMPARE(ModalDialog::SiteTitle(QUrl(QStringLiteral("http://127.0.0.1:8520/x"))),
             QStringLiteral("127.0.0.1"));
    QCOMPARE(ModalDialog::SiteTitle(QUrl(QStringLiteral("data:text/html,<script>alert(1)</script>"))),
             ModalDialog::tr("This page"));
    QCOMPARE(ModalDialog::SiteTitle(QUrl()), ModalDialog::tr("This page"));

    const QUrl page(QStringLiteral("https://top.example/"));
    const QUrl frame(QStringLiteral("https://frame.example"));
    QCOMPARE(ModalDialog::SiteOrigin(frame, page), frame);
    QCOMPARE(ModalDialog::SiteOrigin(QUrl(), page), page);
    const QUrl opaque(QStringLiteral("data:,"));
    QCOMPARE(ModalDialog::SiteOrigin(opaque, page), opaque);
    QCOMPARE(ModalDialog::SiteTitle(ModalDialog::SiteOrigin(opaque, page)), ModalDialog::tr("This page"));

    QVERIFY(Application::GetIcon(QUrl(QStringLiteral("http://settings/"))).isNull());
}

void tst_dialogbuttons::aDialogSitsAtTheTopOfItsViewAcrossTheMiddle(){
    const QRect room(100, 200, 800, 600);
    QCOMPARE(ModalDialog::Placement(room, QSize(400, 150), 12), QRect(300, 212, 400, 150));
    QCOMPARE(ModalDialog::Placement(room, QSize(800, 900), 0), QRect(100, 200, 800, 900));
    QCOMPARE(ModalDialog::Placement(QRect(0, 0, 100, 100), QSize(50, 10), 30).top(), 30);
    QCOMPARE(ModalDialog::Placement(room, QSize(400, 600 - 12), 12).bottom(), room.bottom());
}

void tst_dialogbuttons::aDialogThatCameAndWentLeavesAMarkBehindIt(){
    QVERIFY(!ModalDialog::AnyRunning());
    const quint64 before = ModalDialog::Generation();

    ModalDialog *dialog = new ModalDialog();
    QCOMPARE(ModalDialog::Generation(), before);

    quint64 mark = ModalDialog::Generation();
    {
        ModalDialog::Running running(dialog);
        QVERIFY2(ModalDialog::Generation() > mark, "starting to run left no mark");
        mark = ModalDialog::Generation();
    }
    QVERIFY2(ModalDialog::Generation() > mark, "the loop ending left no mark");

    mark = ModalDialog::Generation();
    delete dialog;
    QVERIFY2(ModalDialog::Generation() > mark, "being deleted left no mark");

    QVERIFY(!ModalDialog::AnyRunning());
    QVERIFY2(ModalDialog::Generation() > before,
             "a dialog came and went and left no mark, so a wait for quiet "
             "would have counted it as quiet");

    const quint64 settled = ModalDialog::Generation();
    QCOMPARE(ModalDialog::Generation(), settled);
}

void tst_dialogbuttons::nothingIsNotAButton(){
    QVERIFY(Dialog::Text(Dialog::NoButton).isEmpty());
}

void tst_dialogbuttons::theWordsOnADialogAreNotReadAsMarkup(){
    const QString page = QStringLiteral("<b style=\"color:red\">Update</b><img src=\"x\">\nnow");
    DialogLabel label(page, QFont());
    QCOMPARE(label.textFormat(), Qt::PlainText);
    QCOMPARE(label.text(), page);
}

void tst_dialogbuttons::aTitleInAToolTipIsNotReadAsMarkup(){
    const QString page = QStringLiteral("<img src=\"file:///C:/Users/Public/x.png\"><b>Bank</b> & \"co\"");
    const QString tip = PlainToolTip(page);
    QVERIFY(Qt::mightBeRichText(tip));
    QTextDocument shown;
    shown.setHtml(tip);
    QCOMPARE(shown.toPlainText(), page);
    QCOMPARE(PlainToolTip(QStringLiteral("Example Domain")), QStringLiteral("Example Domain"));
    QCOMPARE(PlainToolTip(QStringLiteral("a < b")), QStringLiteral("a < b"));
}

void tst_dialogbuttons::aPasswordIsAskedForInTheNameOfWhoAsks(){
    auto unbroken = [](QString text){ return text.remove(QChar(0x200B)); };
    const QString site = unbroken(ModalDialog::AuthenticationCaption(
        QUrl(QStringLiteral("https://someone:secret@bank.example:8443/login?x=1#f"))));
    QVERIFY2(site.contains(QStringLiteral("https://bank.example:8443")), qPrintable(site));
    QVERIFY(!site.contains(QStringLiteral("someone")));
    QVERIFY(!site.contains(QStringLiteral("secret")));
    QVERIFY(!site.contains(QStringLiteral("login")));

    const QString lookalike = ModalDialog::AuthenticationCaption(
        QUrl(QString::fromUtf8("https://\xd0\xb0pple.com/")));
    QVERIFY2(lookalike.contains(QStringLiteral("https://xn--")), qPrintable(lookalike));

    QString labels = QStringLiteral("login.bank.example");
    for(int i = 0; i < 12; i++) labels += QStringLiteral(".aaaaaaaaaa");
    const QString longHost = ModalDialog::AuthenticationCaption(
        QUrl(QStringLiteral("https://") + labels + QStringLiteral(".attacker.example/")));
    QVERIFY2(unbroken(longHost).contains(QStringLiteral("https://") + labels + QStringLiteral(".attacker.example")),
             qPrintable(longHost));
    QVERIFY(!longHost.contains(QChar(0x2026)));
    foreach(const QString &run, longHost.split(QRegularExpression(QStringLiteral("[ \\x{200B}]"))))
        QVERIFY2(run.size() <= 64, qPrintable(run));
    const QString a = QString(40, QLatin1Char('a')), b = QString(40, QLatin1Char('b'));
    QVERIFY(ModalDialog::AuthenticationCaption(QUrl(QStringLiteral("https://x") + a + QStringLiteral("y.example/")))
         != ModalDialog::AuthenticationCaption(QUrl(QStringLiteral("https://x") + b + QStringLiteral("y.example/"))));
    std::unique_ptr<DialogLabel> label(ModalDialog::AuthenticationLabel(longHost));
    QVERIFY(label->wordWrap());
    QCOMPARE(label->text(), longHost);
    QCOMPARE(label->textFormat(), Qt::PlainText);
    QVERIFY(label->heightForWidth(200) > label->heightForWidth(4000));

    const QString plain = ModalDialog::AuthenticationCaption(QUrl(QStringLiteral("http://intranet.example/")));
    QVERIFY(unbroken(plain).contains(QStringLiteral("http://intranet.example")));

    const QString proxy = ModalDialog::AuthenticationCaption(
        QUrl(QStringLiteral("https://bank.example/")), QStringLiteral("proxy.corp.example"));
    QVERIFY(unbroken(proxy).contains(QStringLiteral("proxy.corp.example")));
    const QString longProxy = ModalDialog::AuthenticationCaption(QUrl(), labels + QStringLiteral(".attacker.example"));
    QVERIFY(unbroken(longProxy).contains(labels + QStringLiteral(".attacker.example")));
    foreach(const QString &run, longProxy.split(QRegularExpression(QStringLiteral("[ \\x{200B}]"))))
        QVERIFY2(run.size() <= 64, qPrintable(run));
    QVERIFY(!proxy.contains(QStringLiteral("bank.example")));
    QVERIFY(proxy != ModalDialog::AuthenticationCaption(QUrl(QStringLiteral("https://proxy.corp.example/"))));
}

void tst_dialogbuttons::aDiscardedModelessDialogIsNeverAnsweredAndLeavesItsFrame(){
    int answered = 0;

    ModelessDialog *early = new ModelessDialog();
    early->SetCallBack([&](bool){ answered++;});
    QPointer<ModelessDialog> earlyAlive(early);
    early->Discard();
    early->Execute();
    QVERIFY2(!Application::GetTemporaryDialogFrame(),
             "a dialog discarded before it was shown was put in a frame");

    ModelessDialog *late = new ModelessDialog();
    late->SetCallBack([&](bool){ answered++;});
    QPointer<ModelessDialog> lateAlive(late);
    late->Execute();
    ModelessDialogFrame *frame = TakeTemporaryFrame();
    QVERIFY(frame);
    QVERIFY(frame->Dialogs().contains(late));

    late->Discard();
    QVERIFY2(!frame->Dialogs().contains(late), "a discarded dialog stayed in its frame");
    emit late->Returned();
    emit late->Aborted();
    QCOMPARE(answered, 0);

    QTRY_VERIFY(earlyAlive.isNull() && lateAlive.isNull());
    QCOMPARE(answered, 0);
    delete frame;
}

void tst_dialogbuttons::aModelessDialogDeletedByAnotherHandLeavesItsFrame(){
    ModelessDialog *dialog = new ModelessDialog();
    ModelessDialog *other = new ModelessDialog();
    dialog->Execute();
    other->Execute();
    ModelessDialogFrame *frame = TakeTemporaryFrame();
    QVERIFY(frame);
    QCOMPARE(frame->Dialogs().size(), 2);

    delete dialog;
    QVERIFY2(!frame->Dialogs().contains(dialog), "a deleted dialog stayed in its frame");
    QCOMPARE(frame->Dialogs().size(), 1);
    frame->Adjust();
    QCOMPARE(frame->height(), other->height());
    delete frame;
}

void tst_dialogbuttons::aFrameGoingFirstTakesItsDialogsWithoutReachingBack(){
    int answered = 0;
    ModelessDialog *shown = new ModelessDialog();
    ModelessDialog *discarded = new ModelessDialog();
    shown->SetCallBack([&](bool){ answered++;});
    discarded->SetCallBack([&](bool){ answered++;});
    QPointer<ModelessDialog> shownAlive(shown), discardedAlive(discarded);
    shown->Execute();
    discarded->Execute();
    ModelessDialogFrame *frame = TakeTemporaryFrame();
    QVERIFY(frame);
    discarded->Discard();

    delete frame;
    QVERIFY(shownAlive.isNull());
    QVERIFY(discardedAlive.isNull());
    QTest::qWait(0);
    QCOMPARE(answered, 0);
}

void tst_dialogbuttons::anEmptyFrameDrawsNothingUntilTheNextDialog(){
    ModelessDialog *first = new ModelessDialog();
    first->Execute();
    ModelessDialogFrame *frame = TakeTemporaryFrame();
    QVERIFY(frame);
    QVERIFY(frame->height() > 0);
    QVERIFY(frame->updatesEnabled());

    first->Discard();
    QCOMPARE(frame->height(), 0);
    QVERIFY2(!frame->updatesEnabled(), "an empty frame still draws");

    Application::SetTemporaryDialogFrame(frame);
    ModelessDialog *second = new ModelessDialog();
    second->Execute();
    QCOMPARE(TakeTemporaryFrame(), frame);
    QVERIFY(frame->Dialogs().contains(second));
    QVERIFY(frame->height() > 0);
    QVERIFY2(frame->updatesEnabled(), "the next dialog was not drawn");
    QVERIFY(second->updatesEnabled());
    delete frame;
}

void tst_dialogbuttons::aRenewedDialogStaysUpAndADiscardedOneDoesNotComeBack(){
    int answered = 0;
    ModelessDialog *dialog = new ModelessDialog();
    dialog->SetAutoCancel(false);
    dialog->SetButtons(Dialog::Restart | Dialog::Close);
    dialog->SetCallBack([&](bool){ answered++;});
    QPointer<ModelessDialog> alive(dialog);
    dialog->Execute();
    ModelessDialogFrame *frame = TakeTemporaryFrame();
    QVERIFY(frame);
    QVERIFY(frame->Dialogs().contains(dialog));

    dialog->Renew();
    QVERIFY(frame->Dialogs().contains(dialog));
    QCOMPARE(frame->Dialogs().size(), 1);
    QCOMPARE(answered, 0);
    QVERIFY(alive);

    dialog->Discard();
    QVERIFY(!frame->Dialogs().contains(dialog));
    dialog->Renew();
    QVERIFY2(!frame->Dialogs().contains(dialog), "a discarded dialog came back on 'Renew'");
    QVERIFY(!Application::GetTemporaryDialogFrame());
    QCOMPARE(answered, 0);

    QTRY_VERIFY(alive.isNull());
    delete frame;
}

void tst_dialogbuttons::aModelessDialogGoesWithItsDestroyedSignalIntact(){
    ModelessDialog *dialog = new ModelessDialog();
    QAccessibleInterface *cached = QAccessible::queryAccessibleInterface(dialog);
    QVERIFY(cached);
    const QAccessible::Id id = QAccessible::uniqueId(cached);
    QVERIFY(QAccessible::accessibleInterface(id));

    int heard = 0;
    connect(dialog, &ModelessDialog::Returned, this, [&heard](){ heard++;});
    QPointer<ModelessDialog> alive(dialog);

    QTest::failOnWarning(QRegularExpression(QStringLiteral("wildcard call disconnects")));
    dialog->Discard();
    emit dialog->Returned();
    QCOMPARE(heard, 0);

    QTRY_VERIFY(alive.isNull());
    QVERIFY(!QAccessible::accessibleInterface(id));
}

void tst_dialogbuttons::aLongPieceOfWorkIsTheDialogsCard(){
    QPointer<BusyDialog> busy = new BusyDialog(QStringLiteral("Moving the data..."));
    busy->Open();
    QVERIFY(busy->isVisible());
    QVERIFY(busy->windowFlags().testFlag(Qt::FramelessWindowHint));
    QCOMPARE(busy->windowModality(), Qt::ApplicationModal);
    QCOMPARE(busy->palette().color(QPalette::WindowText), Theme::Color(Theme::PreviewText));

    QProgressBar *bar = busy->findChild<QProgressBar*>();
    QVERIFY(bar);
    QCOMPARE(bar->minimum(), 0);
    QCOMPARE(bar->maximum(), 0);
    QVERIFY(busy->findChildren<QAbstractButton*>().isEmpty());
    QLabel *words = busy->findChild<QLabel*>();
    QVERIFY(words);
    QCOMPARE(words->text(), QStringLiteral("Moving the data..."));

    const QRect screen = QGuiApplication::primaryScreen()->availableGeometry();
    QCOMPARE(busy->width(), qMin(screen.width(), busy->ScaleByDevice(MINIMUL_DIALOG_WIDTH)));
    QCOMPARE(busy->y(), screen.top() + busy->ScaleByDevice(DIALOG_TOP_MARGIN));

    busy->hide();
    busy->deleteLater();
    QTRY_VERIFY(!busy);
}

void tst_dialogbuttons::aDialogIsDraggedOnlyByItsOwnCard(){
    ModalDialog dialog;
    dialog.setGeometry(100, 100, 400, 200);
    DialogComboBox combo(&dialog);
    combo.setGeometry(20, 100, 200, 30);
    combo.addItems(QStringList() << QStringLiteral("a") << QStringLiteral("b"));
    dialog.show();

    auto send = [](QWidget *to, QEvent::Type type, QPoint at){
        const bool move = type == QEvent::MouseMove;
        const bool up = type == QEvent::MouseButtonRelease;
        QMouseEvent ev(type, at, to->mapToGlobal(at),
                       move ? Qt::NoButton : Qt::LeftButton,
                       up ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(to, &ev);
    };

    const QPoint before = dialog.pos();
    send(&combo, QEvent::MouseButtonPress, QPoint(10, 10));
    send(&combo, QEvent::MouseMove, QPoint(12, 11));
    combo.hidePopup();
    QCOMPARE(dialog.pos(), before);

    send(&dialog, QEvent::MouseButtonPress, QPoint(50, 50));
    send(&dialog, QEvent::MouseMove, QPoint(57, 54));
    QCOMPARE(dialog.pos(), before + QPoint(7, 4));
    QMouseEvent right(QEvent::MouseButtonRelease, QPointF(50, 50),
                      QPointF(dialog.mapToGlobal(QPoint(50, 50))),
                      Qt::RightButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&dialog, &right);
    send(&dialog, QEvent::MouseMove, QPoint(51, 50));
    QCOMPARE(dialog.pos(), before + QPoint(8, 4));

    const QPoint after = dialog.pos();
    send(&dialog, QEvent::MouseButtonRelease, QPoint(50, 50));
    send(&combo, QEvent::MouseMove, QPoint(12, 11));
    QCOMPARE(dialog.pos(), after);

    send(&dialog, QEvent::MouseButtonPress, QPoint(50, 50));
    {
        QWidget over;
        over.setWindowModality(Qt::ApplicationModal);
        over.show();
        over.hide();
    }
    send(&combo, QEvent::MouseMove, QPoint(12, 11));
    QCOMPARE(dialog.pos(), after);

    send(&dialog, QEvent::MouseButtonPress, QPoint(50, 50));
    QEvent deactivated(QEvent::WindowDeactivate);
    QApplication::sendEvent(&dialog, &deactivated);
    send(&combo, QEvent::MouseMove, QPoint(12, 11));
    QCOMPARE(dialog.pos(), after);
}

QTEST_MAIN(tst_dialogbuttons)
#include "tst_dialogbuttons.moc"
