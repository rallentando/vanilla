#include "switch.hpp"
#include "const.hpp"
#include "theme.hpp"

#include "receiver.hpp"

#include <QApplication>
#include <QLineEdit>
#include <QHideEvent>
#include <QShowEvent>
#include <QKeyEvent>
#include <QClipboard>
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

namespace {
    bool MeansSomething(const QString &word){
        return CommandMap::Resolve(word) != CommandMap::NotACommand ||
            Page::GetSearchEngineMap().contains(word);
    }

    const QRegularExpression &LineSpace(){
        static const QRegularExpression space(QStringLiteral("[\\n\\r\\t ]+"));
        return space;
    }
}

bool Receiver::LeadsWithMeaning(const QString &line){
    return MeansSomething(line.split(LineSpace()).first());
}

Receiver::SuggestRows Receiver::ComposeRows(const QVector<SuggestRows> &sources, int capacity){
    QVector<int> taken(sources.length(), 0);
    int total = 0;
    for(bool any = true; any && total < capacity;){
        any = false;
        for(int i = 0; i < sources.length() && total < capacity; i++){
            if(taken[i] < sources[i].length()){
                taken[i]++;
                total++;
                any = true;
            }
        }
    }
    SuggestRows result;
    for(int i = 0; i < sources.length(); i++) result += sources[i].mid(0, taken[i]);
    return result;
}

int Receiver::RowCapacity(int sources) const {
    const int height = m_TreeBank->height();
    const int room = height - (height / 12) * 2
        - ScaleByDevice(RECEIVER_PADDING) * 2 - ScaleByDevice(RECEIVER_FIELD_HEIGHT)
        - ScaleByDevice(RECEIVER_LIST_GAP) - ScaleByDevice(RECEIVER_SOURCE_BAR_HEIGHT)
        - sources * ScaleByDevice(RECEIVER_HEADING_HEIGHT);
    return qMax(room / ScaleByDevice(SUGGEST_HEIGHT), sources);
}

void Receiver::Remember(const QString &line){
    QString action;
    if(CommandMap::Resolve(line.trimmed().split(LineSpace()).first(), &action) != CommandMap::NotACommand)
        RememberAction(action);
}

void Receiver::RememberAction(const QString &action){
    m_History.removeAll(action);
    m_History.prepend(action);
    while(m_History.length() > RECEIVER_HISTORY_LENGTH) m_History.removeLast();
}

namespace {
    void OrderByHistory(QStringList &names, const QStringList &history){
        const auto rank = [&history](const QString &name){
            QString action;
            if(CommandMap::Resolve(name.trimmed(), &action) == CommandMap::NotACommand) action = name.trimmed();
            const int index = history.indexOf(action);
            return index == -1 ? history.length() : index;
        };
        std::stable_sort(names.begin(), names.end(), [&rank](const QString &a, const QString &b){
            return rank(a) < rank(b);
        });
    }

    QStringList NamedCommands(){
        const auto reachable = [](const QString &name){
            return !name.contains(LineSpace()) && CommandMap::Resolve(name) == CommandMap::NotACommand;
        };
        QStringList names;
        const QMap<QString, SearchEngine> engines = Page::GetSearchEngineMap();
        for(const QString &name : Page::SearchEngineNames()){
            if(reachable(name)) names << name + QLatin1Char(' ');
        }
        const QMap<QString, Bookmarklet> bookmarklets = Page::GetBookmarkletMap();
        for(auto it = bookmarklets.cbegin(); it != bookmarklets.cend(); ++it){
            if(reachable(it.key()) && !engines.contains(it.key())) names << it.key();
        }
        return names;
    }
}

bool Receiver::AnswersHere(const QString &action, bool list, bool table){
    const bool inList = InputMapSchema::IsAction(InputMapSchema::GadgetsActions, action);
    const bool elsewhere = InputMapSchema::IsAction(InputMapSchema::PageActions, action) ||
        InputMapSchema::IsAction(InputMapSchema::TreeBankActions, action);
    if(!inList && !elsewhere) return true;
    if(table && !list && (action == QStringLiteral("MakeDirectoryWithSameDomainNode") ||
                          action == QStringLiteral("Deactivate"))) return false;
    if(list) return inList;
    return table || elsewhere;
}

Receiver::SuggestRows Receiver::CommandRows(const QString &typed, int limit, bool *exact) const {
    QStringList names;
    const QStringList named = NamedCommands();
    Gadgets *gadgets = m_TreeBank->GetGadgets();
    const bool list = gadgets && gadgets->IsActive();
    if(typed.isEmpty()){
        names = CommandMap::FirstCommands(list);
        foreach(const QString &name, CommandMap::ArgumentCommands() + named + CommandMap::AllCommands()){
            if(!names.contains(name)) names << name;
        }
        OrderByHistory(names, m_History);
    } else {
        names = CommandMap::Suggestions(typed, named.length() + CommandMap::AllCommands().length(),
                                        &Receiver::CommandLabel, named);

        const bool overview = m_TreeBank->IsDisplayingTableView();
        const QStringList words = typed.split(LineSpace(), Qt::SkipEmptyParts);
        bool longEnough = !words.isEmpty();
        for(const QString &word : words) if(word.length() < 2) longEnough = false;
        QStringList itself, held;
        for(const InputMapSchema::Binding &binding : m_Bindings){
            if(!overview && binding.vocabulary == InputMapSchema::GadgetsActions) continue;
            if(binding.vocabulary == InputMapSchema::ReceiverActions) continue;
            if(InputMapSchema::IsThisInput(binding, typed)){
                if(!itself.contains(binding.action)) itself << binding.action;
                continue;
            }
            if(!longEnough) continue;
            bool all = true;
            for(const QString &word : words){
                if(!binding.shown.contains(word, Qt::CaseInsensitive) &&
                   !binding.input.contains(word, Qt::CaseInsensitive)) all = false;
            }
            if(all && !held.contains(binding.action)) held << binding.action;
        }
        QString spelled;
        if(CommandMap::Resolve(typed.trimmed(), &spelled) == CommandMap::Signal){
            itself.removeAll(spelled);
            itself.prepend(spelled);
        }
        if(exact) *exact = !itself.isEmpty();
        for(const QString &action : held){
            if(!names.contains(action)) names << action;
        }
        for(const QString &action : itself) names.removeAll(action);
        OrderByHistory(names, m_History);
        names = itself + names;
    }
    const bool table = m_TreeBank->IsDisplayingTableView();
    for(int i = names.length() - 1; i >= 0; i--){
        if(!AnswersHere(names[i].trimmed(), list, table)) names.removeAt(i);
    }
    SuggestRows rows;
    foreach(const QString &name, names.mid(0, limit)){
        const QString label = CommandLabel(name.trimmed());
        const QStringList key = InputsOf(name);
        const SuggestRow::Kind kind =
            name.endsWith(QLatin1Char(' ')) ? SuggestRow::FillField :
            CommandMap::Resolve(name) == CommandMap::NotACommand && !named.contains(name) ?
            SuggestRow::RunAction : SuggestRow::RunCommand;
        const QString title = named.contains(name) ? name : name.left(1).toUpper() + name.mid(1);
        rows << SuggestRow{ SuggestRow::Commands, kind, title, label, name, 0,
                            QIcon(), QString(), QString(), key };
    }
    return rows;
}

namespace {
    QString HostOf(const QUrl &url){
        return url.host().isEmpty() ? url.toString() : url.host();
    }

    QIcon TabIcon(const QIcon &given){
        if(!Theme::IsNoIcon(given)) return given;
        static const QIcon blank  = Theme::Icon(QStringLiteral(":/resources/blank.png"));
        static const QIcon blankw = Theme::Icon(QStringLiteral(":/resources/blankw.png"));
        return Theme::IsDark() ? blankw : blank;
    }
}

Receiver::SuggestRows Receiver::TabRows(const QString &typed, int limit) const {
    SuggestRows rows;
    foreach(ViewNode *tab, VanillaPage::FindTabs(typed, m_TreeBank, limit)){
        const QString title = tab->GetTitle();
        rows << SuggestRow{ SuggestRow::Tabs, SuggestRow::OpenTab,
                            title.isEmpty() ? tab->GetUrl().toString() : title,
                            HostOf(tab->GetUrl()), QString(), tab->GetSerial(),
                            TabIcon(Application::GetIcon(tab->GetUrl())),
                            QString(), QString(), QStringList(), tab->IsPinned() };
    }
    return rows;
}

Receiver::SuggestRows Receiver::TrashRows(const QString &typed, int limit) const {
    SuggestRows rows;
    foreach(ViewNode *tab, VanillaPage::FindTrashedTabs(typed, m_TreeBank, limit)){
        const QString title = tab->GetTitle();
        rows << SuggestRow{ SuggestRow::Trash, SuggestRow::OpenTab,
                            title.isEmpty() ? tab->GetUrl().toString() : title,
                            HostOf(tab->GetUrl()), QString(), tab->GetSerial(),
                            TabIcon(Application::GetIcon(tab->GetUrl())) };
    }
    return rows;
}

Receiver::SuggestRows Receiver::SettingRows(const QString &typed, int limit, bool unset) const {
    static const QStringList first = QStringList()
        << QStringLiteral("application/@ColorScheme")
        << QStringLiteral("application/@EnableTranslucentPanels");
    Settings &settings = Application::GlobalSettings();
    const QStringList words = typed.split(QRegularExpression(QStringLiteral("\\s+"),
                                                             QRegularExpression::UseUnicodePropertiesOption),
                                          Qt::SkipEmptyParts);
    const bool sectioned = m_ActiveTab != 0 && typed.isEmpty();
    QHash<QString, QString> categories;
    if(sectioned){
        typedef QPair<QString, QString> Category;
        for(const Category &category : SettingsSchema::Categories()) categories[category.first] = category.second;
    }
    SuggestRows firsts, rows;
    foreach(const SettingsSchema::Item &item, SettingsSchema::Items()){
        if(item.type == SettingsSchema::TextList) continue;
        const QString key = QString::fromLatin1(item.key);
        const QString label = QCoreApplication::translate("SettingsSchema", item.label);
        bool all = true;
        for(const QString &word : words){
            if(!key.contains(word, Qt::CaseInsensitive) && !label.contains(word, Qt::CaseInsensitive)) all = false;
        }
        if(!all) continue;
        if(unset && !settings.contains(key)) continue;
        const QString value = settings.value(key, QString::fromLatin1(item.fallback)).toString();
        const SuggestRow row{ SuggestRow::Settings, SuggestRow::FillField, label, value,
                              SettingLine(key, value, unset), 0, QIcon(),
                              categories.value(QString::fromLatin1(item.category)), key };
        if(typed.isEmpty() && first.contains(key)) firsts << row;
        else rows << row;
    }
    if(words.length() == 1){
        QSet<QString> listed;
        foreach(const SettingsSchema::Item &item, SettingsSchema::Items()) listed << QString::fromLatin1(item.key);
        foreach(const QString &key, settings.allKeys(words.first())){
            if(listed.contains(key)) continue;
            const QString value = settings.value(key).toString();
            rows << SuggestRow{ SuggestRow::Settings, SuggestRow::FillField, key, value,
                                SettingLine(key, value, unset), 0, QIcon(), QString(), key };
        }
    }
    if(unset) return (firsts + rows).mid(0, limit);
    SuggestRows itself, bindings;
    for(const InputMapSchema::Binding &binding : m_Bindings){
        const QString haystack = binding.shown + QLatin1Char(' ') + binding.input + QLatin1Char(' ') +
            binding.actionLabel + QLatin1Char(' ') + binding.action + QLatin1Char(' ') + binding.table;
        bool all = true;
        for(const QString &word : words){
            if(!haystack.contains(word, Qt::CaseInsensitive)) all = false;
        }
        const bool is = InputMapSchema::IsThisInput(binding, typed);
        if(!all && !is) continue;
        const QString does = binding.actionLabel.isEmpty() ? binding.action : binding.actionLabel;
        const SuggestRow row{ SuggestRow::Settings, SuggestRow::EditBinding, binding.shown,
                              sectioned ? does : does + QStringLiteral("   ") + binding.table,
                              BindingFind(binding), 0, QIcon(),
                              sectioned ? binding.table : QString() };
        if(is) itself << row;
        else bindings << row;
    }
    return (itself + firsts + rows + bindings).mid(0, limit);
}

Receiver::SuggestRows Receiver::ValueRows(const QString &rest, bool *matched){
    const QStringList words = rest.trimmed().split(LineSpace());
    const QString key = words.first();
    const QString typed = words.mid(1).join(QLatin1Char(' '));
    if(matched) *matched = false;
    const SettingsSchema::Item *item = SettingsSchema::Find(key);
    const QList<QPair<QString, QString> > values =
        item ? SettingsSchema::Values(*item) : QList<QPair<QString, QString> >();
    if(!values.isEmpty()){
        SuggestRows exact, like, others;
        for(const auto &value : values){
            const bool any = !typed.isEmpty();
            const SuggestRow row{ SuggestRow::Settings, SuggestRow::RunCommand, value.second,
                                  value.first == value.second ? QString() : value.first,
                                  SettingLine(key, value.first, false), 0, QIcon(), QString(), key };
            if(any && (value.first.compare(typed, Qt::CaseInsensitive) == 0 ||
                       value.second.compare(typed, Qt::CaseInsensitive) == 0)) exact << row;
            else if(any && (value.first.contains(typed, Qt::CaseInsensitive) ||
                            value.second.contains(typed, Qt::CaseInsensitive))) like << row;
            else if(!any) others << row;
        }
        if(matched) *matched = !exact.isEmpty() || !like.isEmpty();
        return exact + like + others;
    }
    if(!SettingsSchema::FromText(key, typed).isValid()) return SuggestRows();
    if(matched) *matched = true;
    const QString label = item ? QCoreApplication::translate("SettingsSchema", item->label) : key;
    return SuggestRows{ SuggestRow{ SuggestRow::Settings, SuggestRow::RunCommand, typed, label,
                                    SettingLine(key, typed, false), 0, QIcon(), QString(), key } };
}

QString Receiver::SettingNote(const QString &line){
    SuggestRow::Source source = SuggestRow::SourceCount;
    QString rest;
    bool unset = false;
    if(!SourceWord(line, &source, &rest, &unset) || source != SuggestRow::Settings || unset)
        return QString();
    const QStringList words = rest.trimmed().split(LineSpace());
    if(words.length() < 2 || !words.first().contains(QLatin1Char('/'))) return QString();
    const QString key = words.first();
    if(!SettingsSchema::IsKnownKey(key)) return tr("No such setting");
    if(SettingsSchema::FromText(key, words.mid(1).join(QLatin1Char(' '))).isValid()) return QString();
    return tr("Not a value it takes");
}

QString Receiver::SettingRefusal(const QString &key, const QString &text){
    if(SettingsSchema::FromText(key, text).isValid()) return QString();
    if(!SettingsSchema::IsKnownKey(key)) return tr("There is no setting \"%1\".").arg(key);
    const QString refused = tr("\"%1\" cannot be set to \"%2\".").arg(key, text);
    const SettingsSchema::Item *item = SettingsSchema::Find(key);
    if(!item) return refused;
    QString takes;
    switch(item->type){
    case SettingsSchema::Bool:
    case SettingsSchema::Choice: {
        QStringList values;
        for(const auto &value : SettingsSchema::Values(*item)) values << value.first;
        takes = tr("It takes one of: %1").arg(values.join(QStringLiteral(", ")));
        break;
    }
    case SettingsSchema::Int:      takes = tr("It takes a whole number."); break;
    case SettingsSchema::Color:    takes = tr("It takes a colour as #rrggbb, or nothing."); break;
    case SettingsSchema::TextList: takes = tr("It is a list: change it on the settings page."); break;
    default: break;
    }
    return takes.isEmpty() ? refused : refused + QLatin1Char('\n') + takes;
}

QString Receiver::BindingFind(const InputMapSchema::Binding &binding){
    return binding.input + QLatin1Char(' ') + binding.table;
}

QString Receiver::SourceName(SuggestRow::Source source){
    switch(source){
    case SuggestRow::Commands: return tr("Commands");
    case SuggestRow::Tabs:     return tr("Tabs");
    case SuggestRow::Trash:    return tr("Trash");
    case SuggestRow::Settings: return tr("Settings");
    case SuggestRow::Web:      return tr("Web");
    default: break;
    }
    return QString();
}

QString Receiver::SettingLine(const QString &key, const QString &value, bool unset){
    return unset ? QStringLiteral("unset %1").arg(key) : QStringLiteral("set %1 %2").arg(key, value);
}

bool Receiver::IsAssignment(const QString &rest, bool unset){
    const QStringList words = rest.trimmed().split(LineSpace());
    if(unset) return words.length() == 1 && Application::GlobalSettings().contains(words.first());
    if(words.length() >= 2) return words.first().contains(QLatin1Char('/'));
    const SettingsSchema::Item *item = SettingsSchema::Find(words.first());
    return !rest.isEmpty() && rest.back().isSpace() && item && !SettingsSchema::Values(*item).isEmpty();
}

bool Receiver::SettingCommand(const QString &line, QString *rest, bool *unset){
    static const QRegularExpression form(QStringLiteral("^(\\S+)[\\n\\r\\t ]+(.*)$"),
                                         QRegularExpression::DotMatchesEverythingOption);
    const QRegularExpressionMatch m = form.match(line);
    if(!m.hasMatch()) return false;
    const CommandMap::Kind kind = CommandMap::Resolve(m.captured(1));
    if(kind != CommandMap::Set && kind != CommandMap::Unset) return false;
    if(rest) *rest = m.captured(2);
    if(unset) *unset = kind == CommandMap::Unset;
    return true;
}

bool Receiver::SourceWord(const QString &line, SuggestRow::Source *source, QString *rest, bool *unset){
    static const QRegularExpression form(QStringLiteral("^(\\S+)(?:[\\n\\r\\t ]+(.*))?$"),
                                         QRegularExpression::DotMatchesEverythingOption);
    const QRegularExpressionMatch m = form.match(line);
    if(!m.hasMatch()) return false;
    const QString word = m.captured(1);

    if(Page::GetSearchEngineMap().contains(word)) return false;

    static const struct { const char *name; SuggestRow::Source source; } names[] = {
        { "commands", SuggestRow::Commands },
        { "tabs",     SuggestRow::Tabs },
        { "trash",    SuggestRow::Trash },
        { "settings", SuggestRow::Settings },
        { "web",      SuggestRow::Web },
    };
    int found = -1;
    if(word.length() >= 3){
        for(const auto &name : names){
            if(QLatin1String(name.name).startsWith(word, Qt::CaseInsensitive)) found = name.source;
        }
    }
    for(int i = 0; i < SuggestRow::SourceCount; i++){
        if(word.compare(SourceName(static_cast<SuggestRow::Source>(i)), Qt::CaseInsensitive) == 0) found = i;
    }
    const bool resetting = CommandMap::Resolve(word) == CommandMap::Unset;
    if(resetting) found = SuggestRow::Settings;
    if(found == -1) return false;
    if(unset) *unset = resetting;
    if(source) *source = static_cast<SuggestRow::Source>(found);
    if(rest) *rest = m.captured(2);
    return true;
}

bool Receiver::ShowsSourceBar() const {
    return m_Mode == Command && !IsSeeking() && (!m_Rows.isEmpty() || m_SuggestStrings.isEmpty());
}

QRect Receiver::SourceBarRect(int index) const {
    const int pad = ScaleByDevice(RECEIVER_PADDING);
    const int count = SuggestRow::SourceCount + 1;
    const int width = (this->width() - pad * 2) / count;
    const int bar = ScaleByDevice(RECEIVER_SOURCE_BAR_HEIGHT);
    return QRect(pad + index * width, LineBelow() ? ListBottom() - bar : ListTop(), width, bar);
}

int Receiver::SourceBarAt(const QPoint &pos) const {
    if(!ShowsSourceBar()) return -1;
    for(int i = 0; i <= SuggestRow::SourceCount; i++){
        if(SourceBarRect(i).contains(pos)) return i;
    }
    return -1;
}

void Receiver::RefillIfShown(){
    if(!isVisible() || m_Mode != Command || m_ActiveTab != 0 || m_Rows.isEmpty()) return;
    RefillKeepingChoice();
}

void Receiver::RefillKeepingChoice(){
    const int chosen = m_CurrentSuggestIndex;
    const QString title = chosen >= 0 && chosen < m_SuggestStrings.length() ? m_SuggestStrings[chosen] : QString();
    SuggestFromSources(m_LineString);
    if(!title.isEmpty() && m_SuggestStrings.contains(title)) m_CurrentSuggestIndex = m_SuggestStrings.indexOf(title);
    KeepSelectionShown();
    repaint();
}

void Receiver::AskForSuggestions(){
    const bool web = m_Mode == Command && m_ActiveTab == SuggestRow::Web + 1;
    const bool empty = m_LineString.trimmed().isEmpty();
    const bool address = web && (!Page::ExtractUrlsFromText(m_LineString).isEmpty() || IsSeeking());
    if(!web || empty || address) m_WebSuggests.clear();
    if((m_Mode != Query && !web) || address) return;
    if(empty){
        if(m_Mode == Query && !m_SuggestStrings.isEmpty()) SetSuggest(QStringList());
        return;
    }
    if(Application::EnableGoogleSuggest())
        emit SuggestRequest(SearchSuggest::Url(Application::SuggestEngine(), m_LineString));
}

void Receiver::SelectTab(int index){
    m_ActiveTab = index;
    UpdatePlaceholder();
    AskForSuggestions();
    SuggestFromSources(m_LineString);
    m_LineEdit->setFocus();
}

void Receiver::UpdatePlaceholder(){
    switch(m_Mode){
    case Command:
        m_LineEdit->setPlaceholderText(m_ActiveTab == 0 ? tr("All")
            : SourceName(static_cast<SuggestRow::Source>(m_ActiveTab - 1)));
        break;
    case Query:   m_LineEdit->setPlaceholderText(tr("Input Query.")); break;
    case UrlEdit: m_LineEdit->setPlaceholderText(tr("Enter a URL.")); break;
    case Search:  m_LineEdit->setPlaceholderText(tr("Incremental Search")); break;
    case Target:  m_LineEdit->setPlaceholderText(tr("What to do with it")); break;
    }
}

QUrl Receiver::CurrentAddress() const {
    const SharedView view = m_TreeBank ? m_TreeBank->GetCurrentView() : SharedView();
    if(!view || VanillaPage::IsStartUrl(view->url())) return QUrl();
    return view->url();
}

Receiver::SuggestRows Receiver::WebRows(const QString &typed, const QUrl &here) const {
    if(typed.isEmpty()){
        return SuggestRows{ SuggestRow{ SuggestRow::Web, SuggestRow::FillField, tr("Search the web"),
                                        QString(), QStringLiteral("query "), 0 } };
    }
    SuggestRows up;
    for(const QString &url : UrlAncestors(typed, here))
        up << SuggestRow{ SuggestRow::Web, SuggestRow::OpenAddress, url, QString(), url, 0 };
    SuggestRows rows;
    const bool address = !Page::ExtractUrlsFromText(typed).isEmpty();
    if(address){
        rows << SuggestRow{ SuggestRow::Web, SuggestRow::OpenAddress, typed, tr("Open addresses"), typed, 0 };
        rows << up;
    }
    rows << SuggestRow{ SuggestRow::Web, SuggestRow::SearchWeb, typed, tr("Search the web"), typed, 0 };
    if(!address) rows << up;
    for(const QString &word : m_WebSuggests){
        if(word != typed) rows << SuggestRow{ SuggestRow::Web, SuggestRow::SearchWeb, word, QString(), word, 0 };
    }
    return rows;
}

void Receiver::SuggestFromSources(const QString &typed){
    const QStringList words = typed.split(LineSpace());
    const bool oneWord = words.length() == 1;
    const bool means = MeansSomething(words.first());

    SuggestRows rows;
    int selected = -1;
    bool valued = true;
    if(m_Mode == Target){
        rows = TargetRows(m_Target, CurrentTargetTables(m_Target), typed);
        for(int i = 0; i < rows.length() && selected == -1; i++)
            if(rows[i].enabled) selected = i;
    } else if(TabSeeks() && SeekWords(typed)){
    } else if(m_ActiveTab != 0){
        const int limit = RECEIVER_SCROLL_ROWS;
        const QString wanted = typed.trimmed();
        switch(static_cast<SuggestRow::Source>(m_ActiveTab - 1)){
        case SuggestRow::Commands:{
            QString rest;
            bool unset = false;
            if(SettingCommand(typed, &rest, &unset)){
                if(!IsAssignment(rest, unset)) rows = SettingRows(rest.trimmed(), limit, unset);
                else if(!unset) rows = ValueRows(rest, &valued);
            } else {
                rows = CommandRows(wanted, limit);
            }
            break;
        }
        case SuggestRow::Tabs:     rows = TabRows(wanted, limit);     break;
        case SuggestRow::Trash:    rows = TrashRows(wanted, limit);   break;
        case SuggestRow::Settings: rows = SettingRows(wanted, limit); break;
        case SuggestRow::Web:      rows = WebRows(wanted, CurrentAddress()); break;
        default: break;
        }
        rows = rows.mid(0, limit);
        if(!rows.isEmpty() && valued) selected = 0;
    } else {
        SuggestRow::Source named = SuggestRow::SourceCount;
        QString rest;
        bool unset = false;
        const bool lifted = SourceWord(typed, &named, &rest, &unset);
        const auto wanted = [&](SuggestRow::Source source){
            return lifted && source == named ? rest.trimmed() : typed;
        };
        const bool assignment = lifted && named == SuggestRow::Settings && IsAssignment(rest, unset);

        const int limit = RowCapacity(1);
        const bool argument = !oneWord && means && !lifted;
        const bool commandsToo = !argument;

        SuggestRows commands, tabs, trash, settings, web;
        bool exact = false;
        if(!assignment){
            commands = CommandRows(wanted(SuggestRow::Commands), limit, &exact);
            if(!commandsToo && !exact){
                const bool given = !typed.mid(words.first().length()).trimmed().isEmpty();
                SuggestRows taker;
                for(SuggestRow row : CommandRows(words.first(), INT_MAX)){
                    if(row.kind != SuggestRow::FillField ||
                       row.text.trimmed().compare(words.first(), Qt::CaseInsensitive) != 0) continue;
                    if(given){
                        row.kind = SuggestRow::RunCommand;
                        row.text = typed;
                    }
                    taker << row;
                }
                commands = taker;
            }
            tabs = TabRows(wanted(SuggestRow::Tabs), limit);
            trash = TrashRows(wanted(SuggestRow::Trash), limit);
            settings = SettingRows(wanted(SuggestRow::Settings), limit, unset);
            if(!argument) web = WebRows(wanted(SuggestRow::Web), CurrentAddress());
        } else if(!unset){
            settings = ValueRows(rest, &valued);
        }

        QVector<SuggestRow::Source> order{ SuggestRow::Commands, SuggestRow::Tabs,
                                           SuggestRow::Trash, SuggestRow::Settings, SuggestRow::Web };
        const bool address = !typed.isEmpty() && !Page::ExtractUrlsFromText(typed).isEmpty();
        if(address){
            order.removeAll(SuggestRow::Web);
            order.prepend(SuggestRow::Web);
        }
        if(exact){
            order.removeAll(SuggestRow::Commands);
            order.prepend(SuggestRow::Commands);
        }
        if(lifted){
            order.removeAll(named);
            order.prepend(named);
        }
        QVector<SuggestRows> sources;
        for(const SuggestRow::Source source : order){
            switch(source){
            case SuggestRow::Commands: sources << commands; break;
            case SuggestRow::Tabs:     sources << tabs;     break;
            case SuggestRow::Trash:    sources << trash;    break;
            case SuggestRow::Settings: sources << settings; break;
            default:                   sources << web;      break;
            }
        }
        int present = 0;
        for(const SuggestRows &source : sources) if(!source.isEmpty()) present++;
        rows = ComposeRows(sources, RowCapacity(present));

        const bool asked = lifted && !rest.trimmed().isEmpty() && !rows.isEmpty() && rows.first().source == named;
        if(asked ||
           (!rows.isEmpty() && !typed.isEmpty() && !means && !Page::GetBookmarkletMap().contains(typed)))
            selected = 0;
        if(!valued) selected = -1;
    }

    if(m_Anchor && m_ActiveTab == SuggestRow::Web + 1) selected = -1;

    const QString note = rows.isEmpty() && m_Mode == Command ? SettingNote(typed) : QString();
    if(!note.isEmpty() || m_SettingNoted) m_LineEdit->SetCount(note);
    m_SettingNoted = !note.isEmpty();

    m_Rows = rows;
    m_SuggestStrings.clear();
    for(const SuggestRow &row : rows) m_SuggestStrings << row.title;
    m_CurrentSuggestIndex = selected;
    m_SuggestScroll = 0;

    ResizeNotify(m_TreeBank->size());
    repaint();
}
