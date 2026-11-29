// The Entralink monolith's list of Funfest missions on the bottom screen, laid out like the pass power list: a list
// scrolled with the stylus or the keys, from which a mission is picked at one of its levels, and then joined. A
// secret sequence of keys unlocks the highest level of every mission. The ROM gives no name for this file;
// monolith_mission_select.c is a guess from what it does, and its asserts call its work `mfw`

#include "types.h"
#include "app/monolith/monolith_mission_select.h"
#include "app/monolith/monolith_tool.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "field/event/event_one_time_gifts.h"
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
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"

// The sole return-button rectangle's index
#define MONOLITH_MISSION_TOUCH_RETURN 0

// The highest cleared level retained by the save, before converting to a selectable zero-based level
enum {
    MONOLITH_MISSION_CLEAR_NONE = 0,
    MONOLITH_MISSION_CLEAR_LEVEL_1 = 1,
    MONOLITH_MISSION_CLEAR_LEVEL_2 = 2,
    MONOLITH_MISSION_CLEAR_LEVEL_3 = 3,
};

// The window slots, shared by their bitmap and print-window arrays
enum {
    MONOLITH_MISSION_WINDOW_MESSAGE = 0,
    MONOLITH_MISSION_WINDOW_TITLE = 1,
};

// The phases of this screen's initialization task
enum {
    MONOLITH_MISSION_INIT_SETUP = 0,
    MONOLITH_MISSION_INIT_DRAW_LIST = 1,
    MONOLITH_MISSION_INIT_WAIT_TITLE_PRINT = 2,
};

// The BGs of the message window, of the frame and of the list
#define MONOLITH_MISSION_BG_TEXT 4
#define MONOLITH_MISSION_BG_FRAME 5
#define MONOLITH_MISSION_BG_LIST 6

// The list holds every mission, with an empty row above and below
#define MONOLITH_MISSION_LIST_MAX (FUNFEST_MISSION_COUNT + 2)

// The rows of the list on the screen, each 32 pixels tall
#define MONOLITH_MISSION_ROW_COUNT 7
#define MONOLITH_MISSION_ROW_HEIGHT 32

// No row
#define MONOLITH_MISSION_NONE 0xffff

// The color of the missions' names, and the heap that the format of a mission's text uses
#define MONOLITH_MISSION_TEXT_COLOR 0x3c40
#define MONOLITH_MISSION_TEXT_HEAP HEAPID_TAIL(HEAPID_MONOLITH)

// How the cursor was last moved: by dragging the list, by the keys or by a tap
enum {
    MONOLITH_MISSION_CURSOR_DRAG,
    MONOLITH_MISSION_CURSOR_KEYS,
    MONOLITH_MISSION_CURSOR_TAP,
};

// What the player's input changes in the level of the cursor's mission
enum {
    MONOLITH_MISSION_LEVEL_CLAMP,
    MONOLITH_MISSION_LEVEL_TOUCH,
    MONOLITH_MISSION_LEVEL_KEYS,
};

// The highest level, 0-based, which the cheat code unlocks, and the level it draws the missions at
#define MONOLITH_MISSION_LEVEL_CHEAT 3

// The missions' levels
#define MONOLITH_MISSION_LEVEL_COUNT 3

// The flags of the work: the cheat code was entered, no row has the cursor, and the player's first visit is not done
#define MONOLITH_MISSION_FLAG_CHEAT 1
#define MONOLITH_MISSION_FLAG_NO_CURSOR 2
#define MONOLITH_MISSION_FLAG_FIRST_VISIT 4

// The flags of a mission's record: it is new, and the player has seen it
#define MONOLITH_MISSION_RECORD_NEW 1
#define MONOLITH_MISSION_RECORD_SEEN 2

// The value of a mission's header.version that makes it available in this version alone: 2 in Black 2, 1 in White 2.
// 0 is available in both, and 4 to 7 need a download
#ifdef BLACK2
#define MONOLITH_MISSION_UNLOCK_VERSION FUNFEST_MISSION_AVAILABILITY_BLACK2
#else
#define MONOLITH_MISSION_UNLOCK_VERSION FUNFEST_MISSION_AVAILABILITY_WHITE2
#endif

// The length of the cheat code in keys
#define MONOLITH_MISSION_CODE_LENGTH 9

// The icons, by index: the buttons of the three levels, then a marker of a new mission and one of the highest level
// cleared for each row of the list
enum {
    MONOLITH_MISSION_ICON_LEVEL,
    MONOLITH_MISSION_ICON_NEW = MONOLITH_MISSION_ICON_LEVEL + MONOLITH_MISSION_LEVEL_COUNT,
    MONOLITH_MISSION_ICON_CLEARED = MONOLITH_MISSION_ICON_NEW + MONOLITH_MISSION_ROW_COUNT,
    MONOLITH_MISSION_ICON_COUNT = MONOLITH_MISSION_ICON_CLEARED + MONOLITH_MISSION_ROW_COUNT,
};

enum {
    MONOLITH_MISSION_SEQUENCE_START,
    MONOLITH_MISSION_SEQUENCE_SHOW_HELP,
    MONOLITH_MISSION_SEQUENCE_WAIT_HELP,
    MONOLITH_MISSION_SEQUENCE_WAIT_RELEASE,
    MONOLITH_MISSION_SEQUENCE_INPUT,
    MONOLITH_MISSION_SEQUENCE_ASK,
    MONOLITH_MISSION_SEQUENCE_WAIT_ASK,
    MONOLITH_MISSION_SEQUENCE_YES_NUMBER,
    MONOLITH_MISSION_SEQUENCE_JOIN,
    MONOLITH_MISSION_SEQUENCE_WAIT_JOINED,
    MONOLITH_MISSION_SEQUENCE_WAIT_TIME,
    MONOLITH_MISSION_SEQUENCE_WAIT_TOUCH_RELEASE,
    MONOLITH_MISSION_SEQUENCE_RETURN,
    MONOLITH_MISSION_SEQUENCE_WAIT_DISCONNECT,
    MONOLITH_MISSION_SEQUENCE_BOOT_COMM,
    MONOLITH_MISSION_SEQUENCE_END,
};

// What the save knows of a mission: the highest level cleared, and whether it is new
typedef struct {
    u8 clearedLevel;
    u8 flags;
} MonolithMissionRecord;

typedef struct {
    TCB *vblankTask;
    GameData *gameData;
    LinkFestival *festival;
    FestivalText *funfestText;
    // All the missions' data
    FunfestMissionData *missions;
    GameCommSystem *comm;
    u32 barChar;
    // The frames that the message about the mission joined shows for
    u32 timer;
    // The START button
    MonolithTextActor startButton;
    CellActor *arrowUp;
    CellActor *arrowDown;
    CellActor *icons[MONOLITH_MISSION_ICON_COUNT];
    Font *font;
    // Each row of the list drawn into a bitmap, its mission and its record
    GFLBitmap *listBitmaps[MONOLITH_MISSION_LIST_MAX];
    s16 ids[MONOLITH_MISSION_LIST_MAX];
    MonolithMissionRecord records[MONOLITH_MISSION_LIST_MAX];
    u8 count;
    u8 drawnCount;
    // The message window and the title's
    BmpWindow *windows[2];
    PrintWindow titlePrint;
    StringBuf *messageString;
    PrintStream *print_stream;
    MonolithReturnButton returnButton;
    // The actors that show the rows on the screen
    BmpOamActor *rowActors[MONOLITH_MISSION_ROW_COUNT];
    GFLBitmap *rowBitmaps[MONOLITH_MISSION_ROW_COUNT];
    BmpOamActor *levelActors[MONOLITH_MISSION_LEVEL_COUNT];
    GFLBitmap *levelBitmaps[MONOLITH_MISSION_LEVEL_COUNT];
    // The list's scroll in 1/256 pixels, and how it moves
    s32 scroll;
    u32 dragFrames;
    s32 velocity;
    s32 keyScroll;
    u32 lastY;
    // Where the stylus touched the list, or MONOLITH_MISSION_NONE once it moved
    u32 tapY;
    BOOL rowsChanged;
    // How many keys of the cheat code were typed
    int codeProgress;
    // The level of the cursor's mission that is picked
    int level;
    u32 flags;
    u32 unk2E4;
    int cursor;
    int previousCursor;
    int previousCursor2;
    // The row picked to join, or MONOLITH_MISSION_NONE
    int selected;
    BOOL cursorChanged;
    // Set once the mission is joined
    BOOL joined;
    u32 cursorBy;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *app_menu_work;
} MonolithMissionWork;

// What a level button or a marker of the icons is made from
typedef struct {
    s16 x;
    s16 y;
    s16 sequence;
    s16 priority;
    s16 bgPriority;
    s16 palette;
} MonolithMissionIcon;

// The values of a level button's text in sMonolithMissionLevelButtons, which is a flat table of numbers: the code
// indexes it with i * 4 + n
enum {
    LEVEL_BUTTON_X,
    LEVEL_BUTTON_Y,
    LEVEL_BUTTON_PRIORITY,
    LEVEL_BUTTON_BG_PRIORITY,
    LEVEL_BUTTON_VALUES,
};

// By the highest level cleared: the highest level that can be picked, and how many level buttons are shown
typedef struct {
    s16 maxLevel;
    s16 buttonCount;
} MonolithMissionLevelRange;

static BOOL MonolithMission_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithMission_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MonolithMission_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MonolithMission_LoadFestival(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_FreeFestival(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_CreateBGs(void);
static void MonolithMission_ReleaseBGs(void);
static void MonolithMission_LoadGraphics(MonolithMissionWork *mfw, MonolithWork *work);
static void MonolithMission_FreeBarChar(MonolithMissionWork *mfw);
static void MonolithMission_CreateWindows(MonolithMissionWork *mfw, MonolithWork *work);
static void MonolithMission_FreeWindows(MonolithMissionWork *mfw);
static void MonolithMission_DrawTitle(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_ShowMessage(MonolithMissionWork *mfw, MonolithWork *work, u32 messageId);
static void MonolithMission_ShowMessageExpanded(MonolithMissionWork *mfw, MonolithWork *work, u32 messageId);
static BOOL MonolithMission_UpdateMessage(MonolithWork *work, MonolithMissionWork *mfw);
static void MonolithMission_ClearMessage(MonolithMissionWork *mfw);
static void MonolithMission_ClearUnusedRows(MonolithMissionWork *mfw);
static void MonolithMission_CreateList(MonolithScreenParam *screen, MonolithMissionWork *mfw, MonolithWork *work);
static void MonolithMission_FreeList(MonolithMissionWork *mfw);
static BOOL MonolithMission_DrawList(MonolithMissionWork *mfw, MonolithWork *work, int count);
static void MonolithMission_RedrawRow(MonolithMissionWork *mfw, MonolithWork *work, int level);
static void MonolithMission_CreateRowActors(MonolithMissionWork *mfw, MonolithWork *work);
static void MonolithMission_DeleteRowActors(MonolithMissionWork *mfw);
static void MonolithMission_CreateStartButton(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_DeleteStartButton(MonolithMissionWork *mfw);
static void MonolithMission_UpdateStartButton(MonolithWork *work, MonolithMissionWork *mfw);
static void MonolithMission_CreateReturnButton(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_DeleteReturnButton(MonolithMissionWork *mfw);
static void MonolithMission_UpdateReturnButton(MonolithMissionWork *mfw);
static void MonolithMission_CreateArrows(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_DeleteArrows(MonolithMissionWork *mfw);
static void MonolithMission_UpdateArrows(MonolithMissionWork *mfw);
static BOOL MonolithMission_Input(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static BOOL MonolithMission_SetCursor(MonolithMissionWork *mfw, int index, u32 by);
static void MonolithMission_SetRowPalette(MonolithMissionWork *mfw, int index, int palette);
static void MonolithMission_HighlightRow(MonolithMissionWork *mfw, int index);
static void MonolithMission_UnhighlightRow(MonolithMissionWork *mfw, int index);
static void MonolithMission_UnhighlightPreviousRow(MonolithMissionWork *mfw);
static void MonolithMission_UpdateCursor(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static BOOL MonolithMission_Scroll(MonolithMissionWork *mfw, s32 delta);
static void MonolithMission_MoveBG(MonolithMissionWork *mfw);
static void MonolithMission_UpdateRows(MonolithMissionWork *mfw);
static void MonolithMission_VBlank(TCB *tcb, void *data);
static int MonolithMission_GetRowAt(MonolithMissionWork *mfw, u32 y);
static void MonolithMission_InitState(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_UpdateFocus(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_CreateIcons(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_DeleteIcons(MonolithMissionWork *mfw);
static void MonolithMission_SetIconY(MonolithMissionWork *mfw, int index, int y);
static void MonolithMission_SetIconVisible(MonolithMissionWork *mfw, int index, BOOL visible);
static void MonolithMission_SetIconSequence(MonolithMissionWork *mfw, int index, int sequence);
static void MonolithMission_UpdateNewIcons(MonolithMissionWork *mfw);
static void MonolithMission_UpdateClearedIcons(MonolithMissionWork *mfw);
static void MonolithMission_CreateLevelButtons(MonolithWork *work, MonolithMissionWork *mfw);
static void MonolithMission_DeleteLevelButtons(MonolithMissionWork *mfw);
static void MonolithMission_DrawLevelButton(MonolithWork *work, MonolithMissionWork *mfw, int index);
static void MonolithMission_SetLevelButtonVisible(MonolithMissionWork *mfw, int index, BOOL visible);
static void MonolithMission_UpdateLevelButtons(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static BOOL MonolithMission_IsAvailable(MonolithScreenParam *screen, MonolithMissionWork *mfw, int index);
static void MonolithMission_LoadRecord(MonolithScreenParam *screen, MonolithMissionWork *mfw, int index, int id);
static void MonolithMission_ClearNew(MonolithScreenParam *screen, MonolithMissionWork *mfw, int id);
static void MonolithMission_MoveLevelCursor(MonolithScreenParam *screen, MonolithMissionWork *mfw, int by);
static void MonolithMission_PaintCheatRows(MonolithMissionWork *mfw);
static void MonolithMission_UpdateCheatCode(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static void MonolithMission_InitIcons(MonolithMissionWork *mfw, BOOL skip);
static void MonolithMission_ShowStartMessage(MonolithScreenParam *screen, MonolithMissionWork *mfw);
static u32 MonolithMission_GetHeldKeys(MonolithMissionWork *mfw);
static u32 MonolithMission_GetTypedKeys(MonolithMissionWork *mfw);
static void MonolithMission_Dummy(MonolithScreenParam *screen, MonolithMissionWork *mfw);

// Nothing reads these
const u16 MONOLITH_MISSION_UNUSED_FLAGS[2] = { MONOLITH_FLAG_VISITED, MONOLITH_FLAG_VISITED };

static const TouchRect sMonolithMissionTouchRects[] = {
    { 172, 188, 232, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The touch rectangles of the three levels' buttons
// clang-format off
static const TouchRect sMonolithMissionLevelRects[] = {
    { 172, 188, 128, 156 },
    { 172, 188, 164, 192 },
    // BUG: The right edge is left of the left edge, so that the third button can't be tapped
#ifdef BUGFIX
    { 172, 188, 200, 228 },
#else
    { 172, 188, 200, 128 },
#endif
    { TOUCH_RECT_END, 0, 0, 0 },
};

// clang-format on

// The cheat code: SELECT, DOWN three times, UP four times and SELECT
static const u16 sMonolithMissionCode[MONOLITH_MISSION_CODE_LENGTH] = {
    PAD_BUTTON_SELECT, PAD_KEY_DOWN, PAD_KEY_DOWN, PAD_KEY_DOWN,      PAD_KEY_UP,
    PAD_KEY_UP,        PAD_KEY_UP,   PAD_KEY_UP,   PAD_BUTTON_SELECT,
};

static const MonolithMissionLevelRange sMonolithMissionLevelRanges[5] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 2, 3 }, { 2, 3 },
};

// clang-format off
static const s16 sMonolithMissionLevelButtons[] = {
    130, 177, 48, 1,
    166, 177, 48, 1,
    202, 177, 48, 1,
    -1, -1, -1, -1,
};

// clang-format on

const GameProcFunctions MONOLITH_MISSION_SELECT_PROC_FUNCTIONS = {
    MonolithMission_Init,
    MonolithMission_Main,
    MonolithMission_Exit,
};

// The setups of MONOLITH_MISSION_BG_TEXT, _FRAME and _LIST
static const BGSetup sMonolithMissionBGSetups[3] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
};

// The buttons of the levels, then the markers of the rows
// clang-format off
static const MonolithMissionIcon sMonolithMissionIcons[MONOLITH_MISSION_ICON_COUNT + 1] = {
    { 140, 181, 16, 64, 1, 4 },
    { 176, 181, 16, 64, 1, 0 },
    { 212, 181, 16, 64, 1, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 16, 32, 15, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { 230, 32, 12, 64, 3, 0 },
    { -1, -1, -1, -1, -1, -1 },
};

// clang-format on

static BOOL MonolithMission_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithMissionWork *mfw = data;
    BOOL printing;

    switch (*state) {
    case MONOLITH_MISSION_INIT_SETUP:
        mfw = GFL_ProcInitSubsystem(proc, sizeof(MonolithMissionWork), HEAPID_MONOLITH);
        MI_CpuFill8(mfw, 0, sizeof(MonolithMissionWork));
        mfw->scroll = 8 << 8;
        mfw->selected = MONOLITH_MISSION_NONE;
        mfw->previousCursor = MONOLITH_MISSION_NONE;
        mfw->previousCursor2 = MONOLITH_MISSION_NONE;
        MonolithTool_InitPanels(screen);
        MonolithMission_LoadFestival(screen, mfw);
        MonolithMission_InitState(screen, mfw);
        MonolithMission_CreateBGs();
        MonolithMission_LoadGraphics(mfw, screen->work);
        MonolithMission_CreateWindows(mfw, screen->work);
        MonolithMission_MoveBG(mfw);
        MonolithMission_CreateReturnButton(screen, mfw);
        MonolithMission_CreateRowActors(mfw, screen->work);
        MonolithMission_CreateStartButton(screen, mfw);
        MonolithMission_CreateArrows(screen, mfw);
        MonolithMission_CreateIcons(screen, mfw);
        MonolithMission_CreateLevelButtons(screen->work, mfw);
        MonolithMission_DrawTitle(screen, mfw);
        mfw->menuResource = MonolithTool_CreateMenuResource(screen->work, MONOLITH_MISSION_BG_TEXT, HEAPID_MONOLITH);
        screen->state->focusPower = HIGH_LINK_POWER_NONE;
        mfw->vblankTask = GFL_VBlankTCBAdd(MonolithMission_VBlank, mfw, 3);
        MonolithMission_CreateList(screen, mfw, screen->work);
        MonolithMission_ClearUnusedRows(mfw);
        MonolithMission_InitIcons(mfw, FALSE);
        MonolithTool_SetTextVisible(&mfw->startButton, FALSE);
        (*state)++;
        break;
    case MONOLITH_MISSION_INIT_DRAW_LIST:
        if (MonolithMission_DrawList(mfw, screen->work, mfw->count) == TRUE) {
            MonolithMission_UpdateRows(mfw);
            mfw->rowsChanged = TRUE;
            if (GCTX_HIDIsUsingTouch() == FALSE) {
                MonolithMission_SetCursor(mfw, 1, MONOLITH_MISSION_CURSOR_DRAG);
            } else {
                MonolithMission_SetCursor(mfw, MONOLITH_MISSION_NONE, MONOLITH_MISSION_CURSOR_DRAG);
            }
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_INIT_WAIT_TITLE_PRINT:
        printing = FALSE;
        PrintWindow_Flush(&mfw->titlePrint, screen->work->printQueue);
        if (PrintWindow_IsPrinted(&mfw->titlePrint) == FALSE) {
            printing = TRUE;
        }
        if (printing == FALSE) {
            GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_BG_TEXT, TRUE);
            GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_BG_FRAME, TRUE);
            GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_BG_LIST, TRUE);
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL MonolithMission_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithMissionWork *mfw = data;
    u32 pressed;
    int hit;
    BOOL yes;
    FunfestMissionConfig mission;
    u16 picked;
    s16 level;
    u8 commNumber;

    GSYS_GetGameCommSystem(screen->param->gsys);
    MonolithTool_UpdatePanel(screen, PALFADE_BUFFER_SUB_BG);
    MonolithTool_UpdatePanel(screen, PALFADE_BUFFER_SUB_OBJ);
    MonolithMission_UpdateReturnButton(mfw);
    MonolithMission_UpdateStartButton(screen->work, mfw);
    PrintWindow_Flush(&mfw->titlePrint, screen->work->printQueue);
    if (screen->exiting == TRUE && *state == MONOLITH_MISSION_SEQUENCE_INPUT) {
        return TRUE;
    }
    switch (*state) {
    case MONOLITH_MISSION_SEQUENCE_START:
        *state = MONOLITH_MISSION_SEQUENCE_SHOW_HELP;
        break;
    case MONOLITH_MISSION_SEQUENCE_SHOW_HELP:
        MonolithMission_ShowMessage(mfw, screen->work, 45);
        (*state)++;
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_HELP:
        if (MonolithMission_UpdateMessage(screen->work, mfw) == TRUE &&
            (GFL_HIDIsTouchPressed() || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)))) {
            MonolithMission_ClearMessage(mfw);
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            if (GFL_HIDIsTouchPressed() == FALSE) {
                MonolithMission_SetCursor(mfw, 1, MONOLITH_MISSION_CURSOR_DRAG);
            } else {
                MonolithMission_SetCursor(mfw, MONOLITH_MISSION_NONE, MONOLITH_MISSION_CURSOR_DRAG);
            }
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_RELEASE:
        if (!GFL_HIDIsTouchHeld() && !(MonolithMission_GetHeldKeys(mfw) & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            *state = MONOLITH_MISSION_SEQUENCE_INPUT;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_INPUT:
        pressed = GCTX_HIDGetPressedKeys();
        hit = GFL_HIDGetTouchPressedRect(sMonolithMissionTouchRects);
        if (hit == MONOLITH_MISSION_TOUCH_RETURN || (pressed & PAD_BUTTON_B)) {
            MonolithTool_PressReturnButton(&mfw->returnButton);
            if (hit == MONOLITH_MISSION_TOUCH_RETURN) {
                GCTX_HIDSetUsingTouch(TRUE);
            } else {
                GCTX_HIDSetUsingTouch(FALSE);
            }
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *state = MONOLITH_MISSION_SEQUENCE_RETURN;
            break;
        }
        MonolithMission_Input(screen, mfw);
        MonolithMission_UnhighlightPreviousRow(mfw);
        if (MonolithMission_Scroll(mfw, mfw->velocity + mfw->keyScroll) == TRUE) {
            MonolithMission_MoveBG(mfw);
            MonolithMission_UpdateRows(mfw);
            mfw->rowsChanged = TRUE;
            MonolithMission_UpdateNewIcons(mfw);
            MonolithMission_UpdateClearedIcons(mfw);
        }
        MonolithMission_UpdateCursor(screen, mfw);
        if (mfw->cursor == MONOLITH_MISSION_NONE) {
            screen->state->focusPower = HIGH_LINK_POWER_NONE;
            MonolithTool_SetTextVisible(&mfw->startButton, FALSE);
            mfw->flags |= MONOLITH_MISSION_FLAG_NO_CURSOR;
        } else {
            screen->state->focusPower = mfw->ids[mfw->cursor];
            MonolithTool_SetTextVisible(&mfw->startButton, TRUE);
            mfw->flags &= ~MONOLITH_MISSION_FLAG_NO_CURSOR;
        }
        MonolithMission_UpdateLevelButtons(screen, mfw);
        MonolithMission_UpdateFocus(screen, mfw);
        MonolithMission_UpdateCheatCode(screen, mfw);
        MonolithMission_Dummy(screen, mfw);
        if (mfw->selected != MONOLITH_MISSION_NONE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            *state = MONOLITH_MISSION_SEQUENCE_ASK;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_ASK:
        if (MonolithTool_GetPanelMode(screen, PALFADE_BUFFER_SUB_BG) != PANEL_MODE_FLASH &&
            MonolithTool_GetPanelMode(screen, PALFADE_BUFFER_SUB_OBJ) != PANEL_MODE_FLASH) {
            MonolithMission_ShowStartMessage(screen, mfw);
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_ASK:
        if (MonolithMission_UpdateMessage(screen->work, mfw) == TRUE) {
            GFL_ASSERT(mfw->app_menu_work == NULL);
            mfw->app_menu_work = MonolithTool_CreateYesNoMenu(screen->work, mfw->menuResource, HEAPID_MONOLITH);
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_YES_NUMBER:
        if (MonolithTool_UpdateYesNoMenu(screen->work, 4, mfw->app_menu_work, &yes) == TRUE) {
            MonolithTool_FreeYesNoMenu(mfw->app_menu_work);
            mfw->app_menu_work = NULL;
            MonolithMission_ClearMessage(mfw);
            if (yes == TRUE) {
                *state = MONOLITH_MISSION_SEQUENCE_JOIN;
            } else {
                mfw->selected = MONOLITH_MISSION_NONE;
                MonolithTool_SetPanelPulse(screen, TRUE, PALFADE_BUFFER_SUB_BG);
                MonolithTool_SetTextCursor(screen, &mfw->startButton, 1, MONOLITH_TEXT_CURSOR_NONE,
                                           PALFADE_BUFFER_SUB_OBJ);
                *state = MONOLITH_MISSION_SEQUENCE_INPUT;
            }
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_JOIN:
        if (MonolithTool_GetPanelMode(screen, PALFADE_BUFFER_SUB_BG) != PANEL_MODE_FLASH &&
            MonolithTool_GetPanelMode(screen, PALFADE_BUFFER_SUB_OBJ) != PANEL_MODE_FLASH) {
            MonolithMission_ShowMessageExpanded(mfw, screen->work, 48);
            mfw->joined = TRUE;
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_JOINED:
        if (MonolithMission_UpdateMessage(screen->work, mfw) == TRUE) {
            mfw->timer = 60;
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_TIME:
        if (mfw->timer != 0) {
            mfw->timer--;
        }
        if (mfw->timer == 0 || GFL_HIDIsTouchPressed() || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            MonolithMission_ClearMessage(mfw);
            GameCommSystem_LogMissionJoined(GSYS_GetGameCommSystem(screen->param->gsys));
            MonolithTool_SetPanelPulse(screen, TRUE, PALFADE_BUFFER_SUB_BG);
            MonolithTool_SetTextCursor(screen, &mfw->startButton, 1, MONOLITH_TEXT_CURSOR_NONE, PALFADE_BUFFER_SUB_OBJ);
            if (GFL_HIDIsTouchPressed()) {
                *state = MONOLITH_MISSION_SEQUENCE_WAIT_TOUCH_RELEASE;
            } else {
                *state = MONOLITH_MISSION_SEQUENCE_RETURN;
            }
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_TOUCH_RELEASE:
        if (!GFL_HIDIsTouchHeld()) {
            *state = MONOLITH_MISSION_SEQUENCE_RETURN;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_RETURN:
        if (MonolithTool_GetPanelMode(screen, PALFADE_BUFFER_SUB_BG) != PANEL_MODE_FLASH &&
            MonolithTool_GetPanelMode(screen, PALFADE_BUFFER_SUB_OBJ) != PANEL_MODE_FLASH &&
            !MonolithTool_IsReturnButtonBlinking(&mfw->returnButton)) {
            picked = mfw->ids[mfw->selected];
            mfw->selected = MONOLITH_MISSION_NONE;
            if (mfw->joined) {
                commNumber = GameCommSystem_BootCheck(mfw->comm);
                level = mfw->level;
                if (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT) {
                    level = MONOLITH_MISSION_LEVEL_CHEAT;
                }
                FestivalText_LoadMission(mfw->funfestText, picked, level, &mission);
                LinkFestival_StartMission(mfw->festival, &mission, 0);
                if (commNumber == GAME_COMM_NO_BEACON_SEARCH) {
                    *state = MONOLITH_MISSION_SEQUENCE_END;
                } else if (commNumber == GAME_COMM_NO_NULL) {
                    *state = MONOLITH_MISSION_SEQUENCE_BOOT_COMM;
                } else {
                    GameCommSystem_ExitRequest(mfw->comm);
                    *state = MONOLITH_MISSION_SEQUENCE_WAIT_DISCONNECT;
                }
            } else {
                *state = MONOLITH_MISSION_SEQUENCE_END;
            }
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_WAIT_DISCONNECT:
        if (GameCommSystem_BootCheck(mfw->comm) == GAME_COMM_NO_NULL) {
            if (GFL_NetErrorCheck() == FALSE) {
                GameCommSystem_ClearCounter(mfw->comm);
            }
            (*state)++;
        }
        break;
    case MONOLITH_MISSION_SEQUENCE_BOOT_COMM:
        GSYS_TryBootGameComm(screen->param->gsys);
        (*state)++;
        break;
    case MONOLITH_MISSION_SEQUENCE_END:
        if (mfw->joined) {
            screen->next = MONOLITH_SCREEN_EXIT;
        } else {
            screen->next = MONOLITH_SCREEN_MENU;
            screen->state->menuCursor = MONOLITH_MENU_MISSION;
        }
        return TRUE;
    }
    MonolithMission_UpdateArrows(mfw);
    return FALSE;
}

static BOOL MonolithMission_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MonolithScreenParam *screen = param;
    MonolithMissionWork *mfw = data;

    if (PrintQueue_IsEmpty(screen->work->printQueue) == FALSE) {
        return FALSE;
    }
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_BG3);
    GFL_TCBRemove(mfw->vblankTask);
    if (mfw->print_stream != NULL) {
        PrintStream_Delete(mfw->print_stream);
    }
    if (mfw->messageString != NULL) {
        GFL_StringBufFree(mfw->messageString);
    }
    MonolithMission_FreeList(mfw);
    if (mfw->app_menu_work != NULL) {
        MonolithTool_FreeYesNoMenu(mfw->app_menu_work);
    }
    MonolithTool_FreeMenuResource(mfw->menuResource);
    MonolithMission_DeleteStartButton(mfw);
    MonolithMission_DeleteRowActors(mfw);
    MonolithMission_DeleteReturnButton(mfw);
    MonolithMission_DeleteArrows(mfw);
    MonolithMission_DeleteIcons(mfw);
    MonolithMission_DeleteLevelButtons(mfw);
    MonolithMission_FreeBarChar(mfw);
    MonolithMission_FreeWindows(mfw);
    MonolithMission_ReleaseBGs();
    GFL_FontFree(mfw->font);
    GFL_HeapFree(mfw->missions);
    MonolithMission_FreeFestival(screen, mfw);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static void MonolithMission_LoadFestival(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    mfw->gameData = GSYS_GetGameData(screen->param->gsys);
    mfw->comm = GSYS_GetGameCommSystem(screen->param->gsys);
    mfw->festival = GSYS_GetLinkFestival(screen->param->gsys);
    mfw->funfestText = getTextFileForFunfestMissions(HEAPID_MONOLITH);
}

static void MonolithMission_FreeFestival(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    FestivalText_Free(mfw->funfestText);
}

static void MonolithMission_CreateBGs(void) {
    GFL_BGSystemCreateBG(MONOLITH_MISSION_BG_TEXT, &sMonolithMissionBGSetups[0], BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_MISSION_BG_FRAME, &sMonolithMissionBGSetups[1], BGMODE_TEXT);
    GFL_BGSystemCreateBG(MONOLITH_MISSION_BG_LIST, &sMonolithMissionBGSetups[2], BGMODE_TEXT);
    GFL_BGSystemFillScriptArea(MONOLITH_MISSION_BG_TEXT, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_MISSION_BG_FRAME, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillScriptArea(MONOLITH_MISSION_BG_LIST, 0, 0, 0, 32, 32, 17);
}

static void MonolithMission_ReleaseBGs(void) {
    GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_BG_TEXT, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_BG_FRAME, FALSE);
    GFL_BGSystemSetBGEnabled(MONOLITH_MISSION_BG_LIST, FALSE);
    GFL_BGSystemReleaseBG(MONOLITH_MISSION_BG_TEXT);
    GFL_BGSystemReleaseBG(MONOLITH_MISSION_BG_FRAME);
    GFL_BGSystemReleaseBG(MONOLITH_MISSION_BG_LIST);
}

static void MonolithMission_LoadGraphics(MonolithMissionWork *mfw, MonolithWork *work) {
    ArcTool *menuArc;

    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 7, MONOLITH_MISSION_BG_LIST, 0, 0, TRUE, HEAPID_MONOLITH);
    GFL_BGSystemLoadArcNCGRStatic(work->arc, 16, MONOLITH_MISSION_BG_FRAME, 0, 0, TRUE, HEAPID_MONOLITH);
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 9, MONOLITH_MISSION_BG_FRAME, 0, 0, TRUE, HEAPID_MONOLITH);
    menuArc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_MONOLITH);
    mfw->barChar = GFL_BGSystemAllocChar(MONOLITH_MISSION_BG_FRAME, 0x80, TRUE);
    GFL_BGSystemLoadArcNCGRStatic(menuArc, 28, MONOLITH_MISSION_BG_FRAME, mfw->barChar, 0x80, FALSE, HEAPID_MONOLITH);
    AppMenuCommon_LoadBarScreen(menuArc, MONOLITH_MISSION_BG_FRAME, HEAPID_MONOLITH, mfw->barChar, 12);
    GFL_ArcToolFree(menuArc);
    GFL_BGSystemLoadScript(MONOLITH_MISSION_BG_FRAME);
    GFL_BGSystemLoadScript(MONOLITH_MISSION_BG_LIST);
}

static void MonolithMission_FreeBarChar(MonolithMissionWork *mfw) {
    GFL_BGSystemFreeCharMemory(MONOLITH_MISSION_BG_FRAME, mfw->barChar, 0x80);
}

static void MonolithMission_CreateWindows(MonolithMissionWork *mfw, MonolithWork *work) {
    LoadSystemMessageBoxBGChar(MONOLITH_MISSION_BG_TEXT, 1, 0, HEAPID_MONOLITH);
    PaletteFade_LoadNCLREx(work->fade, ARCID_WINFRAME, GetSystemMessageBoxPaletteDataID(0), HEAPID_MONOLITH,
                           PALFADE_BUFFER_SUB_BG, 0x20, 11 * 0x10, 0);
    mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE] =
        BmpWindow_CreateDynamic(MONOLITH_MISSION_BG_TEXT, 1, 19, 30, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE]), 0xff);
    mfw->windows[MONOLITH_MISSION_WINDOW_TITLE] =
        BmpWindow_CreateDynamic(MONOLITH_MISSION_BG_TEXT, 0, 0, 32, 3, 13, TRUE);
    BmpWindow_FlushMap(mfw->windows[MONOLITH_MISSION_WINDOW_TITLE]);
    GFL_BGSystemLoadScript(MONOLITH_MISSION_BG_TEXT);
    PrintWindow_Init(&mfw->titlePrint, mfw->windows[MONOLITH_MISSION_WINDOW_TITLE]);
}

static void MonolithMission_FreeWindows(MonolithMissionWork *mfw) {
    int i;

    for (i = 0; i < 2; i++) {
        BmpWindow_Free(mfw->windows[i]);
    }
}

static void MonolithMission_DrawTitle(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(screen->work->messageMonolith, 44);
    MonolithWork *work = screen->work;

    PrintWindow_PrintNoColor(&mfw->titlePrint, work->printQueue, 24, 4, str, work->font);
    GFL_StringBufFree(str);
}

static void MonolithMission_ShowMessage(MonolithMissionWork *mfw, MonolithWork *work, u32 messageId) {
    GFL_ASSERT(mfw->print_stream == NULL);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    mfw->messageString = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, messageId);
    mfw->print_stream =
        PrintStream_Create(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE], 0, 0, mfw->messageString, work->font,
                           TextSpeed_GetCurrentWait(), work->tcbManager, 10, HEAPID_MONOLITH, 15);
    BmpWindow_FlushMap(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE]);
    BmpWindow_DrawFrame(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE], TRUE, 1, 11);
}

static void MonolithMission_ShowMessageExpanded(MonolithMissionWork *mfw, MonolithWork *work, u32 messageId) {
    StringBuf *str;

    GFL_ASSERT(mfw->print_stream == NULL);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    str = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, messageId);
    mfw->messageString = GFL_StringBufCreate(256, HEAPID_MONOLITH);
    GFL_WordSetFormatStringBuffer(work->wordSet, mfw->messageString, str);
    GFL_StringBufFree(str);
    mfw->print_stream =
        PrintStream_Create(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE], 0, 0, mfw->messageString, work->font,
                           TextSpeed_GetCurrentWait(), work->tcbManager, 10, HEAPID_MONOLITH, 15);
    BmpWindow_FlushMap(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE]);
    BmpWindow_DrawFrame(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE], TRUE, 1, 11);
}

static BOOL MonolithMission_UpdateMessage(MonolithWork *work, MonolithMissionWork *mfw) {
    return AppPrintSystemCommon_Update(&work->printSystem, mfw->print_stream);
}

static void MonolithMission_ClearMessage(MonolithMissionWork *mfw) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE]);

    GFL_ASSERT(mfw->print_stream != NULL);
    PrintStream_Delete(mfw->print_stream);
    mfw->print_stream = NULL;
    GFL_StringBufFree(mfw->messageString);
    mfw->messageString = NULL;
    BmpWindow_ClearFrame(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE], FALSE);
    GFL_BitmapFill(bitmap, 0xff);
    BmpWindow_FlushChar(mfw->windows[MONOLITH_MISSION_WINDOW_MESSAGE]);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
}

// Clears the list's background below its last row, when the list is shorter than the screen
static void MonolithMission_ClearUnusedRows(MonolithMissionWork *mfw) {
    int y;

    if (mfw->count - 2 < MONOLITH_MISSION_ROW_COUNT) {
        y = (mfw->count - 1) * MONOLITH_MISSION_ROW_HEIGHT / 8;
        GFL_BGSystemFillScriptArea(MONOLITH_MISSION_BG_LIST, 0, 0, y, 32, 32 - y, 17);
        GFL_BGSystemLoadScript(MONOLITH_MISSION_BG_LIST);
    }
}

// Lists the missions that can be joined, with an empty row at each end
static void MonolithMission_CreateList(MonolithScreenParam *screen, MonolithMissionWork *mfw, MonolithWork *work) {
    int i;
    int count = 0;

    GSYS_GetGameData(screen->param->gsys);
    MonolithTool_GetLevels(screen);
    mfw->ids[count] = 0;
    mfw->listBitmaps[count] = GFL_BitmapCreate(23, 2, 0x20, HEAPID_MONOLITH);
    count++;
    for (i = 0; i < FUNFEST_MISSION_COUNT; i++) {
        if (MonolithMission_IsAvailable(screen, mfw, i) == TRUE) {
            MonolithMission_LoadRecord(screen, mfw, count, i);
            mfw->ids[count] = i;
            mfw->listBitmaps[count] = GFL_BitmapCreate(23, 2, 0x20, HEAPID_MONOLITH);
            count++;
        }
    }
    mfw->ids[count] = 0;
    mfw->listBitmaps[count] = GFL_BitmapCreate(23, 2, 0x20, HEAPID_MONOLITH);
    mfw->count = count + 1;
}

static void MonolithMission_FreeList(MonolithMissionWork *mfw) {
    int i;

    for (i = 0; i < mfw->count; i++) {
        GFL_BitmapFree(mfw->listBitmaps[i]);
    }
}

// Draws the names of the list into their bitmaps, at most 100 rows a frame; returns whether all are drawn
static BOOL MonolithMission_DrawList(MonolithMissionWork *mfw, MonolithWork *work, int count) {
    int drawn = 0;
    StringBuf *str = GFL_StringBufCreate(37, HEAPID_MONOLITH);
    FunfestMissionConfig mission;
    int i;

    for (i = mfw->drawnCount; i < mfw->count; i++) {
        if (i >= 1 && i < mfw->count - 1) {
            FestivalText_LoadMission(mfw->funfestText, mfw->ids[i], 0, &mission);
            FunfestMission_GetMessage(mfw->funfestText, str, &mission, MONOLITH_MISSION_TEXT_HEAP);
            GFL_TextRendererDrawToBitmapEx(mfw->listBitmaps[i], 0, 0, str, work->font, MONOLITH_MISSION_TEXT_COLOR);
        }
        if (++drawn >= 100) {
            break;
        }
    }
    GFL_StringBufFree(str);
    mfw->drawnCount = i;
    if (mfw->drawnCount >= count) {
        return TRUE;
    }
    return FALSE;
}

// Draws the cursor's row again, with its mission at a level
static void MonolithMission_RedrawRow(MonolithMissionWork *mfw, MonolithWork *work, int level) {
    StringBuf *str;
    FunfestMissionConfig mission;

    GFL_BitmapFill(mfw->listBitmaps[mfw->cursor], 0);
    str = GFL_StringBufCreate(37, HEAPID_MONOLITH);
    FestivalText_LoadMission(mfw->funfestText, mfw->ids[mfw->cursor], level, &mission);
    FunfestMission_GetMessage(mfw->funfestText, str, &mission, MONOLITH_MISSION_TEXT_HEAP);
    GFL_TextRendererDrawToBitmapEx(mfw->listBitmaps[mfw->cursor], 0, 0, str, work->font, MONOLITH_MISSION_TEXT_COLOR);
    GFL_StringBufFree(str);
    MonolithMission_UpdateRows(mfw);
    mfw->rowsChanged = TRUE;
}

static void MonolithMission_CreateRowActors(MonolithMissionWork *mfw, MonolithWork *work) {
    BmpOamActorSetup setup = { NULL, 32, 0, work->actorResource[1].fontPalette, 0, 10, 3, 1, CELL_ACTOR_VRAM_SUB };
    int i;

    for (i = 0; i < MONOLITH_MISSION_ROW_COUNT; i++) {
        mfw->rowBitmaps[i] = GFL_BitmapCreate(23, 2, 0x20, HEAPID_MONOLITH);
        setup.bitmap = mfw->rowBitmaps[i];
        mfw->rowActors[i] = BmpOam_ActorAdd(work->bmpOam, &setup);
    }
}

static void MonolithMission_DeleteRowActors(MonolithMissionWork *mfw) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_ROW_COUNT; i++) {
        BmpOam_ActorDel(mfw->rowActors[i]);
        GFL_BitmapFree(mfw->rowBitmaps[i]);
    }
}

static void MonolithMission_CreateStartButton(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    MonolithTool_CreateText(screen->work, &mfw->startButton, 1, MONOLITH_TEXT_NARROW, 64, 180, 46, NULL);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        MonolithTool_SetTextVisible(&mfw->startButton, FALSE);
    }
}

static void MonolithMission_DeleteStartButton(MonolithMissionWork *mfw) {
    MonolithTool_DeleteText(&mfw->startButton);
}

static void MonolithMission_UpdateStartButton(MonolithWork *work, MonolithMissionWork *mfw) {
    MonolithTool_UpdateText(work, &mfw->startButton);
}

static void MonolithMission_CreateReturnButton(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    MonolithTool_CreateReturnButton(screen->work, &mfw->returnButton);
}

static void MonolithMission_DeleteReturnButton(MonolithMissionWork *mfw) {
    MonolithTool_DeleteReturnButton(&mfw->returnButton);
}

static void MonolithMission_UpdateReturnButton(MonolithMissionWork *mfw) {
    MonolithTool_UpdateReturnButton(&mfw->returnButton);
}

static void MonolithMission_CreateArrows(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    mfw->arrowUp = MonolithTool_CreateActor(screen->work, 128, 28, 9);
    mfw->arrowDown = MonolithTool_CreateActor(screen->work, 128, 164, 10);
    CellActor_SetVisible(mfw->arrowUp, FALSE);
    CellActor_SetVisible(mfw->arrowDown, FALSE);
}

static void MonolithMission_DeleteArrows(MonolithMissionWork *mfw) {
    MonolithTool_DeleteActor(mfw->arrowUp);
    MonolithTool_DeleteActor(mfw->arrowDown);
}

// Shows the arrows where the list goes on
static void MonolithMission_UpdateArrows(MonolithMissionWork *mfw) {
    if (mfw->scroll <= (8 << 8)) {
        CellActor_SetVisible(mfw->arrowUp, FALSE);
    } else {
        CellActor_SetVisible(mfw->arrowUp, TRUE);
    }
    if ((mfw->scroll >> 8) >= mfw->count * MONOLITH_MISSION_ROW_HEIGHT - 200) {
        CellActor_SetVisible(mfw->arrowDown, FALSE);
    } else {
        CellActor_SetVisible(mfw->arrowDown, TRUE);
    }
    MonolithTool_UpdateActor(mfw->arrowUp);
    MonolithTool_UpdateActor(mfw->arrowDown);
}

// Moves the cursor with the keys, or scrolls the list with the stylus and picks the row tapped; returns whether a
// row was picked
static BOOL MonolithMission_Input(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    u32 x;
    u32 y;
    BOOL picked = FALSE;
    int index = MONOLITH_MISSION_NONE;
    BOOL touching;
    int row;
    int rem;
    int diff;

    mfw->keyScroll = 0;
    touching = GFL_HIDGetTouchHeldPoint(&x, &y);
    if (mfw->dragFrames == 0 && (x < 24 || x > 224)) {
        touching = FALSE;
    }
    if (MonolithMission_GetHeldKeys(mfw) &
        (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_RIGHT | PAD_KEY_LEFT | PAD_KEY_UP | PAD_KEY_DOWN)) {
        row = ((mfw->scroll >> 8) + 24) / MONOLITH_MISSION_ROW_HEIGHT;
        rem = ((mfw->scroll >> 8) + 24) % MONOLITH_MISSION_ROW_HEIGHT;
        mfw->velocity = 0;
        mfw->dragFrames = 0;
        if (mfw->cursor == MONOLITH_MISSION_NONE) {
            if (rem != 0) {
                row++;
            }
            if (row < 1) {
                row = 1;
            }
            if (row >= mfw->count - 2) {
                MonolithMission_SetCursor(mfw, mfw->count - 2, MONOLITH_MISSION_CURSOR_KEYS);
            } else {
                MonolithMission_SetCursor(mfw, row, MONOLITH_MISSION_CURSOR_KEYS);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return FALSE;
        }
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            MonolithMission_SetCursor(mfw, mfw->cursor, MONOLITH_MISSION_CURSOR_KEYS);
            GCTX_HIDSetUsingTouch(FALSE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return TRUE;
        }
        touching = FALSE;
        if (MonolithMission_GetTypedKeys(mfw) & PAD_KEY_UP) {
            if (rem != 0) {
                row++;
            }
            if (MonolithMission_SetCursor(mfw, mfw->cursor - 1, MONOLITH_MISSION_CURSOR_KEYS) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            if (mfw->cursor < row) {
                mfw->keyScroll = -(32 << 8);
            }
            MonolithMission_MoveLevelCursor(screen, mfw, MONOLITH_MISSION_LEVEL_CLAMP);
            return FALSE;
        }
        if (MonolithMission_GetTypedKeys(mfw) & PAD_KEY_DOWN) {
            row = ((mfw->scroll >> 8) + 168) / MONOLITH_MISSION_ROW_HEIGHT;
            if (MonolithMission_SetCursor(mfw, mfw->cursor + 1, MONOLITH_MISSION_CURSOR_KEYS) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            if (mfw->cursor >= row) {
                mfw->keyScroll = 32 << 8;
            }
            MonolithMission_MoveLevelCursor(screen, mfw, MONOLITH_MISSION_LEVEL_CLAMP);
            return FALSE;
        }
        if (MonolithMission_GetTypedKeys(mfw) & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) {
            MonolithMission_MoveLevelCursor(screen, mfw, MONOLITH_MISSION_LEVEL_KEYS);
            return touching;
        }
    }
    if (mfw->dragFrames == 0) {
        if (touching == TRUE) {
            if (y > 24 && y < 168) {
                if (MonolithMission_GetRowAt(mfw, y) != MONOLITH_MISSION_NONE) {
                    mfw->dragFrames = 1;
                    mfw->lastY = y;
                    mfw->tapY = y;
                    MonolithMission_SetCursor(mfw, MONOLITH_MISSION_NONE, MONOLITH_MISSION_CURSOR_DRAG);
                }
            } else if (GFL_HIDIsTouchPressed() == TRUE && mfw->cursor != MONOLITH_MISSION_NONE && x >= 16 && x <= 112 &&
                       y >= 172 && y <= 188) {
                picked = TRUE;
                index = mfw->cursor;
                GCTX_HIDSetUsingTouch(TRUE);
            } else {
                MonolithMission_MoveLevelCursor(screen, mfw, MONOLITH_MISSION_LEVEL_TOUCH);
            }
        } else if (mfw->velocity != 0) {
            if (mfw->velocity > 0) {
                mfw->velocity -= 0xc0;
                if (mfw->velocity < 0) {
                    mfw->velocity = 0;
                }
            } else {
                mfw->velocity += 0xc0;
                if (mfw->velocity > 0) {
                    mfw->velocity = 0;
                }
            }
        }
    } else if (touching == FALSE) {
        mfw->dragFrames = 0;
        if (mfw->tapY != MONOLITH_MISSION_NONE) {
            diff = mfw->lastY - mfw->tapY;
            if (diff < 0) {
                diff = -diff;
            }
            if (diff < 4) {
                row = MonolithMission_GetRowAt(mfw, mfw->lastY);
                if (row != MONOLITH_MISSION_NONE) {
                    picked = TRUE;
                    index = row;
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                }
            }
        }
    } else {
        mfw->velocity = (mfw->lastY - y) << 8;
        mfw->lastY = y;
        mfw->dragFrames++;
        if (mfw->tapY != MONOLITH_MISSION_NONE) {
            diff = y - mfw->tapY;
            if (diff < 0) {
                diff = -diff;
            }
            if (diff > 4) {
                mfw->tapY = MONOLITH_MISSION_NONE;
            }
        }
    }
    if (picked == TRUE) {
        mfw->velocity = 0;
        MonolithMission_SetCursor(mfw, index, MONOLITH_MISSION_CURSOR_TAP);
        MonolithMission_MoveLevelCursor(screen, mfw, MONOLITH_MISSION_LEVEL_CLAMP);
    }
    return picked;
}

// Moves the cursor to a row of a mission, or hides it; returns whether it moved
static BOOL MonolithMission_SetCursor(MonolithMissionWork *mfw, int index, u32 by) {
    if (index != MONOLITH_MISSION_NONE && (index >= mfw->count - 1 || index < 1)) {
        return FALSE;
    }
    mfw->previousCursor = mfw->cursor;
    mfw->previousCursor2 = mfw->cursor;
    mfw->cursor = index;
    mfw->cursorChanged = TRUE;
    mfw->cursorBy = by;
    return TRUE;
}

// Sets the palette of a row's background, if the row is on the screen
static void MonolithMission_SetRowPalette(MonolithMissionWork *mfw, int index, int palette) {
    int scroll;
    int top;
    int rel;
    int mod32;
    int mod64;

    if (index != MONOLITH_MISSION_NONE) {
        scroll = mfw->scroll >> 8;
        top = scroll / MONOLITH_MISSION_ROW_HEIGHT;
        mod32 = scroll % 32;
        mod64 = scroll % 64;
        rel = index - top;
        if (rel >= 0 && rel < top + MONOLITH_MISSION_ROW_COUNT) {
            GFL_BGSystemSetScriptPaletteNumber(MONOLITH_MISSION_BG_LIST, 3,
                                               (rel * MONOLITH_MISSION_ROW_HEIGHT + mod64 - mod32) % 256 / 8, 25, 4,
                                               palette);
        }
    }
}

static void MonolithMission_HighlightRow(MonolithMissionWork *mfw, int index) {
    MonolithMission_SetRowPalette(mfw, index, 3);
}

// The rows are palette 5 once the cheat code is entered
static void MonolithMission_UnhighlightRow(MonolithMissionWork *mfw, int index) {
    if (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT) {
        MonolithMission_SetRowPalette(mfw, index, 5);
    } else {
        MonolithMission_SetRowPalette(mfw, index, 0);
    }
}

static void MonolithMission_UnhighlightPreviousRow(MonolithMissionWork *mfw) {
    if (mfw->cursorChanged == TRUE) {
        MonolithMission_UnhighlightRow(mfw, mfw->previousCursor);
    }
}

// Shows the cursor's row, and picks it when it is chosen a second time
static void MonolithMission_UpdateCursor(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    if (mfw->cursorChanged == TRUE) {
        MonolithMission_HighlightRow(mfw, mfw->cursor);
        if (mfw->cursor == MONOLITH_MISSION_NONE) {
            MonolithTool_SetPanelPulse(screen, FALSE, PALFADE_BUFFER_SUB_BG);
        } else if ((mfw->cursorBy == MONOLITH_MISSION_CURSOR_TAP && mfw->cursor == mfw->previousCursor2) ||
                   (mfw->cursorBy == MONOLITH_MISSION_CURSOR_KEYS && mfw->cursor == mfw->previousCursor)) {
            mfw->selected = mfw->cursor;
            if (mfw->cursorBy == MONOLITH_MISSION_CURSOR_KEYS) {
                MonolithTool_FlashPanel(screen, PALFADE_BUFFER_SUB_BG);
            } else {
                MonolithTool_SetTextPicked(screen, &mfw->startButton, 1, 0, PALFADE_BUFFER_SUB_OBJ);
            }
        } else {
            MonolithTool_SetPanelPulse(screen, TRUE, PALFADE_BUFFER_SUB_BG);
        }
        GFL_BGSystemQueueScriptLoad(MONOLITH_MISSION_BG_LIST);
        mfw->cursorChanged = FALSE;
    }
}

// Scrolls the list, between its top and its bottom; returns whether it moved a pixel
static BOOL MonolithMission_Scroll(MonolithMissionWork *mfw, s32 delta) {
    s32 old = mfw->scroll;
    int height = mfw->count * MONOLITH_MISSION_ROW_HEIGHT - 8;

    if (height <= 192) {
        return FALSE;
    }
    mfw->scroll = old + delta;
    if (mfw->scroll < (8 << 8)) {
        mfw->scroll = 8 << 8;
    } else if (mfw->scroll > (height - 192) << 8) {
        mfw->scroll = (height - 192) << 8;
    }
    if ((mfw->scroll >> 8) != (old >> 8)) {
        return TRUE;
    }
    return FALSE;
}

static void MonolithMission_MoveBG(MonolithMissionWork *mfw) {
    GFL_BGSystemMoveBGRequest(MONOLITH_MISSION_BG_LIST, BG_MOVE_SET_Y, (mfw->scroll >> 8) % 64);
}

// Puts the bitmaps of the rows on the screen into the row actors, and moves them and their icons with the scroll
static void MonolithMission_UpdateRows(MonolithMissionWork *mfw) {
    int scroll = mfw->scroll >> 8;
    int y = 8 - scroll % MONOLITH_MISSION_ROW_HEIGHT;
    int first = scroll / MONOLITH_MISSION_ROW_HEIGHT;
    int i;

    for (i = 0; i < MONOLITH_MISSION_ROW_COUNT; i++) {
        // The row's position is written out here and taken from y for the icons: the original adds the two anew
        // for each call, which MWCC does only when the first sum is not the one the later calls use
        BmpOam_ActorSetPosition(mfw->rowActors[i], 32,
                                i * MONOLITH_MISSION_ROW_HEIGHT + (8 - scroll % MONOLITH_MISSION_ROW_HEIGHT));
        if (mfw->listBitmaps[first + i] != NULL) {
            GFL_BitmapCopy(mfw->listBitmaps[first + i], mfw->rowBitmaps[i]);
        }
        MonolithMission_SetIconY(mfw, MONOLITH_MISSION_ICON_NEW + i, i * MONOLITH_MISSION_ROW_HEIGHT + y);
        MonolithMission_SetIconY(mfw, MONOLITH_MISSION_ICON_CLEARED + i, i * MONOLITH_MISSION_ROW_HEIGHT + y);
    }
}

static void MonolithMission_VBlank(TCB *tcb, void *data) {
    MonolithMissionWork *mfw = data;
    int i;

    if (mfw->rowsChanged == TRUE) {
        for (i = 0; i < MONOLITH_MISSION_ROW_COUNT; i++) {
            BmpOam_ActorBmpTrans(mfw->rowActors[i]);
        }
        mfw->rowsChanged = FALSE;
    }
}

static int MonolithMission_GetRowAt(MonolithMissionWork *mfw, u32 y) {
    int row = ((mfw->scroll >> 8) + y) / MONOLITH_MISSION_ROW_HEIGHT;

    if (row >= mfw->count - 1) {
        row = MONOLITH_MISSION_NONE;
    }
    return row;
}

static void MonolithMission_InitState(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    EventWork *eventWork = GameData_GetEventWork(GSYS_GetGameData(screen->param->gsys));
    int i;

    mfw->flags = 0;
    mfw->level = 0;
    mfw->codeProgress = 0;
    for (i = 0; i < MONOLITH_MISSION_LIST_MAX; i++) {
        mfw->records[i].clearedLevel = MONOLITH_MISSION_CLEAR_NONE;
        mfw->records[i].flags = 0;
    }
    mfw->font = GFL_FontCreate(23, 3, 0, FALSE, HEAPID_MONOLITH);
    mfw->missions = FestivalText_LoadAllMissions(mfw->funfestText, HEAPID_MONOLITH);
    mfw->flags |= MONOLITH_MISSION_FLAG_FIRST_VISIT;
    if (EventWork_FlagGet(eventWork, MONOLITH_FLAG_VISITED) == TRUE) {
        mfw->flags &= ~MONOLITH_MISSION_FLAG_FIRST_VISIT;
    }
}

// Tells the top screen which mission and level the cursor is on
static void MonolithMission_UpdateFocus(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    if (mfw->cursor == MONOLITH_MISSION_NONE) {
        screen->state->missionIndex = MONOLITH_MISSION_INFO_NONE;
        screen->state->missionLevel = 0;
    } else {
        screen->state->missionIndex = mfw->ids[mfw->cursor];
        if (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT) {
            screen->state->missionLevel = MONOLITH_MISSION_LEVEL_CHEAT;
        } else {
            screen->state->missionLevel = mfw->level;
        }
    }
}

static void MonolithMission_CreateIcons(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_ICON_COUNT; i++) {
        const MonolithMissionIcon *icon = &sMonolithMissionIcons[i];
        CellActorSetup setup;

        setup.x = sMonolithMissionIcons[i].x;
        setup.y = icon->y;
        setup.sequence = icon->sequence;
        setup.priority = icon->priority;
        setup.bgPriority = icon->bgPriority;
        mfw->icons[i] = CellActor_Create(
            screen->work->cellActorUnit, screen->work->actorResource[1].chars, screen->work->actorResource[1].palette,
            screen->work->actorResource[1].cellAnims, &setup, CELL_ACTOR_VRAM_SUB, HEAPID_MONOLITH);
        CellActor_SetAutoAnim(mfw->icons[i], TRUE);
        if (icon->palette != 0) {
            CellActor_SetPalette(mfw->icons[i], (u8)icon->palette, TRUE);
        }
    }
}

static void MonolithMission_DeleteIcons(MonolithMissionWork *mfw) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_ICON_COUNT; i++) {
        CellActor_Delete(mfw->icons[i]);
    }
}

static void MonolithMission_SetIconY(MonolithMissionWork *mfw, int index, int y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(mfw->icons[index], &pos, CELL_ACTOR_VRAM_SUB);
    pos.y = y;
    pos.y += 8;
    CellActor_SetSurfacePosition(mfw->icons[index], &pos, CELL_ACTOR_VRAM_SUB);
}

static void MonolithMission_SetIconVisible(MonolithMissionWork *mfw, int index, BOOL visible) {
    CellActor_SetVisible(mfw->icons[index], visible);
}

static void MonolithMission_SetIconSequence(MonolithMissionWork *mfw, int index, int sequence) {
    CellActor_SetSequence(mfw->icons[index], sequence);
    CellActor_SetAutoAnim(mfw->icons[index], TRUE);
}

// Shows the markers of the new missions among the rows on the screen
static void MonolithMission_UpdateNewIcons(MonolithMissionWork *mfw) {
    int first = (mfw->scroll >> 8) / MONOLITH_MISSION_ROW_HEIGHT;
    int i;

    for (i = 0; i < MONOLITH_MISSION_ROW_COUNT; i++) {
        MonolithMission_SetIconVisible(mfw, MONOLITH_MISSION_ICON_NEW + i, TRUE);
        if (!(mfw->records[i + first].flags & MONOLITH_MISSION_RECORD_NEW)) {
            MonolithMission_SetIconVisible(mfw, MONOLITH_MISSION_ICON_NEW + i, FALSE);
        }
    }
}

// Shows the markers of the highest level cleared among the rows on the screen
static void MonolithMission_UpdateClearedIcons(MonolithMissionWork *mfw) {
    int first = (mfw->scroll >> 8) / MONOLITH_MISSION_ROW_HEIGHT;
    int i;

    for (i = 0; i < MONOLITH_MISSION_ROW_COUNT; i++) {
        u32 index = i + first;
        u8 cleared = mfw->records[index].clearedLevel;

        if (cleared == MONOLITH_MISSION_CLEAR_NONE) {
            MonolithMission_SetIconVisible(mfw, MONOLITH_MISSION_ICON_CLEARED + i, FALSE);
        } else {
            if (cleared == MONOLITH_MISSION_CLEAR_LEVEL_1) {
                MonolithMission_SetIconSequence(mfw, MONOLITH_MISSION_ICON_CLEARED + i, 12);
            } else if (cleared == MONOLITH_MISSION_CLEAR_LEVEL_2) {
                MonolithMission_SetIconSequence(mfw, MONOLITH_MISSION_ICON_CLEARED + i, 13);
            } else if (cleared >= MONOLITH_MISSION_CLEAR_LEVEL_3) {
                MonolithMission_SetIconSequence(mfw, MONOLITH_MISSION_ICON_CLEARED + i, 14);
            } else {
                continue;
            }
            MonolithMission_SetIconVisible(mfw, MONOLITH_MISSION_ICON_CLEARED + i, TRUE);
        }
    }
}

static void MonolithMission_CreateLevelButtons(MonolithWork *work, MonolithMissionWork *mfw) {
    BmpOamActorSetup setup;
    int i;

    setup.bitmap = NULL;
    setup.palette = work->actorResource[1].fontPalette;
    setup.paletteOffset = 0;
    setup.surface = 1;
    setup.vramType = CELL_ACTOR_VRAM_SUB;
    for (i = 0; i < MONOLITH_MISSION_LEVEL_COUNT; i++) {
        setup.x = sMonolithMissionLevelButtons[i * LEVEL_BUTTON_VALUES + LEVEL_BUTTON_X];
        setup.y = sMonolithMissionLevelButtons[i * LEVEL_BUTTON_VALUES + LEVEL_BUTTON_Y];
        setup.priority = sMonolithMissionLevelButtons[i * LEVEL_BUTTON_VALUES + LEVEL_BUTTON_PRIORITY];
        setup.bgPriority = sMonolithMissionLevelButtons[i * LEVEL_BUTTON_VALUES + LEVEL_BUTTON_BG_PRIORITY];
        mfw->levelBitmaps[i] = GFL_BitmapCreate(6, 2, 0x20, HEAPID_MONOLITH);
        setup.bitmap = mfw->levelBitmaps[i];
        mfw->levelActors[i] = BmpOam_ActorAdd(work->bmpOam, &setup);
        MonolithMission_DrawLevelButton(work, mfw, i);
    }
}

static void MonolithMission_DeleteLevelButtons(MonolithMissionWork *mfw) {
    int i;

    for (i = 0; i < MONOLITH_MISSION_LEVEL_COUNT; i++) {
        BmpOam_ActorDel(mfw->levelActors[i]);
        GFL_BitmapFree(mfw->levelBitmaps[i]);
    }
}

// Draws the text of a level's button
static void MonolithMission_DrawLevelButton(MonolithWork *work, MonolithMissionWork *mfw, int index) {
    StringBuf *str;
    StringBuf *format;

    WordSetNumber(work->wordSet, 0, index + 1, 1, 0, TRUE);
    str = GFL_StringBufCreate(64, HEAPID_MONOLITH);
    format = GFL_MessageDataLoadStringBufferNew(work->messageMonolith, 63);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
    GFL_TextRendererDrawToBitmapEx(mfw->levelBitmaps[index], 0, 0, str, mfw->font, MONOLITH_MISSION_TEXT_COLOR);
    BmpOam_ActorBmpTrans(mfw->levelActors[index]);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
}

static void MonolithMission_SetLevelButtonVisible(MonolithMissionWork *mfw, int index, BOOL visible) {
    BmpOam_ActorSetDrawEnable(mfw->levelActors[index], visible);
    MonolithMission_SetIconVisible(mfw, index, visible);
}

// Shows the buttons of the levels that the cursor's mission can be picked at, and takes its record's new marker
static void MonolithMission_UpdateLevelButtons(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    int buttonCount;
    int i;

    if ((mfw->flags & MONOLITH_MISSION_FLAG_NO_CURSOR) || (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT)) {
        for (i = 0; i < MONOLITH_MISSION_LEVEL_COUNT; i++) {
            MonolithMission_SetLevelButtonVisible(mfw, i, FALSE);
        }
        return;
    }
    buttonCount = sMonolithMissionLevelRanges[mfw->records[mfw->cursor].clearedLevel].buttonCount;
    for (i = 0; i < MONOLITH_MISSION_LEVEL_COUNT; i++) {
        MonolithMission_SetLevelButtonVisible(mfw, i, FALSE);
    }
    for (i = 0; i < buttonCount; i++) {
        MonolithMission_SetLevelButtonVisible(mfw, i, TRUE);
    }
    if ((mfw->records[mfw->cursor].flags & MONOLITH_MISSION_RECORD_NEW) &&
        !(mfw->records[mfw->cursor].flags & MONOLITH_MISSION_RECORD_SEEN)) {
        MonolithMission_ClearNew(screen, mfw, mfw->ids[mfw->cursor]);
        mfw->records[mfw->cursor].flags |= MONOLITH_MISSION_RECORD_SEEN;
    }
}

// Whether a mission is on the list: the first before the first visit is done and the rest after, those with a
// condition when it is met
static BOOL MonolithMission_IsAvailable(MonolithScreenParam *screen, MonolithMissionWork *mfw, int index) {
    GameData *gameData = GSYS_GetGameData(screen->param->gsys);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    BOOL available;
    PlayerInfo *playerInfo;

    if (EventWork_FlagGet(eventWork, MONOLITH_FLAG_VISITED) == TRUE) {
        if (index == 0) {
            return FALSE;
        }
    } else if (index != 0) {
        return FALSE;
    }
    available = FALSE;
    switch (mfw->missions[index].header.version) {
    case FUNFEST_MISSION_AVAILABILITY_BOTH:
        available = TRUE;
        break;
    case MONOLITH_MISSION_UNLOCK_VERSION:
        available = TRUE;
        break;
    case FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_2:
    case FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_3:
    case FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_4:
    case FUNFEST_MISSION_AVAILABILITY_DOWNLOAD_FLAG_5:
        playerInfo = GetGameDataPlayerInfo(gameData);
        available = isOneShotDRObtained(getTrainerGameInfoAddress(GameData_GetSaveControl(gameData)),
                                        mfw->missions[index].header.version - 2, playerInfo);
        break;
    }
    if (!available) {
        return FALSE;
    }
    if (mfw->missions[index].params.unlockFlag != 0 &&
        !EventWork_FlagGet(eventWork, mfw->missions[index].params.unlockFlag)) {
        return FALSE;
    }
    if (mfw->missions[index].params.requiredFlag != 0 &&
        !EventWork_FlagGet(eventWork, mfw->missions[index].params.requiredFlag)) {
        return FALSE;
    }
    return TRUE;
}

// Reads a mission's record from the save into the list
static void MonolithMission_LoadRecord(MonolithScreenParam *screen, MonolithMissionWork *mfw, int index, int id) {
    FunfestSave *records = FunfestRecords_GetFromSave(GameData_GetSaveControl(GSYS_GetGameData(screen->param->gsys)));

    mfw->records[index].clearedLevel = FunfestRecords_GetMissionLevel(records, id);
    if (FunfestRecords_IsMissionNew(records, id) == TRUE) {
        mfw->records[index].flags |= MONOLITH_MISSION_RECORD_NEW;
    } else {
        mfw->records[index].flags &= ~MONOLITH_MISSION_RECORD_NEW;
    }
}

// Takes the mission's new marker from the save
static void MonolithMission_ClearNew(MonolithScreenParam *screen, MonolithMissionWork *mfw, int id) {
    FunfestRecords_ClearMissionNew(
        FunfestRecords_GetFromSave(GameData_GetSaveControl(GSYS_GetGameData(screen->param->gsys))), id);
}

// Moves the level of the cursor's mission, by the stylus or the keys, or keeps it within the levels that can be picked
static void MonolithMission_MoveLevelCursor(MonolithScreenParam *screen, MonolithMissionWork *mfw, int by) {
    s16 previousLevel = mfw->level;
    BOOL changed = FALSE;
    s16 hit;
    int maxLevel;

    if (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT) {
        if (mfw->cursor != MONOLITH_MISSION_NONE) {
            MonolithMission_RedrawRow(mfw, screen->work, MONOLITH_MISSION_LEVEL_CHEAT);
        }
        return;
    }
    if (mfw->cursor == MONOLITH_MISSION_NONE) {
        return;
    }
    maxLevel = sMonolithMissionLevelRanges[mfw->records[mfw->cursor].clearedLevel].maxLevel;
    if (by == MONOLITH_MISSION_LEVEL_CLAMP) {
        if (mfw->level > maxLevel) {
            mfw->level = 0;
            changed = TRUE;
        }
    } else if (by == MONOLITH_MISSION_LEVEL_TOUCH) {
        hit = GFL_HIDGetTouchPressedRect(sMonolithMissionLevelRects);
        if (hit >= 0 && hit <= maxLevel) {
            mfw->level = hit;
            changed = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (by == MONOLITH_MISSION_LEVEL_KEYS) {
        if (MonolithMission_GetTypedKeys(mfw) & PAD_KEY_LEFT) {
            if (mfw->level != 0) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            mfw->level--;
            if (mfw->level < 0) {
                mfw->level = 0;
            }
            changed = TRUE;
        } else if (MonolithMission_GetTypedKeys(mfw) & PAD_KEY_RIGHT) {
            if (mfw->level != maxLevel) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            mfw->level++;
            if (mfw->level >= maxLevel) {
                mfw->level = maxLevel;
            }
            changed = TRUE;
        }
    }
    if (changed == TRUE) {
        CellActor_SetPalette(mfw->icons[previousLevel], 0, TRUE);
        CellActor_SetPalette(mfw->icons[mfw->level], 4, TRUE);
    }
    MonolithMission_RedrawRow(mfw, screen->work, mfw->level);
}

// Gives every row the palette that marks the cheat code
static void MonolithMission_PaintCheatRows(MonolithMissionWork *mfw) {
    GFL_BGSystemSetScriptPaletteNumber(MONOLITH_MISSION_BG_LIST, 0, 0, 32, 32, 5);
    GFL_BGSystemQueueScriptLoad(MONOLITH_MISSION_BG_LIST);
}

// Counts the keys of the cheat code, which is ignored before the first visit is done
static void MonolithMission_UpdateCheatCode(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    u32 key;

    if (!(mfw->flags & MONOLITH_MISSION_FLAG_FIRST_VISIT) && !(mfw->flags & MONOLITH_MISSION_FLAG_CHEAT)) {
        if (GFL_HIDIsTouchPressed()) {
            mfw->codeProgress = 0;
            return;
        }
        if (GCTX_HIDGetPressedKeys() != 0) {
            key = sMonolithMissionCode[mfw->codeProgress];
            if (GCTX_HIDGetPressedKeys() & key) {
                mfw->codeProgress++;
                if (mfw->codeProgress >= MONOLITH_MISSION_CODE_LENGTH) {
                    mfw->flags |= MONOLITH_MISSION_FLAG_CHEAT;
                    GFL_SoundSEPlay(SEQ_SE_FLD_133);
                    MonolithMission_PaintCheatRows(mfw);
                    MonolithMission_MoveLevelCursor(screen, mfw, MONOLITH_MISSION_LEVEL_CLAMP);
                }
            } else {
                mfw->codeProgress = 0;
                key = sMonolithMissionCode[mfw->codeProgress];
                if (GCTX_HIDGetPressedKeys() & key) {
                    mfw->codeProgress++;
                }
            }
        }
    }
}

static void MonolithMission_InitIcons(MonolithMissionWork *mfw, BOOL skip) {
    int i;

    if (skip == FALSE) {
        MonolithMission_UpdateNewIcons(mfw);
        MonolithMission_UpdateClearedIcons(mfw);
        for (i = 0; i < MONOLITH_MISSION_LEVEL_COUNT; i++) {
            MonolithMission_SetLevelButtonVisible(mfw, i, FALSE);
        }
    }
}

// Asks whether to join the picked mission, at its level
static void MonolithMission_ShowStartMessage(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
    int level = mfw->level;
    StringBuf *str;
    FunfestMissionConfig mission;

    if (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT) {
        level = MONOLITH_MISSION_LEVEL_CHEAT;
    }
    str = GFL_StringBufCreate(37, HEAPID_MONOLITH);
    FestivalText_LoadMission(mfw->funfestText, mfw->ids[mfw->cursor], level, &mission);
    FunfestMission_GetMessage(mfw->funfestText, str, &mission, MONOLITH_MISSION_TEXT_HEAP);
    GFL_WordSetSetStringBuffer(screen->work->wordSet, 0, str, 0, 1, 2);
    GFL_StringBufFree(str);
    level = mfw->level + 1;
    if (mfw->flags & MONOLITH_MISSION_FLAG_CHEAT) {
        level = 4;
    }
    WordSetNumber(screen->work->wordSet, 1, level, 1, 0, TRUE);
    MonolithMission_ShowMessageExpanded(mfw, screen->work, 47);
}

static u32 MonolithMission_GetHeldKeys(MonolithMissionWork *mfw) {
    return GCTX_HIDGetHeldKeys();
}

static u32 MonolithMission_GetTypedKeys(MonolithMissionWork *mfw) {
    return GCTX_HIDGetTypedKeys();
}

static void MonolithMission_Dummy(MonolithScreenParam *screen, MonolithMissionWork *mfw) {
}
