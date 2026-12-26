#include "switch.hpp"
#include "const.hpp"

#include <QtTest>
#include <QDir>
#include <QImage>
#include <QPainter>
#include <QCursor>
#include <QThreadPool>

#include "lightnode.hpp"
#include "nodepreview.hpp"
#include "theme.hpp"
#include "application.hpp"

#include "view.hpp"
#include "treebank.hpp"
#include "testsupport.hpp"

namespace {

QImage MakeImage(const QSize &size){
    QImage image(size, QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    for(int i = 0; i < size.width(); i += 7){
        painter.setPen(QColor(i % 256, (i * 3) % 256, (i * 7) % 256));
        painter.drawLine(i, 0, size.width() - i, size.height());
    }
    painter.end();
    return image;
}

QString ThumbnailPath(ViewNode *vn){
    return Application::ThumbnailDirectory() + vn->GetImageFileName();
}

}

class tst_thumbnail : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void setImageWritesTheFileStraightAway();
    void setImageKeepsOnlyTheSmallCopyInMemory();
    void theSavedFileKeepsTheCaptureSize();
    void largeImageComesFromTheFile();
    void largeImageFallsBackToTheResidentCopy();
    void setImageAgainOverwritesTheSameFile();
    void clearingTheImageRemovesTheFile();

    void aPrivateNodesPictureStaysInMemory();
    void aPrivateNodesHistoryIsNeverSaved();
    void anEmptyPictureOfAPrivateNodeKeepsItPrivate();
    void goingOffTheDiskTakesTheFilesAndKeepsWhatMemoryHolds();
    void aCopyOfAPrivateNodeHasNoFiles();
    void aCopyMadeOffTheDiskCopiesNoFile();
    void aCopyOfANodeJustBackFromPrivateWritesWhatMemoryHolds();
    void aNodeWaitsForItsPictureToBeReadBeforeItGoes();

    void aTakenPictureReachesItsNodeOnALaterTurn();
    void theLastPictureTakenIsTheOneKept();
    void aViewPartedFromItsNodeLeavesItThePicture_data();
    void aViewPartedFromItsNodeLeavesItThePicture();
    void aNodeGoneBeforeItsPictureIsNotTouched();
    void aTabGonePrivateMeanwhileWritesNoFile();
    void theSaveWaitsForThePictureOfATabJustLeft();

    void aFolderBorrowsThePictureOfTheTabItWouldOpen();
    void nothingToBorrowLeavesTheFolderWithoutAPicture();

    void thePreviewGoesUnderTheTab();
    void thePreviewFlipsAboveTheTabWhenThereIsNoRoomBelow();
    void thePreviewStaysOnTheScreen();
    void thePreviewStaysOnTheScreen_data();

    void thePreviewLeavesOutWhatIsNotThere();
    void aFolderNamesItsLastOpenedChildrenFirst();
    void thePreviewKnowsWhichTabItIsWaitingFor();
    void thePreviewHeldStaysAwayUntilThePointerMoves();
    void thePreviewGoesWhenTheFocusWindowChanges();
    void thePreviewGoesBesideTheBarOnThePageSide_data();
    void thePreviewGoesBesideTheBarOnThePageSide();
    void thePreviewStaysUpFromOneTabToTheNext();
    void thePreviewComesBackAtOnceSoonAfterItWent();

private:
    ViewNode *m_Root;
};

class BareView : public QObject, public View {
public:
    BareView(ViewNode *vn) : QObject(nullptr), View(nullptr) { SetViewNode(vn);}
    QObject *base() override { return this;}
    QSize size() override { return QSize();}
    void resize(QSize) override {}
    void show() override {}
    void hide() override {}
    void raise() override {}
    void lower() override {}
    void repaint() override {}
    bool visible() override { return false;}
    void setFocus(Qt::FocusReason = Qt::OtherFocusReason) override {}
};

static void Drop(ViewNode *vn){
    if(vn->GetParent()) vn->GetParent()->RemoveChild(vn);
    vn->Delete();
}

void tst_thumbnail::initTestCase(){
    TestSupport::SilenceDebugOutput();
    QDir().mkpath(Application::ThumbnailDirectory());
    QDir().mkpath(Application::HistoryDirectory());
    m_Root = new ViewNode();
}

void tst_thumbnail::cleanup(){
    QDir dir(Application::ThumbnailDirectory());
    for(const QString &name : dir.entryList(QDir::Files))
        QFile::remove(Application::ThumbnailDirectory() + name);
    QDir history(Application::HistoryDirectory());
    for(const QString &name : history.entryList(QDir::Files))
        QFile::remove(Application::HistoryDirectory() + name);
}

namespace {
int FilesIn(const QString &directory){
    return QDir(directory).entryList(QDir::Files).length();
}
}

void tst_thumbnail::aPrivateNodesPictureStaysInMemory(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 1);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), true);
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 0);
    QVERIFY(vn->GetImageFileName().isEmpty());
    QVERIFY(vn->IsOffDisk());
    QCOMPARE(vn->GetImage().size(), RESIDENT_THUMBNAIL_SIZE);
    QCOMPARE(vn->GetLargeImage().size(), RESIDENT_THUMBNAIL_SIZE);

    vn->SaveImageIfNeed();
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 0);
    Drop(vn);
}

void tst_thumbnail::aPrivateNodesHistoryIsNeverSaved(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetHistoryData(QByteArrayLiteral("history"), true);
    vn->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 0);
    QVERIFY(vn->GetHistoryFileName().isEmpty());
    QCOMPARE(vn->GetHistoryData(), QByteArrayLiteral("history"));
    Drop(vn);
}

void tst_thumbnail::aTakenPictureReachesItsNodeOnALaterTurn(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    BareView view(vn);
    view.SetThumbnailFrom(MakeImage(QSize(1600, 900)));
    QVERIFY(vn->GetImageFileName().isEmpty());
    QTRY_VERIFY(!vn->GetImageFileName().isEmpty());
    QCOMPARE(vn->GetLargeImage().size(), SAVING_THUMBNAIL_SIZE);
    QCOMPARE(vn->GetImage().size(), RESIDENT_THUMBNAIL_SIZE);

    vn->SetImage(QImage(), false);
    view.SetThumbnailFrom(MakeImage(QSize(1600, 900)));
    view.FinishThumbnail();
    QVERIFY(QFileInfo(ThumbnailPath(vn)).isFile());
    vn->SetImage(QImage(), false);
    QTest::qWait(50);
    QVERIFY(vn->GetImageFileName().isEmpty());
    view.SetViewNode(nullptr);
    Drop(vn);
}

void tst_thumbnail::theLastPictureTakenIsTheOneKept(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    BareView view(vn);
    QImage large(QSize(3200, 2400), QImage::Format_ARGB32), small(QSize(400, 300), QImage::Format_ARGB32);
    large.fill(Qt::red);
    small.fill(Qt::blue);
    view.SetThumbnailFrom(large);
    view.SetThumbnailFrom(small);
    QTRY_VERIFY(!vn->GetImage().isNull());
    QTest::qWait(100);
    QVERIFY(qBlue(vn->GetImage().pixel(10, 10)) > 200);
    QVERIFY(qRed(vn->GetImage().pixel(10, 10)) < 50);
    view.SetViewNode(nullptr);
    Drop(vn);
}

void tst_thumbnail::aViewPartedFromItsNodeLeavesItThePicture_data(){
    QTest::addColumn<int>("way");
    QTest::newRow("deleted") << 0;
    QTest::newRow("deleted later") << 1;
    QTest::newRow("orphaned") << 2;
    QTest::newRow("given another node") << 3;
    QTest::newRow("the node taken to the trash") << 4;
}

void tst_thumbnail::aViewPartedFromItsNodeLeavesItThePicture(){
    QFETCH(int, way);
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    BareView *view = new BareView(vn);
    view->SetThumbnailFrom(MakeImage(QSize(1600, 900)));
    switch(way){
    case 0: delete view; view = nullptr; break;
    case 1: view->DeleteLater(); view = nullptr; break;
    case 2: view->Orphan(); break;
    case 3: view->SetViewNode(nullptr); break;
    case 4: view->ForgetViewNode(vn); break;
    }
    QVERIFY(QFileInfo(ThumbnailPath(vn)).isFile());
    QCOMPARE(vn->GetLargeImage().size(), SAVING_THUMBNAIL_SIZE);
    QCoreApplication::processEvents();
    delete view;
    Drop(vn);
}

void tst_thumbnail::aNodeGoneBeforeItsPictureIsNotTouched(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    BareView *view = new BareView(vn);
    vn->SetView(view);
    QPointer<QObject> alive(view);
    view->SetThumbnailFrom(MakeImage(QSize(1600, 900)));
    Drop(vn);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QTRY_VERIFY(!alive);
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 0);
}

void tst_thumbnail::aTabGonePrivateMeanwhileWritesNoFile(){
    ViewNode *folder = m_Root->MakeChild();
    folder->SetTitle(QStringLiteral("folder"));
    ViewNode *vn = folder->MakeChild();
    vn->SetHoldView(true);
    BareView view(vn);
    view.SetThumbnailFrom(MakeImage(QSize(1600, 900)));
    folder->SetTitle(QStringLiteral("folder;Private"));
    QTRY_VERIFY(!vn->GetImage().isNull());
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 0);
    QVERIFY(vn->IsOffDisk());
    view.SetViewNode(nullptr);
    Drop(vn);
    Drop(folder);
}

void tst_thumbnail::theSaveWaitsForThePictureOfATabJustLeft(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    SharedView view(new BareView(vn));
    TreeBank::AppendToAllViews(view);
    view->SetThumbnailFrom(MakeImage(QSize(1600, 900)));
    TreeBank::UpdateCurrentThumbnails();
    TreeBank::RemoveFromAllViews(view);
    QVERIFY(QFileInfo(ThumbnailPath(vn)).isFile());
    view->SetViewNode(nullptr);
    view.reset();
    Drop(vn);
}

void tst_thumbnail::anEmptyPictureOfAPrivateNodeKeepsItPrivate(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetHistoryData(QByteArrayLiteral("history"), true);
    vn->SetImage(QImage(), true);
    QVERIFY(vn->IsOffDisk());
    vn->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 0);
    Drop(vn);
}

void tst_thumbnail::goingOffTheDiskTakesTheFilesAndKeepsWhatMemoryHolds(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    vn->SetHistoryData(QByteArrayLiteral("history"), false);
    vn->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 1);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 1);

    vn->SetOffDisk(true);
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 0);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 0);
    QVERIFY(vn->GetImageFileName().isEmpty());
    QVERIFY(vn->GetHistoryFileName().isEmpty());
    QVERIFY(!vn->GetImage().isNull());
    QCOMPARE(vn->GetHistoryData(), QByteArrayLiteral("history"));

    vn->SetOffDisk(false);
    vn->SaveImageIfNeed();
    vn->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 1);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 1);
    Drop(vn);
}

void tst_thumbnail::aCopyOfAPrivateNodeHasNoFiles(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), true);
    vn->SetHistoryData(QByteArrayLiteral("history"), true);
    ViewNode *copy = vn->Clone();
    QVERIFY(copy);
    QVERIFY(copy->IsOffDisk());
    QVERIFY(copy->GetImageFileName().isEmpty());
    QVERIFY(copy->GetHistoryFileName().isEmpty());
    QVERIFY(!copy->GetImage().isNull());
    copy->SaveImageIfNeed();
    copy->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 0);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 0);
    Drop(copy);
    Drop(vn);
}

void tst_thumbnail::aCopyMadeOffTheDiskCopiesNoFile(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    vn->SetHistoryData(QByteArrayLiteral("history"), false);
    vn->SaveImageIfNeed();
    vn->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 1);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 1);

    ViewNode *copy = vn->Clone(nullptr, true);
    QVERIFY(copy);
    QVERIFY(copy->IsOffDisk());
    QVERIFY(copy->GetImageFileName().isEmpty());
    QVERIFY(copy->GetHistoryFileName().isEmpty());
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 1);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 1);
    Drop(copy);
    Drop(vn);
}

void tst_thumbnail::aCopyOfANodeJustBackFromPrivateWritesWhatMemoryHolds(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);
    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), true);
    vn->SetHistoryData(QByteArrayLiteral("history"), true);
    vn->SetOffDisk(false);
    ViewNode *copy = vn->Clone();
    QVERIFY(copy);
    QVERIFY(!copy->IsOffDisk());
    copy->SaveImageIfNeed();
    copy->SaveHistoryIfNeed();
    QCOMPARE(FilesIn(Application::ThumbnailDirectory()), 1);
    QCOMPARE(FilesIn(Application::HistoryDirectory()), 1);
    Drop(copy);
    Drop(vn);
}

void tst_thumbnail::aNodeWaitsForItsPictureToBeReadBeforeItGoes(){
    ViewNode *source = m_Root->MakeChild();
    source->SetHoldView(true);
    source->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    const QString name = source->GetImageFileName();

    {   ViewNode *vn = m_Root->MakeChild();
        vn->SetHoldView(true);
        vn->SetImageFileName(name);
        QVERIFY(vn->GetImage().isNull());
        QTRY_COMPARE(vn->GetImage().size(), RESIDENT_THUMBNAIL_SIZE);
        Drop(vn);
    }

    for(int i = 0; i < 20; i++){
        ViewNode *vn = m_Root->MakeChild();
        vn->SetHoldView(true);
        vn->SetImageFileName(name);
        QVERIFY(vn->GetImage().isNull());
        Drop(vn);
    }
    QThreadPool::globalInstance()->waitForDone();
    Drop(source);
}

void tst_thumbnail::setImageWritesTheFileStraightAway(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    QVERIFY(vn->GetImageFileName().isEmpty());

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);

    QVERIFY(!vn->GetImageFileName().isEmpty());
    QVERIFY(QFileInfo(ThumbnailPath(vn)).isFile());

    Drop(vn);
}

void tst_thumbnail::setImageKeepsOnlyTheSmallCopyInMemory(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);

    QCOMPARE(vn->GetImage().size(), RESIDENT_THUMBNAIL_SIZE);
    QVERIFY(RESIDENT_THUMBNAIL_SIZE.width()  < SAVING_THUMBNAIL_SIZE.width());
    QVERIFY(RESIDENT_THUMBNAIL_SIZE.height() < SAVING_THUMBNAIL_SIZE.height());

    Drop(vn);
}

void tst_thumbnail::theSavedFileKeepsTheCaptureSize(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);

    QCOMPARE(QImage(ThumbnailPath(vn)).size(), SAVING_THUMBNAIL_SIZE);

    Drop(vn);
}

void tst_thumbnail::largeImageComesFromTheFile(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);

    QCOMPARE(vn->GetLargeImage().size(), SAVING_THUMBNAIL_SIZE);
    QVERIFY(vn->GetLargeImage().size() != vn->GetImage().size());

    Drop(vn);
}

void tst_thumbnail::largeImageFallsBackToTheResidentCopy(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    QFile::remove(ThumbnailPath(vn));

    QCOMPARE(vn->GetLargeImage().size(), RESIDENT_THUMBNAIL_SIZE);

    Drop(vn);
}

void tst_thumbnail::setImageAgainOverwritesTheSameFile(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    const QString first = vn->GetImageFileName();

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);

    QCOMPARE(vn->GetImageFileName(), first);
    QCOMPARE(QDir(Application::ThumbnailDirectory()).entryList(QDir::Files).length(), 1);

    Drop(vn);
}

void tst_thumbnail::clearingTheImageRemovesTheFile(){
    ViewNode *vn = m_Root->MakeChild();
    vn->SetHoldView(true);

    vn->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    const QString path = ThumbnailPath(vn);

    vn->SetImage(QImage(), false);

    QVERIFY(vn->GetImageFileName().isEmpty());
    QVERIFY(vn->GetImage().isNull());
    QVERIFY(!QFile::exists(path));

    Drop(vn);
}

void tst_thumbnail::aFolderBorrowsThePictureOfTheTabItWouldOpen(){
    ViewNode *folder = m_Root->MakeChild();
    ViewNode *first  = folder->MakeChild();
    ViewNode *second = folder->MakeChild();
    first->SetHoldView(true);
    second->SetHoldView(true);

    first->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);
    second->SetImage(MakeImage(SAVING_THUMBNAIL_SIZE), false);

    QVERIFY(folder->IsDirectory());
    QVERIFY(folder->GetImage().isNull());

    QCOMPARE(folder->ImageOwner(), static_cast<Node*>(first));

    second->ResetPrimaryPath();
    QCOMPARE(folder->ImageOwner(), static_cast<Node*>(second));

    QCOMPARE(folder->VisibleImage().size(), RESIDENT_THUMBNAIL_SIZE);
    QCOMPARE(folder->VisibleLargeImage().size(), SAVING_THUMBNAIL_SIZE);

    Drop(folder);
}

void tst_thumbnail::nothingToBorrowLeavesTheFolderWithoutAPicture(){
    ViewNode *folder = m_Root->MakeChild();
    ViewNode *child  = folder->MakeChild();
    child->SetHoldView(true);

    QVERIFY(!folder->ImageOwner());
    QVERIFY(folder->VisibleImage().isNull());
    QVERIFY(folder->VisibleLargeImage().isNull());

    Drop(folder);
}

void tst_thumbnail::thePreviewGoesUnderTheTab(){
    const QRect screen(0, 0, 1920, 1080);
    const QSize size(272, 227);
    const QRect tab(800, 30, 150, 28);

    const QRect placed = NodePreview::Place(tab, tab, Qt::BottomEdge, size, screen, 4);

    QCOMPARE(placed.size(), size);
    QCOMPARE(placed.y(), tab.y() + tab.height() + 4);
    QVERIFY(qAbs(placed.center().x() - tab.center().x()) <= 1);
}

void tst_thumbnail::thePreviewFlipsAboveTheTabWhenThereIsNoRoomBelow(){
    const QRect screen(0, 0, 1920, 1080);
    const QSize size(272, 227);
    const QRect tab(800, 1040, 150, 28);

    const QRect placed = NodePreview::Place(tab, tab, Qt::BottomEdge, size, screen, 4);

    QCOMPARE(placed.y(), tab.y() - 4 - size.height());
    QVERIFY(placed.y() >= screen.y());
}

void tst_thumbnail::thePreviewStaysOnTheScreen_data(){
    QTest::addColumn<QRect>("screen");
    QTest::addColumn<QRect>("tab");

    const QRect main(0, 0, 1920, 1080);

    QTest::newRow("left edge")   << main << QRect(0, 30, 150, 28);
    QTest::newRow("right edge")  << main << QRect(1900, 30, 150, 28);
    QTest::newRow("bottom edge") << main << QRect(800, 1070, 150, 28);
    QTest::newRow("top edge")    << main << QRect(800, 0, 150, 28);
    QTest::newRow("negative origin") << QRect(-1920, -200, 1920, 1080)
                                     << QRect(-1900, -170, 150, 28);
    QTest::newRow("tiny screen") << QRect(0, 0, 400, 200) << QRect(100, 90, 150, 28);
}

void tst_thumbnail::thePreviewStaysOnTheScreen(){
    QFETCH(QRect, screen);
    QFETCH(QRect, tab);

    const QSize size(272, 227);
    foreach(Qt::Edge side, QList<Qt::Edge>() << Qt::TopEdge << Qt::BottomEdge
                                             << Qt::LeftEdge << Qt::RightEdge){
        const QRect placed = NodePreview::Place(tab, tab, side, size, screen, 4);

        QCOMPARE(placed.size(), size);
        QVERIFY2(placed.x() >= screen.x(),
                 qPrintable(QStringLiteral("x %1 is left of the screen").arg(placed.x())));
        QVERIFY2(placed.y() >= screen.y(),
                 qPrintable(QStringLiteral("y %1 is above the screen").arg(placed.y())));
        if(size.width() <= screen.width())
            QVERIFY(placed.x() + placed.width() <= screen.x() + screen.width());
        if(size.height() <= screen.height())
            QVERIFY(placed.y() + placed.height() <= screen.y() + screen.height());
    }
}

void tst_thumbnail::thePreviewLeavesOutWhatIsNotThere(){
    const QSize full = NodePreview::SizeFor(true, true);
    const QSize noHost = NodePreview::SizeFor(true, false);
    const QSize noImage = NodePreview::SizeFor(false, true);
    const QSize words = NodePreview::SizeFor(false, false);

    QVERIFY(noHost.height() < full.height());
    QVERIFY(noImage.height() < noHost.height());
    QVERIFY(words.height() < noImage.height());
    QCOMPARE(full.height() - noHost.height(), noImage.height() - words.height());
    foreach(const QSize &size, QList<QSize>() << noHost << noImage << words)
        QCOMPARE(size.width(), full.width());

    NodePreview *preview = NodePreview::Instance();
    const QRect tab(100, 30, 150, 28);
    const QPoint pointer = QCursor::pos() + QPoint(2, 2);
    preview->Dismiss();
    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, pointer, nullptr);
    QTRY_VERIFY(preview->isVisible());
    QTRY_COMPARE(preview->size(), words);
    preview->Dismiss();

    const int line = noImage.height() - words.height();
    QCOMPARE(NodePreview::SizeFor(false, false, 3).height(), words.height() + line * 3);
    const QStringList items = QStringList() << QStringLiteral("a") << QStringLiteral("b") << QStringLiteral("c");
    preview->Request(QImage(), QStringLiteral("f"), QString(), tab, tab, Qt::BottomEdge, pointer, nullptr, items, 0);
    QTRY_COMPARE(preview->size(), NodePreview::SizeFor(false, false, 3));
    preview->Request(QImage(), QStringLiteral("g"), QString(), tab, tab, Qt::BottomEdge, pointer, nullptr, items, 2);
    QTRY_COMPARE(preview->size(), NodePreview::SizeFor(false, false, 4));
    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, pointer, nullptr);
    QTRY_COMPARE(preview->size(), words);
    preview->Dismiss();
}

void tst_thumbnail::aFolderNamesItsLastOpenedChildrenFirst(){
    ViewNode folder;
    QVERIFY(folder.ChildTitlesLastOpenedFirst(3).isEmpty());
    const QDateTime base = QDateTime::currentDateTime();
    const auto add = [&](const QString &title, int seconds){
        ViewNode *nd = folder.MakeChild();
        nd->SetTitle(title);
        nd->SetLastAccessDate(base.addSecs(seconds));
        return nd;
    };
    Node *oldest = add(QStringLiteral("oldest"), 0);
    Node *middle = add(QStringLiteral("middle"), 10);
    Node *same = add(QStringLiteral("same"), 10);
    Node *newest = add(QStringLiteral("newest"), 30);
    const QList<Node*> kept = QList<Node*>() << oldest << middle << same << newest;
    folder.SetChildren(kept);

    folder.SetPrimary(newest);
    QCOMPARE(folder.ChildTitlesLastOpenedFirst(3), QStringList() << QStringLiteral("newest")
             << QStringLiteral("middle") << QStringLiteral("same"));
    QCOMPARE(folder.GetChildren(), kept);

    folder.SetPrimary(middle);
    QCOMPARE(folder.ChildTitlesLastOpenedFirst(3), QStringList() << QStringLiteral("middle")
             << QStringLiteral("newest") << QStringLiteral("same"));
    folder.SetPrimary(nullptr);
    QCOMPARE(folder.ChildTitlesLastOpenedFirst(2), QStringList() << QStringLiteral("oldest")
             << QStringLiteral("newest"));
}

void tst_thumbnail::thePreviewKnowsWhichTabItIsWaitingFor(){
    NodePreview *preview = NodePreview::Instance();
    const QRect tab(100, 30, 150, 28);

    preview->Dismiss();
    QVERIFY(!preview->IsAbout(QStringLiteral("t"), tab));

    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, QPoint(120, 40), nullptr);
    QVERIFY(preview->IsAbout(QStringLiteral("t"), tab));
    QVERIFY(!preview->IsAbout(QStringLiteral("u"), tab));
    QVERIFY(!preview->IsAbout(QStringLiteral("t"), tab.translated(150, 0)));

    preview->Dismiss();
    QVERIFY(!preview->IsAbout(QStringLiteral("t"), tab));
}

void tst_thumbnail::thePreviewHeldStaysAwayUntilThePointerMoves(){
    NodePreview *preview = NodePreview::Instance();
    const QRect tab(100, 30, 150, 28);
    const QPoint held(120, 40);

    preview->HoldUntilPointerMoves(held);
    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, held, nullptr);
    QVERIFY(!preview->IsAbout(QStringLiteral("t"), tab));

    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, held + QPoint(1, 0), nullptr);
    QVERIFY(preview->IsAbout(QStringLiteral("t"), tab));

    preview->Dismiss();
    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, held, nullptr);
    QVERIFY(preview->IsAbout(QStringLiteral("t"), tab));
    preview->Dismiss();
}

void tst_thumbnail::thePreviewGoesWhenTheFocusWindowChanges(){
    NodePreview *preview = NodePreview::Instance();
    const QRect tab(100, 30, 150, 28);
    const QPoint pointer(120, 40);

    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, pointer, nullptr);
    QVERIFY(preview->IsAbout(QStringLiteral("t"), tab));

    emit qGuiApp->focusWindowChanged(nullptr);
    QVERIFY(!preview->IsAbout(QStringLiteral("t"), tab));

    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, QCursor::pos(), nullptr);
    QVERIFY(!preview->IsAbout(QStringLiteral("t"), tab));
    preview->Request(QImage(), QStringLiteral("t"), QString(), tab, tab, Qt::BottomEdge, QCursor::pos() + QPoint(1, 0), nullptr);
    QVERIFY(preview->IsAbout(QStringLiteral("t"), tab));
    preview->Dismiss();
}

void tst_thumbnail::thePreviewGoesBesideTheBarOnThePageSide_data(){
    QTest::addColumn<QRect>("bar");
    QTest::addColumn<int>("side");

    QTest::newRow("top")    << QRect(0,    100, 1920, 80) << int(Qt::BottomEdge);
    QTest::newRow("bottom") << QRect(0,    900, 1920, 80) << int(Qt::TopEdge);
    QTest::newRow("left")   << QRect(0,    0,   300, 1080) << int(Qt::RightEdge);
    QTest::newRow("right")  << QRect(1620, 0,   300, 1080) << int(Qt::LeftEdge);
}

void tst_thumbnail::thePreviewGoesBesideTheBarOnThePageSide(){
    QFETCH(QRect, bar);
    QFETCH(int, side);

    const QRect screen(0, 0, 1920, 1080);
    const QSize size(272, 227);
    const bool horizontal = bar.width() > bar.height();
    const QRect tab = horizontal
        ? QRect(800, bar.y(), 150, 28)
        : QRect(bar.x(), 500, bar.width() / 2, 28);

    const QRect placed = NodePreview::Place(tab, bar, Qt::Edge(side), size, screen, 4);

    QCOMPARE(placed.size(), size);
    switch(side){
    case Qt::BottomEdge: QCOMPARE(placed.y(), bar.y() + bar.height() + 4); break;
    case Qt::TopEdge:    QCOMPARE(placed.y() + placed.height() + 4, bar.y()); break;
    case Qt::RightEdge:  QCOMPARE(placed.x(), bar.x() + bar.width() + 4); break;
    case Qt::LeftEdge:   QCOMPARE(placed.x() + placed.width() + 4, bar.x()); break;
    }
    if(horizontal) QVERIFY(qAbs(placed.center().x() - tab.center().x()) <= 1);
    else           QVERIFY(qAbs(placed.center().y() - tab.center().y()) <= 1);
    QVERIFY(!placed.intersects(bar));
}

void tst_thumbnail::thePreviewStaysUpFromOneTabToTheNext(){
    NodePreview *preview = NodePreview::Instance();
    const QRect bar(0, 0, 1920, 40);
    const QRect first(100, 6, 150, 28);
    const QRect second(250, 6, 150, 28);
    const QPoint pointer = QCursor::pos() + QPoint(1, 1);

    preview->HoldUntilPointerMoves(QPoint(-10000, -10000));
    preview->Request(QImage(), QStringLiteral("a"), QString(), first, bar, Qt::BottomEdge, pointer, nullptr);
    preview->LeaveItem();
    QVERIFY(!preview->IsAbout(QStringLiteral("a"), first));
    QTest::qWait(700);
    QVERIFY(!preview->isVisible());

    preview->Request(QImage(), QStringLiteral("a"), QString(), first, bar, Qt::BottomEdge, pointer, nullptr);
    QTRY_VERIFY(preview->isVisible());
    preview->LeaveItem();
    QVERIFY(preview->isVisible());

    preview->Request(QImage(), QStringLiteral("b"), QString(), second, bar, Qt::BottomEdge, pointer, nullptr);
    QVERIFY(preview->isVisible());
    QVERIFY(preview->IsAbout(QStringLiteral("b"), second));

    preview->Dismiss();
    QVERIFY(!preview->isVisible());
}

void tst_thumbnail::thePreviewComesBackAtOnceSoonAfterItWent(){
    NodePreview *preview = NodePreview::Instance();
    const QRect bar(0, 0, 1920, 40);
    const QRect first(100, 6, 150, 28);
    const QRect second(250, 6, 150, 28);
    const QPoint pointer = QCursor::pos() + QPoint(3, 3);

    preview->HoldUntilPointerMoves(QPoint(-10000, -10000));
    preview->Request(QImage(), QStringLiteral("a"), QString(), first, bar, Qt::BottomEdge, pointer, nullptr);
    QTRY_VERIFY(preview->isVisible());
    preview->Dismiss();
    QVERIFY(!preview->isVisible());

    preview->Request(QImage(), QStringLiteral("b"), QString(), second, bar, Qt::BottomEdge, pointer, nullptr);
    QVERIFY(preview->isVisible());

    preview->HoldUntilPointerMoves(pointer);
    preview->Request(QImage(), QStringLiteral("a"), QString(), first, bar, Qt::BottomEdge, pointer + QPoint(1, 0), nullptr);
    QVERIFY(!preview->isVisible());
    QVERIFY(preview->IsAbout(QStringLiteral("a"), first));

    preview->Dismiss();
    preview->Request(QImage(), QStringLiteral("b"), QString(), second, bar, Qt::BottomEdge, pointer, nullptr);
    QVERIFY(!preview->isVisible());
    preview->Dismiss();
}

QTEST_MAIN(tst_thumbnail)
#include "tst_thumbnail.moc"
