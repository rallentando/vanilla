#include "switch.hpp"
#include "const.hpp"
#include "theme.hpp"

#include "receiver.hpp"

#include <QApplication>
#include <initializer_list>
#include <QLineEdit>
#include <QHideEvent>
#include <QShowEvent>
#include <QKeyEvent>
#include <QClipboard>
#include <QMimeData>
#include <QRegularExpression>
#include <QContextMenuEvent>
#include <QMenu>
#include <QFocusEvent>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QWheelEvent>
#include <QTimerEvent>
#include <QPointer>
#include <QScreen>
#include <QLocalServer>
#include <QLocalSocket>
#include "searchsuggest.hpp"
#include "actiontext.hpp"
#include <QDomElement>
#include <QFileInfo>
#include <QUrl>
#include <QUrlQuery>

#include "application.hpp"
#include "mainwindow.hpp"
#include "treebank.hpp"
#include "gadgets.hpp"
#include "blurbehind.hpp"
#include "settingspage.hpp"
#include "settingsschema.hpp"
#include "view.hpp"
#include "commandmap.hpp"
#include "dialog.hpp"
#include "commandframe.hpp"
#include "editmenu.hpp"
#include "nodepreview.hpp"
#include "menuschema.hpp"

void Receiver::OpenTargetWhenFocused(const TargetArgs &target, QWidget *view){
    const quint64 request = ++m_TargetRequest;
    const QPointer<Receiver> self(this);
    const QPointer<QWidget> base = view;
    const auto connection = std::make_shared<QMetaObject::Connection>();
    const auto open = [self, target, request, connection](){
        QObject::disconnect(*connection);
        if(!self || self->m_TargetRequest != request) return;
        if(target.nodes.isEmpty() && !LiveTarget(target, self->m_TreeBank)) return;
        self->OpenTarget(target);
    };
    *connection = connect(qApp, &QApplication::focusChanged, this,
                          [base, open](QWidget*, QWidget *now){
        if(base && now && (now == base || base->isAncestorOf(now)))
            QTimer::singleShot(0, open);
    });
    QTimer::singleShot(500, this, open);
}

Receiver::TargetTables Receiver::CurrentTargetTables(const TargetArgs &target){
    TargetTables tables;
    tables.link = View::GetLinkMenu();
    tables.image = View::GetImageMenu();
    tables.selection = View::GetSelectionMenu();
    tables.media = View::GetMediaMenu();
    tables.field = View::GetTextMenu();
    QStringList parts;
    if(target.nodeTable.isEmpty() || target.nodeTable == QStringLiteral("TableNodeMenu"))
        parts << QStringLiteral("TableNodeMenu") << QStringLiteral("TableSelectionMenu") << QStringLiteral("TableMenu");
    else
        parts << target.nodeTable;
    QStringList names;
    for(const QString &part : std::as_const(parts))
        if(const MenuSchema::Table *table = MenuSchema::Find(part))
            names << MenuSchema::Current(Application::GlobalSettings(), *table);
    tables.node = names.join(QLatin1Char(','));
    tables.engines = Page::SearchEngineNames();
    for(const auto &command : Application::ExternalCommands()) tables.commands << command.first;
    return tables;
}

void Receiver::OpenTarget(const TargetArgs &target){
    if(TargetRows(target, CurrentTargetTables(target), QString()).isEmpty()){
        OpenCommand();
        return;
    }
    if(isVisible()) Dismiss();
    m_Target = target;
    m_Target.idle = IdleActions(m_Target);
    const quint64 request = ++m_TargetRequest;
    InitializeDisplay(Target);
    m_LineEdit->SetTag(m_Target.nodes.isEmpty() ? TargetTag(m_Target) : NodeTag(m_Target));

    if(!m_Target.selection.isEmpty() && m_Target.selectionHtml.isEmpty()){
        if(const SharedView view = LiveTarget(m_Target, m_TreeBank)){
            const QPointer<Receiver> self(this);
            view->CallWithSelectedHtml([self, request](QString html){
                if(self) self->TakeSelectionHtml(request, html);
            });
        }
    }
}

void Receiver::TakeSelectionHtml(quint64 request, const QString &html){
    if(m_TargetRequest != request) return;
    m_Target.selectionHtml = html;
    m_Target.idle = IdleActions(m_Target);
    for(SuggestRow &row : m_Rows)
        if(row.serial == quint64(TargetSelection) && row.kind == SuggestRow::TargetAction)
            row.enabled = !m_Target.idle.contains(row.text);
    update();
}

ViewNode *Receiver::HeldNode(quint64 serial){
    if(!serial) return nullptr;
    for(ViewNode *root : { TreeBank::GetViewRoot(), TreeBank::GetTrashRoot() }){
        if(!root) continue;
        foreach(Node *nd, root->GetDescendants())
            if(nd->IsViewNode() && nd->GetSerial() == serial) return nd->ToViewNode();
    }
    return nullptr;
}

QString Receiver::NodeTag(const TargetArgs &target){
    static const int length = 25;
    ViewNode *first = target.nodes.isEmpty() ? nullptr : HeldNode(target.nodes.first());
    QString title = first ? first->GetTitle().simplified() : QString();
    if(title.length() > length) title = title.left(length) + QStringLiteral("...");
    const QString part = TargetPartName(TargetNode);
    if(target.nodes.length() > 1) return part + QStringLiteral(" ") + tr("%n tab(s)", nullptr, target.nodes.length());
    return part + QStringLiteral(" ") + title;
}

namespace {
    QStringList Names(std::initializer_list<const char*> names){
        QStringList list;
        list.reserve(int(names.size()));
        for(const char *name : names) list << QLatin1String(name);
        return list;
    }
    QStringList OpenVariants(const QString &what){
        QStringList names;
        for(const char *where : { "InNewViewNode", "InNewDirectory", "OnRoot" })
            for(const char *how : { "", "Foreground", "Background", "ThisWindow", "NewWindow" })
                names << QStringLiteral("Open") + what + QLatin1String(where) + QLatin1String(how);
        return names;
    }
    const QStringList &TargetLinkActions(){
        static const QStringList names = Names({
            "LoadLink", "OpenLink", "DownloadLink", "CopyLinkUrl", "CopyLinkHtml",
            "OpenLinkWithDefault" }) + OpenVariants(QString());
        return names;
    }
    const QStringList &TargetImageActions(){
        static const QStringList names = Names({
            "LoadImage", "OpenImage", "DownloadImage", "CopyImage", "CopyImageUrl",
            "CopyImageHtml", "OpenImageWithDefault" }) + OpenVariants(QStringLiteral("Image"));
        return names;
    }
    const QStringList &TargetMediaActions(){
        static const QStringList names = Names({
            "ToggleMediaPlayPause", "ToggleMediaMute", "ToggleMediaLoop", "ToggleMediaControls",
            "LoadMedia", "OpenMedia", "DownloadMedia", "CopyMediaUrl", "CopyMediaHtml",
            "OpenMediaWithDefault" }) + OpenVariants(QStringLiteral("Media"));
        return names;
    }
    const QStringList &TargetElementActions(){
        static const QStringList names = Names({
            "ClickElement", "FocusElement", "HoverElement" });
        return names;
    }
    const QStringList &TargetFieldActions(){
        static const QStringList names = Names({
            "Undo", "Redo", "Cut", "Paste", "SelectAll" });
        return names;
    }
    const QStringList &TargetSelectionActions(){
        static const QStringList names = Names({
            "Copy", "CopySelectedHtml", "OpenTextSeeker", "OpenAllUrl", "SaveAllUrl",
            "OpenAllImage", "SaveAllImage", "OpenTextAsUrl", "SaveTextAsUrl" });
        return names;
    }
    const QStringList &TargetNodeActions(){
        static const QStringList names = Names({
            "OpenNode", "OpenNodeOnNewWindow", "OpenNodeWithDefault", "RenameNode", "CopyNodeUrl",
            "CopyNodeTitle", "CopyNodeAsLink", "CloneNode", "ReloadNode", "CutNode", "CopyNode",
            "PasteNode", "NewNode", "MakeDirectory", "MakeDirectoryWithSelectedNode",
            "MakeDirectoryWithSameDomainNode", "DeleteNode", "DeleteRightNode", "DeleteLeftNode",
            "DeleteOtherNode", "TogglePinNode" });
        return names;
    }
    const QStringList &TargetTrashActions(){
        static const QStringList names = Names({
            "RestoreNode", "OpenNode", "OpenNodeWithDefault", "CopyNodeUrl", "CopyNodeTitle",
            "CopyNodeAsLink", "DeleteNode" });
        return names;
    }

    QString TargetFileName(const QUrl &url, bool query){
        QStringList list = url.toString().split(QLatin1Char('/'));
        QString name;
        while(name.isEmpty() && !list.isEmpty()) name = list.takeLast();
        if(query){
            list = name.split(QLatin1Char('?'));
            name.clear();
            while(name.isEmpty() && !list.isEmpty()) name = list.takeFirst();
        }
        return name;
    }

    bool HoldsAddress(const QString &text){
        static const QRegularExpression separators(QStringLiteral("[<>{}()\"`'^|\\s\\\\]+"));
        static const QRegularExpression marks(QStringLiteral("[/:.]"));
        int asked = 0;
        for(const QString &word : text.split(separators, Qt::SkipEmptyParts)){
            if(!word.contains(marks)) continue;
            if(++asked > 200 || !Page::ExtractUrlsFromText(word).isEmpty()) return true;
        }
        return false;
    }
}

QStringList Receiver::IdleActions(const TargetArgs &target){
    QStringList idle;
    if(!target.nodes.isEmpty()){
        QList<ViewNode*> nodes;
        for(const quint64 serial : target.nodes)
            if(ViewNode *vn = HeldNode(serial)) nodes << vn;
        bool page = false;
        bool view = false;
        for(ViewNode *vn : std::as_const(nodes)){
            if(vn->IsDirectory()) continue;
            page = true;
            if(vn->GetView()) view = true;
        }
        if(!page) idle << Names({ "OpenNode", "OpenNodeOnNewWindow", "OpenNodeWithDefault",
                                  "CopyNodeUrl", "CopyNodeAsLink", "TogglePinNode" });
        if(!view) idle << QStringLiteral("ReloadNode");
        if(!TreeBank::HasClipboardNodes()) idle << QStringLiteral("PasteNode");
        if(target.trash || nodes.isEmpty()) return idle;
        const ViewNode *first = nodes.first();
        if(Node::SiblingsToClose(first, 1).isEmpty())  idle << QStringLiteral("DeleteRightNode");
        if(Node::SiblingsToClose(first, -1).isEmpty()) idle << QStringLiteral("DeleteLeftNode");
        if(Node::SiblingsToClose(first, 0).isEmpty())  idle << QStringLiteral("DeleteOtherNode");
        QSet<QString> hosts;
        for(Node *nd : first->GetSiblings())
            if(!nd->IsDirectory()) hosts << nd->GetUrl().host();
        if(hosts.size() <= 1) idle << QStringLiteral("MakeDirectoryWithSameDomainNode");
        return idle;
    }
    if(!target.selection.isEmpty()){
        const QString &html = target.selectionHtml;
        if(html.isEmpty()) idle << QStringLiteral("CopySelectedHtml");
        if(Page::ExtractUrlsFromHtml(html, target.base, Page::HaveReference).isEmpty())
            idle << Names({ "OpenAllUrl", "SaveAllUrl" });
        if(Page::ExtractUrlsFromHtml(html, target.base, Page::HaveSource).isEmpty())
            idle << Names({ "OpenAllImage", "SaveAllImage" });
        if(!HoldsAddress(target.selection))
            idle << Names({ "OpenTextAsUrl", "SaveTextAsUrl" });
    }
    if(target.element && target.element->IsEditableElement()){
        const QMimeData *data = QApplication::clipboard()->mimeData();
        if(!data || data->formats().isEmpty()) idle << QStringLiteral("Paste");
    }
    return idle;
}

bool Receiver::TargetHits(const QString &action){
    return action == QStringLiteral("CopyImage") || TargetElementActions().contains(action);
}

bool Receiver::IsSameTarget(const WebElement &held, const WebElement &found){
    if(found.IsNull()) return false;
    if(!held.XPath().isEmpty()) return found.XPath() == held.XPath();
    if(held.LinkUrl().isEmpty() && held.ImageUrl().isEmpty()) return false;
    return found.LinkUrl() == held.LinkUrl() && found.ImageUrl() == held.ImageUrl();
}

bool Receiver::IsSameField(const WebElement &held, const WebElement &found){
    if(found.IsNull()) return false;
    if(!held.XPath().isEmpty()) return found.XPath() == held.XPath();
    return found.IsFocusedField();
}

QString Receiver::TargetPartName(TargetPart part){
    switch(part){
    case TargetLink:      return tr("Link");
    case TargetImage:     return tr("Image");
    case TargetMedia:     return tr("Video and audio");
    case TargetSelection: return tr("Selection");
    case TargetElement:   return tr("Element");
    case TargetNode:      return tr("Tab");
    case TargetField:     return tr("Text field");
    case TargetFile:      return tr("File");
    }
    return QString();
}

QString Receiver::TargetTag(const TargetArgs &target){
    static const int length = 25;
    const auto cut = [](QString text){
        text = text.simplified();
        return text.length() > length ? text.left(length) + QStringLiteral("...") : text;
    };
    if(target.files.length() > 1)
        return TargetPartName(TargetFile) + QStringLiteral(" ") + tr("%n item(s)", nullptr, target.files.length());
    if(!target.files.isEmpty()){
        const QString path = target.files.first().toLocalFile();
        const QString name = QFileInfo(path).fileName();
        return TargetPartName(TargetFile) + QStringLiteral(" ") + cut(name.isEmpty() ? path : name);
    }
    const QUrl link = target.element ? target.element->LinkUrl() : QUrl();
    const QUrl image = target.element ? target.element->ImageUrl() : QUrl();
    if(!image.isEmpty())
        return TargetPartName(target.playable ? TargetMedia : TargetImage) + QStringLiteral(" ") + cut(TargetFileName(image, true));
    if(!link.isEmpty()) return TargetPartName(TargetLink) + QStringLiteral(" ") + cut(TargetFileName(link, false));
    if(!target.selection.isEmpty())
        return TargetPartName(TargetSelection) + QStringLiteral(" 「") + cut(target.selection) + QStringLiteral("」");
    if(target.element && target.element->IsEditableElement())
        return TargetPartName(TargetField);
    if(target.element && !target.element->XPath().isEmpty())
        return TargetPartName(TargetElement) + QStringLiteral(" ") + target.element->TagName().toLower();
    return QString();
}

Receiver::SuggestRows Receiver::TargetRows(const TargetArgs &target, const TargetTables &tables,
                                           const QString &typed){
    const QString wanted = typed.trimmed();
    SuggestRows rows;
    const auto add = [&](TargetPart part, SuggestRow::Kind kind, const QString &name,
                         const QString &title, const QString &key){
        if(!wanted.isEmpty() && !title.contains(wanted, Qt::CaseInsensitive) &&
           !name.contains(wanted, Qt::CaseInsensitive)) return;
        for(const SuggestRow &row : std::as_const(rows))
            if(row.kind == kind && row.serial == quint64(part) && row.text == name) return;
        SuggestRow row{ SuggestRow::Commands, kind, title, QString(), name, quint64(part),
                        QIcon(), TargetPartName(part), key, QStringList() };
        row.enabled = !target.idle.contains(kind == SuggestRow::TargetCommand && part == TargetNode
                                            ? QStringLiteral("OpenNodeWithDefault") : name);
        rows << row;
    };
    const auto action = [&](TargetPart part, const QString &name){
        add(part, SuggestRow::TargetAction, name, ActionText::MenuLabel(name), QString());
    };
    const auto commands = [&](TargetPart part, const QUrl &url){
        for(const QString &command : tables.commands)
            add(part, SuggestRow::TargetCommand, command, command, url.toString());
    };
    const auto engines = [&](){
        for(const QString &engine : tables.engines)
            add(TargetSelection, SuggestRow::TargetSearch, engine,
                CommandLabel(engine).isEmpty() ? engine : CommandLabel(engine), QString());
    };
    const auto part = [&](TargetPart part, const QString &table, const QString &other,
                          const QStringList &allowed, const QString &withDefault, const QUrl &url){
        for(const QString &name : table.split(QLatin1Char(','), Qt::SkipEmptyParts)){
            if(name == other){
                action(part, withDefault);
                commands(part, url);
            } else if(allowed.contains(name)){
                action(part, name);
            }
        }
        for(const QString &name : allowed) action(part, name);
        commands(part, url);
    };

    if(!target.nodes.isEmpty()){
        const QStringList &allowed = target.trash ? TargetTrashActions() : TargetNodeActions();
        const auto node = [&](const QString &name){
            if(allowed.contains(name))
                add(TargetNode, SuggestRow::TargetAction, name, MenuSchema::Label(name), QString());
        };
        const auto nodeCommands = [&](){
            for(const QString &command : tables.commands)
                add(TargetNode, SuggestRow::TargetCommand, command, command, QString());
        };
        for(const QString &name : tables.node.split(QLatin1Char(','), Qt::SkipEmptyParts)){
            if(name == QStringLiteral("OpenNodeWithOtherBrowser")){
                node(QStringLiteral("OpenNodeWithDefault"));
                nodeCommands();
            } else if(name == QStringLiteral("DeleteNodesTogether")){
                node(QStringLiteral("DeleteRightNode"));
                node(QStringLiteral("DeleteLeftNode"));
                node(QStringLiteral("DeleteOtherNode"));
            } else {
                node(name);
            }
        }
        for(const QString &name : allowed) node(name);
        nodeCommands();
        return rows;
    }

    if(!target.files.isEmpty()){
        action(TargetFile, QStringLiteral("OpenInNewViewNode"));
        action(TargetFile, QStringLiteral("OpenInNewViewNodeNewWindow"));
        add(TargetFile, SuggestRow::TargetAction, QStringLiteral("OpenFileWithDefault"),
            tr("OpenFileWithDefault"), QString());
        commands(TargetFile, QUrl());
        for(const QString &name : OpenVariants(QString())) action(TargetFile, name);
        return rows;
    }

    const QUrl link = target.element ? target.element->LinkUrl() : QUrl();
    const QUrl image = target.element ? target.element->ImageUrl() : QUrl();
    if(!link.isEmpty())
        part(TargetLink, tables.link, QStringLiteral("OpenLinkWithOtherBrowser"),
             TargetLinkActions(), QStringLiteral("OpenLinkWithDefault"), link);
    if(!image.isEmpty() && !target.playable)
        part(TargetImage, tables.image, QStringLiteral("OpenImageWithOtherBrowser"),
             TargetImageActions(), QStringLiteral("OpenImageWithDefault"), image);
    if(!image.isEmpty() && target.playable)
        part(TargetMedia, tables.media, QStringLiteral("OpenMediaWithOtherBrowser"),
             TargetMediaActions(), QStringLiteral("OpenMediaWithDefault"), image);
    if(target.element && target.element->IsEditableElement()){
        for(const QString &name : tables.field.split(QLatin1Char(','), Qt::SkipEmptyParts))
            if(TargetFieldActions().contains(name)) action(TargetField, name);
        for(const QString &name : TargetFieldActions()) action(TargetField, name);
    }
    if(!target.selection.isEmpty()){
        for(const QString &name : tables.selection.split(QLatin1Char(','), Qt::SkipEmptyParts)){
            if(name == QStringLiteral("SearchMenu")) engines();
            else if(TargetSelectionActions().contains(name)) action(TargetSelection, name);
        }
        for(const QString &name : TargetSelectionActions()) action(TargetSelection, name);
        engines();
    }
    if(target.element && (!target.element->XPath().isEmpty() || !link.isEmpty() || !image.isEmpty())){
        for(const QString &name : TargetElementActions()) action(TargetElement, name);
        action(TargetElement, QStringLiteral("InspectElement"));
    }
    return rows;
}

bool Receiver::IsLiveTarget(const View *held, const View *nodeView, const View *current,
                            quint64 heldLoad, quint64 loadNow){
    return held && nodeView == held && current == held && loadNow == heldLoad;
}

SharedView Receiver::LiveTarget(const TargetArgs &target, TreeBank *bank){
    const SharedView view = target.view.lock();
    if(!view || !bank || !TreeBank::IsLive(bank)) return SharedView();
    ViewNode *node = TreeBank::TabOfSerial(target.node);
    return IsLiveTarget(view.get(), node ? node->GetView() : nullptr, bank->GetCurrentView().get(),
                        target.loadSerial, view->LoadSerial())
        ? view : SharedView();
}

void Receiver::RunTargetRow(const SuggestRow &row){
    const TargetArgs target = m_Target;
    const QPointer<TreeBank> bank = m_TreeBank;
    hide();
    const quint64 request = m_TargetRequest;
    if(!target.nodes.isEmpty()){
        RunNodeRow(row, target, request);
        return;
    }
    if(!target.files.isEmpty()){
        RunFileRow(row, target, bank);
        return;
    }
    const SharedView view = LiveTarget(target, bank);
    if(!view) return;

    switch(row.kind){
    case SuggestRow::TargetCommand:
        Application::RunExternalCommand(row.text, QUrl(row.key));
        return;
    case SuggestRow::TargetSearch:
        if(QObject *page = view->page())
            QMetaObject::invokeMethod(page, "OpenInNew", Q_ARG(QString, row.text), Q_ARG(QString, target.selection));
        return;
    case SuggestRow::TargetAction:
        break;
    default:
        return;
    }

    if(row.serial == quint64(TargetField) && target.element){
        const QPointer<Receiver> self(this);
        const QString name = row.text;
        view->CallWithHitElement(target.hitPos, [self, bank, target, request, name](SharedWebElement found){
            if(!self || self->m_TargetRequest != request) return;
            const SharedView again = LiveTarget(target, bank);
            if(!again || !found || !IsSameField(*target.element, *found)) return;
            again->setFocus();
            if(!target.element->XPath().isEmpty()) found->SetFocus();
            again->TriggerAction(name);
        });
        return;
    }
    if(row.serial == quint64(TargetSelection)){
        Page *page = view->base() ? view->base()->findChild<Page*>() : nullptr;
        const auto still = [target, bank](){ return LiveTarget(target, bank) != nullptr;};
        const QString &text = target.selection;
        const QString &html = target.selectionHtml;
        if(row.text == QStringLiteral("Copy")){
            QApplication::clipboard()->setText(text);
        } else if(row.text == QStringLiteral("CopySelectedHtml")){
            if(!html.isEmpty()) QApplication::clipboard()->setText(html);
        } else if(row.text == QStringLiteral("OpenTextSeeker")){
            OpenTextSeeker(nullptr, text);
        } else if(!page){
            return;
        } else if(row.text == QStringLiteral("OpenTextAsUrl")){
            page->OpenHeldUrls(Page::AddressesOfText, text, target.base, still);
        } else if(row.text == QStringLiteral("SaveTextAsUrl")){
            page->SaveHeldUrls(Page::AddressesOfText, text, target.base);
        } else if(html.isEmpty()){
            return;
        } else if(row.text == QStringLiteral("OpenAllUrl")){
            page->OpenHeldUrls(Page::LinksOfHtml, html, target.base, still);
        } else if(row.text == QStringLiteral("OpenAllImage")){
            page->OpenHeldUrls(Page::ImagesOfHtml, html, target.base, still);
        } else if(row.text == QStringLiteral("SaveAllUrl")){
            page->SaveHeldUrls(Page::LinksOfHtml, html, target.base);
        } else if(row.text == QStringLiteral("SaveAllImage")){
            page->SaveHeldUrls(Page::ImagesOfHtml, html, target.base);
        }
        return;
    }
    if(!target.element) return;

    if(TargetHits(row.text)){
        const QPointer<Receiver> self(this);
        const QString name = row.text;
        view->CallWithHitElement(target.hitPos, [self, bank, target, request, name](SharedWebElement found){
            if(!self || self->m_TargetRequest != request) return;
            const SharedView again = LiveTarget(target, bank);
            if(!again || !found || !IsSameTarget(*target.element, *found)) return;
            if(name == QStringLiteral("FocusElement")){
                again->setFocus();
                found->SetFocus();
                return;
            }
            again->TriggerAction(name, QVariant::fromValue(found));
        });
        return;
    }
    view->TriggerAction(row.text, QVariant::fromValue(target.element));
}

void Receiver::RunFileRow(const SuggestRow &row, const TargetArgs &target, QPointer<TreeBank> bank){
    const WeakView held = target.view;
    const auto still = [held, bank](){
        const SharedView view = held.lock();
        return view && bank && TreeBank::IsLive(bank) && bank->GetCurrentView() == view;
    };
    if(!still()) return;
    const SharedView view = held.lock();
    Page *page = qobject_cast<Page*>(view->page());
    if(!page) return;
    if(row.kind == SuggestRow::TargetCommand)
        page->OpenHeldFiles(QStringLiteral("OpenWithCommand"), row.text, target.files, still);
    else if(row.kind == SuggestRow::TargetAction)
        page->OpenHeldFiles(row.text, QString(), target.files, still);
}

void Receiver::RunNodeRow(const SuggestRow &row, const TargetArgs &target, quint64 request){
    const QPointer<Receiver> self(this);
    const QPointer<TreeBank> bank = m_TreeBank;
    const QList<quint64> serials = target.nodes;
    const bool trash = target.trash;
    const QString name = row.text;
    const bool command = row.kind == SuggestRow::TargetCommand;
    TreeBank::WhenItMayChange([self, request, bank, serials, trash, name, command](){
        if(!self || self->m_TargetRequest != request) return;
        if(!bank || !TreeBank::IsLive(bank)) return;
        QList<ViewNode*> nodes;
        for(const quint64 serial : serials){
            ViewNode *vn = HeldNode(serial);
            if(vn && TreeBank::IsTrash(vn) == trash) nodes << vn;
        }
        if(nodes.isEmpty()) return;
        ViewNode *first = nodes.first();
        NodeList all;
        QList<quint64> held;
        for(ViewNode *vn : std::as_const(nodes)){ all << vn; held << vn->GetSerial();}
        QList<ViewNode*> pages;
        for(ViewNode *vn : std::as_const(nodes)) if(!vn->IsDirectory()) pages << vn;

        if(command){
            for(ViewNode *vn : std::as_const(pages)) Application::RunExternalCommand(name, vn->GetUrl());
        } else if(name == QStringLiteral("OpenNode")){
            if(pages.isEmpty()) return;
            if(trash) TreeBank::RestoreBeside(pages.first(), bank->GetCurrentViewNode());
            bank->SetCurrent(pages.first());
        } else if(name == QStringLiteral("OpenNodeOnNewWindow")){
            if(pages.isEmpty()) return;
            bank->NewWindow()->GetTreeBank()->SetCurrent(pages.first());
        } else if(name == QStringLiteral("OpenNodeWithDefault")){
            for(ViewNode *vn : std::as_const(pages)) Application::OpenUrlWithDefaultBrowser(vn->GetUrl());
        } else if(name == QStringLiteral("CopyNodeUrl")){
            QStringList urls;
            for(ViewNode *vn : std::as_const(pages)) urls << vn->GetUrl().toString();
            if(urls.isEmpty()) return;
            QApplication::clipboard()->setText(urls.join(QLatin1Char('\n')));
        } else if(name == QStringLiteral("TogglePinNode")){
            NodeList tabs;
            for(ViewNode *vn : std::as_const(pages)) tabs << vn;
            TreeBank::TogglePinned(tabs);
        } else if(name == QStringLiteral("CopyNodeTitle")){
            QStringList titles;
            for(ViewNode *vn : std::as_const(nodes)) titles << vn->GetTitle();
            QApplication::clipboard()->setText(titles.join(QLatin1Char('\n')));
        } else if(name == QStringLiteral("CopyNodeAsLink")){
            QString html;
            for(ViewNode *vn : std::as_const(pages))
                html += QStringLiteral("<a href=\"%1\">%2</a>\n")
                    .arg(QString::fromUtf8(vn->GetUrl().toEncoded()), vn->GetTitle());
            if(html.isEmpty()) return;
            QApplication::clipboard()->setText(html);
        } else if(name == QStringLiteral("CutNode") || name == QStringLiteral("CopyNode")){
            TreeBank::SetClipboardNodes(all, name == QStringLiteral("CutNode"));
        } else if(name == QStringLiteral("PasteNode")){
            TreeBank::PasteClipboardNodes(first->GetParent(), first);
        } else if(name == QStringLiteral("RenameNode")){
            bank->RenameNode(first);
        } else if(name == QStringLiteral("CloneNode")){
            for(ViewNode *vn : std::as_const(nodes)) bank->CloneViewNode(vn);
        } else if(name == QStringLiteral("ReloadNode")){
            for(ViewNode *vn : std::as_const(pages))
                if(View *view = vn->GetView()) view->TriggerAction(Page::_Reload);
        } else if(name == QStringLiteral("NewNode")){
            bank->NewViewNode(first);
        } else if(name == QStringLiteral("MakeDirectory")){
            bank->MakeSiblingDirectory(first);
        } else if(name == QStringLiteral("MakeDirectoryWithSelectedNode")){
            Node *parent = bank->MakeSiblingDirectory(first);
            TreeBank::SetChildrenOrder(parent, all);
        } else if(name == QStringLiteral("MakeDirectoryWithSameDomainNode")){
            ViewNode *parent = first->GetParent() ? first->GetParent()->ToViewNode() : nullptr;
            if(!parent) return;
            QMap<QString, NodeList> groups;
            for(Node *nd : first->GetSiblings())
                if(!nd->IsDirectory()) groups[nd->GetUrl().host()] << nd;
            if(groups.count() <= 1) return;
            for(const QString &domain : groups.keys()){
                Node *directory = parent->MakeChild();
                directory->SetTitle(domain);
                TreeBank::SetChildrenOrder(directory, groups[domain]);
            }
        } else if(name == QStringLiteral("DeleteNode")){
            if(trash) TreeBank::DiscardFromTrashAsked(held, held.length(), TargetPartName(TargetNode));
            else bank->DeleteNode(all);
        } else if(name == QStringLiteral("DeleteRightNode") || name == QStringLiteral("DeleteLeftNode") ||
                  name == QStringLiteral("DeleteOtherNode")){
            bank->DeleteNode(Node::SiblingsToClose(first, name == QStringLiteral("DeleteRightNode") ? 1
                                                   : name == QStringLiteral("DeleteLeftNode") ? -1 : 0));
        } else if(name == QStringLiteral("RestoreNode")){
            for(ViewNode *vn : std::as_const(nodes)) TreeBank::RestoreBeside(vn, bank->GetCurrentViewNode());
        }
    });
}
