#include "switch.hpp"
#include "const.hpp"

#include "menuschema.hpp"
#include "inputmapschema.hpp"

#include <QCoreApplication>
#include <QHash>

namespace MenuSchema {

namespace {

const QString COMMA = QStringLiteral(",");
const QString SEPARATOR = QStringLiteral("Separator");

struct Special {
    const char *name;
    const char *label;
};

const QList<Special> &Specials(){
    static const QList<Special> list = {
        { "Separator",                 QT_TRANSLATE_NOOP("MenuSchema", "Separator") },
        { "LinkUrl",                   QT_TRANSLATE_NOOP("MenuSchema", "Heading: the link's name") },
        { "ImageUrl",                  QT_TRANSLATE_NOOP("MenuSchema", "Heading: the image's name") },
        { "MediaUrl",                  QT_TRANSLATE_NOOP("MenuSchema", "Heading: the media's name") },
        { "OpenLinkWithOtherBrowser",  QT_TRANSLATE_NOOP("MenuSchema", "Open link with another browser (submenu)") },
        { "OpenImageWithOtherBrowser", QT_TRANSLATE_NOOP("MenuSchema", "Open image with another browser (submenu)") },
        { "OpenMediaWithOtherBrowser", QT_TRANSLATE_NOOP("MenuSchema", "Open media with another browser (submenu)") },
        { "OpenWithOtherBrowser",      QT_TRANSLATE_NOOP("MenuSchema", "Open with another browser (submenu)") },
        { "SearchMenu",                QT_TRANSLATE_NOOP("MenuSchema", "Search the selection (submenu)") },
        { "BookmarkletMenu",           QT_TRANSLATE_NOOP("MenuSchema", "Bookmarklets (submenu)") },
        { "ZoomRow",                   QT_TRANSLATE_NOOP("MenuSchema", "Zoom and full screen") },
        { "ViewOrApplySource",         QT_TRANSLATE_NOOP("MenuSchema", "View source, or apply it on a source page") },
        { "OpenNodeWithOtherBrowser",  QT_TRANSLATE_NOOP("MenuSchema", "Open the tab with another browser (submenu)") },
        { "DirectorySettings",         QT_TRANSLATE_NOOP("MenuSchema", "The directory's settings (submenu)") },
        { "DeleteNodesTogether",       QT_TRANSLATE_NOOP("MenuSchema", "Close tabs together (submenu)") },
        { "ReloadNode",                QT_TRANSLATE_NOOP("MenuSchema", "Reload the tab") },
        { "RecentlyClosed",            QT_TRANSLATE_NOOP("MenuSchema", "Recently closed tabs (submenu)") },
        { "TreeBarMenu",               QT_TRANSLATE_NOOP("MenuSchema", "The tab bar's menu (submenu)") },
        { "SortMenu",                  QT_TRANSLATE_NOOP("MenuSchema", "Sort (submenu)") },
        { "NodeCollectionTypeMenu",    QT_TRANSLATE_NOOP("MenuSchema", "What the tab list collects (submenu)") },
    };
    return list;
}

const Special *FindSpecial(const QString &name){
    for(const Special &special : Specials())
        if(name == QLatin1String(special.name)) return &special;
    return nullptr;
}

QStringList Split(const QString &value){
    return value.split(COMMA, Qt::SkipEmptyParts);
}

}

const QStringList &NodeNames(){
    static const QStringList names = QStringList()
        << QStringLiteral("OpenNode") << QStringLiteral("OpenNodeOnNewWindow")
        << QStringLiteral("OpenNodeWithDefault") << QStringLiteral("RenameNode")
        << QStringLiteral("CopyNodeUrl") << QStringLiteral("CloneNode") << QStringLiteral("TogglePinNode")
        << QStringLiteral("NewNode") << QStringLiteral("MakeDirectory")
        << QStringLiteral("CutNode") << QStringLiteral("CopyNode") << QStringLiteral("PasteNode")
        << QStringLiteral("MakeDirectoryWithSelectedNode") << QStringLiteral("MakeDirectoryWithSameDomainNode")
        << QStringLiteral("DeleteNode") << QStringLiteral("DeleteRightNode")
        << QStringLiteral("DeleteLeftNode") << QStringLiteral("DeleteOtherNode")
        << QStringLiteral("RestoreNode") << QStringLiteral("UpDirectory")
        << QStringLiteral("DownDirectory") << QStringLiteral("ToggleTrash")
        << QStringLiteral("Refresh") << QStringLiteral("Deactivate");
    return names;
}

const char *const IconsHint =
    QT_TRANSLATE_NOOP("MenuSchema", "What is here is not repeated in the lines below.");

const QList<Table> &Tables(){
    static const QList<Table> tables = {
        { "RegularMenu", "webview/menu/RegularMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: always"),
          "",
          QStringList() << QStringLiteral("BookmarkletMenu") << QStringLiteral("OpenWithOtherBrowser")
                        << QStringLiteral("ViewOrApplySource") << QStringLiteral("ZoomRow"),
          QStringLiteral(
              "NewViewNode,"
              "CloneViewNode,"
              "CopyUrl,"
              "CopyPageAsLink,"
              "OpenWithOtherBrowser,"
              "ViewOrApplySource,"
              "InspectElement") },
        { "LinkMenu", "webview/menu/LinkMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: link"),
          "",
          QStringList() << QStringLiteral("LinkUrl") << QStringLiteral("OpenLinkWithOtherBrowser"),
          QStringLiteral(
              "LinkUrl,"
              "OpenLink,"
              "OpenLinkWithOtherBrowser,"
              "DownloadLink,"
              "CopyLinkUrl") },
        { "ImageMenu", "webview/menu/ImageMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: image"),
          "",
          QStringList() << QStringLiteral("ImageUrl") << QStringLiteral("OpenImageWithOtherBrowser"),
          QStringLiteral(
              "ImageUrl,"
              "OpenImage,"
              "OpenImageWithOtherBrowser,"
              "DownloadImage,"
              "CopyImage,"
              "CopyImageUrl") },
        { "MediaMenu", "webview/menu/MediaMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: video and audio"),
          "",
          QStringList() << QStringLiteral("MediaUrl") << QStringLiteral("OpenMediaWithOtherBrowser"),
          QStringLiteral(
              "MediaUrl,"
              "ToggleMediaPlayPause,"
              "ToggleMediaMute,"
              "ToggleMediaLoop,"
              "Separator,"
              "OpenMedia,"
              "OpenMediaWithOtherBrowser,"
              "DownloadMedia,"
              "CopyMediaUrl") },
        { "TextMenu", "webview/menu/TextMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: text field"),
          QT_TRANSLATE_NOOP("MenuSchema", "The address bar, the command bar and the like follow it too."),
          QStringList(),
          QStringLiteral(
              "Undo,"
              "Redo,"
              "Separator,"
              "Cut,"
              "Paste,"
              "Separator,"
              "SelectAll") },
        { "SelectionMenu", "webview/menu/SelectionMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: selection"),
          "",
          QStringList() << QStringLiteral("SearchMenu"),
          QStringLiteral(
              "Copy,"
              "CopySelectedHtml,"
              "Separator,"
              "SearchMenu") },
        { "TreeBarNodeMenu", "webview/menu/TreeBarNodeMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab bar"),
          "",
          QStringList() << QStringLiteral("OpenNodeWithOtherBrowser") << QStringLiteral("DirectorySettings")
                        << QStringLiteral("DeleteNodesTogether") << QStringLiteral("ReloadNode")
                        << QStringLiteral("RecentlyClosed") << QStringLiteral("TreeBarMenu"),
          QStringLiteral(
              "OpenNode,"
              "OpenNodeOnNewWindow,"
              "OpenNodeWithOtherBrowser,"
              "Separator,"
              "RenameNode,"
              "CopyNodeUrl,"
              "TogglePinNode,"
              "DirectorySettings,"
              "ReloadNode,"
              "Separator,"
              "MakeDirectory,"
              "MakeDirectoryWithSelectedNode,"
              "MakeDirectoryWithSameDomainNode,"
              "Separator,"
              "DeleteNodesTogether,"
              "RecentlyClosed,"
              "Separator,"
              "TreeBarMenu"),
          NodeNames() },
        { "TableMenu", "webview/menu/TableMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab list: always"),
          "",
          QStringList() << QStringLiteral("SortMenu") << QStringLiteral("NodeCollectionTypeMenu")
                        << QStringLiteral("ZoomRow"),
          QStringLiteral(
              "PasteNode,"
              "Separator,"
              "MakeDirectory,"
              "MakeDirectoryWithSameDomainNode,"
              "Separator,"
              "UpDirectory,"
              "ToggleTrash,"
              "SortMenu,"
              "NodeCollectionTypeMenu,"
              "Separator,"
              "Deactivate"),
          QStringList() << QStringLiteral("NewNode") << QStringLiteral("MakeDirectory")
                        << QStringLiteral("CutNode") << QStringLiteral("CopyNode") << QStringLiteral("PasteNode")
                        << QStringLiteral("MakeDirectoryWithSelectedNode")
                        << QStringLiteral("MakeDirectoryWithSameDomainNode")
                        << QStringLiteral("DeleteNode") << QStringLiteral("RestoreNode")
                        << QStringLiteral("UpDirectory") << QStringLiteral("ToggleTrash")
                        << QStringLiteral("Refresh") << QStringLiteral("Deactivate") },
        { "TableNodeMenu", "webview/menu/TableNodeMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab list: node"),
          "",
          QStringList() << QStringLiteral("OpenNodeWithOtherBrowser") << QStringLiteral("DirectorySettings")
                        << QStringLiteral("DeleteNodesTogether") << QStringLiteral("SortMenu")
                        << QStringLiteral("NodeCollectionTypeMenu"),
          QStringLiteral(
              "OpenNode,"
              "OpenNodeOnNewWindow,"
              "OpenNodeWithOtherBrowser,"
              "DownDirectory,"
              "Separator,"
              "RenameNode,"
              "CopyNodeUrl,"
              "TogglePinNode,"
              "DirectorySettings,"
              "Separator,"
              "CutNode,"
              "CopyNode,"
              "Separator,"
              "DeleteNodesTogether"),
          NodeNames() },
        { "TableSelectionMenu", "webview/menu/TableSelectionMenu",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab list: selection"),
          "",
          QStringList(),
          QStringLiteral(
              "TogglePinNode,"
              "Separator,"
              "CutNode,"
              "CopyNode,"
              "Separator,"
              "MakeDirectoryWithSelectedNode"),
          QStringList() << QStringLiteral("CutNode") << QStringLiteral("CopyNode") << QStringLiteral("PasteNode")
                        << QStringLiteral("TogglePinNode")
                        << QStringLiteral("MakeDirectoryWithSelectedNode") << QStringLiteral("CloneNode")
                        << QStringLiteral("DeleteNode") << QStringLiteral("RestoreNode") },

        { "PageIcons", "webview/menu/PageIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: always: icons"), IconsHint, QStringList(),
          QStringLiteral("Back,Forward,Reload"),
          QStringList() << QStringLiteral("Back") << QStringLiteral("Forward") << QStringLiteral("Rewind")
                        << QStringLiteral("FastForward") << QStringLiteral("Reload"), true },
        { "LinkIcons", "webview/menu/LinkIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: link: icons"), IconsHint, QStringList(),
          QStringLiteral("OpenLink,DownloadLink"),
          QStringList() << QStringLiteral("OpenLink") << QStringLiteral("DownloadLink")
                        << QStringLiteral("CopyLinkUrl"), true },
        { "ImageIcons", "webview/menu/ImageIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: image: icons"), IconsHint, QStringList(),
          QStringLiteral("OpenImage,DownloadImage"),
          QStringList() << QStringLiteral("OpenImage") << QStringLiteral("DownloadImage")
                        << QStringLiteral("CopyImage") << QStringLiteral("CopyImageUrl"), true },
        { "MediaIcons", "webview/menu/MediaIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: video and audio: icons"), IconsHint, QStringList(),
          QStringLiteral("ToggleMediaPlayPause,ToggleMediaMute,ToggleMediaLoop"),
          QStringList() << QStringLiteral("ToggleMediaPlayPause") << QStringLiteral("ToggleMediaMute")
                        << QStringLiteral("ToggleMediaLoop") << QStringLiteral("OpenMedia")
                        << QStringLiteral("DownloadMedia") << QStringLiteral("CopyMediaUrl"), true },
        { "TextIcons", "webview/menu/TextIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: text field: icons"), IconsHint, QStringList(),
          QStringLiteral("Cut,Copy,Paste"),
          QStringList() << QStringLiteral("Cut") << QStringLiteral("Copy") << QStringLiteral("Paste"), true },
        { "SelectionIcons", "webview/menu/SelectionIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Page: selection: icons"), IconsHint, QStringList(),
          QStringLiteral("Copy"),
          QStringList() << QStringLiteral("Copy"), true },
        { "TreeBarNodeIcons", "webview/menu/TreeBarNodeIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab bar: icons"), IconsHint, QStringList(),
          QStringLiteral("NewNode,CloneNode,DeleteNode"),
          QStringList() << QStringLiteral("NewNode") << QStringLiteral("CloneNode")
                        << QStringLiteral("DeleteNode") << QStringLiteral("ReloadNode"), true },
        { "TableIcons", "webview/menu/TableIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab list: always: icons"), IconsHint, QStringList(),
          QStringLiteral("NewNode,DeleteNode,RestoreNode"),
          QStringList() << QStringLiteral("NewNode") << QStringLiteral("DeleteNode")
                        << QStringLiteral("RestoreNode"), true },
        { "TableNodeIcons", "webview/menu/TableNodeIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab list: node: icons"), IconsHint, QStringList(),
          QStringLiteral("NewNode,CloneNode,DeleteNode,RestoreNode"),
          QStringList() << QStringLiteral("NewNode") << QStringLiteral("CloneNode")
                        << QStringLiteral("DeleteNode") << QStringLiteral("RestoreNode"), true },
        { "TableSelectionIcons", "webview/menu/TableSelectionIcons",
          QT_TRANSLATE_NOOP("MenuSchema", "Tab list: selection: icons"), IconsHint, QStringList(),
          QStringLiteral("NewNode,CloneNode,DeleteNode,RestoreNode"),
          QStringList() << QStringLiteral("NewNode") << QStringLiteral("CloneNode")
                        << QStringLiteral("DeleteNode") << QStringLiteral("RestoreNode"), true },
    };
    return tables;
}

const Table *IconsOf(const QString &lines){
    static const QHash<QString, QString> icons = {
        { QStringLiteral("RegularMenu"),     QStringLiteral("PageIcons") },
        { QStringLiteral("LinkMenu"),        QStringLiteral("LinkIcons") },
        { QStringLiteral("ImageMenu"),       QStringLiteral("ImageIcons") },
        { QStringLiteral("MediaMenu"),       QStringLiteral("MediaIcons") },
        { QStringLiteral("TextMenu"),        QStringLiteral("TextIcons") },
        { QStringLiteral("SelectionMenu"),   QStringLiteral("SelectionIcons") },
        { QStringLiteral("TreeBarNodeMenu"), QStringLiteral("TreeBarNodeIcons") },
        { QStringLiteral("TableNodeMenu"),   QStringLiteral("TableNodeIcons") },
        { QStringLiteral("TableMenu"),       QStringLiteral("TableIcons") },
        { QStringLiteral("TableSelectionMenu"), QStringLiteral("TableSelectionIcons") },
    };
    return icons.contains(lines) ? Find(icons.value(lines)) : nullptr;
}

const Table *Find(const QString &name){
    for(const Table &table : Tables())
        if(name == QLatin1String(table.name)) return &table;
    return nullptr;
}

QString Key(const Table &table){
    return QString::fromLatin1(table.key);
}

QString Default(const QString &name){
    const Table *table = Find(name);
    return table ? table->defaults : QString();
}

QStringList Current(const SettingsIO::Map &settings, const Table &table){
    return Split(settings.value(Key(table), table.defaults).toString());
}

bool IsKnown(const Table &table, const QString &name){
    if(table.icons) return table.vocabulary.contains(name);
    if(name == SEPARATOR || table.specials.contains(name)) return true;
    if(!table.vocabulary.isEmpty()) return table.vocabulary.contains(name);
    return name != QStringLiteral("NoAction") && name != QStringLiteral("OpenCommand") &&
        name != QStringLiteral("OpenBookmarklet") &&
        InputMapSchema::IsAction(InputMapSchema::PageActions, name);
}

QString Label(const QString &name){
    if(const Special *special = FindSpecial(name))
        return QCoreApplication::translate("MenuSchema", special->label);
    if(InputMapSchema::IsAction(InputMapSchema::PageActions, name))
        return InputMapSchema::ActionLabel(InputMapSchema::PageActions, name);
    if(InputMapSchema::IsAction(InputMapSchema::GadgetsActions, name))
        return InputMapSchema::ActionLabel(InputMapSchema::GadgetsActions, name);
    return name;
}

QString Write(SettingsIO::Map &settings, const Table &table, const QJsonArray &names){
    const QStringList now = Current(settings, table);

    QStringList written;
    foreach(QJsonValue value, names){
        if(!value.isString()) return QStringLiteral("a name is not a string");
        const QString name = value.toString();
        if(!IsKnown(table, name) && !now.contains(name))
            return QStringLiteral("unknown name: \"%1\"").arg(name);
        written << name;
    }

    settings.insert(Key(table), written.join(COMMA));
    return QString();
}

void Reset(SettingsIO::Map &settings, const Table &table){
    settings.remove(Key(table));
}

QStringList Marks(const QStringList &defaults, const QStringList &current){
    const int n = defaults.size();
    const int m = current.size();
    const auto weight = [&](int i){ return defaults[i] == SEPARATOR ? 1001 : 1000; };
    QList<QList<int>> common(n + 1, QList<int>(m + 1, 0));
    for(int i = n - 1; i >= 0; i--)
        for(int j = m - 1; j >= 0; j--)
            common[i][j] = defaults[i] == current[j]
                ? common[i + 1][j + 1] + weight(i)
                : qMax(common[i + 1][j], common[i][j + 1]);

    QStringList marks;
    int i = 0;
    for(int j = 0; j < m; j++){
        while(i < n && defaults[i] != current[j] && common[i + 1][j] == common[i][j]) i++;
        if(i < n && defaults[i] == current[j]){
            marks << QString();
            i++;
        } else {
            marks << (defaults.contains(current[j]) ? QStringLiteral("moved") : QStringLiteral("added"));
        }
    }
    return marks;
}

QJsonObject DescribeTable(const SettingsIO::Map &settings, const Table &table){
    const QStringList current = Current(settings, table);
    const QStringList defaults = Split(table.defaults);
    const QStringList marks = Marks(defaults, current);

    QJsonArray entries;
    for(int i = 0; i < current.size(); i++){
        const QString &name = current[i];
        QJsonObject entry;
        entry[QStringLiteral("mark")]  = marks[i];
        entry[QStringLiteral("name")]  = name;
        entry[QStringLiteral("label")] = Label(name);
        entry[QStringLiteral("known")] = IsKnown(table, name);
        entries.append(entry);
    }

    QJsonArray groups;
    if(!table.specials.isEmpty()){
        QJsonArray actions;
        for(const QString &name : table.specials){
            QJsonObject action;
            action[QStringLiteral("name")]  = name;
            action[QStringLiteral("label")] = Label(name);
            actions.append(action);
        }
        QJsonObject group;
        group[QStringLiteral("label")] = QCoreApplication::translate("MenuSchema", "Only in menus");
        group[QStringLiteral("actions")] = actions;
        groups.append(group);
    }
    if(!table.vocabulary.isEmpty()){
        QJsonArray actions;
        for(const QString &name : table.vocabulary){
            QJsonObject action;
            action[QStringLiteral("name")]  = name;
            action[QStringLiteral("label")] = Label(name);
            actions.append(action);
        }
        QJsonObject group;
        group[QStringLiteral("label")] = table.icons
            ? QCoreApplication::translate("MenuSchema", "With an icon")
            : QCoreApplication::translate("MenuSchema", "On tabs");
        group[QStringLiteral("actions")] = actions;
        groups.append(group);
    }
    if(table.vocabulary.isEmpty())
    foreach(QJsonValue value, InputMapSchema::DescribeVocabulary(InputMapSchema::PageActions)){
        QJsonObject group = value.toObject();
        QJsonArray actions;
        foreach(QJsonValue action, group[QStringLiteral("actions")].toArray())
            if(IsKnown(table, action.toObject()[QStringLiteral("name")].toString()))
                actions.append(action);
        if(actions.isEmpty()) continue;
        group[QStringLiteral("actions")] = actions;
        groups.append(group);
    }

    QStringList moved;
    for(int i = 0; i < current.size(); i++)
        if(current[i] != SEPARATOR && marks[i] == QStringLiteral("moved")) moved << Label(current[i]);
    QStringList missing;
    for(const QString &name : defaults)
        if(name != SEPARATOR && !current.contains(name)) missing << Label(name);

    QJsonObject object;
    object[QStringLiteral("moved")] = moved.isEmpty() ? QString()
        : QCoreApplication::translate("MenuSchema", "Moved: %1")
              .arg(moved.join(QCoreApplication::translate("MenuSchema", ", ")));
    object[QStringLiteral("missing")] = missing.isEmpty() ? QString()
        : QCoreApplication::translate("MenuSchema", "Removed: %1")
              .arg(missing.join(QCoreApplication::translate("MenuSchema", ", ")));
    object[QStringLiteral("group")] = QString::fromLatin1(table.name);
    object[QStringLiteral("label")] = QCoreApplication::translate("MenuSchema", table.label);
    object[QStringLiteral("hint")]  = QCoreApplication::translate("MenuSchema", table.hint);
    object[QStringLiteral("changed")] = current != defaults;
    object[QStringLiteral("entries")] = entries;
    object[QStringLiteral("groups")]  = groups;
    return object;
}

QJsonObject Describe(const SettingsIO::Map &settings){
    QJsonArray tables;
    for(const Table &table : Tables()){
        if(table.icons) continue;
        const QString menu = QString::fromLatin1(table.name);
        QList<QPair<const Table*, QString>> parts;
        if(const Table *icons = IconsOf(menu)) parts << qMakePair(icons, QStringLiteral("icons"));
        parts << qMakePair(&table, QStringLiteral("items"));
        for(const auto &part : parts){
            QJsonObject object = DescribeTable(settings, *part.first);
            object[QStringLiteral("menu")] = menu;
            object[QStringLiteral("menuLabel")] = QCoreApplication::translate("MenuSchema", table.label);
            object[QStringLiteral("menuHint")] = QCoreApplication::translate("MenuSchema", table.hint);
            object[QStringLiteral("part")] = part.second;
            tables.append(object);
        }
    }

    QJsonObject strings;
    strings[QStringLiteral("menus")] =
        QCoreApplication::translate("MenuSchema", "Menus");
    strings[QStringLiteral("icons")] =
        QCoreApplication::translate("MenuSchema", "The line of icons at the top of the menu");
    strings[QStringLiteral("items")] =
        QCoreApplication::translate("MenuSchema", "Items");
    strings[QStringLiteral("separator")] =
        QCoreApplication::translate("MenuSchema", "Separator");
    strings[QStringLiteral("addSeparator")] =
        QCoreApplication::translate("MenuSchema", "Add a separator");
    strings[QStringLiteral("move")] =
        QCoreApplication::translate("MenuSchema", "Drag, or press the up or down arrow key, to reorder");
    strings[QStringLiteral("empty")] =
        QCoreApplication::translate("MenuSchema", "The menu has nothing of its own.");
    strings[QStringLiteral("added")] =
        QCoreApplication::translate("MenuSchema", "Added item");
    strings[QStringLiteral("moved")] =
        QCoreApplication::translate("MenuSchema", "Moved item");
    strings[QStringLiteral("unknown")] =
        QCoreApplication::translate("MenuSchema", "Not an action this version knows. Kept as it is.");

    QJsonObject root;
    root[QStringLiteral("category")] = QStringLiteral("menu");
    root[QStringLiteral("tables")] = tables;
    root[QStringLiteral("strings")] = strings;
    return root;
}

}
