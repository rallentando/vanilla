#include "switch.hpp"

#ifdef EDGEWEBVIEW

#include "edgewebview_p.hpp"
#include "edgehostwindow.hpp"
#include "settingspage.hpp"

#include <QAction>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QTimer>
#include <QApplication>
#include <QCursor>
#include <QClipboard>
#include <QGuiApplication>
#include <QStyleHints>
#include <QBackingStore>
#include <QPainter>
#include <QPlatformSurfaceEvent>
#include <cstdio>

#include "page.hpp"

bool EdgeInspectorTraceOn();
#include "webelement.hpp"
#include "treebank.hpp"
#include "application.hpp"
#include "theme.hpp"
#include "devicescale.hpp"
#include "actionmapper.hpp"
#include "extensionhost.hpp"

bool EdgeWebView::CanCompleteAction(const QString &action){
    static QSet<QString> completable;
    if(completable.isEmpty()){
#define VANILLA_EDGE_COMPLETABLE(ACTION) completable.insert(QStringLiteral(#ACTION));
        FOR_EACH_APPLICATION_EVENTS(VANILLA_EDGE_COMPLETABLE)
        FOR_EACH_VIEW_EVENTS(VANILLA_EDGE_COMPLETABLE)
#undef VANILLA_EDGE_COMPLETABLE

        completable
            << QStringLiteral("Back")
            << QStringLiteral("Forward")
            << QStringLiteral("UpDirectory")
            << QStringLiteral("Load")
            << QStringLiteral("Reload")
            << QStringLiteral("Stop")
            << QStringLiteral("ZoomIn")
            << QStringLiteral("ZoomOut")
            << QStringLiteral("Copy")
            << QStringLiteral("Cut")
            << QStringLiteral("Paste")
            << QStringLiteral("Undo")
            << QStringLiteral("Redo")
            << QStringLiteral("SelectAll")
            << QStringLiteral("Unselect")
            << QStringLiteral("StopAndUnselect")
            << QStringLiteral("Save")
            << QStringLiteral("ToggleMediaControls")
            << QStringLiteral("ToggleMediaLoop")
            << QStringLiteral("ToggleMediaPlayPause")
            << QStringLiteral("ToggleMediaMute")
            << QStringLiteral("Print")
            << QStringLiteral("InspectElement")
            << QStringLiteral("ExitFullScreen")
            << QStringLiteral("ReloadAndBypassCache")
            << QStringLiteral("ViewSource");

#define VANILLA_EDGE_EDIT_COMPLETABLE(ACTION)                           \
        completable.insert(QStringLiteral(#ACTION));
        FOR_EACH_EDIT_EVENTS(VANILLA_EDGE_EDIT_COMPLETABLE)
        FOR_EACH_KEYBOARD_EVENTS(VANILLA_EDGE_EDIT_COMPLETABLE)
#undef VANILLA_EDGE_EDIT_COMPLETABLE
    }
    return completable.contains(action);
}

static bool IsMovementAction(const QString &action){
    static QSet<QString> movement;
    if(movement.isEmpty()){
#define VANILLA_EDGE_MOVEMENT(ACTION) movement.insert(QStringLiteral(#ACTION));
        FOR_EACH_KEYBOARD_EVENTS(VANILLA_EDGE_MOVEMENT)
#undef VANILLA_EDGE_MOVEMENT
    }
    return movement.contains(action);
}

void EdgeWebView::RegisterInputBridge(){
    if(!m_Impl->m_WebView){
        if(m_Impl->m_State.ScriptFailed() == EdgeControllerState::Effect::ApplyPending)
            ApplyPendingState();
        return;
    }

    QList<int> plain;
    QList<int> shifted;
    for(int code = 0x30; code <= 0x5A; code++){
        if(code > 0x39 && code < 0x41) continue;

        const int key = Application::JsKeyToQtKey(code);
        QKeyEvent plainEvent(QEvent::KeyPress, key, Qt::NoModifier);
        QKeyEvent shiftEvent(QEvent::KeyPress, key, Qt::ShiftModifier);

        const QString plainAction = KeyAction(Application::MakeKeySequence(&plainEvent));
        const QString shiftAction = KeyAction(Application::MakeKeySequence(&shiftEvent));

        if(!plainAction.isEmpty() && CanCompleteAction(plainAction)) plain << code;
        if(!shiftAction.isEmpty() && CanCompleteAction(shiftAction)) shifted << code;
    }
    {
        QKeyEvent escapeEvent(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        const QString escapeAction = KeyAction(Application::MakeKeySequence(&escapeEvent));
        if(!escapeAction.isEmpty() && CanCompleteAction(escapeAction)) plain << 0x1B;
    }

    const QString script =
        EdgeInputBridgeJsCode(plain, shifted) + EdgeScrollReportJsCode()
        + EdgeHideWebViewJsCode();

    const HRESULT hr = m_Impl->m_WebView->AddScriptToExecuteOnDocumentCreated
        (reinterpret_cast<PCWSTR>(script.utf16()),
         Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>
         ([this](HRESULT result, PCWSTR) -> HRESULT {
             const EdgeControllerState::Effect effect = SUCCEEDED(result)
                 ? m_Impl->m_State.ScriptRegistered()
                 : m_Impl->m_State.ScriptFailed();

             if(effect != EdgeControllerState::Effect::ApplyPending) return S_OK;

             if(FAILED(result))
                 emit statusBarMessage
                     (tr("The page cannot report keys to vanilla in this view."));

             ApplyPendingState();
             return S_OK;
         }).Get());

    if(FAILED(hr)){
        QTimer::singleShot(0, this, [this](){
            if(m_Impl->m_State.ScriptFailed() != EdgeControllerState::Effect::ApplyPending)
                return;
            emit statusBarMessage
                (tr("The page cannot report keys to vanilla in this view."));
            ApplyPendingState();
        });
    }
}

void EdgeWebView::HandleWebMessage(const QString &json, const QString &source){
    if(!m_Impl->m_Document.IsDocumentActive()) return;

    if(!EdgeMessage::IsFromDocument(source, m_Impl->m_Url) &&
       !m_Impl->m_StringDocument.IsOwn(m_Impl->m_Url, QUrl(source)))
        return;

    const EdgeMessage message = EdgeMessage::Parse(json, Application::EdgeEventToken());

    if(message.GetKind() == EdgeMessage::Kind::Scroll){
        m_Impl->m_PageScroll = message.GetScrollPosition();
        m_Impl->m_PageContents = message.GetContentsSize();
        m_Impl->m_PageViewport = message.GetViewportSize();
        emit PageGeometryChanged();
        m_Impl->m_Scroll = EdgeScrollRatio(m_Impl->m_PageScroll, m_Impl->m_PageContents, m_Impl->m_PageViewport);
        emit ScrollChanged(m_Impl->m_Scroll);
        return;
    }

    if(!m_Impl->m_HasFocus || !visible()) return;
    if(!m_TreeBank || m_TreeBank->GetCurrentView().get() != this) return;

    switch(message.GetKind()){
    case EdgeMessage::Kind::Key: {
        Qt::KeyboardModifiers modifiers = Qt::NoModifier;
        if(message.GetShift()) modifiers |= Qt::ShiftModifier;

        QKeyEvent event(QEvent::KeyPress,
                        Application::JsKeyToQtKey(message.GetCode()),
                        modifiers);

        const QKeySequence sequence = Application::MakeKeySequence(&event);
        if(sequence.isEmpty()) return;

        const QString action = m_KeyMap.value(sequence);
        if(action.isEmpty() || !CanCompleteAction(action)) return;

        Application::InputScope key(true);
        View::TriggerAction(action);
        break;
    }
    case EdgeMessage::Kind::Print:
        QTimer::singleShot(0, this, [this](){ if(!IsGoing()) HandlePagePrintRequest();});
        break;
    case EdgeMessage::Kind::PreventScrollRestoration:
        break;
    case EdgeMessage::Kind::Invalid:
        break;
    }
}

bool EdgeWebView::HandleAcceleratorKey(int virtualKey, bool down, bool repeat){

    if(virtualKey == VK_PROCESSKEY || virtualKey == VK_PACKET) return false;

    if(!down){
        return m_Impl->m_HandledKeys.remove(virtualKey);
    }

    if(repeat) return m_Impl->m_HandledKeys.contains(virtualKey);

    if(VanillaPage::IsRecordingKey() && VanillaPage::IsSettingsUrl(url())) return false;

    Qt::KeyboardModifiers modifiers = Qt::NoModifier;
    if(GetKeyState(VK_SHIFT)   & 0x8000) modifiers |= Qt::ShiftModifier;
    if(GetKeyState(VK_CONTROL) & 0x8000) modifiers |= Qt::ControlModifier;
    if(GetKeyState(VK_MENU)    & 0x8000) modifiers |= Qt::AltModifier;
    if((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000)
        modifiers |= Qt::MetaModifier;

    if(virtualKey == VK_ESCAPE && modifiers == Qt::NoModifier) return false;

    QKeyEvent event(QEvent::KeyPress,
                    Application::JsKeyToQtKey(virtualKey),
                    modifiers);

    const QKeySequence sequence = Application::MakeKeySequence(&event);
    if(sequence.isEmpty()) return false;

    const QString action = KeyAction(sequence);
    if(action.isEmpty() || !CanCompleteAction(action)) return false;

    if(IsMovementAction(action)) return false;

    if(IsPagesOwnEditKey(action, sequence)) return false;

    Application::InputScope key(true);
    if(!View::TriggerAction(action)) return false;

    m_Impl->m_HandledKeys.insert(virtualKey);
    return true;
}

void EdgeWebView::DisplayContextMenuFor(const ContextTarget &target){
    const int generation = target.m_Generation;
    if(target.m_Superseded) return;
    if(target.m_Sequence != m_Impl->m_MenuSequence) return;
    if(generation && !(m_Impl->m_ContextMenu.HasOutstanding() &&
                       m_Impl->m_ContextMenu.Generation() == generation))
        return;
    if(m_Impl->m_State.IsRetired()) return;
    if(m_Impl->m_ContextMenu.IsFinishing() || m_Impl->m_MenuHandlerDepth > 0){
        m_Impl->m_MenuRetry = target;
        if(!m_Impl->m_MenuRetryArmed){
            m_Impl->m_MenuRetryArmed = true;
            QPointer<EdgeWebView> later(this);
            QTimer::singleShot(16, this, [later](){
                if(!later) return;
                later->m_Impl->m_MenuRetryArmed = false;
                const ContextTarget again = later->m_Impl->m_MenuRetry;
                later->m_Impl->m_MenuRetry = ContextTarget();
                later->DisplayContextMenuFor(again);
            });
        }
        return;
    }
    if(!page() || !m_TreeBank || target.m_Load != LoadSerial()){
        if(generation) CompleteContextMenu(generation, -1, false);
        return;
    }

    QUrl source = target.m_SourceUrl;
    int mediaType = target.m_MediaType;
    const SharedWebElement hit = m_Impl->m_MenuHitLoad == LoadSerial()
        ? std::exchange(m_Impl->m_MenuHit, SharedWebElement()) : SharedWebElement();
    m_Impl->m_MenuHit.reset();
    ++m_Impl->m_MenuHitPress;
    EdgeInputTrace("menu hit=%d media=%d contains=%d kind=%d source=%d",
                   hit ? 1 : 0, hit && hit->IsMediaElement() ? 1 : 0,
                   hit && hit->Rectangle().contains(target.m_Position) ? 1 : 0,
                   mediaType, source.isEmpty() ? 0 : 1);
    if(source.isEmpty() && hit &&
       hit->IsMediaElement() && hit->Rectangle().contains(target.m_Position)){
        source = hit->ImageUrl();
        mediaType = Page::MediaTypePlayable;
    }
    std::shared_ptr<JsWebElement> element = std::make_shared<JsWebElement>();
    *element = JsWebElement(this, target.m_Position, target.m_LinkUrl,
                            source, target.m_Editable);
    if(hit && hit->IsQueryInputElement() && hit->Rectangle().contains(target.m_Position))
        element->SetQueryInput(true);

    m_SelectedText = target.m_SelectedText;

    std::shared_ptr<int> chosen = std::make_shared<int>(-1);
    std::function<void(QMenu*)> extra;
    QPointer<EdgeWebView> alive(this);
    if(generation){
        const QList<EdgeMenuItem> items = target.m_ExtensionItems;
        const int paste = target.m_PasteCommandId;
        extra = [items, paste, chosen, alive](QMenu *menu){
            if(!alive) return;
            alive->m_Impl->m_ContextMenuWidget = menu;
            if(paste >= 0 && alive->page())
                ReplaceEdgePasteAction(menu, alive->page()->Action(Page::_Paste), paste,
                                       [chosen](int id){ *chosen = id;});
            AddEdgeMenuItems(menu, items, [chosen](int id){ *chosen = id;});
        };
    }

    const bool keyboard = m_Impl->m_HasFocus;
    m_Impl->m_MenuHoldsKeyboard = true;
    if(keyboard) TakeKeyboardBack();

    page()->DisplayContextMenu(m_TreeBank, element,
                               target.m_Position,
                               mapToGlobal(target.m_Position),
                               static_cast<Page::MediaType>(mediaType),
                               extra);
    if(!alive) return;
    m_Impl->m_MenuHoldsKeyboard = false;

    if(keyboard){
        QTimer::singleShot(0, alive.data(), [alive](){
            if(!alive || !alive->isVisible()) return;
            QWidget *focus = QApplication::focusWidget();
            if(!focus || focus == alive.data() || alive->isAncestorOf(focus) || focus == alive->window())
                alive->setFocus(Qt::OtherFocusReason);
        });
    }

    if(generation){
        const int id = *chosen;
        const bool extension = id >= 0 && id != target.m_PasteCommandId;
        QTimer::singleShot(0, alive.data(), [alive, generation, id, extension](){
            if(alive) alive->CompleteContextMenu(generation, id, extension);
        });
    }
}

void EdgeWebView::CompleteContextMenu(int generation, int commandId, bool extension){
    if(EdgeInspectorTraceOn()){
        fprintf(stderr, "edge-menu: complete generation=%d command=%d held=%d outstanding=%d\n",
                generation, commandId, m_Impl->m_ContextMenu.Generation(),
                m_Impl->m_ContextMenu.HasOutstanding() ? 1 : 0);
        fflush(stderr);
    }
    if(!m_Impl->m_ContextMenu.Complete(generation)) return;
    FinishContextMenu(commandId, extension);
}

void EdgeWebView::FinishContextMenu(int commandId, bool extension){

    ComPtr<ICoreWebView2ContextMenuRequestedEventArgs> args = m_Impl->m_ContextMenuArgs;
    ComPtr<ICoreWebView2Deferral> deferral = m_Impl->m_ContextMenuDeferral;
    m_Impl->m_ContextMenuArgs.Reset();
    m_Impl->m_ContextMenuDeferral.Reset();
    CountedComplete(args.Get(), deferral.Get(), commandId, extension);
}

void EdgeWebView::CountedComplete(ICoreWebView2ContextMenuRequestedEventArgs *args,
                                  ICoreWebView2Deferral *deferral, int commandId, bool extension){
    QPointer<EdgeWebView> alive(this);
    m_Impl->m_ContextMenu.BeginFinish();
    if(args && commandId >= 0){
        ViewNode *vn = GetViewNode();
        const qint64 tab = vn ? static_cast<qint64>(vn->GetSerial()) : 0;
        const QPointer<ExtensionController> extensions = m_Impl->m_Extensions;
        if(SUCCEEDED(args->put_SelectedCommandId(commandId))){
            if(extension){
                QString page;
                ComPtr<ICoreWebView2ContextMenuTarget> target;
                LPWSTR uri = nullptr;
                if(SUCCEEDED(args->get_ContextMenuTarget(&target)) && target &&
                   SUCCEEDED(target->get_PageUri(&uri)) && uri){
                    page = QString::fromWCharArray(uri);
                    CoTaskMemFree(uri);
                }
                if(extensions) ExtensionHost::MenuPicked(extensions.data(), tab, page);
            }
        }
    }
    if(deferral) deferral->Complete();
    if(!alive) return;
    if(m_Impl->m_ContextMenu.EndFinish()){
        Retire();
    }
}

void EdgeWebView::setFocus(Qt::FocusReason reason){
    QWidget::setFocus(reason);
    if(m_Impl->m_Controller && !m_Impl->m_State.IsRetired())
        m_Impl->m_Controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
}

void EdgeWebView::TakeKeyboardBack(){
    const bool inspector = InspectorHoldsKeyboard();
    if(EdgeInspectorTraceOn()){
        fprintf(stderr, "edge-keyboard: TakeKeyboardBack backend=%d inspector=%d\n",
                m_Impl->m_HasFocus ? 1 : 0, inspector ? 1 : 0);
        fflush(stderr);
    }
    if(!m_Impl->m_HasFocus && !inspector) return;
    if(QWidget *top = window())
        ::SetFocus(reinterpret_cast<HWND>(top->winId()));
}

void EdgeWebView::HoldKeyboardForMenu(bool hold){
    m_Impl->m_MenuHoldsKeyboard = hold;
    if(hold) TakeKeyboardBack();
}

bool EdgeWebView::InspectorHoldsKeyboard() const {
    const HWND hwnd = reinterpret_cast<HWND>(m_Impl->m_InspectorWinId);
    if(!hwnd || !::IsWindow(hwnd)) return false;
    const HWND focus = ::GetFocus();
    return focus && (focus == hwnd || ::IsChild(hwnd, focus));
}

bool EdgeWebView::eventFilter(QObject *watched, QEvent *ev){
    if(watched && m_Impl && watched == m_Impl->m_WatchedTopLevel.data()){
        if(ev && ev->type() == QEvent::Move && !m_Impl->m_PositionNoticePending){
            m_Impl->m_PositionNoticePending = true;
            QTimer::singleShot(0, this, [this](){
                if(!m_Impl) return;
                m_Impl->m_PositionNoticePending = false;
                if(m_Impl->m_State.IsRetired() || !m_Impl->m_Controller) return;
                m_Impl->m_Controller->NotifyParentWindowPositionChanged();
            });
        }
        return QWidget::eventFilter(watched, ev);
    }

    if(watched == m_Impl->m_HostWindow && ev && ev->type() == QEvent::PlatformSurface && EdgeInspectorTraceOn()){
        const auto kind = static_cast<QPlatformSurfaceEvent*>(ev)->surfaceEventType();
        fprintf(stderr, "edge-inspector: host %s hwnd=%p\n",
                kind == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed ? "SurfaceAboutToBeDestroyed" : "SurfaceCreated",
                reinterpret_cast<void*>(m_Impl->m_HostWindow->winId()));
        fflush(stderr);
    }
    if(watched == m_Impl->m_HostWindow && ev && ev->type() == QEvent::PlatformSurface)
        m_Impl->m_HostPaintedSize = QSize();
    if(watched == m_Impl->m_HostWindow && ev && ev->type() == QEvent::Expose)
        PaintHostWindow();
    if(watched == m_Impl->m_HostWindow && ev && ev->type() == QEvent::MouseButtonPress)
        if(EdgeHostWindow *host = qobject_cast<EdgeHostWindow*>(m_Impl->m_HostWindow))
            host->TakeQtFocus();
    if(m_Impl && m_Impl->m_Composition && ev && ForwardMouseEvent(ev)) return true;
    return QWidget::eventFilter(watched, ev);
}

void EdgeWebView::PaintHostWindow(bool leavingClear){
    const bool clear = m_Impl->m_BaseBackgroundColor.isValid() &&
        m_Impl->m_BaseBackgroundColor.alpha() < 255;
    const bool layered = m_Impl->m_HostWindow &&
        m_Impl->m_HostWindow->format().alphaBufferSize() > 0;
    const bool resized = layered && m_Impl->m_HostWindow->size() != m_Impl->m_HostPaintedSize;
    if(!m_Impl->m_HostWindow || (m_Impl->m_Controller && !clear && !leavingClear && !resized) ||
       !m_Impl->m_HostWindow->isExposed() || m_Impl->m_HostWindow->size().isEmpty()) return;

    const QRect rect(QPoint(), m_Impl->m_HostWindow->size());
    const QColor color = m_Impl->m_BaseBackgroundColor.isValid()
        ? m_Impl->m_BaseBackgroundColor : Theme::Color(Theme::PageBackground);
    QBackingStore store(m_Impl->m_HostWindow);
    store.resize(rect.size());
    store.beginPaint(rect);
    {
        QPainter painter(store.paintDevice());
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.fillRect(rect, color);
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        if(!m_Impl->m_FailureText.isEmpty()){
            painter.setPen(color.lightness() < 128 ? Qt::white : Qt::black);
            const int margin = DeviceScale::FromDpi(16, logicalDpiY());
            const QRect box = rect.width() > margin * 2 ? rect.adjusted(margin, 0, -margin, 0) : rect;
            const bool fits = painter.boundingRect(box, Qt::AlignCenter | Qt::TextWordWrap,
                                                   m_Impl->m_FailureText).height() <= box.height();
            painter.drawText(box, (fits ? Qt::AlignCenter : Qt::AlignHCenter | Qt::AlignTop) | Qt::TextWordWrap,
                             m_Impl->m_FailureText);
        }
    }
    store.endPaint();
    store.flush(rect);
    m_Impl->m_HostPaintedSize = rect.size();
}

static EdgeInputLedger::Button LedgerButtonOf(Qt::MouseButton button){
    switch(button){
    case Qt::LeftButton:   return EdgeInputLedger::LeftButton;
    case Qt::RightButton:  return EdgeInputLedger::RightButton;
    case Qt::MiddleButton: return EdgeInputLedger::MiddleButton;
    case Qt::XButton1:     return EdgeInputLedger::XButton1;
    case Qt::XButton2:     return EdgeInputLedger::XButton2;
    default:               return EdgeInputLedger::NoButton;
    }
}

static int DownKindOf(Qt::MouseButton button){
    switch(button){
    case Qt::LeftButton:   return COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOWN;
    case Qt::RightButton:  return COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOWN;
    case Qt::MiddleButton: return COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_DOWN;
    case Qt::XButton1:
    case Qt::XButton2:     return COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_DOWN;
    default:               return -1;
    }
}

static int DoubleKindOf(Qt::MouseButton button){
    switch(button){
    case Qt::LeftButton:   return COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOUBLE_CLICK;
    case Qt::RightButton:  return COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOUBLE_CLICK;
    case Qt::MiddleButton: return COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_DOUBLE_CLICK;
    case Qt::XButton1:
    case Qt::XButton2:     return COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_DOUBLE_CLICK;
    default:               return -1;
    }
}

static int AnnouncedBy(int kind, unsigned int data){
    switch(kind){
    case COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOWN:
    case COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOUBLE_CLICK:
        return EdgeInputLedger::LeftButton;
    case COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOWN:
    case COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOUBLE_CLICK:
        return EdgeInputLedger::RightButton;
    case COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_DOWN:
    case COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_DOUBLE_CLICK:
        return EdgeInputLedger::MiddleButton;
    case COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_DOWN:
    case COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_DOUBLE_CLICK:
        return data == 1 ? EdgeInputLedger::XButton1
             : data == 2 ? EdgeInputLedger::XButton2 : EdgeInputLedger::NoButton;
    default:
        return EdgeInputLedger::NoButton;
    }
}

static_assert(EdgeMouseKeyLeft     == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_LEFT_BUTTON);
static_assert(EdgeMouseKeyRight    == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_RIGHT_BUTTON);
static_assert(EdgeMouseKeyShift    == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_SHIFT);
static_assert(EdgeMouseKeyControl  == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_CONTROL);
static_assert(EdgeMouseKeyMiddle   == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_MIDDLE_BUTTON);
static_assert(EdgeMouseKeyXButton1 == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_X_BUTTON1);
static_assert(EdgeMouseKeyXButton2 == COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_X_BUTTON2);

static int UpKindOf(Qt::MouseButton button){
    switch(button){
    case Qt::LeftButton:   return COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_UP;
    case Qt::RightButton:  return COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_UP;
    case Qt::MiddleButton: return COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_UP;
    case Qt::XButton1:
    case Qt::XButton2:     return COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_UP;
    default:               return -1;
    }
}

static unsigned int MouseDataOf(Qt::MouseButton button){
    switch(button){
    case Qt::XButton1: return 1;
    case Qt::XButton2: return 2;
    default:           return 0;
    }
}

void EdgeWebView::SendMouse(int kind, unsigned int data, const QPointF &pos,
                            Qt::KeyboardModifiers modifiers, Qt::MouseButtons buttons){
    if(!m_Impl->m_Composition) return;

    const qreal ratio = m_Impl->m_HostWindow ? m_Impl->m_HostWindow->devicePixelRatio() : 1.0;
    POINT point = {};
    point.x = static_cast<LONG>(qRound(pos.x() * ratio));
    point.y = static_cast<LONG>(qRound(pos.y() * ratio));

    unsigned int keys = EdgeMouseVirtualKeys
        (modifiers, buttons, m_Impl->m_Input.Forwarded() | AnnouncedBy(kind, data));

    if(kind == COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE){
        point = POINT{0, 0};
        keys = COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE;
        data = 0;
    }

    const HRESULT hr = m_Impl->m_Composition->SendMouseInput
        (static_cast<COREWEBVIEW2_MOUSE_EVENT_KIND>(kind),
         static_cast<COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS>(keys),
         data, point);
    if(kind != COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE || FAILED(hr))
        EdgeInputTrace("send kind=%d keys=%u at=%ld,%ld hr=0x%08lx",
                       kind, keys, point.x, point.y, static_cast<unsigned long>(hr));
}

void EdgeWebView::ApplyCursor(const QCursor &cursor){
    if(m_Impl->m_HostWindow) m_Impl->m_HostWindow->setCursor(cursor);
    if(m_Impl->m_Container) m_Impl->m_Container->setCursor(cursor);
}

void EdgeWebView::AbandonMouse(){
    const int owed = m_Impl->m_Input.Abandon();
    EdgeInputTrace("abandon owed=%d", owed);

    const QPointF pos = m_Impl->m_LastMousePos;
    if(owed){
        if(owed & EdgeInputLedger::LeftButton)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_UP, 0, pos, Qt::NoModifier, Qt::NoButton);
        if(owed & EdgeInputLedger::RightButton)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_UP, 0, pos, Qt::NoModifier, Qt::NoButton);
        if(owed & EdgeInputLedger::MiddleButton)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_UP, 0, pos, Qt::NoModifier, Qt::NoButton);
        if(owed & EdgeInputLedger::XButton1)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_UP, MouseDataOf(Qt::XButton1), pos, Qt::NoModifier, Qt::NoButton);
        if(owed & EdgeInputLedger::XButton2)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_X_BUTTON_UP, MouseDataOf(Qt::XButton2), pos, Qt::NoModifier, Qt::NoButton);

        SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE, 0, pos, Qt::NoModifier, Qt::NoButton);
    }

    GestureAborted();
}

void EdgeWebView::ShowGestureInProgress(){
    emit statusBarMessage(GestureStatusLine(m_RightGestureMap, tr("NoAction")));
}

void EdgeWebView::WheelEvent(QWheelEvent *ev){
    if(m_Impl && m_Impl->m_Composition) ForwardMouseEvent(ev);
    ev->setAccepted(true);
}

bool EdgeWebView::ForwardMouseEvent(QEvent *ev){
    m_Impl->m_Input.SetReady(m_Impl->m_Composition && visible());

    switch(ev->type()){
    case QEvent::MouseButtonDblClick:
        return true;
    case QEvent::MouseButtonPress: {
        QMouseEvent *me = static_cast<QMouseEvent*>(ev);
        m_Impl->m_LastMousePos = me->position();
        const EdgeInputLedger::Button button = LedgerButtonOf(me->button());

        QString name;
        Application::AddModifiersToString(name, me->modifiers());
        Application::AddMouseButtonsToString(name, me->buttons() & ~me->button());
        Application::AddMouseButtonToString(name, me->button());
        const QString action = m_MouseMap.value(name);
        const bool hostWants = !action.isEmpty() && CanCompleteAction(action);

        if(!hostWants && me->button() == Qt::RightButton){
            m_Impl->m_MenuHit.reset();
            const quint64 press = ++m_Impl->m_MenuHitPress;
            m_Impl->m_MenuHitLoad = LoadSerial();
            QPointer<EdgeWebView> alive(this);
            CallWithHitElement(me->position().toPoint(), [alive, press](SharedWebElement found){
                if(alive && alive->m_Impl->m_MenuHitPress == press) alive->m_Impl->m_MenuHit = found;
            });
        }

        if(!hostWants && m_EnableRightGestureLocal && me->button() == Qt::RightButton &&
           m_Impl->m_Input.Hold(button)){
            m_Impl->m_Clicks.Reset();
            GestureStarted(me->position().toPoint());
            EdgeInputTrace("press held button=%d forwarded=%d consumed=%d kept=%d qt=%d",
                           int(button), m_Impl->m_Input.Forwarded(), m_Impl->m_Input.Consumed(), m_Impl->m_Input.Kept(), int(QGuiApplication::mouseButtons()));
            return true;
        }

        const EdgeInputLedger::Send send = m_Impl->m_Input.Press(button, hostWants);

        const bool doubled = m_Impl->m_Clicks.Press(
            me->button(), me->timestamp(), me->position(),
            QGuiApplication::styleHints()->mouseDoubleClickInterval(),
            QGuiApplication::styleHints()->mouseDoubleClickDistance(),
            send == EdgeInputLedger::Send::ToBackend);
        EdgeInputTrace("press button=%d host=%d send=%d double=%d forwarded=%d consumed=%d kept=%d qt=%d",
                       int(button), hostWants ? 1 : 0, int(send), doubled ? 1 : 0, m_Impl->m_Input.Forwarded(), m_Impl->m_Input.Consumed(), m_Impl->m_Input.Kept(), int(QGuiApplication::mouseButtons()));

        if(send == EdgeInputLedger::Send::ToBackend){
            const int kind = doubled ? DoubleKindOf(me->button())
                                     : DownKindOf(me->button());
            if(kind >= 0)
                SendMouse(kind, MouseDataOf(me->button()), me->position(), me->modifiers(), me->buttons());
            return true;
        }
        if(hostWants){
            if(const int kept = m_Impl->m_Input.Kept()){
                m_Impl->m_Input.Drop(kept);
                GestureAborted();
            }
            if((me->buttons() | me->button()) & Qt::RightButton) View::ConsumeRightButton();
            View::TriggerAction(action);
            return true;
        }
        return false;
    }
    case QEvent::MouseButtonRelease: {
        QMouseEvent *me = static_cast<QMouseEvent*>(ev);
        m_Impl->m_LastMousePos = me->position();
        const EdgeInputLedger::Button button = LedgerButtonOf(me->button());

        if(m_Impl->m_Input.Kept() & button) emit statusBarMessage(QString());

        if((m_Impl->m_Input.Kept() & button) && !m_Gesture.isEmpty()){
            m_Impl->m_Input.Drop(button);
            EdgeInputTrace("release gesture button=%d", int(button));
            GestureFinished(me->position().toPoint(), me->button());
            return true;
        }

        const EdgeInputLedger::Send released = m_Impl->m_Input.Release(button);
        EdgeInputTrace("release button=%d send=%d forwarded=%d consumed=%d kept=%d qt=%d",
                       int(button), int(released), m_Impl->m_Input.Forwarded(), m_Impl->m_Input.Consumed(), m_Impl->m_Input.Kept(), int(QGuiApplication::mouseButtons()));
        switch(released){
        case EdgeInputLedger::Send::DownThenUp: {
            const int down = DownKindOf(me->button());
            const int up   = UpKindOf(me->button());
            if(down >= 0)
                SendMouse(down, MouseDataOf(me->button()), me->position(), me->modifiers(),
                          me->buttons() | me->button());
            if(up >= 0)
                SendMouse(up, MouseDataOf(me->button()), me->position(), me->modifiers(), me->buttons());
            GestureAborted();
            break;
        }
        case EdgeInputLedger::Send::ToBackend: {
            const int kind = UpKindOf(me->button());
            if(kind >= 0)
                SendMouse(kind, MouseDataOf(me->button()), me->position(), me->modifiers(), me->buttons());
            break;
        }
        case EdgeInputLedger::Send::Nothing:
            break;
        }
        return true;
    }
    case QEvent::MouseMove: {
        QMouseEvent *me = static_cast<QMouseEvent*>(ev);
        m_Impl->m_LastMousePos = me->position();

        if(m_Impl->m_Input.Kept()){
            GestureMoved(me->position().toPoint());
            ShowGestureInProgress();
        }

        if(m_Impl->m_Input.Move() == EdgeInputLedger::Send::ToBackend)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE, 0,
                      me->position(), me->modifiers(), me->buttons());
        return true;
    }
    case QEvent::Wheel: {
        QWheelEvent *we = static_cast<QWheelEvent*>(ev);

        QString name;
        if(Application::WheelIsVertical(we)){
            Application::AddModifiersToString(name, we->modifiers());
            Application::AddMouseButtonsToString(name, we->buttons());
            Application::AddWheelDirectionToString(name, Application::WheelWentUp(we));
        }
        const QString action = name.isEmpty() ? QString() : m_MouseMap.value(name);
        if(!action.isEmpty() && CanCompleteAction(action)){
            if(const int kept = m_Impl->m_Input.Kept()){
                m_Impl->m_Input.Drop(kept);
                GestureAborted();
            }
            View::TriggerAction(action);
            return true;
        }

        if(m_Impl->m_Input.Wheel() != EdgeInputLedger::Send::ToBackend) return true;

        const QPoint angle = Application::WheelAngle(we);
        if(angle.y() != 0)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_WHEEL,
                      static_cast<unsigned int>(angle.y()),
                      we->position(), we->modifiers(), we->buttons());
        if(angle.x() != 0)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_HORIZONTAL_WHEEL,
                      static_cast<unsigned int>(EdgeHorizontalWheelData(angle.x())),
                      we->position(), we->modifiers(), we->buttons());
        return true;
    }
    case QEvent::Enter:
        m_Impl->m_Input.Enter();
        return false;
    case QEvent::Leave:
        if(m_Impl->m_Input.Leave() == EdgeInputLedger::Send::ToBackend)
            SendMouse(COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE, 0, m_Impl->m_LastMousePos,
                      Qt::NoModifier, Qt::NoButton);
        return false;
    case QEvent::UngrabMouse:
        AbandonMouse();
        return false;
    case QEvent::WindowDeactivate:
        if(!isActiveWindow()) AbandonMouse();
        return false;
    default:
        return false;
    }
}

#endif
