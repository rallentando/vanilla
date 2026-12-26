#ifndef CONST_HPP
#define CONST_HPP

#include "switch.hpp"

#include <QtCore>
#include <QSize>
#include <QFont>
#include <QFontInfo>
#include <QFontDatabase>
#include <QtMath>

static const QString VANILLA_LOCAL_SERVER_NAME_PREFIX = QStringLiteral("vanilla_local_server_");

static const QString VANILLA_SHARED_MEMORY_KEY_PREFIX = QStringLiteral("vanilla_shared_memory_");

inline const QFont &DefaultFont(){
    static const QFont font =
        QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    return font;
}

static const QString MONOSPACE_FAMILIES =
    QStringLiteral("ui-monospace, \"Cascadia Mono\", Consolas, monospace");

inline QFont ScaledFont(double factor, int offset = 0){
    QFont font(DefaultFont());
    const qreal points = QFontInfo(font).pointSizeF();
    if(points > 0.0) font.setPointSizeF(points * factor + offset);
    return font;
}

static const int MAX_DRAGGING_PIXMAP_WIDTH  = 600;
static const int MAX_DRAGGING_PIXMAP_HEIGHT = 600;

static const int OPEN_LINK_WARNING_THRESHOLD = 10;

static const int AUTO_LOAD_WALK_BUDGET = 1000;

static const QSize DEFAULT_WINDOW_SIZE = QSize(1280, 720);

static const QString EMPTY_FRAME_HTML = QStringLiteral("<html><head></head><body></body></html>");

static const QUrl EMPTY_URL = QUrl();
static const QUrl BLANK_URL = QUrl(QStringLiteral("about:blank"));
static const QUrl START_URL = QUrl(QStringLiteral("vanilla://start/"));

static const QString DISABLE_FILENAME = "???";

static const QString NODE_DATETIME_FORMAT = QStringLiteral("yyyyMMddhhmmss");

inline bool NodeDateTimeFields(const QString &str, QDate &date, QTime &time){
    if(str.length() != 14) return false;
    for(const QChar c : str){
        if(c < QLatin1Char('0') || c > QLatin1Char('9')) return false;
    }
    const QStringView view(str);
    date = QDate(view.mid(0, 4).toInt(), view.mid(4, 2).toInt(), view.mid(6, 2).toInt());
    time = QTime(view.mid(8, 2).toInt(), view.mid(10, 2).toInt(), view.mid(12, 2).toInt());
    return date.isValid() && time.isValid();
}

inline qint64 PackNodeDateTime(const QDate &date, const QTime &time){
    return ((date.year() * 100LL + date.month()) * 100LL + date.day()) * 1000000LL
        + time.hour() * 10000LL + time.minute() * 100LL + time.second();
}
inline void UnpackNodeDateTime(qint64 packed, QDate &date, QTime &time){
    const qint64 day = packed / 1000000LL, clock = packed % 1000000LL;
    date = QDate(int(day / 10000), int(day / 100 % 100), int(day % 100));
    time = QTime(int(clock / 10000), int(clock / 100 % 100), int(clock % 100));
}
inline QString PackedNodeDateTimeString(qint64 packed){
    return QStringLiteral("%1").arg(packed, 14, 10, QLatin1Char('0'));
}

inline QDateTime NodeDateTimeFromString(const QString &str, const QTimeZone &zone){
    QDate date;
    QTime time;
    if(!NodeDateTimeFields(str, date, time)) return QDateTime();
    if(zone.isValid()) return QDateTime(date, time, zone);
    return QDateTime(date, time);
}

inline QDateTime NodeDateTimeFromString(const QString &str){
#if defined(Q_OS_LINUX)
    return NodeDateTimeFromString(str, QTimeZone::systemTimeZone());
#else
    return NodeDateTimeFromString(str, QTimeZone());
#endif
}

static const QString VANILLA_SCHEME = QStringLiteral("vanilla");

static const char EXTERNAL_COMMAND_PROPERTY[] = "vanilla_external_command";

inline const QFont &TreeBarTitleFont(){
    static const QFont font = ScaledFont(1.0, 1);
    return font;
}

static const int TREE_BAR_TAB_PADDING = 6;

static const int TREE_BAR_TAB_MINIMUM_HEIGHT = 28;

static const int TREE_BAR_TAB_MINIMUM_IMAGE_HEIGHT = 12;

static const int CHIP_CORNER_RADIUS = 3;
static const int MARKER_CORNER_RADIUS = 1;
static const int FIELD_CORNER_RADIUS = 4;
static const int TILE_CORNER_RADIUS = 6;
static const int PINNED_TILE_MIN_WIDTH = 40;
static const int PINNED_TILE_MIN_HEIGHT = 32;
static const int PINNED_CARD_TILE_MIN_WIDTH = 60;
static const int PINNED_CARD_TILE_MIN_HEIGHT = 48;
static const int FIELD_PADDING = 3;
static const int FIELD_PADDING_X = 8;
static const int FIELD_PADDING_BESIDE_SITE = 2;
static const int PAGE_FIELD_CORNER_RADIUS = 6;
static const int DIALOG_CORNER_RADIUS = 8;
static const int DIALOG_PADDING = 12;
static const int DIALOG_TOP_MARGIN = 12;
static const int DIALOG_APPEAR_SLIDE = 24;
static const int DIALOG_APPEAR_DURATION = 150;
static const int PAGE_PILL_CORNER_RADIUS = 999;

static const int TOOL_BAR_PADDING = 6;
static const int TOOL_BAR_ICON_SPACING = 5;
static const int BAR_HANDLE_THICKNESS = 4;
static const int BAR_HANDLE_LENGTH = 16;

static const int DOCK_TITLE_BAR_HEIGHT = 28;
static const int DOCK_TITLE_BUTTON_SIZE = 20;
static const int DOCK_TITLE_ICON_SIZE = 12;
static const int TOOL_BAR_ICON_SIZE = 19;
static const int SITE_BUTTON_SIDE = 4;
static const int SITE_BUTTON_APART = 4;
inline const QFont &ToolBarFieldFont(){
    static const QFont font = ScaledFont(1.0, 2);
    return font;
}
static const int TOOL_BAR_FIELD_HEIGHT = 26;

static const int EXTENSION_LIST_WIDTH = 430;
static const int EXTENSION_LIST_ROWS_MAX_HEIGHT = 420;
static const int EXTENSION_PANEL_PADDING = 12;

static const int DOWNLOAD_PANEL_WIDTH = 360;
static const int DOWNLOAD_PANEL_PADDING = 12;
static const int DOWNLOAD_PANEL_MAX_HEIGHT = 420;
static const int DOWNLOAD_PANEL_ROWS = 20;
static const int DOWNLOAD_PANEL_MARGIN = 8;
static const int DOWNLOAD_PANEL_SCROLL_ROOM = 16;
static const int DOWNLOAD_PANEL_PROGRESS_HEIGHT = 4;
static const int DOWNLOAD_PANEL_PROGRESS_STEPS = 1000;
static const int DOWNLOAD_PANEL_REBUILD_DELAY = 150;
static const int DOWNLOAD_PANEL_PRESS_POLL = 50;
static const int UPLOAD_ROW_DELAY = 2000;
static const int DOWNLOAD_BUTTON_LINGER = 60 * 1000;
static const float DOWNLOAD_PANEL_QUIET_ALPHA = 0.65f;
static const float DOWNLOAD_PANEL_HOVER_ALPHA = 0.08f;
static const int DOWNLOAD_PANEL_ROW_RADIUS = 4;
static const int EXTENSION_ROW_NAME_WIDTH = 205;
static const QSize EXTENSION_POPUP_SIZE = QSize(450, 520);
static const int POPUP_FIT_TIMES[] = { 250, 700, 1500, 3000 };
static const int POPUP_FIT_SETTLE_TIMES[] = { 100, 500 };
inline const QFont &ExtensionListTitleFont(){
    static const QFont font = ScaledFont(1.0, 2);
    return font;
}

static const int MENU_ITEM_EXTRA_HEIGHT = 8;
static const int MENU_SEPARATOR_EXTRA_HEIGHT = 4;
static const int MENU_MARGIN = 8;
static const int MENU_KEY_GAP = 24;
inline const QFont &MenuFont(){
    static const QFont font = ScaledFont(1.0, 1);
    return font;
}

static const int EDGE_WIDGET_SIZE = 10;
static const int TITLE_BAR_HEIGHT = 32;

inline const QFont &TitleBarTitleFont(){ return DefaultFont();}

inline const QFont &NotifierFont(){ return DefaultFont();}

static const int NOTIFIER_WIDTH_PERCENTAGE = 30;
static const int NOTIFIER_MINIMUM_WIDTH = 300;
static const int NOTIFIER_MARGIN = 8;
static const int NOTIFIER_PADDING_X = 10;
static const int NOTIFIER_PADDING_Y = 6;
static const int NOTIFIER_LINE_HEIGHT = 20;
static const int NOTIFIER_STATUS_DURATION = 3000;
static const int NOTIFIER_LINK_LINGER = 500;
static const int NOTIFIER_WINDOW_DELAY = 300;

inline const QFont &ReceiverFont(){ return DefaultFont();}

static const int RECEIVER_CENTER_WIDTH = 640;
static const int RECEIVER_CORNER_WIDTH = 360;
static const int RECEIVER_MARGIN = 8;
static const int RECEIVER_PADDING = 8;
static const int RECEIVER_FIELD_HEIGHT = 34;
static const int RECEIVER_FIELD_PADDING_X = 14;
static const int RECEIVER_PINNED_MARK = 10;
static const int RECEIVER_LIST_GAP = 4;
static const int SUGGEST_HEIGHT = 28;
static const int RECEIVER_HEADING_HEIGHT = 24;
static const int RECEIVER_HEADING_OUTDENT = 5;
static const int RECEIVER_MAX_INPUTS = 5;
static const int RECEIVER_SOURCE_BAR_HEIGHT = 30;
static const int RECEIVER_SCROLL_ROWS = 1000;
static const int RECEIVER_WHEEL_ROWS = 3;
static const int RECEIVER_SCROLL_MARK_WIDTH = 4;
static const int RECEIVER_HISTORY_LENGTH = 100;
static const int SCROLL_AREA_WIDTH = 30;
static const int SCROLL_AREA_HEIGHT = 40;

static const int MINIMAP_WIDTH = 80;
static const int MINIMAP_MIN_WIDTH = 40;
static const int MINIMAP_GRIP_WIDTH = 4;
static const int MINIMAP_LAYOUT_DETAIL_WIDTH = 160;

inline const QFont &DialogTitleFont(){
    static const QFont font = ScaledFont(1.0, 2);
    return font;
}
inline const QFont &DialogTextFont(){ return DefaultFont();}

static const int MINIMUL_DIALOG_WIDTH = 400;
static const int MODELESS_DIALOG_WIDTH_DIVISOR = 4;
static const int AUTOCANCEL_DISTANCE = 10000;
static const int RESTART_WAIT_LIMIT = 20000;

static const QSize SAVING_THUMBNAIL_SIZE   = QSize(400, 300);
static const QSize RESIDENT_THUMBNAIL_SIZE = QSize(200, 150);
static const int THUMBNAIL_JPEG_QUALITY = 90;
static const QSize DEFAULT_THUMBNAIL_SIZE = QSize(200, 150);
static const QSize MINIMUM_THUMBNAIL_SIZE = QSize( 20,  15);
inline const QFont &ThumbnailTitleFont(){
    static const QFont font = ScaledFont(1.0, 1);
    return font;
}

inline const QFont &NodeTitleFont(){
    static const QFont font = ScaledFont(1.0, 3);
    return font;
}

inline const QFont &GadgetsHeaderFont(){ return ThumbnailTitleFont();}

static const int DISPLAY_PADDING_X = 25;
static const int DISPLAY_PADDING_LEFT = 10;
static const int DISPLAY_PADDING_Y = 15;

static const int GADGETS_HEADER_HEIGHT = 36;
static const int GADGETS_HEADER_BUTTON_HEIGHT = 26;
static const int GADGETS_HEADER_ICON_SIZE = 12;
static const int GADGETS_HEADER_FILTER_WIDTH = 330;

static const int GADGETS_SCROLL_BAR_MARGIN = 10;
static const int GADGETS_SCROLL_BAR_WIDTH = 15;
static const int GADGETS_SCROLL_CONTROLER_HEIGHT = 30;
static const bool GADGETS_SCROLL_BAR_DRAW_BORDER = true;

static const qreal HIDDEN_CONTENTS_LAYER = -10.0;
static const qreal COVERING_VIEW_CONTENTS_LAYER = 5.0;
static const qreal MAIN_CONTENTS_LAYER = 10.0;
static const qreal BUTTON_LAYER = 15.0;
static const qreal HEADER_LAYER = 16.0;
static const qreal HEADER_BUTTON_LAYER = 17.0;
static const qreal SPOT_LIGHT_LAYER = 20.0;
static const qreal DRAGGING_CONTENTS_LAYER = 30.0;
static const qreal BUTTON_ON_DRAGGING_LAYER = 35.0;
static const qreal SELECT_RECT_LAYER = 40.0;
static const qreal IN_PLACE_NOTIFIER_LAYER = 50.0;
static const qreal MULTIMEDIA_LAYER = 60.0;

static const int SCENE_WIDGET_LAYER          =  0;
static const int VIEW_WIDGET_LAYER           = 10;
static const int MINIMAP_WIDGET_LAYER        = 15;
static const int COVERING_SCENE_WIDGET_LAYER = 20;
static const int NOTIFIER_WIDGET_LAYER       = 30;
static const int RECEIVER_WIDGET_LAYER       = 40;

static const QString FOR_ACCESSKEY_CSS_SELECTOR =
    QStringLiteral(
        "a,*[href],*[onclick],*[onmouseover],*[contenteditable=\"true\"],"
        "*[role=\"button\"],*[role=\"link\"],*[role=\"menu\"],"
        "button,select,label,legend,input,textarea,object,embed,frame,iframe,"
        "*[role=\"checkbox\"],*[role=\"radio\"],*[role=\"tab\"],"
        "video,audio");
static const QString HAVE_SOURCE_CSS_SELECTOR = QStringLiteral("*[src]");
static const QString HAVE_REFERENCE_CSS_SELECTOR = QStringLiteral("*[href]");
static const QString REL_IS_NEXT_CSS_SELECTOR = QStringLiteral("*[rel=\"next\"]");
static const QString REL_IS_PREV_CSS_SELECTOR = QStringLiteral("*[rel=\"prev\"]");

static const int ACCESSKEY_GRID_UNIT_SIZE = 10;

static const QSize ACCESSKEY_CHAR_CHIP_SS_SIZE = QSize(16, 14);
inline const QFont &AccessKeyChipSSFont(){ return DefaultFont();}
static const QSize ACCESSKEY_CHAR_CHIP_S_SIZE = QSize(24, 22);
inline const QFont &AccessKeyChipSFont(){
    static const QFont font = ScaledFont(1.5);
    return font;
}

static const QSize ACCESSKEY_CHAR_CHIP_MS_SIZE = ACCESSKEY_CHAR_CHIP_S_SIZE;
inline const QFont &AccessKeyChipMSFont(){ return AccessKeyChipSFont();}
static const QSize ACCESSKEY_CHAR_CHIP_M_SIZE = QSize(36, 33);
inline const QFont &AccessKeyChipMFont(){
    static const QFont font = ScaledFont(2.2);
    return font;
}

static const QSize ACCESSKEY_CHAR_CHIP_LS_SIZE = ACCESSKEY_CHAR_CHIP_M_SIZE;
inline const QFont &AccessKeyChipLSFont(){ return AccessKeyChipMFont();}
static const QSize ACCESSKEY_CHAR_CHIP_L_SIZE = QSize(48, 44);
inline const QFont &AccessKeyChipLFont(){
    static const QFont font = ScaledFont(3.0);
    return font;
}

static const int ACCESSKEY_INFO_HEIGHT = 15;
static const int ACCESSKEY_INFO_MAX_WIDTH = 400;
inline const QFont &AccessKeyInfoFont(){ return DefaultFont();}

static const int GESTURE_TRIGGER_COUNT = 3;
static const int GESTURE_TRIGGER_LENGTH = 20;

static const int OWN_DROP_TO_NEW_WINDOW_MSEC = 1000;

static const int DEFAULT_LOCALVIEW_MAX_FILEIMAGE = 100;
static const int MAXIMUM_LOCALVIEW_MAX_FILEIMAGE = 512;

static const int MAX_SAME_ACTION_COUNT = 100;

template <typename Action>
inline Action LimitRepeat(Action a, const QList<Action> &exclude, Action none,
                          Action &previous, int &count){
    if(exclude.contains(a)){
        count = 0;
        previous = none;
    } else if(a == previous){
        if(++count > MAX_SAME_ACTION_COUNT)
            a = none;
    } else {
        count = 0;
        previous = a;
    }
    return a;
}

inline bool NearlyEqual(const qreal a, const qreal b){
    return qFabs(a - b) < 0.001;
}

#endif
