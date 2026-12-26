#include <QtTest>
#include <QDateTime>
#include <QNetworkCookie>
#include <QFile>
#include <QFileInfo>
#include <QDirIterator>
#include <QRegularExpression>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QKeyEvent>

#include "switch.hpp"
#include "const.hpp"
#include "application.hpp"
#include "edgewebviewstate.hpp"
#include "menuiconrow.hpp"
#include "extensionhostwire.hpp"
#include "edgeeventsubscriptions.hpp"
#include "edgeunadoptedcontroller.hpp"

#ifdef EDGEWEBVIEW

#define QUOTE "\""

class tst_edgestate : public QObject {
    Q_OBJECT

private slots:
    void aViewAsksForTheEnvironmentOnce();
    void theEnvironmentLeadsToAController();
    void theLastLoadAskedForBeforeReadyIsTheOneRead();
    void aHeldLoadKeepsItsMethodHeadersAndBody();
    void aHeldStringDocumentComesOutAsOne();
    void aRetiredViewDoesNotAskForAController();
    void aControllerWhichArrivesForARetiredViewIsClosed();
    void aControllerWhichArrivesForAFailedViewIsClosed();
    void aReadyViewClosesTheControllerItOwns();
    void retiringTwiceClosesNothingTwice();
    void aFailedEnvironmentIsReportedOnce();
    void aFailedControllerIsReportedOnce();
    void aFailureSaysOnlyWhatIsKnown();
    void aFailureAfterRetirementIsNotReported();

    void theFirstWaiterStartsCreation();
    void aSecondWaiterDuringCreationDoesNotStartASecondOne();
    void aWaiterArrivingAfterTheEnvironmentIsAnsweredAtOnce();
    void everyWaiterIsAnsweredExactlyOnce();
    void aWaiterWhichWentAwayIsNotAnswered();
    void anEnvironmentWhichArrivesForNobodyIsStillReady();
    void aWaiterAfterAFailureStartsCreationAgain();
    void aWaiterWithoutATokenIsNotAWaiter();
    void aPrewarmStartsCreationForNobody();
    void aViewWhichJoinedAPrewarmIsToldTheSecondAnswer();
    void aPrewarmWhichFailsForNobodyIsFailed();

    void theControllerIsNotReadyUntilTheScriptIsIn();
    void aViewRetiredWhileTheScriptIsRegisteredStillClosesItsController();
    void aScriptWhichCouldNotBeRegisteredStillLetsThePageThrough();
    void theScriptAnswerAfterRetirementDoesNothing();

    void theFirstViewOfAPrivateProfileEmptiesIt();
    void everyOtherViewOfThatProfileWaitsForTheSameEmptying();
    void anEmptiedProfileIsNotEmptiedAgain();
    void aProfileWhichCouldNotBeEmptiedIsNotAskedAgain();
    void aSettlementForAProfileNobodyIsEmptyingChangesNothing();
    void privateAndOrdinaryProfilesOfOneNameAreNotTheSameProfile();
    void theFirstViewOfAProfileBringsItToTheTable();
    void aChangeDuringARunIsOneMoreRunAfterIt();
    void aChangeAfterTheFirstRunStartsAnotherAndKeepsPagesOpen();
    void aProfileWithNoViewIsForgottenAndStartsAgain();
    void theViewsWaitingForThePermissionsAreHandedOverOnce();
    void aProfileForgottenDuringARunKeepsItUntilItEnds();
    void everyFailureOfARunSaysWhereItWas();

    void aDownloadOnlyTabWaitsForTheLastDownload();
    void aDownloadNobodyCanWatchStopsTheTabClosingForGood();
    void aTabWithADownloadRunningOutlivesItsClosing();

    void aDownloadInProgressIsNotOver();
    void aCompletedDownloadIsOver();
    void anInterruptionWorthResumingIsNotOverAndAsksForIt();
    void anInterruptionNothingCanResumeIsOver();
    void anInterruptionAfterTheOneAttemptIsOver();
    void aTotalWhichIsNotALengthIsNoLength();
    void whatTheCallbackWroteBeforeTheRowExistedIsStillThere();

    void whatAnEventMeantIsDecidedWhenItArrives();
    void askingForAResumeDoesNotTurnThatEventIntoAnEnding();
    void theInterruptionAfterAResumeIsAnEnding();
    void anInterruptionArrivingFromInsideResumeIsAnEnding();
    void progressArrivingAfterAResumeIsNotAnEnding();
    void aResumeWhichWasRefusedIsAnEnding();

    void aCallIntoTheBackendHoldsEverythingWhereItIs();
    void aNestedDispatchDuringThatCallIsToldToWait();
    void callsWithinCallsAreCountedApart();

    void nothingQueuedRunsWhileACallIsOnTheStack();
    void everythingQueuedRunsOnTheOneTurnAfterwards();
    void manyRequestsDuringACallAreOneTimer();
    void anActionWhoseObjectWentIsDropped();
    void anActionWhichPumpsDoesNotStartASecondDrain();
    void anActionMayQueueAnotherOne();

    void aDownloadTakesItsAbortAway();
    void aStopOfItsOwnNavigationSaysNothing();
    void aStopIsKnownWhicheverStatusItComesBackAs();
    void aRedirectInsideTheSameNavigationKeepsTheStop();
    void anAbortNobodyClaimsIsSaidWhenTheWaitIsOver();
    void anAbortIsNotSaidBeforeTheWaitIsOver();
    void anAbortLeftBehindByANewNavigationIsNeverSaid();
    void anAbortLeftBehindByASuccessIsNeverSaid();
    void anEndingForAnOlderNavigationIsIgnored();

    void aContextMenuDeferralIsCompletedOnce();
    void aChoiceOnAnOlderMenuWritesNothing();
    void aRetiredViewTakesNoDeferral();
    void aSecondDeferralIsRefusedWhileOneIsOutstanding();
    void retiringWithADeferralOutstandingHandsItOverOnce();
    void aRetireFromInsideTheCompletionCallWaitsForItToReturn();
    void aCompletionCallNobodyRetiredInAsksForNothing();
    void aCompletionInsideACompletionDoesNotEndTheOuterOne();
    void theDestructorsRetireDoesNotWait();
    void everyCompletionIsCounted();
    void aSupersededRequestShowsNoMenu();
    void aMenuChoiceIsToldToTheHostBeforeTheEngineFiresIt();
    void aRetiringViewCompletesItsMenuLast();
    void theDeletionWaitsWithTheRetire();
    void oneRetrySlotForHoweverManyRequests();
    void onlyTheLatestRequestIsShown();
    void everyDeletionPathReachesTheHold();
    void aRequestIsNumberedBeforeAnyCallIntoTheBackend();
    void aGoingViewActsOnNoKeyAndShowsNoDialog();
    void theViewIsCheckedAfterEveryGroupOfCallsIntoTheBackend();
    void noMenuWhileAHandlerIsOnTheStack();
    void aDeletionAskedForDuringTheTeardownIsPostedAfterIt();
    void radioItemsOfOneRunAreExclusive();
    void anyRequestEndsThePreviousMenuBeforeReadingItsOwnItems();
    void aMenuReservedForAnEndedEventIsNotShown();
    void extensionItemsBecomeActionsOfTheirKind();
    void oneDownloadAndOneRealAbortOfOneUrlSayItOnce();
    void aDownloadNobodyIsHoldingAnEndingForChangesNothing();
    void aStopOnAnIdleViewIsNotAStop();
    void onlyFourEndingsAreHeldAtOnce();
    void aRetiredLatchSaysNothingEver();
    void anOrdinaryFailureIsSaidAtOnce();

    void aDrainAskedForNowRunsEverythingWaiting();
    void aDrainAskedForFromInsideADrainOnlyQueues();
    void aDrainAskedForDuringABackendCallDoesNotRun();
    void aDrainAskedForNowNeverArmsASecondTimer();
    void aTimerWhichFiredEarlyLeavesTheEndingWithSomethingToWaitFor();

    void theCellIsMadeBeforeTheRegistrationWhichWritesToIt();
    void aDownloadClaimsItsNavigationBeforeTheQuestion();
    void aDownloadOnlyTabIsLeftOutOfTheSavesWhileItIsAsked();
    void noRowIsDrawnForADownloadNobodyCanHearTheEndOf();
    void theRowIsToldTheWholeCellBeforeTheTabIsTakenOut();
    void aCarrierIsAskedAgainWhetherItMayGoOnceTheListHasIt();
    void noCarrierIsLetGoOfFromInsideTheCallback();
    void theListAtTheEndGoesThroughTheQueueToo();
    void aCarrierShowsNoDocument();

    void aProfileWhoseCookiesRemainIsRefusedTheJar();
    void aLaterSuccessfulClearingLetsThatProfileWriteAgain();

    void nothingIsHandedOverBeforeTheViewCanTakeIt();
    void aDragHandedOverIsClosedByItsLeave();
    void aDragHandedOverIsClosedByItsDrop();
    void aDragHandedOverAndAbandonedOwesALeave();
    void aDragThisSideTakesIsNeverHandedOver();
    void aDragOfAnOwnUrlIsForwardedAndRemembered();
    void theDropEchoIsClaimedOnceAndOnlyFresh();
    void aDropWhichNeverReachedTheBackendTakesItsArmBack();
    void hidingDoesNotLoseTheEndTheBackendIsOwed();
    void abandoningADragTwiceOwesNothingTheSecondTime();

    void onlyOneDragLeavesAPageAtATime();
    void aDragWhichCouldNotStartLeavesTheRunningOneAlone();
    void onlyTheOwnerEndsOrCancelsItsDrag();
    void cancellingLeavesTheDragInFlightUntilItEnds();
    void theDataBeingDraggedIsRecognisedByIdentity();
    void endingOrCancellingWithNoDragIsNothing();

    void theCursorsAPageCanAskForBecomeTheirQtShapes();
    void aCursorWithNoSystemIdIsAnArrow();

    void aHorizontalWheelGoesOverWithTheSignWindowsGaveIt();
    void onlyAButtonTheBackendHeardGoDownIsSaidToBeHeld();

    void aKeyTheScriptWouldSendIsAccepted();
    void anythingWhichIsNotJsonIsRefused();
    void theWrongVersionOrTagIsRefused();
    void anUnknownKindIsRefused();
    void aKeyTheScriptWouldNeverSendIsRefused();
    void aKeyWithTheWrongTypesIsRefused();
    void aMessageLongerThanTheCapIsRefused();
    void theScrollHintCarriesNothingElse();
    void aDownloadIsHeldOnlyWhenTheUserIsToBeAsked();
    void downloadsAreAskedAboutOneAtATime();
    void aScrollReportIsParsedAndSifted();
    void thePrintRequestIsItsOwnKind();
    void aHiddenViewIsSuspendedOnlyWhenAllFiveAgree();
    void aSuspendWhichLandedOnAVisibleViewIsUndoneAtOnce();
    void theFirstExitThroughTheDoorIsTheOnlyOneWhoSpeaks();
    void aRefusedAskDoesNotCloseTheProfilesTurn();
    void onlyAPullBegunAfterTheClearingMayWriteTheJar();
    void aBareScriptAnswerIsStillAnAnswer();
    void theScrollReportBecomesTheNotifiersRatio();

    void nothingIsAskedWhileNoDocumentIsLive();
    void anAnswerFromTheDocumentWhichWasAskedIsUsed();
    void anAnswerWhichCrossedANavigationIsDropped();
    void anAnswerFromBeforeAReloadIsDropped();
    void aGenerationIsNeverReused();

    void nothingIsSentBeforeTheViewCanTakeIt();
    void aButtonHandedOverGetsItsReleaseHandedOver();
    void aButtonTheHostAteIsNeverReleasedToTheBackend();
    void aReleaseWithoutItsPressIsNotInvented();
    void abandoningOwesAnUpForEveryDownItSent();
    void abandoningTwiceOwesNothingTheSecondTime();
    void leavingWithAButtonHeldIsNotALeaving();
    void severalButtonsAreTrackedApart();

    void aPressKeptBackIsNotSentUntilItIsReleased();
    void aKeptPressThisSideSpentIsNeverSent();
    void abandoningOwesNothingForAPressWhichWasNeverSent();
    void aKeptButtonIsStillAButtonWhichIsDown();

    void aSecondPressInTimeAndPlaceIsADouble();
    void aPressTooLateOrTooFarOrOfAnotherButtonIsNotADouble();
    void aThirdPressAfterADoubleIsASingleAgain();
    void aPressTheBackendDidNotHearIsNotTheFirstOfADouble();
    void theBackendHearsDownUpDoubleUpOnlyWhenItHeardBothPresses();

    void aReportIsOfTheDocumentWhateverTheSpellingOfItsUrl();
    void aBareHostAndThatHostWithASlashAreOneAddress();
    void aReportStaysTheDocumentsAcrossAFragmentChange();
    void theDocumentWhichArrivesCorrectsTheAddressWhichWasGuessed();
    void nothingHereWritesIntoTheBackendsCookieStore();
    void aMovedProfileIsTakenOutOfLocalStateBeforeTheBrowserStarts();

    void theInsideOfTheSourceAddressIsStillTheSourceAddress();
    void anAddressTheViewWentToAfterwardsIsTaken();
    void anOrdinaryLoadIsNeverMistakenForItsOwnSource();
    void aStringDocumentKeepsItsAddressWhenTheBackendSaysBlank();
    void anAddressTheStringDocumentLeftIsTaken();
    void aStringDocumentIsOverOnceTheViewHasGoneElsewhere();

    void everySubscriptionIsUndoneExactlyOnce();
    void subscriptionsAreUndoneInTheOrderTheyWereMade();
    void revokingTwiceUndoesNothingTwice();
    void aRevokerWhichComesBackHereFindsNothingLeft();
    void aRegistrationKeptAfterTheListWasRevokedIsDropped();
    void anEmptyRevokerIsNotARegistration();
    void theListIsNeitherCopiedNorMoved();
    void aTokenIsHandedBackToTheInterfaceItWasMadeOn();
    void aRemovalWhichFailsIsNotTriedAgain();
    void nothingIsKeptForASourceWhichIsNotThere();

    void everyRegistrationIsKeptOnTheListItComesOff();
    void everyHandlerListComesOffBeforeTheControllerIsClosed();
    void theDropSiteIsTakenInOnePieceOrNotAtAll();
    void theViewHeaderCarriesNothingButThePointer();

    void theDoorShutsOnANavigationAndOpensOnItsDocument();
    void theBackendsTwoEventsAreWiredToTheDoor();

    void aPrivateViewIsRefusedRatherThanMadeOrdinary();
    void theHostingFallsBackInOneOrder();
    void aControllerNobodyTookIsClosedOnce();
    void aControllerWhichWasTakenIsNotClosed();
    void theHolderIsNeitherCopiedNorMoved();
    void theWarmControllerHeldIsClosedOnceWhenStopped();
    void theWarmControllerStoppedWhileAskedIsClosedOnArrival();
    void theWarmControllerStoppedBeforeTheEnvironmentIsNeverAsked();
    void theWarmControllerWhichFailsLetsTheWindowGoOnce();
    void theWarmControllerStoppedFromInsideItsCloseKeepsTheWindow();

    void onlyTheAnswersWithSomethingToWaitForJoinTheList();
    void aProfileWhichCouldNotBeEmptiedKeepsNobodyWaiting();
    void aSettlementEmptiesTheListBeforeItHandsItOver();
    void aViewWhichGaveEverythingBackIsOffEveryList();
    void aWaiterWhoseObjectWentIsSweptWithTheNextRetirement();

    void aControllerArrivingAfterTheViewIsGoneIsClosedOnce();
    void aFailureArrivingAfterTheViewIsGoneTouchesNothing();
    void aSuccessWithNothingAfterTheViewIsGoneTouchesNothing();
    void aControllerArrivingForALiveViewIsHandedOver();
    void aFailureArrivingForALiveViewIsReportedOnce();
    void aSuccessWhichCarriesNoControllerIsAFailure();

    void whatTheBackendSaysAboutACookieIsCarriedOver();
    void anExpiryWhichIsNotOneLeavesASessionCookie();
    void aPathTheBackendDidNotGiveIsNotAPath();

    void theExtensionPageIsNavigatedOnceTheScriptIsIn();
    void aScriptRegistrationWhichFailedIsReportedOnceAndNavigatesNothing();
    void aScriptRegistrationAnsweringAfterTheCloseDoesNothing();
    void aTabAnswerDueAfterTheCloseIsNotSent();
    void theTabRequestIsParsedInItsOneShapeOnly();
    void theOneTabAtTheSourceAddressIsTheAnswer();
    void twoTabsAtTheSourceAddressAreNotToldApart();
    void noSourceAndNoMatchAnswerNone();
    void aViewWhichMovedSinceTheRequestArrivedIsNotNamed();
    void aViewAtAnAddressOutOfTheExtensionsSightIsNotNamed();
    void theReplyNamesTheSequenceAndTheIdOrNull();

    void anOperationWhichSucceedsIsReportedOnceAndAnswersNothingMore();
    void aRefusedOperationIsTriedOnceMoreOnTheEnginesFreshObject();
    void aRetryWhichFailsIsReportedAndNotTriedAgain();
    void aRemoveOfWhatTheEngineNoLongerHasIsSuccess();
    void anEnableOfWhatTheEngineNoLongerHasIsGone();
    void aListWhichCouldNotBeHadReportsTheFirstFailure();
    void anAnswerOutOfTurnDoesNothing();
    void theBackendHoldsOnlyWhatTheLedgerKnowsAndAskersGoWithTheirView();
    void theRelayIsAViewOfItsOwnKindSeenByTheEngineAndNavigatedOnce();
    void theCopiesMadeAheadAreWaitedForBeforeTheEnvironmentAndStartOnlyWhereSafe();

    void focusComingAndGoingReachesTheViewsOwnHooks();

    void theViewThemesTheBlankAndItsOwnPagesAndNothingElse();

    void theEnginesOwnEditKeysStayWithThePage();

    void theMenusPasteIsMadeTheBackends();
    void thePasteInTheLineOfIconsIsMadeTheBackends();
    void theMenuTakingTheKeyboardKeepsTheSelection();
    void thePressesHitIsForOneMenuOnItsDocument();
    void aMenuWithADeferralRemembersItselfAndSwapsItsPasteBeforeItOpens();
};

void tst_edgestate::aViewAsksForTheEnvironmentOnce(){
    EdgeControllerState s;
    QCOMPARE(s.GetState(), EdgeControllerState::State::Constructed);
    QCOMPARE(s.Start(), EdgeControllerState::Effect::RequestEnvironment);
    QCOMPARE(s.GetState(), EdgeControllerState::State::AwaitingEnvironment);
    QCOMPARE(s.Start(), EdgeControllerState::Effect::None);
}

void tst_edgestate::theEnvironmentLeadsToAController(){
    EdgeControllerState s;
    s.Start();
    QCOMPARE(s.EnvironmentReady(), EdgeControllerState::Effect::CreateController);
    QCOMPARE(s.GetState(), EdgeControllerState::State::AwaitingController);
    QCOMPARE(s.ControllerCreated(), EdgeControllerState::Effect::AdoptController);
    QCOMPARE(s.GetState(), EdgeControllerState::State::AwaitingScript);
    QCOMPARE(s.ScriptRegistered(), EdgeControllerState::Effect::ApplyPending);
    QCOMPARE(s.GetState(), EdgeControllerState::State::Ready);
}

void tst_edgestate::theLastLoadAskedForBeforeReadyIsTheOneRead(){
    EdgeControllerState s;
    s.Start();
    QVERIFY(!s.HasPendingLoad());

    EdgePendingLoad one;
    one.url = QUrl(QStringLiteral("https://example.com/one"));
    EdgePendingLoad two;
    two.url = QUrl(QStringLiteral("https://example.com/two"));
    EdgePendingLoad three;
    three.url = QUrl(QStringLiteral("https://example.com/three"));

    s.SetPendingLoad(one);
    s.SetPendingLoad(two);
    s.SetPendingLoad(three);
    QVERIFY(s.HasPendingLoad());
    QCOMPARE(s.TakePendingLoad().url, QUrl(QStringLiteral("https://example.com/three")));
    QVERIFY(!s.HasPendingLoad());
    QCOMPARE(s.TakePendingLoad().url, QUrl());
}

void tst_edgestate::aHeldLoadKeepsItsMethodHeadersAndBody(){
    EdgeControllerState s;
    s.Start();

    EdgePendingLoad post;
    post.url = QUrl(QStringLiteral("https://example.com/form"));
    post.method = QStringLiteral("POST");
    post.headers << QStringLiteral("Content-Type: application/x-www-form-urlencoded");
    post.body = QByteArrayLiteral("a=1&b=2");
    QVERIFY(post.IsRequest());

    s.SetPendingLoad(post);
    const EdgePendingLoad taken = s.TakePendingLoad();
    QVERIFY(taken.IsRequest());
    QCOMPARE(taken.url, QUrl(QStringLiteral("https://example.com/form")));
    QCOMPARE(taken.method, QStringLiteral("POST"));
    QCOMPARE(taken.headers.size(), 1);
    QCOMPARE(taken.body, QByteArrayLiteral("a=1&b=2"));

    EdgePendingLoad plain;
    plain.url = QUrl(QStringLiteral("https://example.com/"));
    QVERIFY(!plain.IsRequest());
}

void tst_edgestate::aHeldStringDocumentComesOutAsOne(){
    EdgeControllerState s;
    s.Start();

    EdgePendingLoad html;
    html.url = QUrl(QStringLiteral("https://example.com/page"));
    html.html = QStringLiteral("<p>edited</p>");
    html.isHtml = true;
    QVERIFY(html.IsHtml());
    QVERIFY(!html.IsRequest());

    s.SetPendingLoad(html);
    const EdgePendingLoad taken = s.TakePendingLoad();
    QVERIFY(taken.IsHtml());
    QCOMPARE(taken.url, QUrl(QStringLiteral("https://example.com/page")));
    QCOMPARE(taken.html, QStringLiteral("<p>edited</p>"));

    EdgePendingLoad empty;
    empty.url = QUrl(QStringLiteral("about:blank"));
    empty.isHtml = true;
    QVERIFY(empty.IsHtml());
    EdgePendingLoad plain;
    plain.url = QUrl(QStringLiteral("https://example.com/"));
    QVERIFY(!plain.IsHtml());
}

void tst_edgestate::aRetiredViewDoesNotAskForAController(){
    EdgeControllerState s;
    s.Start();
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::None);
    QCOMPARE(s.EnvironmentReady(), EdgeControllerState::Effect::None);
    QCOMPARE(s.GetState(), EdgeControllerState::State::Retired);
}

void tst_edgestate::aControllerWhichArrivesForARetiredViewIsClosed(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    QCOMPARE(s.GetState(), EdgeControllerState::State::AwaitingController);
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::None);
    QCOMPARE(s.ControllerCreated(), EdgeControllerState::Effect::CloseOrphan);
}

void tst_edgestate::aControllerWhichArrivesForAFailedViewIsClosed(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.ControllerFailed();
    QCOMPARE(s.GetState(), EdgeControllerState::State::Failed);
    QCOMPARE(s.ControllerCreated(), EdgeControllerState::Effect::CloseOrphan);
}

void tst_edgestate::aReadyViewClosesTheControllerItOwns(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.ControllerCreated();
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::CloseOwned);
}

void tst_edgestate::retiringTwiceClosesNothingTwice(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.ControllerCreated();
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::CloseOwned);
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::None);
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::None);
}

void tst_edgestate::aFailedEnvironmentIsReportedOnce(){
    EdgeControllerState s;
    s.Start();
    QCOMPARE(s.EnvironmentFailed(), EdgeControllerState::Effect::ReportFailure);
    QCOMPARE(s.GetState(), EdgeControllerState::State::Failed);
    QCOMPARE(s.EnvironmentFailed(), EdgeControllerState::Effect::None);
}

void tst_edgestate::aFailedControllerIsReportedOnce(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    QCOMPARE(s.ControllerFailed(), EdgeControllerState::Effect::ReportFailure);
    QCOMPARE(s.ControllerFailed(), EdgeControllerState::Effect::None);
}

void tst_edgestate::aFailureAfterRetirementIsNotReported(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.Retire();
    QCOMPARE(s.ControllerFailed(), EdgeControllerState::Effect::None);
    QCOMPARE(s.EnvironmentFailed(), EdgeControllerState::Effect::None);
}

void tst_edgestate::theFirstWaiterStartsCreation(){
    EdgeEnvironmentState e;
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Idle);
    QCOMPARE(e.AddWaiter(1), EdgeEnvironmentState::Effect::StartCreation);
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Creating);
    QCOMPARE(e.WaiterCount(), 1);
}

void tst_edgestate::aSecondWaiterDuringCreationDoesNotStartASecondOne(){
    EdgeEnvironmentState e;
    e.AddWaiter(1);
    QCOMPARE(e.AddWaiter(2), EdgeEnvironmentState::Effect::None);
    QCOMPARE(e.WaiterCount(), 2);
    QCOMPARE(e.AddWaiter(2), EdgeEnvironmentState::Effect::None);
    QCOMPARE(e.WaiterCount(), 2);
}

void tst_edgestate::aWaiterArrivingAfterTheEnvironmentIsAnsweredAtOnce(){
    EdgeEnvironmentState e;
    e.AddWaiter(1);
    e.CreationSucceeded();
    QCOMPARE(e.AddWaiter(2), EdgeEnvironmentState::Effect::NotifyReady);
    QCOMPARE(e.WaiterCount(), 0);
}

void tst_edgestate::everyWaiterIsAnsweredExactlyOnce(){
    EdgeEnvironmentState e;
    e.AddWaiter(7);
    e.AddWaiter(8);
    e.AddWaiter(9);
    const QList<int> first = e.CreationSucceeded();
    QCOMPARE(first, QList<int>() << 7 << 8 << 9);
    QCOMPARE(e.CreationSucceeded(), QList<int>());
}

void tst_edgestate::aWaiterWhichWentAwayIsNotAnswered(){
    EdgeEnvironmentState e;
    e.AddWaiter(1);
    e.AddWaiter(2);
    e.RemoveWaiter(1);
    QVERIFY(!e.HasWaiter(1));
    QCOMPARE(e.CreationSucceeded(), QList<int>() << 2);
}

void tst_edgestate::anEnvironmentWhichArrivesForNobodyIsStillReady(){
    EdgeEnvironmentState e;
    e.AddWaiter(1);
    e.RemoveWaiter(1);
    QCOMPARE(e.CreationSucceeded(), QList<int>());
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Ready);
    QCOMPARE(e.AddWaiter(2), EdgeEnvironmentState::Effect::NotifyReady);
}

void tst_edgestate::aWaiterAfterAFailureStartsCreationAgain(){
    EdgeEnvironmentState e;
    e.AddWaiter(1);
    QCOMPARE(e.CreationFailed(), QList<int>() << 1);
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Failed);
    QCOMPARE(e.AddWaiter(2), EdgeEnvironmentState::Effect::StartCreation);
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Creating);
}

void tst_edgestate::aWaiterWithoutATokenIsNotAWaiter(){
    EdgeEnvironmentState e;
    QCOMPARE(e.AddWaiter(0), EdgeEnvironmentState::Effect::None);
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Idle);
    QCOMPARE(e.WaiterCount(), 0);
}

void tst_edgestate::aPrewarmStartsCreationForNobody(){
    EdgeEnvironmentState e;
    QVERIFY(e.Prewarm());
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Creating);
    QCOMPARE(e.WaiterCount(), 0);
    QVERIFY(!e.Prewarm());
    QCOMPARE(e.AddWaiter(1), EdgeEnvironmentState::Effect::None);
    QCOMPARE(e.CreationSucceeded(), QList<int>() << 1);
    QVERIFY(!e.Prewarm());
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Ready);

    EdgeEnvironmentState f;
    f.AddWaiter(1);
    QVERIFY(!f.Prewarm());
    QVERIFY(!f.RetryAfterPrewarm());
}

void tst_edgestate::aViewWhichJoinedAPrewarmIsToldTheSecondAnswer(){
    EdgeEnvironmentState e;
    e.Prewarm();
    e.AddWaiter(1);
    QVERIFY(e.RetryAfterPrewarm());
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Creating);
    QVERIFY(e.HasWaiter(1));
    QCOMPARE(e.AddWaiter(2), EdgeEnvironmentState::Effect::None);
    QVERIFY(!e.RetryAfterPrewarm());
    QCOMPARE(e.CreationFailed(), QList<int>() << 1 << 2);
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Failed);

    EdgeEnvironmentState f;
    f.Prewarm();
    f.AddWaiter(1);
    QVERIFY(f.RetryAfterPrewarm());
    QCOMPARE(f.CreationSucceeded(), QList<int>() << 1);
}

void tst_edgestate::aPrewarmWhichFailsForNobodyIsFailed(){
    EdgeEnvironmentState e;
    e.Prewarm();
    QVERIFY(!e.RetryAfterPrewarm());
    QCOMPARE(e.CreationFailed(), QList<int>());
    QCOMPARE(e.GetState(), EdgeEnvironmentState::State::Failed);
    QCOMPARE(e.AddWaiter(1), EdgeEnvironmentState::Effect::StartCreation);
    QVERIFY(!e.RetryAfterPrewarm());
    QCOMPARE(e.CreationFailed(), QList<int>() << 1);
}

void tst_edgestate::theControllerIsNotReadyUntilTheScriptIsIn(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    QCOMPARE(s.ControllerCreated(), EdgeControllerState::Effect::AdoptController);
    QCOMPARE(s.GetState(), EdgeControllerState::State::AwaitingScript);
    QCOMPARE(s.ScriptRegistered(), EdgeControllerState::Effect::ApplyPending);
    QCOMPARE(s.GetState(), EdgeControllerState::State::Ready);
    QCOMPARE(s.ScriptRegistered(), EdgeControllerState::Effect::None);
}

void tst_edgestate::aViewRetiredWhileTheScriptIsRegisteredStillClosesItsController(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.ControllerCreated();
    QCOMPARE(s.GetState(), EdgeControllerState::State::AwaitingScript);
    QCOMPARE(s.Retire(), EdgeControllerState::Effect::CloseOwned);
}

void tst_edgestate::aScriptWhichCouldNotBeRegisteredStillLetsThePageThrough(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.ControllerCreated();
    QCOMPARE(s.ScriptFailed(), EdgeControllerState::Effect::ApplyPending);
    QCOMPARE(s.GetState(), EdgeControllerState::State::Ready);
}

void tst_edgestate::theScriptAnswerAfterRetirementDoesNothing(){
    EdgeControllerState s;
    s.Start();
    s.EnvironmentReady();
    s.ControllerCreated();
    s.Retire();
    QCOMPARE(s.ScriptRegistered(), EdgeControllerState::Effect::None);
    QCOMPARE(s.ScriptFailed(), EdgeControllerState::Effect::None);
}

static QString KeyMessage(int version, const QString &tag, const QString &kind,
                          const QString &code, const QString &shift){
    return QStringLiteral("{" QUOTE "v" QUOTE ":%1," QUOTE "tag" QUOTE ":" QUOTE "%2" QUOTE ","
                          QUOTE "kind" QUOTE ":" QUOTE "%3" QUOTE ","
                          QUOTE "code" QUOTE ":%4," QUOTE "shift" QUOTE ":%5}")
        .arg(version).arg(tag).arg(kind).arg(code).arg(shift);
}

void tst_edgestate::aDownloadIsHeldOnlyWhenTheUserIsToBeAsked(){
    QVERIFY(!EdgeDownloadNeedsAsking(false, true));
    QVERIFY(EdgeDownloadNeedsAsking(true, true));
    QVERIFY(EdgeDownloadNeedsAsking(false, false));
    QVERIFY(EdgeDownloadNeedsAsking(true, false));
}

void tst_edgestate::downloadsAreAskedAboutOneAtATime(){
    EdgeDownloadAskQueue asks;
    QStringList ran;
    QVERIFY(!asks.IsRunning());
    QVERIFY(!asks.TakeNext());
    QVERIFY(!asks.IsRunning());

    QVERIFY(asks.Push([&](){ ran << QStringLiteral("a"); }));
    QVERIFY(asks.IsRunning());
    QVERIFY(!asks.Push([&](){ ran << QStringLiteral("b"); }));
    std::function<void()> job = asks.TakeNext();
    QVERIFY(job);
    job();
    QVERIFY(!asks.Push([&](){ ran << QStringLiteral("c"); }));
    QCOMPARE(asks.Waiting(), 2);
    QVERIFY(asks.IsRunning());

    while((job = asks.TakeNext())) job();
    QCOMPARE(ran, QStringList() << QStringLiteral("a") << QStringLiteral("b") << QStringLiteral("c"));
    QVERIFY(!asks.IsRunning());
    QCOMPARE(asks.Waiting(), 0);

    QVERIFY(asks.Push([](){}));
}

void tst_edgestate::aKeyTheScriptWouldSendIsAccepted(){
    const EdgeMessage m = EdgeMessage::Parse
        (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("81"),
                    QStringLiteral("false")), QStringLiteral("k42"));
    QVERIFY(m.IsValid());
    QCOMPARE(m.GetKind(), EdgeMessage::Kind::Key);
    QCOMPARE(m.GetCode(), 81);
    QCOMPARE(m.GetShift(), false);
}

void tst_edgestate::anythingWhichIsNotJsonIsRefused(){
    QVERIFY(!EdgeMessage::Parse(QString(), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse(QStringLiteral("keyPressEvent42,81"), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse(QStringLiteral("[1,2,3]"), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse(QStringLiteral("{"), QStringLiteral("k42")).IsValid());
}

void tst_edgestate::theWrongVersionOrTagIsRefused(){
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(2, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("81"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k43"), QStringLiteral("key"), QStringLiteral("81"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":42,\"kind\":\"print\"}"), QStringLiteral("42")).IsValid());
    QVERIFY(EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"42\",\"kind\":\"print\"}"), QStringLiteral("42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"\",\"kind\":\"print\"}"), QString()).IsValid());
}

void tst_edgestate::anUnknownKindIsRefused(){
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("mouse"), QStringLiteral("81"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("action"), QStringLiteral("81"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
}

void tst_edgestate::aKeyTheScriptWouldNeverSendIsRefused(){
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("112"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("27"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("27"),
                        QStringLiteral("true")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("26"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("28"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("8"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());

    QVERIFY(EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("48"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("90"),
                        QStringLiteral("true")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("47"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("91"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
}

void tst_edgestate::aKeyWithTheWrongTypesIsRefused(){
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("\"81\""),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("81"),
                        QStringLiteral("1")), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("81.5"),
                        QStringLiteral("false")), QStringLiteral("k42")).IsValid());
}

void tst_edgestate::aMessageLongerThanTheCapIsRefused(){
    QString padded = KeyMessage(1, QStringLiteral("k42"), QStringLiteral("key"), QStringLiteral("81"),
                                QStringLiteral("false"));
    padded.chop(1);
    padded += QStringLiteral(",\"pad\":\"") +
              QString(EdgeMessage::MaxLength, QLatin1Char('x')) +
              QStringLiteral("\"}");
    QVERIFY(padded.length() > EdgeMessage::MaxLength);
    QVERIFY(!EdgeMessage::Parse(padded, QStringLiteral("k42")).IsValid());
}

void tst_edgestate::theScrollHintCarriesNothingElse(){
    QVERIFY(EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"preventScrollRestoration\"}"),
             QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"preventScrollRestoration\","
                            "\"code\":81}"), QStringLiteral("k42")).IsValid());
}

static QString ScrollMessage(const QString &x, const QString &y,
                             const QString &w, const QString &h,
                             const QString &vw, const QString &vh){
    return QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"scroll\","
                          "\"x\":%1,\"y\":%2,\"w\":%3,\"h\":%4,"
                          "\"vw\":%5,\"vh\":%6}")
        .arg(x, y, w, h, vw, vh);
}

void tst_edgestate::aScrollReportIsParsedAndSifted(){
    const EdgeMessage m = EdgeMessage::Parse
        (ScrollMessage(QStringLiteral("10"), QStringLiteral("2500"),
                       QStringLiteral("980"), QStringLiteral("24000"),
                       QStringLiteral("980"), QStringLiteral("640")), QStringLiteral("k42"));
    QVERIFY(m.IsValid());
    QCOMPARE(m.GetKind(), EdgeMessage::Kind::Scroll);
    QCOMPARE(m.GetScrollPosition(), QPointF(10, 2500));
    QCOMPARE(m.GetContentsSize(), QSizeF(980, 24000));
    QCOMPARE(m.GetViewportSize(), QSizeF(980, 640));

    QVERIFY(EdgeMessage::Parse
            (ScrollMessage(QStringLiteral("0.5"), QStringLiteral("0"),
                           QStringLiteral("980.25"), QStringLiteral("100"),
                           QStringLiteral("980"), QStringLiteral("640")),
             QStringLiteral("k42")).IsValid());

    QVERIFY(!EdgeMessage::Parse
            (ScrollMessage(QStringLiteral("0"), QStringLiteral("0"),
                           QStringLiteral("980"), QStringLiteral("100"),
                           QStringLiteral("980"), QStringLiteral("640"))
             .replace(QStringLiteral("\"tag\":\"k42\""),
                      QStringLiteral("\"tag\":\"k43\"")), QStringLiteral("k42")).IsValid());

    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"scroll\","
                            "\"x\":0,\"y\":0,\"w\":980,\"h\":100,"
                            "\"vw\":980}"), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (ScrollMessage(QStringLiteral("0"), QStringLiteral("\"0\""),
                           QStringLiteral("980"), QStringLiteral("100"),
                           QStringLiteral("980"), QStringLiteral("640")),
             QStringLiteral("k42")).IsValid());

    QVERIFY(!EdgeMessage::Parse
            (ScrollMessage(QStringLiteral("-1"), QStringLiteral("0"),
                           QStringLiteral("980"), QStringLiteral("100"),
                           QStringLiteral("980"), QStringLiteral("640")),
             QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (ScrollMessage(QStringLiteral("0"), QStringLiteral("0"),
                           QStringLiteral("0"), QStringLiteral("100"),
                           QStringLiteral("980"), QStringLiteral("640")),
             QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (ScrollMessage(QStringLiteral("0"), QStringLiteral("0"),
                           QStringLiteral("980"), QStringLiteral("100"),
                           QStringLiteral("980"), QStringLiteral("-640")),
             QStringLiteral("k42")).IsValid());

    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"scroll\","
                            "\"x\":0,\"y\":0,\"w\":980,\"h\":100,"
                            "\"vw\":980,\"vh\":640,\"code\":81}"),
             QStringLiteral("k42")).IsValid());
}

void tst_edgestate::thePrintRequestIsItsOwnKind(){
    const EdgeMessage m = EdgeMessage::Parse
        (QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"print\"}"), QStringLiteral("k42"));
    QVERIFY(m.IsValid());
    QCOMPARE(m.GetKind(), EdgeMessage::Kind::Print);

    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"k43\",\"kind\":\"print\"}"), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":2,\"tag\":\"k42\",\"kind\":\"print\"}"), QStringLiteral("k42")).IsValid());
    QVERIFY(!EdgeMessage::Parse
            (QStringLiteral("{\"v\":1,\"tag\":\"k42\",\"kind\":\"print\",\"code\":81}"),
             QStringLiteral("k42")).IsValid());
}

void tst_edgestate::aHiddenViewIsSuspendedOnlyWhenAllFiveAgree(){
    QVERIFY(EdgeSuspendPolicy::ShouldSuspend(false, false, false, false, false));

    QVERIFY(!EdgeSuspendPolicy::ShouldSuspend(true, false, false, false, false));
    QVERIFY(!EdgeSuspendPolicy::ShouldSuspend(false, true, false, false, false));
    QVERIFY(!EdgeSuspendPolicy::ShouldSuspend(false, false, true, false, false));
    QVERIFY(!EdgeSuspendPolicy::ShouldSuspend(false, false, false, true, false));
    QVERIFY(!EdgeSuspendPolicy::ShouldSuspend(false, false, false, false, true));
}

void tst_edgestate::aSuspendWhichLandedOnAVisibleViewIsUndoneAtOnce(){
    QVERIFY(EdgeSuspendPolicy::ShouldResumeAtOnce(true, true, false));
    QVERIFY(EdgeSuspendPolicy::ShouldResumeAtOnce(true, false, true));

    QVERIFY(!EdgeSuspendPolicy::ShouldResumeAtOnce(true, false, false));
    QVERIFY(!EdgeSuspendPolicy::ShouldResumeAtOnce(false, true, false));
    QVERIFY(!EdgeSuspendPolicy::ShouldResumeAtOnce(false, false, true));
    QVERIFY(!EdgeSuspendPolicy::ShouldResumeAtOnce(false, false, false));
}

void tst_edgestate::theFirstExitThroughTheDoorIsTheOnlyOneWhoSpeaks(){
    EdgeOnce once;
    QVERIFY(once.Take());
    QVERIFY(!once.Take());
    QVERIFY(!once.Take());
}

void tst_edgestate::aRefusedAskDoesNotCloseTheProfilesTurn(){
    EdgeClearRoster roster;
    const QString name = QStringLiteral("space");

    QVERIFY(roster.ShouldAsk(name));
    roster.Asked(name, false);
    QVERIFY(roster.ShouldAsk(name));
    roster.Asked(name, true);
    QVERIFY(!roster.ShouldAsk(name));
    QVERIFY(roster.ShouldAsk(name + QStringLiteral("|private")));
}

void tst_edgestate::onlyAPullBegunAfterTheClearingMayWriteTheJar(){
    EdgeCookieClearLedger ledger;
    const QString key = QStringLiteral("space");

    QVERIFY(ledger.MayWrite(ledger.Ticket(), key));

    const int before = ledger.Ticket();
    ledger.ClearStarted();
    QVERIFY(!ledger.MayWrite(before, key));

    ledger.AskPlaced();
    ledger.AskPlaced();
    ledger.AskSettled(key, true);

    const int during = ledger.Ticket();
    QVERIFY(!ledger.MayWrite(during, key));
    ledger.AskSettled(key, true);
    QVERIFY(!ledger.MayWrite(during, key));

    QVERIFY(ledger.MayWrite(ledger.Ticket(), key));

    ledger.ClearStarted();
    QVERIFY(ledger.MayWrite(ledger.Ticket(), key));

    const int quiet = ledger.Ticket();
    ledger.AskSettled(key, true);
    QVERIFY(ledger.MayWrite(quiet, key));
}

void tst_edgestate::aBareScriptAnswerIsStillAnAnswer(){
    QCOMPARE(EdgeScriptResultToVariant(QByteArrayLiteral("{\"a\":1}")).toMap()
             .value(QStringLiteral("a")).toInt(), 1);
    QCOMPARE(EdgeScriptResultToVariant(QByteArrayLiteral("[1,2]")).toList().size(), 2);

    QCOMPARE(EdgeScriptResultToVariant(QByteArrayLiteral("2.5")).toFloat(), 2.5f);
    QCOMPARE(EdgeScriptResultToVariant(QByteArrayLiteral("\"hi\"")).toString(),
             QStringLiteral("hi"));
    QCOMPARE(EdgeScriptResultToVariant(QByteArrayLiteral("true")).toBool(), true);

    QVERIFY(!EdgeScriptResultToVariant(QByteArrayLiteral("null")).isValid());
    QVERIFY(!EdgeScriptResultToVariant(QByteArrayLiteral("not json")).isValid());
    QVERIFY(!EdgeScriptResultToVariant(QByteArray()).isValid());
}

void tst_edgestate::theScrollReportBecomesTheNotifiersRatio(){
    QCOMPARE(EdgeScrollRatio(QPointF(0, 500), QSizeF(1000, 2000), QSizeF(1000, 1000)),
             QPointF(0.5, 0.5));

    QCOMPARE(EdgeScrollRatio(QPointF(0, 0), QSizeF(2000, 2000), QSizeF(1000, 1000)),
             QPointF(0.0, 0.0));
    QCOMPARE(EdgeScrollRatio(QPointF(1000, 1000), QSizeF(2000, 2000), QSizeF(1000, 1000)),
             QPointF(1.0, 1.0));

    QCOMPARE(EdgeScrollRatio(QPointF(0, 250), QSizeF(800, 2000), QSizeF(1000, 1000)),
             QPointF(0.5, 0.25));

    QCOMPARE(EdgeScrollRatio(QPointF(0, 1500), QSizeF(1000, 2000), QSizeF(1000, 1000)),
             QPointF(0.5, 1.0));
}

void tst_edgestate::nothingIsAskedWhileNoDocumentIsLive(){
    EdgeGeneration g;
    QVERIFY(!g.IsLive());
    QCOMPARE(g.Current(), 0);

    g.Loaded();
    QVERIFY(g.IsLive());

    g.Started();
    QVERIFY(!g.IsLive());
}

void tst_edgestate::anAnswerFromTheDocumentWhichWasAskedIsUsed(){
    EdgeGeneration g;
    g.Loaded();
    const int asked = g.Current();
    QVERIFY(g.StillCurrent(asked));
}

void tst_edgestate::anAnswerWhichCrossedANavigationIsDropped(){
    EdgeGeneration g;
    g.Loaded();
    const int asked = g.Current();

    g.Started();
    QVERIFY(!g.StillCurrent(asked));

    g.Loaded();
    QVERIFY(!g.StillCurrent(asked));
}

void tst_edgestate::anAnswerFromBeforeAReloadIsDropped(){
    EdgeGeneration g;
    g.Loaded();
    const int before = g.Current();
    g.Started();
    g.Loaded();
    QVERIFY(!g.StillCurrent(before));
    QVERIFY(g.StillCurrent(g.Current()));
}

void tst_edgestate::aGenerationIsNeverReused(){
    EdgeGeneration g;
    QVERIFY(!g.StillCurrent(0));

    QList<int> seen;
    for(int i = 0; i < 5; i++){
        g.Started();
        QVERIFY(!g.StillCurrent(0));
        g.Loaded();
        QVERIFY(g.Current() != 0);
        QVERIFY(!seen.contains(g.Current()));
        seen << g.Current();
    }
}

void tst_edgestate::nothingIsSentBeforeTheViewCanTakeIt(){
    EdgeInputLedger l;
    QVERIFY(!l.IsReady());
    QCOMPARE(l.Press(EdgeInputLedger::LeftButton, false), EdgeInputLedger::Send::Nothing);
    QCOMPARE(l.Move(), EdgeInputLedger::Send::Nothing);
    QCOMPARE(l.Wheel(), EdgeInputLedger::Send::Nothing);

    l.SetReady(true);
    QCOMPARE(l.Release(EdgeInputLedger::LeftButton), EdgeInputLedger::Send::Nothing);
}

void tst_edgestate::aButtonHandedOverGetsItsReleaseHandedOver(){
    EdgeInputLedger l;
    l.SetReady(true);
    QCOMPARE(l.Press(EdgeInputLedger::LeftButton, false), EdgeInputLedger::Send::ToBackend);
    QCOMPARE(l.Forwarded(), int(EdgeInputLedger::LeftButton));
    QCOMPARE(l.Release(EdgeInputLedger::LeftButton), EdgeInputLedger::Send::ToBackend);
    QCOMPARE(l.Forwarded(), 0);
    QVERIFY(!l.AnyHeld());
}

void tst_edgestate::aButtonTheHostAteIsNeverReleasedToTheBackend(){
    EdgeInputLedger l;
    l.SetReady(true);
    QCOMPARE(l.Press(EdgeInputLedger::RightButton, true), EdgeInputLedger::Send::Nothing);
    QCOMPARE(l.Consumed(), int(EdgeInputLedger::RightButton));
    QCOMPARE(l.Forwarded(), 0);
    QCOMPARE(l.Release(EdgeInputLedger::RightButton), EdgeInputLedger::Send::Nothing);
    QVERIFY(!l.AnyHeld());
}

void tst_edgestate::aReleaseWithoutItsPressIsNotInvented(){
    EdgeInputLedger l;
    l.SetReady(true);
    QCOMPARE(l.Release(EdgeInputLedger::MiddleButton), EdgeInputLedger::Send::Nothing);
}

void tst_edgestate::abandoningOwesAnUpForEveryDownItSent(){
    EdgeInputLedger l;
    l.SetReady(true);
    l.Press(EdgeInputLedger::LeftButton, false);
    l.Press(EdgeInputLedger::MiddleButton, false);
    l.Press(EdgeInputLedger::RightButton, true);

    const int owed = l.Abandon();
    QVERIFY(owed & EdgeInputLedger::LeftButton);
    QVERIFY(owed & EdgeInputLedger::MiddleButton);
    QVERIFY(!(owed & EdgeInputLedger::RightButton));
    QVERIFY(!l.AnyHeld());
}

void tst_edgestate::abandoningTwiceOwesNothingTheSecondTime(){
    EdgeInputLedger l;
    l.SetReady(true);
    l.Press(EdgeInputLedger::LeftButton, false);
    QVERIFY(l.Abandon() != 0);
    QCOMPARE(l.Abandon(), 0);
}

void tst_edgestate::leavingWithAButtonHeldIsNotALeaving(){
    EdgeInputLedger l;
    l.SetReady(true);
    l.Move();
    l.Press(EdgeInputLedger::LeftButton, false);
    QCOMPARE(l.Leave(), EdgeInputLedger::Send::Nothing);
    QVERIFY(l.IsInside());

    l.Release(EdgeInputLedger::LeftButton);
    QCOMPARE(l.Leave(), EdgeInputLedger::Send::ToBackend);
    QVERIFY(!l.IsInside());
    QCOMPARE(l.Leave(), EdgeInputLedger::Send::Nothing);
}

void tst_edgestate::severalButtonsAreTrackedApart(){
    EdgeInputLedger l;
    l.SetReady(true);
    l.Press(EdgeInputLedger::LeftButton, false);
    l.Press(EdgeInputLedger::RightButton, true);
    l.Press(EdgeInputLedger::MiddleButton, false);

    QCOMPARE(l.Forwarded(), int(EdgeInputLedger::LeftButton | EdgeInputLedger::MiddleButton));
    QCOMPARE(l.Consumed(), int(EdgeInputLedger::RightButton));

    QCOMPARE(l.Release(EdgeInputLedger::MiddleButton), EdgeInputLedger::Send::ToBackend);
    QCOMPARE(l.Forwarded(), int(EdgeInputLedger::LeftButton));
    QVERIFY(l.AnyHeld());
}

void tst_edgestate::aPressKeptBackIsNotSentUntilItIsReleased(){
    EdgeInputLedger l;
    l.SetReady(true);

    QVERIFY(l.Hold(EdgeInputLedger::RightButton));
    QCOMPARE(l.Kept(), int(EdgeInputLedger::RightButton));
    QCOMPARE(l.Forwarded(), 0);
    QCOMPARE(l.Consumed(), 0);

    QCOMPARE(l.Release(EdgeInputLedger::RightButton), EdgeInputLedger::Send::DownThenUp);
    QCOMPARE(l.Kept(), 0);
    QVERIFY(!l.AnyHeld());
}

void tst_edgestate::aKeptPressThisSideSpentIsNeverSent(){
    EdgeInputLedger l;
    l.SetReady(true);

    QVERIFY(l.Hold(EdgeInputLedger::RightButton));
    l.Drop(EdgeInputLedger::RightButton);
    QCOMPARE(l.Kept(), 0);
    QCOMPARE(l.Release(EdgeInputLedger::RightButton), EdgeInputLedger::Send::Nothing);
}

void tst_edgestate::abandoningOwesNothingForAPressWhichWasNeverSent(){
    EdgeInputLedger l;
    l.SetReady(true);
    l.Press(EdgeInputLedger::LeftButton, false);
    QVERIFY(l.Hold(EdgeInputLedger::RightButton));

    const int owed = l.Abandon();
    QVERIFY(owed & EdgeInputLedger::LeftButton);
    QVERIFY(!(owed & EdgeInputLedger::RightButton));
    QCOMPARE(l.Kept(), 0);
    QVERIFY(!l.AnyHeld());

    EdgeInputLedger k;
    k.SetReady(true);
    QVERIFY(k.Hold(EdgeInputLedger::RightButton));
    QCOMPARE(k.Abandon(), 0);
    QCOMPARE(k.Kept(), 0);
}

void tst_edgestate::aKeptButtonIsStillAButtonWhichIsDown(){
    EdgeInputLedger l;
    l.SetReady(true);
    l.Move();
    QVERIFY(l.Hold(EdgeInputLedger::RightButton));

    QVERIFY(l.AnyHeld());
    QCOMPARE(l.Leave(), EdgeInputLedger::Send::Nothing);
    QVERIFY(l.IsInside());
}

void tst_edgestate::aSecondPressInTimeAndPlaceIsADouble(){
    EdgeClickClock c;
    QVERIFY(!c.Press(1, 1000, QPointF(10, 10), 500, 4));
    QVERIFY(c.Press(1, 1300, QPointF(12, 11), 500, 4));
}

void tst_edgestate::aPressTooLateOrTooFarOrOfAnotherButtonIsNotADouble(){
    EdgeClickClock late;
    QVERIFY(!late.Press(1, 1000, QPointF(10, 10), 500, 4));
    QVERIFY(!late.Press(1, 1500, QPointF(10, 10), 500, 4));

    EdgeClickClock away;
    QVERIFY(!away.Press(1, 1000, QPointF(10, 10), 500, 4));
    QVERIFY(!away.Press(1, 1100, QPointF(10, 14), 500, 4));

    EdgeClickClock other;
    QVERIFY(!other.Press(1, 1000, QPointF(10, 10), 500, 4));
    QVERIFY(!other.Press(2, 1100, QPointF(10, 10), 500, 4));
    QVERIFY(!other.Press(1, 1200, QPointF(10, 10), 500, 4));

    EdgeClickClock reset;
    QVERIFY(!reset.Press(1, 1000, QPointF(10, 10), 500, 4));
    reset.Reset();
    QVERIFY(!reset.Press(1, 1100, QPointF(10, 10), 500, 4));
}

void tst_edgestate::aThirdPressAfterADoubleIsASingleAgain(){
    EdgeClickClock c;
    QVERIFY(!c.Press(1, 1000, QPointF(10, 10), 500, 4));
    QVERIFY(c.Press(1, 1100, QPointF(10, 10), 500, 4));
    QVERIFY(!c.Press(1, 1200, QPointF(10, 10), 500, 4));
    QVERIFY(c.Press(1, 1300, QPointF(10, 10), 500, 4));
}

void tst_edgestate::aPressTheBackendDidNotHearIsNotTheFirstOfADouble(){
    EdgeClickClock taken;
    QVERIFY(!taken.Press(1, 1000, QPointF(10, 10), 500, 4, false));
    QVERIFY(!taken.Press(1, 1100, QPointF(10, 10), 500, 4, true));
    QVERIFY(taken.Press(1, 1200, QPointF(10, 10), 500, 4, true));

    EdgeClickClock between;
    QVERIFY(!between.Press(1, 1000, QPointF(10, 10), 500, 4, true));
    QVERIFY(!between.Press(1, 1100, QPointF(10, 10), 500, 4, false));
    QVERIFY(!between.Press(1, 1200, QPointF(10, 10), 500, 4, true));

    EdgeClickClock second;
    QVERIFY(!second.Press(1, 1000, QPointF(10, 10), 500, 4, true));
    QVERIFY(!second.Press(1, 1100, QPointF(10, 10), 500, 4, false));
}

void tst_edgestate::theBackendHearsDownUpDoubleUpOnlyWhenItHeardBothPresses(){
    typedef EdgeInputLedger::Send Send;
    const EdgeInputLedger::Button left = EdgeInputLedger::LeftButton;

    struct Sent { Send send; bool doubled; };
    auto press = [&](EdgeInputLedger &l, EdgeClickClock &c, qint64 when,
                     bool hostWants) -> Sent {
        const Send send = l.Press(left, hostWants);
        const bool doubled = c.Press(1, when, QPointF(10, 10), 500, 4,
                                     send == Send::ToBackend);
        return Sent{send, doubled};
    };

    {
        EdgeInputLedger l;
        EdgeClickClock c;
        l.SetReady(true);
        l.Move();
        Sent s = press(l, c, 1000, false);
        QCOMPARE(s.send, Send::ToBackend);
        QVERIFY(!s.doubled);
        QCOMPARE(l.Release(left), Send::ToBackend);
        s = press(l, c, 1100, false);
        QCOMPARE(s.send, Send::ToBackend);
        QVERIFY(s.doubled);
        QCOMPARE(l.Release(left), Send::ToBackend);
    }
    {
        EdgeInputLedger l;
        EdgeClickClock c;
        l.SetReady(true);
        l.Move();
        Sent s = press(l, c, 1000, true);
        QVERIFY(s.send != Send::ToBackend);
        QVERIFY(!s.doubled);
        l.Release(left);
        s = press(l, c, 1100, false);
        QCOMPARE(s.send, Send::ToBackend);
        QVERIFY(!s.doubled);
        QCOMPARE(l.Release(left), Send::ToBackend);
    }
}

void tst_edgestate::aReportIsOfTheDocumentWhateverTheSpellingOfItsUrl(){
    const QUrl japanese = QUrl::fromUserInput(
        QStringLiteral("https://www.google.com/search?q=テスト 検索"));
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("https://www.google.com/search?q=%E3%83%86%E3%82%B9%E3%83%88%20%E6%A4%9C%E7%B4%A2"),
        japanese));
    QVERIFY(japanese.toString() !=
            QStringLiteral("https://www.google.com/search?q=%E3%83%86%E3%82%B9%E3%83%88%20%E6%A4%9C%E7%B4%A2"));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://www.google.com/frame?q=%E3%83%86"), japanese));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://www.google.com/search?q=%E3%83%86"), japanese));
}

void tst_edgestate::aBareHostAndThatHostWithASlashAreOneAddress(){
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com/"),
        QUrl(QStringLiteral("https://example.com"))));
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com"),
        QUrl(QStringLiteral("https://example.com/"))));

    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com/dir/"),
        QUrl(QStringLiteral("https://example.com/dir"))));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://other.com/"),
        QUrl(QStringLiteral("https://example.com"))));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("http://example.com/"),
        QUrl(QStringLiteral("https://example.com"))));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com:8443/"),
        QUrl(QStringLiteral("https://example.com"))));

    QCOMPARE(EdgeWithRootPath(QUrl(QStringLiteral("https://example.com"))),
             QUrl(QStringLiteral("https://example.com/")));
    QCOMPARE(EdgeWithRootPath(QUrl(QStringLiteral("https://example.com/dir"))),
             QUrl(QStringLiteral("https://example.com/dir")));
    QCOMPARE(EdgeWithRootPath(QUrl(QStringLiteral("https://example.com?a=b"))),
             QUrl(QStringLiteral("https://example.com/?a=b")));
}

void tst_edgestate::aReportStaysTheDocumentsAcrossAFragmentChange(){
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("vanilla://settings/"),
        QUrl(QStringLiteral("vanilla://settings/#tabs"))));
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("vanilla://settings/#page"),
        QUrl(QStringLiteral("vanilla://settings/#tabs"))));
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com/doc#top"),
        QUrl(QStringLiteral("https://example.com/doc"))));
    QVERIFY(EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com/"),
        QUrl(QStringLiteral("https://example.com#top"))));

    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("vanilla://settings/frame#tabs"),
        QUrl(QStringLiteral("vanilla://settings/#tabs"))));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://example.com/doc?a=1#x"),
        QUrl(QStringLiteral("https://example.com/doc?a=2#x"))));
    QVERIFY(!EdgeMessage::IsFromDocument(
        QStringLiteral("https://other.com/doc#x"),
        QUrl(QStringLiteral("https://example.com/doc#x"))));
}

void tst_edgestate::theInsideOfTheSourceAddressIsStillTheSourceAddress(){
    QVERIFY(EdgeIsOwnViewSource(
        QUrl(QStringLiteral("view-source:http://127.0.0.1:8091/jsoff.html")),
        QUrl(QStringLiteral("http://127.0.0.1:8091/jsoff.html"))));

    QVERIFY(EdgeIsOwnViewSource(
        QUrl(QStringLiteral("view-source:http://127.0.0.1:8091")),
        QUrl(QStringLiteral("http://127.0.0.1:8091/"))));
    QVERIFY(!EdgeIsOwnViewSource(
        QUrl(QStringLiteral("view-source:http://host/dir")),
        QUrl(QStringLiteral("http://host/dir/"))));

    QVERIFY(EdgeIsOwnViewSource(
        QUrl(QStringLiteral("view-source:http://host/a?b=c")),
        QUrl(QStringLiteral("http://host/a?b=c"))));
}

void tst_edgestate::anAddressTheViewWentToAfterwardsIsTaken(){
    const QUrl shown(QStringLiteral("view-source:http://127.0.0.1:8091/jsoff.html"));

    QVERIFY(!EdgeIsOwnViewSource(
        shown, QUrl(QStringLiteral("http://127.0.0.1:8091/other.html"))));
    QVERIFY(!EdgeIsOwnViewSource(
        shown, QUrl(QStringLiteral("http://127.0.0.1:8091/jsoff.html?x=1"))));
    QVERIFY(!EdgeIsOwnViewSource(
        shown, QUrl(QStringLiteral("http://example.com/jsoff.html"))));
    QVERIFY(!EdgeIsOwnViewSource(
        shown, QUrl(QStringLiteral("view-source:http://127.0.0.1:8091/jsoff.html"))));
}

void tst_edgestate::anOrdinaryLoadIsNeverMistakenForItsOwnSource(){
    QVERIFY(!EdgeIsOwnViewSource(
        QUrl(QStringLiteral("http://127.0.0.1:8091/jsoff.html")),
        QUrl(QStringLiteral("http://127.0.0.1:8091/jsoff.html"))));
    QVERIFY(!EdgeIsOwnViewSource(QUrl(), QUrl()));
    QVERIFY(!EdgeIsOwnViewSource(QUrl(QStringLiteral("view-source:")), QUrl()));
}

void tst_edgestate::aStringDocumentKeepsItsAddressWhenTheBackendSaysBlank(){
    const QUrl page(QStringLiteral("https://example.com/page"));
    const QUrl blank(QStringLiteral("about:blank"));

    QVERIFY(EdgeIsOwnStringDocument(page, page, blank));
    QVERIFY(EdgeIsOwnStringDocument(blank, blank, blank));
    QVERIFY(EdgeIsOwnStringDocument(page, page, QUrl(QStringLiteral("about:blank"))));
}

void tst_edgestate::anAddressTheStringDocumentLeftIsTaken(){
    const QUrl page(QStringLiteral("https://example.com/page"));
    const QUrl blank(QStringLiteral("about:blank"));

    QVERIFY(!EdgeIsOwnStringDocument(
        page, page, QUrl(QStringLiteral("https://example.com/other"))));
    QVERIFY(!EdgeIsOwnStringDocument(
        QUrl(QStringLiteral("https://example.com/other")), page, blank));
    QVERIFY(!EdgeIsOwnStringDocument(page, QUrl(), blank));
    QVERIFY(!EdgeIsOwnStringDocument(blank, QUrl(), blank));
    QVERIFY(!EdgeIsOwnStringDocument(QUrl(), QUrl(), QUrl()));
}

void tst_edgestate::aStringDocumentIsOverOnceTheViewHasGoneElsewhere(){
    const QUrl x(QStringLiteral("https://example.com/x"));
    const QUrl y(QStringLiteral("https://example.com/y"));
    const QUrl blank(QStringLiteral("about:blank"));

    EdgeStringDocument doc;
    QVERIFY(!doc.IsOwn(x, blank));

    EdgePendingLoad html;
    html.url = x;
    html.html = QStringLiteral("<p>x</p>");
    html.isHtml = true;
    doc.LoadStarted(html);
    QCOMPARE(doc.Url(), x);
    QVERIFY(doc.IsOwn(x, blank));

    QVERIFY(!doc.IsOwn(x, y));
    doc.ViewWentElsewhere();
    QVERIFY(doc.Url().isEmpty());
    QVERIFY(!doc.IsOwn(y, x));
    QVERIFY(!doc.IsOwn(x, blank));

    doc.LoadStarted(html);
    QVERIFY(doc.IsOwn(x, blank));
    EdgePendingLoad plain;
    plain.url = y;
    doc.LoadStarted(plain);
    QVERIFY(doc.Url().isEmpty());
    QVERIFY(!doc.IsOwn(y, blank));
    EdgePendingLoad unnamed;
    unnamed.url = blank;
    unnamed.isHtml = true;
    doc.LoadStarted(unnamed);
    QVERIFY(doc.IsOwn(blank, blank));
}

void tst_edgestate::theFirstViewOfAPrivateProfileEmptiesIt(){
    EdgePrivateWipeLedger l;
    const QString key = QStringLiteral("space1|private");
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Wipe);
    QVERIFY(!l.IsClean(key));
    QVERIFY(!l.IsFailed(key));
}

void tst_edgestate::everyOtherViewOfThatProfileWaitsForTheSameEmptying(){
    EdgePrivateWipeLedger l;
    const QString key = QStringLiteral("space1|private");
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Wipe);
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Wait);
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Wait);
    QVERIFY(!l.IsClean(key));

    l.Settled(key, true);
    QVERIFY(l.IsClean(key));
}

void tst_edgestate::anEmptiedProfileIsNotEmptiedAgain(){
    EdgePrivateWipeLedger l;
    const QString key = QStringLiteral("space1|private");
    l.Enter(key);
    l.Settled(key, true);
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Proceed);
    QVERIFY(l.IsClean(key));
}

void tst_edgestate::aProfileWhichCouldNotBeEmptiedIsNotAskedAgain(){
    EdgePrivateWipeLedger l;
    const QString key = QStringLiteral("space1|private");
    l.Enter(key);
    l.Settled(key, false);
    QVERIFY(l.IsFailed(key));
    QVERIFY(!l.IsClean(key));
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Fail);

    l.Settled(key, true);
    QVERIFY(l.IsFailed(key));
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Fail);
}

void tst_edgestate::aSettlementForAProfileNobodyIsEmptyingChangesNothing(){
    EdgePrivateWipeLedger l;
    const QString key = QStringLiteral("space1|private");
    l.Settled(key, true);
    QVERIFY(!l.IsClean(key));
    QCOMPARE(l.Enter(key), EdgePrivateWipeLedger::Effect::Wipe);
}

void tst_edgestate::privateAndOrdinaryProfilesOfOneNameAreNotTheSameProfile(){
    EdgePrivateWipeLedger l;
    const QString priv = QStringLiteral("space1|private");
    const QString plain = QStringLiteral("space1");
    QCOMPARE(l.Enter(priv), EdgePrivateWipeLedger::Effect::Wipe);
    QCOMPARE(l.Enter(plain), EdgePrivateWipeLedger::Effect::Wipe);
    l.Settled(priv, true);
    QVERIFY(l.IsClean(priv));
    QVERIFY(!l.IsClean(plain));
}

void tst_edgestate::aDownloadOnlyTabWaitsForTheLastDownload(){
    EdgeDownloadCloseLedger l;
    QVERIFY(l.MayClose());

    l.Started();
    l.Started();
    QCOMPARE(l.InFlight(), 2);
    QVERIFY(!l.MayClose());

    l.Settled();
    QVERIFY(!l.MayClose());
    l.Settled();
    QVERIFY(l.MayClose());

    l.Settled();
    QCOMPARE(l.InFlight(), 0);
    l.Started();
    QVERIFY(!l.MayClose());
}

void tst_edgestate::aDownloadNobodyCanWatchStopsTheTabClosingForGood(){
    EdgeDownloadCloseLedger l;
    l.Started();
    l.Untracked();

    QCOMPARE(l.InFlight(), 0);
    QVERIFY(l.IsUntracked());
    QVERIFY(!l.MayClose());

    l.Started();
    l.Settled();
    QCOMPARE(l.InFlight(), 0);
    QVERIFY(!l.MayClose());
}

void tst_edgestate::aTabWithADownloadRunningOutlivesItsClosing(){
    EdgeDownloadCloseLedger l;
    QVERIFY(!l.KeepsAlive());

    l.AskPlaced();
    QCOMPARE(l.Asked(), 1);
    QVERIFY(!l.MayClose());
    QVERIFY(!l.KeepsAlive());
    l.AskAnswered();
    QVERIFY(l.MayClose());

    l.Started();
    QVERIFY(l.KeepsAlive());
    QVERIFY(!l.MayClose());
    l.Settled();
    QVERIFY(!l.KeepsAlive());
    QVERIFY(l.MayClose());

    l.Started();
    l.AskPlaced();
    QVERIFY(l.KeepsAlive());
    l.Settled();
    QVERIFY(!l.KeepsAlive());
    QVERIFY(!l.MayClose());
    l.AskAnswered();
    QVERIFY(l.MayClose());

    l.Started();
    l.Started();
    l.Untracked();
    QVERIFY(!l.KeepsAlive());
    QVERIFY(!l.MayClose());
}

void tst_edgestate::aProfileWhoseCookiesRemainIsRefusedTheJar(){
    EdgeCookieClearLedger l;
    const QString kept = QStringLiteral("space1");
    const QString cleared = QStringLiteral("space2");

    l.ClearStarted();
    l.AskPlaced();
    l.AskPlaced();
    l.AskSettled(cleared, true);
    l.AskSettled(kept, false);

    QVERIFY(l.IsDegraded(kept));
    QVERIFY(!l.IsDegraded(cleared));

    const int ticket = l.Ticket();
    QVERIFY(!l.MayWrite(ticket, kept));
    QVERIFY(l.MayWrite(ticket, cleared));
}

void tst_edgestate::aLaterSuccessfulClearingLetsThatProfileWriteAgain(){
    EdgeCookieClearLedger l;
    const QString key = QStringLiteral("space1");

    l.ClearStarted();
    l.AskPlaced();
    l.AskSettled(key, false);
    QVERIFY(!l.MayWrite(l.Ticket(), key));

    l.ClearStarted();
    l.AskPlaced();
    l.AskSettled(key, true);
    QVERIFY(!l.IsDegraded(key));
    QVERIFY(l.MayWrite(l.Ticket(), key));
}

void tst_edgestate::nothingIsHandedOverBeforeTheViewCanTakeIt(){
    EdgeDropLedger l;
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Over(),       EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Drop(),       EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::Nothing);
}

void tst_edgestate::aDragHandedOverIsClosedByItsLeave(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Over(),       EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Leave(),      EdgeDropLedger::Send::ToBackend);

    QCOMPARE(l.Leave(),      EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Over(),       EdgeDropLedger::Send::Nothing);
}

void tst_edgestate::aDragHandedOverIsClosedByItsDrop(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Drop(),       EdgeDropLedger::Send::ToBackend);

    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::Nothing);
}

void tst_edgestate::aDragHandedOverAndAbandonedOwesALeave(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Drop(),       EdgeDropLedger::Send::Nothing);
}

void tst_edgestate::aDragThisSideTakesIsNeverHandedOver(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Consume), EdgeDropLedger::Send::Nothing);
    QVERIFY(l.IsConsuming());
    QCOMPARE(l.Over(),      EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Drop(),      EdgeDropLedger::Send::Nothing);
    QVERIFY(!l.IsConsuming());

    EdgeDropLedger m;
    m.SetReady(true);
    QCOMPARE(m.Enter(EdgeDropLedger::Take::Consume), EdgeDropLedger::Send::Nothing);
    QCOMPARE(m.Abandon(),   EdgeDropLedger::Send::Nothing);

    EdgeDropLedger n;
    n.SetReady(true);
    QCOMPARE(n.Enter(EdgeDropLedger::Take::Consume), EdgeDropLedger::Send::Nothing);
    QCOMPARE(n.Leave(),     EdgeDropLedger::Send::Nothing);
}

void tst_edgestate::aDragOfAnOwnUrlIsForwardedAndRemembered(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::ForwardOwnUrl), EdgeDropLedger::Send::ToBackend);
    QVERIFY(l.IsForwardingOwnUrl());
    QVERIFY(!l.IsConsuming());
    QCOMPARE(l.Over(), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Drop(), EdgeDropLedger::Send::ToBackend);
    QVERIFY(!l.IsForwardingOwnUrl());

    EdgeDropLedger m;
    m.SetReady(true);
    QCOMPARE(m.Enter(EdgeDropLedger::Take::ForwardOwnUrl), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(m.Abandon(), EdgeDropLedger::Send::ToBackend);
    QVERIFY(!m.IsForwardingOwnUrl());

    EdgeDropLedger n;
    n.SetReady(true);
    QCOMPARE(n.Enter(EdgeDropLedger::Take::ForwardOwnUrl), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(n.Leave(), EdgeDropLedger::Send::ToBackend);

    EdgeDropLedger o;
    o.SetReady(true);
    QCOMPARE(o.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);
    QVERIFY(!o.IsForwardingOwnUrl());
}

void tst_edgestate::theDropEchoIsClaimedOnceAndOnlyFresh(){
    const QUrl dropped(QStringLiteral("https://example.com/dropped"));
    const QUrl other(QStringLiteral("https://example.com/other"));

    EdgeDropEchoLedger l;
    QVERIFY(!l.IsArmed());
    l.Arm(dropped, 1000);
    QVERIFY(l.IsArmed());
    QVERIFY(l.Claim(dropped, 1001));
    QVERIFY(!l.IsArmed());
    QVERIFY(!l.Claim(dropped, 1002));

    EdgeDropEchoLedger m;
    m.Arm(dropped, 1000);
    QVERIFY(!m.Claim(dropped, 1000 + EdgeDropEchoLedger::WindowMs + 1));
    QVERIFY(!m.IsArmed());
    m.Arm(dropped, 5000);
    QVERIFY(m.Claim(dropped, 5000 + EdgeDropEchoLedger::WindowMs));

    EdgeDropEchoLedger n;
    n.Arm(dropped, 1000);
    QVERIFY(!n.Claim(other, 1001));
    QVERIFY(n.IsArmed());
    QVERIFY(n.Claim(dropped, 1002));

    EdgeDropEchoLedger o;
    o.Arm(dropped, 1000);
    o.Arm(other, 1100);
    QVERIFY(!o.Claim(dropped, 1101));
    QVERIFY(o.Claim(other, 1102));

    EdgeDropEchoLedger p;
    p.Arm(QUrl(), 1000);
    QVERIFY(!p.IsArmed());
    QVERIFY(!p.Claim(QUrl(), 1001));
}

void tst_edgestate::aDropWhichNeverReachedTheBackendTakesItsArmBack(){
    EdgeDropEchoLedger l;
    const QUrl url(QStringLiteral("https://example.com/one"));

    l.Arm(url, 0);
    QVERIFY(l.IsArmed());
    l.Disarm();
    QVERIFY(!l.IsArmed());
    QVERIFY(!l.Claim(url, 1));

    l.Disarm();
    l.Arm(url, 2);
    QVERIFY(l.Claim(url, 3));
}

void tst_edgestate::hidingDoesNotLoseTheEndTheBackendIsOwed(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);

    l.SetReady(false);
    QVERIFY(!l.IsReady());
    QCOMPARE(l.Over(),       EdgeDropLedger::Send::Nothing);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::Nothing);

    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::Nothing);

    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);
}

void tst_edgestate::abandoningADragTwiceOwesNothingTheSecondTime(){
    EdgeDropLedger l;
    l.SetReady(true);
    QCOMPARE(l.Enter(EdgeDropLedger::Take::Forward), EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::ToBackend);
    QCOMPARE(l.Abandon(),    EdgeDropLedger::Send::Nothing);
}

void tst_edgestate::onlyOneDragLeavesAPageAtATime(){
    EdgeDragOutLedger l;
    QVERIFY(l.Begin(7, 0x1000));
    QVERIFY(l.IsActive());
    QVERIFY(!l.Begin(9, 0x2000));

    l.End(7);
    QVERIFY(!l.IsActive());
    QVERIFY(l.Begin(9, 0x2000));
}

void tst_edgestate::aDragWhichCouldNotStartLeavesTheRunningOneAlone(){
    EdgeDragOutLedger l;
    QVERIFY(l.Begin(7, 0x1000));
    QVERIFY(!l.Begin(9, 0x2000));

    QCOMPARE(l.Owner(), 7);
    QVERIFY(l.Matches(0x1000));
    QVERIFY(!l.Matches(0x2000));
    QVERIFY(!l.IsCancelled());
    QVERIFY(l.IsActive());
}

void tst_edgestate::onlyTheOwnerEndsOrCancelsItsDrag(){
    EdgeDragOutLedger l;
    QVERIFY(l.Begin(7, 0x1000));

    l.Cancel(9);
    QVERIFY(!l.IsCancelled());
    l.End(9);
    QVERIFY(l.IsActive());
    QCOMPARE(l.Owner(), 7);

    l.Cancel(7);
    QVERIFY(l.IsCancelled());
    l.End(7);
    QVERIFY(!l.IsActive());
}

void tst_edgestate::cancellingLeavesTheDragInFlightUntilItEnds(){
    EdgeDragOutLedger l;
    QVERIFY(l.Begin(7, 0x1000));
    l.Cancel(7);

    QVERIFY(l.IsActive());
    QVERIFY(l.IsCancelled());
    QVERIFY(l.Matches(0x1000));

    l.End(7);
    QVERIFY(!l.IsCancelled());
    QVERIFY(l.Begin(7, 0x3000));
    QVERIFY(!l.IsCancelled());
}

void tst_edgestate::theDataBeingDraggedIsRecognisedByIdentity(){
    EdgeDragOutLedger l;
    QVERIFY(!l.Matches(0x1000));

    QVERIFY(l.Begin(7, 0x1000));
    QVERIFY(l.Matches(0x1000));
    QVERIFY(!l.Matches(0x2000));
    QVERIFY(!l.Matches(0));

    l.End(7);
    QVERIFY(!l.Matches(0x1000));

    QVERIFY(!l.Begin(7, 0));
    QVERIFY(!l.Begin(0, 0x1000));
    QVERIFY(!l.IsActive());
}

void tst_edgestate::endingOrCancellingWithNoDragIsNothing(){
    EdgeDragOutLedger l;
    l.End(7);
    l.Cancel(7);
    QVERIFY(!l.IsActive());
    QVERIFY(!l.IsCancelled());
    QCOMPARE(l.Owner(), 0);

    QVERIFY(l.Begin(7, 0x1000));
    l.End(7);
    l.End(7);
    l.Cancel(7);
    QVERIFY(!l.IsActive());
    QVERIFY(!l.IsCancelled());
}

void tst_edgestate::theCursorsAPageCanAskForBecomeTheirQtShapes(){
    QCOMPARE(EdgeCursorShape(32512), Qt::ArrowCursor);
    QCOMPARE(EdgeCursorShape(32513), Qt::IBeamCursor);
    QCOMPARE(EdgeCursorShape(32649), Qt::PointingHandCursor);
    QCOMPARE(EdgeCursorShape(32648), Qt::ForbiddenCursor);

    QCOMPARE(EdgeCursorShape(32642), Qt::SizeFDiagCursor);
    QCOMPARE(EdgeCursorShape(32643), Qt::SizeBDiagCursor);
    QCOMPARE(EdgeCursorShape(32644), Qt::SizeHorCursor);
    QCOMPARE(EdgeCursorShape(32645), Qt::SizeVerCursor);
}

void tst_edgestate::aCursorWithNoSystemIdIsAnArrow(){
    QCOMPARE(EdgeCursorShape(0), Qt::ArrowCursor);
    QCOMPARE(EdgeCursorShape(1), Qt::ArrowCursor);
    QCOMPARE(EdgeCursorShape(32647), Qt::ArrowCursor);
    QCOMPARE(EdgeCursorShape(0xffffffffu), Qt::ArrowCursor);
}

void tst_edgestate::aHorizontalWheelGoesOverWithTheSignWindowsGaveIt(){
    QCOMPARE(EdgeHorizontalWheelData(-120), 120);
    QCOMPARE(EdgeHorizontalWheelData(120), -120);
    QCOMPARE(EdgeHorizontalWheelData(-30), 30);
    QCOMPARE(EdgeHorizontalWheelData(0), 0);
}

void tst_edgestate::onlyAButtonTheBackendHeardGoDownIsSaidToBeHeld(){
    using L = EdgeInputLedger;
    auto keys = [](const L &l, Qt::MouseButtons held, int announced = L::NoButton,
                   Qt::KeyboardModifiers mods = Qt::NoModifier){
        return EdgeMouseVirtualKeys(mods, held, l.Forwarded() | announced);
    };

    QCOMPARE(int(EdgeMouseKeyXButton1), 0x20);
    QCOMPARE(int(EdgeMouseKeyXButton2), 0x40);
    QCOMPARE(EdgeMouseVirtualKeys(Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier,
                                  Qt::NoButton, 0), 0x0cu);

    {
        L l; l.SetReady(true);
        QCOMPARE(l.Press(L::LeftButton, true), L::Send::Nothing);
        QCOMPARE(keys(l, Qt::LeftButton), 0u);
        QCOMPARE(l.Release(L::LeftButton), L::Send::Nothing);
    }
    {
        L l; l.SetReady(true);
        QVERIFY(l.Hold(L::RightButton));
        QCOMPARE(keys(l, Qt::RightButton), 0u);
        l.Drop(L::RightButton);
        QCOMPARE(keys(l, Qt::RightButton), 0u);
        QCOMPARE(keys(l, Qt::RightButton, L::NoButton, Qt::ShiftModifier), 0x04u);
    }
    {
        L l; l.SetReady(true);
        QVERIFY(l.Hold(L::RightButton));
        QCOMPARE(l.Release(L::RightButton), L::Send::DownThenUp);
        QCOMPARE(keys(l, Qt::RightButton, L::RightButton), 0x02u);
        QCOMPARE(keys(l, Qt::NoButton), 0u);
    }
    {
        L l; l.SetReady(true);
        QCOMPARE(l.Press(L::LeftButton, false), L::Send::ToBackend);
        QCOMPARE(l.Press(L::RightButton, true), L::Send::Nothing);
        QCOMPARE(keys(l, Qt::LeftButton | Qt::RightButton), 0x01u);
        QCOMPARE(l.Release(L::LeftButton), L::Send::ToBackend);
        QCOMPARE(keys(l, Qt::RightButton), 0u);
    }
    for(const auto &[qt, bit, key] : { std::tuple{Qt::XButton1, L::XButton1, 0x20u},
                                       std::tuple{Qt::XButton2, L::XButton2, 0x40u} }){
        L l; l.SetReady(true);
        QCOMPARE(l.Press(bit, false), L::Send::ToBackend);
        QCOMPARE(keys(l, qt), key);
        QCOMPARE(keys(l, qt | Qt::MiddleButton), key);
        QCOMPARE(l.Release(bit), L::Send::ToBackend);
        QCOMPARE(keys(l, Qt::NoButton), 0u);
        QCOMPARE(keys(L(), qt, bit), key);
    }
    {
        L l; l.SetReady(true);
        QCOMPARE(l.Press(L::MiddleButton, false), L::Send::ToBackend);
        QCOMPARE(keys(l, Qt::NoButton), 0u);
        QCOMPARE(keys(l, Qt::MiddleButton), 0x10u);
    }
}

namespace {

    struct FakeEventSource {
        ULONG m_Refs;
        int m_Things;
        int m_Others;
        EventRegistrationToken m_LastToken;
        HRESULT m_Answer;

        FakeEventSource()
            : m_Refs(1), m_Things(0), m_Others(0), m_LastToken(), m_Answer(S_OK)
        {
        }

        ULONG STDMETHODCALLTYPE AddRef(){ return ++m_Refs;}
        ULONG STDMETHODCALLTYPE Release(){ return --m_Refs;}

        HRESULT STDMETHODCALLTYPE remove_Thing(EventRegistrationToken token){
            m_Things++;
            m_LastToken = token;
            return m_Answer;
        }
        HRESULT STDMETHODCALLTYPE remove_Other(EventRegistrationToken token){
            m_Others++;
            m_LastToken = token;
            return m_Answer;
        }
    };

    EventRegistrationToken TokenOf(INT64 value){
        EventRegistrationToken token = {};
        token.value = value;
        return token;
    }
}

static_assert(!std::is_copy_constructible<EdgeEventSubscriptions>::value,
              "EdgeEventSubscriptions must not be copied");
static_assert(!std::is_copy_assignable<EdgeEventSubscriptions>::value,
              "EdgeEventSubscriptions must not be copied");
static_assert(!std::is_move_constructible<EdgeEventSubscriptions>::value,
              "EdgeEventSubscriptions must not be moved");
static_assert(!std::is_move_assignable<EdgeEventSubscriptions>::value,
              "EdgeEventSubscriptions must not be moved");

void tst_edgestate::everySubscriptionIsUndoneExactlyOnce(){
    EdgeEventSubscriptions s;
    QVERIFY(s.IsEmpty());
    QVERIFY(!s.IsRevoked());

    int one = 0, two = 0, three = 0;
    s.Keep([&one](){ one++;});
    s.Keep([&two](){ two++;});
    s.Keep([&three](){ three++;});
    QCOMPARE(s.Count(), 3);

    s.RevokeAll();
    QCOMPARE(one, 1);
    QCOMPARE(two, 1);
    QCOMPARE(three, 1);
    QVERIFY(s.IsEmpty());
    QVERIFY(s.IsRevoked());
}

void tst_edgestate::subscriptionsAreUndoneInTheOrderTheyWereMade(){
    EdgeEventSubscriptions s;
    QStringList order;
    s.Keep([&order](){ order << QStringLiteral("first");});
    s.Keep([&order](){ order << QStringLiteral("second");});
    s.Keep([&order](){ order << QStringLiteral("third");});
    s.RevokeAll();
    QCOMPARE(order, QStringList()
             << QStringLiteral("first")
             << QStringLiteral("second")
             << QStringLiteral("third"));
}

void tst_edgestate::revokingTwiceUndoesNothingTwice(){
    EdgeEventSubscriptions s;
    int calls = 0;
    s.Keep([&calls](){ calls++;});
    s.RevokeAll();
    QCOMPARE(calls, 1);
    s.RevokeAll();
    s.RevokeAll();
    QCOMPARE(calls, 1);
}

void tst_edgestate::aRevokerWhichComesBackHereFindsNothingLeft(){
    EdgeEventSubscriptions s;
    int one = 0, two = 0, three = 0;
    bool insideWasEmpty = false;
    bool insideSaidRevoked = false;

    s.Keep([&](){
        one++;
        insideWasEmpty = s.IsEmpty();
        insideSaidRevoked = s.IsRevoked();
        s.RevokeAll();
    });
    s.Keep([&two, &one](){ two++; QCOMPARE(one, 1);});
    s.Keep([&three, &two](){ three++; QCOMPARE(two, 1);});

    s.RevokeAll();
    QVERIFY(insideWasEmpty);
    QVERIFY(insideSaidRevoked);
    QCOMPARE(one, 1);
    QCOMPARE(two, 1);
    QCOMPARE(three, 1);
    QVERIFY(s.IsEmpty());
}

void tst_edgestate::aRegistrationKeptAfterTheListWasRevokedIsDropped(){
    EdgeEventSubscriptions s;
    int late = 0;

    s.Keep([&](){ s.Keep([&late](){ late++;}); QCOMPARE(late, 0);});
    s.RevokeAll();
    QCOMPARE(late, 0);
    QVERIFY(s.IsEmpty());

    int later = 0;
    s.Keep([&later](){ later++;});
    QCOMPARE(later, 0);
    QVERIFY(s.IsEmpty());
}

void tst_edgestate::anEmptyRevokerIsNotARegistration(){
    EdgeEventSubscriptions s;
    s.Keep(std::function<void()>());
    QVERIFY(s.IsEmpty());
    QCOMPARE(s.Count(), 0);
    s.RevokeAll();
    QVERIFY(s.IsEmpty());
}

void tst_edgestate::theListIsNeitherCopiedNorMoved(){
    QVERIFY(!std::is_copy_constructible<EdgeEventSubscriptions>::value);
    QVERIFY(!std::is_copy_assignable<EdgeEventSubscriptions>::value);
    QVERIFY(!std::is_move_constructible<EdgeEventSubscriptions>::value);
    QVERIFY(!std::is_move_assignable<EdgeEventSubscriptions>::value);
}

void tst_edgestate::aTokenIsHandedBackToTheInterfaceItWasMadeOn(){
    FakeEventSource thing;
    FakeEventSource other;
    QCOMPARE(thing.m_Refs, ULONG(1));

    EdgeEventSubscriptions s;
    KeepEventToken(s, &thing, &FakeEventSource::remove_Thing, TokenOf(7));
    KeepEventToken(s, &other, &FakeEventSource::remove_Other, TokenOf(9));
    QCOMPARE(s.Count(), 2);

    QCOMPARE(thing.m_Refs, ULONG(2));
    QCOMPARE(other.m_Refs, ULONG(2));

    s.RevokeAll();

    QCOMPARE(thing.m_Things, 1);
    QCOMPARE(thing.m_Others, 0);
    QCOMPARE(thing.m_LastToken.value, INT64(7));
    QCOMPARE(other.m_Others, 1);
    QCOMPARE(other.m_Things, 0);
    QCOMPARE(other.m_LastToken.value, INT64(9));

    QCOMPARE(thing.m_Refs, ULONG(1));
    QCOMPARE(other.m_Refs, ULONG(1));
}

void tst_edgestate::aRemovalWhichFailsIsNotTriedAgain(){
    FakeEventSource source;
    source.m_Answer = E_FAIL;

    EdgeEventSubscriptions s;
    KeepEventToken(s, &source, &FakeEventSource::remove_Thing, TokenOf(3));
    s.RevokeAll();

    QCOMPARE(source.m_Things, 1);
    QVERIFY(s.IsEmpty());
    s.RevokeAll();
    QCOMPARE(source.m_Things, 1);
    QCOMPARE(source.m_Refs, ULONG(1));
}

void tst_edgestate::nothingIsKeptForASourceWhichIsNotThere(){
    EdgeEventSubscriptions s;
    FakeEventSource *nothing = nullptr;
    KeepEventToken(s, nothing, &FakeEventSource::remove_Thing, TokenOf(1));
    QVERIFY(s.IsEmpty());
    s.RevokeAll();
    QVERIFY(s.IsEmpty());
}

namespace {

    QString EdgeSourceTextOf(const QString &name){
        QFile file(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)) +
                   QStringLiteral("/view/edge/") + name);
        if(!file.open(QIODevice::ReadOnly)) return QString();
        return QString::fromUtf8(file.readAll()).remove(QLatin1Char('\r'));
    }

    QString EdgeCodeTextOf(const QString &name){
        QFile file(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)) +
                   QStringLiteral("/view/edge/") + name);
        if(!file.open(QIODevice::ReadOnly)) return QString();

        const QString source =
            QString::fromUtf8(file.readAll()).remove(QLatin1Char('\r'));

        QString out;
        out.reserve(source.length());

        enum { Code, Line, Block, Text, Char } state = Code;
        for(int i = 0; i < source.length(); i++){
            const QChar c = source.at(i);
            const QChar next = i + 1 < source.length() ? source.at(i + 1) : QChar();
            switch(state){
            case Code:
                if(c == QLatin1Char('/') && next == QLatin1Char('/')){ state = Line;  out += QLatin1Char(' ');}
                else if(c == QLatin1Char('/') && next == QLatin1Char('*')){ state = Block; out += QLatin1Char(' ');}
                else if(c == QLatin1Char('"')){ state = Text; out += QLatin1Char(' ');}
                else if(c == QLatin1Char('\'')){ state = Char; out += QLatin1Char(' ');}
                else out += c;
                break;
            case Line:
                if(c == QLatin1Char('\n')){ state = Code; out += c;}
                else out += QLatin1Char(' ');
                break;
            case Block:
                if(c == QLatin1Char('*') && next == QLatin1Char('/')){ state = Code; i++; out += QLatin1String("  ");}
                else out += c == QLatin1Char('\n') ? c : QLatin1Char(' ');
                break;
            case Text:
            case Char:
                if(c == QLatin1Char('\\')){ i++; out += QLatin1String("  "); break;}
                if((state == Text && c == QLatin1Char('"')) ||
                   (state == Char && c == QLatin1Char('\''))) state = Code;
                out += c == QLatin1Char('\n') ? c : QLatin1Char(' ');
                break;
            }
        }

        return out;
    }

    QString EdgeRegistrationSkeletonOf(const QString &name){
        QString out = EdgeCodeTextOf(name);
        if(out.isEmpty()) return out;

        static const QRegularExpression handler(QStringLiteral("->\\s*HRESULT\\s*\\{"));
        forever {
            const QRegularExpressionMatch m = handler.match(out);
            if(!m.hasMatch()) break;
            const int open = m.capturedEnd() - 1;
            int depth = 0, close = open;
            for(; close < out.length(); close++){
                if(out.at(close) == QLatin1Char('{')) depth++;
                else if(out.at(close) == QLatin1Char('}')){ depth--; if(!depth) break;}
            }
            QString blank = out.mid(open, close - open + 1);
            for(int i = 0; i < blank.length(); i++)
                if(blank.at(i) != QLatin1Char('\n')) blank[i] = QLatin1Char(' ');
            out.replace(open, close - open + 1, blank);
        }
        return out;
    }
}

void tst_edgestate::everyRegistrationIsKeptOnTheListItComesOff(){
    QHash<QString, QString> listOf;
    listOf[QStringLiteral("webview")]               = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview2")]              = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview4")]              = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview8")]              = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview11")]             = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview12")]             = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview14")]             = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview15")]             = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("webview24")]             = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("m_Impl->m_WebView")]     = QStringLiteral("WEBVIEW");
    listOf[QStringLiteral("controller")]            = QStringLiteral("CONTROLLER");
    listOf[QStringLiteral("m_Impl->m_Composition")] = QStringLiteral("COMPOSITION");
    listOf[QStringLiteral("m_Impl->m_DragOut")]     = QStringLiteral("COMPOSITION");

    static const QRegularExpression step
        (QStringLiteral("(?<enters>^[A-Za-z_][\\w:<>&* ]*?EdgeWebView::(?<function>\\w+)\\s*\\()"
                        "|(?<call>(?:(?<source>[\\w>.\\-]+)->)?"
                        "(?<what>add_\\w+|QueryInterface|AddWebResourceRequestedFilter"
                        "|AddScriptToExecuteOnDocumentCreated|RegisterDragDrop)\\s*\\()"
                        "|(?<keep>VANILLA_KEEP_(?<list>\\w+)_EVENT\\s*\\(\\s*"
                        "(?<kept>[^,]+?)\\s*,\\s*(?<name>\\w+)\\s*,)"
                        "|(?<stop>VANILLA_STOP_IF_RETIRED\\s*\\(\\s*\\)"
                        "|m_State\\.IsRetired\\s*\\(\\s*\\))"
                        "|(?<sink>m_Impl->\\w+\\s*=[^=]"
                        "|\\bRegister[A-Z]\\w*\\s*\\(\\s*\\))"
                        "|(?<brace>[{}])"),
         QRegularExpression::MultilineOption);

    QStringList names;
    QDirIterator it(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)) +
                    QStringLiteral("/view/edge"),
                    QStringList() << QStringLiteral("*.cpp"), QDir::Files);
    while(it.hasNext()){ it.next(); names << it.fileName();}
    names.sort();
    QVERIFY2(names.length() >= 10,
             "the Edge sources were not found; check VANILLA_SOURCE_DIR");

    int registrations = 0;
    for(const QString &name : std::as_const(names)){
        const QString source = EdgeRegistrationSkeletonOf(name);
        QVERIFY2(!source.isEmpty(),
                 qPrintable(QStringLiteral("%1 was not read; check VANILLA_SOURCE_DIR").arg(name)));

        bool registering = false;
        int depth = 0;
        QString owedSource, owedEvent;
        bool owed = false;
        int shallowestStop = -1;

        QRegularExpressionMatchIterator i = step.globalMatch(source);
        while(i.hasNext()){
            const QRegularExpressionMatch m = i.next();

            if(!m.captured(QStringLiteral("enters")).isEmpty()){
                QVERIFY2(owedEvent.isEmpty(),
                         qPrintable(QStringLiteral("%1 was registered and never kept")
                                    .arg(owedEvent)));
                registering = m.captured(QStringLiteral("function"))
                    .startsWith(QStringLiteral("Register"));
                depth = 0;
                owed = false;
                shallowestStop = -1;
                continue;
            }
            if(!m.captured(QStringLiteral("brace")).isEmpty()){
                depth += m.captured(QStringLiteral("brace")) == QStringLiteral("{") ? 1 : -1;
                continue;
            }
            if(!registering) continue;

            if(!m.captured(QStringLiteral("stop")).isEmpty()){
                if(shallowestStop == -1 || depth < shallowestStop) shallowestStop = depth;
                continue;
            }

            const bool isCall = !m.captured(QStringLiteral("call")).isEmpty();
            const bool isSink = !m.captured(QStringLiteral("sink")).isEmpty();
            if(isCall || isSink){
                const QString what = isCall ? m.captured(QStringLiteral("what"))
                                            : m.captured(QStringLiteral("sink")).trimmed();

                if(owed)
                    QVERIFY2(shallowestStop != -1 && shallowestStop <= depth,
                             qPrintable(QStringLiteral("%1 in %2 follows a call on the backend "
                                                       "with no retirement gate between")
                                        .arg(what, name)));
                owed = isCall;
                shallowestStop = -1;
                if(!isCall) continue;

                QVERIFY2(owedEvent.isEmpty(),
                         qPrintable(QStringLiteral("%1 was registered and never kept")
                                    .arg(owedEvent)));
                if(what.startsWith(QStringLiteral("add_"))){
                    owedSource = m.captured(QStringLiteral("source"));
                    owedEvent = what.mid(QStringLiteral("add_").length());
                }
                continue;
            }

            QVERIFY2(!owedEvent.isEmpty(),
                     qPrintable(QStringLiteral("a keep of %1 with no registration before it")
                                .arg(m.captured(QStringLiteral("name")))));
            QCOMPARE(m.captured(QStringLiteral("name")), owedEvent);

            QString kept = m.captured(QStringLiteral("kept"));
            if(kept.endsWith(QStringLiteral(".Get()")))
                kept.chop(QStringLiteral(".Get()").length());
            QCOMPARE(kept, owedSource);

            QVERIFY2(listOf.contains(kept),
                     qPrintable(QStringLiteral("%1 is an interface this test does not know")
                                .arg(kept)));
            QCOMPARE(m.captured(QStringLiteral("list")), listOf.value(kept));

            registrations++;
            owedSource.clear();
            owedEvent.clear();
        }
        QVERIFY2(owedEvent.isEmpty(),
                 qPrintable(QStringLiteral("%1 was registered and never kept").arg(owedEvent)));
    }

    QCOMPARE(registrations, 22);
}

void tst_edgestate::everyHandlerListComesOffBeforeTheControllerIsClosed(){
    const QString source =
        EdgeRegistrationSkeletonOf(QStringLiteral("edgewebview.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebview.cpp was not read; check VANILLA_SOURCE_DIR");

    static const QRegularExpression opens
        (QStringLiteral("^void EdgeWebView::Retire\\s*\\([^)]*\\)\\s*\\{"),
         QRegularExpression::MultilineOption);
    const QRegularExpressionMatch entered = opens.match(source);
    QVERIFY(entered.hasMatch());

    int depth = 0, ends = entered.capturedEnd() - 1;
    for(; ends < source.length(); ends++){
        if(source.at(ends) == QLatin1Char('{')) depth++;
        else if(source.at(ends) == QLatin1Char('}')){ depth--; if(!depth) break;}
    }
    const QString retire = source.mid(entered.capturedStart(),
                                      ends - entered.capturedStart());

    const QStringList marks = QStringList()
        << QStringLiteral("RemoveCompositionHandlers();")
        << QStringLiteral("RemoveWebViewHandlers();")
        << QStringLiteral("RemoveControllerHandlers();")
        << QStringLiteral("m_Controller->Close();")
        << QStringLiteral("m_Impl->m_WebView.Reset();")
        << QStringLiteral("m_Impl->m_Controller.Reset();");
    QList<int> at;
    for(const QString &mark : marks){
        QCOMPARE(retire.count(mark), 1);
        at << retire.indexOf(mark);
    }

    QVERIFY(at.at(0) < at.at(1));
    QVERIFY(at.at(1) < at.at(2));
    QVERIFY(at.at(2) < at.at(3));
    QVERIFY(at.at(3) < at.at(4));
    QVERIFY(at.at(3) < at.at(5));
}

void tst_edgestate::theDropSiteIsTakenInOnePieceOrNotAtAll(){
    const QString source =
        EdgeRegistrationSkeletonOf(QStringLiteral("edgewebviewdragdrop.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewdragdrop.cpp was not read");

    static const QRegularExpression opens
        (QStringLiteral("^void EdgeWebView::RegisterDropTarget\\s*\\(\\s*\\)\\s*\\{"),
         QRegularExpression::MultilineOption);
    const QRegularExpressionMatch entered = opens.match(source);
    QVERIFY(entered.hasMatch());

    int depth = 0, ends = entered.capturedEnd() - 1;
    for(; ends < source.length(); ends++){
        if(source.at(ends) == QLatin1Char('{')) depth++;
        else if(source.at(ends) == QLatin1Char('}')){ depth--; if(!depth) break;}
    }
    const QString taking = source.mid(entered.capturedStart(),
                                      ends - entered.capturedStart());

    QVERIFY2(!taking.contains(QStringLiteral("&m_Impl->")),
             "RegisterDropTarget answers a backend call into a member");

    const QStringList order = QStringList()
        << QStringLiteral("m_State.IsRetired()")
        << QStringLiteral("QueryInterface")
        << QStringLiteral("VANILLA_STOP_IF_RETIRED()")
        << QStringLiteral("RegisterDragDrop(")
        << QStringLiteral("m_State.IsRetired()")
        << QStringLiteral("Detach()")
        << QStringLiteral("RevokeDragDrop(")
        << QStringLiteral("return")
        << QStringLiteral("m_Impl->m_Drag = ")
        << QStringLiteral("m_Impl->m_DropTarget = ");

    int at = 0;
    for(const QString &step : order){
        const int found = taking.indexOf(step, at);
        QVERIFY2(found != -1,
                 qPrintable(QStringLiteral("RegisterDropTarget: '%1' is not where it "
                                           "should be, at or after %2").arg(step).arg(at)));
        at = found + step.length();
    }

    QVERIFY(taking.indexOf(QStringLiteral("Detach()")) <
            taking.indexOf(QStringLiteral("RevokeDragDrop(")));
}

void tst_edgestate::theViewHeaderCarriesNothingButThePointer(){
    const QString source = EdgeRegistrationSkeletonOf(QStringLiteral("edgewebview.hpp"));
    QVERIFY2(!source.isEmpty(), "edgewebview.hpp was not read; check VANILLA_SOURCE_DIR");

    static const QRegularExpression opens
        (QStringLiteral("^class EdgeWebView\\s*:[^{]*\\{"), QRegularExpression::MultilineOption);
    const QRegularExpressionMatch entered = opens.match(source);
    QVERIFY(entered.hasMatch());

    int depth = 0, ends = entered.capturedEnd() - 1;
    for(; ends < source.length(); ends++){
        if(source.at(ends) == QLatin1Char('{')) depth++;
        else if(source.at(ends) == QLatin1Char('}')){ depth--; if(!depth) break;}
    }
    const QString body = source.mid(entered.capturedEnd(), ends - entered.capturedEnd());

    static const QRegularExpression member(QStringLiteral("(?<!\\))\\b(m_\\w+)\\s*;"));
    QStringList found;
    QRegularExpressionMatchIterator it = member.globalMatch(body);
    while(it.hasNext()){
        const QRegularExpressionMatch m = it.next();
        int nested = 0;
        for(int i = 0; i < m.capturedStart(1); i++){
            if(body.at(i) == QLatin1Char('{')) nested++;
            else if(body.at(i) == QLatin1Char('}')) nested--;
        }
        if(nested == 0) found << m.captured(1);
    }

    QCOMPARE(found, QStringList() << QStringLiteral("m_Impl"));
    QVERIFY2(body.contains(QStringLiteral("std::unique_ptr<Private> m_Impl;")),
             "the one member is not the owning pointer any more");

    const QString raw = EdgeSourceTextOf(QStringLiteral("edgewebview.hpp"));
    QVERIFY(!raw.isEmpty());
    const QStringList gone = QStringList()
        << QStringLiteral("treebank.hpp")
        << QStringLiteral("mainwindow.hpp")
        << QStringLiteral("notifier.hpp")
        << QStringLiteral("networkcontroller.hpp")
        << QStringLiteral("edgewebviewstate.hpp");
    for(const QString &header : gone)
        QVERIFY2(!raw.contains(QStringLiteral("#include \"%1\"").arg(header)),
                 qPrintable(QStringLiteral("edgewebview.hpp includes %1 again").arg(header)));
}

void tst_edgestate::theDoorShutsOnANavigationAndOpensOnItsDocument(){
    EdgeDocumentCoordinator d;
    QVERIFY(!d.IsDocumentActive());
    QVERIFY(!d.HasLiveDocument());

    d.NavigationStarted();
    QVERIFY(!d.IsDocumentActive());
    d.DocumentArrived();
    QVERIFY(d.IsDocumentActive());
    QVERIFY(d.HasLiveDocument());
    const int generation = d.Generation();
    QVERIFY(d.StillCurrent(generation));

    d.NavigationStarted();
    QVERIFY(!d.IsDocumentActive());
    QVERIFY(!d.StillCurrent(generation));
    QVERIFY(!d.HasLiveDocument());

    d.DocumentArrived();
    QVERIFY(d.HasLiveDocument());
    QVERIFY(!d.StillCurrent(generation));
    QVERIFY(d.StillCurrent(d.Generation()));
}

void tst_edgestate::theDocumentWhichArrivesCorrectsTheAddressWhichWasGuessed(){
    const QString source = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "the Edge sources were not read; check VANILLA_SOURCE_DIR");

    const int begin = source.indexOf(QStringLiteral("add_ContentLoading"));
    QVERIFY2(begin >= 0, "the ContentLoading registration has gone");
    const int end = source.indexOf(QStringLiteral("add_NavigationCompleted"), begin);
    QVERIFY2(end > begin, "the NavigationCompleted registration no longer follows it");

    const QString block = source.mid(begin, end - begin);
    QVERIFY2(block.contains(QStringLiteral("AdoptReportedSource(reported)")),
             "nothing corrects the address when 'SourceChanged' stays silent");
    QVERIFY2(block.contains(QStringLiteral("reported != m_Impl->m_Url")),
             "the guard has gone: the ordinary load would take a second correction");

    QVERIFY2(source.contains(QStringLiteral("AdoptReportedSource(ReportedSourceOf(sender))")),
             "'SourceChanged' no longer adopts the address it reports");
}

void tst_edgestate::aMovedProfileIsTakenOutOfLocalStateBeforeTheBrowserStarts(){
    const auto read = [](const char *name){
        QFile file(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)) + QLatin1Char('/') + QString::fromLatin1(name));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).remove(QLatin1Char('\r')) : QString();
    };
    const QString environment = read("view/edge/edgeenvironment.cpp");
    const QString tree = read("ui/treebank.cpp");
    QVERIFY(!environment.isEmpty() && !tree.isEmpty());
    const int start = environment.indexOf(QStringLiteral("void EdgeEnvironment::StartCreation(){"));
    QVERIFY(start >= 0);
    const int startForget = environment.indexOf(QStringLiteral("ForgetMissingProfiles();"), start);
    QVERIFY2(startForget >= 0 &&
             startForget < environment.indexOf(QStringLiteral("CreateCoreWebView2EnvironmentWithOptions"), start) &&
             startForget < environment.indexOf(QStringLiteral("\nvoid EdgeEnvironment::"), start),
             "the browser starts before 'Local State' is put right");
    QVERIFY2(environment.contains(QStringLiteral("ForgetMissingProfiles();\n                        foreach(const QPointer<QObject> &mark, self->m_ExitMarks)")),
             "a browser which exited is not followed by putting 'Local State' right");
    QVERIFY2(environment.contains(QStringLiteral("if(ok) HookBrowserExit();")),
             "the exit is listened to only once a rename asks");
    const int forget = environment.indexOf(QStringLiteral("void EdgeEnvironment::ForgetMissingProfiles(){"));
    QVERIFY2(forget >= 0 &&
             environment.indexOf(QStringLiteral("if(SpaceRename::BrowserHoldsFolder(folder)) return;"), forget) >= 0 &&
             environment.indexOf(QStringLiteral("if(SpaceRename::BrowserHoldsFolder(folder)) return;"), forget) <
             environment.indexOf(QStringLiteral("QSaveFile save("), forget),
             "'Local State' is written without asking whether a browser runs");
    QVERIFY2(tree.contains(QStringLiteral("if(QObject *exit = EdgeWebView::BrowserExitIfNoViews()) released->going << QPointer<QObject>(exit);")),
             "the move does not wait for the browser to exit");
    const int moveForget = tree.indexOf(QStringLiteral("                EdgeWebView::ForgetMissingProfiles();\n#endif\n                FinishRenameSpace("));
    QVERIFY2(moveForget >= 0 &&
             moveForget < tree.indexOf(QStringLiteral("FinishRenameSpace(vn, from, to, set, current, dialog.data());")),
             "the views are made again before 'Local State' is put right");
}

void tst_edgestate::nothingHereWritesIntoTheBackendsCookieStore(){
    QString sources;
    QDirIterator it(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)),
                    QStringList() << QStringLiteral("*.cpp") << QStringLiteral("*.hpp"),
                    QDir::Files, QDirIterator::Subdirectories);
    QString merge;
    while(it.hasNext()){
        QFile file(it.next());
        if(!file.open(QIODevice::ReadOnly)) continue;
        const QString text = QString::fromUtf8(file.readAll()).remove(QLatin1Char('\r'));
        if(QFileInfo(file.fileName()).fileName() == QStringLiteral("edgecookiecopy.cpp")) merge = text;
        else sources += text;
    }
    QVERIFY2(merge.contains(QStringLiteral("SpaceRename::CookiesToAdd(source, there)")),
             "the merge's copy adds what it has not checked against the other store");
    QCOMPARE(merge.count(QStringLiteral("AddOrUpdateCookie(")), 1);
    QVERIFY2(merge.contains(QStringLiteral("if(!read){ done(false, QList<SpaceRename::Cookie>()); return S_OK;}")),
             "a cookie not read whole is passed over instead of failing the list");
    QVERIFY2(sources.contains(QStringLiteral("if(!allGone){ joined(false); return;}")),
             "the merge copies while the other space's views may still be there");
    QCOMPARE(sources.count(QStringLiteral("CopyCookiesForMerge(")), 2);
    QVERIFY2(sources.contains(QStringLiteral("EdgeWebView::CopyCookiesForMerge(edgeFrom, edgeTo,")),
             "the copy is asked by something other than the merge");
    QVERIFY2(!sources.isEmpty(), "the sources were not read; check VANILLA_SOURCE_DIR");

    QVERIFY2(!sources.contains(QStringLiteral("AddOrUpdateCookie")),
             "something puts a cookie into a backend's store again");
    QVERIFY2(!sources.contains(QStringLiteral("CreateCookie")),
             "something makes a cookie for a backend's store again");
    QVERIFY2(!sources.contains(QStringLiteral("cookieStore()->setCookie")),
             "something sets a cookie on an engine profile again");
    QVERIFY2(!sources.contains(QStringLiteral("\"setCookie\"")),
             "the native view seeds its store again");
    QVERIFY2(!sources.contains(QStringLiteral("PushJarCookies")),
             "the push is back");

    QVERIFY2(sources.contains(QStringLiteral("MirrorScope")),
             "the pull no longer mirrors the store into the jar");
}

void tst_edgestate::theViewThemesTheBlankAndItsOwnPagesAndNothingElse(){
    QVERIFY(EdgeThemesDocument(QUrl()));
    QVERIFY(EdgeThemesDocument(BLANK_URL));
    QVERIFY(EdgeThemesDocument(QUrl(VANILLA_SCHEME + QStringLiteral("://settings/#commands"))));
    QVERIFY(EdgeThemesDocument(QUrl(VANILLA_SCHEME + QStringLiteral("://directory/"))));
    QVERIFY(!EdgeThemesDocument(QUrl(QStringLiteral("https://example.com/"))));
    QVERIFY(!EdgeThemesDocument(QUrl(QStringLiteral("file:///C:/page.html"))));
    QVERIFY(!EdgeThemesDocument(QUrl(QStringLiteral("view-source:https://example.com/"))));
    QVERIFY(!EdgeThemesDocument(QUrl(QStringLiteral("about:srcdoc"))));
    QVERIFY(!EdgeThemesDocument(QUrl(QStringLiteral("data:text/html,<p>x</p>"))));
    QVERIFY(!EdgeThemesDocument(QUrl(QStringLiteral("vanilla-extension://key/"))));

    const QString profile = EdgeSourceTextOf(QStringLiteral("edgewebviewprofile.cpp"));
    QVERIFY2(!profile.isEmpty(), "edgewebviewprofile.cpp was not read; check VANILLA_SOURCE_DIR");
    QVERIFY2(profile.count(QStringLiteral("EdgeThemesDocument(")) >= 2,
             "the theme's colour and the backend's base are not both decided by the predicate");
    QVERIFY2(!profile.contains(QStringLiteral("color.A = 255;")) ||
             profile.contains(QStringLiteral("if(!EdgeThemesDocument(url()) &&")),
             "the backend's base is opaque without asking the predicate");
    QVERIFY2(profile.contains(QStringLiteral(
                 "if(!EdgeThemesDocument(url()) && m_Impl->m_BaseBackgroundColor.alpha() == 255){")),
             "the backend's base is opaque under a page the view made clear");
    QVERIFY2(profile.contains(QStringLiteral("if(uri == BLANK_URL && !clear &&")),
             "the blank is painted opaque over a clear base");
}

void tst_edgestate::theBackendsTwoEventsAreWiredToTheDoor(){
    QString sources;
    QDirIterator it(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)) +
                    QStringLiteral("/view/edge"),
                    QStringList() << QStringLiteral("*.cpp"), QDir::Files);
    while(it.hasNext()){
        it.next();
        sources += EdgeSourceTextOf(it.fileName());
    }
    QVERIFY2(!sources.isEmpty(), "the Edge sources were not read; check VANILLA_SOURCE_DIR");

    QVERIFY2(sources.contains(QStringLiteral("m_Document.NavigationStarted()")),
             "nothing shuts the door: a navigation has to reach the coordinator");
    QVERIFY2(sources.contains(QStringLiteral("m_Document.DocumentArrived()")),
             "nothing opens the door: the document has to reach the coordinator");
}

void tst_edgestate::aPrivateViewIsRefusedRatherThanMadeOrdinary(){
    QCOMPARE(EdgeAnswerForControllerOptions(true, true),
             EdgeControllerOptionsAnswer::Proceed);
    QCOMPARE(EdgeAnswerForControllerOptions(false, true),
             EdgeControllerOptionsAnswer::Proceed);

    QCOMPARE(EdgeAnswerForControllerOptions(true, false),
             EdgeControllerOptionsAnswer::RefusePrivate);
    QCOMPARE(EdgeAnswerForControllerOptions(false, false),
             EdgeControllerOptionsAnswer::ShareDefaultProfile);
}

void tst_edgestate::aFailureSaysOnlyWhatIsKnown(){
    QVERIFY(EdgeFailureShowsCode(static_cast<long>(0x80004005UL)));
    QVERIFY(EdgeFailureShowsCode(static_cast<long>(0x8007139FUL)));
    QVERIFY(!EdgeFailureShowsCode(0));
    QVERIFY(!EdgeFailureShowsCode(1));
    QVERIFY(EdgeFailureMayBeFolderClash(static_cast<long>(0x8007139FUL)));
    QVERIFY(!EdgeFailureMayBeFolderClash(static_cast<long>(0x80004005UL)));
    QVERIFY(!EdgeFailureMayBeFolderClash(static_cast<long>(0x8007139EUL)));
    QVERIFY(!EdgeFailureMayBeFolderClash(0));
}

void tst_edgestate::theHostingFallsBackInOneOrder(){
    QCOMPARE(EdgeChooseControllerCreation(true, true),
             EdgeControllerCreation::Composition);
    QCOMPARE(EdgeChooseControllerCreation(true, false),
             EdgeControllerCreation::WindowedWithOptions);
    QCOMPARE(EdgeChooseControllerCreation(false, true),
             EdgeControllerCreation::WindowedPlain);
    QCOMPARE(EdgeChooseControllerCreation(false, false),
             EdgeControllerCreation::WindowedPlain);
}

namespace {

    struct FakeController {
        ULONG m_Refs;
        int m_Closes;

        FakeController() : m_Refs(1), m_Closes(0) {}

        ULONG STDMETHODCALLTYPE AddRef(){ return ++m_Refs;}
        ULONG STDMETHODCALLTYPE Release(){ return --m_Refs;}
        HRESULT STDMETHODCALLTYPE Close(){ m_Closes++; return S_OK;}
    };
}

void tst_edgestate::aControllerNobodyTookIsClosedOnce(){
    FakeController controller;
    QCOMPARE(controller.m_Refs, ULONG(1));

    {
        EdgeUnadoptedControllerOf<FakeController> made(&controller);
        QVERIFY(made.IsHeld());
        QCOMPARE(made.Get(), &controller);
        QCOMPARE(controller.m_Closes, 0);
        QCOMPARE(controller.m_Refs, ULONG(2));
    }

    QCOMPARE(controller.m_Closes, 1);
    QCOMPARE(controller.m_Refs, ULONG(1));
}

void tst_edgestate::aControllerWhichWasTakenIsNotClosed(){
    FakeController controller;
    Microsoft::WRL::ComPtr<FakeController> adopted;
    {
        EdgeUnadoptedControllerOf<FakeController> made(&controller);
        adopted = made.Take();
        QCOMPARE(adopted.Get(), &controller);
        QVERIFY(!made.IsHeld());
        QVERIFY(!made.Take());
    }

    QCOMPARE(controller.m_Closes, 0);
    QVERIFY(adopted);
    QCOMPARE(controller.m_Refs, ULONG(2));
}

void tst_edgestate::theHolderIsNeitherCopiedNorMoved(){
    QVERIFY(!std::is_copy_constructible<EdgeUnadoptedControllerOf<FakeController>>::value);
    QVERIFY(!std::is_copy_assignable<EdgeUnadoptedControllerOf<FakeController>>::value);
    QVERIFY(!std::is_move_constructible<EdgeUnadoptedControllerOf<FakeController>>::value);
    QVERIFY(!std::is_move_assignable<EdgeUnadoptedControllerOf<FakeController>>::value);
}

using WarmController = EdgeWarmControllerOf<FakeController>;

void tst_edgestate::theWarmControllerHeldIsClosedOnceWhenStopped(){
    FakeController controller;
    WarmController warm;
    QVERIFY(warm.Begin());
    QVERIFY(warm.IsRequesting());
    {
        EdgeUnadoptedControllerOf<FakeController> made(&controller);
        QCOMPARE(warm.Arrived(made), WarmController::Window::Keep);
        QVERIFY(!made.IsHeld());
    }
    QVERIFY(warm.IsHeld());
    QCOMPARE(controller.m_Closes, 0);
    QVERIFY(!warm.Begin());

    QCOMPARE(warm.Stop(), WarmController::Window::Destroy);
    QCOMPARE(controller.m_Closes, 1);
    QCOMPARE(controller.m_Refs, ULONG(1));
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
    QCOMPARE(controller.m_Closes, 1);
}

void tst_edgestate::theWarmControllerStoppedWhileAskedIsClosedOnArrival(){
    FakeController controller;
    WarmController warm;
    QVERIFY(warm.Begin());
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
    {
        EdgeUnadoptedControllerOf<FakeController> made(&controller);
        QCOMPARE(warm.Arrived(made), WarmController::Window::Destroy);
        QVERIFY(made.IsHeld());
        QCOMPARE(controller.m_Closes, 0);
    }
    QCOMPARE(controller.m_Closes, 1);
    QVERIFY(!warm.IsHeld());
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
    QCOMPARE(controller.m_Closes, 1);
}

void tst_edgestate::theWarmControllerStoppedBeforeTheEnvironmentIsNeverAsked(){
    WarmController warm;
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
    QVERIFY(!warm.Begin());
    QVERIFY(!warm.IsRequesting());
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);
}

void tst_edgestate::theWarmControllerWhichFailsLetsTheWindowGoOnce(){
    WarmController warm;
    QVERIFY(warm.Begin());
    {
        EdgeUnadoptedControllerOf<FakeController> made(nullptr);
        QCOMPARE(warm.Arrived(made), WarmController::Window::Destroy);
    }
    QVERIFY(warm.IsStopped());
    QCOMPARE(warm.Stop(), WarmController::Window::Keep);

    WarmController refused;
    QVERIFY(refused.Begin());
    QCOMPARE(refused.RequestFailed(), WarmController::Window::Destroy);
    QVERIFY(!refused.IsRequesting());
    QCOMPARE(refused.Stop(), WarmController::Window::Keep);
    QVERIFY(!refused.Begin());
}

namespace {
    struct ReenteringController : FakeController {
        EdgeWarmControllerOf<ReenteringController> *m_Warm = nullptr;
        QList<int> m_Inner;
        HRESULT STDMETHODCALLTYPE Close(){
            m_Closes++;
            if(m_Warm) m_Inner << static_cast<int>(m_Warm->Stop());
            return S_OK;
        }
    };
}

void tst_edgestate::theWarmControllerStoppedFromInsideItsCloseKeepsTheWindow(){
    using Warm = EdgeWarmControllerOf<ReenteringController>;
    ReenteringController controller;
    Warm warm;
    controller.m_Warm = &warm;
    QVERIFY(warm.Begin());
    {
        EdgeUnadoptedControllerOf<ReenteringController> made(&controller);
        QCOMPARE(warm.Arrived(made), Warm::Window::Keep);
    }
    QCOMPARE(warm.Stop(), Warm::Window::Destroy);
    QCOMPARE(controller.m_Closes, 1);
    QCOMPARE(controller.m_Inner, QList<int>() << static_cast<int>(Warm::Window::Keep));
}

namespace {

    class FakeView : public QObject {};
}

void tst_edgestate::onlyTheAnswersWithSomethingToWaitForJoinTheList(){
    EdgeProfileCoordinatorOf<FakeView> profiles;
    FakeView first, second, third;
    const QString key = QStringLiteral("p|private");

    QCOMPARE(profiles.EnterPrivateProfile(key, &first),
             EdgePrivateWipeLedger::Effect::Wipe);
    QCOMPARE(profiles.WaitersFor(key), 1);

    QCOMPARE(profiles.EnterPrivateProfile(key, &second),
             EdgePrivateWipeLedger::Effect::Wait);
    QCOMPARE(profiles.WaitersFor(key), 2);

    profiles.SettlePrivateWipe(key, true);
    QCOMPARE(profiles.EnterPrivateProfile(key, &third),
             EdgePrivateWipeLedger::Effect::Proceed);
    QCOMPARE(profiles.WaitersFor(key), 0);
}

void tst_edgestate::aProfileWhichCouldNotBeEmptiedKeepsNobodyWaiting(){
    EdgeProfileCoordinatorOf<FakeView> profiles;
    FakeView first, second;
    const QString key = QStringLiteral("p|private");

    profiles.EnterPrivateProfile(key, &first);
    profiles.SettlePrivateWipe(key, false);

    QCOMPARE(profiles.EnterPrivateProfile(key, &second),
             EdgePrivateWipeLedger::Effect::Fail);
    QCOMPARE(profiles.WaitersFor(key), 0);
    QVERIFY(!profiles.IsPrivateProfileClean(key));
}

void tst_edgestate::aSettlementEmptiesTheListBeforeItHandsItOver(){
    EdgeProfileCoordinatorOf<FakeView> profiles;
    FakeView first, second;
    const QString key = QStringLiteral("p|private");
    profiles.EnterPrivateProfile(key, &first);
    profiles.EnterPrivateProfile(key, &second);

    const QList<QPointer<FakeView>> waiters = profiles.SettlePrivateWipe(key, true);
    QCOMPARE(waiters.length(), 2);
    QCOMPARE(profiles.WaitersFor(key), 0);
    QVERIFY(profiles.IsPrivateProfileClean(key));

    QCOMPARE(profiles.SettlePrivateWipe(key, true).length(), 0);
}

void tst_edgestate::aViewWhichGaveEverythingBackIsOffEveryList(){
    EdgeProfileCoordinatorOf<FakeView> profiles;
    FakeView staying, going;
    const QString key = QStringLiteral("p|private");

    profiles.Opened(&staying);
    profiles.Opened(&going);
    QCOMPARE(profiles.LiveViews().length(), 2);

    profiles.EnterPrivateProfile(key, &staying);
    profiles.EnterPrivateProfile(key, &going);
    QCOMPARE(profiles.WaitersFor(key), 2);

    profiles.Closed(&going);
    QCOMPARE(profiles.LiveViews(), QList<FakeView*>() << &staying);
    QCOMPARE(profiles.WaitersFor(key), 1);

    profiles.Closed(&going);
    QCOMPARE(profiles.LiveViews().length(), 1);
    QCOMPARE(profiles.WaitersFor(key), 1);

    const QList<QPointer<FakeView>> waiters = profiles.SettlePrivateWipe(key, true);
    QCOMPARE(waiters.length(), 1);
    QCOMPARE(waiters.first().data(), &staying);
}

void tst_edgestate::aWaiterWhoseObjectWentIsSweptWithTheNextRetirement(){
    EdgeProfileCoordinatorOf<FakeView> profiles;
    FakeView staying;
    const QString key = QStringLiteral("p|private");

    {
        FakeView going;
        profiles.EnterPrivateProfile(key, &going);
        profiles.EnterPrivateProfile(key, &staying);
        QCOMPARE(profiles.WaitersFor(key), 2);
    }
    QCOMPARE(profiles.WaitersFor(key), 2);

    profiles.Closed(&staying);
    QCOMPARE(profiles.WaitersFor(key), 0);
}

void tst_edgestate::theFirstViewOfAProfileBringsItToTheTable(){
    EdgePermissionSyncLedger l;
    const QString key = QStringLiteral("space1");
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Start);
    QVERIFY(l.IsRunning(key));
    QVERIFY(!l.IsSynced(key));
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Wait);

    QCOMPARE(l.Finished(key, l.Run(key)), EdgePermissionSyncLedger::Settle::Done);
    QVERIFY(l.IsSynced(key));
    QVERIFY(!l.IsRunning(key));
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Proceed);
}

void tst_edgestate::aChangeDuringARunIsOneMoreRunAfterIt(){
    EdgePermissionSyncLedger l;
    const QString key = QStringLiteral("space1");
    l.Enter(key);
    const int first = l.Run(key);

    QVERIFY(l.TableChanged(QSet<QString>() << key).isEmpty());
    QVERIFY(l.TableChanged(QSet<QString>() << key).isEmpty());

    QCOMPARE(l.Finished(key, first), EdgePermissionSyncLedger::Settle::Again);
    const int second = l.Run(key);
    QVERIFY(second != first);
    QVERIFY(!l.IsSynced(key));
    QCOMPARE(l.Finished(key, first), EdgePermissionSyncLedger::Settle::Stale);

    QCOMPARE(l.Finished(key, second), EdgePermissionSyncLedger::Settle::Done);
    QVERIFY(l.IsSynced(key));
}

void tst_edgestate::aChangeAfterTheFirstRunStartsAnotherAndKeepsPagesOpen(){
    EdgePermissionSyncLedger l;
    const QString key = QStringLiteral("space1");
    const QString other = QStringLiteral("space2");
    l.Enter(key);
    l.Finished(key, l.Run(key));

    QCOMPARE(l.TableChanged(QSet<QString>() << key << other), QStringList() << key);
    QVERIFY(l.IsRunning(key));
    QVERIFY(l.IsSynced(key));
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Proceed);
    QVERIFY(!l.IsRunning(other));
    QCOMPARE(l.Enter(other), EdgePermissionSyncLedger::Effect::Start);
}

void tst_edgestate::aProfileWithNoViewIsForgottenAndStartsAgain(){
    EdgePermissionSyncLedger l;
    const QString key = QStringLiteral("space1");
    l.Enter(key);
    l.Finished(key, l.Run(key));

    QVERIFY(l.TableChanged(QSet<QString>()).isEmpty());
    QVERIFY(!l.IsSynced(key));
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Start);
}

void tst_edgestate::aProfileForgottenDuringARunKeepsItUntilItEnds(){
    EdgePermissionSyncLedger l;
    const QString key = QStringLiteral("space1");
    l.Enter(key);
    const int first = l.Run(key);

    l.Forget(key);
    QVERIFY(l.IsRunning(key));
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Wait);
    QCOMPARE(l.Run(key), first);
    QCOMPARE(l.Finished(key, first), EdgePermissionSyncLedger::Settle::Again);
    QVERIFY(!l.IsSynced(key));
    QCOMPARE(l.Finished(key, l.Run(key)), EdgePermissionSyncLedger::Settle::Done);
    QVERIFY(l.IsSynced(key));

    l.TableChanged(QSet<QString>() << key);
    const int third = l.Run(key);
    l.Forget(key);
    QCOMPARE(l.Finished(key, third), EdgePermissionSyncLedger::Settle::Stale);
    QVERIFY(!l.IsRunning(key));
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Start);

    l.TableChanged(QSet<QString>());
    QVERIFY(l.IsRunning(key));
    QCOMPARE(l.Finished(key, l.Run(key)), EdgePermissionSyncLedger::Settle::Stale);
    QCOMPARE(l.Enter(key), EdgePermissionSyncLedger::Effect::Start);
}

void tst_edgestate::theViewsWaitingForThePermissionsAreHandedOverOnce(){
    EdgeProfileCoordinatorOf<FakeView> profiles;
    FakeView first, second, going;
    const QString key = QStringLiteral("p");

    QCOMPARE(profiles.EnterPermissionSync(key, &first), EdgePermissionSyncLedger::Effect::Start);
    QCOMPARE(profiles.EnterPermissionSync(key, &second), EdgePermissionSyncLedger::Effect::Wait);
    QCOMPARE(profiles.EnterPermissionSync(key, &going), EdgePermissionSyncLedger::Effect::Wait);
    profiles.Closed(&going);

    profiles.Permissions().TableChanged(QSet<QString>() << key);
    QList<QPointer<FakeView>> waiters;
    QCOMPARE(profiles.SettlePermissionSync(key, profiles.Permissions().Run(key), &waiters),
             EdgePermissionSyncLedger::Settle::Again);
    QVERIFY(waiters.isEmpty());
    QVERIFY(!profiles.IsPermissionSynced(key));

    QCOMPARE(profiles.SettlePermissionSync(key, profiles.Permissions().Run(key), &waiters),
             EdgePermissionSyncLedger::Settle::Done);
    QCOMPARE(waiters.length(), 2);
    QVERIFY(profiles.IsPermissionSynced(key));

    waiters.clear();
    profiles.Permissions().TableChanged(QSet<QString>() << key);
    QCOMPARE(profiles.SettlePermissionSync(key, profiles.Permissions().Run(key), &waiters),
             EdgePermissionSyncLedger::Settle::Done);
    QVERIFY(waiters.isEmpty());
    FakeView late;
    QCOMPARE(profiles.EnterPermissionSync(key, &late), EdgePermissionSyncLedger::Effect::Proceed);
}

void tst_edgestate::everyFailureOfARunSaysWhereItWas(){
    const QString profile = EdgeSourceTextOf(QStringLiteral("edgewebviewprofile.cpp"));
    QVERIFY2(!profile.isEmpty(), "edgewebviewprofile.cpp was not read; check VANILLA_SOURCE_DIR");
    const int run = profile.indexOf(QStringLiteral("void EdgeWebView::RunPermissionSync("));
    const int runEnd = profile.indexOf(QStringLiteral("\n}"), run);
    QVERIFY2(run >= 0 && runEnd > run, "'RunPermissionSync' has gone");
    const QString body = profile.mid(run, runEnd - run);

    const QStringList failures = QStringList()
        << QStringLiteral("SettlePermissionSync(key, run, false);")
        << QStringLiteral("answered(false);")
        << QStringLiteral("answered(SUCCEEDED(result));");
    int from = 0, found = 0;
    for(;;){
        int at = -1, length = 0;
        for(const QString &failure : failures){
            const int next = body.indexOf(failure, from);
            if(next >= 0 && (at < 0 || next < at)){ at = next; length = failure.length();}
        }
        if(at < 0) break;
        const QString before = body.mid(from, at - from);
        const bool write = body.mid(at, length).startsWith(QStringLiteral("answered("));
        QVERIFY2(before.contains(write ? QStringLiteral("WarnPermissionNotWritten(key, change, ")
                                       : QStringLiteral("qWarning()")),
                 qPrintable(QStringLiteral("a failure of the run says nothing of itself: ") + body.mid(at, length)));
        from = at + length;
        ++found;
    }
    QCOMPARE(found, 5);
    QVERIFY2(body.contains(QStringLiteral("if(!complete) qWarning()")), "a store read only in part says nothing");
}

void tst_edgestate::aControllerArrivingAfterTheViewIsGoneIsClosedOnce(){
    FakeController controller;
    bool adopted = false;
    bool failed = false;

    QPointer<FakeView> view;
    {
        FakeView v;
        view = &v;
    }
    QVERIFY(view.isNull());

    EdgeSettleControllerArrival
        (view, true, &controller,
         [&](EdgeUnadoptedControllerOf<FakeController>&){ adopted = true;},
         [&](){ failed = true;});

    QVERIFY(!adopted);
    QVERIFY(!failed);
    QCOMPARE(controller.m_Closes, 1);
    QCOMPARE(controller.m_Refs, ULONG(1));
}

void tst_edgestate::aFailureArrivingAfterTheViewIsGoneTouchesNothing(){
    bool failed = false;

    QPointer<FakeView> view;
    {
        FakeView v;
        view = &v;
    }

    EdgeSettleControllerArrival
        (view, false, static_cast<FakeController*>(nullptr),
         [&](EdgeUnadoptedControllerOf<FakeController>&){},
         [&](){ failed = true;});

    QVERIFY(!failed);
}

void tst_edgestate::aSuccessWithNothingAfterTheViewIsGoneTouchesNothing(){
    bool adopted = false;
    bool failed = false;

    QPointer<FakeView> view;
    {
        FakeView v;
        view = &v;
    }

    EdgeSettleControllerArrival
        (view, true, static_cast<FakeController*>(nullptr),
         [&](EdgeUnadoptedControllerOf<FakeController>&){ adopted = true;},
         [&](){ failed = true;});

    QVERIFY(!adopted);
    QVERIFY(!failed);
}

void tst_edgestate::aControllerArrivingForALiveViewIsHandedOver(){
    FakeController controller;
    FakeView v;
    QPointer<FakeView> view(&v);
    bool failed = false;
    Microsoft::WRL::ComPtr<FakeController> kept;

    EdgeSettleControllerArrival
        (view, true, &controller,
         [&](EdgeUnadoptedControllerOf<FakeController> &made){
        QVERIFY(made.IsHeld());
        kept = made.Take();
    },
         [&](){ failed = true;});

    QVERIFY(!failed);
    QVERIFY(kept);
    QCOMPARE(controller.m_Closes, 0);
}

void tst_edgestate::aFailureArrivingForALiveViewIsReportedOnce(){
    FakeView v;
    QPointer<FakeView> view(&v);
    bool adopted = false;
    int failures = 0;

    EdgeSettleControllerArrival
        (view, false, static_cast<FakeController*>(nullptr),
         [&](EdgeUnadoptedControllerOf<FakeController>&){ adopted = true;},
         [&](){ ++failures;});

    QVERIFY(!adopted);
    QCOMPARE(failures, 1);
}

void tst_edgestate::aSuccessWhichCarriesNoControllerIsAFailure(){
    FakeView v;
    QPointer<FakeView> view(&v);
    bool adopted = false;
    int failures = 0;

    EdgeSettleControllerArrival
        (view, true, static_cast<FakeController*>(nullptr),
         [&](EdgeUnadoptedControllerOf<FakeController>&){ adopted = true;},
         [&](){ ++failures;});

    QVERIFY(!adopted);
    QCOMPARE(failures, 1);
}

void tst_edgestate::whatTheBackendSaysAboutACookieIsCarriedOver(){
    const QNetworkCookie made =
        EdgeCookieFromParts(QStringLiteral("sid"), QStringLiteral("abc"),
                            QStringLiteral(".example.com"), QStringLiteral("/dir"),
                            1000000000.0, true, true);

    QCOMPARE(made.name(), QByteArrayLiteral("sid"));
    QCOMPARE(made.value(), QByteArrayLiteral("abc"));
    QCOMPARE(made.domain(), QStringLiteral(".example.com"));
    QCOMPARE(made.path(), QStringLiteral("/dir"));
    QVERIFY(made.isHttpOnly());
    QVERIFY(made.isSecure());

    QVERIFY(!made.isSessionCookie());
    QCOMPARE(made.expirationDate(), QDateTime::fromSecsSinceEpoch(1000000000));

    const QNetworkCookie plain =
        EdgeCookieFromParts(QStringLiteral("sid"), QStringLiteral("abc"),
                            QStringLiteral(".example.com"), QStringLiteral("/"),
                            1000000000.0, false, false);
    QVERIFY(!plain.isHttpOnly());
    QVERIFY(!plain.isSecure());
}

void tst_edgestate::anExpiryWhichIsNotOneLeavesASessionCookie(){
    for(const double expires : {-1.0, 0.0}){
        const QNetworkCookie made =
            EdgeCookieFromParts(QStringLiteral("sid"), QStringLiteral("abc"),
                                QStringLiteral("example.com"), QStringLiteral("/"),
                                expires, false, false);
        QVERIFY2(made.isSessionCookie(), QByteArray::number(expires));
    }
}

void tst_edgestate::aPathTheBackendDidNotGiveIsNotAPath(){
    const QNetworkCookie made =
        EdgeCookieFromParts(QStringLiteral("sid"), QStringLiteral("abc"),
                            QStringLiteral("example.com"), QString(),
                            -1.0, false, false);
    QVERIFY(made.path().isEmpty());
    QCOMPARE(made.domain(), QStringLiteral("example.com"));
}

void tst_edgestate::aDownloadInProgressIsNotOver(){
    EdgeDownloadCell cell;
    QCOMPARE(cell.ReportedState(), int(EdgeDownloadCell::ReportedInProgress));
    QCOMPARE(cell.ReportedReason(), int(EdgeDownloadCell::ReasonNone));
    QVERIFY(!cell.IsTerminal());

    cell.SetState(EdgeDownloadCell::Backend::InProgress, false);
    QVERIFY(!cell.IsTerminal());
}

void tst_edgestate::aCompletedDownloadIsOver(){
    EdgeDownloadCell cell;
    cell.SetState(EdgeDownloadCell::Backend::Completed, false);
    QCOMPARE(cell.ReportedState(), int(EdgeDownloadCell::ReportedCompleted));
    QCOMPARE(cell.ReportedReason(), int(EdgeDownloadCell::ReasonNone));
    QVERIFY(cell.IsTerminal());
}

void tst_edgestate::anInterruptionWorthResumingIsNotOverAndAsksForIt(){
    EdgeDownloadCell cell;
    cell.SetState(EdgeDownloadCell::Backend::Interrupted, true);

    QCOMPARE(cell.ReportedState(), int(EdgeDownloadCell::ReportedInterrupted));
    QCOMPARE(cell.ReportedReason(), int(EdgeDownloadCell::ReasonNetworkFailed));
    QVERIFY(cell.MayResume());
    QVERIFY(!cell.IsTerminal());
}

void tst_edgestate::anInterruptionNothingCanResumeIsOver(){
    EdgeDownloadCell cell;
    cell.SetState(EdgeDownloadCell::Backend::Interrupted, false);

    QCOMPARE(cell.ReportedState(), int(EdgeDownloadCell::ReportedInterrupted));
    QCOMPARE(cell.ReportedReason(), int(EdgeDownloadCell::ReasonNone));
    QVERIFY(!cell.MayResume());
    QVERIFY(cell.IsTerminal());
}

void tst_edgestate::anInterruptionAfterTheOneAttemptIsOver(){
    EdgeDownloadCell cell;
    cell.SetState(EdgeDownloadCell::Backend::Interrupted, true);
    QVERIFY(cell.MayResume());

    cell.MarkResumeAttempted();

    cell.SetState(EdgeDownloadCell::Backend::Interrupted, true);
    QVERIFY(!cell.MayResume());
    QCOMPARE(cell.ReportedReason(), int(EdgeDownloadCell::ReasonNone));
    QVERIFY(cell.IsTerminal());
}

void tst_edgestate::aTotalWhichIsNotALengthIsNoLength(){
    EdgeDownloadCell cell;

    cell.SetProgress(1024, 0);
    QCOMPARE(cell.TotalBytes(), qint64(-1));
    cell.SetProgress(1024, -1);
    QCOMPARE(cell.TotalBytes(), qint64(-1));

    cell.SetProgress(1024, 4096);
    QCOMPARE(cell.ReceivedBytes(), qint64(1024));
    QCOMPARE(cell.TotalBytes(), qint64(4096));

    cell.SetProgress(-1, 4096);
    QCOMPARE(cell.ReceivedBytes(), qint64(0));
}

void tst_edgestate::whatTheCallbackWroteBeforeTheRowExistedIsStillThere(){
    EdgeDownloadCell cell;

    cell.SetProgress(4096, 4096);
    cell.SetState(EdgeDownloadCell::Backend::Completed, false);

    QCOMPARE(cell.ReceivedBytes(), qint64(4096));
    QCOMPARE(cell.TotalBytes(), qint64(4096));
    QCOMPARE(cell.ReportedState(), int(EdgeDownloadCell::ReportedCompleted));
    QVERIFY(cell.IsTerminal());
}

void tst_edgestate::theCellIsMadeBeforeTheRegistrationWhichWritesToIt(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int cell = source.indexOf(QStringLiteral("make_shared<EdgeDownloadCell>"));
    const int wired = source.indexOf(QStringLiteral("make_shared<QPointer<EdgeDownloadAdapter>>"));
    const int registration = source.indexOf(QStringLiteral("add_StateChanged"));
    QVERIFY(cell != -1);
    QVERIFY(wired != -1);
    QVERIFY(registration != -1);

    QVERIFY(cell < registration);
    QVERIFY(wired < registration);
}

void tst_edgestate::aDownloadClaimsItsNavigationBeforeTheQuestion(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int handler = source.indexOf(QStringLiteral("add_DownloadStarting"));
    const int claim = source.indexOf(QStringLiteral("m_Aborts.DownloadStarted("));
    QVERIFY(handler != -1);
    QVERIFY(claim != -1);
    QCOMPARE(source.count(QStringLiteral("m_Aborts.DownloadStarted(")), 1);
    const int deferral = source.indexOf(QStringLiteral("GetDeferral"), handler);
    const int wiredUnasked = source.indexOf(QStringLiteral("WireDownload(operation.Get()"), handler);
    QVERIFY(deferral != -1);
    QVERIFY(wiredUnasked != -1);
    QVERIFY(handler < claim);
    QVERIFY(claim < wiredUnasked);
    QVERIFY(claim < deferral);
}

void tst_edgestate::aDownloadOnlyTabIsLeftOutOfTheSavesWhileItIsAsked(){
    const QString handlers =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!handlers.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");
    const int placed = handlers.indexOf(QStringLiteral("m_Impl->m_Downloads.AskPlaced();"));
    const int leave = handlers.indexOf(QStringLiteral("if(m_Impl->m_History.IsEmpty()) LeaveOutOfSaves();"));
    const int push = handlers.indexOf(QStringLiteral("DownloadAsks().Push"));
    QVERIFY(placed != -1);
    QVERIFY(leave != -1);
    QVERIFY(placed < leave && leave < push);
    const int back = handlers.indexOf(QStringLiteral(
        "if(alive && !Application::IsQuitting() && !alive->m_Impl->m_Downloads.Asking())\n"
        "                     alive->PutBackIntoSaves();"));
    const int complete = handlers.indexOf(QStringLiteral("deferral->Complete();"), push);
    QVERIFY(back != -1);
    QVERIFY(complete != -1);
    QVERIFY(push < back && back < complete);
    QCOMPARE(handlers.count(QStringLiteral("PutBackIntoSaves()")), 2);
    const int keep = handlers.indexOf(QStringLiteral("bool EdgeWebView::KeepForDownloads()"));
    const int kept = handlers.indexOf(QStringLiteral("m_Impl->m_KeptAfterRelease = true;"), keep);
    const int keepBack = handlers.indexOf(QStringLiteral("PutBackIntoSaves();"), kept);
    const int orphaned = handlers.indexOf(QStringLiteral("View::Orphan();"), kept);
    QVERIFY(keep != -1 && kept != -1 && keepBack != -1 && orphaned != -1);
    QVERIFY(keepBack < orphaned);

    const QString view = EdgeCodeTextOf(QStringLiteral("edgewebview.cpp"));
    QVERIFY2(!view.isEmpty(), "edgewebview.cpp was not read");
    QVERIFY(view.contains(QStringLiteral("if(!Application::IsQuitting()) PutBackIntoSaves();")));
    const int save = view.indexOf(QStringLiteral("bool EdgeWebView::SaveHistory()"));
    const int restore = view.indexOf(QStringLiteral("bool EdgeWebView::RestoreHistory()"));
    const int afterVisit = view.indexOf(QStringLiteral("if(!m_Impl->m_History.IsEmpty()) PutBackIntoSaves();"));
    QVERIFY(save != -1 && restore != -1);
    QVERIFY(save < afterVisit && afterVisit < restore);
    const int firstReturn = view.indexOf(QStringLiteral("return false;"), save);
    QVERIFY(firstReturn != -1);
    QVERIFY(afterVisit < firstReturn);
    int at = 0;
    int visits = 0;
    while((at = handlers.indexOf(QStringLiteral("m_History.Visit("), at)) != -1){
        const int next = handlers.indexOf(QStringLiteral("SaveHistory();"), at);
        QVERIFY(next != -1);
        QVERIFY2(next - at < 120, "a Visit without the save right after it");
        at = next;
        visits++;
    }
    QVERIFY(visits >= 2);
}

void tst_edgestate::noRowIsDrawnForADownloadNobodyCanHearTheEndOf(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int failed = source.indexOf(QStringLiteral("if(FAILED(hr))"));
    const int untracked = source.indexOf(QStringLiteral("m_Downloads.Untracked()"));
    const int adapter = source.indexOf(QStringLiteral("new EdgeDownloadAdapter"));
    const int item = source.indexOf(QStringLiteral("new DownloadItem"));
    QVERIFY(failed != -1);
    QVERIFY(untracked != -1);
    QVERIFY(adapter != -1);
    QVERIFY(item != -1);

    QVERIFY(failed < untracked);
    QVERIFY(untracked < adapter);
    QVERIFY(adapter < item);

    const int returns = source.indexOf(QStringLiteral("return S_OK;"), untracked);
    QVERIFY(returns != -1);
    QVERIFY(returns < adapter);
}

void tst_edgestate::theRowIsToldTheWholeCellBeforeTheTabIsTakenOut(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int item = source.indexOf(QStringLiteral("new DownloadItem"));
    const int registered = source.indexOf(QStringLiteral("item->Record("));
    const int snapshot = source.indexOf(QStringLiteral("terminalBeforeReplay = cell->IsTerminal()"));
    const int replay = source.indexOf(QStringLiteral("adapter->Replay()"));
    const int decision = source.indexOf(QStringLiteral("terminalBeforeReplay"), replay);
    const int extract = source.indexOf(QStringLiteral("ExtractDownloadCarrier"));
    QVERIFY(item != -1);
    QVERIFY(registered != -1);
    QVERIFY(snapshot != -1);
    QVERIFY(replay != -1);
    QVERIFY(decision != -1);
    QVERIFY(extract != -1);

    QVERIFY(item < registered);
    QVERIFY(registered < snapshot);

    QVERIFY(snapshot < replay);
    QVERIFY(replay < decision);
    QVERIFY(decision < extract);
}

void tst_edgestate::aCarrierIsAskedAgainWhetherItMayGoOnceTheListHasIt(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int added = source.indexOf(QStringLiteral("Add(held)"));
    QVERIFY(added != -1);
    const int asked = source.indexOf(QStringLiteral("m_Downloads.MayClose()"), added);
    QVERIFY(asked != -1);
    const int released = source.indexOf(QStringLiteral("ReleaseLater(held)"), asked);
    QVERIFY(released != -1);

}

void tst_edgestate::noCarrierIsLetGoOfFromInsideTheCallback(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    static const QRegularExpression opens
        (QStringLiteral("^void EdgeDownloadCarriers::ReleaseLater\\s*\\([^)]*\\)\\s*\\{"),
         QRegularExpression::MultilineOption);
    const QRegularExpressionMatch entered = opens.match(source);
    QVERIFY(entered.hasMatch());

    int depth = 0, ends = entered.capturedEnd() - 1;
    for(; ends < source.length(); ends++){
        if(source.at(ends) == QLatin1Char('{')) depth++;
        else if(source.at(ends) == QLatin1Char('}')){
            depth--;
            if(!depth) break;
        }
    }
    const QString body = source.mid(entered.capturedStart(), ends - entered.capturedStart());

    QVERIFY(body.contains(QStringLiteral("WhenCallsAreDone")));
    QVERIFY2(!body.contains(QStringLiteral("singleShot")),
             "a release with a timer of its own is a release the pump can run");
    const int contains = body.indexOf(QStringLiteral("Contains(view.get())"));
    const int mayclose = body.indexOf(QStringLiteral("MayClose()"));
    const int removed = body.indexOf(QStringLiteral("m_Carriers.removeAll(view)"));
    QVERIFY(contains != -1);
    QVERIFY(mayclose != -1);
    QVERIFY(removed != -1);
    QVERIFY(contains < removed);
    QVERIFY(mayclose < removed);
}

void tst_edgestate::aCarrierShowsNoDocument(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int registration = source.indexOf(QStringLiteral("add_NavigationStarting"));
    QVERIFY(registration != -1);
    const int guard =
        source.indexOf(QStringLiteral("EdgeDownloadCarriers::Instance()->Contains(this)"),
                       registration);
    QVERIFY(guard != -1);
    const int cancelled = source.indexOf(QStringLiteral("put_Cancel(TRUE)"), guard);
    QVERIFY(cancelled != -1);

    QVERIFY(cancelled - guard < 200);
}

void tst_edgestate::whatAnEventMeantIsDecidedWhenItArrives(){
    EdgeDownloadCell cell;

    const EdgeDownloadReport progress =
        cell.Arrive(EdgeDownloadCell::Backend::InProgress, false);
    QCOMPARE(progress.state, int(EdgeDownloadCell::ReportedInProgress));
    QVERIFY(!progress.terminal);

    const EdgeDownloadReport done =
        cell.Arrive(EdgeDownloadCell::Backend::Completed, false);
    QCOMPARE(done.state, int(EdgeDownloadCell::ReportedCompleted));
    QCOMPARE(done.reason, int(EdgeDownloadCell::ReasonNone));
    QVERIFY(done.terminal);
}

void tst_edgestate::askingForAResumeDoesNotTurnThatEventIntoAnEnding(){
    EdgeDownloadCell cell;

    const EdgeDownloadReport report =
        cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);
    QCOMPARE(report.state, int(EdgeDownloadCell::ReportedInterrupted));
    QCOMPARE(report.reason, int(EdgeDownloadCell::ReasonNetworkFailed));
    QVERIFY(report.mayResume);
    QVERIFY(!report.terminal);

    cell.MarkResumeAttempted();

    QVERIFY(cell.IsTerminal());
    QVERIFY(!report.terminal);
}

void tst_edgestate::theInterruptionAfterAResumeIsAnEnding(){
    EdgeDownloadCell cell;
    cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);
    cell.MarkResumeAttempted();

    const EdgeDownloadReport running =
        cell.Arrive(EdgeDownloadCell::Backend::InProgress, false);
    QVERIFY(!running.terminal);

    const EdgeDownloadReport again =
        cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);
    QCOMPARE(again.reason, int(EdgeDownloadCell::ReasonNone));
    QVERIFY(!again.mayResume);
    QVERIFY(again.terminal);
}

void tst_edgestate::anInterruptionArrivingFromInsideResumeIsAnEnding(){
    EdgeDownloadCell cell;
    cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);

    cell.MarkResumeAttempted();
    const EdgeDownloadReport inside =
        cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);

    QVERIFY(inside.terminal);
    QCOMPARE(inside.reason, int(EdgeDownloadCell::ReasonNone));
}

void tst_edgestate::progressArrivingAfterAResumeIsNotAnEnding(){
    EdgeDownloadCell cell;
    cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);
    cell.MarkResumeAttempted();

    const EdgeDownloadReport running =
        cell.Arrive(EdgeDownloadCell::Backend::InProgress, false);
    QCOMPARE(running.state, int(EdgeDownloadCell::ReportedInProgress));
    QVERIFY(!running.terminal);
    QVERIFY(!cell.IsTerminal());

    const EdgeDownloadReport done =
        cell.Arrive(EdgeDownloadCell::Backend::Completed, false);
    QVERIFY(done.terminal);
}

void tst_edgestate::aResumeWhichWasRefusedIsAnEnding(){
    EdgeDownloadCell cell;
    const EdgeDownloadReport report =
        cell.Arrive(EdgeDownloadCell::Backend::Interrupted, true);
    QVERIFY(!report.terminal);

    cell.FailResume();

    QVERIFY(cell.ResumeAttempted());
    QVERIFY(!cell.MayResume());
    QCOMPARE(cell.ReportedState(), int(EdgeDownloadCell::ReportedInterrupted));
    QCOMPARE(cell.ReportedReason(), int(EdgeDownloadCell::ReasonNone));
    QVERIFY(cell.IsTerminal());
}

void tst_edgestate::aCallIntoTheBackendHoldsEverythingWhereItIs(){
    EdgeBackendCallLedger ledger;
    QVERIFY(ledger.MayRelease());
    QCOMPARE(ledger.InFlight(), 0);

    {
        EdgeBackendCall call(ledger);
        QCOMPARE(ledger.InFlight(), 1);
        QVERIFY(!ledger.MayRelease());
    }

    QCOMPARE(ledger.InFlight(), 0);
    QVERIFY(ledger.MayRelease());
}

void tst_edgestate::aNestedDispatchDuringThatCallIsToldToWait(){
    EdgeBackendCallLedger ledger;
    QList<bool> answers;

    {
        EdgeBackendCall call(ledger);

        QTimer::singleShot(0, [&ledger, &answers](){
            answers << ledger.MayRelease();
        });
        QCoreApplication::processEvents();

        QCOMPARE(answers.length(), 1);
        QVERIFY2(!answers.first(), "released from inside the backend call");
    }

    QTimer::singleShot(0, [&ledger, &answers](){
        answers << ledger.MayRelease();
    });
    QCoreApplication::processEvents();

    QCOMPARE(answers.length(), 2);
    QVERIFY(answers.last());
}

void tst_edgestate::callsWithinCallsAreCountedApart(){
    EdgeBackendCallLedger ledger;

    EdgeBackendCall *outer = new EdgeBackendCall(ledger);
    EdgeBackendCall *inner = new EdgeBackendCall(ledger);
    QCOMPARE(ledger.InFlight(), 2);

    delete inner;
    QCOMPARE(ledger.InFlight(), 1);
    QVERIFY2(!ledger.MayRelease(), "released while the outer call is still running");

    delete outer;
    QVERIFY(ledger.MayRelease());

    ledger.Leave();
    QCOMPARE(ledger.InFlight(), 0);
    ledger.Enter();
    QVERIFY(!ledger.MayRelease());
}

void tst_edgestate::nothingQueuedRunsWhileACallIsOnTheStack(){
    EdgeReleaseQueue queue;
    QObject context;
    int ran = 0;

    {
        EdgeBackendCall call(queue.Calls());
        queue.WhenCallsAreDone(&context, &context, [&ran](){ ran++;});

        QCoreApplication::processEvents();
        QCOMPARE(ran, 0);
        QCoreApplication::processEvents();
        QCOMPARE(ran, 0);
        QCOMPARE(queue.Pending(), 1);
    }

    QCoreApplication::processEvents();
    QCOMPARE(ran, 1);
    QCOMPARE(queue.Pending(), 0);
}

void tst_edgestate::everythingQueuedRunsOnTheOneTurnAfterwards(){
    EdgeReleaseQueue queue;
    QObject context;
    QStringList order;

    {
        EdgeBackendCall call(queue.Calls());
        queue.WhenCallsAreDone(&context, &context, [&order](){ order << QStringLiteral("operation");});
        queue.WhenCallsAreDone(&context, &context, [&order](){ order << QStringLiteral("adapter");});
        queue.WhenCallsAreDone(&context, &context, [&order](){ order << QStringLiteral("carrier");});
        QCOMPARE(queue.Pending(), 3);
        QCoreApplication::processEvents();
        QVERIFY(order.isEmpty());
    }

    QCoreApplication::processEvents();
    QCOMPARE(order, QStringList()
             << QStringLiteral("operation")
             << QStringLiteral("adapter")
             << QStringLiteral("carrier"));
}

void tst_edgestate::manyRequestsDuringACallAreOneTimer(){
    EdgeReleaseQueue queue;
    QObject context;
    int ran = 0;

    {
        EdgeBackendCall call(queue.Calls());
        for(int i = 0; i < 8; i++)
            queue.WhenCallsAreDone(&context, &context, [&ran](){ ran++;});

        QVERIFY(queue.DrainScheduled());
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        QVERIFY(queue.DrainScheduled());
        QCOMPARE(queue.Pending(), 8);
        QCOMPARE(ran, 0);
        QVERIFY2(queue.DrainAttempts() <= 4,
                 qPrintable(QStringLiteral("timers fired: %1 for 8 requests")
                            .arg(queue.DrainAttempts())));
    }

    QCoreApplication::processEvents();
    QCOMPARE(ran, 8);
    QVERIFY(!queue.DrainScheduled());
    QVERIFY(queue.DrainAttempts() <= 5);
}

void tst_edgestate::anActionWhoseObjectWentIsDropped(){
    EdgeReleaseQueue queue;
    QObject timerContext;
    QObject *actionContext = new QObject();
    int ran = 0;

    queue.WhenCallsAreDone(&timerContext, actionContext, [&ran](){ ran++;});
    delete actionContext;

    QCoreApplication::processEvents();
    QCOMPARE(ran, 0);
    QCOMPARE(queue.Pending(), 0);
}

void tst_edgestate::anActionWhichPumpsDoesNotStartASecondDrain(){
    EdgeReleaseQueue queue;
    QObject context;
    QStringList order;
    bool insideFirst = false;
    bool secondRanInsideFirst = false;

    queue.WhenCallsAreDone(&context, &context, [&](){
        order << QStringLiteral("first");
        QVERIFY(queue.Draining());

        queue.WhenCallsAreDone(&context, &context, [&order](){
            order << QStringLiteral("third");
        });

        insideFirst = true;
        QCoreApplication::processEvents();
        insideFirst = false;
    });
    queue.WhenCallsAreDone(&context, &context, [&](){
        order << QStringLiteral("second");
        if(insideFirst) secondRanInsideFirst = true;
    });

    QCoreApplication::processEvents();
    QCoreApplication::processEvents();

    QCOMPARE(order, QStringList()
             << QStringLiteral("first")
             << QStringLiteral("second")
             << QStringLiteral("third"));
    QVERIFY2(!secondRanInsideFirst, "a drain ran inside a drain");
    QVERIFY(!queue.Draining());
}

void tst_edgestate::anActionMayQueueAnotherOne(){
    EdgeReleaseQueue queue;
    QObject context;
    QStringList order;

    queue.WhenCallsAreDone(&context, &context, [&](){
        order << QStringLiteral("first");
        queue.WhenCallsAreDone(&context, &context, [&order](){
            order << QStringLiteral("second");
        });
    });

    QCoreApplication::processEvents();
    QCOMPARE(order, QStringList() << QStringLiteral("first") << QStringLiteral("second"));
    QCOMPARE(queue.Pending(), 0);
    QCOMPARE(queue.DrainAttempts(), 1);
}

namespace {

    const quint64 A = 11;
    const quint64 B = 22;
    const qint64 T0 = 1000000;

    QString Address(){ return QStringLiteral("https://example.com/thing.zip");}

    EdgeAbortLatch::Verdict Ends(EdgeAbortLatch &latch, quint64 id, bool success,
                                 int status, qint64 now, int *generation = nullptr){
        return latch.Completed(id, success, status, now, generation);
    }

}

void tst_edgestate::aDownloadTakesItsAbortAway(){
    EdgeAbortLatch latch;
    int generation = 0;

    latch.Started(A, Address());
    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation),
             EdgeAbortLatch::Verdict::Hold);
    QCOMPARE(latch.Held(), 1);

    latch.DownloadStarted(Address());
    QCOMPARE(latch.Held(), 0);

    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Nothing);
}

void tst_edgestate::aStopOfItsOwnNavigationSaysNothing(){
    EdgeAbortLatch latch;
    latch.Started(A, Address());
    latch.Stopped(true);
    QVERIFY(latch.HasStop());

    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Held(), 0);
    QVERIFY(!latch.HasStop());
}

void tst_edgestate::aStopIsKnownWhicheverStatusItComesBackAs(){
    EdgeAbortLatch latch;
    latch.Started(A, Address());
    latch.Stopped(true);
    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeOperationCanceled, T0),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Held(), 0);
}

void tst_edgestate::aRedirectInsideTheSameNavigationKeepsTheStop(){
    EdgeAbortLatch latch;
    latch.Started(A, QStringLiteral("https://example.com/first"));
    latch.Stopped(true);

    latch.Started(A, Address());
    QVERIFY(latch.HasStop());

    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeOperationCanceled, T0),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Held(), 0);
}

void tst_edgestate::anAbortNobodyClaimsIsSaidWhenTheWaitIsOver(){
    EdgeAbortLatch latch;
    int generation = 0;

    latch.Started(A, Address());
    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation),
             EdgeAbortLatch::Verdict::Hold);

    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Say);
    QCOMPARE(latch.Held(), 0);
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Nothing);
}

void tst_edgestate::anAbortIsNotSaidBeforeTheWaitIsOver(){
    EdgeAbortLatch latch;
    int generation = 0;
    latch.Started(A, Address());
    Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation);

    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait - 1, generation),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Held(), 1);
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Say);
}

void tst_edgestate::anAbortLeftBehindByANewNavigationIsNeverSaid(){
    EdgeAbortLatch latch;
    int generation = 0;
    latch.Started(A, Address());
    Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation);

    latch.Started(B, QStringLiteral("https://example.com/other"));

    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Held(), 0);
}

void tst_edgestate::anAbortLeftBehindByASuccessIsNeverSaid(){
    EdgeAbortLatch latch;
    int generation = 0;
    latch.Started(A, Address());
    Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation);

    latch.Started(B, QStringLiteral("https://example.com/other"));
    QCOMPARE(Ends(latch, B, true, 0, T0 + 10), EdgeAbortLatch::Verdict::Nothing);

    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Nothing);
}

void tst_edgestate::anEndingForAnOlderNavigationIsIgnored(){
    EdgeAbortLatch latch;
    latch.Started(A, Address());
    latch.Started(B, QStringLiteral("https://example.com/other"));

    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeUnknown, T0),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0),
             EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Held(), 0);
}

void tst_edgestate::oneDownloadAndOneRealAbortOfOneUrlSayItOnce(){
    for(int order = 0; order < 2; order++){
        EdgeAbortLatch latch;
        int first = 0, second = 0;

        latch.Started(A, Address());
        QCOMPARE(Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &first),
                 EdgeAbortLatch::Verdict::Hold);
        latch.Started(B, Address());
        QCOMPARE(Ends(latch, B, false, LoadEnding::EdgeConnectionAborted, T0 + 10, &second),
                 EdgeAbortLatch::Verdict::Hold);

        latch.DownloadStarted(Address());

        int said = 0;
        if(order == 0){
            if(latch.Elapsed(T0 + EdgeAbortLatch::Wait, first) == EdgeAbortLatch::Verdict::Say) said++;
            if(latch.Elapsed(T0 + 10 + EdgeAbortLatch::Wait, second) == EdgeAbortLatch::Verdict::Say) said++;
        } else {
            if(latch.Elapsed(T0 + 10 + EdgeAbortLatch::Wait, second) == EdgeAbortLatch::Verdict::Say) said++;
            if(latch.Elapsed(T0 + EdgeAbortLatch::Wait, first) == EdgeAbortLatch::Verdict::Say) said++;
        }
        QCOMPARE(said, 1);
        QCOMPARE(latch.Held(), 0);
    }
}

void tst_edgestate::aDownloadNobodyIsHoldingAnEndingForChangesNothing(){
    EdgeAbortLatch latch;
    int generation = 0;
    latch.Started(A, Address());
    Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation);

    latch.DownloadStarted(QStringLiteral("https://example.com/somethingelse"));

    QCOMPARE(latch.Held(), 1);
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Say);
}

void tst_edgestate::aStopOnAnIdleViewIsNotAStop(){
    EdgeAbortLatch latch;
    latch.Started(A, Address());
    QCOMPARE(Ends(latch, A, true, 0, T0), EdgeAbortLatch::Verdict::Nothing);

    latch.Stopped(false);
    QVERIFY(!latch.HasStop());

    latch.Started(B, Address());
    int generation = 0;
    QCOMPARE(Ends(latch, B, false, LoadEnding::EdgeConnectionAborted, T0, &generation),
             EdgeAbortLatch::Verdict::Hold);
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Say);
}

void tst_edgestate::onlyFourEndingsAreHeldAtOnce(){
    EdgeAbortLatch latch;
    int oldest = 0;

    for(int i = 0; i < EdgeAbortLatch::Capacity + 1; i++){
        int generation = 0;
        latch.Started(quint64(100 + i), Address());
        QCOMPARE(Ends(latch, quint64(100 + i), false,
                      LoadEnding::EdgeConnectionAborted, T0 + i, &generation),
                 EdgeAbortLatch::Verdict::Hold);
        if(!i) oldest = generation;
    }

    QCOMPARE(latch.Held(), int(EdgeAbortLatch::Capacity));
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, oldest),
             EdgeAbortLatch::Verdict::Nothing);
}

void tst_edgestate::aRetiredLatchSaysNothingEver(){
    EdgeAbortLatch latch;
    int generation = 0;
    latch.Started(A, Address());
    Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation);

    latch.Retire();

    QCOMPARE(latch.Held(), 0);
    QVERIFY(latch.IsRetired());
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Nothing);
    latch.Started(B, Address());
    QCOMPARE(Ends(latch, B, false, LoadEnding::EdgeUnknown, T0),
             EdgeAbortLatch::Verdict::Nothing);
}

void tst_edgestate::anOrdinaryFailureIsSaidAtOnce(){
    EdgeAbortLatch latch;
    latch.Started(A, Address());

    for(const int status : {int(LoadEnding::EdgeUnknown), 2, 7, 12}){
        latch.Started(A, Address());
        QCOMPARE(Ends(latch, A, false, status, T0), EdgeAbortLatch::Verdict::Say);
    }
    QCOMPARE(latch.Held(), 0);
}

void tst_edgestate::aDrainAskedForNowNeverArmsASecondTimer(){
    EdgeReleaseQueue queue;
    QObject context;
    int ran = 0;

    {
        EdgeBackendCall call(queue.Calls());

        queue.WhenCallsAreDone(&context, &context, [&ran](){ ran++;});
        QCOMPARE(queue.Reservations(), 1);

        queue.DrainNow(&context);
        QCOMPARE(queue.Reservations(), 1);
        queue.DrainNow(&context);
        QCOMPARE(queue.Reservations(), 1);
        QCOMPARE(ran, 0);
    }

    QCoreApplication::processEvents();
    QCOMPARE(ran, 1);
    QCOMPARE(queue.Reservations(), 0);
    QCOMPARE(queue.DrainAttempts(), 1);

    queue.WhenCallsAreDone(&context, &context, [&ran](){ ran++;});
    QCOMPARE(queue.Reservations(), 1);
    queue.DrainNow(&context);
    QCOMPARE(ran, 2);
    QCOMPARE(queue.Reservations(), 1);

    QCoreApplication::processEvents();
    QCOMPARE(queue.Reservations(), 0);
    QCOMPARE(ran, 2);

    int reservationsSeen = -1;
    queue.WhenCallsAreDone(&context, &context, [&](){
        queue.DrainNow(&context);
        reservationsSeen = queue.Reservations();
    });
    QCoreApplication::processEvents();
    QCOMPARE(reservationsSeen, 0);
    QCOMPARE(queue.Reservations(), 0);
}

void tst_edgestate::aTimerWhichFiredEarlyLeavesTheEndingWithSomethingToWaitFor(){
    EdgeAbortLatch latch;
    int generation = 0;
    latch.Started(A, Address());
    Ends(latch, A, false, LoadEnding::EdgeConnectionAborted, T0, &generation);

    QCOMPARE(latch.Elapsed(T0 + 500, generation), EdgeAbortLatch::Verdict::Nothing);
    QCOMPARE(latch.Remaining(T0 + 500, generation), EdgeAbortLatch::Wait - 500);

    QCOMPARE(latch.Remaining(T0 + EdgeAbortLatch::Wait, generation), qint64(0));
    QCOMPARE(latch.Elapsed(T0 + EdgeAbortLatch::Wait, generation),
             EdgeAbortLatch::Verdict::Say);
    QCOMPARE(latch.Remaining(T0 + EdgeAbortLatch::Wait, generation), qint64(-1));

    int other = 0;
    latch.Started(B, Address());
    Ends(latch, B, false, LoadEnding::EdgeConnectionAborted, T0, &other);
    latch.Started(A, Address());
    QCOMPARE(latch.Remaining(T0, other), qint64(-1));
}

void tst_edgestate::aDrainAskedForNowRunsEverythingWaiting(){
    EdgeReleaseQueue queue;
    QObject context;
    QStringList order;

    queue.WhenCallsAreDone(&context, &context, [&order](){ order << QStringLiteral("carrier");});
    queue.WhenCallsAreDone(&context, &context, [&order](){ order << QStringLiteral("list");});
    QCOMPARE(queue.Pending(), 2);

    queue.DrainNow(&context);

    QCOMPARE(order, QStringList() << QStringLiteral("carrier") << QStringLiteral("list"));
    QCOMPARE(queue.Pending(), 0);
    QVERIFY(!queue.Draining());
}

void tst_edgestate::aDrainAskedForFromInsideADrainOnlyQueues(){
    EdgeReleaseQueue queue;
    QObject context;
    QStringList order;
    bool insideFirst = false;
    bool secondRanInsideFirst = false;

    queue.WhenCallsAreDone(&context, &context, [&](){
        order << QStringLiteral("first");
        queue.WhenCallsAreDone(&context, &context, [&order](){
            order << QStringLiteral("re-entered");
        });
        insideFirst = true;
        queue.DrainNow(&context);
        insideFirst = false;
    });
    queue.WhenCallsAreDone(&context, &context, [&](){
        order << QStringLiteral("second");
        if(insideFirst) secondRanInsideFirst = true;
    });

    queue.DrainNow(&context);

    QCOMPARE(order, QStringList()
             << QStringLiteral("first")
             << QStringLiteral("second")
             << QStringLiteral("re-entered"));
    QVERIFY2(!secondRanInsideFirst, "a drain ran inside a drain");
    QCOMPARE(queue.Pending(), 0);
}

void tst_edgestate::aDrainAskedForDuringABackendCallDoesNotRun(){
    EdgeReleaseQueue queue;
    QObject context;
    int ran = 0;

    {
        EdgeBackendCall call(queue.Calls());
        queue.WhenCallsAreDone(&context, &context, [&ran](){ ran++;});
        QVERIFY(queue.DrainScheduled());

        queue.DrainNow(&context);

        QCOMPARE(ran, 0);
        QCOMPARE(queue.Pending(), 1);
        QVERIFY(queue.DrainScheduled());
    }

    QCoreApplication::processEvents();
    QCOMPARE(ran, 1);
}

void tst_edgestate::theListAtTheEndGoesThroughTheQueueToo(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int opens = source.indexOf(QStringLiteral("void EdgeDownloadCarriers::ReleaseAll()"));
    QVERIFY2(opens != -1, "'ReleaseAll' moved");

    int depth = 0, ends = source.indexOf(QLatin1Char('{'), opens);
    for(; ends < source.length(); ends++){
        if(source.at(ends) == QLatin1Char('{')) depth++;
        else if(source.at(ends) == QLatin1Char('}')){
            depth--;
            if(!depth) break;
        }
    }
    const QString body = source.mid(opens, ends - opens);

    QVERIFY2(body.contains(QStringLiteral("WhenCallsAreDone")),
             "the list at the end does not go through the queue");
    QVERIFY2(!body.contains(QStringLiteral("MayRelease")),
             "the list at the end still has a way round the queue");
    QVERIFY2(!body.contains(QStringLiteral("RetireCarrier")),
             "the list at the end still retires on this stack");

    const int release = source.indexOf(QStringLiteral("void EdgeWebView::ReleaseDownloadCarriers"));
    QVERIFY(release != -1);
    const int queued = source.indexOf(QStringLiteral("ReleaseAll()"), release);
    const int drained = source.indexOf(QStringLiteral("DrainNow()"), release);
    QVERIFY(queued != -1);
    QVERIFY(drained != -1);
    QVERIFY(queued < drained);
}

void tst_edgestate::theExtensionPageIsNavigatedOnceTheScriptIsIn(){
    EdgeExtensionPageState s;
    QVERIFY(!s.IsClosed());
    QCOMPARE(s.ScriptRegistered(true), EdgeExtensionPageState::Effect::Navigate);
    QCOMPARE(s.ScriptRegistered(true), EdgeExtensionPageState::Effect::None);
    QCOMPARE(s.ScriptRegistered(false), EdgeExtensionPageState::Effect::None);
    QCOMPARE(s.AnswerDue(), EdgeExtensionPageState::Effect::Answer);
}

void tst_edgestate::aScriptRegistrationWhichFailedIsReportedOnceAndNavigatesNothing(){
    EdgeExtensionPageState s;
    QCOMPARE(s.ScriptRegistered(false), EdgeExtensionPageState::Effect::Fail);
    QCOMPARE(s.ScriptRegistered(false), EdgeExtensionPageState::Effect::None);
    QCOMPARE(s.ScriptRegistered(true), EdgeExtensionPageState::Effect::None);
}

void tst_edgestate::aScriptRegistrationAnsweringAfterTheCloseDoesNothing(){
    EdgeExtensionPageState s;
    s.Close();
    QVERIFY(s.IsClosed());
    QCOMPARE(s.ScriptRegistered(true), EdgeExtensionPageState::Effect::None);
    QCOMPARE(s.ScriptRegistered(false), EdgeExtensionPageState::Effect::None);
}

void tst_edgestate::aTabAnswerDueAfterTheCloseIsNotSent(){
    EdgeExtensionPageState s;
    QCOMPARE(s.ScriptRegistered(true), EdgeExtensionPageState::Effect::Navigate);
    QCOMPARE(s.AnswerDue(), EdgeExtensionPageState::Effect::Answer);
    s.Close();
    QCOMPARE(s.AnswerDue(), EdgeExtensionPageState::Effect::None);
    s.Close();
    QCOMPARE(s.AnswerDue(), EdgeExtensionPageState::Effect::None);
}

namespace {
    EdgeExtensionTabCandidate Tab(int id, const char *url){
        EdgeExtensionTabCandidate candidate;
        candidate.id = id;
        candidate.url = QUrl(QString::fromLatin1(url));
        return candidate;
    }
}

void tst_edgestate::theTabRequestIsParsedInItsOneShapeOnly(){
    const QString good = QStringLiteral(
        "{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"seq\":3,\"tabs\":["
        "{\"id\":7,\"url\":\"http://127.0.0.1:1/\",\"title\":\"A\"},"
        "{\"id\":9,\"url\":\"chrome-extension://abc/popup.html\"}]}");
    const EdgeExtensionTabRequest request = EdgeExtensionTabRequest::Parse(good);
    QVERIFY(request.IsValid());
    QCOMPARE(request.Document(), QStringLiteral("m1"));
    QCOMPARE(request.Sequence(), 3);
    QCOMPARE(request.Candidates().size(), 2);
    QCOMPARE(request.Candidates().at(0).id, 7);
    QCOMPARE(request.Candidates().at(0).url, QUrl(QStringLiteral("http://127.0.0.1:1/")));
    QCOMPARE(request.Candidates().at(1).id, 9);

    foreach(const QString &bad, QStringList()
            << QStringLiteral("not json")
            << QStringLiteral("{\"vanilla\":\"scroll\",\"doc\":\"m1\",\"seq\":1,\"tabs\":[]}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"seq\":1,\"tabs\":[]}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"\",\"seq\":1,\"tabs\":[]}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":7,\"seq\":1,\"tabs\":[]}")
            << (QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"") + QString(65, QLatin1Char('m'))
                + QStringLiteral("\",\"seq\":1,\"tabs\":[]}"))
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"tabs\":[]}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"seq\":\"1\",\"tabs\":[]}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"seq\":1,\"tabs\":{}}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"seq\":1,\"tabs\":[{\"url\":\"http://a/\"}]}")
            << QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"seq\":1,\"tabs\":[{\"id\":1,\"url\":5}]}")){
        QVERIFY2(!EdgeExtensionTabRequest::Parse(bad).IsValid(), qPrintable(bad));
    }
    const EdgeExtensionTabRequest empty = EdgeExtensionTabRequest::Parse(
        QStringLiteral("{\"vanilla\":\"extension-tab\",\"doc\":\"m1\",\"seq\":1,\"tabs\":[]}"));
    QVERIFY(empty.IsValid());
    QVERIFY(empty.Candidates().isEmpty());
}

void tst_edgestate::theOneTabAtTheSourceAddressIsTheAnswer(){
    QList<EdgeExtensionTabCandidate> tabs;
    tabs << Tab(7, "http://127.0.0.1:1/")
         << Tab(9, "chrome-extension://abc/popup.html");
    QCOMPARE(EdgeExtensionTabRequest::Find(tabs, QUrl(QStringLiteral("http://127.0.0.1:1/"))), 7);
    QCOMPARE(EdgeExtensionTabRequest::Find(tabs, QUrl(QStringLiteral("chrome-extension://abc/popup.html"))), 9);
}

void tst_edgestate::twoTabsAtTheSourceAddressAreNotToldApart(){
    const QUrl source(QStringLiteral("http://127.0.0.1:1/"));
    QList<EdgeExtensionTabCandidate> tabs;
    tabs << Tab(7, "http://127.0.0.1:1/")
         << Tab(8, "http://127.0.0.1:1/")
         << Tab(9, "chrome-extension://abc/popup.html");
    QCOMPARE(EdgeExtensionTabRequest::Find(tabs, source), -1);
    tabs << Tab(10, "http://127.0.0.1:1/");
    QCOMPARE(EdgeExtensionTabRequest::Find(tabs, source), -1);
}

void tst_edgestate::noSourceAndNoMatchAnswerNone(){
    const QUrl source(QStringLiteral("http://127.0.0.1:1/"));
    QList<EdgeExtensionTabCandidate> tabs;
    tabs << Tab(7, "http://127.0.0.1:1/");
    QCOMPARE(EdgeExtensionTabRequest::Find(tabs, QUrl()), -1);
    QCOMPARE(EdgeExtensionTabRequest::Find(tabs, QUrl(QStringLiteral("http://127.0.0.1:2/"))), -1);
    QCOMPARE(EdgeExtensionTabRequest::Find(QList<EdgeExtensionTabCandidate>(), source), -1);
}

void tst_edgestate::aViewWhichMovedSinceTheRequestArrivedIsNotNamed(){
    const QUrl before(QStringLiteral("http://127.0.0.1:1/"));
    const QUrl after(QStringLiteral("http://127.0.0.1:2/"));
    QList<EdgeExtensionTabCandidate> tabs;
    tabs << Tab(7, "http://127.0.0.1:1/")
         << Tab(8, "http://127.0.0.1:2/");
    QCOMPARE(EdgeExtensionTabRequest::Answer(tabs, before, before, true), 7);
    QCOMPARE(EdgeExtensionTabRequest::Answer(tabs, before, after, true), -1);
    QCOMPARE(EdgeExtensionTabRequest::Answer(tabs, QUrl(), before, true), -1);
    QCOMPARE(EdgeExtensionTabRequest::Answer(tabs, before, QUrl(), true), -1);
}

void tst_edgestate::aViewAtAnAddressOutOfTheExtensionsSightIsNotNamed(){
    const QUrl view(QStringLiteral("https://secret.example/"));
    QList<EdgeExtensionTabCandidate> guesses;
    guesses << Tab(7, "https://secret.example/");
    QCOMPARE(EdgeExtensionTabRequest::Answer(guesses, view, view, false), -1);
    QCOMPARE(EdgeExtensionTabRequest::Answer(guesses, view, view, true), 7);
    const ExtensionHostWire::Sight sight = ExtensionHostWire::Sight::Of(
        false, QStringLiteral("abc"), QStringList() << QStringLiteral("https://a.example/*"));
    QCOMPARE(EdgeExtensionTabRequest::Answer(guesses, view, view, sight.Sees(view)), -1);
    const QUrl covered(QStringLiteral("https://a.example/page"));
    QList<EdgeExtensionTabCandidate> real;
    real << Tab(9, "https://a.example/page");
    QCOMPARE(EdgeExtensionTabRequest::Answer(real, covered, covered, sight.Sees(covered)), 9);
}

void tst_edgestate::theReplyNamesTheSequenceAndTheIdOrNull(){
    QCOMPARE(EdgeExtensionTabRequest::Reply(QStringLiteral("m1"), 3, 7),
             QStringLiteral("{\"doc\":\"m1\",\"id\":7,\"seq\":3,\"vanilla\":\"extension-tab\"}"));
    QCOMPARE(EdgeExtensionTabRequest::Reply(QStringLiteral("m2"), 4, -1),
             QStringLiteral("{\"doc\":\"m2\",\"id\":null,\"seq\":4,\"vanilla\":\"extension-tab\"}"));
}

void tst_edgestate::anOperationWhichSucceedsIsReportedOnceAndAnswersNothingMore(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Enable);
    QVERIFY(!op.IsDone());
    QCOMPARE(op.First(true), EdgeExtensionOperation::Effect::ReportSuccess);
    QVERIFY(op.IsDone());
    QCOMPARE(op.First(true), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
}

void tst_edgestate::aRefusedOperationIsTriedOnceMoreOnTheEnginesFreshObject(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Remove);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::Snapshot);
    QVERIFY(!op.IsDone());
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::Retry);
    QVERIFY(!op.IsDone());
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::ReportSuccess);
    QVERIFY(op.IsDone());
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.RetryResult(false), EdgeExtensionOperation::Effect::None);
}

void tst_edgestate::aRetryWhichFailsIsReportedAndNotTriedAgain(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Enable);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::Snapshot);
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::Retry);
    QCOMPARE(op.RetryResult(false), EdgeExtensionOperation::Effect::ReportFailure);
    QVERIFY(op.IsDone());
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.RetryResult(false), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::None);
}

void tst_edgestate::aRemoveOfWhatTheEngineNoLongerHasIsSuccess(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Remove);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::Snapshot);
    QCOMPARE(op.SnapshotResult(true, false), EdgeExtensionOperation::Effect::ReportSuccess);
    QVERIFY(op.IsDone());
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
}

void tst_edgestate::anEnableOfWhatTheEngineNoLongerHasIsGone(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Enable);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::Snapshot);
    QCOMPARE(op.SnapshotResult(true, false), EdgeExtensionOperation::Effect::ReportGone);
    QVERIFY(op.IsDone());
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
}

void tst_edgestate::aListWhichCouldNotBeHadReportsTheFirstFailure(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Remove);
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::Snapshot);
    QCOMPARE(op.SnapshotResult(false, true), EdgeExtensionOperation::Effect::ReportFailure);
    QVERIFY(op.IsDone());
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
}

void tst_edgestate::anAnswerOutOfTurnDoesNothing(){
    EdgeExtensionOperation op(EdgeExtensionOperation::Kind::Enable);
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
    QVERIFY(!op.IsDone());
    QCOMPARE(op.First(false), EdgeExtensionOperation::Effect::Snapshot);
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::None);
    QVERIFY(!op.IsDone());
    QCOMPARE(op.SnapshotResult(true, true), EdgeExtensionOperation::Effect::Retry);
    QCOMPARE(op.SnapshotResult(true, false), EdgeExtensionOperation::Effect::None);
    QCOMPARE(op.RetryResult(true), EdgeExtensionOperation::Effect::ReportSuccess);
}

void tst_edgestate::aContextMenuDeferralIsCompletedOnce(){
    EdgeContextMenuState state;
    QVERIFY(!state.HasOutstanding());
    const int first = state.Take();
    QVERIFY(first > 0);
    QVERIFY(state.HasOutstanding());
    QCOMPARE(state.Generation(), first);
    QVERIFY(state.Complete(first));
    QVERIFY(!state.HasOutstanding());
    QVERIFY(!state.Complete(first));
}

void tst_edgestate::aChoiceOnAnOlderMenuWritesNothing(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    const int second = state.Take();
    QVERIFY(second > first);
    QVERIFY(!state.Complete(first));
    QVERIFY(state.HasOutstanding());
    QCOMPARE(state.Generation(), second);
    QVERIFY(state.Complete(second));
    QVERIFY(!state.HasOutstanding());
}

void tst_edgestate::aRetiredViewTakesNoDeferral(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    state.Retire();
    QVERIFY(state.IsRetired());
    QCOMPARE(state.Take(), 0);
    QVERIFY(!state.HasOutstanding());
}

void tst_edgestate::aSecondDeferralIsRefusedWhileOneIsOutstanding(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(first > 0);
    QCOMPARE(state.Take(), 0);
    QVERIFY(state.HasOutstanding());
    QCOMPARE(state.Generation(), first);
    QVERIFY(state.Complete(first));
    QVERIFY(state.Take() > first);
}

void tst_edgestate::retiringWithADeferralOutstandingHandsItOverOnce(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::WithDeferral);
    QVERIFY(state.IsRetired());
    QVERIFY(!state.HasOutstanding());
    QVERIFY(!state.Complete(first));
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::Now);
    QCOMPARE(state.Take(), 0);
    EdgeContextMenuState idle;
    QCOMPARE(idle.Retire(), EdgeContextMenuState::Leaving::Now);
}

void tst_edgestate::aRetireFromInsideTheCompletionCallWaitsForItToReturn(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    state.BeginFinish();
    QVERIFY(state.IsFinishing());
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::AfterFinish);
    QVERIFY(!state.IsRetired());
    QVERIFY(state.EndFinish());
    QVERIFY(!state.IsFinishing());
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::Now);
    QVERIFY(state.IsRetired());
    QVERIFY(!state.EndFinish());
}

void tst_edgestate::aCompletionCallNobodyRetiredInAsksForNothing(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    state.BeginFinish();
    QVERIFY(!state.EndFinish());
    QVERIFY(!state.IsRetired());
    const int second = state.Take();
    QVERIFY(second > first);
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::WithDeferral);
}

void tst_edgestate::aCompletionInsideACompletionDoesNotEndTheOuterOne(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    state.BeginFinish();
    const int second = state.Take();
    QVERIFY(second > first);
    QVERIFY(state.Complete(second));
    state.BeginFinish();
    QCOMPARE(state.FinishDepth(), 2);
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::AfterFinish);
    QVERIFY(!state.EndFinish());
    QVERIFY(state.IsFinishing());
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::AfterFinish);
    QVERIFY(!state.IsRetired());
    QVERIFY(state.EndFinish());
    QVERIFY(!state.IsFinishing());
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::Now);
    EdgeContextMenuState idle;
    QVERIFY(!idle.EndFinish());
    QCOMPARE(idle.FinishDepth(), 0);
}

void tst_edgestate::anyRequestEndsThePreviousMenuBeforeReadingItsOwnItems(){
    const QString source = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY(!source.isEmpty());
    const int handler = source.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int end = source.indexOf(QStringLiteral("ContextMenuRequested, token"), handler);
    QVERIFY(handler > 0 && end > handler);
    const int ends = source.indexOf(QStringLiteral("CompleteContextMenu(m_Impl->m_ContextMenu.Generation(), -1, false)"), handler);
    const int closes = source.indexOf(QStringLiteral("m_ContextMenuWidget->close()"), handler);
    const int reads = source.indexOf(QStringLiteral("get_MenuItems(&items)"), handler);
    const int branch = source.indexOf(QStringLiteral("if(!target.m_ExtensionItems.isEmpty() || target.m_PasteCommandId >= 0)"), handler);
    QVERIFY(ends > handler && closes > handler && reads > handler && branch > handler);
    QVERIFY(branch < end);
    QVERIFY(ends < closes);
    QVERIFY(closes < reads);
    QVERIFY(reads < branch);
}

void tst_edgestate::aMenuReservedForAnEndedEventIsNotShown(){
    const QString source = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    QVERIFY(!source.isEmpty());
    const int function = source.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int next = source.indexOf(QStringLiteral("\nvoid EdgeWebView::"), function + 1);
    const int check = source.indexOf(QStringLiteral("m_Impl->m_ContextMenu.Generation() == generation"), function);
    const int retired = source.indexOf(QStringLiteral("m_Impl->m_State.IsRetired()"), function);
    const int shows = source.indexOf(QStringLiteral("page()->DisplayContextMenu("), function);
    QVERIFY(function >= 0 && next > function);
    QVERIFY(check > function && retired > function && shows > function && shows < next);
    QVERIFY(check < shows);
    QVERIFY(retired < shows);
}

void tst_edgestate::theDestructorsRetireDoesNotWait(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    state.BeginFinish();
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::AfterFinish);
    QCOMPARE(state.Retire(true), EdgeContextMenuState::Leaving::Now);
    QVERIFY(state.IsRetired());
    QVERIFY(!state.EndFinish());
    EdgeContextMenuState held;
    QVERIFY(held.Take() > 0);
    held.BeginFinish();
    QCOMPARE(held.Retire(true), EdgeContextMenuState::Leaving::WithDeferral);
    QVERIFY(!held.HasOutstanding());
}

void tst_edgestate::everyCompletionIsCounted(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY(!handlers.isEmpty());
    const int handler = handlers.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int end = handlers.indexOf(QStringLiteral("ContextMenuRequested, token"), handler);
    QVERIFY(handler > 0 && end > handler);
    const QString body = handlers.mid(handler, end - handler);
    QCOMPARE(body.count(QStringLiteral("->Complete()")), 1);
    const int direct = body.indexOf(QStringLiteral("->Complete()"));
    const int gone = body.lastIndexOf(QStringLiteral("if(!here){"), direct);
    QVERIFY(gone > 0 && direct - gone < 200);
    QVERIFY(body.contains(QStringLiteral("CountedComplete(nullptr, deferral.Get(), -1, false)")));
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int counted = input.indexOf(QStringLiteral("void EdgeWebView::CountedComplete("));
    const int nextAfter = input.indexOf(QStringLiteral("\nvoid EdgeWebView::"), counted + 1);
    QVERIFY(counted > 0 && nextAfter > counted);
    const QString inside = input.mid(counted, nextAfter - counted);
    QVERIFY(inside.indexOf(QStringLiteral("BeginFinish()")) < inside.indexOf(QStringLiteral("->Complete()")));
    QVERIFY(inside.indexOf(QStringLiteral("->Complete()")) < inside.indexOf(QStringLiteral("EndFinish()")));
    QCOMPARE(input.count(QStringLiteral("->Complete()")), 1);

    const int done = inside.indexOf(QStringLiteral("->Complete()"));
    const int guard = inside.indexOf(QStringLiteral("if(!alive) return;"), done);
    const int ended = inside.indexOf(QStringLiteral("EndFinish()"), done);
    QVERIFY(guard > done && guard < ended);
    QCOMPARE(body.count(QStringLiteral("CompleteContextMenu(")) + body.count(QStringLiteral("CountedComplete(")), 2);
    QCOMPARE(body.count(QStringLiteral("if(!still) return S_OK;")), 2);
    const int firstDone = body.indexOf(QStringLiteral("CompleteContextMenu("));
    const int firstGuard = body.indexOf(QStringLiteral("if(!still) return S_OK;"));
    const int reads = body.indexOf(QStringLiteral("get_MenuItems(&items)"));
    QVERIFY(firstDone < firstGuard && firstGuard < reads);
    const int secondDone = body.indexOf(QStringLiteral("CountedComplete("));
    const int secondGuard = body.indexOf(QStringLiteral("if(!still) return S_OK;"), secondDone);
    QVERIFY(secondDone > reads && secondGuard > secondDone);
}

void tst_edgestate::aMenuChoiceIsToldToTheHostBeforeTheEngineFiresIt(){
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int counted = input.indexOf(QStringLiteral("void EdgeWebView::CountedComplete("));
    const int nextAfter = input.indexOf(QStringLiteral("\nvoid EdgeWebView::"), counted + 1);
    QVERIFY(counted > 0 && nextAfter > counted);
    const QString inside = input.mid(counted, nextAfter - counted);
    const int serial = inside.indexOf(QStringLiteral("GetSerial()"));
    const int taken = inside.indexOf(QStringLiteral("if(SUCCEEDED(args->put_SelectedCommandId(commandId))){"));
    const int page = inside.indexOf(QStringLiteral("get_PageUri(&uri)"));
    const int told = inside.indexOf(QStringLiteral("ExtensionHost::MenuPicked("));
    const int done = inside.indexOf(QStringLiteral("->Complete()"));
    QVERIFY(serial > 0 && taken > serial && page > taken && told > page && done > told);
    QCOMPARE(input.count(QStringLiteral("ExtensionHost::MenuPicked(")), 1);
    QCOMPARE(input.count(QStringLiteral("put_SelectedCommandId(")), 1);
}

void tst_edgestate::aRetiringViewCompletesItsMenuLast(){
    const QString source = EdgeSourceTextOf(QStringLiteral("edgewebview.cpp"));
    QVERIFY(!source.isEmpty());
    static const QRegularExpression opens
        (QStringLiteral("^void EdgeWebView::Retire\\s*\\([^)]*\\)\\s*\\{"),
         QRegularExpression::MultilineOption);
    const QRegularExpressionMatch entered = opens.match(source);
    QVERIFY(entered.hasMatch());
    static const QRegularExpression ends(QStringLiteral("^\\}"), QRegularExpression::MultilineOption);
    const int end = source.indexOf(ends, entered.capturedEnd());
    QVERIFY(end > entered.capturedEnd());
    const QString retire = source.mid(entered.capturedStart(), end - entered.capturedStart());
    const int finish = retire.indexOf(QStringLiteral("FinishContextMenu(-1, false)"));
    const int closed = retire.indexOf(QStringLiteral("m_Controller->Close()"));
    const int released = retire.indexOf(QStringLiteral("ReleaseCompositionTree()"));
    QVERIFY(finish > 0 && closed > 0 && released > 0);
    QVERIFY(closed < finish);
    QVERIFY(released < finish);
    const QString after = retire.mid(finish);
    const int check = after.indexOf(QStringLiteral("if(!alive) return;"));
    const int touched = after.indexOf(QStringLiteral("m_Impl"));
    QVERIFY(check > 0 && touched > check);
    QVERIFY(!after.contains(QStringLiteral("Release")));
    QVERIFY(!after.contains(QStringLiteral("Close()")));
}

void tst_edgestate::aSupersededRequestShowsNoMenu(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY(handlers.contains(QStringLiteral("target.m_Superseded = deferral &&")));
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int function = input.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int drop = input.indexOf(QStringLiteral("if(target.m_Superseded) return;"), function);
    const int shows = input.indexOf(QStringLiteral("page()->DisplayContextMenu("), function);
    QVERIFY(function >= 0 && drop > function && shows > drop);
    const int next = input.indexOf(QStringLiteral("\nvoid EdgeWebView::"), function + 1);
    const int pointer = input.indexOf(QStringLiteral("QPointer<EdgeWebView> alive(this);"), function);
    const int guard = input.indexOf(QStringLiteral("if(!alive) return;"), shows);
    const int finishing = input.indexOf(QStringLiteral("if(m_Impl->m_ContextMenu.IsFinishing() || m_Impl->m_MenuHandlerDepth > 0){"), function);
    QVERIFY(pointer > function && pointer < shows);
    QVERIFY(guard > shows && guard < next);
    QVERIFY(finishing > function && finishing < shows);
    const QString afterShow = input.mid(shows, next - shows);
    QVERIFY(!afterShow.contains(QStringLiteral("singleShot(0, this,")));
}

void tst_edgestate::radioItemsOfOneRunAreExclusive(){
    QList<EdgeMenuItem> items;
    EdgeMenuItem a; a.label = QStringLiteral("A"); a.commandId = 1; a.kind = EdgeMenuItem::Kind::Radio; a.checked = true;
    EdgeMenuItem b; b.label = QStringLiteral("B"); b.commandId = 2; b.kind = EdgeMenuItem::Kind::Radio;
    EdgeMenuItem box; box.label = QStringLiteral("C"); box.commandId = 3; box.kind = EdgeMenuItem::Kind::CheckBox;
    EdgeMenuItem c; c.label = QStringLiteral("D"); c.commandId = 4; c.kind = EdgeMenuItem::Kind::Radio;
    items << a << b << box << c;
    QMenu menu;
    AddEdgeMenuItems(&menu, items, [](int){});
    const QList<QAction*> actions = menu.actions();
    QCOMPARE(actions.size(), 4);
    QVERIFY(actions.at(0)->actionGroup());
    QCOMPARE(actions.at(1)->actionGroup(), actions.at(0)->actionGroup());
    QVERIFY(actions.at(0)->actionGroup()->isExclusive());
    QVERIFY(!actions.at(2)->actionGroup());
    QVERIFY(actions.at(3)->actionGroup());
    QVERIFY(actions.at(3)->actionGroup() != actions.at(0)->actionGroup());
    actions.at(1)->setChecked(true);
    QVERIFY(!actions.at(0)->isChecked());
}

void tst_edgestate::theDeletionWaitsWithTheRetire(){
    EdgeContextMenuState state;
    const int first = state.Take();
    QVERIFY(state.Complete(first));
    state.BeginFinish();
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::AfterFinish);
    QVERIFY(state.IsRetireWanted());
    state.NoteDeleteLater();
    QVERIFY(state.EndFinish());
    QVERIFY(!state.IsRetireWanted());
    QCOMPARE(state.Retire(), EdgeContextMenuState::Leaving::Now);
    QVERIFY(state.TakeDeleteLater());
    QVERIFY(!state.TakeDeleteLater());
    EdgeContextMenuState plain;
    QCOMPARE(plain.Retire(), EdgeContextMenuState::Leaving::Now);
    QVERIFY(!plain.IsRetireWanted());
    QVERIFY(!plain.TakeDeleteLater());

    const QString view = EdgeSourceTextOf(QStringLiteral("edgewebview.cpp"));
    const int deleteLater = view.indexOf(QStringLiteral("void EdgeWebView::DeleteLater()"));
    const int nextFn = view.indexOf(QStringLiteral("\nvoid EdgeWebView::"), deleteLater + 1);
    const QString body = view.mid(deleteLater, nextFn - deleteLater);
    const int retire = body.indexOf(QStringLiteral("Retire();"));
    const int wanted = body.indexOf(QStringLiteral("IsRetireWanted()"), retire);
    const int orphan = body.indexOf(QStringLiteral("View::Orphan();"), wanted);
    const int note = body.indexOf(QStringLiteral("NoteDeleteLater();"), wanted);
    const int held = body.indexOf(QStringLiteral("return;"), note);
    const int base = body.indexOf(QStringLiteral("View::DeleteLater();"), wanted);
    QVERIFY(retire > 0 && wanted > retire && orphan > wanted && note > orphan && held > note && base > held);
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int counted = input.indexOf(QStringLiteral("void EdgeWebView::CountedComplete("));
    const int nextAfter = input.indexOf(QStringLiteral("\nvoid EdgeWebView::"), counted + 1);
    const QString inside = input.mid(counted, nextAfter - counted);
    const int carried = inside.indexOf(QStringLiteral("Retire();"));
    QVERIFY(carried > 0);
}

void tst_edgestate::oneRetrySlotForHoweverManyRequests(){
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int function = input.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int next = input.indexOf(QStringLiteral("\nvoid EdgeWebView::"), function + 1);
    const QString body = input.mid(function, next - function);
    const int gate = body.indexOf(QStringLiteral("if(m_Impl->m_ContextMenu.IsFinishing() || m_Impl->m_MenuHandlerDepth > 0){"));
    const int slot = body.indexOf(QStringLiteral("m_Impl->m_MenuRetry = target;"), gate);
    const int armed = body.indexOf(QStringLiteral("if(!m_Impl->m_MenuRetryArmed){"), gate);
    const int timer = body.indexOf(QStringLiteral("singleShot(16,"), gate);
    QVERIFY(gate > 0 && slot > gate && armed > slot && timer > armed);
    QCOMPARE(body.count(QStringLiteral("singleShot(16,")), 1);
    QVERIFY(body.indexOf(QStringLiteral("later->m_Impl->m_MenuRetryArmed = false;"), timer) > timer);
}

void tst_edgestate::onlyTheLatestRequestIsShown(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int handler = handlers.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int numbered = handlers.indexOf(QStringLiteral("const int sequence = ++m_Impl->m_MenuSequence;"), handler);
    const int reads = handlers.indexOf(QStringLiteral("get_MenuItems(&items)"), handler);
    QVERIFY(handler > 0 && numbered > handler && numbered < reads);
    QVERIFY(handlers.indexOf(QStringLiteral("target.m_Sequence = sequence;"), handler) > numbered);
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int function = input.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int latest = input.indexOf(QStringLiteral("if(target.m_Sequence != m_Impl->m_MenuSequence) return;"), function);
    const int stale = input.indexOf(QStringLiteral("m_Impl->m_ContextMenu.Generation() == generation"), function);
    const int retry = input.indexOf(QStringLiteral("m_Impl->m_MenuRetry = target;"), function);
    QVERIFY(function >= 0 && latest > function && latest < stale && latest < retry);
}

void tst_edgestate::everyDeletionPathReachesTheHold(){
    QFile file(QStringLiteral(VANILLA_SOURCE_DIR) + QStringLiteral("/view/view.hpp"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString view = QString::fromUtf8(file.readAll());
    QVERIFY(view.contains(QStringLiteral("virtual void DeleteLater();")));
    const QString edge = EdgeSourceTextOf(QStringLiteral("edgewebview.hpp"));
    QVERIFY(edge.contains(QStringLiteral("void DeleteLater()")));
}

void tst_edgestate::aRequestIsNumberedBeforeAnyCallIntoTheBackend(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int handler = handlers.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int numbered = handlers.indexOf(QStringLiteral("const int sequence = ++m_Impl->m_MenuSequence;"), handler);
    const int handled = handlers.indexOf(QStringLiteral("args->put_Handled(TRUE);"), handler);
    const int guard = handlers.indexOf(QStringLiteral("if(!here) return S_OK;"), handler);
    QVERIFY(handler > 0 && numbered > handler);
    QVERIFY(numbered < handled);
    QVERIFY(handled < guard);
    const QString before = handlers.mid(handler, numbered - handler);
    QVERIFY(!before.contains(QStringLiteral("args->")));
}

void tst_edgestate::aGoingViewActsOnNoKeyAndShowsNoDialog(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int keys = handlers.indexOf(QStringLiteral("add_AcceleratorKeyPressed"));
    const int gate = handlers.indexOf(QStringLiteral("if(IsGoing() || !m_TreeBank){"), keys);
    const int swallowed = handlers.indexOf(QStringLiteral("args->put_Handled(TRUE);"), gate);
    const int acts = handlers.indexOf(QStringLiteral("HandleAcceleratorKey("), keys);
    QVERIFY(keys > 0 && gate > keys && swallowed > gate && swallowed < acts);
    const int certificate = handlers.indexOf(QStringLiteral("add_ServerCertificateErrorDetected"));
    QVERIFY(handlers.indexOf(QStringLiteral("if(alive && !alive->IsGoing())"), certificate) > certificate);
    const int permission = handlers.indexOf(QStringLiteral("add_PermissionRequested"));
    QVERIFY(handlers.indexOf(QStringLiteral("if(alive && !alive->IsGoing()){"), permission) > permission);
    const int notification = handlers.indexOf(QStringLiteral("add_NotificationReceived"));
    QVERIFY(handlers.indexOf(QStringLiteral("if(!alive || alive->IsGoing()){"), notification) > notification);
    const int shows = handlers.indexOf(QStringLiteral("void EdgeWebView::ShowPageNotification("));
    const int execute = handlers.indexOf(QStringLiteral("dialog->Execute();"), shows);
    const int refused = handlers.indexOf(QStringLiteral("if(!alive || alive->IsGoing()){ dialog->deleteLater(); return;}"), shows);
    QVERIFY(shows > 0 && refused > shows && execute > refused);
    const int page = handlers.indexOf(QStringLiteral("VanillaPage::CompleteUserInteraction(answer)"));
    const int pageGate = handlers.lastIndexOf(QStringLiteral("if(!alive || alive->IsGoing())"), page);
    QVERIFY(page > 0 && pageGate > 0 && page - pageGate < 200);
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    QVERIFY(input.contains(QStringLiteral("if(!IsGoing()) HandlePagePrintRequest();")));
    const QString view = EdgeSourceTextOf(QStringLiteral("edgewebview.cpp"));
    QVERIFY(view.contains(QStringLiteral("return m_Impl->m_State.IsRetired() || m_Impl->m_ContextMenu.IsRetireWanted();")));
}

void tst_edgestate::theViewIsCheckedAfterEveryGroupOfCallsIntoTheBackend(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int handler = handlers.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int end = handlers.indexOf(QStringLiteral("ContextMenuRequested, token"), handler);
    const QString body = handlers.mid(handler, end - handler);
    const int handled = body.indexOf(QStringLiteral("args->put_Handled(TRUE);"));
    const int target = body.indexOf(QStringLiteral("args->get_ContextMenuTarget(&hit)"));
    const int items = body.indexOf(QStringLiteral("args->get_MenuItems(&items)"));
    const int deferral = body.indexOf(QStringLiteral("args->GetDeferral(&deferral)"));
    const int take = body.indexOf(QStringLiteral("m_ContextMenu.Take()"));
    QVERIFY(handled > 0 && target > handled && items > target && deferral > items && take > deferral);
    auto guardBetween = [&body](int from, int to){
        const int at = body.indexOf(QStringLiteral("if(!here)"), from);
        return at > from && at < to;
    };
    QVERIFY(guardBetween(handled, target));
    QVERIFY(guardBetween(target, items));
    QVERIFY(guardBetween(items, deferral));
    QVERIFY(guardBetween(deferral, take));
    const int current = body.indexOf(QStringLiteral("sequence == m_Impl->m_MenuSequence"), deferral);
    QVERIFY(current > deferral && current < take);
    const QString view = EdgeSourceTextOf(QStringLiteral("edgewebview.cpp"));
    const int deleteLater = view.indexOf(QStringLiteral("void EdgeWebView::DeleteLater()"));
    const int retire = view.indexOf(QStringLiteral("Retire();"), deleteLater);
    const int pointer = view.indexOf(QStringLiteral("QPointer<EdgeWebView> alive(this);"), deleteLater);
    const int check = view.indexOf(QStringLiteral("if(!alive) return;"), deleteLater);
    const int wanted = view.indexOf(QStringLiteral("IsRetireWanted()"), deleteLater);
    QVERIFY(pointer > deleteLater && pointer < retire && check > retire && check < wanted);
}

void tst_edgestate::noMenuWhileAHandlerIsOnTheStack(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int handler = handlers.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int up = handlers.indexOf(QStringLiteral("m_Impl->m_MenuHandlerDepth++;"), handler);
    const int down = handlers.indexOf(QStringLiteral("view->m_Impl->m_MenuHandlerDepth--;"), handler);
    const int handled = handlers.indexOf(QStringLiteral("args->put_Handled(TRUE);"), handler);
    QVERIFY(handler > 0 && up > handler && down > up && up < handled);
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int function = input.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int gate = input.indexOf(QStringLiteral("if(m_Impl->m_ContextMenu.IsFinishing() || m_Impl->m_MenuHandlerDepth > 0){"), function);
    const int shows = input.indexOf(QStringLiteral("page()->DisplayContextMenu("), function);
    QVERIFY(function >= 0 && gate > function && gate < shows);
}

void tst_edgestate::aDeletionAskedForDuringTheTeardownIsPostedAfterIt(){
    const QString view = EdgeSourceTextOf(QStringLiteral("edgewebview.cpp"));
    const int deleteLater = view.indexOf(QStringLiteral("void EdgeWebView::DeleteLater()"));
    const int held = view.indexOf(QStringLiteral("if(m_Impl->m_Retiring){"), deleteLater);
    const int retire = view.indexOf(QStringLiteral("Retire();"), deleteLater);
    QVERIFY(deleteLater > 0 && held > deleteLater && held < retire);
    const int retireFn = view.indexOf(QStringLiteral("void EdgeWebView::Retire(bool force){"));
    const int on = view.indexOf(QStringLiteral("m_Impl->m_Retiring = true;"), retireFn);
    const int finish = view.indexOf(QStringLiteral("FinishContextMenu(-1, false);"), retireFn);
    const int off = view.indexOf(QStringLiteral("m_Impl->m_Retiring = false;"), retireFn);
    const int posted = view.indexOf(QStringLiteral("if(m_Impl->m_ContextMenu.TakeDeleteLater()) View::DeleteLater();"), retireFn);
    QVERIFY(retireFn > 0 && on > retireFn && finish > on && off > finish && posted > off);
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    QVERIFY(!input.contains(QStringLiteral("TakeDeleteLater()")));
}

void tst_edgestate::extensionItemsBecomeActionsOfTheirKind(){
    QList<EdgeMenuItem> items;
    EdgeMenuItem save;
    save.label = QStringLiteral("Save & keep");
    save.commandId = 49001;
    items.append(save);
    EdgeMenuItem line;
    line.kind = EdgeMenuItem::Kind::Separator;
    items.append(line);
    EdgeMenuItem off;
    off.label = QStringLiteral("Off");
    off.commandId = 49002;
    off.enabled = false;
    items.append(off);
    EdgeMenuItem folder;
    folder.label = QStringLiteral("More");
    folder.commandId = 49010;
    folder.kind = EdgeMenuItem::Kind::Submenu;
    EdgeMenuItem radio;
    radio.label = QStringLiteral("A");
    radio.commandId = 49011;
    radio.kind = EdgeMenuItem::Kind::Radio;
    radio.checked = true;
    folder.children.append(radio);
    EdgeMenuItem box;
    box.label = QStringLiteral("B");
    box.commandId = 49012;
    box.kind = EdgeMenuItem::Kind::CheckBox;
    folder.children.append(box);
    items.append(folder);

    QMenu menu;
    QList<int> chosen;
    AddEdgeMenuItems(&menu, items, [&chosen](int id){ chosen.append(id);});

    const QList<QAction*> actions = menu.actions();
    QCOMPARE(actions.size(), 4);
    QCOMPARE(actions.at(0)->text(), QStringLiteral("Save && keep"));
    QVERIFY(!actions.at(0)->isCheckable());
    QCOMPARE(actions.at(0)->data().toInt(), 49001);
    QVERIFY(actions.at(1)->isSeparator());
    QVERIFY(!actions.at(2)->isEnabled());
    QMenu *sub = actions.at(3)->menu();
    QVERIFY(sub);
    QCOMPARE(actions.at(3)->text(), QStringLiteral("More"));
    QCOMPARE(sub->actions().size(), 2);
    QVERIFY(sub->actions().at(0)->isCheckable());
    QVERIFY(sub->actions().at(0)->isChecked());
    QVERIFY(sub->actions().at(1)->isCheckable());
    QVERIFY(!sub->actions().at(1)->isChecked());

    actions.at(0)->trigger();
    sub->actions().at(1)->trigger();
    QCOMPARE(chosen, (QList<int>{49001, 49012}));
    actions.at(1)->trigger();
    actions.at(3)->trigger();
    QCOMPARE(chosen.size(), 2);
}

void tst_edgestate::theBackendHoldsOnlyWhatTheLedgerKnowsAndAskersGoWithTheirView(){
    const QString extensions = EdgeSourceTextOf(QStringLiteral("edgeextensions.cpp"));
    const QString view = EdgeSourceTextOf(QStringLiteral("edgewebview.cpp"));
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!extensions.isEmpty() && !view.isEmpty() && !handlers.isEmpty(), "the Edge sources were not read; check VANILLA_SOURCE_DIR");

    const int add = extensions.indexOf(QStringLiteral("void Add(const ExtensionManifest &manifest"));
    QVERIFY2(add >= 0, "'Add' has gone");
    const int addEnd = extensions.indexOf(QStringLiteral("void Remove(const QString &id"), add);
    QVERIFY2(addEnd > add, "'Remove' no longer follows 'Add'");
    const QString addBody = extensions.mid(add, addEnd - add);
    const int ledger = addBody.indexOf(QStringLiteral("if(!WriteLedger())"));
    const int given = addBody.indexOf(QStringLiteral("AddBrowserExtension("));
    QVERIFY2(ledger >= 0 && given > ledger, "the ledger is not written, and checked, before the backend is given the extension");
    const int branchEnd = addBody.indexOf(QStringLiteral("\n            }"), ledger);
    QVERIFY2(branchEnd > ledger && branchEnd < given, "the failure's branch has lost its end");
    QVERIFY2(addBody.mid(ledger, branchEnd - ledger).contains(QStringLiteral("return;")),
             "a ledger not written no longer stops 'Add': the backend would be given what the ledger does not know");

    const int migrate = extensions.indexOf(QStringLiteral("void Migrate(QList<ExtensionItem> items"));
    QVERIFY2(migrate >= 0, "'Migrate' has gone");
    QVERIFY2(extensions.indexOf(QStringLiteral("ExtensionCopy::Stale("), migrate) > migrate, "'Migrate' no longer goes by 'ExtensionCopy::Stale'");
    const int refresh = extensions.indexOf(QStringLiteral("void Refresh(QList<ExtensionItem> items"));
    QVERIFY2(refresh > migrate, "'Refresh' no longer follows 'Migrate'");
    const QString migrateBody = extensions.mid(migrate, refresh - migrate);
    const int said = migrateBody.indexOf(QStringLiteral("ExtensionCopy::KeylessOfLoaded("));
    const int skipped = migrateBody.indexOf(QStringLiteral("if(stale.contains(item.id) || !m_Copies.contains(item.id)) continue;"));
    QVERIFY2(skipped >= 0 && skipped < said, "'Migrate' says anew of registrations it takes out or does not know");
    QVERIFY2(said >= 0 && migrateBody.indexOf(QStringLiteral("m_Copies[item.id].keyless = keyless;"), said) > said,
             "'Migrate' no longer says anew whether the copy the backend runs has the key");
    QVERIFY2(migrateBody.indexOf(QStringLiteral("if(rewritten) WriteLedger();"), said) > said, "'Migrate' no longer writes the ledger it said anew");
    const QString refreshBody = extensions.mid(refresh, extensions.indexOf(QStringLiteral("self->WriteLedger();"), refresh) - refresh);
    QVERIFY2(refreshBody.contains(QStringLiteral("entry.loaded = copy;")) && refreshBody.contains(QStringLiteral("entry.keyless = ExtensionCopy::KeylessOfLoaded(")),
             "'Refresh' no longer says whether the copy it registered again has the key");

    const int shutdown = extensions.indexOf(QStringLiteral("void Shutdown(){"));
    QVERIFY2(shutdown >= 0, "the page's 'Shutdown' has gone");
    const int token = extensions.indexOf(QStringLiteral("m_HostToken.reset()"), shutdown);
    const int closed = extensions.indexOf(QStringLiteral("controller->Close()"), shutdown);
    QVERIFY2(token > shutdown && closed > token, "the page's token does not go before the engine is called into");
    QVERIFY2(extensions.contains(QStringLiteral("QPointer<QObject> owner(m_HostToken.data())")), "the page's 'Ask' is not owned by the token");

    const int forget = view.indexOf(QStringLiteral("ExtensionHost::ForgetView(m_Impl->m_HostNumber)"));
    const int viewToken = view.indexOf(QStringLiteral("m_Impl->m_HostToken.reset()"));
    const int profiles = view.indexOf(QStringLiteral("s_Profiles.Closed(this)"));
    QVERIFY2(forget >= 0 && viewToken > forget && profiles > viewToken, "the view's token does not go at the start of the retire");
    QVERIFY2(handlers.contains(QStringLiteral("m_Impl->m_HostToken.data(), args")), "the view's 'Ask' is not owned by the token");
}

void tst_edgestate::theCopiesMadeAheadAreWaitedForBeforeTheEnvironmentAndStartOnlyWhereSafe(){
    const QString extensions = EdgeSourceTextOf(QStringLiteral("edgeextensions.cpp"));
    QFile bootFile(QDir::cleanPath(QStringLiteral(VANILLA_SOURCE_DIR)) + QStringLiteral("/app/application.cpp"));
    QVERIFY2(bootFile.open(QIODevice::ReadOnly), "application.cpp was not read; check VANILLA_SOURCE_DIR");
    const QString boot = QString::fromUtf8(bootFile.readAll()).remove(QLatin1Char('\r'));
    QVERIFY2(!extensions.isEmpty(), "the Edge sources were not read; check VANILLA_SOURCE_DIR");

    const int pin = extensions.indexOf(QStringLiteral("void EdgeEnvironment::PinExtensionCopies(){"));
    const int pinEnd = extensions.indexOf(QStringLiteral("\n}"), pin);
    QVERIFY2(pin >= 0 && pinEnd > pin, "'PinExtensionCopies' has gone");
    const QString pinBody = extensions.mid(pin, pinEnd - pin);
    const int joined = pinBody.indexOf(QStringLiteral("JoinCopiesAhead();"));
    const int loop = pinBody.indexOf(QStringLiteral("network/@Extensions"));
    QVERIFY2(joined >= 0 && loop > joined, "the environment no longer waits for the copies made ahead before it pins them");
    QVERIFY2(pinBody.indexOf(QStringLiteral("PinnedCopy(manifest)"), loop) > loop, "the environment no longer pins every registered extension itself");

    const int join = extensions.indexOf(QStringLiteral("void JoinCopiesAhead(){"));
    const int joinEnd = extensions.indexOf(QStringLiteral("\n    }"), join);
    QVERIFY2(join >= 0 && joinEnd > join, "'JoinCopiesAhead' has gone");
    const QString joinBody = extensions.mid(join, joinEnd - join);
    const int lifted = joinBody.indexOf(QStringLiteral("setPriority(QThread::NormalPriority)"));
    QVERIFY2(lifted >= 0 && joinBody.indexOf(QStringLiteral("->wait()")) > lifted, "the copies made ahead are waited for at the idle priority");
    int priorities = 0;
    for(int at = extensions.indexOf(QStringLiteral("setPriority(")); at >= 0; at = extensions.indexOf(QStringLiteral("setPriority("), at + 1)){
        const int lineStart = extensions.lastIndexOf(QLatin1Char('\n'), at) + 1;
        QVERIFY2(extensions.mid(lineStart, at - lineStart).contains(QStringLiteral("->isRunning())")), "a priority is lifted on a thread which may have finished");
        ++priorities;
    }
    QCOMPARE(priorities, 2);

    const int ahead = extensions.indexOf(QStringLiteral("void EdgeWebView::StartExtensionCopiesAhead(){"));
    const int aheadEnd = extensions.indexOf(QStringLiteral("\n}"), ahead);
    QVERIFY2(ahead >= 0 && aheadEnd > ahead, "'StartExtensionCopiesAhead' has gone");
    const QString body = extensions.mid(ahead, aheadEnd - ahead);
    const int made = body.indexOf(QStringLiteral("QThread::create("));
    QVERIFY2(made > 0, "the copies are no longer made ahead on a thread");
    int previous = -1;
    foreach(const QString &asked, QStringList()
            << QStringLiteral("if(paths.isEmpty()) return;")
            << QStringLiteral("if(!ExtensionHost::ShimsOn()) return;")
            << QStringLiteral("hasCapability(QPlatformIntegration::ThreadedPixmaps)) return;")
            << QStringLiteral(".isEmpty()) return;\n    ExtensionHost::CopyRoot();")
            << QStringLiteral("const bool edge = QFileInfo(EdgeEnvironment::UserDataFolder()).isDir() && RuntimeAvailable();")){
        const int at = body.indexOf(asked);
        QVERIFY2(at > previous && at < made, qPrintable(QStringLiteral("not asked, or not in order, before the thread is made: ") + asked));
        previous = at;
    }
    QVERIFY2(body.indexOf(QStringLiteral("ExtensionHost::KeyFor("), 0) < made, "the process's secret is not filled before the thread");
    const QString thread = body.mid(made);
    QVERIFY2(thread.contains(QStringLiteral("if(ids.contains(manifest.id)) continue;")), "the thread makes a copy for a second registration of the same id, which takes the first's away");
    QVERIFY2(thread.contains(QStringLiteral("else if(edge) later <<")), "the thread makes the disabled extensions' copies for a data which does not run Edge");
    QVERIFY2(thread.contains(QStringLiteral("off.insert(ExtensionManifest::RegistrationKey(path));"))
             && thread.contains(QStringLiteral("if(!off.contains(ExtensionManifest::RegistrationKeyOfNormalized(manifest.path))) sources <<")),
             "the thread reads the list of the disabled by its letters, not by the key 'Reconcile' compares by");
    const int migrate = extensions.indexOf(QStringLiteral("void Migrate(QList<ExtensionItem> items, SnapshotDone done){"));
    const int migrateFirst = extensions.indexOf(QStringLiteral("if(current.contains(manifest.id)) continue;"), migrate);
    const int migratePinned = extensions.indexOf(QStringLiteral("PinnedCopy(manifest, &copy, &keyless)"), migrate);
    QVERIFY2(migrate >= 0 && migrateFirst > migrate && migratePinned > migrateFirst, "'Migrate' makes a copy for a second registration of the same id, which takes the first's away");
    QCOMPARE(thread.count(QStringLiteral("PinnedCopy(")), 1);
    QVERIFY2(thread.contains(QStringLiteral("PinnedCopy(source.first, source.second, nullptr, nullptr, edge);")), "the thread pins for a data which does not run Edge, or makes nothing ahead for it");
    const int pinnedCopy = extensions.indexOf(QStringLiteral("QString PinnedCopy(const QString &folder, const QString &id, QString *copy = nullptr, bool *keyless = nullptr, bool pin = true){"));
    QVERIFY2(pinnedCopy >= 0, "'PinnedCopy' no longer takes whether to pin");
    const int notPinned = extensions.indexOf(QStringLiteral("if(!pin || made == folder) return made;"), pinnedCopy);
    const int pinnedThere = extensions.indexOf(QStringLiteral("ExtensionCopy::Pin("), pinnedCopy);
    QVERIFY2(notPinned > pinnedCopy && pinnedThere > notPinned, "'PinnedCopy' pins where it was asked not to");
    QVERIFY2(pinBody.indexOf(QStringLiteral("if(ids.contains(manifest.id)) continue;"), loop) > loop, "the environment pins a second registration of the same id, which takes the first's copy away");
    QVERIFY2(body.indexOf(QStringLiteral("->start(QThread::IdlePriority)"), made) > made, "the copies made ahead no longer start idle");
    QVERIFY2(body.indexOf(QStringLiteral("qAddPostRoutine(&JoinCopiesAhead)"), made) > made, "the copies made ahead are not waited for at the end");

    const int settings = boot.indexOf(QStringLiteral("    LoadGlobalSettings();\n"));
    const int start = boot.indexOf(QStringLiteral("EdgeWebView::StartExtensionCopiesAhead();"));
    const int shells = boot.indexOf(QStringLiteral("win->ShowWithFirstFrame();\n        }\n    }\n"));
    const int hurry = boot.indexOf(QStringLiteral("EdgeWebView::HurryExtensionCopiesAhead();"));
    const int profiles = boot.indexOf(QStringLiteral("NetworkController::Initialize();"));
    QVERIFY2(settings >= 0 && start > settings && shells > start && hurry > shells && profiles > hurry,
             "the copies made ahead do not start behind the settings, or are not hurried behind the shells and before the profiles");

    const QString environment = EdgeSourceTextOf(QStringLiteral("edgeenvironment.cpp"));
    const int creation = environment.indexOf(QStringLiteral("void EdgeEnvironment::StartCreation(){"));
    const int pinned = environment.indexOf(QStringLiteral("PinExtensionCopies();"), creation);
    const int environmentMade = environment.indexOf(QStringLiteral("CreateCoreWebView2EnvironmentWithOptions"), creation);
    QVERIFY2(creation >= 0 && pinned > creation && environmentMade > pinned,
             "the extensions are no longer pinned before the environment is made");
}

void tst_edgestate::theRelayIsAViewOfItsOwnKindSeenByTheEngineAndNavigatedOnce(){
    const QString source = EdgeSourceTextOf(QStringLiteral("edgeextensions.cpp"));
    QVERIFY2(!source.isEmpty(), "the Edge sources were not read; check VANILLA_SOURCE_DIR");

    const int relay = source.indexOf(QStringLiteral("class EdgeRelayView : public QObject {"));
    QVERIFY2(relay >= 0, "the relay view has gone, or is no longer a plain QObject");
    const int end = source.indexOf(QStringLiteral("\n    };"), relay);
    QVERIFY2(end > relay, "the relay view's class has lost its end");
    const QString body = source.mid(relay, end - relay);
    QVERIFY2(!body.contains(QStringLiteral("EdgeWebView")) && !body.contains(QStringLiteral("QWidget")),
             "the relay view is an EdgeWebView or a widget: 'Suspend' or a hide would reach it");
    QVERIFY2(body.contains(QStringLiteral("Qt::WindowDoesNotAcceptFocus")) && body.contains(QStringLiteral("Qt::Tool")),
             "the relay's window may take the focus or show on the taskbar");
    QVERIFY2(body.contains(QStringLiteral("put_IsVisible(qEnvironmentVariableIsSet(\"VANILLA_RELAY_HIDDEN\") ? FALSE : TRUE)")),
             "the relay is not seen by the engine: its timers would be throttled");
    QCOMPARE(body.count(QStringLiteral("->Navigate(")), 1);
    QVERIFY2(!body.contains(QStringLiteral("Reload(")), "the relay is reloaded: its requests would outlive its page");

    const int shutdown = body.indexOf(QStringLiteral("void Shutdown(){"));
    QVERIFY2(shutdown >= 0, "the relay's 'Shutdown' has gone");
    const int token = body.indexOf(QStringLiteral("m_HostToken.reset()"), shutdown);
    const int closed = body.indexOf(QStringLiteral("controller->Close()"), shutdown);
    QVERIFY2(token > shutdown && closed > token, "the relay's token does not go before the engine is called into");
    QVERIFY2(body.contains(QStringLiteral("QPointer<QObject> owner(m_HostToken.data())")), "the relay's 'Ask' is not owned by the token");
    QVERIFY2(body.contains(QStringLiteral("EdgeAnswerExtensionHost(ControllerOf(profileOf), 0, owner.data()")), "the relay does not ask the host as no tab's page");

    QVERIFY2(source.contains(QStringLiteral("connect(this, &ExtensionController::Changed, this, [this](){ ReconcileRelays(); });")),
             "the relays no longer follow the rows");
    const int reconcile = source.indexOf(QStringLiteral("void EdgeExtensions::ReconcileRelays(){"));
    QVERIFY2(reconcile >= 0, "'ReconcileRelays' has gone");
    const QString rule = source.mid(reconcile, 1600);
    QVERIFY2(rule.contains(QStringLiteral("row.loaded && row.enabled && HasKeyedShims(row.manifest.id)")),
             "a relay is made for a row which is not loaded, enabled and keyed");
    QVERIFY2(rule.contains(QStringLiteral("if(m_Reconciling){ m_ReconcileAgain = true; return; }")),
             "a reconciliation from inside a reconciliation (the engine pumps) is not put off");
}

void tst_edgestate::focusComingAndGoingReachesTheViewsOwnHooks(){
    const QString source =
        EdgeCodeTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    QVERIFY2(!source.isEmpty(), "edgewebviewhandlers.cpp was not read; check VANILLA_SOURCE_DIR");

    const int got = source.indexOf(QStringLiteral("add_GotFocus"));
    const int lost = source.indexOf(QStringLiteral("add_LostFocus"));
    QVERIFY(got != -1);
    QVERIFY(lost > got);

    const QString gotBody = source.mid(got, lost - got);
    const int guard = gotBody.indexOf(QStringLiteral("m_TreeBank->GetCurrentView().get() == this"));
    const int focusIn = gotBody.indexOf(QStringLiteral("OnFocusIn()"));
    QVERIFY2(focusIn != -1, "a click into an Edge page no longer reaches View::OnFocusIn");
    QVERIFY2(guard != -1 && guard < focusIn, "OnFocusIn runs ahead of the D-306 guard");
    QVERIFY2(!gotBody.contains(QStringLiteral("SetFocus")), "GotFocus sets focus again (D-306)");

    const int cursor = source.indexOf(QStringLiteral("add_CursorChanged"), lost);
    const QString lostBody = source.mid(lost, (cursor == -1 ? source.length() : cursor) - lost);
    QVERIFY2(lostBody.contains(QStringLiteral("OnFocusOut()")), "focus leaving an Edge page no longer reaches View::OnFocusOut");
}

void tst_edgestate::theEnginesOwnEditKeysStayWithThePage(){
    const QString copy = QStringLiteral("Copy"), cut = QStringLiteral("Cut"), paste = QStringLiteral("Paste");
    QVERIFY(IsPagesOwnEditKey(paste, QKeySequence(Qt::CTRL  | Qt::Key_V)));
    QVERIFY(IsPagesOwnEditKey(paste, QKeySequence(Qt::SHIFT | Qt::Key_Insert)));
    QVERIFY(IsPagesOwnEditKey(copy,  QKeySequence(Qt::CTRL  | Qt::Key_C)));
    QVERIFY(IsPagesOwnEditKey(copy,  QKeySequence(Qt::CTRL  | Qt::Key_Insert)));
    QVERIFY(IsPagesOwnEditKey(cut,   QKeySequence(Qt::CTRL  | Qt::Key_X)));
    QVERIFY(IsPagesOwnEditKey(cut,   QKeySequence(Qt::SHIFT | Qt::Key_Delete)));
    QKeyEvent event(QEvent::KeyPress, Application::JsKeyToQtKey(0x56), Qt::ControlModifier);
    QVERIFY(IsPagesOwnEditKey(paste, Application::MakeKeySequence(&event)));
    QVERIFY(!IsPagesOwnEditKey(paste, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)));
    QVERIFY(!IsPagesOwnEditKey(paste, QKeySequence(Qt::Key_P)));
    QVERIFY(!IsPagesOwnEditKey(paste, QKeySequence(Qt::CTRL | Qt::Key_Insert)));
    QVERIFY(!IsPagesOwnEditKey(copy,  QKeySequence(Qt::CTRL | Qt::Key_V)));
    QVERIFY(!IsPagesOwnEditKey(paste, QKeySequence()));
    QVERIFY(!IsPagesOwnEditKey(QStringLiteral("PasteAndMatchStyle"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)));
    QVERIFY(!IsPagesOwnEditKey(QStringLiteral("Undo"), QKeySequence(Qt::CTRL | Qt::Key_Z)));
    QVERIFY(!IsPagesOwnEditKey(QStringLiteral("SelectAll"), QKeySequence(Qt::CTRL | Qt::Key_A)));
    QVERIFY(!IsPagesOwnEditKey(QString(), QKeySequence(Qt::CTRL | Qt::Key_V)));

    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int hook = input.indexOf(QStringLiteral("bool EdgeWebView::HandleAcceleratorKey("));
    const int movement = input.indexOf(QStringLiteral("if(IsMovementAction(action)) return false;"), hook);
    const int edit = input.indexOf(QStringLiteral("if(IsPagesOwnEditKey(action, sequence)) return false;"), hook);
    const int acts = input.indexOf(QStringLiteral("if(!View::TriggerAction(action)) return false;"), hook);
    const int marked = input.indexOf(QStringLiteral("m_Impl->m_HandledKeys.insert(virtualKey);"), hook);
    QVERIFY(hook > 0 && movement > hook && edit > movement && acts > edit && marked > acts);
}

void tst_edgestate::theMenusPasteIsMadeTheBackends(){
    QMenu menu;
    QAction *before = menu.addAction(QStringLiteral("Undo"));
    QAction *paste = menu.addAction(QStringLiteral("Paste"));
    paste->setObjectName(QStringLiteral("Paste"));
    paste->setToolTip(QStringLiteral("tip"));
    paste->setEnabled(false);
    QAction *after = menu.addAction(QStringLiteral("Cut"));
    QList<int> chosen;
    QVERIFY(ReplaceEdgePasteAction(&menu, paste, 50152, [&chosen](int id){ chosen.append(id);}));
    const QList<QAction*> actions = menu.actions();
    QCOMPARE(actions.size(), 3);
    QCOMPARE(actions.at(0), before);
    QCOMPARE(actions.at(2), after);
    QAction *own = actions.at(1);
    QVERIFY(own != paste);
    QCOMPARE(own->text(), QStringLiteral("Paste"));
    QCOMPARE(own->objectName(), QStringLiteral("Paste"));
    QCOMPARE(own->toolTip(), QStringLiteral("tip"));
    QVERIFY(!own->isEnabled());
    QCOMPARE(own->data().toInt(), 50152);
    own->setEnabled(true);
    own->trigger();
    QCOMPARE(chosen, QList<int>() << 50152);
    paste->trigger();
    QCOMPARE(chosen.size(), 1);

    QMenu other;
    QAction *elsewhere = other.addAction(QStringLiteral("Paste"));
    QVERIFY(!ReplaceEdgePasteAction(&menu, nullptr, 1, [](int){}));
    QVERIFY(!ReplaceEdgePasteAction(&menu, elsewhere, 1, [](int){}));
    QVERIFY(!ReplaceEdgePasteAction(&menu, own, -1, [](int){}));
    QCOMPARE(menu.actions().size(), 3);
    QCOMPARE(menu.actions().at(1), own);
    QVERIFY(!ReplaceEdgePasteAction(nullptr, own, 1, [](int){}));

    QVERIFY(menu.separatorsCollapsible());
}

void tst_edgestate::theMenuTakingTheKeyboardKeepsTheSelection(){
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int lost = handlers.indexOf(QStringLiteral("controller->add_LostFocus"));
    const int kept = handlers.indexOf(QStringLiteral("if(!m_Impl->m_MenuHoldsKeyboard) OnFocusOut();"), lost);
    const int token = handlers.indexOf(QStringLiteral("VANILLA_KEEP_CONTROLLER_EVENT(controller, LostFocus, token);"), lost);
    QVERIFY(lost > 0 && kept > lost && token > kept);
    QCOMPARE(handlers.count(QStringLiteral("OnFocusOut();")), 1);
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int held = input.indexOf(QStringLiteral("m_Impl->m_MenuHoldsKeyboard = true;"));
    const int take = input.indexOf(QStringLiteral("if(keyboard) TakeKeyboardBack();"), held);
    const int shown = input.indexOf(QStringLiteral("page()->DisplayContextMenu("), take);
    const int freed = input.indexOf(QStringLiteral("m_Impl->m_MenuHoldsKeyboard = false;"), shown);
    QVERIFY(held > 0 && take > held && shown > take && freed > shown);

    const int lend = input.indexOf(QStringLiteral("void EdgeWebView::HoldKeyboardForMenu(bool hold){"));
    const int flag = input.indexOf(QStringLiteral("m_Impl->m_MenuHoldsKeyboard = hold;"), lend);
    const int taken = input.indexOf(QStringLiteral("if(hold) TakeKeyboardBack();"), flag);
    QVERIFY(lend > 0 && flag > lend && taken > flag);
    const QString window = EdgeSourceTextOf(QStringLiteral("../../ui/mainwindow.cpp"));
    const int exec = window.indexOf(QStringLiteral("void MainWindow::ExecApplicationMenu("));
    const int hold = window.indexOf(QStringLiteral("view->HoldKeyboardForMenu(true);"), exec);
    const int run = window.indexOf(QStringLiteral("MenuLoop::Exec(menu, at);"), hold);
    const int free = window.indexOf(QStringLiteral("view->HoldKeyboardForMenu(false);"), run);
    const int focus = window.indexOf(QStringLiteral("SetFocus();"), free);
    QVERIFY(exec > 0 && hold > exec && run > hold && free > run && focus > free);
}

void tst_edgestate::thePressesHitIsForOneMenuOnItsDocument(){
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int press = input.indexOf(QStringLiteral("const quint64 press = ++m_Impl->m_MenuHitPress;"));
    const int load = input.indexOf(QStringLiteral("m_Impl->m_MenuHitLoad = LoadSerial();"), press);
    QVERIFY(press > 0 && load > press);
    const int function = input.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int same = input.indexOf(QStringLiteral("m_Impl->m_MenuHitLoad == LoadSerial()"), function);
    const int taken = input.indexOf(QStringLiteral("std::exchange(m_Impl->m_MenuHit, SharedWebElement())"), same);
    const int dropped = input.indexOf(QStringLiteral("m_Impl->m_MenuHit.reset();"), taken);
    const int late = input.indexOf(QStringLiteral("++m_Impl->m_MenuHitPress;"), dropped);
    const int used = input.indexOf(QStringLiteral("hit->IsMediaElement()"), late);
    QVERIFY(function > 0 && same > function && taken > same && dropped > taken && late > dropped && used > late);

    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int target = handlers.indexOf(QStringLiteral("ContextTarget target;"));
    QVERIFY(target > 0 && handlers.indexOf(QStringLiteral("target.m_Load = LoadSerial();"), target) > target);
    const int gone = input.indexOf(QStringLiteral("if(!page() || !m_TreeBank || target.m_Load != LoadSerial()){"), function);
    const int over = input.indexOf(QStringLiteral("if(generation) CompleteContextMenu(generation, -1, false);"), gone);
    QVERIFY(gone > function && over > gone && same > over);
}

void tst_edgestate::thePasteInTheLineOfIconsIsMadeTheBackends(){
    QMenu menu;
    QAction *paste = new QAction(QStringLiteral("Paste"), &menu);
    QAction *cut = new QAction(QStringLiteral("Cut"), &menu);
    MenuIconRow *row = new MenuIconRow(&menu);
    row->AddCell(QStringLiteral("Cut"), cut, QStringLiteral("Cut"));
    row->AddCell(QStringLiteral("Paste"), paste, QStringLiteral("Paste"));
    row->Install();
    menu.addAction(QStringLiteral("Undo"));
    const int lines = menu.actions().size();
    QList<int> chosen;
    QVERIFY(ReplaceEdgePasteAction(&menu, paste, 50152, [&chosen](int id){ chosen.append(id);}));
    QVERIFY(!row->Runs(paste));
    QVERIFY(row->Runs(cut));
    QVERIFY(!row->actions().contains(paste));
    QAction *own = nullptr;
    for(QAction *action : row->actions())
        if(action->data().toInt() == 50152) own = action;
    QVERIFY(own);
    QVERIFY(row->Runs(own));
    QCOMPARE(menu.actions().size(), lines);
    own->trigger();
    QCOMPARE(chosen, QList<int>() << 50152);

    QMenu bare;
    MenuIconRow *other = new MenuIconRow(&bare);
    other->AddCell(QStringLiteral("Cut"), cut, QStringLiteral("Cut"));
    other->Install();
    QVERIFY(!ReplaceEdgePasteAction(&bare, paste, 1, [](int){}));
}

void tst_edgestate::aMenuWithADeferralRemembersItselfAndSwapsItsPasteBeforeItOpens(){
    const QString input = EdgeSourceTextOf(QStringLiteral("edgewebviewinput.cpp"));
    const int function = input.indexOf(QStringLiteral("void EdgeWebView::DisplayContextMenuFor("));
    const int next = input.indexOf(QStringLiteral("\nvoid EdgeWebView::"), function + 1);
    QVERIFY(function > 0 && next > function);
    const QString body = input.mid(function, next - function);
    QVERIFY(!body.contains(QStringLiteral("if(!target.m_ExtensionItems.isEmpty())")));
    const int chosen = body.indexOf(QStringLiteral("std::shared_ptr<int> chosen"));
    const int gate = body.indexOf(QStringLiteral("if(generation){"), chosen);
    const int paste = body.indexOf(QStringLiteral("const int paste = target.m_PasteCommandId;"), gate);
    const int remembered = body.indexOf(QStringLiteral("alive->m_Impl->m_ContextMenuWidget = menu;"), paste);
    const int swapped = body.indexOf(QStringLiteral("ReplaceEdgePasteAction(menu, alive->page()->Action(Page::_Paste), paste,"), remembered);
    const int items = body.indexOf(QStringLiteral("AddEdgeMenuItems(menu, items,"), swapped);
    const int shows = body.indexOf(QStringLiteral("page()->DisplayContextMenu("), items);
    QVERIFY(chosen > 0 && gate > chosen && paste > gate && remembered > paste && swapped > remembered && items > swapped && shows > items);
    const int whose = body.indexOf(QStringLiteral("const bool extension = id >= 0 && id != target.m_PasteCommandId;"), shows);
    QVERIFY(whose > shows);
    const int counted = input.indexOf(QStringLiteral("void EdgeWebView::CountedComplete("));
    const int taken = input.indexOf(QStringLiteral("if(SUCCEEDED(args->put_SelectedCommandId(commandId))){"), counted);
    const int only = input.indexOf(QStringLiteral("if(extension){"), taken);
    const int told = input.indexOf(QStringLiteral("ExtensionHost::MenuPicked("), only);
    QVERIFY(counted > 0 && taken > counted && only > taken && told > only);
    const QString page = EdgeSourceTextOf(QStringLiteral("edgewebviewpage.cpp"));
    const int standIn = page.indexOf(QStringLiteral("void EdgeWebView::Paste(){"));
    const int match = page.indexOf(QStringLiteral("void EdgeWebView::PasteAndMatchStyle(){"), standIn);
    const int afterMatch = page.indexOf(QStringLiteral("\nvoid EdgeWebView::"), match + 1);
    QVERIFY(standIn > 0 && match > standIn && afterMatch > match);
    const QString both = page.mid(standIn, afterMatch - standIn);
    QVERIFY(!both.contains(QStringLiteral("m_PasteCommandId")));
    QVERIFY(!both.contains(QStringLiteral("chosen")));
    QVERIFY(!both.contains(QStringLiteral("ReplaceEdgePasteAction")));
    const QString handlers = EdgeSourceTextOf(QStringLiteral("edgewebviewhandlers.cpp"));
    const int handler = handlers.indexOf(QStringLiteral("add_ContextMenuRequested"));
    const int cleared = handlers.indexOf(QStringLiteral("target.m_ExtensionItems.clear();"), handler);
    const int pasteCleared = handlers.indexOf(QStringLiteral("target.m_PasteCommandId = -1;"), cleared);
    const int completed = handlers.indexOf(QStringLiteral("CountedComplete(nullptr, deferral.Get(), -1, false);"), pasteCleared);
    QVERIFY(handler > 0 && cleared > handler && pasteCleared > cleared && completed > pasteCleared);
}

QTEST_MAIN(tst_edgestate)
#include "tst_edgestate.moc"

#else

class tst_edgestate : public QObject {
    Q_OBJECT
private slots:
    void theEdgeViewIsNotBuilt(){ QSKIP("built without EDGEWEBVIEW.");}
};

QTEST_MAIN(tst_edgestate)
#include "tst_edgestate.moc"

#endif
