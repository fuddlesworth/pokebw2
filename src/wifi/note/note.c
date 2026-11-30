#include "types.h"
#include "app/code_input/code_input.h"
#include "app/name_input/name_input_setup.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "dwc/dwc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nnsys/g2d.h"
#include "pml/pml_pokemon_graphic.h"
#include "system/game/game_data.h"
#include "system/net/net_define.h"
#include "system/net/net_union_view.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_code_input_param.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/system_aeabi.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/wifi_note.h"
#include "wifi/2d_map/2d_map_character.h"
#include "wifi/note/note.h"
#include "wifi/wifi_club.h"

// The Pal Pad. The ROM has no name for this file; "wifi_note.c" is a guess from pokeplatinum, whose Pal Pad has the
// same five screens: the menu, the friend roster, the name and code entry, the player's own code and a friend's
// record. Our names

// The screens, the mode of the work
enum {
    WIFI_NOTE_MODE_SELECT,
    WIFI_NOTE_MODE_FRIEND_LIST,
    WIFI_NOTE_MODE_CODE_INPUT,
    WIFI_NOTE_MODE_MY_CODE,
    WIFI_NOTE_MODE_FRIEND_INFO,
    // Leaves the Pal Pad for the bag, or for the field
    WIFI_NOTE_MODE_RETURN,
    WIFI_NOTE_MODE_EXIT,
};

// The sequences of the menu that the other screens ask for
enum {
    MODE_SELECT_SEQUENCE_INIT,
    MODE_SELECT_SEQUENCE_FADE_IN,
    MODE_SELECT_SEQUENCE_INIT_NO_FADE,
    MODE_SELECT_SEQUENCE_MAIN,
    MODE_SELECT_SEQUENCE_BUTTON,
    MODE_SELECT_SEQUENCE_FADE_OUT,
    MODE_SELECT_SEQUENCE_FADE_OUT_WAIT,
    // Back from the code entry with a name and a code to register
    MODE_SELECT_SEQUENCE_CODE_INIT,
    MODE_SELECT_SEQUENCE_CODE_FADE_IN,
    MODE_SELECT_SEQUENCE_CODE_MESSAGE,
    MODE_SELECT_SEQUENCE_CODE_YES_NUMBER,
    MODE_SELECT_SEQUENCE_MESSAGE,
};

// The menu's cursor: its three buttons, then the return and X buttons
enum {
    MODE_SELECT_FRIEND_LIST,
    MODE_SELECT_CODE_INPUT,
    MODE_SELECT_MY_CODE,
    MODE_SELECT_RETURN,
    MODE_SELECT_EXIT,
};

enum {
    FRIEND_LIST_SEQUENCE_INIT,
    FRIEND_LIST_SEQUENCE_INIT_KEEP_POSITION,
    FRIEND_LIST_SEQUENCE_MAIN,
    FRIEND_LIST_SEQUENCE_SCROLL_START,
    FRIEND_LIST_SEQUENCE_SCROLL,
    FRIEND_LIST_SEQUENCE_SCROLL_END,
    FRIEND_LIST_SEQUENCE_BUTTON,
    FRIEND_LIST_SEQUENCE_MENU_MESSAGE,
    FRIEND_LIST_SEQUENCE_MENU,
    FRIEND_LIST_SEQUENCE_INFO,
    FRIEND_LIST_SEQUENCE_INFO_WAIT,
    // Back from a friend's record
    FRIEND_LIST_SEQUENCE_INFO_RETURN,
    FRIEND_LIST_SEQUENCE_NAME,
    FRIEND_LIST_SEQUENCE_NAME_WAIT,
    // Back from the name entry, with a new name or without
    FRIEND_LIST_SEQUENCE_NAME_RETURN,
    FRIEND_LIST_SEQUENCE_NAME_CANCEL,
    FRIEND_LIST_SEQUENCE_FADE_IN,
    FRIEND_LIST_SEQUENCE_DELETE_MESSAGE,
    FRIEND_LIST_SEQUENCE_DELETE_MESSAGE_WAIT,
    FRIEND_LIST_SEQUENCE_DELETE_YES_NUMBER,
    FRIEND_LIST_SEQUENCE_DELETE_START,
    FRIEND_LIST_SEQUENCE_DELETE,
    FRIEND_LIST_SEQUENCE_DELETE_END,
    FRIEND_LIST_SEQUENCE_CODE,
    FRIEND_LIST_SEQUENCE_CODE_WAIT,
    FRIEND_LIST_SEQUENCE_RETURN,
    FRIEND_LIST_SEQUENCE_EXIT,
    FRIEND_LIST_SEQUENCE_FADE_OUT,
    FRIEND_LIST_SEQUENCE_FADE_OUT_WAIT,
};

// What the player did in the friend roster
enum {
    FRIEND_LIST_INPUT_NONE,
    FRIEND_LIST_INPUT_PREVIOUS_PAGE,
    FRIEND_LIST_INPUT_NEXT_PAGE,
    FRIEND_LIST_INPUT_RETURN,
    FRIEND_LIST_INPUT_EXIT,
    FRIEND_LIST_INPUT_DECIDE,
    FRIEND_LIST_INPUT_X,
};

#define FRIEND_LIST_PAGE_COUNT 4
#define FRIEND_LIST_PAGE_SIZE 8
// The page's two columns of four friends, which the cursor moves down before it goes across
#define FRIEND_LIST_COLUMN_SIZE 4
// The index of the cancel item that both of the roster's menus end with
#define FRIEND_LIST_MENU_CANCEL 3
// The cursor's positions after a page's friends
enum {
    FRIEND_LIST_POSITION_RETURN = 8,
    FRIEND_LIST_POSITION_EXIT,
};
// The roster draws the page shown and, while it scrolls, the one that comes in from a side
#define FRIEND_LIST_AREA_COUNT 3
#define FRIEND_LIST_SCROLL_FRAMES 24

// Which page the roster scrolls to: the one before comes in from the left, in the third area
enum {
    FRIEND_LIST_SCROLL_PREVIOUS = 2,
    FRIEND_LIST_SCROLL_NEXT,
};

enum {
    CODE_INPUT_SEQUENCE_NEW_INIT,
    CODE_INPUT_SEQUENCE_NEW_NAME,
    CODE_INPUT_SEQUENCE_NEW_CODE,
    CODE_INPUT_SEQUENCE_NEW_END,
    // Only the name, of a friend of the roster
    CODE_INPUT_SEQUENCE_NAME_INIT,
    CODE_INPUT_SEQUENCE_NAME,
    CODE_INPUT_SEQUENCE_NAME_END,
};

enum {
    MY_CODE_SEQUENCE_INIT,
    MY_CODE_SEQUENCE_MAIN,
    MY_CODE_SEQUENCE_RETURN,
    MY_CODE_SEQUENCE_EXIT,
    MY_CODE_SEQUENCE_FADE_OUT,
    MY_CODE_SEQUENCE_FADE_OUT_WAIT,
};

enum {
    FRIEND_INFO_SEQUENCE_INIT,
    // The next friend's record, after one was shown
    FRIEND_INFO_SEQUENCE_INIT_NEXT,
    FRIEND_INFO_SEQUENCE_MAIN,
    FRIEND_INFO_SEQUENCE_SCROLL_START,
    FRIEND_INFO_SEQUENCE_SCROLL,
    FRIEND_INFO_SEQUENCE_SCROLL_END,
    FRIEND_INFO_SEQUENCE_CHANGE,
    FRIEND_INFO_SEQUENCE_RETURN,
    FRIEND_INFO_SEQUENCE_EXIT,
    FRIEND_INFO_SEQUENCE_FADE_OUT,
    FRIEND_INFO_SEQUENCE_FADE_OUT_WAIT,
};

// What the player did in a friend's record
enum {
    FRIEND_INFO_INPUT_RETURN,
    FRIEND_INFO_INPUT_EXIT,
    FRIEND_INFO_INPUT_PREVIOUS,
    FRIEND_INFO_INPUT_NEXT,
};

// The touch areas of a record, by their table: the arrow for the next friend, for the previous one, then the return
// and X buttons
enum {
    FRIEND_INFO_TOUCH_NEXT,
    FRIEND_INFO_TOUCH_PREVIOUS,
    FRIEND_INFO_TOUCH_RETURN,
    FRIEND_INFO_TOUCH_EXIT,
};

#define FRIEND_INFO_AREA_COUNT 3
#define FRIEND_INFO_SCREEN_COUNT 4
#define FRIEND_INFO_WINDOW_COUNT 10
#define FRIEND_INFO_SCROLL_FRAMES 8
// The tab to draw when only the row of tabs is loaded, with no tab over it
#define FRIEND_INFO_TAB_NONE 0xff

// The keys that take the cursor back from the touch screen
#define WIFI_NOTE_KEYS (PAD_BUTTON_A | PAD_BUTTON_B | PAD_PLUS_KEY_MASK | PAD_BUTTON_X | PAD_BUTTON_Y)

#define WIFI_NOTE_PRINT_WINDOW_MAX 64
#define WIFI_NOTE_COLOR_WHITE 0x3c40
#define WIFI_NOTE_COLOR_BLACK 0x440
#define WIFI_NOTE_MENU_COLOR 0x39e3

// The friends of the Wi-Fi list that the roster shows
typedef struct {
    u32 count;
    // How many of them the player has met, and so have a record
    u32 metCount;
    // Their indices in the Wi-Fi list
    u8 index[WIFI_LIST_FRIEND_MAX];
    // Their numbers among the friends met, 0xff for the others
    u8 number[WIFI_LIST_FRIEND_MAX];
} WifiNoteFriends;

// What the screens share
typedef struct {
    // Whether the player is using the touch screen
    BOOL touch;
    GameData *gameData;
    u8 seq;
    // The screen and the sequence to go to when the current screen ends
    u8 nextMode;
    u8 nextSequence;
    // The friend picked in the roster
    s8 friendPosition;
    u8 textSpeed;
    u8 frameType;
    // Whether L and R turn the roster's pages
    u8 lrEnabled;
    WifiNoteFriends friends;
    // The name and the Friend Code entered
    StringBuf *name;
    StringBuf *code;
    // The name that the name entry starts with
    const u16 *oldName;
    BOOL hasOldName;
} WifiNoteData;

// A screen of the archive
typedef struct {
    void *buffer[2];
    NNSG2dScreenData *screen[2];
} WifiNoteScreens;

typedef struct {
    WordSet *wordSet;
    MessageData *messageData;
    ArcTool *arc;
    PrintWindow title;
    StringBuf *titleString;
    StringBuf *titleTemp;
    StringBuf *str;
    StringBuf *temp;
    u32 padding24;
    TCBExManager *tcbManager;
    PrintStream *stream;
    BOOL streamPaused;
    PrintQueue *queue;
    // The windows to send to VRAM once their text is printed
    PrintWindow *windows[WIFI_NOTE_PRINT_WINDOW_MAX];
    CellActorUnit *unit;
    // The actors that scroll with the roster's pages
    CellActorUnit *scrollUnit;
    CellActorRenderer *renderer;
    // The resources of the screen's own archive, and the menus' common ones
    u32 chars[2];
    u32 palettes[2];
    u32 cellAnims[2];
    CellActor *arrows[2];
    CellActor *returnButton;
    CellActor *exitButton;
    WifiNoteScreens screens;
    Font *font;
    u16 heapId;
    // The cursor's and the page tabs' blinking palettes
    BlinkPaletteAnim *blink[2];
} WifiNoteDraw;

typedef struct {
    u32 cursor;
    u32 padding4;
    // The flash of a picked button
    u16 buttonSequence;
    u16 buttonCount;
    PrintWindow menuWindow;
    void *screenBuffer;
    NNSG2dScreenData *screen;
    PrintWindow messageWindow;
    u32 padding24[2];
    StringBuf *messageString;
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
} WifiNoteModeSelect;

// A part of BG 2 in tiles, negative when it is to the left of the screen
typedef struct {
    s16 x;
    s16 y;
    u8 width;
    u8 height;
} WifiNoteScreenArea;

// A page of the roster
typedef struct {
    WifiNoteScreenArea area;
    PrintWindow *nameWindow;
    // The friends' trainers, or the empty frames of the friends not met and of the free places
    Wifi2DCharacterWork *chars[FRIEND_LIST_PAGE_SIZE];
    CellActor *frames[FRIEND_LIST_PAGE_SIZE];
} WifiNoteListArea;

typedef struct {
    s16 page;
    s16 previousPage;
    s16 pos;
    s16 previousPosition;
    u16 buttonSequence;
    u16 buttonCount;
    WifiNoteListArea areas[FRIEND_LIST_AREA_COUNT];
    PrintWindow nameWindows[2];
    s16 scrollCount;
    // FRIEND_LIST_SCROLL_*
    u16 scrollDirection;
    Wifi2DCharacterSystem *charSystem;
    PrintWindow messageWindow;
    StringBuf *messageString;
    u32 padding114;
    // The menus of a friend met, and of one only registered by code
    AppTaskMenuItem menuItems[2][4];
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    u32 menuType;
    s32 wait;
    CellActor *eraser;
    CellActor *pageCursor;
    fx32 eraserFrame;
} WifiNoteFriendList;

typedef struct {
    GameProcManager *procManager;
    NameEntryParam *nameParam;
    CodeInputParam *codeParam;
} WifiNoteCodeInput;

typedef struct {
    PrintWindow messageWindow;
    PrintWindow codeWindow;
    void *screenBuffer;
    NNSG2dScreenData *screen;
    u32 padding18;
} WifiNoteMyCode;

// A window's place in tiles
typedef struct {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
} WifiNoteWindowRect;

// A page of a friend's record
typedef struct {
    WifiNoteScreenArea area;
    u32 charOffset;
    PrintWindow *windows[8];
    u32 windowCounts[8];
} WifiNoteInfoArea;

typedef struct {
    void *buffer;
    NNSG2dScreenData *screen;
} WifiNoteInfoScreen;

typedef struct {
    s16 page;
    s32 scrollCount;
    // 0 for the friend before, 1 for the one after
    u32 scrollDirection;
    u16 wait;
    // Whether a record was shown before this one
    u16 moved;
    // Which row of tabs: 0 for three tabs, 1 for eight
    u32 tabLayout;
    WifiNoteInfoArea areas[FRIEND_INFO_AREA_COUNT];
    WifiNoteInfoScreen screens[FRIEND_INFO_SCREEN_COUNT];
    PrintWindow areaWindows[2];
    PrintWindow windows[FRIEND_INFO_WINDOW_COUNT];
    CellActor *trainer;
    u32 trainerChars;
    u32 trainerPalette;
    u32 trainerCellAnims;
} WifiNoteFriendInfo;

typedef struct {
    u32 mode;
    WifiNoteDraw draw;
    WifiNoteData data;
    WifiNoteParam *param;
    WifiNoteModeSelect modeSelect;
    WifiNoteFriendList friendList;
    WifiNoteCodeInput codeInput;
    WifiNoteMyCode myCode;
    WifiNoteFriendInfo friendInfo;
    TCB *vblankTask;
    s32 wait;
} WifiNoteWork;

// An item of the roster's menu, and the sequence it goes to
typedef struct {
    u32 msg;
    u32 seq;
} WifiNoteListMenuItem;

// Where a friend of a page is, in tiles from the page's corner
typedef struct {
    s16 x;
    s16 y;
    u8 unk4;
    u8 unk5;
    u8 unk6;
    u8 unk7;
    u16 unk8;
} WifiNoteListPosition;

typedef void (*WifiNoteScrollFunction)(WifiNoteFriendList *list, WifiNoteDraw *draw, s16 page, s16 previousPage);

enum {
    STATE_RUN,
    STATE_WAIT,
};

// What the stream of a message is doing
enum {
    STREAM_PRINTING,
    STREAM_WAITING,
    STREAM_DONE,
};

// What the yes and no menu returns
enum {
    MENU_YES,
    MENU_NUMBER,
};

// The frames a color of a picked button's flash lasts
#define BUTTON_FLASH_FRAMES 4
// The flash of a picked button: its palette is dim, then lit, twice
enum {
    BUTTON_SEQUENCE_START,
    BUTTON_SEQUENCE_DIM_FIRST,
    BUTTON_SEQUENCE_LIT_FIRST,
    BUTTON_SEQUENCE_DIM_SECOND,
    BUTTON_SEQUENCE_LIT_SECOND,
};

static BOOL WifiNote_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiNote_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiNote_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static void WifiNote_VBlank(TCB *tcb, void *data);
static void WifiNote_InitDraw(WifiNoteWork *work, HeapID heapId);
static void WifiNote_ExitDraw(WifiNoteWork *work);
static void WifiNote_CreateWindow(WifiNoteDraw *draw, PrintWindow *window, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                  u8 palette, u32 charOffset, u8 color);
static void WifiNoteData_Init(WifiNoteData *data, WifiNoteParam *param, HeapID heapId);
static void WifiNoteData_Exit(WifiNoteData *data, WifiNoteParam *param);
static void WifiNoteData_SetNext(WifiNoteData *data, u8 mode, u8 seq);
static void WifiNoteData_SetEntered(WifiNoteData *data, const StringBuf *name, const StringBuf *code);
static u32 WifiNoteData_AddFriend(WifiNoteData *data, StringBuf *code, StringBuf *name);
static void WifiNoteData_SetOldName(WifiNoteData *data, const u16 *name);
static void WifiNoteData_SetFriendPosition(WifiNoteData *data, s32 pos);
static void WifiNoteData_MakeFriends(WifiNoteData *data);
static void WifiNoteDraw_Init(WifiNoteDraw *draw, WifiNoteData *data, HeapID heapId);
static void WifiNoteDraw_Main(WifiNoteDraw *draw);
static void WifiNoteDraw_VBlank(WifiNoteDraw *draw);
static void WifiNoteDraw_Exit(WifiNoteDraw *draw);
static void WifiNoteDraw_InitVRAM(void);
static void WifiNoteDraw_InitBG(WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteDraw_ExitBG(WifiNoteDraw *draw);
static void WifiNoteDraw_InitCellActor(WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteDraw_ExitCellActor(WifiNoteDraw *draw);
static void WifiNoteDraw_InitMessage(WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteDraw_ExitMessage(WifiNoteDraw *draw);
static void WifiNoteDraw_InitTitle(WifiNoteDraw *draw, const WifiNoteData *data, HeapID heapId);
static void WifiNoteDraw_ExitTitle(WifiNoteDraw *draw);
static void WifiNoteDraw_LoadScreens(WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteDraw_FreeScreens(WifiNoteDraw *draw);
static void WifiNoteDraw_PrintTitle(WifiNoteDraw *draw, PrintWindow *window, u32 msg);
static void WifiNoteDraw_HideTitle(WifiNoteDraw *draw);
static void WifiNoteDraw_SetFriendCode(WifiNoteDraw *draw, u64 code);
static void WifiNoteDraw_SetFriendName(WifiNoteDraw *draw, WifiNoteData *data, u32 index, HeapID heapId);
static BOOL WifiNoteDraw_SetLastDate(WifiNoteDraw *draw, WifiNoteData *data, u32 index);
static void WifiNoteDraw_SetNumber(WifiNoteDraw *draw, u32 number);
static void WifiNoteDraw_InitActors(WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteDraw_ExitActors(WifiNoteDraw *draw);
static void WifiNoteDraw_SetArrowsVisible(WifiNoteDraw *draw, BOOL visible);
static void WifiNoteDraw_SetArrowsAnimating(WifiNoteDraw *draw, BOOL animating);
static void WifiNoteDraw_StartArrowAnim(WifiNoteDraw *draw, u32 arrow, u16 sequence);
static AppTaskMenu *WifiNote_CreateYesNoMenu(AppTaskMenuItem *items, AppTaskMenuResource **res, BOOL low,
                                             HeapID heapId);
static s32 WifiNote_UpdateMenu(AppTaskMenu *menu);
static void WifiNoteModeSelect_Init(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static BOOL WifiNoteModeSelect_Main(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteModeSelect_Exit(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteModeSelect_InitDraw(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId);
static void WifiNoteModeSelect_ExitDraw(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteModeSelect_Show(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static BOOL WifiNoteModeSelect_Keys(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static s32 WifiNoteModeSelect_Touch(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static BOOL WifiNoteModeSelect_Input(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteModeSelect_SetNext(WifiNoteModeSelect *select, WifiNoteData *data);
static void WifiNoteModeSelect_Hide(WifiNoteModeSelect *select, WifiNoteDraw *draw);
static void WifiNoteModeSelect_StartMessage(WifiNoteModeSelect *select, WifiNoteDraw *draw, u32 msg, HeapID heapId);
static BOOL WifiNote_UpdateStream(PrintStream *stream, BOOL *paused);
static BOOL WifiNoteModeSelect_IsMessageDone(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteModeSelect_ClearMessage(WifiNoteModeSelect *select, WifiNoteDraw *draw);
static BOOL WifiNoteModeSelect_CanEnter(WifiNoteModeSelect *select, WifiNoteData *data);
static void WifiNoteFriendList_Init(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static BOOL WifiNoteFriendList_Main(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteFriendList_Exit(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteFriendList_InitDraw(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId);
static void WifiNoteFriendList_ExitDraw(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteFriendList_Show(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteFriendList_Hide(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static u32 WifiNoteFriendList_Decide(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, u32 input);
static u32 WifiNoteFriendList_Keys(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static u32 WifiNoteFriendList_Touch(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, BOOL *touched);
static u32 WifiNoteFriendList_Input(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteFriendList_ScrollStart(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                           HeapID heapId);
static BOOL WifiNoteFriendList_Scroll(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static BOOL WifiNoteFriendList_ScrollEnd(WifiNoteFriendList *list, WifiNoteDraw *draw);
static u64 WifiNoteFriendList_GetFriendKey(WifiNoteFriendList *list, WifiNoteData *data);
static void WifiNoteFriendList_StartMenuMessage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                                HeapID heapId);
static void WifiNoteFriendList_OpenMenu(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId);
static u32 WifiNoteFriendList_UpdateMenu(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static BOOL WifiNoteFriendList_StartCodeMessage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                                HeapID heapId);
static void WifiNoteFriendList_StartDeleteMessage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                                  HeapID heapId);
static BOOL WifiNoteFriendList_OpenYesNumber(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                             HeapID heapId);
static void WifiNoteFriendList_DrawPage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, s32 page,
                                        s32 pos, u32 area, HeapID heapId);
static void WifiNoteFriendList_SetPage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, s32 page,
                                       s32 pos, HeapID heapId);
static void WifiNoteFriendList_ScrollFunction0(WifiNoteFriendList *list, WifiNoteDraw *draw, s16 page,
                                               s16 previousPage);
static void WifiNoteFriendList_ScrollFunction2(WifiNoteFriendList *list, WifiNoteDraw *draw, s16 page,
                                               s16 previousPage);
static void WifiNoteFriendList_RequestScroll(WifiNoteFriendList *list, WifiNoteData *data, u32 dir);
static void WifiNoteFriendList_StartMessage(WifiNoteFriendList *list, WifiNoteDraw *draw, u32 msg, HeapID heapId);
static BOOL WifiNoteFriendList_IsMessageDone(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteFriendList_ClearMessage(WifiNoteFriendList *list, WifiNoteDraw *draw);
static void WifiNoteFriendList_EraseMessage(WifiNoteFriendList *list);
static s32 WifiNoteFriendList_GetFriend(WifiNoteFriendList *list);
static void WifiNoteFriendList_StartErase(WifiNoteFriendList *list, WifiNoteDraw *draw);
static BOOL WifiNoteFriendList_UpdateErase(WifiNoteFriendList *list, WifiNoteDraw *draw);
static void WifiNoteFriendList_EndErase(WifiNoteFriendList *list, WifiNoteDraw *draw);
static void WifiNoteListArea_Init(WifiNoteListArea *area, WifiNoteDraw *draw, const WifiNoteScreenArea *screenArea,
                                  u32 charOffset, HeapID heapId);
static void WifiNoteListArea_Exit(WifiNoteListArea *area, WifiNoteDraw *draw);
static void WifiNoteListArea_DrawBG(WifiNoteListArea *area, WifiNoteDraw *draw, WifiNoteScreens *screens);
static void WifiNoteListArea_DrawFriends(WifiNoteListArea *area, WifiNoteData *data, WifiNoteDraw *draw,
                                         Wifi2DCharacterSystem *charSystem, WifiNoteScreens *screens,
                                         WifiNoteFriends *friends, s32 page, HeapID heapId);
static void WifiNoteListArea_Draw(WifiNoteListArea *area, WifiNoteData *data, WifiNoteDraw *draw,
                                  Wifi2DCharacterSystem *charSystem, WifiNoteScreens *screens, WifiNoteFriends *friends,
                                  s32 page, HeapID heapId);
static void WifiNoteListArea_Clear(WifiNoteListArea *area, WifiNoteDraw *draw, WifiNoteScreens *screens);
static void WifiNoteListArea_DeleteActors(WifiNoteListArea *area, WifiNoteDraw *draw);
static void WifiNoteListArea_DrawFriend(WifiNoteListArea *area, Wifi2DCharacterSystem *charSystem, WifiNoteDraw *draw,
                                        WifiNoteScreens *screens, s32 friendPosition, WifiList *wifiList, u32 index,
                                        HeapID heapId);
static void WifiNoteListArea_DrawFrame(WifiNoteListArea *area, WifiNoteDraw *draw, WifiNoteScreens *screens, s32 pos,
                                       HeapID heapId);
static BOOL WifiNoteCodeInput_Main(WifiNoteCodeInput *codeInput, WifiNoteWork *work, WifiNoteData *data,
                                   WifiNoteDraw *draw, HeapID heapId);
static NameEntryParam *WifiNoteCodeInput_CreateNameParam(WifiNoteCodeInput *codeInput, WifiNoteData *data, BOOL isNew,
                                                         HeapID heapId);
static void WifiNoteMyCode_Init(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static BOOL WifiNoteMyCode_Main(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteMyCode_Exit(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw);
static s32 WifiNoteMyCode_Input(WifiNoteMyCode *myCode, WifiNoteData *data);
static void WifiNoteMyCode_InitDraw(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteMyCode_ExitDraw(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteMyCode_Show(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteMyCode_Hide(WifiNoteMyCode *myCode, WifiNoteDraw *draw);
static void WifiNoteFriendInfo_Init(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static BOOL WifiNoteFriendInfo_Main(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static u32 WifiNoteFriendInfo_Decide(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, u32 input);
static u32 WifiNoteFriendInfo_Keys(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw);
static u32 WifiNoteFriendInfo_Touch(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, BOOL *touched);
static u32 WifiNoteFriendInfo_Input(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteFriendInfo_ScrollStart(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw,
                                           HeapID heapId);
static BOOL WifiNoteFriendInfo_Scroll(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteFriendInfo_InitDraw(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId);
static void WifiNoteFriendInfo_ExitDraw(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw);
static void WifiNoteFriendInfo_Show(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteFriendInfo_Hide(WifiNoteFriendInfo *info, WifiNoteDraw *draw);
static void WifiNoteFriendInfo_HideForNext(WifiNoteFriendInfo *info, WifiNoteDraw *draw);
static void WifiNoteFriendInfo_Draw(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteFriendInfo_HideWindows(WifiNoteFriendInfo *info);
static void WifiNoteFriendInfo_SetPage(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, u32 area,
                                       s32 page, HeapID heapId);
static void WifiNoteFriendInfo_DrawTabs(WifiNoteFriendInfo *info, WifiNoteDraw *draw, u32 tab);
static void WifiNoteFriendInfo_ClearTabs(WifiNoteFriendInfo *info, WifiNoteDraw *draw);
static BOOL WifiNoteData_MoveFriend(WifiNoteData *data, u32 dir);
static BOOL WifiNoteData_CanMoveFriend(WifiNoteData *data, u32 dir);
static void WifiNoteFriendInfo_LoadScreens(WifiNoteInfoScreen *screens, WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteFriendInfo_FreeScreens(WifiNoteInfoScreen *screens);
static void WifiNoteFriendInfo_CreateWindows(WifiNoteFriendInfo *info, WifiNoteDraw *draw);
static void WifiNoteFriendInfo_FreeWindows(WifiNoteFriendInfo *info, WifiNoteDraw *draw);
static void WifiNoteInfoArea_Init(WifiNoteInfoArea *area, WifiNoteDraw *draw, const WifiNoteScreenArea *screenArea,
                                  u32 charOffset, HeapID heapId);
static void WifiNoteInfoArea_Exit(WifiNoteInfoArea *area);
static void WifiNoteInfoArea_SetWindows(WifiNoteInfoArea *area, WifiNoteDraw *draw, u32 index, u32 count,
                                        const WifiNoteWindowRect *rects, HeapID heapId);
static void WifiNoteInfoArea_ResetWindows(WifiNoteInfoArea *area, u32 index);
static void WifiNoteInfoArea_HideWindows(WifiNoteInfoArea *area, u32 index);
static void WifiNoteInfoArea_Hide(WifiNoteInfoArea *area, WifiNoteDraw *draw);
static void WifiNote_ClearScreenArea(WifiNoteDraw *draw, const WifiNoteScreenArea *area);
static void WifiNoteFriendInfo_Print(PrintWindow *window, WifiNoteData *data, WifiNoteDraw *draw, u32 msg, u32 x, u32 y,
                                     u32 color);
static u64 WifiNote_StringToFriendKey(const StringBuf *str, BOOL *valid);
static BOOL WifiNote_IsNextPressed(WifiNoteData *data);
static void WifiNoteDraw_InitBlink(WifiNoteDraw *draw, HeapID heapId);
static void WifiNoteDraw_ExitBlink(WifiNoteDraw *draw);
static void WifiNoteModeSelect_SetButtonPalette(u32 button, u32 palette);
static void WifiNoteModeSelect_ClearCursor(WifiNoteDraw *draw, u32 button);
static void WifiNoteModeSelect_SetCursor(WifiNoteDraw *draw, u32 button);
static void WifiNoteModeSelect_MoveCursor(WifiNoteDraw *draw, u32 button, u32 previousButton);
static void WifiNoteModeSelect_DrawCursor(WifiNoteModeSelect *select);
static BOOL WifiNoteModeSelect_UpdateButton(WifiNoteModeSelect *select);
static void WifiNoteFriendList_SetButtonPalette(u32 pos, u32 palette);
static void WifiNoteFriendList_ClearCursor(WifiNoteDraw *draw, u32 pos);
static void WifiNoteFriendList_SetCursor(WifiNoteDraw *draw, u32 pos);
static void WifiNoteFriendList_MoveCursor(WifiNoteDraw *draw, u32 pos, u32 previousPosition);
static void WifiNoteFriendList_DrawCursor(WifiNoteFriendList *list);
static BOOL WifiNoteFriendList_UpdateButton(WifiNoteFriendList *list);
static void WifiNoteDraw_StartReturnAnim(WifiNoteDraw *draw);
static void WifiNoteDraw_StartExitAnim(WifiNoteDraw *draw);
static void WifiNote_SetBrightness(BOOL normal);
static void WifiNoteFriendList_SetPageCursor(WifiNoteFriendList *list, s32 page);
static void WifiNoteDraw_ShowTitle(WifiNoteDraw *draw);
static void WifiNoteDraw_ClearPrintWindows(WifiNoteDraw *draw);
static void WifiNoteDraw_AddPrintWindow(WifiNoteDraw *draw, PrintWindow *window);
static void WifiNoteDraw_FlushPrintWindows(WifiNoteDraw *draw);
static void WifiNote_ShowWindow(BmpWindow *window);
static void WifiNoteFriendInfo_FreeTrainer(WifiNoteFriendInfo *info);

// The most digits that WifiNote_StringToFriendKey reads. The compiler folds it into the code, but only a table is
// still in the ROM's data, and only a table's element is compared as an int
static const u8 sWifiNoteFriendKeyDigitsMax[1] = { 18 };

static const BGSystemVRAMConfig sWifiNoteVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// The NSCRs of the roster's page and of a record's tabs
static const u8 sWifiNoteScreenFiles[2] = { 8, 9 };

// The row of a record's tabs in their screen
static const u8 sWifiNoteFriendInfoTabSrcY[2] = { 24, 16 };

// The messages of WifiNoteData_AddFriend's results
static const u8 sWifiNoteModeSelectAddFriendMsgs[3] = {
    0,
    WifiNote_Text_FriendCodeWrong,
    WifiNote_Text_FriendCodeHasAlready,
};

// The windows of a record's eight parts, which nothing reads. The compiler sorts a file's data by size, and not
// stably: this order of the definitions, and the places of the VRAM config and the surface setup, are what give the
// ROM's order
static const WifiNoteWindowRect sWifiNoteFriendInfoRects6[1] = { { 2, 5, 20, 11 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects1[1] = { { 2, 5, 22, 11 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects5[1] = { { 2, 5, 20, 11 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects0[1] = { { 2, 5, 12, 2 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects3[1] = { { 2, 1, 14, 2 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects2[1] = { { 5, 5, 9, 2 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects7[1] = { { 1, 5, 27, 2 } };
static const WifiNoteWindowRect sWifiNoteFriendInfoRects4[1] = { { 2, 5, 26, 11 } };

// The screens of the menu's buttons, then of its return and X buttons
static const u8 sWifiNoteModeSelectModes[5] = {
    WIFI_NOTE_MODE_FRIEND_LIST, WIFI_NOTE_MODE_CODE_INPUT, WIFI_NOTE_MODE_MY_CODE,
    WIFI_NOTE_MODE_RETURN,      WIFI_NOTE_MODE_EXIT,
};

static const u8 sWifiNoteFriendInfoWindowCounts[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };

// The return and X buttons
static const TouchRect sWifiNoteMyCodeTouchRects[] = {
    { 168, 191, 232, 255 },
    { 168, 191, 200, 223 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const u32 sWifiNoteFriendInfoCharOffsets[FRIEND_INFO_AREA_COUNT] = { 1, 501, 501 };

static const u8 sWifiNoteFriendInfoTabX[2][8] = {
    { 0, 14, 28, 0, 0, 0, 0, 0 },
    { 0, 4, 8, 12, 16, 20, 24, 28 },
};

static const u8 sWifiNoteFriendInfoTabWidth[2][8] = {
    { 14, 14, 4, 0, 0, 0, 0, 0 },
    { 4, 4, 4, 4, 4, 4, 4, 4 },
};

// The page shown, and the pages to its right and to its left
static const WifiNoteScreenArea sWifiNoteScreenAreas[3] = {
    { 0, 0, 32, 24 },
    { 32, 0, 32, 24 },
    { -32, 0, 32, 24 },
};

// The up and down arrows, then the return and X buttons
static const TouchRect sWifiNoteFriendInfoTouchRects[] = {
    { 168, 191, 16, 39 },   { 168, 191, 48, 71 },        { 168, 191, 232, 255 },
    { 168, 191, 200, 223 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static CellActorSurfaceSetup sWifiNoteSurfaceSetup = { 0, 0, 256, 192, 0, 0 };

static const TouchRect sWifiNoteModeSelectTouchRects[] = {
    { 42, 69, 19, 236 },    { 82, 109, 19, 236 },   { 122, 149, 19, 236 },
    { 168, 191, 232, 255 }, { 168, 191, 200, 223 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static const WifiNoteWindowRect sWifiNoteFriendInfoWindowRects[FRIEND_INFO_WINDOW_COUNT] = {
    { 26, 1, 5, 2 },  { 14, 5, 14, 2 },  { 23, 8, 4, 2 },  { 23, 10, 4, 2 }, { 27, 8, 4, 2 },
    { 27, 10, 4, 2 }, { 14, 13, 12, 2 }, { 27, 13, 4, 2 }, { 2, 17, 17, 2 }, { 20, 17, 10, 2 },
};

// A page's eight friends, the return and X buttons, and the four page tabs
static const TouchRect sWifiNoteFriendListTouchRects[] = {
    { 32, 64, 16, 128 },    { 64, 96, 16, 128 },    { 96, 128, 16, 128 },        { 128, 160, 16, 128 },
    { 32, 64, 128, 240 },   { 64, 96, 128, 240 },   { 96, 128, 128, 240 },       { 128, 160, 128, 240 },
    { 168, 191, 232, 255 }, { 168, 191, 200, 223 }, { 168, 191, 8, 31 },         { 168, 191, 32, 55 },
    { 168, 191, 56, 79 },   { 168, 191, 80, 103 },  { TOUCH_RECT_END, 0, 0, 0 },
};

const GameProcFunctions WIFI_NOTE_PROC_FUNCTIONS = { WifiNote_ProcInit, WifiNote_ProcMain, WifiNote_ProcExit };

static const WifiNoteListMenuItem sWifiNoteFriendListMenu[2][4] = {
    {
        { WifiNote_Text_Details, FRIEND_LIST_SEQUENCE_INFO },
        { WifiNote_Text_RewriteName, FRIEND_LIST_SEQUENCE_NAME },
        { WifiNote_Text_Delete, FRIEND_LIST_SEQUENCE_DELETE_MESSAGE },
        { WifiNote_Text_Cancel, FRIEND_LIST_SEQUENCE_MAIN },
    },
    {
        { WifiNote_Text_CheckFriendCode, FRIEND_LIST_SEQUENCE_CODE },
        { WifiNote_Text_RewriteName, FRIEND_LIST_SEQUENCE_NAME },
        { WifiNote_Text_Delete, FRIEND_LIST_SEQUENCE_DELETE_MESSAGE },
        { WifiNote_Text_Cancel, FRIEND_LIST_SEQUENCE_MAIN },
    },
};

static const WifiNoteListPosition sWifiNoteFriendListPosition[FRIEND_LIST_PAGE_SIZE] = {
    { 2, 4, 15, 4, 2, 2, 8 },  { 2, 8, 15, 4, 2, 2, 8 },  { 2, 12, 15, 4, 2, 2, 8 },  { 2, 16, 15, 4, 2, 2, 8 },
    { 16, 4, 15, 4, 2, 2, 8 }, { 16, 8, 15, 4, 2, 2, 8 }, { 16, 12, 15, 4, 2, 2, 8 }, { 16, 16, 15, 4, 2, 2, 8 },
};

static const BGSetup sWifiNoteBGSetups[5] = {
    {
        0,
        0,
        0x800,
        0,
        BGRES_256x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0xc000),
        GX_BG_CHARBASE(0x00000),
        0x4000,
        GX_BG_EXTPLTT_01,
        3,
        GX_BG_AREAOVER_XLU,
        FALSE,
    },
    {
        0,
        0,
        0x800,
        0,
        BGRES_256x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0xc800),
        GX_BG_CHARBASE(0x04000),
        0x8000,
        GX_BG_EXTPLTT_01,
        0,
        GX_BG_AREAOVER_XLU,
        FALSE,
    },
    {
        0,
        0,
        0x1000,
        0,
        BGRES_512x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0xd000),
        GX_BG_CHARBASE(0x10000),
        0x8000,
        GX_BG_EXTPLTT_01,
        2,
        GX_BG_AREAOVER_XLU,
        FALSE,
    },
    {
        0,
        0,
        0x1000,
        0,
        BGRES_512x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0xe000),
        GX_BG_CHARBASE(0x18000),
        0x8000,
        GX_BG_EXTPLTT_01,
        1,
        GX_BG_AREAOVER_XLU,
        FALSE,
    },
    {
        0,
        0,
        0x800,
        0,
        BGRES_256x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0xf800),
        GX_BG_CHARBASE(0x00000),
        0x8000,
        GX_BG_EXTPLTT_01,
        0,
        GX_BG_AREAOVER_XLU,
        FALSE,
    },
};

// What the roster does every six frames of its scroll
static WifiNoteScrollFunction sWifiNoteFriendListScrollFuncs[4] = { WifiNoteFriendList_ScrollFunction0, NULL,
                                                                    WifiNoteFriendList_ScrollFunction2, NULL };

// The up and down arrows, then the return and X buttons, with the menus' common graphics
static CellActorSetup sWifiNoteButtonSetups[4] = {
    { 16, 168, 2, 8, 2 },
    { 48, 168, 3, 8, 2 },
    { 232, 168, 1, 0, 2 },
    { 200, 168, 0, 0, 2 },
};

static const WifiNoteWindowRect *sWifiNoteFriendInfoRects[8] = {
    sWifiNoteFriendInfoRects0, sWifiNoteFriendInfoRects1, sWifiNoteFriendInfoRects2, sWifiNoteFriendInfoRects3,
    sWifiNoteFriendInfoRects4, sWifiNoteFriendInfoRects5, sWifiNoteFriendInfoRects6, sWifiNoteFriendInfoRects7,
};

static inline void WifiNote_HideWindow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

static inline void WifiNote_ShowWindowNow(BmpWindow *window) {
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

static inline void WifiNote_LoadScreen(u8 bg, const NNSG2dScreenData *screen) {
    GFL_BGSystemLoadScriptAreaAll(bg, screen->rawData, 0, 0, screen->screenWidth / 8, screen->screenHeight / 8);
}

static BOOL WifiNote_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiNoteWork *work;

    GFL_OvlLoad(OVERLAY_WIFICLUB);
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_NOTE, 0xc0000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiNoteWork), HEAPID_WIFI_NOTE);
    MI_CpuFill8(work, 0, sizeof(WifiNoteWork));
    work->param = param;
    work->vblankTask = NULL;
    WifiNoteData_Init(&work->data, work->param, HEAPID_WIFI_NOTE);
    WifiNoteDraw_Init(&work->draw, &work->data, HEAPID_WIFI_NOTE);
    if (work->vblankTask == NULL) {
        work->vblankTask = GFL_VBlankTCBAdd(WifiNote_VBlank, work, 16);
    }
    return TRUE;
}

static BOOL WifiNote_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    WifiNoteWork *work = data;
    BOOL done;

    switch (*state) {
    case STATE_RUN:
        switch (work->mode) {
        case WIFI_NOTE_MODE_SELECT:
            done = WifiNoteModeSelect_Main(&work->modeSelect, &work->data, &work->draw, HEAPID_WIFI_NOTE);
            break;
        case WIFI_NOTE_MODE_FRIEND_LIST:
            done = WifiNoteFriendList_Main(&work->friendList, &work->data, &work->draw, HEAPID_WIFI_NOTE);
            break;
        case WIFI_NOTE_MODE_CODE_INPUT:
            done = WifiNoteCodeInput_Main(&work->codeInput, work, &work->data, &work->draw, HEAPID_WIFI_NOTE);
            break;
        case WIFI_NOTE_MODE_MY_CODE:
            done = WifiNoteMyCode_Main(&work->myCode, &work->data, &work->draw, HEAPID_WIFI_NOTE);
            break;
        case WIFI_NOTE_MODE_FRIEND_INFO:
            done = WifiNoteFriendInfo_Main(&work->friendInfo, &work->data, &work->draw, HEAPID_WIFI_NOTE);
            break;
        case WIFI_NOTE_MODE_RETURN:
            work->param->result = WIFI_NOTE_RESULT_RETURN;
            return TRUE;
        case WIFI_NOTE_MODE_EXIT:
            work->param->result = WIFI_NOTE_RESULT_EXIT;
            return TRUE;
        }
        if (done == TRUE) {
            work->mode = work->data.nextMode;
            work->data.seq = work->data.nextSequence;
            work->wait = 4;
            *state = STATE_WAIT;
        }
        break;
    case STATE_WAIT:
        work->wait--;
        if (work->wait <= 0) {
            *state = STATE_RUN;
        }
        break;
    }
    WifiNoteDraw_Main(&work->draw);
    return FALSE;
}

static BOOL WifiNote_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiNoteWork *work = data;

    GFL_TCBRemove(work->vblankTask);
    work->vblankTask = NULL;
    WifiNoteDraw_Exit(&work->draw);
    WifiNoteData_Exit(&work->data, work->param);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_NOTE);
    GFL_OvlUnload(OVERLAY_APP_UI);
    GFL_OvlUnload(OVERLAY_WIFICLUB);
    return TRUE;
}

static void WifiNote_VBlank(TCB *tcb, void *data) {
    WifiNoteWork *work = data;

    WifiNoteDraw_VBlank(&work->draw);
}

// Starts the screen's graphics again after the name or code entry, and ends them before it
static void WifiNote_InitDraw(WifiNoteWork *work, HeapID heapId) {
    WifiNoteDraw_Init(&work->draw, &work->data, heapId);
    if (work->vblankTask == NULL) {
        work->vblankTask = GFL_VBlankTCBAdd(WifiNote_VBlank, work, 16);
    }
}

static void WifiNote_ExitDraw(WifiNoteWork *work) {
    GFL_TCBRemove(work->vblankTask);
    work->vblankTask = NULL;
    WifiNoteDraw_Exit(&work->draw);
}

// charOffset is not used
static void WifiNote_CreateWindow(WifiNoteDraw *draw, PrintWindow *window, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                  u8 palette, u32 charOffset, u8 color) {
    window->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(window->window), color);
    BmpWindow_FlushChar(window->window);
    WifiNoteDraw_AddPrintWindow(draw, window);
}

static void WifiNoteData_Init(WifiNoteData *data, WifiNoteParam *param, HeapID heapId) {
    data->gameData = param->gameData;
    data->name = GFL_StringBufCreate(128, heapId);
    data->code = GFL_StringBufCreate(128, heapId);
    data->touch = GCTX_HIDIsUsingTouch();
    data->textSpeed = TextSpeed_GetCurrentWait();
    data->frameType = 0;
    data->lrEnabled = TRUE;
}

static void WifiNoteData_Exit(WifiNoteData *data, WifiNoteParam *param) {
    GCTX_HIDSetUsingTouch(data->touch);
    GFL_StringBufFree(data->name);
    GFL_StringBufFree(data->code);
}

static void WifiNoteData_SetNext(WifiNoteData *data, u8 mode, u8 seq) {
    data->nextMode = mode;
    data->nextSequence = seq;
}

static void WifiNoteData_SetEntered(WifiNoteData *data, const StringBuf *name, const StringBuf *code) {
    if (name != NULL) {
        GFL_StringBufCopy(data->name, name);
    }
    if (code != NULL) {
        GFL_StringBufCopy(data->code, code);
    }
}

// Registers a friend by Friend Code in the first free place of the Wi-Fi list. Returns 0, or 1 when the code is
// wrong and 2 when it is in the list already
static u32 WifiNoteData_AddFriend(WifiNoteData *data, StringBuf *code, StringBuf *name) {
    int i;
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    u64 myKey = DWC_CreateFriendKey(WifiList_GetMyUserData(wifiList));

    for (i = 0; i < WIFI_LIST_FRIEND_MAX; i++) {
        if (!WifiList_IsFriendValid(wifiList, i)) {
            BOOL valid;
            int index;
            u64 key = WifiNote_StringToFriendKey(code, &valid);

            if (valid == TRUE && key != myKey) {
                if (!DWC_CheckFriendKey(WifiList_GetMyUserData(wifiList), key)) {
                    return 1;
                }
                if (!WifiList_FindFriendKey(wifiList, key, &index)) {
                    return 2;
                }
                DWC_CreateFriendKeyToken(WifiList_GetFriendData(wifiList, i), key);
                WifiList_StoreFriendName(wifiList, i, name);
                WifiList_SetFriendParam(wifiList, i, WIFI_LIST_FRIEND_GENDER, WIFI_LIST_GENDER_UNKNOWN);
                return 0;
            }
            return 1;
        }
    }
    return 0;
}

static void WifiNoteData_SetOldName(WifiNoteData *data, const u16 *name) {
    data->oldName = name;
    data->hasOldName = TRUE;
}

static void WifiNoteData_SetFriendPosition(WifiNoteData *data, s32 pos) {
    data->friendPosition = pos;
}

static void WifiNoteData_MakeFriends(WifiNoteData *data) {
    int i;
    WifiList *wifiList;

    MI_CpuFill8(&data->friends, 0, sizeof(WifiNoteFriends));
    wifiList = GameData_GetWifiList(data->gameData);
    data->friends.count = 0;
    for (i = 0; i < WIFI_LIST_FRIEND_MAX; i++) {
        if (WifiList_IsFriendValid(wifiList, i) == TRUE) {
            data->friends.index[data->friends.count] = i;
            if (WifiList_GetFriendParam(wifiList, i, WIFI_LIST_FRIEND_GENDER) == WIFI_LIST_GENDER_UNKNOWN) {
                data->friends.number[data->friends.count] = 0xff;
            } else {
                data->friends.number[data->friends.count] = data->friends.metCount++;
            }
            data->friends.count++;
        }
    }
}

static void WifiNoteDraw_Init(WifiNoteDraw *draw, WifiNoteData *data, HeapID heapId) {
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetDisplayLayout(0);
    draw->arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_NOTE, heapId);
    draw->heapId = heapId;
    WifiNoteDraw_InitVRAM();
    WifiNoteDraw_InitBG(draw, heapId);
    WifiNoteDraw_InitCellActor(draw, heapId);
    WifiNoteDraw_InitMessage(draw, heapId);
    WifiNoteDraw_InitTitle(draw, data, heapId);
    WifiNoteDraw_InitActors(draw, heapId);
    WifiNoteDraw_LoadScreens(draw, heapId);
    WifiNoteDraw_InitBlink(draw, heapId);
    GFL_NetSetIconScreen(TRUE, HEAPID_WIFI_NOTE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void WifiNoteDraw_Main(WifiNoteDraw *draw) {
    if (draw->queue != NULL) {
        PrintQueue_Main(draw->queue);
        WifiNoteDraw_FlushPrintWindows(draw);
    }
    if (draw->tcbManager != NULL) {
        GFL_TCBExManagerUpdate(draw->tcbManager);
    }
    CellActorSystem_Draw();
}

static void WifiNoteDraw_VBlank(WifiNoteDraw *draw) {
    CellActorSystem_VBlank();
}

static void WifiNoteDraw_Exit(WifiNoteDraw *draw) {
    WifiNoteDraw_ExitBlink(draw);
    WifiNoteDraw_ExitActors(draw);
    WifiNoteDraw_FreeScreens(draw);
    WifiNoteDraw_ExitTitle(draw);
    WifiNoteDraw_ExitMessage(draw);
    WifiNoteDraw_ExitCellActor(draw);
    WifiNoteDraw_ExitBG(draw);
    GFL_ArcToolFree(draw->arc);
}

static void WifiNoteDraw_InitVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sWifiNoteVRAMConfig);
}

static void WifiNoteDraw_InitBG(WifiNoteDraw *draw, HeapID heapId) {
    int i;

    GFL_BGSystemCreate(heapId);
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&config);
    }
    for (i = 0; i < 5; i++) {
        GFL_BGSystemCreateBG(i, &sWifiNoteBGSetups[i], BGMODE_TEXT);
        GFL_BGSystemClearCharCore(i, BGSYS_TILE_SIZE_16, 0, heapId);
        GFL_BGSystemFillScript(i, 0);
        GFL_BGSystemSetBGEnabled(i, TRUE);
    }
    GFL_G2DIOLoadArcNCLRDefault(draw->arc, 0, 0, 0, 0xc0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(draw->arc, 0, 4, 0, 0xc0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(draw->arc, 3, 0, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(draw->arc, 3, 2, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(draw->arc, 3, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(draw->arc, 5, 0, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(draw->arc, 14, 4, 0, 0, FALSE, heapId);
}

static void WifiNoteDraw_ExitBG(WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < 5; i++) {
        GFL_BGSystemReleaseBG(i);
    }
    GFL_BGSystemFree();
}

static void WifiNoteDraw_InitCellActor(WifiNoteDraw *draw, HeapID heapId) {
    CellActorSystemSetup setup = gCellActorSystemSetupSplitScreens;
    ArcTool *arc;

    setup.oamStartMain = 16;
    setup.oamCountMain = 112;
    CellActorSystem_Create(&setup, &sWifiNoteVRAMConfig, heapId);
    draw->unit = CellActorUnit_Create(32, 0, heapId);
    CellActorUnit_UseSystemRenderer(draw->unit);
    draw->renderer = CellActorRenderer_Create(&sWifiNoteSurfaceSetup, 1, heapId);
    draw->scrollUnit = CellActorUnit_Create(18, 1, heapId);
    CellActorUnit_SetRenderer(draw->scrollUnit, draw->renderer);
    draw->chars[0] = CellActorSystem_LoadChars(draw->arc, 4, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    draw->palettes[0] = CellActorSystem_LoadPltt(draw->arc, 1, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    draw->cellAnims[0] = CellActorSystem_LoadCellAnims(draw->arc, 15, 16, heapId);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    draw->chars[1] =
        CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    draw->palettes[1] =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0x60, heapId);
    draw->cellAnims[1] = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(2),
                                                       AppMenuCommon_GetTouchBarAnimFile(2), heapId);
    GFL_ArcToolFree(arc);
}

static void WifiNoteDraw_ExitCellActor(WifiNoteDraw *draw) {
    u32 i;

    for (i = 0; i < 2; i++) {
        CellActorSystem_FreeChars(draw->chars[i]);
    }
    for (i = 0; i < 2; i++) {
        CellActorSystem_FreePltt(draw->palettes[i]);
    }
    for (i = 0; i < 2; i++) {
        CellActorSystem_FreeCellAnims(draw->cellAnims[i]);
    }
    CellActorUnit_Delete(draw->scrollUnit);
    CellActorRenderer_Delete(draw->renderer);
    CellActorUnit_Delete(draw->unit);
    CellActorSystem_Delete();
}

static void WifiNoteDraw_InitMessage(WifiNoteDraw *draw, HeapID heapId) {
    GFL_TextRndResetColorIndexLUT();
    draw->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    draw->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_NOTE, heapId);
    draw->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    draw->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 3, 0x100);
    draw->stream = NULL;
    draw->queue = PrintQueue_CreateDefault(heapId);
}

static void WifiNoteDraw_ExitMessage(WifiNoteDraw *draw) {
    PrintQueue_Clear(draw->queue);
    PrintQueue_Free(draw->queue);
    draw->queue = NULL;
    if (draw->stream != NULL) {
        PrintStream_Delete(draw->stream);
        draw->stream = NULL;
    }
    GFL_TCBExManagerFree(draw->tcbManager);
    draw->tcbManager = NULL;
    GFL_FontFree(draw->font);
    GFL_MessageDataFree(draw->messageData);
    GFL_WordSetSystemFree(draw->wordSet);
}

static void WifiNoteDraw_InitTitle(WifiNoteDraw *draw, const WifiNoteData *data, HeapID heapId) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x140, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, heapId);
    LoadSystemMessageBox(1, 70, 11, data->frameType, heapId);
    BmpWindow_InitAllocator(heapId);
    WifiNote_CreateWindow(draw, &draw->title, 1, 1, 0, 24, 3, 10, 100, 0);
    draw->titleString = GFL_StringBufCreate(128, heapId);
    draw->titleTemp = GFL_StringBufCreate(128, heapId);
    draw->str = GFL_StringBufCreate(128, heapId);
    draw->temp = GFL_StringBufCreate(128, heapId);
}

static void WifiNoteDraw_ExitTitle(WifiNoteDraw *draw) {
    GFL_StringBufFree(draw->str);
    GFL_StringBufFree(draw->temp);
    GFL_StringBufFree(draw->titleString);
    GFL_StringBufFree(draw->titleTemp);
    BmpWindow_Free(draw->title.window);
    BmpWindow_FreeAllocator();
}

static void WifiNoteDraw_LoadScreens(WifiNoteDraw *draw, HeapID heapId) {
    int i;

    for (i = 0; i < 2; i++) {
        draw->screens.buffer[i] =
            GFL_G2DIOReadNSCRArc(draw->arc, sWifiNoteScreenFiles[i], FALSE, &draw->screens.screen[i], heapId);
    }
}

static void WifiNoteDraw_FreeScreens(WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < 2; i++) {
        GFL_HeapFree(draw->screens.buffer[i]);
    }
}

static void WifiNoteDraw_PrintTitle(WifiNoteDraw *draw, PrintWindow *window, u32 msg) {
    GFL_BitmapFill(BmpWindow_GetBitmap(window->window), 0);
    BmpWindow_FlushChar(window->window);
    GFL_MessageDataLoadStringBuffer(draw->messageData, msg, draw->titleTemp);
    GFL_WordSetFormatStringBuffer(draw->wordSet, draw->titleString, draw->titleTemp);
    PrintStringAligned(window, draw->queue, 0, 4, draw->titleString, draw->font, WIFI_NOTE_COLOR_WHITE,
                       PRINT_ALIGN_LEFT);
    WifiNote_ShowWindow(window->window);
}

static void WifiNoteDraw_HideTitle(WifiNoteDraw *draw) {
    WifiNote_HideWindow(draw->title.window);
}

// Sets a Friend Code's three groups of digits as the words 1 to 3
static void WifiNoteDraw_SetFriendCode(WifiNoteDraw *draw, u64 code) {
    WordSetNumber(draw->wordSet, 1, code / 100000000, 4, 2, TRUE);
    WordSetNumber(draw->wordSet, 2, (code / 10000) % 10000, 4, 2, TRUE);
    WordSetNumber(draw->wordSet, 3, code % 10000, 4, 2, TRUE);
}

// Sets a friend's name as the word 0
static void WifiNoteDraw_SetFriendName(WifiNoteDraw *draw, WifiNoteData *data, u32 index, HeapID heapId) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    PlayerInfo *playerInfo = PlayerInfo_Create(heapId);
    StringBuf *name = GFL_StringBufCreate(10, heapId);

    GFL_StringBufLoadString(name, WifiList_GetFriendName(wifiList, index));
    copyTrainerNameFromStringBuffer(playerInfo, name);
    GFL_StringBufFree(name);
    copyVarForText(draw->wordSet, 0, playerInfo);
    GFL_HeapFree(playerInfo);
}

// Sets the date the player last played with a friend, and returns whether there is one
static BOOL WifiNoteDraw_SetLastDate(WifiNoteDraw *draw, WifiNoteData *data, u32 index) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    BOOL result = TRUE;
    u32 number;

    number = WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_LAST_DAY);
    if (number == 0) {
        result = FALSE;
    }
    WordSetNumber(draw->wordSet, 2, number, 2, 0, TRUE);
    number = WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_LAST_YEAR);
    WordSetNumber(draw->wordSet, 0, number, 4, 1, TRUE);
    number = WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_LAST_MONTH);
    WordSetNumber(draw->wordSet, 1, number, 2, 0, TRUE);
    return result;
}

static void WifiNoteDraw_SetNumber(WifiNoteDraw *draw, u32 number) {
    WordSetNumber(draw->wordSet, 0, number, 4, 1, TRUE);
}

static void WifiNoteDraw_InitActors(WifiNoteDraw *draw, HeapID heapId) {
    int i;

    for (i = 0; i < 2; i++) {
        draw->arrows[i] = CellActor_Create(draw->unit, draw->chars[1], draw->palettes[1], draw->cellAnims[1],
                                           &sWifiNoteButtonSetups[i], 0, heapId);
        CellActor_SetAutoAnim(draw->arrows[i], TRUE);
        CellActor_SetVisible(draw->arrows[i], FALSE);
    }
    draw->returnButton = CellActor_Create(draw->unit, draw->chars[1], draw->palettes[1], draw->cellAnims[1],
                                          &sWifiNoteButtonSetups[2], 0, heapId);
    CellActor_SetVisible(draw->returnButton, TRUE);
    draw->exitButton = CellActor_Create(draw->unit, draw->chars[1], draw->palettes[1], draw->cellAnims[1],
                                        &sWifiNoteButtonSetups[3], 0, heapId);
    CellActor_SetVisible(draw->exitButton, TRUE);
}

static void WifiNoteDraw_ExitActors(WifiNoteDraw *draw) {
    int i;

    CellActor_Delete(draw->exitButton);
    CellActor_Delete(draw->returnButton);
    for (i = 0; i < 2; i++) {
        CellActor_Delete(draw->arrows[i]);
    }
}

static void WifiNoteDraw_SetArrowsVisible(WifiNoteDraw *draw, BOOL visible) {
    int i;

    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(draw->arrows[i], visible);
    }
}

static void WifiNoteDraw_SetArrowsAnimating(WifiNoteDraw *draw, BOOL animating) {
    int i;

    for (i = 0; i < 2; i++) {
        CellActor_SetAutoAnim(draw->arrows[i], animating);
    }
}

static void WifiNoteDraw_StartArrowAnim(WifiNoteDraw *draw, u32 arrow, u16 sequence) {
    CellActor_SetAutoAnim(draw->arrows[arrow], TRUE);
    CellActor_SetSequence(draw->arrows[arrow], sequence);
    CellActor_RestartAnim(draw->arrows[arrow]);
}

// A yes/no menu at the bottom right, above the message window if low
static AppTaskMenu *WifiNote_CreateYesNoMenu(AppTaskMenuItem *items, AppTaskMenuResource **res, BOOL low,
                                             HeapID heapId) {
    AppTaskMenuInit init;

    init.heapId = heapId;
    init.itemCount = 2;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    if (low == TRUE) {
        init.y = 18;
    } else {
        init.y = 12;
    }
    init.width = 8;
    init.height = 3;
    return AppTaskMenu_Create(&init, *res);
}

// Returns the item picked once its flash is over, and frees the menu, or -1
static s32 WifiNote_UpdateMenu(AppTaskMenu *menu) {
    AppTaskMenu_Update(menu);
    if (AppTaskMenu_IsFlashFinished(menu) == TRUE) {
        s32 pos = AppTaskMenu_GetCursorPosition(menu);

        AppTaskMenu_Free(menu);
        return pos;
    }
    return -1;
}

static void WifiNoteModeSelect_Init(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    data->touch = GCTX_HIDIsUsingTouch();
    WifiNoteModeSelect_InitDraw(select, data, draw, heapId);
}

static BOOL WifiNoteModeSelect_Main(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    BOOL result;

    switch (data->seq) {
    case MODE_SELECT_SEQUENCE_INIT:
        WifiNoteModeSelect_Init(select, data, draw, HEAPID_WIFI_NOTE);
        WifiNoteModeSelect_Show(select, data, draw);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq = MODE_SELECT_SEQUENCE_FADE_IN;
        break;
    case MODE_SELECT_SEQUENCE_FADE_IN:
        if (GFL_WipeIsFinished()) {
            data->seq = MODE_SELECT_SEQUENCE_MAIN;
        }
        break;
    case MODE_SELECT_SEQUENCE_INIT_NO_FADE:
        WifiNoteModeSelect_Init(select, data, draw, HEAPID_WIFI_NOTE);
        WifiNoteModeSelect_Show(select, data, draw);
        data->seq = MODE_SELECT_SEQUENCE_MAIN;
        break;
    case MODE_SELECT_SEQUENCE_MAIN:
        BlinkPaletteAnim_Main(draw->blink[0]);
        result = WifiNoteModeSelect_Input(select, data, draw);
        if (result) {
            if (select->cursor == MODE_SELECT_RETURN) {
                WifiNoteDraw_StartReturnAnim(draw);
            } else if (select->cursor == MODE_SELECT_EXIT) {
                WifiNoteDraw_StartExitAnim(draw);
            } else {
                select->buttonSequence = 0;
            }
            data->seq = MODE_SELECT_SEQUENCE_BUTTON;
        }
        break;
    case MODE_SELECT_SEQUENCE_BUTTON:
        if (select->cursor == MODE_SELECT_RETURN) {
            if (CellActor_IsAnimActive(draw->returnButton) == TRUE) {
                break;
            }
        } else if (select->cursor == MODE_SELECT_EXIT) {
            if (CellActor_IsAnimActive(draw->exitButton) == TRUE) {
                break;
            }
        } else if (WifiNoteModeSelect_UpdateButton(select) == TRUE) {
            break;
        }
        if (WifiNoteModeSelect_CanEnter(select, data) == TRUE) {
            WifiNoteModeSelect_SetNext(select, data);
            if (select->cursor == MODE_SELECT_RETURN) {
                data->seq = MODE_SELECT_SEQUENCE_FADE_OUT;
            } else if (select->cursor == MODE_SELECT_EXIT) {
                data->seq = MODE_SELECT_SEQUENCE_FADE_OUT;
            } else if (select->cursor == MODE_SELECT_CODE_INPUT) {
                data->seq = MODE_SELECT_SEQUENCE_FADE_OUT;
            } else {
                WifiNoteModeSelect_Hide(select, draw);
                WifiNoteModeSelect_Exit(select, data, draw);
                return TRUE;
            }
        } else {
            WifiNoteModeSelect_StartMessage(select, draw, WifiNote_Text_FriendRosterFull, heapId);
            data->seq = MODE_SELECT_SEQUENCE_MESSAGE;
        }
        break;
    case MODE_SELECT_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq++;
        break;
    case MODE_SELECT_SEQUENCE_FADE_OUT_WAIT:
        if (GFL_WipeIsFinished() == TRUE) {
            WifiNoteModeSelect_Exit(select, data, draw);
            return TRUE;
        }
        break;
    case MODE_SELECT_SEQUENCE_CODE_INIT:
        WifiNoteModeSelect_Init(select, data, draw, HEAPID_WIFI_NOTE);
        WifiNoteModeSelect_Show(select, data, draw);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq = MODE_SELECT_SEQUENCE_CODE_FADE_IN;
        break;
    case MODE_SELECT_SEQUENCE_CODE_FADE_IN:
        if (GFL_WipeIsFinished()) {
            PlayerInfo *playerInfo = PlayerInfo_Create(heapId);
            u64 code;

            copyTrainerNameFromStringBuffer(playerInfo, data->name);
            copyVarForText(draw->wordSet, 0, playerInfo);
            GFL_HeapFree(playerInfo);
            code = WifiNote_StringToFriendKey(data->code, &result);
            if (result) {
                WifiNoteDraw_SetFriendCode(draw, code);
                WifiNoteModeSelect_StartMessage(select, draw, WifiNote_Text_WillRegistered, heapId);
                data->seq = MODE_SELECT_SEQUENCE_CODE_MESSAGE;
            } else {
                WifiNoteModeSelect_StartMessage(select, draw, WifiNote_Text_FriendCodeWrong, heapId);
                data->seq = MODE_SELECT_SEQUENCE_MESSAGE;
            }
        }
        break;
    case MODE_SELECT_SEQUENCE_CODE_MESSAGE:
        if (WifiNoteModeSelect_IsMessageDone(select, data, draw)) {
            select->menu = WifiNote_CreateYesNoMenu(select->yesNoItems, &select->menuResource, TRUE, heapId);
            data->seq = MODE_SELECT_SEQUENCE_CODE_YES_NUMBER;
        }
        break;
    case MODE_SELECT_SEQUENCE_CODE_YES_NUMBER:
        switch (WifiNote_UpdateMenu(select->menu)) {
        case MENU_YES: {
            u32 error;

            data->touch = GCTX_HIDIsUsingTouch();
            error = WifiNoteData_AddFriend(data, data->code, data->name);
            if (error == 0) {
                WifiNoteModeSelect_ClearMessage(select, draw);
                WifiNoteModeSelect_DrawCursor(select);
                data->seq = MODE_SELECT_SEQUENCE_MAIN;
            } else {
                WifiNoteModeSelect_StartMessage(select, draw, sWifiNoteModeSelectAddFriendMsgs[error], heapId);
                data->seq = MODE_SELECT_SEQUENCE_MESSAGE;
            }
            break;
        }
        case MENU_NUMBER:
            data->touch = GCTX_HIDIsUsingTouch();
            WifiNoteModeSelect_ClearMessage(select, draw);
            WifiNoteModeSelect_DrawCursor(select);
            data->seq = MODE_SELECT_SEQUENCE_MAIN;
            break;
        }
        break;
    case MODE_SELECT_SEQUENCE_MESSAGE:
        if (WifiNoteModeSelect_IsMessageDone(select, data, draw)) {
            if (WifiNote_IsNextPressed(data) == TRUE) {
                WifiNoteModeSelect_ClearMessage(select, draw);
                WifiNoteModeSelect_DrawCursor(select);
                data->seq = MODE_SELECT_SEQUENCE_MAIN;
            }
        }
        break;
    }
    return FALSE;
}

static void WifiNoteModeSelect_Exit(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    WifiNoteModeSelect_ExitDraw(select, data, draw);
}

static void WifiNoteModeSelect_InitDraw(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId) {
    int i;
    StringBuf *str;
    StringBuf *temp;

    WifiNote_CreateWindow(draw, &select->menuWindow, 3, 4, 5, 24, 20, 10, 1, 0);
    WifiNote_CreateWindow(draw, &select->messageWindow, 1, 2, 19, 27, 4, 10, 172, 0);
    select->messageString = GFL_StringBufCreate(128, heapId);
    str = GFL_StringBufCreate(128, heapId);
    temp = GFL_StringBufCreate(128, heapId);
    copyVarForText(draw->wordSet, 0, GetGameDataPlayerInfo(data->gameData));
    for (i = 0; i < 3; i++) {
        u32 width;

        GFL_MessageDataLoadStringBuffer(draw->messageData, WifiNote_Text_CheckFriendRoster + i, temp);
        GFL_WordSetFormatStringBuffer(draw->wordSet, str, temp);
        width = GFL_FontGetBlockWidth(str, draw->font, 0);
        PrintStringAligned(&select->menuWindow, draw->queue, (192 - width) / 2, i * 40 + 8, str, draw->font,
                           WIFI_NOTE_COLOR_BLACK, PRINT_ALIGN_LEFT);
    }
    WifiNote_ShowWindow(select->menuWindow.window);
    GFL_StringBufFree(str);
    GFL_StringBufFree(temp);
    select->screenBuffer = GFL_G2DIOReadNSCRArc(draw->arc, 13, FALSE, &select->screen, heapId);
    select->yesNoItems[0].str = GFL_MessageDataLoadStringBufferNew(draw->messageData, WifiNote_Text_Yes);
    select->yesNoItems[0].color = WIFI_NOTE_MENU_COLOR;
    select->yesNoItems[0].type = 0;
    select->yesNoItems[1].str = GFL_MessageDataLoadStringBufferNew(draw->messageData, WifiNote_Text_No);
    select->yesNoItems[1].color = WIFI_NOTE_MENU_COLOR;
    select->yesNoItems[1].type = 0;
    select->menuResource = AppTaskMenuResource_Create(1, 14, draw->font, draw->queue, heapId);
}

static void WifiNoteModeSelect_ExitDraw(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    WifiNoteDraw_ClearPrintWindows(draw);
    WifiNoteDraw_AddPrintWindow(draw, &draw->title);
    AppTaskMenuResource_Free(select->menuResource);
    GFL_StringBufFree(select->yesNoItems[0].str);
    GFL_StringBufFree(select->yesNoItems[1].str);
    GFL_StringBufFree(select->messageString);
    BmpWindow_Free(select->messageWindow.window);
    BmpWindow_Free(select->menuWindow.window);
    GFL_HeapFree(select->screenBuffer);
}

static void WifiNoteModeSelect_Show(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    WifiNoteDraw_PrintTitle(draw, &draw->title, WifiNote_Text_PalPad);
    WifiNote_LoadScreen(2, select->screen);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 0);
    if (data->touch == FALSE) {
        WifiNoteModeSelect_SetCursor(draw, select->cursor);
    } else {
        GFL_BGSystemQueueScriptLoad(2);
    }
}

// Returns whether a button was picked
static BOOL WifiNoteModeSelect_Keys(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WifiNoteModeSelect_ClearCursor(draw, select->cursor);
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        select->cursor = MODE_SELECT_RETURN;
        return TRUE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        WifiNoteModeSelect_ClearCursor(draw, select->cursor);
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        select->cursor = MODE_SELECT_EXIT;
        return TRUE;
    }
    if (data->touch == TRUE) {
        if (GCTX_HIDGetPressedKeys() & WIFI_NOTE_KEYS) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            WifiNoteModeSelect_MoveCursor(draw, select->cursor, select->cursor);
            GCTX_HIDSetUsingTouch(FALSE);
            data->touch = FALSE;
        }
        return FALSE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        BlinkPaletteAnim_InitAnim(draw->blink[0]);
        return TRUE;
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (select->cursor != 0) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            WifiNoteModeSelect_MoveCursor(draw, select->cursor - 1, select->cursor);
            select->cursor--;
            return FALSE;
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (select->cursor < MODE_SELECT_MY_CODE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            WifiNoteModeSelect_MoveCursor(draw, select->cursor + 1, select->cursor);
            select->cursor++;
            return FALSE;
        }
    }
    return FALSE;
}

static s32 WifiNoteModeSelect_Touch(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    s32 hit = GFL_HIDGetTouchPressedRect(sWifiNoteModeSelectTouchRects);

    if (hit != TOUCH_RECT_NONE) {
        if (hit == MODE_SELECT_RETURN) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            WifiNoteModeSelect_ClearCursor(draw, select->cursor);
        } else if (hit == MODE_SELECT_EXIT) {
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            WifiNoteModeSelect_ClearCursor(draw, select->cursor);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            WifiNoteModeSelect_MoveCursor(draw, hit, select->cursor);
        }
        select->cursor = hit;
        GCTX_HIDSetUsingTouch(TRUE);
        data->touch = TRUE;
    }
    return hit;
}

static BOOL WifiNoteModeSelect_Input(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    if (WifiNoteModeSelect_Touch(select, data, draw) != TOUCH_RECT_NONE) {
        return TRUE;
    }
    return WifiNoteModeSelect_Keys(select, data, draw);
}

static void WifiNoteModeSelect_SetNext(WifiNoteModeSelect *select, WifiNoteData *data) {
    WifiNoteData_SetNext(data, sWifiNoteModeSelectModes[select->cursor], 0);
}

static void WifiNoteModeSelect_Hide(WifiNoteModeSelect *select, WifiNoteDraw *draw) {
    WifiNoteDraw_HideTitle(draw);
    GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 24, 16);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemFillScriptArea(3, 0, 0, 0, 32, 24, 16);
    GFL_BGSystemQueueScriptLoad(3);
    WifiNote_HideWindow(select->menuWindow.window);
}

static void WifiNoteModeSelect_StartMessage(WifiNoteModeSelect *select, WifiNoteDraw *draw, u32 msg, HeapID heapId) {
    StringBuf *temp;

    if (draw->stream != NULL) {
        PrintStream_Delete(draw->stream);
        draw->stream = NULL;
    }
    temp = GFL_StringBufCreate(128, heapId);
    GFL_BitmapFill(BmpWindow_GetBitmap(select->messageWindow.window), 15);
    GFL_MessageDataLoadStringBuffer(draw->messageData, msg, temp);
    GFL_WordSetFormatStringBuffer(draw->wordSet, select->messageString, temp);
    draw->stream = PrintStream_Create(select->messageWindow.window, 0, 0, select->messageString, draw->font,
                                      TextSpeed_GetCurrentWait(), draw->tcbManager, 10, draw->heapId, 0);
    BmpWindow_DrawFrame(select->messageWindow.window, 2, 70, 11);
    WifiNote_ShowWindowNow(select->messageWindow.window);
    GFL_StringBufFree(temp);
    WifiNote_SetBrightness(FALSE);
}

// Runs a message's stream, which the A and B buttons and the touch screen speed up and continue. Returns FALSE once
// the message is over
static BOOL WifiNote_UpdateStream(PrintStream *stream, BOOL *paused) {
    switch (PrintStream_GetState(stream)) {
    case STREAM_PRINTING:
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            PrintStream_SkipWait(stream, 0);
        }
        *paused = FALSE;
        break;
    case STREAM_WAITING:
        if (*paused == FALSE) {
            if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Continue(stream);
                *paused = TRUE;
            }
        }
        break;
    case STREAM_DONE:
        PrintStream_Delete(stream);
        *paused = FALSE;
        return FALSE;
    }
    return TRUE;
}

static BOOL WifiNoteModeSelect_IsMessageDone(WifiNoteModeSelect *select, WifiNoteData *data, WifiNoteDraw *draw) {
    if (!WifiNote_UpdateStream(draw->stream, &draw->streamPaused)) {
        data->touch = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void WifiNoteModeSelect_ClearMessage(WifiNoteModeSelect *select, WifiNoteDraw *draw) {
    WifiNote_SetBrightness(TRUE);
    BmpWindow_ClearFrame(select->messageWindow.window, 0);
    WifiNote_HideWindow(select->messageWindow.window);
}

// Whether the screen of the cursor's button can be entered: the code entry needs a free place in the Wi-Fi list
static BOOL WifiNoteModeSelect_CanEnter(WifiNoteModeSelect *select, WifiNoteData *data) {
    if (select->cursor == MODE_SELECT_CODE_INPUT) {
        int i;
        WifiList *wifiList = GameData_GetWifiList(data->gameData);

        for (i = 0; i < WIFI_LIST_FRIEND_MAX; i++) {
            if (!WifiList_IsFriendValid(wifiList, i)) {
                return TRUE;
            }
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void WifiNoteFriendList_Init(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    WifiNoteFriendList_InitDraw(list, data, draw, heapId);
}

static BOOL WifiNoteFriendList_Main(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    switch (data->seq) {
    case FRIEND_LIST_SEQUENCE_INIT:
        list->page = 0;
        list->previousPage = 0;
        list->pos = 0;
        list->previousPosition = 0;
        // fallthrough
    case FRIEND_LIST_SEQUENCE_INIT_KEEP_POSITION:
        WifiNoteFriendList_Init(list, data, draw, HEAPID_WIFI_NOTE);
        WifiNoteData_MakeFriends(data);
        WifiNoteFriendList_Show(list, data, draw, heapId);
        data->seq = FRIEND_LIST_SEQUENCE_MAIN;
        break;
    case FRIEND_LIST_SEQUENCE_MAIN:
        BlinkPaletteAnim_Main(draw->blink[0]);
        BlinkPaletteAnim_Main(draw->blink[1]);
        switch (WifiNoteFriendList_Input(list, data, draw)) {
        case FRIEND_LIST_INPUT_NONE:
            break;
        case FRIEND_LIST_INPUT_PREVIOUS_PAGE:
            WifiNoteFriendList_RequestScroll(list, data, FRIEND_LIST_SCROLL_PREVIOUS);
            WifiNoteFriendList_SetPageCursor(list, list->page);
            BlinkPaletteAnim_InitAnim(draw->blink[1]);
            BlinkPaletteAnim_Main(draw->blink[1]);
            break;
        case FRIEND_LIST_INPUT_NEXT_PAGE:
            WifiNoteFriendList_RequestScroll(list, data, FRIEND_LIST_SCROLL_NEXT);
            WifiNoteFriendList_SetPageCursor(list, list->page);
            BlinkPaletteAnim_InitAnim(draw->blink[1]);
            BlinkPaletteAnim_Main(draw->blink[1]);
            break;
        case FRIEND_LIST_INPUT_RETURN:
            data->seq = FRIEND_LIST_SEQUENCE_RETURN;
            break;
        case FRIEND_LIST_INPUT_EXIT:
            data->seq = FRIEND_LIST_SEQUENCE_EXIT;
            break;
        case FRIEND_LIST_INPUT_DECIDE:
            data->seq = FRIEND_LIST_SEQUENCE_BUTTON;
            break;
        }
        break;
    case FRIEND_LIST_SEQUENCE_SCROLL_START:
        WifiNoteFriendList_ScrollStart(list, data, draw, heapId);
        data->seq = FRIEND_LIST_SEQUENCE_SCROLL;
        break;
    case FRIEND_LIST_SEQUENCE_SCROLL:
        if (WifiNoteFriendList_Scroll(list, data, draw, heapId) == TRUE) {
            data->seq = FRIEND_LIST_SEQUENCE_SCROLL_END;
        }
        break;
    case FRIEND_LIST_SEQUENCE_SCROLL_END:
        if (WifiNoteFriendList_ScrollEnd(list, draw) == TRUE) {
            data->seq = FRIEND_LIST_SEQUENCE_MAIN;
        }
        break;
    case FRIEND_LIST_SEQUENCE_BUTTON:
        if (WifiNoteFriendList_UpdateButton(list) != TRUE) {
            WifiNoteData_SetFriendPosition(data, WifiNoteFriendList_GetFriend(list));
            WifiNoteFriendList_StartMenuMessage(list, data, draw, heapId);
            data->seq = FRIEND_LIST_SEQUENCE_MENU_MESSAGE;
        }
        break;
    case FRIEND_LIST_SEQUENCE_MENU_MESSAGE:
        if (WifiNoteFriendList_IsMessageDone(list, data, draw) == TRUE) {
            WifiNoteFriendList_OpenMenu(list, data, draw, heapId);
            data->seq = FRIEND_LIST_SEQUENCE_MENU;
        }
        break;
    case FRIEND_LIST_SEQUENCE_MENU:
        data->seq = WifiNoteFriendList_UpdateMenu(list, data, draw);
        break;
    case FRIEND_LIST_SEQUENCE_INFO:
        list->wait = 8;
        data->seq = FRIEND_LIST_SEQUENCE_INFO_WAIT;
        break;
    case FRIEND_LIST_SEQUENCE_INFO_WAIT:
        list->wait--;
        if (list->wait <= 0) {
            WifiNoteFriendList_Hide(list, data, draw);
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_FRIEND_INFO, FRIEND_INFO_SEQUENCE_INIT);
            WifiNoteFriendList_Exit(list, data, draw);
            return TRUE;
        }
        break;
    case FRIEND_LIST_SEQUENCE_INFO_RETURN:
        list->page = data->friendPosition / FRIEND_LIST_PAGE_SIZE;
        list->pos = data->friendPosition % FRIEND_LIST_PAGE_SIZE;
        data->seq = FRIEND_LIST_SEQUENCE_INIT_KEEP_POSITION;
        break;
    case FRIEND_LIST_SEQUENCE_NAME: {
        s32 friend;
        WifiList *wifiList;

        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, heapId);
        friend = WifiNoteFriendList_GetFriend(list);
        wifiList = GameData_GetWifiList(data->gameData);
        WifiNoteData_SetOldName(data, WifiList_GetFriendName(wifiList, data->friends.index[friend]));
        data->seq = FRIEND_LIST_SEQUENCE_NAME_WAIT;
        break;
    }
    case FRIEND_LIST_SEQUENCE_NAME_WAIT:
        if (GFL_WipeIsFinished()) {
            WifiNoteFriendList_Hide(list, data, draw);
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_CODE_INPUT, CODE_INPUT_SEQUENCE_NAME_INIT);
            WifiNoteFriendList_Exit(list, data, draw);
            return TRUE;
        }
        break;
    case FRIEND_LIST_SEQUENCE_NAME_RETURN: {
        s32 friend = WifiNoteFriendList_GetFriend(list);
        WifiList *wifiList = GameData_GetWifiList(data->gameData);

        WifiList_StoreFriendName(wifiList, data->friends.index[friend], data->name);
    }
        // fallthrough
    case FRIEND_LIST_SEQUENCE_NAME_CANCEL:
        WifiNoteFriendList_Init(list, data, draw, HEAPID_WIFI_NOTE);
        WifiNoteFriendList_Show(list, data, draw, heapId);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq = FRIEND_LIST_SEQUENCE_FADE_IN;
        break;
    case FRIEND_LIST_SEQUENCE_FADE_IN:
        if (GFL_WipeIsFinished()) {
            data->seq = FRIEND_LIST_SEQUENCE_MAIN;
        }
        break;
    case FRIEND_LIST_SEQUENCE_DELETE_MESSAGE:
        WifiNoteFriendList_StartDeleteMessage(list, data, draw, heapId);
        data->seq = FRIEND_LIST_SEQUENCE_DELETE_MESSAGE_WAIT;
        break;
    case FRIEND_LIST_SEQUENCE_DELETE_MESSAGE_WAIT:
        if (WifiNoteFriendList_OpenYesNumber(list, data, draw, heapId) == TRUE) {
            data->seq = FRIEND_LIST_SEQUENCE_DELETE_YES_NUMBER;
        }
        break;
    case FRIEND_LIST_SEQUENCE_DELETE_YES_NUMBER:
        switch (WifiNote_UpdateMenu(list->menu)) {
        case MENU_YES:
            data->touch = GCTX_HIDIsUsingTouch();
            WifiNoteFriendList_ClearMessage(list, draw);
            data->seq = FRIEND_LIST_SEQUENCE_DELETE_START;
            break;
        case MENU_NUMBER:
            data->touch = GCTX_HIDIsUsingTouch();
            WifiNoteFriendList_ClearMessage(list, draw);
            data->seq = FRIEND_LIST_SEQUENCE_MAIN;
            break;
        }
        break;
    case FRIEND_LIST_SEQUENCE_DELETE_START:
        WifiNoteFriendList_StartErase(list, draw);
        data->seq = FRIEND_LIST_SEQUENCE_DELETE;
        break;
    case FRIEND_LIST_SEQUENCE_DELETE:
        if (WifiNoteFriendList_UpdateErase(list, draw) == TRUE) {
            WifiList *wifiList = GameData_GetWifiList(data->gameData);

            WifiList_RemoveFriend(wifiList, data->friends.index[WifiNoteFriendList_GetFriend(list)]);
            WifiNoteData_MakeFriends(data);
            WifiNoteFriendList_DrawPage(list, data, draw, list->page, list->pos, 0, heapId);
            data->seq = FRIEND_LIST_SEQUENCE_DELETE_END;
        }
        break;
    case FRIEND_LIST_SEQUENCE_DELETE_END:
        WifiNoteFriendList_EndErase(list, draw);
        data->seq = FRIEND_LIST_SEQUENCE_MAIN;
        break;
    case FRIEND_LIST_SEQUENCE_CODE:
        if (WifiNoteFriendList_StartCodeMessage(list, data, draw, heapId) == TRUE) {
            data->seq = FRIEND_LIST_SEQUENCE_CODE_WAIT;
        } else {
            data->seq = FRIEND_LIST_SEQUENCE_MAIN;
        }
        break;
    case FRIEND_LIST_SEQUENCE_CODE_WAIT:
        if (WifiNoteFriendList_IsMessageDone(list, data, draw)) {
            if (WifiNote_IsNextPressed(data) == TRUE) {
                data->seq = FRIEND_LIST_SEQUENCE_MAIN;
                WifiNoteFriendList_ClearMessage(list, draw);
            }
        }
        break;
    case FRIEND_LIST_SEQUENCE_RETURN:
        if (CellActor_IsAnimActive(draw->returnButton) != TRUE) {
            WifiNoteFriendList_Hide(list, data, draw);
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_SELECT, MODE_SELECT_SEQUENCE_INIT_NO_FADE);
            WifiNoteFriendList_Exit(list, data, draw);
            return TRUE;
        }
        break;
    case FRIEND_LIST_SEQUENCE_EXIT:
        if (CellActor_IsAnimActive(draw->exitButton) != TRUE) {
            data->seq = FRIEND_LIST_SEQUENCE_FADE_OUT;
        }
        break;
    case FRIEND_LIST_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq = FRIEND_LIST_SEQUENCE_FADE_OUT_WAIT;
        break;
    case FRIEND_LIST_SEQUENCE_FADE_OUT_WAIT:
        if (GFL_WipeIsFinished()) {
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_EXIT, 0);
            WifiNoteFriendList_Exit(list, data, draw);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void WifiNoteFriendList_Exit(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    WifiNoteFriendList_ExitDraw(list, data, draw);
}

static void WifiNoteFriendList_InitDraw(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId) {
    int i;

    for (i = 0; i < 2; i++) {
        WifiNote_CreateWindow(draw, &list->nameWindows[i], 3, MATH_ABS(sWifiNoteScreenAreas[i].x) + 4,
                              MATH_ABS(sWifiNoteScreenAreas[i].y) + 4, 26, 17, 10, 0, 0);
    }
    for (i = 0; i < FRIEND_LIST_AREA_COUNT; i++) {
        WifiNoteListArea_Init(&list->areas[i], draw, &sWifiNoteScreenAreas[i], 0, heapId);
    }
    list->areas[0].nameWindow = &list->nameWindows[0];
    list->areas[2].nameWindow = &list->nameWindows[1];
    list->areas[1].nameWindow = &list->nameWindows[1];
    list->charSystem = Wifi2DCharacter_SystemInit(draw->scrollUnit, NULL, 16, heapId);
    Wifi2DCharacter_UnionResourceSet(list->charSystem, CELL_ACTOR_VRAM_MAIN, 2, 0xe0, heapId);
    for (i = 0; i < 4; i++) {
        list->menuItems[0][i].str =
            GFL_MessageDataLoadStringBufferNew(draw->messageData, sWifiNoteFriendListMenu[0][i].msg);
        list->menuItems[0][i].color = WIFI_NOTE_MENU_COLOR;
        list->menuItems[0][i].type = 0;
        list->menuItems[1][i].str =
            GFL_MessageDataLoadStringBufferNew(draw->messageData, sWifiNoteFriendListMenu[1][i].msg);
        list->menuItems[1][i].color = WIFI_NOTE_MENU_COLOR;
        list->menuItems[1][i].type = 0;
    }
    list->menuItems[0][FRIEND_LIST_MENU_CANCEL].type = APP_TASKMENU_ITEM_RETURN;
    list->menuItems[1][FRIEND_LIST_MENU_CANCEL].type = APP_TASKMENU_ITEM_RETURN;
    list->yesNoItems[0].str = GFL_MessageDataLoadStringBufferNew(draw->messageData, WifiNote_Text_Yes);
    list->yesNoItems[0].color = WIFI_NOTE_MENU_COLOR;
    list->yesNoItems[0].type = 0;
    list->yesNoItems[1].str = GFL_MessageDataLoadStringBufferNew(draw->messageData, WifiNote_Text_No);
    list->yesNoItems[1].color = WIFI_NOTE_MENU_COLOR;
    list->yesNoItems[1].type = 0;
    list->menuResource = AppTaskMenuResource_Create(1, 14, draw->font, draw->queue, heapId);
    WifiNote_CreateWindow(draw, &list->messageWindow, 1, 2, 1, 27, 4, 10, 0, 15);
    list->messageString = GFL_StringBufCreate(128, heapId);
    {
        CellActorSetup setup = { 0, 0, 1, 0, 0 };

        list->eraser =
            CellActor_Create(draw->unit, draw->chars[0], draw->palettes[0], draw->cellAnims[0], &setup, 0, heapId);
        CellActor_SetVisible(list->eraser, FALSE);
    }
    {
        CellActorSetup setup = { 56, 180, 2, 0, 0 };

        list->pageCursor =
            CellActor_Create(draw->unit, draw->chars[0], draw->palettes[0], draw->cellAnims[0], &setup, 0, heapId);
    }
}

static void WifiNoteFriendList_ExitDraw(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    int i;

    WifiNoteDraw_ClearPrintWindows(draw);
    WifiNoteDraw_AddPrintWindow(draw, &draw->title);
    CellActor_Delete(list->pageCursor);
    CellActor_Delete(list->eraser);
    BmpWindow_Free(list->messageWindow.window);
    GFL_StringBufFree(list->messageString);
    AppTaskMenuResource_Free(list->menuResource);
    GFL_StringBufFree(list->yesNoItems[0].str);
    GFL_StringBufFree(list->yesNoItems[1].str);
    for (i = 0; i < 4; i++) {
        GFL_StringBufFree(list->menuItems[0][i].str);
        GFL_StringBufFree(list->menuItems[1][i].str);
    }
    Wifi2DCharacter_UnionResourceDelete(list->charSystem);
    Wifi2DCharacter_SystemExit(list->charSystem);
    for (i = 0; i < FRIEND_LIST_AREA_COUNT; i++) {
        WifiNoteListArea_Exit(&list->areas[i], draw);
    }
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(list->nameWindows[i].window);
    }
}

static void WifiNoteFriendList_Show(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    WifiNoteDraw_PrintTitle(draw, &draw->title, WifiNote_Text_FriendRoster);
    GFL_BGSystemQueueScriptLoad(0);
    WifiNoteFriendList_DrawPage(list, data, draw, list->page, list->pos, 0, heapId);
}

static void WifiNoteFriendList_Hide(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    int i;

    WifiNoteDraw_HideTitle(draw);
    for (i = 0; i < FRIEND_LIST_AREA_COUNT; i++) {
        WifiNoteListArea_Clear(&list->areas[i], draw, &draw->screens);
    }
    GFL_BGSystemQueueScriptLoad(0);
}

// Returns the FRIEND_LIST_INPUT_* that an input comes to, with its sound
static u32 WifiNoteFriendList_Decide(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, u32 input) {
    if (input == FRIEND_LIST_INPUT_NONE) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WifiNoteDraw_StartReturnAnim(draw);
        return FRIEND_LIST_INPUT_RETURN;
    }
    if (input == FRIEND_LIST_INPUT_X) {
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        WifiNoteDraw_StartExitAnim(draw);
        return FRIEND_LIST_INPUT_EXIT;
    }
    if (input == FRIEND_LIST_INPUT_DECIDE) {
        if (list->pos == FRIEND_LIST_POSITION_RETURN) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            WifiNoteDraw_StartReturnAnim(draw);
            return FRIEND_LIST_INPUT_RETURN;
        }
        if (list->pos == FRIEND_LIST_POSITION_EXIT) {
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            WifiNoteDraw_StartExitAnim(draw);
            return FRIEND_LIST_INPUT_EXIT;
        }
        if (data->friends.count <= list->page * FRIEND_LIST_PAGE_SIZE + list->pos) {
            return FRIEND_LIST_INPUT_NONE;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        list->buttonSequence = 0;
        return FRIEND_LIST_INPUT_DECIDE;
    }
    if (input == FRIEND_LIST_INPUT_PREVIOUS_PAGE) {
        return FRIEND_LIST_INPUT_PREVIOUS_PAGE;
    }
    if (input == FRIEND_LIST_INPUT_NEXT_PAGE) {
        return FRIEND_LIST_INPUT_NEXT_PAGE;
    }
    return FRIEND_LIST_INPUT_NONE;
}

static u32 WifiNoteFriendList_Keys(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    u16 previousPosition;
    BOOL turn;
    BOOL next;
    BOOL moved;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_NONE);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_X);
    }
    if (data->touch == TRUE) {
        if (GCTX_HIDGetPressedKeys() & WIFI_NOTE_KEYS) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            WifiNoteFriendList_MoveCursor(draw, list->pos, list->pos);
            GCTX_HIDSetUsingTouch(FALSE);
            data->touch = FALSE;
        }
        return FRIEND_LIST_INPUT_NONE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_DECIDE);
    }
    previousPosition = list->pos;
    moved = FALSE;
    turn = FALSE;
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (list->pos == 0) {
            list->pos = FRIEND_LIST_COLUMN_SIZE - 1;
        } else if (list->pos == FRIEND_LIST_COLUMN_SIZE) {
            list->pos = FRIEND_LIST_PAGE_SIZE - 1;
        } else {
            list->pos--;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (list->pos == FRIEND_LIST_COLUMN_SIZE - 1) {
            list->pos = 0;
        } else if (list->pos == FRIEND_LIST_PAGE_SIZE - 1) {
            list->pos = FRIEND_LIST_COLUMN_SIZE;
        } else {
            list->pos++;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (list->pos < FRIEND_LIST_COLUMN_SIZE) {
            list->pos += FRIEND_LIST_COLUMN_SIZE;
            turn = TRUE;
            next = FALSE;
        } else {
            list->pos -= FRIEND_LIST_COLUMN_SIZE;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (list->pos < FRIEND_LIST_COLUMN_SIZE) {
            list->pos += FRIEND_LIST_COLUMN_SIZE;
        } else {
            list->pos -= FRIEND_LIST_COLUMN_SIZE;
            turn = TRUE;
            next = TRUE;
        }
        moved = TRUE;
    } else if (data->lrEnabled) {
        if (data->lrEnabled && (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L)) {
            turn = TRUE;
            next = FALSE;
        } else if (data->lrEnabled && (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R)) {
            turn = TRUE;
            next = TRUE;
        }
    }
    if (turn == TRUE) {
        if (next) {
            list->previousPage = list->page;
            list->page = (list->page + 1) % FRIEND_LIST_PAGE_COUNT;
            return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_NEXT_PAGE);
        }
        list->previousPage = list->page;
        list->page--;
        if (list->page < 0) {
            list->page += FRIEND_LIST_PAGE_COUNT;
        }
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_PREVIOUS_PAGE);
    }
    if (moved == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        WifiNoteFriendList_MoveCursor(draw, list->pos, previousPosition);
        list->previousPosition = previousPosition;
    }
    return FRIEND_LIST_INPUT_NONE;
}

static u32 WifiNoteFriendList_Touch(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, BOOL *touched) {
    u32 hit = GFL_HIDGetTouchPressedRect(sWifiNoteFriendListTouchRects);
    s8 turn;

    if (hit == TOUCH_RECT_NONE) {
        return FRIEND_LIST_INPUT_NONE;
    }
    if (hit <= FRIEND_LIST_PAGE_SIZE - 1) {
        *touched = TRUE;
        WifiNoteFriendList_ClearCursor(draw, list->pos);
        list->pos = hit;
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_DECIDE);
    }
    if (hit == FRIEND_LIST_POSITION_RETURN) {
        *touched = TRUE;
        list->pos = hit;
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_DECIDE);
    }
    if (hit == FRIEND_LIST_POSITION_EXIT) {
        *touched = TRUE;
        list->pos = hit;
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_DECIDE);
    }
    turn = hit - 10 - list->page;
    if (turn != 0) {
        *touched = TRUE;
        list->previousPage = list->page;
        list->page += turn;
        if (turn >= 0) {
            list->page %= FRIEND_LIST_PAGE_COUNT;
            return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_NEXT_PAGE);
        }
        if (list->page < 0) {
            list->page += FRIEND_LIST_PAGE_COUNT;
        }
        return WifiNoteFriendList_Decide(list, data, draw, FRIEND_LIST_INPUT_PREVIOUS_PAGE);
    }
    return FRIEND_LIST_INPUT_NONE;
}

static u32 WifiNoteFriendList_Input(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    BOOL touched = FALSE;
    u32 input = WifiNoteFriendList_Touch(list, data, draw, &touched);

    if (touched) {
        GCTX_HIDSetUsingTouch(TRUE);
        data->touch = TRUE;
        return input;
    }
    return WifiNoteFriendList_Keys(list, data, draw);
}

static void WifiNoteFriendList_ScrollStart(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                           HeapID heapId) {
    u32 area;

    if (list->scrollDirection == FRIEND_LIST_SCROLL_PREVIOUS) {
        area = 2;
    } else {
        area = 1;
    }
    WifiNoteFriendList_DrawPage(list, data, draw, list->page, list->pos, area, heapId);
    WifiNoteFriendList_ClearCursor(draw, list->pos);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static BOOL WifiNoteFriendList_Scroll(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    CellActorPosition pos;
    s32 scroll;

    if (!PrintQueue_IsEmpty(draw->queue)) {
        return FALSE;
    }
    if (list->scrollCount > FRIEND_LIST_SCROLL_FRAMES) {
        u32 area;

        pos.x = sWifiNoteSurfaceSetup.x;
        pos.y = sWifiNoteSurfaceSetup.y;
        CellActorRenderer_SetSurfacePosition(draw->renderer, 0, &pos);
        if (list->scrollDirection == FRIEND_LIST_SCROLL_PREVIOUS) {
            area = 2;
        } else {
            area = 1;
        }
        WifiNoteListArea_DeleteActors(&list->areas[area], draw);
        WifiNoteFriendList_SetPage(list, data, draw, list->page, list->pos, heapId);
        return TRUE;
    }
    scroll = list->scrollCount * 256 / FRIEND_LIST_SCROLL_FRAMES;
    if (list->scrollDirection == FRIEND_LIST_SCROLL_PREVIOUS) {
        scroll = -scroll;
    }
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, scroll);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_X, scroll);
    pos.x = sWifiNoteSurfaceSetup.x;
    pos.y = sWifiNoteSurfaceSetup.y;
    pos.x += scroll;
    CellActorRenderer_SetSurfacePosition(draw->renderer, 0, &pos);
    if (list->scrollCount % 6 != 0) {
        WifiNoteScrollFunction func = sWifiNoteFriendListScrollFuncs[list->scrollCount / 6];

        if (func != NULL) {
            func(list, draw, list->page, list->previousPage);
        }
    }
    list->scrollCount++;
    return FALSE;
}

static BOOL WifiNoteFriendList_ScrollEnd(WifiNoteFriendList *list, WifiNoteDraw *draw) {
    if (PrintQueue_IsEmpty(draw->queue) == TRUE) {
        GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, 0);
        GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_X, 0);
        WifiNote_ShowWindow(list->areas[0].nameWindow->window);
        return TRUE;
    }
    return FALSE;
}

// The friend key of the cursor's friend, 0 for a friend met in person
static u64 WifiNoteFriendList_GetFriendKey(WifiNoteFriendList *list, WifiNoteData *data) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);

    return DWC_GetFriendKey(WifiList_GetFriendData(wifiList, data->friends.index[WifiNoteFriendList_GetFriend(list)]));
}

static void WifiNoteFriendList_StartMenuMessage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                                HeapID heapId) {
    WifiNoteDraw_SetFriendName(draw, data, data->friends.index[WifiNoteFriendList_GetFriend(list)], heapId);
    WifiNoteFriendList_StartMessage(list, draw, WifiNote_Text_WhatWouldLikeS, heapId);
}

static void WifiNoteFriendList_OpenMenu(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    u32 gender = WifiList_GetFriendParam(wifiList, data->friends.index[WifiNoteFriendList_GetFriend(list)],
                                         WIFI_LIST_FRIEND_GENDER);
    AppTaskMenuInit init;

    init.heapId = heapId;
    init.itemCount = 4;
    if (gender == WIFI_LIST_GENDER_UNKNOWN) {
        if (WifiNoteFriendList_GetFriendKey(list, data) != 0) {
            init.items = list->menuItems[1];
        } else {
            init.items = list->menuItems[0];
        }
        list->menuType = 1;
    } else {
        init.items = list->menuItems[0];
        list->menuType = 0;
    }
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 17;
    init.height = 3;
    list->menu = AppTaskMenu_Create(&init, list->menuResource);
}

// Returns the sequence to go to
static u32 WifiNoteFriendList_UpdateMenu(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    u32 pos;
    u32 seq;

    AppTaskMenu_Update(list->menu);
    if (AppTaskMenu_IsFlashFinished(list->menu) == TRUE) {
        pos = AppTaskMenu_GetCursorPosition(list->menu);
        AppTaskMenu_Free(list->menu);
    } else {
        return FRIEND_LIST_SEQUENCE_MENU;
    }
    if (pos == FRIEND_LIST_MENU_CANCEL) {
        data->touch = GCTX_HIDIsUsingTouch();
        seq = FRIEND_LIST_SEQUENCE_MAIN;
    } else {
        data->touch = GCTX_HIDIsUsingTouch();
        seq = sWifiNoteFriendListMenu[list->menuType][pos].seq;
    }
    if (seq == FRIEND_LIST_SEQUENCE_MAIN) {
        WifiNoteFriendList_ClearMessage(list, draw);
    } else if (seq == FRIEND_LIST_SEQUENCE_INFO || seq == FRIEND_LIST_SEQUENCE_NAME) {
        WifiNoteFriendList_ClearMessage(list, draw);
    } else {
        WifiNoteFriendList_EraseMessage(list);
    }
    return seq;
}

static BOOL WifiNoteFriendList_StartCodeMessage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                                HeapID heapId) {
    u64 key = WifiNoteFriendList_GetFriendKey(list, data);

    WifiNoteDraw_SetFriendName(draw, data, data->friends.index[WifiNoteFriendList_GetFriend(list)], heapId);
    if (key != 0) {
        WifiNoteDraw_SetFriendCode(draw, key);
        WifiNoteFriendList_StartMessage(list, draw, WifiNote_Text_SFriendCode_3, heapId);
    } else {
        WifiNoteFriendList_StartMessage(list, draw, WifiNote_Text_PleaseGoWiFi, heapId);
    }
    return TRUE;
}

static void WifiNoteFriendList_StartDeleteMessage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                                  HeapID heapId) {
    WifiNoteDraw_SetFriendName(draw, data, data->friends.index[WifiNoteFriendList_GetFriend(list)], heapId);
    WifiNoteFriendList_StartMessage(list, draw, WifiNote_Text_WillDeletedSureAbout, heapId);
}

static BOOL WifiNoteFriendList_OpenYesNumber(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw,
                                             HeapID heapId) {
    if (!WifiNoteFriendList_IsMessageDone(list, data, draw)) {
        return FALSE;
    }
    list->menu = WifiNote_CreateYesNoMenu(list->yesNoItems, &list->menuResource, FALSE, heapId);
    return TRUE;
}

// Draws a page of the roster in an area. With area 0, the page shown, it becomes the current page
static void WifiNoteFriendList_DrawPage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, s32 page,
                                        s32 pos, u32 area, HeapID heapId) {
    if (area == 0) {
        list->page = page;
        list->pos = pos;
        WifiNoteFriendList_SetPageCursor(list, page);
    }
    WifiNoteListArea_DrawBG(&list->areas[area], draw, &draw->screens);
    WifiNoteListArea_Draw(&list->areas[area], data, draw, list->charSystem, &draw->screens, &data->friends, page,
                          heapId);
    WifiNoteFriendList_DrawCursor(list);
}

static void WifiNoteFriendList_SetPage(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw, s32 page,
                                       s32 pos, HeapID heapId) {
    list->pos = pos;
    list->page = page;
    WifiNoteFriendList_SetPageCursor(list, page);
    WifiNoteListArea_DrawBG(&list->areas[0], draw, &draw->screens);
    WifiNoteListArea_DrawFriends(&list->areas[0], data, draw, list->charSystem, &draw->screens, &data->friends, page,
                                 heapId);
    WifiNoteFriendList_DrawCursor(list);
}

static void WifiNoteFriendList_ScrollFunction0(WifiNoteFriendList *list, WifiNoteDraw *draw, s16 page,
                                               s16 previousPage) {
}

static void WifiNoteFriendList_ScrollFunction2(WifiNoteFriendList *list, WifiNoteDraw *draw, s16 page,
                                               s16 previousPage) {
}

static void WifiNoteFriendList_RequestScroll(WifiNoteFriendList *list, WifiNoteData *data, u32 dir) {
    data->seq = FRIEND_LIST_SEQUENCE_SCROLL_START;
    list->scrollDirection = dir;
    list->scrollCount = 0;
}

static void WifiNoteFriendList_StartMessage(WifiNoteFriendList *list, WifiNoteDraw *draw, u32 msg, HeapID heapId) {
    StringBuf *temp;

    if (draw->stream != NULL) {
        PrintStream_Delete(draw->stream);
        draw->stream = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(list->messageWindow.window), 15);
    temp = GFL_StringBufCreate(128, heapId);
    GFL_MessageDataLoadStringBuffer(draw->messageData, msg, temp);
    GFL_WordSetFormatStringBuffer(draw->wordSet, list->messageString, temp);
    draw->stream = PrintStream_Create(list->messageWindow.window, 0, 0, list->messageString, draw->font,
                                      TextSpeed_GetCurrentWait(), draw->tcbManager, 10, draw->heapId, 0);
    BmpWindow_DrawFrame(list->messageWindow.window, 2, 70, 11);
    WifiNote_ShowWindowNow(list->messageWindow.window);
    GFL_StringBufFree(temp);
    WifiNote_SetBrightness(FALSE);
}

static BOOL WifiNoteFriendList_IsMessageDone(WifiNoteFriendList *list, WifiNoteData *data, WifiNoteDraw *draw) {
    if (!WifiNote_UpdateStream(draw->stream, &draw->streamPaused)) {
        data->touch = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void WifiNoteFriendList_ClearMessage(WifiNoteFriendList *list, WifiNoteDraw *draw) {
    BmpWindow_ClearFrame(list->messageWindow.window, 1);
    WifiNoteDraw_ShowTitle(draw);
    WifiNoteFriendList_DrawCursor(list);
    WifiNote_SetBrightness(TRUE);
}

static void WifiNoteFriendList_EraseMessage(WifiNoteFriendList *list) {
    GFL_BitmapFill(BmpWindow_GetBitmap(list->messageWindow.window), 15);
    BmpWindow_FlushChar(list->messageWindow.window);
}

// The cursor's place among the roster's friends
static s32 WifiNoteFriendList_GetFriend(WifiNoteFriendList *list) {
    s32 friend = list->page * FRIEND_LIST_PAGE_SIZE;

    return friend + list->pos;
}

// The eraser that rubs a deleted friend out, in an OBJ window over the friend
static void WifiNoteFriendList_StartErase(WifiNoteFriendList *list, WifiNoteDraw *draw) {
    CellActorPosition pos;

    CellActor_SetVisible(list->eraser, TRUE);
    CellActor_SetSequence(list->eraser, 1);
    CellActor_RestartAnim(list->eraser);
    list->eraserFrame = 0;
    CellActor_SetAutoAnim(list->eraser, TRUE);
    pos.x = sWifiNoteFriendListPosition[list->pos].x * 8;
    pos.y = sWifiNoteFriendListPosition[list->pos].y * 8 - 4;
    CellActor_SetSurfacePosition(list->eraser, &pos, 0);
    G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2, FALSE);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                              GX_WND_PLANEMASK_OBJ,
                          TRUE);
    GX_SetVisibleWnd(GX_WNDMASK_OW);
    GFL_SoundSEPlay(SEQ_SE_SYS_41);
}

// Returns TRUE once the eraser's animation is over
static BOOL WifiNoteFriendList_UpdateErase(WifiNoteFriendList *list, WifiNoteDraw *draw) {
    fx32 frame;

    if (!CellActor_IsAnimActive(list->eraser)) {
        return TRUE;
    }
    frame = CellActor_GetAnimTime(list->eraser);
    if ((u32)(frame - list->eraserFrame) >= 2) {
        list->eraserFrame = frame;
    }
    return FALSE;
}

static void WifiNoteFriendList_EndErase(WifiNoteFriendList *list, WifiNoteDraw *draw) {
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    CellActor_SetVisible(list->eraser, FALSE);
    CellActor_SetAutoAnim(list->eraser, FALSE);
}

static void WifiNoteListArea_Init(WifiNoteListArea *area, WifiNoteDraw *draw, const WifiNoteScreenArea *screenArea,
                                  u32 charOffset, HeapID heapId) {
    area->area = *screenArea;
}

static void WifiNoteListArea_Exit(WifiNoteListArea *area, WifiNoteDraw *draw) {
}

static void WifiNoteListArea_DrawBG(WifiNoteListArea *area, WifiNoteDraw *draw, WifiNoteScreens *screens) {
    GFL_BGSystemLoadScriptAreaAll(2, screens->screen[0]->rawData, MATH_ABS(area->area.x), MATH_ABS(area->area.y),
                                  screens->screen[0]->screenWidth / 8, screens->screen[0]->screenHeight / 8);
    GFL_BGSystemQueueScriptLoad(2);
}

static void WifiNoteListArea_DrawFriends(WifiNoteListArea *area, WifiNoteData *data, WifiNoteDraw *draw,
                                         Wifi2DCharacterSystem *charSystem, WifiNoteScreens *screens,
                                         WifiNoteFriends *friends, s32 page, HeapID heapId) {
    int first;
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    GFLBitmap *bitmap = BmpWindow_GetBitmap(area->nameWindow->window);
    BOOL printed = FALSE;
    int i;

    GFL_BitmapFill(bitmap, 0);
    WifiNoteListArea_DeleteActors(area, draw);
    first = page * FRIEND_LIST_PAGE_SIZE;
    for (i = 0; i < FRIEND_LIST_PAGE_SIZE; i++) {
        if (friends->count > first + i) {
            WifiNoteListArea_DrawFriend(area, charSystem, draw, screens, i, wifiList, friends->index[first + i],
                                        heapId);
            printed = TRUE;
        } else {
            WifiNoteListArea_DrawFrame(area, draw, screens, i, heapId);
        }
    }
    if (!printed) {
        BmpWindow_FlushChar(area->nameWindow->window);
    }
}

static void WifiNoteListArea_Draw(WifiNoteListArea *area, WifiNoteData *data, WifiNoteDraw *draw,
                                  Wifi2DCharacterSystem *charSystem, WifiNoteScreens *screens, WifiNoteFriends *friends,
                                  s32 page, HeapID heapId) {
    WifiNoteListArea_DrawFriends(area, data, draw, charSystem, screens, friends, page, heapId);
    WifiNote_ShowWindow(area->nameWindow->window);
}

static void WifiNoteListArea_Clear(WifiNoteListArea *area, WifiNoteDraw *draw, WifiNoteScreens *screens) {
    WifiNoteListArea_DeleteActors(area, draw);
    WifiNote_HideWindow(area->nameWindow->window);
    GFL_BGSystemFillScriptArea(2, 0, MATH_ABS(area->area.x), MATH_ABS(area->area.y), area->area.width,
                               area->area.height, 0);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemFillScriptArea(3, 0, MATH_ABS(area->area.x), MATH_ABS(area->area.y), area->area.width,
                               area->area.height, 0);
    GFL_BGSystemQueueScriptLoad(3);
}

static void WifiNoteListArea_DeleteActors(WifiNoteListArea *area, WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < FRIEND_LIST_PAGE_SIZE; i++) {
        if (area->chars[i] != NULL) {
            Wifi2DCharacter_WorkDelete(area->chars[i]);
            area->chars[i] = NULL;
        }
        if (area->frames[i] != NULL) {
            CellActor_Delete(area->frames[i]);
            area->frames[i] = NULL;
        }
    }
}

// A friend's trainer, or an empty frame for a friend not met, and the name in the color of the gender
static void WifiNoteListArea_DrawFriend(WifiNoteListArea *area, Wifi2DCharacterSystem *charSystem, WifiNoteDraw *draw,
                                        WifiNoteScreens *screens, s32 friendPosition, WifiList *wifiList, u32 index,
                                        HeapID heapId) {
    Wifi2DCharacterWorkData charData;
    u16 colors[3];
    u32 view;
    u32 gender;
    StringBuf *name;
    u32 pos = friendPosition;

    colors[0] = 0x14c0;
    colors[1] = 0xc80;
    colors[2] = WIFI_NOTE_COLOR_BLACK;
    view = WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_TRAINER_VIEW);
    gender = WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_GENDER);
    if (gender == WIFI_LIST_GENDER_UNKNOWN) {
        WifiNoteListArea_DrawFrame(area, draw, screens, pos, heapId);
    } else {
        charData.x = (area->area.x + sWifiNoteFriendListPosition[pos].x) * 8 + 8;
        charData.y = (area->area.y + sWifiNoteFriendListPosition[pos].y) * 8 + 10;
        charData.priority = 8;
        charData.bgPriority = 1;
        area->chars[pos] = Wifi2DCharacter_WorkAdd(charSystem, &charData, view, heapId);
        Wifi2DCharacter_WorkPatAnimStart(area->chars[pos], 0, 1);
    }
    name = GFL_StringBufCreate(128, heapId);
    GFL_StringBufLoadString(name, WifiList_GetFriendName(wifiList, index));
    PrintStringAligned(area->nameWindow, draw->queue, sWifiNoteFriendListPosition[pos].x * 8,
                       sWifiNoteFriendListPosition[pos].y * 8 - 24, name, draw->font, colors[gender], PRINT_ALIGN_LEFT);
    GFL_StringBufFree(name);
}

static void WifiNoteListArea_DrawFrame(WifiNoteListArea *area, WifiNoteDraw *draw, WifiNoteScreens *screens, s32 pos,
                                       HeapID heapId) {
    CellActorSetup setup;

    setup.x = (area->area.x + sWifiNoteFriendListPosition[pos].x) * 8 + 16;
    setup.y = (area->area.y + sWifiNoteFriendListPosition[pos].y) * 8 + 16;
    setup.sequence = 0;
    setup.priority = 8;
    setup.bgPriority = 1;
    area->frames[pos] =
        CellActor_Create(draw->scrollUnit, draw->chars[0], draw->palettes[0], draw->cellAnims[0], &setup, 0, heapId);
}

// The name entry and then the code input for a new friend, or the name entry alone for a friend of the roster. The
// screen's graphics and the menus' overlay make room for them
static BOOL WifiNoteCodeInput_Main(WifiNoteCodeInput *codeInput, WifiNoteWork *work, WifiNoteData *data,
                                   WifiNoteDraw *draw, HeapID heapId) {
    switch (data->seq) {
    case CODE_INPUT_SEQUENCE_NEW_INIT: {
        int blocks[CODE_INPUT_BLOCK_COUNT];

        GFL_OvlUnload(OVERLAY_APP_UI);
        codeInput->nameParam = WifiNoteCodeInput_CreateNameParam(codeInput, data, TRUE, heapId);
        blocks[0] = 4;
        blocks[1] = 4;
        blocks[2] = 4;
        codeInput->codeParam = CodeInputParam_Create(heapId, CODE_INPUT_MODE_FRIEND_CODE, 0, 12, blocks);
        WifiNote_ExitDraw(work);
        codeInput->procManager = CreateGameProcManager(heapId);
        QueueGameProc(codeInput->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, codeInput->nameParam);
        data->seq = CODE_INPUT_SEQUENCE_NEW_NAME;
        break;
    }
    case CODE_INPUT_SEQUENCE_NEW_NAME:
        if (!GFL_ProcManagerUpdate(codeInput->procManager)) {
            if (codeInput->nameParam->canceled == 0) {
                QueueGameProc(codeInput->procManager, OVERLAY_CODE_INPUT, &CODE_INPUT_PROC_FUNCTIONS,
                              codeInput->codeParam);
                data->seq = CODE_INPUT_SEQUENCE_NEW_CODE;
            } else {
                FreeGameProcManager(codeInput->procManager);
                WifiNoteData_SetNext(data, WIFI_NOTE_MODE_SELECT, MODE_SELECT_SEQUENCE_INIT);
                data->seq = CODE_INPUT_SEQUENCE_NEW_END;
            }
        }
        break;
    case CODE_INPUT_SEQUENCE_NEW_CODE:
        if (!GFL_ProcManagerUpdate(codeInput->procManager)) {
            FreeGameProcManager(codeInput->procManager);
            WifiNoteData_SetEntered(data, codeInput->nameParam->name, codeInput->codeParam->str);
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_SELECT, MODE_SELECT_SEQUENCE_CODE_INIT);
            data->seq = CODE_INPUT_SEQUENCE_NEW_END;
        }
        break;
    case CODE_INPUT_SEQUENCE_NEW_END:
        NameEntryParam_Free(codeInput->nameParam);
        CodeInputParam_Free(codeInput->codeParam);
        GFL_OvlLoad(OVERLAY_APP_UI);
        WifiNote_InitDraw(work, heapId);
        return TRUE;
    case CODE_INPUT_SEQUENCE_NAME_INIT:
        GFL_OvlUnload(OVERLAY_APP_UI);
        codeInput->nameParam = WifiNoteCodeInput_CreateNameParam(codeInput, data, FALSE, heapId);
        WifiNote_ExitDraw(work);
        codeInput->procManager = CreateGameProcManager(heapId);
        QueueGameProc(codeInput->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, codeInput->nameParam);
        data->seq = CODE_INPUT_SEQUENCE_NAME;
        break;
    case CODE_INPUT_SEQUENCE_NAME:
        if (!GFL_ProcManagerUpdate(codeInput->procManager)) {
            FreeGameProcManager(codeInput->procManager);
            data->touch = GCTX_HIDIsUsingTouch();
            if (codeInput->nameParam->canceled == 0) {
                WifiNoteData_SetNext(data, WIFI_NOTE_MODE_FRIEND_LIST, FRIEND_LIST_SEQUENCE_NAME_RETURN);
                WifiNoteData_SetEntered(data, codeInput->nameParam->name, NULL);
                data->seq = CODE_INPUT_SEQUENCE_NAME_END;
            } else {
                WifiNoteData_SetNext(data, WIFI_NOTE_MODE_FRIEND_LIST, FRIEND_LIST_SEQUENCE_NAME_CANCEL);
                data->seq = CODE_INPUT_SEQUENCE_NAME_END;
            }
        }
        break;
    case CODE_INPUT_SEQUENCE_NAME_END:
        NameEntryParam_Free(codeInput->nameParam);
        GFL_OvlLoad(OVERLAY_APP_UI);
        WifiNote_InitDraw(work, heapId);
        return TRUE;
    }
    return FALSE;
}

// The name entry of a friend, with the friend's trainer if the player has met them
static NameEntryParam *WifiNoteCodeInput_CreateNameParam(WifiNoteCodeInput *codeInput, WifiNoteData *data, BOOL isNew,
                                                         HeapID heapId) {
    TrainerGameInfoSave *gameInfo = getTrainerGameInfoAddress(GameData_GetSaveControl(data->gameData));
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    u32 index = data->friends.index[data->friendPosition];
    u32 gender = WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_GENDER);
    NameEntryParam *param;

    if (isNew == TRUE || gender == WIFI_LIST_GENDER_UNKNOWN) {
        param = setupNameEntry(heapId, NAME_ENTRY_FRIEND, NAME_ENTRY_FRIEND_KEY_ICON, 0, 7, NULL, gameInfo);
    } else {
        param = setupNameEntry(heapId, NAME_ENTRY_FRIEND,
                               WifiList_GetFriendParam(wifiList, index, WIFI_LIST_FRIEND_TRAINER_VIEW), 0, 7, NULL,
                               gameInfo);
    }
    if (data->hasOldName == TRUE) {
        GFL_StringBufLoadString(param->name, data->oldName);
        data->hasOldName = FALSE;
    }
    return param;
}

static void WifiNoteMyCode_Init(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    WifiNoteMyCode_InitDraw(myCode, data, draw, heapId);
}

static BOOL WifiNoteMyCode_Main(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    switch (data->seq) {
    case MY_CODE_SEQUENCE_INIT:
        WifiNoteMyCode_Init(myCode, data, draw, HEAPID_WIFI_NOTE);
        WifiNoteMyCode_Show(myCode, data, draw);
        data->seq = MY_CODE_SEQUENCE_MAIN;
        break;
    case MY_CODE_SEQUENCE_MAIN: {
        s32 input = WifiNoteMyCode_Input(myCode, data);

        if (input == 0) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            WifiNoteDraw_StartReturnAnim(draw);
            data->seq = MY_CODE_SEQUENCE_RETURN;
        } else if (input == 1) {
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            WifiNoteDraw_StartExitAnim(draw);
            data->seq = MY_CODE_SEQUENCE_EXIT;
        }
        break;
    }
    case MY_CODE_SEQUENCE_RETURN:
        if (CellActor_IsAnimActive(draw->returnButton) != TRUE) {
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_SELECT, MODE_SELECT_SEQUENCE_INIT_NO_FADE);
            WifiNoteMyCode_Hide(myCode, draw);
            WifiNoteMyCode_Exit(myCode, data, draw);
            return TRUE;
        }
        break;
    case MY_CODE_SEQUENCE_EXIT:
        if (CellActor_IsAnimActive(draw->exitButton) != TRUE) {
            data->seq = MY_CODE_SEQUENCE_FADE_OUT;
        }
        break;
    case MY_CODE_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq = MY_CODE_SEQUENCE_FADE_OUT_WAIT;
        break;
    case MY_CODE_SEQUENCE_FADE_OUT_WAIT:
        if (GFL_WipeIsFinished() == TRUE) {
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_EXIT, 0);
            WifiNoteMyCode_Exit(myCode, data, draw);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void WifiNoteMyCode_Exit(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw) {
    WifiNoteMyCode_ExitDraw(myCode, data, draw);
}

// Returns 0 for the return button and 1 for the X button, or -1
static s32 WifiNoteMyCode_Input(WifiNoteMyCode *myCode, WifiNoteData *data) {
    s32 hit = GFL_HIDGetTouchPressedRect(sWifiNoteMyCodeTouchRects);

    if (hit != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        data->touch = TRUE;
        return hit;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        return 0;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        return 1;
    }
    return TOUCH_RECT_NONE;
}

// Prints a Friend Code's twelve digits from the right, one digit to a tile, in groups of four
static inline void WifiNoteMyCode_PrintCode(PrintWindow *window, StringBuf *str, u64 code, PrintQueue *queue,
                                            Font *font) {
    u16 digits[10] = { L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7', L'8', L'9' };
    int gap = 0;
    u8 width = BmpWindow_GetSizeX(window->window);
    int i;

    for (i = 1; i <= 12; i++) {
        GFL_StringBufClear(str);
        GFL_StringBufAppend(str, digits[code % 10]);
        PrintStringAligned(window, queue, (width - i) * 8 - gap + 1, 0, str, font, WIFI_NOTE_COLOR_WHITE,
                           PRINT_ALIGN_LEFT);
        if (i % 4 == 0) {
            gap += 8;
        }
        code /= 10;
    }
}

static void WifiNoteMyCode_InitDraw(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    StringBuf *str;
    StringBuf *temp;
    u64 code;

    WifiNote_CreateWindow(draw, &myCode->messageWindow, 3, 2, 10, 30, 8, 10, 1, 0);
    WifiNote_CreateWindow(draw, &myCode->codeWindow, 3, 9, 6, 14, 2, 10, 241, 0);
    str = GFL_StringBufCreate(192, heapId);
    temp = GFL_StringBufCreate(128, heapId);
    code = DWC_CreateFriendKey(WifiList_GetMyUserData(GameData_GetWifiList(data->gameData)));
    if (code != 0) {
        GFL_MessageDataLoadStringBuffer(draw->messageData, WifiNote_Text_ByExchangingFriendCodes, str);
        PrintStringAligned(&myCode->messageWindow, draw->queue, 4, 0, str, draw->font, WIFI_NOTE_COLOR_BLACK,
                           PRINT_ALIGN_LEFT);
        WifiNote_ShowWindow(myCode->messageWindow.window);
        WifiNoteMyCode_PrintCode(&myCode->codeWindow, str, code, draw->queue, draw->font);
        WifiNote_ShowWindow(myCode->codeWindow.window);
    } else {
        GFL_MessageDataLoadStringBuffer(draw->messageData, WifiNote_Text_ObtainFriendCodePlease, str);
        PrintStringAligned(&myCode->messageWindow, draw->queue, 4, 0, str, draw->font, WIFI_NOTE_COLOR_BLACK,
                           PRINT_ALIGN_LEFT);
        WifiNote_ShowWindow(myCode->messageWindow.window);
    }
    GFL_StringBufFree(str);
    GFL_StringBufFree(temp);
    myCode->screenBuffer = GFL_G2DIOReadNSCRArc(draw->arc, 6, FALSE, &myCode->screen, heapId);
}

static void WifiNoteMyCode_ExitDraw(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw) {
    WifiNoteDraw_ClearPrintWindows(draw);
    WifiNoteDraw_AddPrintWindow(draw, &draw->title);
    BmpWindow_Free(myCode->messageWindow.window);
    BmpWindow_Free(myCode->codeWindow.window);
    GFL_HeapFree(myCode->screenBuffer);
}

static void WifiNoteMyCode_Show(WifiNoteMyCode *myCode, WifiNoteData *data, WifiNoteDraw *draw) {
    copyVarForText(draw->wordSet, 0, GetGameDataPlayerInfo(data->gameData));
    WifiNoteDraw_PrintTitle(draw, &draw->title, WifiNote_Text_SFriendCode_2);
    WifiNote_LoadScreen(2, myCode->screen);
    GFL_BGSystemQueueScriptLoad(2);
}

static void WifiNoteMyCode_Hide(WifiNoteMyCode *myCode, WifiNoteDraw *draw) {
    WifiNoteDraw_HideTitle(draw);
    GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 24, 0);
    GFL_BGSystemQueueScriptLoad(2);
    WifiNote_HideWindow(myCode->messageWindow.window);
    WifiNote_HideWindow(myCode->codeWindow.window);
    GFL_BGSystemFillScriptArea(3, 0, 0, 0, 32, 24, 0);
    GFL_BGSystemQueueScriptLoad(3);
}

static void WifiNoteFriendInfo_Init(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    info->tabLayout = 1;
    WifiNoteFriendInfo_InitDraw(info, data, draw, heapId);
}

static BOOL WifiNoteFriendInfo_Main(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    switch (data->seq) {
    case FRIEND_INFO_SEQUENCE_INIT:
        info->moved = FALSE;
        info->page = 0;
        // fallthrough
    case FRIEND_INFO_SEQUENCE_INIT_NEXT:
        WifiNoteFriendInfo_Init(info, data, draw, heapId);
        WifiNoteFriendInfo_Show(info, data, draw, heapId);
        data->seq = FRIEND_INFO_SEQUENCE_MAIN;
        break;
    case FRIEND_INFO_SEQUENCE_MAIN:
        data->seq = WifiNoteFriendInfo_Input(info, data, draw);
        break;
    case FRIEND_INFO_SEQUENCE_SCROLL_START:
        WifiNoteFriendInfo_ScrollStart(info, data, draw, heapId);
        WifiNoteFriendInfo_Scroll(info, data, draw, heapId);
        data->seq = FRIEND_INFO_SEQUENCE_SCROLL;
        break;
    case FRIEND_INFO_SEQUENCE_SCROLL:
        if (WifiNoteFriendInfo_Scroll(info, data, draw, heapId) == TRUE) {
            data->seq = FRIEND_INFO_SEQUENCE_SCROLL_END;
        }
        break;
    case FRIEND_INFO_SEQUENCE_SCROLL_END:
        if (PrintQueue_IsEmpty(draw->queue) == TRUE) {
            GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, 0);
            GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_X, 0);
            data->seq = FRIEND_INFO_SEQUENCE_MAIN;
        }
        break;
    case FRIEND_INFO_SEQUENCE_CHANGE:
        // The first change is at once; holding the key repeats it every four frames
        if (info->moved) {
            info->wait--;
            if (info->wait != 0) {
                break;
            }
        }
        if (WifiNoteData_MoveFriend(data, info->scrollDirection)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            WifiNoteFriendInfo_HideForNext(info, draw);
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_FRIEND_INFO, FRIEND_INFO_SEQUENCE_INIT_NEXT);
            info->moved = TRUE;
            WifiNoteFriendInfo_ExitDraw(info, data, draw);
            return TRUE;
        }
        data->seq = FRIEND_INFO_SEQUENCE_MAIN;
        break;
    case FRIEND_INFO_SEQUENCE_RETURN:
        if (CellActor_IsAnimActive(draw->returnButton) != TRUE) {
            WifiNoteFriendInfo_Hide(info, draw);
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_FRIEND_LIST, FRIEND_LIST_SEQUENCE_INFO_RETURN);
            WifiNoteFriendInfo_ExitDraw(info, data, draw);
            return TRUE;
        }
        break;
    case FRIEND_INFO_SEQUENCE_EXIT:
        if (CellActor_IsAnimActive(draw->exitButton) != TRUE) {
            data->seq = FRIEND_INFO_SEQUENCE_FADE_OUT;
        }
        break;
    case FRIEND_INFO_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, heapId);
        data->seq = FRIEND_INFO_SEQUENCE_FADE_OUT_WAIT;
        break;
    case FRIEND_INFO_SEQUENCE_FADE_OUT_WAIT:
        if (GFL_WipeIsFinished()) {
            WifiNoteData_SetNext(data, WIFI_NOTE_MODE_EXIT, 0);
            WifiNoteFriendInfo_ExitDraw(info, data, draw);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Returns the sequence that an input goes to, with its sound
static u32 WifiNoteFriendInfo_Decide(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, u32 input) {
    switch (input) {
    case FRIEND_INFO_INPUT_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        WifiNoteDraw_StartReturnAnim(draw);
        return FRIEND_INFO_SEQUENCE_RETURN;
    case FRIEND_INFO_INPUT_EXIT:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        WifiNoteDraw_StartExitAnim(draw);
        return FRIEND_INFO_SEQUENCE_EXIT;
    case FRIEND_INFO_INPUT_PREVIOUS:
        if (WifiNoteData_CanMoveFriend(data, 0) == TRUE) {
            info->wait = 4;
            info->scrollDirection = 0;
            WifiNoteDraw_StartArrowAnim(draw, 1, 11);
            return FRIEND_INFO_SEQUENCE_CHANGE;
        }
        break;
    case FRIEND_INFO_INPUT_NEXT:
        if (WifiNoteData_CanMoveFriend(data, 1) == TRUE) {
            info->wait = 4;
            info->scrollDirection = 1;
            WifiNoteDraw_StartArrowAnim(draw, 0, 10);
            return FRIEND_INFO_SEQUENCE_CHANGE;
        }
        break;
    }
    return FRIEND_INFO_SEQUENCE_MAIN;
}

static u32 WifiNoteFriendInfo_Keys(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw) {
    if (data->touch == TRUE) {
        if (GCTX_HIDGetPressedKeys() & WIFI_NOTE_KEYS) {
            GCTX_HIDSetUsingTouch(FALSE);
            data->touch = FALSE;
        }
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_RETURN);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_EXIT);
    }
    if (GCTX_HIDGetHeldKeys() & PAD_KEY_UP) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_PREVIOUS);
    }
    if (GCTX_HIDGetHeldKeys() & PAD_KEY_DOWN) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_NEXT);
    }
    return FRIEND_INFO_SEQUENCE_MAIN;
}

static u32 WifiNoteFriendInfo_Touch(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, BOOL *touched) {
    s32 hit = GFL_HIDGetTouchPressedRect(sWifiNoteFriendInfoTouchRects);

    if (hit == TOUCH_RECT_NONE) {
        return FRIEND_INFO_SEQUENCE_MAIN;
    }
    *touched = TRUE;
    if (hit == FRIEND_INFO_TOUCH_NEXT) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_NEXT);
    }
    if (hit == FRIEND_INFO_TOUCH_PREVIOUS) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_PREVIOUS);
    }
    if (hit == FRIEND_INFO_TOUCH_RETURN) {
        return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_RETURN);
    }
    // FRIEND_INFO_TOUCH_EXIT has no comparison; this last return is its default, the X button
    return WifiNoteFriendInfo_Decide(info, data, draw, FRIEND_INFO_INPUT_EXIT);
}

static u32 WifiNoteFriendInfo_Input(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw) {
    BOOL touched = FALSE;
    u32 seq;

    if (!PrintQueue_IsEmpty(draw->queue)) {
        return FRIEND_INFO_SEQUENCE_MAIN;
    }
    seq = WifiNoteFriendInfo_Touch(info, data, draw, &touched);
    if (touched) {
        GCTX_HIDSetUsingTouch(TRUE);
        data->touch = TRUE;
        return seq;
    }
    return WifiNoteFriendInfo_Keys(info, data, draw);
}

static void WifiNoteFriendInfo_ScrollStart(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw,
                                           HeapID heapId) {
    u32 area;

    info->scrollCount = 0;
    WifiNoteDraw_SetArrowsAnimating(draw, FALSE);
    if (info->scrollDirection == 2) {
        area = 2;
    } else {
        area = 1;
    }
    WifiNoteFriendInfo_SetPage(info, data, draw, area, info->page, heapId);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static BOOL WifiNoteFriendInfo_Scroll(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    s32 scroll;

    if (info->scrollCount > FRIEND_INFO_SCROLL_FRAMES) {
        WifiNoteFriendInfo_SetPage(info, data, draw, 0, info->page, heapId);
        WifiNoteDraw_SetArrowsAnimating(draw, TRUE);
        WifiNoteFriendInfo_DrawTabs(info, draw, FRIEND_INFO_TAB_NONE);
        return TRUE;
    }
    scroll = info->scrollCount * 256 / FRIEND_INFO_SCROLL_FRAMES;
    if (info->scrollDirection == 2) {
        scroll = -scroll;
    }
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, scroll);
    info->scrollCount++;
    return FALSE;
}

static void WifiNoteFriendInfo_InitDraw(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw,
                                        HeapID heapId) {
    int i;
    int j;

    WifiNoteFriendInfo_LoadScreens(info->screens, draw, heapId);
    WifiNoteFriendInfo_CreateWindows(info, draw);
    for (i = 0; i < 2; i++) {
        WifiNote_CreateWindow(draw, &info->areaWindows[i], 3, MATH_ABS(sWifiNoteScreenAreas[i].x) + 2,
                              MATH_ABS(sWifiNoteScreenAreas[i].y) + 1, 26, 18, 10, 0, 0);
    }
    for (i = 0; i < FRIEND_INFO_AREA_COUNT; i++) {
        WifiNoteInfoArea_Init(&info->areas[i], draw, &sWifiNoteScreenAreas[i], sWifiNoteFriendInfoCharOffsets[i],
                              heapId);
        for (j = 0; j < 8; j++) {
            WifiNoteInfoArea_SetWindows(&info->areas[i], draw, j, sWifiNoteFriendInfoWindowCounts[j],
                                        sWifiNoteFriendInfoRects[j], heapId);
            info->areas[0].windows[j] = &info->areaWindows[0];
            info->areas[1].windows[j] = &info->areaWindows[1];
            info->areas[2].windows[j] = &info->areaWindows[1];
        }
    }
}

static void WifiNoteFriendInfo_ExitDraw(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw) {
    int i;
    int j;

    WifiNoteDraw_ClearPrintWindows(draw);
    WifiNoteDraw_AddPrintWindow(draw, &draw->title);
    for (i = 0; i < FRIEND_INFO_AREA_COUNT; i++) {
        for (j = 0; j < 8; j++) {
            WifiNoteInfoArea_ResetWindows(&info->areas[i], j);
        }
        WifiNoteInfoArea_Exit(&info->areas[i]);
    }
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(info->areaWindows[i].window);
    }
    WifiNoteFriendInfo_FreeWindows(info, draw);
    WifiNoteFriendInfo_FreeScreens(info->screens);
}

static void WifiNoteFriendInfo_Show(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    WifiNoteDraw_SetFriendName(draw, data, data->friends.index[data->friendPosition], heapId);
    WifiNoteDraw_PrintTitle(draw, &draw->title, WifiNote_Text_Record);
    WifiNote_LoadScreen(0, info->screens[0].screen);
    GFL_BGSystemQueueScriptLoad(0);
    WifiNote_LoadScreen(2, info->screens[1].screen);
    GFL_BGSystemQueueScriptLoad(2);
    WifiNoteFriendInfo_Draw(info, data, draw, heapId);
    WifiNoteFriendInfo_SetPage(info, data, draw, 0, info->page, heapId);
    // The arrows are gray when there is no other friend with a record
    if (WifiNoteData_CanMoveFriend(data, 0) == TRUE) {
        WifiNoteDraw_StartArrowAnim(draw, 1, 3);
        WifiNoteDraw_StartArrowAnim(draw, 0, 2);
    } else {
        WifiNoteDraw_StartArrowAnim(draw, 1, 17);
        WifiNoteDraw_StartArrowAnim(draw, 0, 16);
    }
    WifiNoteDraw_SetArrowsVisible(draw, TRUE);
}

static void WifiNoteFriendInfo_Hide(WifiNoteFriendInfo *info, WifiNoteDraw *draw) {
    WifiNoteDraw_SetArrowsVisible(draw, FALSE);
    WifiNoteFriendInfo_ClearTabs(info, draw);
    WifiNoteFriendInfo_HideWindows(info);
    GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 32, 0);
    GFL_BGSystemQueueScriptLoad(2);
    WifiNote_LoadScreen(0, info->screens[2].screen);
    GFL_BGSystemQueueScriptLoad(0);
    WifiNoteDraw_HideTitle(draw);
    WifiNoteFriendInfo_FreeTrainer(info);
}

static void WifiNoteFriendInfo_HideForNext(WifiNoteFriendInfo *info, WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < FRIEND_INFO_AREA_COUNT; i++) {
        WifiNoteInfoArea_Hide(&info->areas[i], draw);
    }
    WifiNoteDraw_HideTitle(draw);
    WifiNoteFriendInfo_FreeTrainer(info);
}

static void WifiNoteFriendInfo_Draw(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, HeapID heapId) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    u32 i;

    WifiList_GetFriendParam(wifiList, data->friends.index[data->friendPosition], WIFI_LIST_FRIEND_GENDER);
    for (i = 0; i < FRIEND_INFO_WINDOW_COUNT; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(info->windows[i].window), 0);
    }
    PrintFraction(&info->windows[0], draw->queue, draw->font, BmpWindow_GetWidth1(info->windows[0].window) * 8 / 2, 0,
                  WIFI_NOTE_COLOR_WHITE, data->friends.number[data->friendPosition] + 1, data->friends.metCount,
                  heapId);
    WifiNoteFriendInfo_Print(&info->windows[1], data, draw, WifiNote_Text_BattleRecord, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteFriendInfo_Print(&info->windows[2], data, draw, WifiNote_Text_Win, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteFriendInfo_Print(&info->windows[3], data, draw, WifiNote_Text_Lose, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteDraw_SetNumber(
        draw, WifiList_GetFriendParam(wifiList, data->friends.index[data->friendPosition], WIFI_LIST_FRIEND_WINS));
    WifiNoteFriendInfo_Print(&info->windows[4], data, draw, WifiNote_Text_Empty_9, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteDraw_SetNumber(
        draw, WifiList_GetFriendParam(wifiList, data->friends.index[data->friendPosition], WIFI_LIST_FRIEND_LOSSES));
    WifiNoteFriendInfo_Print(&info->windows[5], data, draw, WifiNote_Text_Empty_9, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteFriendInfo_Print(&info->windows[6], data, draw, WifiNote_Text_PokemonTrades, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteDraw_SetNumber(
        draw, WifiList_GetFriendParam(wifiList, data->friends.index[data->friendPosition], WIFI_LIST_FRIEND_DRAWS));
    WifiNoteFriendInfo_Print(&info->windows[7], data, draw, WifiNote_Text_Empty_10, 0, 0, WIFI_NOTE_COLOR_WHITE);
    WifiNoteFriendInfo_Print(&info->windows[8], data, draw, WifiNote_Text_DateLastPlayed, 0, 0, WIFI_NOTE_COLOR_WHITE);
    if (WifiNoteDraw_SetLastDate(draw, data, data->friends.index[data->friendPosition])) {
        WifiNoteFriendInfo_Print(&info->windows[9], data, draw, WifiNote_Text_Empty_13, 0, 0, WIFI_NOTE_COLOR_WHITE);
    } else {
        BmpWindow_FlushChar(info->windows[9].window);
    }
    for (i = 0; i < FRIEND_INFO_WINDOW_COUNT; i++) {
        WifiNote_ShowWindow(info->windows[i].window);
    }
    {
        CellActorSetup setup = { 56, 80, 0, 0, 0 };
        u32 trainerClass = UnionView_GetTrainerClass(WifiList_GetFriendParam(
            wifiList, data->friends.index[data->friendPosition], WIFI_LIST_FRIEND_TRAINER_VIEW));
        ArcTool *arc = MakeTrainerGraphicArcHandle(heapId);

        info->trainerChars = TrainerGraphic_LoadCellActorChars(arc, trainerClass, CELL_ACTOR_VRAM_MAIN, heapId);
        info->trainerPalette =
            TrainerGraphic_LoadCellActorPalette(arc, trainerClass, CELL_ACTOR_VRAM_MAIN, 0xc0, heapId);
        info->trainerCellAnims = TrainerGraphic_LoadCellActorCellAnims(trainerClass, 2, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(arc);
        info->trainer = CellActor_Create(draw->unit, info->trainerChars, info->trainerPalette, info->trainerCellAnims,
                                         &setup, 0, heapId);
    }
}

static void WifiNoteFriendInfo_HideWindows(WifiNoteFriendInfo *info) {
    int i;

    for (i = 0; i < FRIEND_INFO_WINDOW_COUNT; i++) {
        WifiNote_HideWindow(info->windows[i].window);
    }
}

// With area 0, the page shown, the page becomes the current one
static void WifiNoteFriendInfo_SetPage(WifiNoteFriendInfo *info, WifiNoteData *data, WifiNoteDraw *draw, u32 area,
                                       s32 page, HeapID heapId) {
    if (area == 0) {
        info->page = page;
    }
}

// Draws the row of the record's tabs, and a tab over it as the current one unless it is FRIEND_INFO_TAB_NONE
static void WifiNoteFriendInfo_DrawTabs(WifiNoteFriendInfo *info, WifiNoteDraw *draw, u32 tab) {
    if (info->tabLayout == 1) {
        GFL_BGSystemLoadScriptArea(2, 0, 20, 32, 4, draw->screens.screen[1]->rawData, 0, 12,
                                   draw->screens.screen[1]->screenWidth / 8, draw->screens.screen[1]->screenHeight / 8);
    } else {
        GFL_BGSystemLoadScriptArea(2, 0, 20, 32, 4, draw->screens.screen[1]->rawData, 0, 20,
                                   draw->screens.screen[1]->screenWidth / 8, draw->screens.screen[1]->screenHeight / 8);
    }
    if (tab == FRIEND_INFO_TAB_NONE) {
        GFL_BGSystemQueueScriptLoad(2);
        return;
    }
    GFL_BGSystemLoadScriptArea(2, sWifiNoteFriendInfoTabX[info->tabLayout][tab], 20,
                               sWifiNoteFriendInfoTabWidth[info->tabLayout][tab], 4, draw->screens.screen[1]->rawData,
                               sWifiNoteFriendInfoTabX[info->tabLayout][tab],
                               sWifiNoteFriendInfoTabSrcY[info->tabLayout], draw->screens.screen[1]->screenWidth / 8,
                               draw->screens.screen[1]->screenHeight / 8);
    GFL_BGSystemQueueScriptLoad(2);
}

static void WifiNoteFriendInfo_ClearTabs(WifiNoteFriendInfo *info, WifiNoteDraw *draw) {
    GFL_BGSystemLoadScriptArea(2, 0, 20, 32, 4, draw->screens.screen[1]->rawData, 0, 28,
                               draw->screens.screen[1]->screenWidth / 8, draw->screens.screen[1]->screenHeight / 8);
    GFL_BGSystemQueueScriptLoad(2);
}

// Moves to the friend with a record before (dir 0) or after the current one, if there is another
static BOOL WifiNoteData_MoveFriend(WifiNoteData *data, u32 dir) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    int pos = data->friendPosition;
    u32 i;

    if (dir == 0) {
        for (i = 0; i < data->friends.count - 1; i++) {
            pos--;
            if (pos < 0) {
                pos += data->friends.count;
            }
            if (WifiList_GetFriendParam(wifiList, data->friends.index[pos], WIFI_LIST_FRIEND_GENDER) !=
                WIFI_LIST_GENDER_UNKNOWN) {
                data->friendPosition = pos;
                return TRUE;
            }
        }
    } else {
        for (i = 0; i < data->friends.count - 1; i++) {
            pos = (pos + 1) % data->friends.count;
            if (WifiList_GetFriendParam(wifiList, data->friends.index[pos], WIFI_LIST_FRIEND_GENDER) !=
                WIFI_LIST_GENDER_UNKNOWN) {
                data->friendPosition = pos;
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOL WifiNoteData_CanMoveFriend(WifiNoteData *data, u32 dir) {
    WifiList *wifiList = GameData_GetWifiList(data->gameData);
    int pos = data->friendPosition;
    u32 i;

    if (dir == 0) {
        for (i = 0; i < data->friends.count - 1; i++) {
            pos--;
            if (pos < 0) {
                pos += data->friends.count;
            }
            if (data->friendPosition == pos) {
                break;
            }
            if (WifiList_GetFriendParam(wifiList, data->friends.index[pos], WIFI_LIST_FRIEND_GENDER) !=
                WIFI_LIST_GENDER_UNKNOWN) {
                return TRUE;
            }
        }
    } else {
        for (i = 0; i < data->friends.count - 1; i++) {
            pos = (pos + 1) % data->friends.count;
            if (data->friendPosition == pos) {
                break;
            }
            if (WifiList_GetFriendParam(wifiList, data->friends.index[pos], WIFI_LIST_FRIEND_GENDER) !=
                WIFI_LIST_GENDER_UNKNOWN) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void WifiNoteFriendInfo_LoadScreens(WifiNoteInfoScreen *screens, WifiNoteDraw *draw, HeapID heapId) {
    u16 files[FRIEND_INFO_SCREEN_COUNT] = { 10, 11, 5, 12 };
    int i;

    for (i = 0; i < FRIEND_INFO_SCREEN_COUNT; i++) {
        screens->buffer = GFL_G2DIOReadNSCRArc(draw->arc, files[i], FALSE, &screens->screen, heapId);
        screens++;
    }
}

static void WifiNoteFriendInfo_FreeScreens(WifiNoteInfoScreen *screens) {
    int i;

    for (i = 0; i < FRIEND_INFO_SCREEN_COUNT; i++) {
        GFL_HeapFree(screens->buffer);
        screens++;
    }
}

static void WifiNoteFriendInfo_CreateWindows(WifiNoteFriendInfo *info, WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < FRIEND_INFO_WINDOW_COUNT; i++) {
        WifiNote_CreateWindow(draw, &info->windows[i], 1, sWifiNoteFriendInfoWindowRects[i].x,
                              sWifiNoteFriendInfoWindowRects[i].y, sWifiNoteFriendInfoWindowRects[i].width,
                              sWifiNoteFriendInfoWindowRects[i].height, 10, 0, 0);
    }
}

static void WifiNoteFriendInfo_FreeWindows(WifiNoteFriendInfo *info, WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < FRIEND_INFO_WINDOW_COUNT; i++) {
        BmpWindow_Free(info->windows[i].window);
    }
}

static void WifiNoteInfoArea_Init(WifiNoteInfoArea *area, WifiNoteDraw *draw, const WifiNoteScreenArea *screenArea,
                                  u32 charOffset, HeapID heapId) {
    int i;

    area->area = *screenArea;
    area->charOffset = charOffset;
    for (i = 0; i < 8; i++) {
        area->windowCounts[i] = 0;
    }
}

static void WifiNoteInfoArea_Exit(WifiNoteInfoArea *area) {
}

static void WifiNoteInfoArea_SetWindows(WifiNoteInfoArea *area, WifiNoteDraw *draw, u32 index, u32 count,
                                        const WifiNoteWindowRect *rects, HeapID heapId) {
    area->windowCounts[index] = count;
}

static void WifiNoteInfoArea_ResetWindows(WifiNoteInfoArea *area, u32 index) {
    if (area->windows[index] != NULL) {
        u8 i;

        for (i = 0; i < area->windowCounts[index]; i++) {
        }
        area->windows[index] = NULL;
        area->windowCounts[index] = 0;
    }
}

static void WifiNoteInfoArea_HideWindows(WifiNoteInfoArea *area, u32 index) {
    u32 i;

    for (i = 0; i < area->windowCounts[index]; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(area->windows[index]->window), 0);
        WifiNote_HideWindow(area->windows[index]->window);
    }
}

static void WifiNoteInfoArea_Hide(WifiNoteInfoArea *area, WifiNoteDraw *draw) {
    int i;

    for (i = 0; i < 8; i++) {
        WifiNoteInfoArea_HideWindows(area, i);
    }
    WifiNote_ClearScreenArea(draw, &area->area);
}

static void WifiNote_ClearScreenArea(WifiNoteDraw *draw, const WifiNoteScreenArea *area) {
    GFL_BGSystemFillScriptArea(3, 0, MATH_ABS(area->x), MATH_ABS(area->y), 32, 24, 0);
    GFL_BGSystemQueueScriptLoad(3);
}

static void WifiNoteFriendInfo_Print(PrintWindow *window, WifiNoteData *data, WifiNoteDraw *draw, u32 msg, u32 x, u32 y,
                                     u32 color) {
    GFL_MessageDataLoadStringBuffer(draw->messageData, msg, draw->temp);
    GFL_WordSetFormatStringBuffer(draw->wordSet, draw->str, draw->temp);
    PrintStringAligned(window, draw->queue, x, y, draw->str, draw->font, color, PRINT_ALIGN_LEFT);
}

// Reads a Friend Code of ASCII or full-width digits. valid is whether the whole string was read
static u64 WifiNote_StringToFriendKey(const StringBuf *str, BOOL *valid) {
    u16 terminator = GFL_StringBufGetTerminator();
    const u16 *chars = GFL_StringBufGetStringPtr(str);
    u64 key = 0;
    u16 i;

    *valid = FALSE;
    for (i = 0; chars[i] != terminator; i++) {
        u32 digit;

        if (i >= sWifiNoteFriendKeyDigitsMax[0]) {
            return key;
        }
        digit = (u16)(chars[i] - L'0');
        if (digit >= 10) {
            digit = (u16)(chars[i] - 0xff10);
            if (digit >= 10) {
                return key;
            }
        }
        key *= 10;
        key += digit;
    }
    *valid = TRUE;
    return key;
}

// Whether the player touched the screen or pressed A or B to go on
static BOOL WifiNote_IsNextPressed(WifiNoteData *data) {
    if (GFL_HIDIsTouchPressed() == TRUE) {
        GCTX_HIDSetUsingTouch(TRUE);
        data->touch = TRUE;
        return TRUE;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        GCTX_HIDSetUsingTouch(FALSE);
        data->touch = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void WifiNoteDraw_InitBlink(WifiNoteDraw *draw, HeapID heapId) {
    draw->blink[0] = BlinkPaletteAnim_Create(0x30, 16, 0, heapId);
    BlinkPaletteAnim_SetPaletteBufferArcTool(draw->blink[0], draw->arc, 0, 0x20, 0x30);
    draw->blink[1] = BlinkPaletteAnim_Create(0x10, 16, 0xfffe, heapId);
    BlinkPaletteAnim_SetPaletteBufferArcTool(draw->blink[1], draw->arc, 2, 0, 0x10);
}

static void WifiNoteDraw_ExitBlink(WifiNoteDraw *draw) {
    BlinkPaletteAnim_Free(draw->blink[1]);
    BlinkPaletteAnim_Free(draw->blink[0]);
}

static void WifiNoteModeSelect_SetButtonPalette(u32 button, u32 palette) {
    GFL_BGSystemSetScriptPaletteNumber(2, 2, (button + 1) * 5, 28, 4, palette);
    GFL_BGSystemQueueScriptLoad(2);
}

static void WifiNoteModeSelect_ClearCursor(WifiNoteDraw *draw, u32 button) {
    WifiNoteModeSelect_SetButtonPalette(button, 1);
    BlinkPaletteAnim_InitAnim(draw->blink[0]);
}

static void WifiNoteModeSelect_SetCursor(WifiNoteDraw *draw, u32 button) {
    WifiNoteModeSelect_SetButtonPalette(button, 3);
    BlinkPaletteAnim_InitAnim(draw->blink[0]);
}

static void WifiNoteModeSelect_MoveCursor(WifiNoteDraw *draw, u32 button, u32 previousButton) {
    WifiNoteModeSelect_ClearCursor(draw, previousButton);
    WifiNoteModeSelect_SetCursor(draw, button);
}

// No button has the cursor while the player uses the touch screen
static void WifiNoteModeSelect_DrawCursor(WifiNoteModeSelect *select) {
    u32 i;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        for (i = 0; i < 3; i++) {
            WifiNoteModeSelect_SetButtonPalette(i, 1);
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (i == select->cursor) {
                WifiNoteModeSelect_SetButtonPalette(i, 3);
            } else {
                WifiNoteModeSelect_SetButtonPalette(i, 1);
            }
        }
    }
}

// Flashes the picked button twice. Returns FALSE once it is over
static BOOL WifiNoteModeSelect_UpdateButton(WifiNoteModeSelect *select) {
    switch (select->buttonSequence) {
    case BUTTON_SEQUENCE_START:
        WifiNoteModeSelect_SetButtonPalette(select->cursor, 1);
        select->buttonCount = 0;
        select->buttonSequence++;
        break;
    case BUTTON_SEQUENCE_DIM_FIRST:
        select->buttonCount++;
        if (select->buttonCount == BUTTON_FLASH_FRAMES) {
            WifiNoteModeSelect_SetButtonPalette(select->cursor, 2);
            select->buttonCount = 0;
            select->buttonSequence++;
        }
        break;
    case BUTTON_SEQUENCE_LIT_FIRST:
        select->buttonCount++;
        if (select->buttonCount == BUTTON_FLASH_FRAMES) {
            WifiNoteModeSelect_SetButtonPalette(select->cursor, 1);
            select->buttonCount = 0;
            select->buttonSequence++;
        }
        break;
    case BUTTON_SEQUENCE_DIM_SECOND:
        select->buttonCount++;
        if (select->buttonCount == BUTTON_FLASH_FRAMES) {
            WifiNoteModeSelect_SetButtonPalette(select->cursor, 2);
            select->buttonCount = 0;
            select->buttonSequence++;
        }
        break;
    case BUTTON_SEQUENCE_LIT_SECOND:
        select->buttonCount++;
        if (select->buttonCount == BUTTON_FLASH_FRAMES) {
            select->buttonSequence = 0;
            select->buttonCount = 0;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static void WifiNoteFriendList_SetButtonPalette(u32 pos, u32 palette) {
    GFL_BGSystemSetScriptPaletteNumber(2, pos / FRIEND_LIST_COLUMN_SIZE * 14 + 2, pos % FRIEND_LIST_COLUMN_SIZE * 4 + 4,
                                       14, 4, palette);
    GFL_BGSystemQueueScriptLoad(2);
}

static void WifiNoteFriendList_ClearCursor(WifiNoteDraw *draw, u32 pos) {
    WifiNoteFriendList_SetButtonPalette(pos, 1);
    BlinkPaletteAnim_InitAnim(draw->blink[0]);
}

static void WifiNoteFriendList_SetCursor(WifiNoteDraw *draw, u32 pos) {
    WifiNoteFriendList_SetButtonPalette(pos, 3);
    BlinkPaletteAnim_InitAnim(draw->blink[0]);
}

static void WifiNoteFriendList_MoveCursor(WifiNoteDraw *draw, u32 pos, u32 previousPosition) {
    WifiNoteFriendList_ClearCursor(draw, previousPosition);
    WifiNoteFriendList_SetCursor(draw, pos);
}

static void WifiNoteFriendList_DrawCursor(WifiNoteFriendList *list) {
    u32 i;

    if (GCTX_HIDIsUsingTouch() == TRUE) {
        for (i = 0; i < FRIEND_LIST_PAGE_SIZE; i++) {
            WifiNoteFriendList_SetButtonPalette(i, 1);
        }
    } else {
        for (i = 0; i < FRIEND_LIST_PAGE_SIZE; i++) {
            if (i == list->pos) {
                WifiNoteFriendList_SetButtonPalette(i, 3);
            } else {
                WifiNoteFriendList_SetButtonPalette(i, 1);
            }
        }
    }
}

static BOOL WifiNoteFriendList_UpdateButton(WifiNoteFriendList *list) {
    switch (list->buttonSequence) {
    case BUTTON_SEQUENCE_START:
        WifiNoteFriendList_SetButtonPalette(list->pos, 1);
        list->buttonCount = 0;
        list->buttonSequence++;
        break;
    case BUTTON_SEQUENCE_DIM_FIRST:
        list->buttonCount++;
        if (list->buttonCount == BUTTON_FLASH_FRAMES) {
            WifiNoteFriendList_SetButtonPalette(list->pos, 2);
            list->buttonCount = 0;
            list->buttonSequence++;
        }
        break;
    case BUTTON_SEQUENCE_LIT_FIRST:
        list->buttonCount++;
        if (list->buttonCount == BUTTON_FLASH_FRAMES) {
            WifiNoteFriendList_SetButtonPalette(list->pos, 1);
            list->buttonCount = 0;
            list->buttonSequence++;
        }
        break;
    case BUTTON_SEQUENCE_DIM_SECOND:
        list->buttonCount++;
        if (list->buttonCount == BUTTON_FLASH_FRAMES) {
            WifiNoteFriendList_SetButtonPalette(list->pos, 2);
            list->buttonCount = 0;
            list->buttonSequence++;
        }
        break;
    case BUTTON_SEQUENCE_LIT_SECOND:
        list->buttonCount++;
        if (list->buttonCount == BUTTON_FLASH_FRAMES) {
            list->buttonSequence = 0;
            list->buttonCount = 0;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static void WifiNoteDraw_StartReturnAnim(WifiNoteDraw *draw) {
    CellActor_SetAnimTime(draw->returnButton, 0);
    CellActor_SetSequence(draw->returnButton, 9);
    CellActor_SetAutoAnim(draw->returnButton, TRUE);
}

static void WifiNoteDraw_StartExitAnim(WifiNoteDraw *draw) {
    CellActor_SetAnimTime(draw->exitButton, 0);
    CellActor_SetSequence(draw->exitButton, 8);
    CellActor_SetAutoAnim(draw->exitButton, TRUE);
}

// Darkens the screen behind a message, or shows it as it is
static void WifiNote_SetBrightness(BOOL normal) {
    if (normal == TRUE) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR,
                                GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, 0);
    } else {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR,
                                GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -8);
    }
}

static void WifiNoteFriendList_SetPageCursor(WifiNoteFriendList *list, s32 page) {
    CellActor_SetAnimTime(list->pageCursor, 0);
    CellActor_SetSequence(list->pageCursor, page + 2);
}

static void WifiNoteDraw_ShowTitle(WifiNoteDraw *draw) {
    BmpWindow_FlushMap(draw->title.window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(draw->title.window));
}

static void WifiNoteDraw_ClearPrintWindows(WifiNoteDraw *draw) {
    u32 i;

    for (i = 0; i < WIFI_NOTE_PRINT_WINDOW_MAX; i++) {
        draw->windows[i] = NULL;
    }
}

static void WifiNoteDraw_AddPrintWindow(WifiNoteDraw *draw, PrintWindow *window) {
    u32 i;

    for (i = 0; i < WIFI_NOTE_PRINT_WINDOW_MAX; i++) {
        if (draw->windows[i] == NULL) {
            draw->windows[i] = window;
            return;
        }
    }
}

static void WifiNoteDraw_FlushPrintWindows(WifiNoteDraw *draw) {
    u32 i;

    for (i = 0; i < WIFI_NOTE_PRINT_WINDOW_MAX; i++) {
        if (draw->windows[i] == NULL) {
            break;
        }
        PrintWindow_Flush(draw->windows[i], draw->queue);
    }
}

static void WifiNote_ShowWindow(BmpWindow *window) {
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

static void WifiNoteFriendInfo_FreeTrainer(WifiNoteFriendInfo *info) {
    CellActorSystem_FreeChars(info->trainerChars);
    CellActorSystem_FreePltt(info->trainerPalette);
    CellActorSystem_FreeCellAnims(info->trainerCellAnims);
    CellActor_Delete(info->trainer);
}
