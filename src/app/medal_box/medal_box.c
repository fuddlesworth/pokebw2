#include "types.h"
#include "app/medal_box/medal_box.h"
#include "app/medal_box/medal_box_data_system.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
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
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "system/game/game_data.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/medal_box.h"

// The Medal Box screen: the medal case and the medal under the cursor on the top screen, and on the touch screen
// the columns of medals, which scroll sideways, with the names of the middle column's medals beside them or, in the
// other view, five columns without names. The ROM has no name for this file; "medalbox.c" is a guess from its data
// file's, "medalbox_data_sys.c"

#define HEAPID_MEDALBOX 0x97

// Indexes into sMedalBoxBGs
enum {
    BG_MAIN_BACK,
    BG_MAIN_MESSAGE,
    BG_MAIN_NUMBER,
    BG_MAIN_TEXT,
    BG_SUB_CASE,
    BG_SUB_CASE_BACK,
    BG_SUB_BACK,
    BG_SUB_TEXT,
    BG_COUNT,
};

// The columns of medals the screen holds actors for, and how many of them each view shows
#define SHOWN_MAX 5
#define SHOWN_NAMES 3
#define SHOWN_ALL 5
#define COLUMN_WIDTH 0x50

// The views of the touch screen
enum {
    VIEW_NAMES,
    VIEW_COLUMNS,
};

enum {
    ACTOR_MEDAL,
    ACTOR_SLIDER = 25,
    ACTOR_SLIDER_BAR,
    ACTOR_CURSOR,
    ACTOR_FAVORITE,
    ACTOR_SPARKLE,
    ACTOR_COVER = 39,
    ACTOR_RETURN,
    ACTOR_LEFT,
    ACTOR_RIGHT,
    ACTOR_EXIT,
    ACTOR_MENU,
    // The medals again as OBJ windows, which the shine of the BG shows through
    ACTOR_MEDAL_WINDOW,
    // The medal under the cursor, on the top screen
    ACTOR_INFO_MEDAL = 70,
    ACTOR_COUNT,
};

#define MEDAL_ACTOR_COUNT 25
#define SPARKLE_COUNT 10

enum {
    RESOURCE_MEDAL_CELLS,
    RESOURCE_MEDAL_PALETTE,
    RESOURCE_MEDAL_CHARS,
    RESOURCE_CELLS,
    RESOURCE_PALETTE,
    RESOURCE_CHARS,
    RESOURCE_COMMON_CELLS,
    RESOURCE_COMMON_PALETTE,
    RESOURCE_COMMON_CHARS,
    RESOURCE_BAR_CHARS,
    RESOURCE_BAR_CELLS,
    RESOURCE_COUNT,
};

enum {
    WINDOW_NAMES,
    WINDOW_INFO,
    WINDOW_COUNT,
};

enum {
    MESSAGE_UI,
    MESSAGE_MEDAL_NAMES,
    MESSAGE_MEDAL_DESCRIPTIONS,
    MESSAGE_MEDAL_HINTS,
    MESSAGE_COUNT,
};

// The slider's range, and where it starts on the screen
#define SLIDER_X 0x3c
#define SLIDER_Y 0xb4
#define SLIDER_WIDTH 0x70

// What the cursor does: hidden until a key is pressed, hidden while the columns move, or shown
enum {
    CURSOR_TOUCH,
    CURSOR_HIDDEN,
    CURSOR_SHOWN,
};

// Where the cursor goes after the columns scrolled: where it was, or to the first or last medal of its column
enum {
    CURSOR_EDGE_NONE,
    CURSOR_EDGE_TOP,
    CURSOR_EDGE_BOTTOM,
};

// What MedalBoxApp_SetFavorite did, for its message
enum {
    FAVORITE_SET,
    FAVORITE_REMOVED,
    FAVORITE_HINT,
};

// The menu's buttons are messages of the screen's bank, and this is none
#define MENU_ITEM_NONE 22

#define MEDAL_NAME_NONE 0xff
// The cursor's medal when it was on none
#define MEDAL_NONE 0xff

#define COLOR_NAME PRINT_COLOR(2, 3, 1)
#define COLOR_INFO PRINT_COLOR(1, 2, 0)
#define COLOR_MENU PRINT_COLOR(14, 15, 3)

enum {
    SEQUENCE_START,
    SEQUENCE_MAIN,
    SEQUENCE_SCROLL,
    SEQUENCE_SLIDER,
    SEQUENCE_MENU,
    SEQUENCE_SORT,
    SEQUENCE_CHANGE_VIEW,
    SEQUENCE_RETURN,
    SEQUENCE_EXIT,
    SEQUENCE_FAVORITE,
    SEQUENCE_MANUAL,
};

// The touch screen's buttons
enum {
    BUTTON_MENU,
    BUTTON_LEFT,
    BUTTON_RIGHT,
    BUTTON_RETURN,
    BUTTON_EXIT,
};

typedef struct {
    int bg;
    BGSetup setup;
    int mode;
} MedalBoxBG;

typedef struct {
    int x;
    int y;
} MedalBoxPosition;

typedef struct {
    HeapID heapId;
    MedalBoxParam *param;
    TCB *vblankTask;
    CellActorUnit *unit;
    CellActor *actors[ACTOR_COUNT];
    u32 resources[RESOURCE_COUNT];
    BmpWindow *windows[WINDOW_COUNT];
    BmpWindow *messageWindow;
    Font *font;
    MessageData *messageData[MESSAGE_COUNT];
    u8 subSequence;
    int view;
    int seq;
    MedalBoxDataSystem data;
    // The column in the middle of VIEW_NAMES, and the one to show after the view changes
    u16 column;
    u16 nextColumn;
    fx32 scrollX;
    int scrollDirection;
    int scrollCount;
    u32 scrollSpeed;
    MedalBoxColumn shown[SHOWN_MAX];
    // The medal under the cursor, counted from the second shown column, and where the cursor returns to
    u8 cursor;
    u8 previousCursor;
    int cursorMode;
    u32 sliderX;
    AppTaskMenuResource *menuResource;
    AppTaskMenuItem menuItems[APP_TASKMENU_ITEM_MAX];
    AppTaskMenu *menu;
    int menuItemCount;
    fx32 coverX;
    fx32 caseY;
    fx32 backX;
    u32 wait;
    int favoriteResult;
    u32 touchX;
    int drag;
    BOOL dragging;
    BlinkPaletteAnim *blinkAnim;
    TCBExManager *tcbManager;
    AppPrintSystemCommon printCommon;
    PrintQueue *printQueue;
    PrintStream *stream;
    KeyCursor *keyCursor;
    int cursorEdge;
    BOOL printing;
    BOOL shining;
    int shineWait;
    PrintWindow printWindows[WINDOW_COUNT];
    MedalBox *medalBox;
} MedalBoxApp;

static BOOL MedalBoxApp_ProcInit(GameProc *proc, u32 *state, void *param, void *data);
static BOOL MedalBoxApp_ProcMain(GameProc *proc, u32 *state, void *param, void *data);
static BOOL MedalBoxApp_ProcExit(GameProc *proc, u32 *state, void *param, void *data);
static void MedalBoxApp_InitData(MedalBoxApp *work);
static void MedalBoxApp_FreeData(MedalBoxApp *work);
static void MedalBoxApp_InitGraphics(MedalBoxApp *work);
static void MedalBoxApp_FreeGraphics(MedalBoxApp *work);
static void MedalBoxApp_InitBG(MedalBoxApp *work);
static int MedalBoxApp_GetRankPalette(MedalBox *box);
static void MedalBoxApp_ReloadMenuBG(MedalBoxApp *work);
static void MedalBoxApp_FreeBG(MedalBoxApp *work);
static void MedalBoxApp_InitObj(MedalBoxApp *work);
static void MedalBoxApp_FreeObj(MedalBoxApp *work);
static void MedalBoxApp_InitActors(MedalBoxApp *work);
static void MedalBoxApp_InitWindows(MedalBoxApp *work);
static void MedalBoxApp_FreeWindows(MedalBoxApp *work);
static void MedalBoxApp_VBlank(TCB *tcb, void *data);
static void MedalBoxApp_InitColumn(MedalBoxApp *work);
static void MedalBoxApp_DrawColumn(MedalBoxApp *work, u8 column, u8 shown, BOOL names);
static void MedalBoxApp_GetMedalPosition(int index, CellActorPosition *pos);
static void MedalBoxApp_GetFavoritePosition(int slot, CellActorPosition *pos);
static int MedalBoxApp_GetWindowActor(int index);
static void MedalBoxApp_UpdateBGScroll(MedalBoxApp *work);
static void MedalBoxApp_SetSequence(MedalBoxApp *work, int seq);
static void MedalBoxApp_InitPrint(MedalBoxApp *work);
static void MedalBoxApp_UpdatePrint(MedalBoxApp *work);
static void MedalBoxApp_FreePrint(MedalBoxApp *work);
static int MedalBoxApp_GetBG(int index);
static BOOL MedalBoxApp_SequenceStart(MedalBoxApp *work);
static void MedalBoxApp_RestoreCursor(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceMain(MedalBoxApp *work);
static void MedalBoxApp_HandleInput(MedalBoxApp *work);
static void MedalBoxApp_StartDrag(MedalBoxApp *work);
static BOOL MedalBoxApp_UpdateDrag(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceScroll(MedalBoxApp *work);
static void MedalBoxApp_SetScrollDirection(MedalBoxApp *work, int dir);
static BOOL MedalBoxApp_Scroll(MedalBoxApp *work, fx32 speed);
static void MedalBoxApp_MoveMedals(MedalBoxApp *work);
static void MedalBoxApp_MoveSparkles(MedalBoxApp *work, s16 x);
static void MedalBoxApp_DrawColumns(MedalBoxApp *work, BOOL names, BOOL slider);
static void MedalBoxApp_PrintName(MedalBoxApp *work, u32 medal, u8 slot);
static void MedalBoxApp_FlushNames(MedalBoxApp *work);
static void MedalBoxApp_DrawInfo(MedalBoxApp *work, MedalBoxEntry *medal, BOOL show);
static void MedalBoxApp_ClearNames(MedalBoxApp *work);
static u16 MedalBoxApp_GetNameColor(void);
static u16 MedalBoxApp_GetInfoColor(void);
static void MedalBoxApp_GetMedalRects(MedalBoxApp *work, TouchRect *rects);
static void MedalBoxApp_GetNameRects(MedalBoxApp *work, TouchRect *rects);
static void MedalBoxApp_GetFavoriteRects(MedalBoxApp *work, TouchRect *rects);
static void MedalBoxApp_GetCursorPosition(MedalBoxApp *work, u8 cursor, CellActorPosition *pos);
static BOOL MedalBoxApp_HandleKeys(MedalBoxApp *work);
static void MedalBoxApp_ScrollRight(MedalBoxApp *work);
static void MedalBoxApp_ScrollLeft(MedalBoxApp *work);
static void MedalBoxApp_SetCursor(MedalBoxApp *work, u8 cursor, BOOL keys);
static void MedalBoxApp_SetCursorMode(MedalBoxApp *work, int mode, u8 medal);
static void MedalBoxApp_UpdateSparkles(MedalBoxApp *work);
static u8 MedalBoxApp_GetCursorColumn(MedalBoxApp *work);
static u8 MedalBoxApp_GetCursorSlot(MedalBoxApp *work);
static void MedalBoxApp_SetScrollCount(MedalBoxApp *work, int count);
static void MedalBoxApp_SetCursorEdge(MedalBoxApp *work, int edge);
static void MedalBoxApp_SetScrollSpeed(MedalBoxApp *work, u32 speed);
static BOOL MedalBoxApp_SequenceExit(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceReturn(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceSlider(MedalBoxApp *work);
static BOOL MedalBoxApp_UpdateSlider(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceMenu(MedalBoxApp *work);
static void MedalBoxApp_OpenMenu(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceChangeView(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceFavorite(MedalBoxApp *work);
static void MedalBoxApp_SetFavorite(MedalBoxApp *work, u16 medal, int result);
static BOOL MedalBoxApp_SequenceSort(MedalBoxApp *work);
static BOOL MedalBoxApp_SequenceManual(MedalBoxApp *work);
static void MedalBoxApp_ShowMessage(MedalBoxApp *work, StringBuf *str);
static void MedalBoxApp_CloseMessage(MedalBoxApp *work);

static const BGSystemLCDConfig sMedalBoxLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const TouchRect sMedalBoxButtonRects[] = {
    { 0xa8, 0xc0, 0x00, 0x18 }, { 0xa8, 0xc0, 0x20, 0x38 }, { 0xa8, 0xc0, 0xb0, 0xc8 },
    { 0xa8, 0xc0, 0xe8, 0x00 }, { 0xa8, 0xc0, 0xd0, 0xe8 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// Where the first column's medals are
static const MedalBoxPosition sMedalBoxMedalPosition[MEDALBOX_COLUMN_SIZE] = {
    { 0x18, 0x14 }, { 0x30, 0x34 }, { 0x18, 0x54 }, { 0x30, 0x74 }, { 0x18, 0x94 },
};

// The marks beside the names, which register a favorite medal
static const MedalBoxPosition sMedalBoxFavoritePosition[MEDALBOX_COLUMN_SIZE] = {
    { 0xe0, 0x18 }, { 0xf0, 0x38 }, { 0xe0, 0x58 }, { 0xf0, 0x78 }, { 0xe0, 0x98 },
};

static const MedalBoxPosition sMedalBoxNamePosition[MEDALBOX_COLUMN_SIZE] = {
    { 0x60, 0xc }, { 0x70, 0x2c }, { 0x60, 0x4c }, { 0x70, 0x6c }, { 0x60, 0x8c },
};

// Where a column's medals have their numbers, in tiles
static const MedalBoxPosition sMedalBoxNumberPosition[MEDALBOX_COLUMN_SIZE] = {
    { 8, 2 }, { 2, 6 }, { 8, 10 }, { 2, 14 }, { 8, 18 },
};

static const BGSystemVRAMConfig sMedalBoxVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// The menu's buttons in each of the orders: the view, the orders but the current one, and the way back
static const int sMedalBoxMenuItems[6][APP_TASKMENU_ITEM_MAX] = {
    { MedalBox_Text_Columns, MedalBox_Text_MedalsOnly, MedalBox_Text_HintMedalsOnly, MedalBox_Text_DisplayByType,
      MedalBox_Text_DisplayByName, MedalBox_Text_NewestFirst, MedalBox_Text_Back, MENU_ITEM_NONE },
    { MedalBox_Text_Columns, MedalBox_Text_MedalsOnly, MedalBox_Text_HintMedalsOnly, MedalBox_Text_DisplayByType,
      MedalBox_Text_DisplayByName, MedalBox_Text_Revert, MedalBox_Text_Back, MENU_ITEM_NONE },
    { MedalBox_Text_Columns, MedalBox_Text_HintMedalsOnly, MedalBox_Text_DisplayByType, MedalBox_Text_DisplayByName,
      MedalBox_Text_NewestFirst, MedalBox_Text_Revert, MedalBox_Text_Back, MENU_ITEM_NONE },
    { MedalBox_Text_Columns, MedalBox_Text_MedalsOnly, MedalBox_Text_DisplayByType, MedalBox_Text_DisplayByName,
      MedalBox_Text_NewestFirst, MedalBox_Text_Revert, MedalBox_Text_Back, MENU_ITEM_NONE },
    { MedalBox_Text_Columns, MedalBox_Text_MedalsOnly, MedalBox_Text_HintMedalsOnly, MedalBox_Text_DisplayByType,
      MedalBox_Text_NewestFirst, MedalBox_Text_Revert, MedalBox_Text_Back, MENU_ITEM_NONE },
    { MedalBox_Text_Columns, MedalBox_Text_MedalsOnly, MedalBox_Text_HintMedalsOnly, MedalBox_Text_DisplayByName,
      MedalBox_Text_NewestFirst, MedalBox_Text_Revert, MedalBox_Text_Back, MENU_ITEM_NONE },
};

static const MedalBoxBG sMedalBoxBGs[BG_COUNT] = {
    { 0,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 1,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x8000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 3,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 4,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 5,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 6,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 7,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
};

GameProcFunctions MEDALBOX_PROC_FUNCTIONS = { MedalBoxApp_ProcInit, MedalBoxApp_ProcMain, MedalBoxApp_ProcExit };

static BOOL MedalBoxApp_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    MedalBoxParam *boxParam = param;
    MedalBoxApp *work;
    ArcTool *arc;

    GFL_OvlLoad(OVERLAY_ID(139));
    // Nothing to show without a medal
    if (MedalBox_GetObtainedCount(SaveControl_GetMedalBox(GameData_GetSaveControl(boxParam->gameData)), TRUE) == 0) {
        return TRUE;
    }
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MEDALBOX, 0x60000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MedalBoxApp), HEAPID_MEDALBOX);
    MI_CpuFill8(work, 0, sizeof(MedalBoxApp));
    work->param = boxParam;
    work->heapId = HEAPID_MEDALBOX;
    MedalBoxApp_InitData(work);
    MedalBoxApp_InitGraphics(work);
    MedalBoxApp_InitPrint(work);
    MedalBoxApp_InitActors(work);
    MedalBoxApp_InitWindows(work);
    MedalBoxApp_InitColumn(work);
    work->blinkAnim = BlinkPaletteAnim_Create(0x60, 0x10, BLINK_PALETTE_ANIM_OBJ_MAIN, work->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MEDALBOX, work->heapId);
    BlinkPaletteAnim_SetPaletteBufferArcTool(work->blinkAnim, arc, 2, 0, 0x10);
    GFL_ArcToolFree(arc);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    MedalBoxApp_DrawInfo(work, NULL, FALSE);
    return TRUE;
}

static BOOL MedalBoxApp_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    MedalBoxParam *boxParam = param;
    MedalBoxApp *work = data;
    BOOL result;
    int i;

    if (MedalBox_GetObtainedCount(SaveControl_GetMedalBox(GameData_GetSaveControl(boxParam->gameData)), TRUE) == 0) {
        return TRUE;
    }
    switch (work->seq) {
    case SEQUENCE_START:
        result = MedalBoxApp_SequenceStart(work);
        break;
    case SEQUENCE_MAIN:
        result = MedalBoxApp_SequenceMain(work);
        break;
    case SEQUENCE_SCROLL:
        result = MedalBoxApp_SequenceScroll(work);
        break;
    case SEQUENCE_SLIDER:
        result = MedalBoxApp_SequenceSlider(work);
        break;
    case SEQUENCE_CHANGE_VIEW:
        result = MedalBoxApp_SequenceChangeView(work);
        break;
    case SEQUENCE_RETURN:
        result = MedalBoxApp_SequenceReturn(work);
        break;
    case SEQUENCE_EXIT:
        result = MedalBoxApp_SequenceExit(work);
        break;
    case SEQUENCE_MENU:
        result = MedalBoxApp_SequenceMenu(work);
        break;
    case SEQUENCE_SORT:
        result = MedalBoxApp_SequenceSort(work);
        break;
    case SEQUENCE_FAVORITE:
        result = MedalBoxApp_SequenceFavorite(work);
        break;
    case SEQUENCE_MANUAL:
        result = MedalBoxApp_SequenceManual(work);
        break;
    default:
        result = TRUE;
        break;
    }
    MedalBoxApp_UpdateBGScroll(work);
    MedalBoxApp_UpdatePrint(work);
    work->printing = FALSE;
    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->printWindows[i], work->printQueue);
        if (PrintWindow_IsPrinted(&work->printWindows[i]) == FALSE) {
            work->printing = TRUE;
        }
    }
    CellActorSystem_Draw();
    return result;
}

static BOOL MedalBoxApp_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    MedalBoxParam *boxParam = param;
    MedalBoxApp *work = data;

    if (MedalBox_GetObtainedCount(SaveControl_GetMedalBox(GameData_GetSaveControl(boxParam->gameData)), TRUE) == 0) {
        GFL_OvlUnload(OVERLAY_ID(139));
        return TRUE;
    }
    MedalBoxDataSystem_SaveFavorite(&work->data, work->param->gameData, work->heapId);
    BlinkPaletteAnim_Free(work->blinkAnim);
    GFL_TCBRemove(work->vblankTask);
    MedalBoxApp_FreeWindows(work);
    MedalBoxApp_FreeObj(work);
    MedalBoxApp_FreeBG(work);
    MedalBoxApp_FreeGraphics(work);
    MedalBoxApp_FreePrint(work);
    MedalBoxApp_FreeData(work);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_MEDALBOX);
    GFL_OvlUnload(OVERLAY_ID(139));
    return TRUE;
}

static void MedalBoxApp_InitData(MedalBoxApp *work) {
    HeapID heapId = work->heapId;

    work->medalBox = SaveControl_GetMedalBox(GameData_GetSaveControl(work->param->gameData));
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    work->messageData[MESSAGE_UI] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_BOX, heapId);
    work->messageData[MESSAGE_MEDAL_NAMES] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_NAMES, heapId);
    work->messageData[MESSAGE_MEDAL_DESCRIPTIONS] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_DESCRIPTIONS, heapId);
    work->messageData[MESSAGE_MEDAL_HINTS] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_HINTS, heapId);
    MedalBoxDataSystem_Init(&work->data, work->param->gameData, work->heapId);
    MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_OLDEST);
    work->caseY = FX32_CONST(-160);
    work->cursorEdge = CURSOR_EDGE_NONE;
    work->printing = FALSE;
}

static void MedalBoxApp_FreeData(MedalBoxApp *work) {
    MedalBoxDataSystem_Free(&work->data);
    GFL_MessageDataFree(work->messageData[MESSAGE_UI]);
    GFL_MessageDataFree(work->messageData[MESSAGE_MEDAL_HINTS]);
    GFL_MessageDataFree(work->messageData[MESSAGE_MEDAL_DESCRIPTIONS]);
    GFL_MessageDataFree(work->messageData[MESSAGE_MEDAL_NAMES]);
    GFL_FontFree(work->font);
}

static void MedalBoxApp_InitGraphics(MedalBoxApp *work) {
    G2_BlendNone();
    G2S_BlendNone();
    // The medals' OBJ windows show every plane, with the shine blended
    G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                                GX_WND_PLANEMASK_OBJ,
                            TRUE);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                          TRUE);
    GX_SetVisibleWnd(GX_WNDMASK_OW);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sMedalBoxVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_TextRndInitColorIndexLUT();
    MedalBoxApp_InitBG(work);
    MedalBoxApp_InitObj(work);
    AppPrintSystemCommon_Init(&work->printCommon, 6);
    work->vblankTask = GFL_VBlankTCBAdd(MedalBoxApp_VBlank, work, 0);
}

static void MedalBoxApp_FreeGraphics(MedalBoxApp *work) {
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

static void MedalBoxApp_InitBG(MedalBoxApp *work) {
    HeapID heapId = work->heapId;
    ArcTool *arc;
    int i;

    GFL_BGSystemCreate(heapId);
    GFL_BGSystemSetLCDConfig(&sMedalBoxLCDConfig);
    for (i = 0; i < BG_COUNT; i++) {
        int bg = sMedalBoxBGs[i].bg;

        GFL_BGSystemCreateBG(bg, &sMedalBoxBGs[i].setup, sMedalBoxBGs[i].mode);
        GFL_BGSystemSetBGEnabled(bg, TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MEDALBOX, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, MedalBoxApp_GetBG(BG_MAIN_BACK), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, MedalBoxApp_GetBG(BG_MAIN_NUMBER), 0, 0, FALSE, heapId);
    GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_NUMBER), BG_MOVE_SET_X, COLUMN_WIDTH);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, MedalBoxApp_GetBG(BG_MAIN_BACK), 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, MedalBoxApp_GetBG(BG_SUB_CASE), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, MedalBoxApp_GetBG(BG_SUB_CASE), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, MedalBoxApp_GetBG(BG_SUB_CASE_BACK), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 9, MedalBoxApp_GetBG(BG_SUB_BACK), 0, 0, FALSE, heapId);
    // The case's color is the rank's
    GFL_G2DIOLoadArcNCLR(arc, 0, 0, (MedalBoxApp_GetRankPalette(work->medalBox) + 1) * 0x20, 0x20, 0x20, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x160, 0x20, work->heapId);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 2, 0x1d, 15, 15);
    GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 2);
    GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_CASE), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
    GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_CASE_BACK), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
}

// The palette of a rank's case. The last rank has one for each version, Black 2's after White 2's
static int MedalBoxApp_GetRankPalette(MedalBox *box) {
    int rank = MedalBox_GetRank(box);
    int palette = rank;

    if (rank == MEDAL_RANK_MAX) {
        palette = rank + GAME_VERSION - VERSION_WHITE2;
    }
    return palette;
}

// Loads the BG that the menu and the messages drew over again
static void MedalBoxApp_ReloadMenuBG(MedalBoxApp *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_MEDALBOX, work->heapId);

    GFL_BGSystemLoadArcNCGRStatic(arc, 3, MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
}

static void MedalBoxApp_FreeBG(MedalBoxApp *work) {
    int i;

    for (i = 0; i < BG_COUNT; i++) {
        int bg = sMedalBoxBGs[i].bg;

        GFL_BGSystemClearBG(bg);
        GFL_BGSystemReleaseBG(bg);
    }
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0, 31, 0);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void MedalBoxApp_InitObj(MedalBoxApp *work) {
    HeapID heapId = work->heapId;
    CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };
    ArcTool *arcs[3];
    CellActorPosition pos;
    CellActorSetup actorSetup;
    CellActorPosition windowPosition;
    CellActorSetup windowSetup;
    u32 *resources;
    int paletteOffset;
    int i;
    int j;

    CellActorSystem_Create(&setup, &sMedalBoxVRAMConfig, heapId);
    work->unit = CellActorUnit_Create(0x80, 1, heapId);
    CellActorUnit_UseSystemRenderer(work->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    resources = work->resources;
    arcs[0] = GFL_ArcSystemCreateFileHandle(ARCID_MEDALBOX, heapId);
    arcs[1] = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, heapId);
    arcs[2] = GFL_ArcSystemCreateFileHandle(ARCID_MEDAL, heapId);
    work->resources[RESOURCE_MEDAL_CELLS] = CellActorSystem_LoadCellAnims(arcs[2], 2, 3, heapId);
    resources[RESOURCE_MEDAL_PALETTE] = CellActorSystem_LoadPlttRange(arcs[2], 0, 2, 0, 0, 6, heapId);
    resources[RESOURCE_MEDAL_CHARS] = CellActorSystem_LoadChars(arcs[2], 1, FALSE, 2, heapId);
    resources[RESOURCE_CELLS] = CellActorSystem_LoadCellAnims(arcs[0], 12, 13, heapId);
    paletteOffset = 0xc0;
    resources[RESOURCE_PALETTE] = CellActorSystem_LoadPlttRange(arcs[0], 2, 0, paletteOffset, 0, 4, heapId);
    // The rank's palette for the top screen's medal case
    paletteOffset += 0x60;
    CellActorSystem_LoadPlttRange(arcs[0], 2, 0, paletteOffset, MedalBoxApp_GetRankPalette(work->medalBox) + 3, 1,
                                  heapId);
    resources[RESOURCE_CHARS] = CellActorSystem_LoadChars(arcs[0], 5, FALSE, 0, heapId);
    resources[RESOURCE_COMMON_CELLS] = CellActorSystem_LoadCellAnims(arcs[1], 23, 26, heapId);
    resources[RESOURCE_COMMON_PALETTE] = CellActorSystem_LoadPlttRange(arcs[1], 19, 0, 0x140, 0, 4, heapId);
    resources[RESOURCE_COMMON_CHARS] = CellActorSystem_LoadChars(arcs[1], 20, FALSE, 0, heapId);
    resources[RESOURCE_BAR_CHARS] = CellActorSystem_LoadChars(arcs[1], 175, FALSE, 0, heapId);
    resources[RESOURCE_BAR_CELLS] = CellActorSystem_LoadCellAnims(arcs[1], 174, 173, heapId);
    for (i = 0; i < 3; i++) {
        GFL_ArcToolFree(arcs[i]);
    }

    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    for (i = ACTOR_MEDAL; i < ACTOR_MEDAL + MEDAL_ACTOR_COUNT; i++) {
        MedalBoxApp_GetMedalPosition(i, &pos);
        actorSetup.x = pos.x;
        actorSetup.y = pos.y;
        actorSetup.bgPriority = 3;
        actorSetup.priority = 3;
        work->actors[i] =
            CellActor_Create(work->unit, work->resources[RESOURCE_MEDAL_CHARS], work->resources[RESOURCE_MEDAL_PALETTE],
                             work->resources[RESOURCE_MEDAL_CELLS], &actorSetup, 0, heapId);
        CellActor_SetSequence(work->actors[i], 0);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    for (i = ACTOR_SLIDER; i < ACTOR_RETURN; i++) {
        MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
        actorSetup.bgPriority = 2;
        actorSetup.priority = 2;
        work->actors[i] =
            CellActor_Create(work->unit, work->resources[RESOURCE_CHARS], work->resources[RESOURCE_PALETTE],
                             work->resources[RESOURCE_CELLS], &actorSetup, 0, heapId);
        CellActor_SetSequence(work->actors[i], 0);
        CellActor_SetVisible(work->actors[i], TRUE);
    }
    for (i = ACTOR_RETURN; i < ACTOR_MENU; i++) {
        MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
        actorSetup.bgPriority = 2;
        actorSetup.priority = 2;
        work->actors[i] = CellActor_Create(work->unit, work->resources[RESOURCE_COMMON_CHARS],
                                           work->resources[RESOURCE_COMMON_PALETTE],
                                           work->resources[RESOURCE_COMMON_CELLS], &actorSetup, 0, heapId);
        CellActor_SetSequence(work->actors[i], 0);
        CellActor_SetVisible(work->actors[i], TRUE);
    }
    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    actorSetup.bgPriority = 2;
    actorSetup.priority = 2;
    work->actors[ACTOR_MENU] =
        CellActor_Create(work->unit, work->resources[RESOURCE_BAR_CHARS], work->resources[RESOURCE_COMMON_PALETTE],
                         work->resources[RESOURCE_BAR_CELLS], &actorSetup, 0, heapId);
    CellActor_SetSequence(work->actors[ACTOR_MENU], 0);
    CellActor_SetVisible(work->actors[ACTOR_MENU], TRUE);

    MI_CpuFill8(&windowSetup, 0, sizeof(CellActorSetup));
    for (j = ACTOR_MEDAL_WINDOW; j <= ACTOR_MEDAL_WINDOW + MEDAL_ACTOR_COUNT - 1; j++) {
        MedalBoxApp_GetMedalPosition(j - ACTOR_MEDAL_WINDOW, &windowPosition);
        windowSetup.x = windowPosition.x;
        windowSetup.y = windowPosition.y;
        windowSetup.bgPriority = 3;
        windowSetup.priority = 3;
        work->actors[j] =
            CellActor_Create(work->unit, work->resources[RESOURCE_MEDAL_CHARS], work->resources[RESOURCE_MEDAL_PALETTE],
                             work->resources[RESOURCE_MEDAL_CELLS], &windowSetup, 0, heapId);
        CellActor_SetSequence(work->actors[j], 0);
        CellActor_SetVisible(work->actors[j], TRUE);
        CellActor_SetObjMode(work->actors[j], GX_OAM_MODE_OBJWND);
    }

    actorSetup.x = 0x2c;
    actorSetup.y = 0x46;
    actorSetup.bgPriority = 1;
    work->actors[ACTOR_INFO_MEDAL] =
        CellActor_Create(work->unit, work->resources[RESOURCE_MEDAL_CHARS], work->resources[RESOURCE_MEDAL_PALETTE],
                         work->resources[RESOURCE_MEDAL_CELLS], &actorSetup, 1, heapId);
    CellActor_SetSequence(work->actors[ACTOR_INFO_MEDAL], 0);
    CellActor_SetVisible(work->actors[ACTOR_INFO_MEDAL], FALSE);
}

static void MedalBoxApp_FreeObj(MedalBoxApp *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (work->actors[i] != NULL) {
            CellActor_Delete(work->actors[i]);
        }
    }
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_MEDAL_CELLS]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_MEDAL_CHARS]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_MEDAL_PALETTE]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_CELLS]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_CHARS]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_PALETTE]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_COMMON_CELLS]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_COMMON_CHARS]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_COMMON_PALETTE]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_BAR_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_BAR_CELLS]);
    if (work->unit != NULL) {
        CellActorUnit_Delete(work->unit);
    }
    CellActorSystem_Delete();
}

static void MedalBoxApp_InitActors(MedalBoxApp *work) {
    CellActor **actors = work->actors;
    CellActorPosition pos;
    int i;

    pos.x = SLIDER_X;
    pos.y = SLIDER_Y;
    CellActor_SetSurfacePosition(actors[ACTOR_SLIDER], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_SLIDER], 0);
    pos.x = 0x74;
    pos.y = SLIDER_Y;
    CellActor_SetSurfacePosition(actors[ACTOR_SLIDER_BAR], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_SLIDER_BAR], 1);
    CellActor_SetSurfacePosition(actors[ACTOR_CURSOR], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_CURSOR], 2);
    CellActor_SetBgPriority(actors[ACTOR_CURSOR], 3);
    MedalBoxApp_GetFavoritePosition(0, &pos);
    CellActor_SetSurfacePosition(actors[ACTOR_FAVORITE], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_FAVORITE], 3);
    pos.x = 0;
    pos.y = 0;
    for (i = 0; i < SPARKLE_COUNT; i++) {
        CellActor_SetSurfacePosition(actors[ACTOR_SPARKLE + i], &pos, 0);
        CellActor_SetSequence(actors[ACTOR_SPARKLE + i], 4);
        CellActor_SetVisible(work->actors[ACTOR_SPARKLE + i], FALSE);
        CellActor_SetBgPriority(actors[ACTOR_SPARKLE + i], 3);
        CellActor_SetAutoAnim(actors[ACTOR_SPARKLE + i], TRUE);
        CellActor_SetPriority(actors[ACTOR_SPARKLE + i], 1);
    }
    pos.x = 0x80;
    pos.y = 0x60;
    CellActor_SetPriority(actors[ACTOR_COVER], 0);
    CellActor_SetSurfacePosition(actors[ACTOR_COVER], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_COVER], 5);
    pos.x = 0;
    pos.y = 0xa8;
    CellActor_SetSurfacePosition(actors[ACTOR_MENU], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_MENU], 0);
    pos.x = 0xd0;
    pos.y = 0xa8;
    CellActor_SetSurfacePosition(actors[ACTOR_EXIT], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_EXIT], 0);
    pos.x = 0xe8;
    pos.y = 0xa8;
    CellActor_SetSurfacePosition(actors[ACTOR_RETURN], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_RETURN], 1);
    pos.x = 0xb0;
    pos.y = 0xa8;
    CellActor_SetSurfacePosition(actors[ACTOR_RIGHT], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_RIGHT], 5);
    pos.x = 0x20;
    pos.y = 0xa8;
    CellActor_SetSurfacePosition(actors[ACTOR_LEFT], &pos, 0);
    CellActor_SetSequence(actors[ACTOR_LEFT], 4);
}

static void MedalBoxApp_InitWindows(MedalBoxApp *work) {
    BmpWindow_InitAllocator(work->heapId);
    work->windows[WINDOW_NAMES] = BmpWindow_CreateDynamic(MedalBoxApp_GetBG(BG_MAIN_TEXT), 0, 0, 32, 24, 15, 1);
    BmpWindow_FlushMap(work->windows[WINDOW_NAMES]);
    work->windows[WINDOW_INFO] = BmpWindow_CreateDynamic(MedalBoxApp_GetBG(BG_SUB_TEXT), 0, 0, 32, 24, 15, 1);
    BmpWindow_FlushMap(work->windows[WINDOW_INFO]);
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_MAIN_TEXT));
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_SUB_TEXT));
    PrintWindow_Init(&work->printWindows[WINDOW_NAMES], work->windows[WINDOW_NAMES]);
    PrintWindow_Init(&work->printWindows[WINDOW_INFO], work->windows[WINDOW_INFO]);
}

static void MedalBoxApp_FreeWindows(MedalBoxApp *work) {
    BmpWindow_Free(work->windows[WINDOW_NAMES]);
    BmpWindow_Free(work->windows[WINDOW_INFO]);
}

static void MedalBoxApp_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

// Starts at the column of the medal the cursor was on the last time
static void MedalBoxApp_InitColumn(MedalBoxApp *work) {
    u8 medal = GameData_GetMedalBoxCursorMedal(work->param->gameData);
    int index = MedalBoxDataSystem_FindMedal(&work->data, medal);

    if (medal != MEDAL_NONE) {
        work->column = index / MEDALBOX_COLUMN_SIZE;
    } else {
        work->column = 0;
    }
    MedalBoxApp_DrawColumns(work, TRUE, TRUE);
}

// Shows a column of the box as one of the shown columns: its medals and their numbers and, for the middle column
// of VIEW_NAMES, their names and the mark of the favorite medal
static void MedalBoxApp_DrawColumn(MedalBoxApp *work, u8 column, u8 shown, BOOL names) {
    BOOL favorite = FALSE;
    MedalBoxColumn *medals = &work->shown[shown];
    int i;

    MedalBoxDataSystem_GetColumn(&work->data, medals, column);
    for (i = 0; i < MEDALBOX_COLUMN_SIZE; i++) {
        u8 actor = i + shown * MEDALBOX_COLUMN_SIZE;

        if (i < medals->count) {
            int number;
            int divisor;
            int window;
            int j;

            switch (medals->medals[i]->status) {
            case MEDAL_STATUS_OBTAINED:
                CellActor_SetSequence(work->actors[ACTOR_MEDAL + actor], medals->medals[i]->sequence);
                break;
            case MEDAL_STATUS_DISCOVERED:
                // A hint medal is the cell's last sequence
                CellActor_SetSequence(work->actors[ACTOR_MEDAL + actor],
                                      CellActor_GetSequenceCount(work->actors[ACTOR_MEDAL + actor]) - 1);
                break;
            }
            if (shown == 1 && work->view == VIEW_NAMES) {
                if (names == TRUE) {
                    MedalBoxEntry *medal = medals->medals[i];

                    if (medal->status == MEDAL_STATUS_OBTAINED) {
                        MedalBoxApp_PrintName(work, medal->id, actor % MEDALBOX_COLUMN_SIZE);
                    } else {
                        MedalBoxApp_PrintName(work, MEDAL_NAME_NONE, actor % MEDALBOX_COLUMN_SIZE);
                    }
                }
                if (work->data.favoriteMedal == medals->medals[i]->id && work->view == VIEW_NAMES) {
                    CellActorPosition pos;

                    MedalBoxApp_GetFavoritePosition(actor % MEDALBOX_COLUMN_SIZE, &pos);
                    CellActor_SetSurfacePosition(work->actors[ACTOR_FAVORITE], &pos, 0);
                    CellActor_SetVisible(work->actors[ACTOR_FAVORITE], TRUE);
                    favorite = TRUE;
                }
            }
            // The medal's place in the order, in three digits, highlighted for the favorite medal
            number = actor % MEDALBOX_COLUMN_SIZE + column * MEDALBOX_COLUMN_SIZE + 1;
            divisor = 100;
            for (j = 0; j < 3; j++) {
                int digit = number / divisor;
                int x = sMedalBoxNumberPosition[i].x + shown * 10 - (2 - j);
                int y = sMedalBoxNumberPosition[i].y;
                u8 palette = 8;

                if (work->data.favoriteMedal != medals->medals[i]->id) {
                    palette = 0;
                }
                if (digit == 0) {
                    GFL_BGSystemFillScriptArea(MedalBoxApp_GetBG(BG_MAIN_NUMBER), 10, x, y, 1, 1, palette);
                } else {
                    GFL_BGSystemFillScriptArea(MedalBoxApp_GetBG(BG_MAIN_NUMBER), digit, x, y, 1, 1, palette);
                }
                number -= digit * divisor;
                divisor /= 10;
            }
            window = MedalBoxApp_GetWindowActor(actor);
            CellActor_SetVisible(work->actors[ACTOR_MEDAL + actor], TRUE);
            CellActor_SetVisible(work->actors[window], TRUE);
        } else {
            int window = MedalBoxApp_GetWindowActor(actor);
            int j;

            CellActor_SetVisible(work->actors[ACTOR_MEDAL + actor], FALSE);
            CellActor_SetVisible(work->actors[window], FALSE);
            for (j = 0; j < 3; j++) {
                GFL_BGSystemFillScriptArea(MedalBoxApp_GetBG(BG_MAIN_NUMBER), 10,
                                           sMedalBoxNumberPosition[i].x + shown * 10 - (2 - j),
                                           sMedalBoxNumberPosition[i].y, 1, 1, 0);
            }
        }
    }
    if (!favorite && work->view == VIEW_NAMES && shown == 1) {
        CellActor_SetVisible(work->actors[ACTOR_FAVORITE], FALSE);
    }
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_MAIN_NUMBER));
}

// Where a medal's actor goes, with the second shown column at the screen's left edge
static void MedalBoxApp_GetMedalPosition(int index, CellActorPosition *pos) {
    pos->x = sMedalBoxMedalPosition[index % MEDALBOX_COLUMN_SIZE].x + (index / MEDALBOX_COLUMN_SIZE - 1) * COLUMN_WIDTH;
    pos->y = sMedalBoxMedalPosition[index % MEDALBOX_COLUMN_SIZE].y;
}

static void MedalBoxApp_GetFavoritePosition(int slot, CellActorPosition *pos) {
    pos->x = sMedalBoxFavoritePosition[slot].x;
    pos->y = sMedalBoxFavoritePosition[slot].y;
}

static int MedalBoxApp_GetWindowActor(int index) {
    return ACTOR_MEDAL_WINDOW + index;
}

// Lets a shine run over the touch screen every now and then
static void MedalBoxApp_UpdateBGScroll(MedalBoxApp *work) {
    switch (work->seq) {
    case SEQUENCE_START:
    case SEQUENCE_MAIN:
    case SEQUENCE_SCROLL:
    case SEQUENCE_SLIDER:
    case SEQUENCE_SORT:
    case SEQUENCE_CHANGE_VIEW:
    case SEQUENCE_RETURN:
    case SEQUENCE_EXIT:
        if (work->shining == TRUE) {
            if (GFL_BGSystemGetBGOffsetX(MedalBoxApp_GetBG(BG_MAIN_MESSAGE)) <= -0x200) {
                work->shineWait = GFL_RandomMTRange(40) + 100;
                work->shining = FALSE;
                GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), BG_MOVE_SET_X, 0);
            } else {
                GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), BG_MOVE_LEFT, 10);
            }
        } else {
            work->shineWait--;
            if (work->shineWait <= 0) {
                work->shining = TRUE;
            }
        }
        break;
    }
}

static void MedalBoxApp_SetSequence(MedalBoxApp *work, int seq) {
    work->seq = seq;
    work->subSequence = 0;
    work->dragging = FALSE;
}

static void MedalBoxApp_InitPrint(MedalBoxApp *work) {
    work->stream = NULL;
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 1, 0);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->keyCursor = KeyCursor_Create(15, TRUE, TRUE, work->heapId);
}

// Runs the message, which a button or a touch ends once it is printed
static void MedalBoxApp_UpdatePrint(MedalBoxApp *work) {
    GFL_TCBExManagerUpdate(work->tcbManager);
    if (work->stream != NULL) {
        KeyCursor_Update(work->keyCursor, work->stream, work->messageWindow);
        if (AppPrintSystemCommon_Update(&work->printCommon, work->stream) == TRUE) {
            if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Delete(work->stream);
                work->stream = NULL;
            } else {
                KeyCursor_Draw(work->keyCursor, BmpWindow_GetBitmap(work->messageWindow), 15);
                BmpWindow_FlushChar(work->messageWindow);
            }
        }
    }
}

static void MedalBoxApp_FreePrint(MedalBoxApp *work) {
    KeyCursor_Free(work->keyCursor);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    work->printQueue = NULL;
    GFL_TCBExManagerFree(work->tcbManager);
}

static int MedalBoxApp_GetBG(int index) {
    return sMedalBoxBGs[index].bg;
}

enum {
    START_STEP_INIT,
    START_STEP_FADE_IN,
    START_STEP_UNCOVER,
};

// Fades in, then lets the cover slide off the medals while the case comes down on the top screen
static BOOL MedalBoxApp_SequenceStart(MedalBoxApp *work) {
    switch (work->subSequence) {
    case START_STEP_INIT: {
        CellActorPosition pos;

        GFL_FadeSet(3, 16, 0, 0);
        pos.x = 0x2c;
        pos.y = 0x46 - (work->caseY >> FX32_SHIFT);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_CASE), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_CASE_BACK), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_TEXT), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
        CellActor_SetSurfacePosition(work->actors[ACTOR_INFO_MEDAL], &pos, 1);
        work->subSequence++;
        break;
    }
    case START_STEP_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            GFL_SoundSEPlay(SEQ_SE_MD_01);
            work->subSequence++;
        }
        break;
    case START_STEP_UNCOVER: {
        CellActorPosition coverPosition;
        CellActorPosition pos;
        BOOL coverDone = FALSE;
        BOOL caseDone = FALSE;

        work->coverX -= FX32_CONST(4);
        coverPosition.x = (work->coverX >> FX32_SHIFT) + 0x80;
        coverPosition.y = 0x60;
        if (coverPosition.x < -0x50) {
            coverDone = TRUE;
            work->coverX = FX32_CONST(-0x50);
            coverPosition.x = (work->coverX >> FX32_SHIFT) + 0x80;
            coverPosition.y = 0x60;
        }
        work->caseY += FX32_CONST(5);
        if (work->caseY > 0) {
            work->caseY = 0;
            caseDone = TRUE;
        }
        CellActor_SetSurfacePosition(work->actors[ACTOR_COVER], &coverPosition, 0);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_CASE), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_CASE_BACK), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_SUB_TEXT), BG_MOVE_SET_Y, work->caseY >> FX32_SHIFT);
        pos.x = 0x2c;
        pos.y = 0x46 - (work->caseY >> FX32_SHIFT);
        CellActor_SetSurfacePosition(work->actors[ACTOR_INFO_MEDAL], &pos, 1);
        if (coverDone && caseDone) {
            // The first time, a manual falls out of the case
            if (MedalBox_IsManualShown(work->medalBox) == TRUE) {
                MedalBoxApp_RestoreCursor(work);
                MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
            } else {
                MedalBoxApp_SetSequence(work, SEQUENCE_MANUAL);
            }
        }
        break;
    }
    }
    return FALSE;
}

// Puts the cursor on the medal it was on the last time, if the keys are in use
static void MedalBoxApp_RestoreCursor(MedalBoxApp *work) {
    if (!GCTX_HIDIsUsingTouch()) {
        u8 medal = GameData_GetMedalBoxCursorMedal(work->param->gameData);
        int index = MedalBoxDataSystem_FindMedal(&work->data, medal);

        if (medal != MEDAL_NONE) {
            MedalBoxApp_SetCursor(work, index % MEDALBOX_COLUMN_SIZE, TRUE);
        } else {
            MedalBoxApp_SetCursor(work, 0, TRUE);
        }
    }
}

static BOOL MedalBoxApp_SequenceMain(MedalBoxApp *work) {
    if (!work->printing) {
        MedalBoxApp_HandleInput(work);
    }
    MedalBoxApp_UpdateSparkles(work);
    BlinkPaletteAnim_Main(work->blinkAnim);
    return FALSE;
}

static void MedalBoxApp_HandleInput(MedalBoxApp *work) {
    u32 pressed = GCTX_HIDGetPressedKeys();
    u32 typed = GCTX_HIDGetTypedKeys();
    u32 held = GCTX_HIDGetHeldKeys();

    MedalBoxApp_StartDrag(work);
    MedalBoxApp_UpdateDrag(work);
    // A drag of the medals scrolls them by a column
    if (work->drag < -20) {
        MedalBoxApp_SetScrollSpeed(work, FX32_CONST(7));
        MedalBoxApp_SetScrollCount(work, 1);
        MedalBoxApp_SetScrollDirection(work, -1);
        MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
        work->drag = 0;
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    }
    if (work->drag > 20) {
        MedalBoxApp_SetScrollSpeed(work, FX32_CONST(7));
        MedalBoxApp_SetScrollCount(work, 1);
        MedalBoxApp_SetScrollDirection(work, 1);
        MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
        work->drag = 0;
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    }
    if (work->view == VIEW_NAMES) {
        TouchRect rects[MEDALBOX_COLUMN_SIZE + 1];
        int hit;

        MedalBoxApp_GetFavoriteRects(work, rects);
        hit = GFL_HIDGetTouchPressedRect(rects);
        if (hit != -1) {
            u8 column = MedalBoxApp_GetCursorColumn(work);

            if (work->shown[column].count > hit) {
                MedalBoxEntry *medal = work->shown[column].medals[hit];

                if (medal->status == MEDAL_STATUS_OBTAINED) {
                    if (medal->id != work->data.favoriteMedal) {
                        MedalBoxApp_SetFavorite(work, medal->id, FAVORITE_SET);
                    } else {
                        MedalBoxApp_SetFavorite(work, medal->id, FAVORITE_REMOVED);
                    }
                    MedalBoxApp_SetCursor(work, hit, FALSE);
                    MedalBoxApp_SetSequence(work, SEQUENCE_FAVORITE);
                    GCTX_HIDSetUsingTouch(TRUE);
                    return;
                }
                MedalBoxApp_SetCursor(work, hit, FALSE);
                MedalBoxApp_SetFavorite(work, 0, FAVORITE_HINT);
                MedalBoxApp_SetSequence(work, SEQUENCE_FAVORITE);
                GCTX_HIDSetUsingTouch(TRUE);
                return;
            }
        }
    }
    if (pressed & PAD_BUTTON_X) {
        MedalBoxApp_SetSequence(work, SEQUENCE_EXIT);
        GCTX_HIDSetUsingTouch(FALSE);
        return;
    }
    if (pressed & PAD_BUTTON_B) {
        MedalBoxApp_SetSequence(work, SEQUENCE_RETURN);
        GCTX_HIDSetUsingTouch(FALSE);
        return;
    }
    switch (GFL_HIDGetTouchPressedRect(sMedalBoxButtonRects)) {
    case BUTTON_MENU:
        MedalBoxApp_SetSequence(work, SEQUENCE_MENU);
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    case BUTTON_LEFT:
        MedalBoxApp_SetScrollSpeed(work, FX32_CONST(7));
        MedalBoxApp_SetScrollCount(work, 1);
        MedalBoxApp_SetScrollDirection(work, -1);
        MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    case BUTTON_RIGHT:
        MedalBoxApp_SetScrollSpeed(work, FX32_CONST(7));
        MedalBoxApp_SetScrollCount(work, 1);
        MedalBoxApp_SetScrollDirection(work, 1);
        MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    case BUTTON_RETURN:
        MedalBoxApp_SetSequence(work, SEQUENCE_RETURN);
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    case BUTTON_EXIT:
        MedalBoxApp_SetSequence(work, SEQUENCE_EXIT);
        GCTX_HIDSetUsingTouch(TRUE);
        return;
    default: {
        TouchRect sliderRects[] = { { 0xa8, 0xc9, 0x3c, 0xac }, { TOUCH_RECT_END, 0, 0, 0 } };

        if (GFL_HIDGetTouchHeldRect(sliderRects) == 0) {
            u32 x;
            u32 y;

            if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
                if (x < SLIDER_X) {
                    work->sliderX = 0;
                } else if (x - SLIDER_X > SLIDER_WIDTH) {
                    work->sliderX = SLIDER_WIDTH;
                } else {
                    work->sliderX = x - SLIDER_X;
                }
                MedalBoxApp_SetSequence(work, SEQUENCE_SLIDER);
                GCTX_HIDSetUsingTouch(TRUE);
                return;
            }
        } else {
            if (pressed & PAD_BUTTON_START) {
                MedalBoxApp_SetSequence(work, SEQUENCE_MENU);
                GCTX_HIDSetUsingTouch(FALSE);
                return;
            }
            if (MedalBoxApp_HandleKeys(work)) {
                return;
            }
        }
        break;
    }
    }
}

// A touch starts a drag, on the medals only while the names are beside them
static void MedalBoxApp_StartDrag(MedalBoxApp *work) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) && !work->dragging) {
        if (work->view == VIEW_NAMES) {
            if (x < COLUMN_WIDTH) {
                work->dragging = TRUE;
                work->touchX = x;
            }
        } else {
            work->dragging = TRUE;
            work->touchX = x;
        }
    }
    if (!GFL_HIDIsTouchHeld()) {
        work->dragging = FALSE;
    }
}

static BOOL MedalBoxApp_UpdateDrag(MedalBoxApp *work) {
    u32 x;
    u32 y;

    if (work->dragging && GFL_HIDGetTouchHeldPoint(&x, &y)) {
        work->drag += work->touchX - x;
        work->touchX = x;
        if (work->view == VIEW_NAMES && x > COLUMN_WIDTH) {
            work->dragging = FALSE;
        }
    }
    return FALSE;
}

enum {
    SCROLL_STEP_START,
    SCROLL_STEP_MOVE,
    SCROLL_STEP_FINISH,
};

// Scrolls the columns by scrollCount columns
static BOOL MedalBoxApp_SequenceScroll(MedalBoxApp *work) {
    switch (work->subSequence) {
    case SCROLL_STEP_START:
        MedalBoxApp_ClearNames(work);
        MedalBoxApp_SetCursorMode(work, CURSOR_HIDDEN, 0xff);
        if (work->scrollDirection == 1) {
            CellActor_SetSequence(work->actors[ACTOR_RIGHT], 13);
            CellActor_SetAutoAnim(work->actors[ACTOR_RIGHT], TRUE);
        } else {
            CellActor_SetSequence(work->actors[ACTOR_LEFT], 12);
            CellActor_SetAutoAnim(work->actors[ACTOR_LEFT], TRUE);
        }
        GFL_SoundSEPlay(SEQ_SE_MD_02);
        work->subSequence++;
        // fallthrough
    case SCROLL_STEP_MOVE:
        if (MedalBoxApp_Scroll(work, work->scrollSpeed * work->scrollDirection)) {
            work->scrollCount--;
            if (work->scrollCount <= 0) {
                work->subSequence++;
            } else {
                GFL_SoundSEPlay(SEQ_SE_MD_02);
            }
        }
        break;
    case SCROLL_STEP_FINISH: {
        u8 top = work->cursor / MEDALBOX_COLUMN_SIZE * MEDALBOX_COLUMN_SIZE;
        CellActorPosition pos;

        if (!GCTX_HIDIsUsingTouch()) {
            switch (work->cursorEdge) {
            case CURSOR_EDGE_NONE:
                MedalBoxApp_SetCursor(work, work->cursor, TRUE);
                break;
            case CURSOR_EDGE_TOP:
                MedalBoxApp_SetCursor(work, top, TRUE);
                break;
            case CURSOR_EDGE_BOTTOM:
                MedalBoxApp_SetCursor(work, top + MEDALBOX_COLUMN_SIZE - 1, TRUE);
                break;
            }
        } else {
            work->previousCursor = work->cursor;
            MedalBoxApp_SetCursorMode(work, CURSOR_TOUCH, 0xff);
        }
        work->cursorEdge = CURSOR_EDGE_NONE;
        work->scrollCount = 1;
        work->sliderX = FX_Mul(FX_Div(work->column << FX32_SHIFT, (work->data.columnCount - 1) << FX32_SHIFT),
                               FX32_CONST(SLIDER_WIDTH)) >>
                        FX32_SHIFT;
        pos.x = work->sliderX + SLIDER_X;
        pos.y = SLIDER_Y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_SLIDER], &pos, 0);
        MedalBoxApp_FlushNames(work);
        MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
        break;
    }
    }
    return FALSE;
}

static void MedalBoxApp_SetScrollDirection(MedalBoxApp *work, int dir) {
    work->scrollDirection = dir;
}

// Moves the columns, and returns whether they went a whole column, which then is the next one
static BOOL MedalBoxApp_Scroll(MedalBoxApp *work, fx32 speed) {
    BOOL done = FALSE;

    work->scrollX += speed;
    if (MATH_ABS(work->scrollX >> FX32_SHIFT) >= COLUMN_WIDTH) {
        if (work->column == 0 && work->scrollDirection < 0) {
            work->column = work->data.columnCount - 1;
        } else {
            work->column += work->scrollDirection;
            work->column %= (u32)work->data.columnCount;
        }
        work->scrollX = 0;
        done = TRUE;
        MedalBoxApp_DrawColumns(work, TRUE, FALSE);
    }
    MedalBoxApp_MoveMedals(work);
    MedalBoxApp_MoveSparkles(work, speed >> FX32_SHIFT);
    return done;
}

static void MedalBoxApp_MoveMedals(MedalBoxApp *work) {
    int x = work->scrollX >> FX32_SHIFT;
    s16 actorX;
    int bgX;
    CellActorPosition pos;
    int i;

    bgX = x + COLUMN_WIDTH;
    actorX = x;
    for (i = 0; i < MEDAL_ACTOR_COUNT; i++) {
        MedalBoxApp_GetMedalPosition(i, &pos);
        pos.x -= actorX;
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_NUMBER), BG_MOVE_SET_X, bgX);
        CellActor_SetSurfacePosition(work->actors[ACTOR_MEDAL + i], &pos, 0);
        CellActor_SetSurfacePosition(work->actors[MedalBoxApp_GetWindowActor(i)], &pos, 0);
    }
}

static void MedalBoxApp_MoveSparkles(MedalBoxApp *work, s16 x) {
    int i;

    for (i = 0; i < SPARKLE_COUNT; i++) {
        if (CellActor_IsAnimActive(work->actors[ACTOR_SPARKLE + i]) == TRUE) {
            CellActorPosition pos;

            CellActor_GetSurfacePosition(work->actors[ACTOR_SPARKLE + i], &pos, 0);
            pos.x -= x;
            CellActor_SetSurfacePosition(work->actors[ACTOR_SPARKLE + i], &pos, 0);
        }
    }
}

// Shows the columns around the current one, and puts the slider where it is
static void MedalBoxApp_DrawColumns(MedalBoxApp *work, BOOL names, BOOL slider) {
    int count;
    int i;

    if (work->view == VIEW_NAMES) {
        count = SHOWN_NAMES;
    } else if (work->view == VIEW_COLUMNS) {
        count = SHOWN_ALL;
    }
    if (names) {
        MedalBoxApp_ClearNames(work);
    }
    CellActor_SetVisible(work->actors[ACTOR_FAVORITE], FALSE);
    for (i = 0; i < count; i++) {
        int column = work->column + i - 1;

        if (column < 0) {
            MedalBoxApp_DrawColumn(work, work->data.columnCount - 1, i, names);
        } else if (column >= work->data.columnCount) {
            MedalBoxApp_DrawColumn(work, column % work->data.columnCount, i, names);
        } else {
            MedalBoxApp_DrawColumn(work, column, i, names);
        }
    }
    if (names) {
        MedalBoxApp_FlushNames(work);
    }
    if (slider == TRUE) {
        CellActorPosition pos;

        work->sliderX = FX_Mul(FX_Div(work->column << FX32_SHIFT, (work->data.columnCount - 1) << FX32_SHIFT),
                               FX32_CONST(SLIDER_WIDTH)) >>
                        FX32_SHIFT;
        pos.x = work->sliderX + SLIDER_X;
        pos.y = SLIDER_Y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_SLIDER], &pos, 0);
    }
}

static void MedalBoxApp_PrintName(MedalBoxApp *work, u32 medal, u8 slot) {
    u16 color = MedalBoxApp_GetNameColor();

    if (work->view == VIEW_NAMES) {
        StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_MEDAL_NAMES], medal);

        PrintWindow_Print(&work->printWindows[WINDOW_NAMES], work->printQueue, sMedalBoxNamePosition[slot].x,
                          sMedalBoxNamePosition[slot].y, str, work->font, color);
        GFL_StringBufFree(str);
    }
}

static void MedalBoxApp_FlushNames(MedalBoxApp *work) {
    BmpWindow_FlushChar(work->windows[WINDOW_NAMES]);
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_MAIN_TEXT));
}

// Draws the top screen: a medal with its name, date and description, or the goal of the rank without one
static void MedalBoxApp_DrawInfo(MedalBoxApp *work, MedalBoxEntry *medal, BOOL show) {
    u16 color;
    u32 obtained;
    u32 total;
    int rank;
    WordSet *wordSet;
    CellActor *actor;
    StringBuf *str;
    StringBuf *buf;
    u8 goal;

    color = MedalBoxApp_GetInfoColor();
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    rank = MedalBox_GetRank(work->medalBox);
    actor = work->actors[ACTOR_INFO_MEDAL];
    if (show == TRUE) {
        if (medal->status == MEDAL_STATUS_OBTAINED) {
            CellActor_SetSequence(actor, medal->sequence);
        } else {
            CellActor_SetSequence(actor, CellActor_GetSequenceCount(actor) - 1);
        }
        CellActor_SetVisible(actor, TRUE);
    } else {
        CellActor_SetVisible(actor, FALSE);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_INFO]), color & 0x1f);
    if (show == FALSE && rank != MEDAL_RANK_MAX) {
        StringBuf *str =
            GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_MedalCollectionGoal);

        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 8, 8, str, work->font, color);
        GFL_StringBufFree(str);
    }
    if (show == TRUE) {
        if (medal->status == MEDAL_STATUS_OBTAINED) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_MedalsCollected);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_HintMedals);
        }
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 8, 8, str, work->font, color);
        GFL_StringBufFree(str);
    }
    obtained = MedalBox_GetObtainedCount(work->medalBox, FALSE);
    total = MedalBox_GetObtainedCount(work->medalBox, TRUE);
    goal = MedalBox_GetNextRankRequirement(work->medalBox) + 1;
    if (show == TRUE) {
        buf = GFL_StringBufCreate(20, work->heapId);
        str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_Empty_2);
        if (medal->status == MEDAL_STATUS_OBTAINED) {
            WordSetNumber(wordSet, 0, obtained, 3, 1, TRUE);
            WordSetNumber(wordSet, 1, total, 3, 1, TRUE);
        } else {
            WordSetNumber(wordSet, 0, total - obtained, 3, 1, TRUE);
            WordSetNumber(wordSet, 1, total, 3, 1, TRUE);
        }
        GFL_WordSetFormatStringBuffer(wordSet, buf, str);
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 200, 8, buf, work->font, color);
        GFL_StringBufFree(str);
        GFL_StringBufFree(buf);
    }
    if (show == FALSE && rank != MEDAL_RANK_MAX) {
        StringBuf *buf = GFL_StringBufCreate(20, work->heapId);
        StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_Empty);

        WordSetNumber(wordSet, 0, goal, 3, 1, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, buf, format);
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 200, 8, buf, work->font, color);
        GFL_StringBufFree(format);
        GFL_StringBufFree(buf);
    }
    if (show == TRUE) {
        u32 width;

        if (medal->status == MEDAL_STATUS_OBTAINED) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_MEDAL_NAMES], medal->id);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_MEDAL_NAMES], MEDAL_NAME_NONE);
        }
        width = GFL_FontGetBlockWidth(str, work->font, 0);
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 232 - width, 48, str, work->font, color);
        GFL_StringBufFree(str);
    }
    if (show == TRUE) {
        StringBuf *buf = GFL_StringBufCreate(30, work->heapId);
        StringBuf *format;

        WordSetNumber(wordSet, 0, medal->year, 2, 2, TRUE);
        WordSetNumber(wordSet, 1, medal->month, 3, 0, TRUE);
        WordSetNumber(wordSet, 2, medal->day, 3, 0, TRUE);
        if (medal->status == MEDAL_STATUS_OBTAINED) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_DateObtained);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_DateReceived);
        }
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 232, 80, str, work->font, color);
        GFL_StringBufFree(str);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_20);
        GFL_WordSetFormatStringBuffer(wordSet, buf, format);
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 232, 96, buf, work->font, color);
        GFL_StringBufFree(format);
        GFL_StringBufFree(buf);
    }
    if (show == TRUE) {
        if (medal->status == MEDAL_STATUS_OBTAINED) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_MEDAL_DESCRIPTIONS], medal->id);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_MEDAL_HINTS], medal->id);
        }
        PrintWindow_Print(&work->printWindows[WINDOW_INFO], work->printQueue, 20, 128, str, work->font, color);
        GFL_StringBufFree(str);
    }
    if (show == FALSE && rank == MEDAL_RANK_MAX) {
        BmpWindow_FlushChar(work->windows[WINDOW_INFO]);
        GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_SUB_TEXT));
    }
    GFL_WordSetSystemFree(wordSet);
    // The medal has been looked at now
    if (show == TRUE) {
        MedalBox_SetMedalNotSpecial(work->medalBox, medal->id);
    }
}

static void MedalBoxApp_ClearNames(MedalBoxApp *work) {
    u16 color = MedalBoxApp_GetNameColor();

    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_NAMES]), 0);
    BmpWindow_FlushChar(work->windows[WINDOW_NAMES]);
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_MAIN_TEXT));
}

static u16 MedalBoxApp_GetNameColor(void) {
    return COLOR_NAME;
}

static u16 MedalBoxApp_GetInfoColor(void) {
    return COLOR_INFO;
}

// The medals of the three columns on the screen
static void MedalBoxApp_GetMedalRects(MedalBoxApp *work, TouchRect *rects) {
    CellActorPosition pos;
    u8 i;

    for (i = 0; i < 3 * MEDALBOX_COLUMN_SIZE; i++) {
        MedalBoxApp_GetMedalPosition(i + MEDALBOX_COLUMN_SIZE, &pos);
        rects[i].top = pos.y - 16;
        rects[i].bottom = pos.y + 16;
        rects[i].left = pos.x - 24;
        rects[i].right = pos.x + 24;
    }
    rects[i].top = TOUCH_RECT_END;
    rects[i].bottom = 0;
    rects[i].left = 0;
    rects[i].right = 0;
}

static void MedalBoxApp_GetNameRects(MedalBoxApp *work, TouchRect *rects) {
    int i;

    for (i = 0; i < MEDALBOX_COLUMN_SIZE; i++) {
        u8 x = sMedalBoxNamePosition[i].x;
        u8 y = sMedalBoxNamePosition[i].y;

        rects[i].top = y;
        rects[i].bottom = y + 24;
        rects[i].left = x;
        rects[i].right = x + 120;
    }
    rects[i].top = TOUCH_RECT_END;
    rects[i].bottom = 0;
    rects[i].left = 0;
    rects[i].right = 0;
}

static void MedalBoxApp_GetFavoriteRects(MedalBoxApp *work, TouchRect *rects) {
    CellActorPosition pos;
    u8 i;

    for (i = 0; i < MEDALBOX_COLUMN_SIZE; i++) {
        MedalBoxApp_GetFavoritePosition(i, &pos);
        rects[i].top = pos.y - 16;
        rects[i].bottom = pos.y + 16;
        rects[i].left = pos.x - 16;
        rects[i].right = pos.x + 16;
    }
    rects[i].top = TOUCH_RECT_END;
    rects[i].bottom = 0;
    rects[i].left = 0;
    rects[i].right = 0;
}

static void MedalBoxApp_GetCursorPosition(MedalBoxApp *work, u8 cursor, CellActorPosition *pos) {
    MedalBoxApp_GetMedalPosition(cursor + MEDALBOX_COLUMN_SIZE, pos);
    pos->y -= 4;
}

// Moves the cursor with the keys or a touch of a medal or a name. Returns whether anything was done
static BOOL MedalBoxApp_HandleKeys(MedalBoxApp *work) {
    u32 pressed = GCTX_HIDGetPressedKeys();
    u32 typed = GCTX_HIDGetTypedKeys();
    u32 held = GCTX_HIDGetHeldKeys();
    u8 column = MedalBoxApp_GetCursorColumn(work);
    u8 slot = MedalBoxApp_GetCursorSlot(work);
    u8 cursor;
    int hit;

    if (work->view == VIEW_NAMES) {
        TouchRect rects[MEDALBOX_COLUMN_SIZE + 1];

        MedalBoxApp_GetNameRects(work, rects);
        hit = GFL_HIDGetTouchPressedRect(rects);
        if (hit != -1) {
            GCTX_HIDSetUsingTouch(TRUE);
            MedalBoxApp_SetCursor(work, hit, TRUE);
            return TRUE;
        }
    }
    {
        TouchRect rects[3 * MEDALBOX_COLUMN_SIZE + 1];

        MedalBoxApp_GetMedalRects(work, rects);
        hit = GFL_HIDGetTouchPressedRect(rects);
        if (hit != -1) {
            GCTX_HIDSetUsingTouch(TRUE);
            MedalBoxApp_SetCursor(work, hit, TRUE);
            return TRUE;
        }
    }
    cursor = work->cursor;
    // The first key brings the cursor back
    if (work->cursorMode == CURSOR_TOUCH) {
        if ((pressed & PAD_KEY_UP) || (pressed & PAD_KEY_DOWN) || (pressed & PAD_KEY_LEFT) ||
            (pressed & PAD_KEY_RIGHT) || (pressed & PAD_BUTTON_L) || (pressed & PAD_BUTTON_R) ||
            (pressed & PAD_BUTTON_A)) {
            GCTX_HIDSetUsingTouch(FALSE);
            MedalBoxApp_SetCursor(work, work->previousCursor, TRUE);
            work->previousCursor = 0;
            return TRUE;
        }
    } else if (typed & PAD_KEY_UP) {
        if (cursor == 0) {
            MedalBoxApp_SetCursorEdge(work, CURSOR_EDGE_BOTTOM);
            MedalBoxApp_ScrollLeft(work);
            return TRUE;
        }
        GCTX_HIDSetUsingTouch(FALSE);
        MedalBoxApp_SetCursor(work, cursor - 1, TRUE);
        return TRUE;
    } else if (typed & PAD_KEY_DOWN) {
        if (work->view == VIEW_NAMES && cursor == MEDALBOX_COLUMN_SIZE - 1) {
            MedalBoxApp_SetCursorEdge(work, CURSOR_EDGE_TOP);
            MedalBoxApp_ScrollRight(work);
            return TRUE;
        }
        if (work->view == VIEW_COLUMNS && cursor == 3 * MEDALBOX_COLUMN_SIZE - 1) {
            MedalBoxApp_SetCursorEdge(work, CURSOR_EDGE_TOP);
            MedalBoxApp_ScrollRight(work);
            return TRUE;
        }
        GCTX_HIDSetUsingTouch(FALSE);
        MedalBoxApp_SetCursor(work, cursor + 1, TRUE);
        return TRUE;
    } else if (typed & PAD_KEY_RIGHT) {
        column = MedalBoxApp_GetCursorColumn(work);
        if ((work->view == VIEW_NAMES && column == 1) || (work->view == VIEW_COLUMNS && column == 3)) {
            MedalBoxApp_ScrollRight(work);
            return TRUE;
        }
        MedalBoxApp_SetCursor(work, cursor + MEDALBOX_COLUMN_SIZE, TRUE);
        return TRUE;
    } else if (typed & PAD_KEY_LEFT) {
        if (MedalBoxApp_GetCursorColumn(work) == 1) {
            MedalBoxApp_ScrollLeft(work);
            return TRUE;
        }
        MedalBoxApp_SetCursor(work, cursor - MEDALBOX_COLUMN_SIZE, TRUE);
        return TRUE;
    } else if (typed & PAD_BUTTON_R) {
        MedalBoxApp_SetScrollSpeed(work, FX32_CONST(20));
        MedalBoxApp_SetScrollCount(work, 3);
        MedalBoxApp_SetScrollDirection(work, 1);
        MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
        GCTX_HIDSetUsingTouch(FALSE);
        return TRUE;
    } else if (typed & PAD_BUTTON_L) {
        MedalBoxApp_SetScrollSpeed(work, FX32_CONST(20));
        MedalBoxApp_SetScrollCount(work, 3);
        MedalBoxApp_SetScrollDirection(work, -1);
        MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
        GCTX_HIDSetUsingTouch(FALSE);
        return TRUE;
    } else if (pressed & PAD_BUTTON_A) {
        column = MedalBoxApp_GetCursorColumn(work);
        slot = MedalBoxApp_GetCursorSlot(work);
        if (work->shown[column].count > slot) {
            MedalBoxEntry *medal = work->shown[column].medals[slot];

            if (medal->status == MEDAL_STATUS_OBTAINED) {
                if (medal->id != work->data.favoriteMedal) {
                    MedalBoxApp_SetFavorite(work, medal->id, FAVORITE_SET);
                } else {
                    MedalBoxApp_SetFavorite(work, medal->id, FAVORITE_REMOVED);
                }
                MedalBoxApp_SetSequence(work, SEQUENCE_FAVORITE);
                GCTX_HIDSetUsingTouch(FALSE);
                return TRUE;
            }
            MedalBoxApp_SetFavorite(work, 0, FAVORITE_HINT);
            MedalBoxApp_SetSequence(work, SEQUENCE_FAVORITE);
            GCTX_HIDSetUsingTouch(TRUE);
            return TRUE;
        }
    }
    return FALSE;
}

static void MedalBoxApp_ScrollRight(MedalBoxApp *work) {
    MedalBoxApp_SetScrollSpeed(work, FX32_CONST(7));
    MedalBoxApp_SetScrollCount(work, 1);
    MedalBoxApp_SetScrollDirection(work, 1);
    MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
    GCTX_HIDSetUsingTouch(FALSE);
}

static void MedalBoxApp_ScrollLeft(MedalBoxApp *work) {
    MedalBoxApp_SetScrollSpeed(work, FX32_CONST(7));
    MedalBoxApp_SetScrollCount(work, 1);
    MedalBoxApp_SetScrollDirection(work, -1);
    MedalBoxApp_SetSequence(work, SEQUENCE_SCROLL);
    GCTX_HIDSetUsingTouch(FALSE);
}

// Puts the cursor on a medal and shows it on the top screen. With the names shown it stays in the middle column
static void MedalBoxApp_SetCursor(MedalBoxApp *work, u8 cursor, BOOL keys) {
    u8 prev = work->cursor;
    u8 column;
    u8 slot;
    MedalBoxEntry *medal;
    CellActorPosition pos;

    if (prev == cursor && work->cursorMode == CURSOR_SHOWN) {
        return;
    }
    work->cursor = cursor;
    column = MedalBoxApp_GetCursorColumn(work);
    slot = MedalBoxApp_GetCursorSlot(work);
    if (work->view == VIEW_NAMES && column != 1) {
        work->cursor = prev;
        return;
    }
    medal = work->shown[column].medals[slot];
    if (medal != NULL) {
        MedalBoxApp_GetCursorPosition(work, cursor, &pos);
        CellActor_SetSurfacePosition(work->actors[ACTOR_CURSOR], &pos, 0);
        MedalBoxApp_DrawInfo(work, medal, TRUE);
        MedalBoxApp_SetCursorMode(work, CURSOR_SHOWN, medal->id);
    } else {
        MedalBoxApp_GetCursorPosition(work, cursor, &pos);
        CellActor_SetSurfacePosition(work->actors[ACTOR_CURSOR], &pos, 0);
        MedalBoxApp_SetCursorMode(work, CURSOR_SHOWN, 0xff);
        MedalBoxApp_DrawInfo(work, medal, FALSE);
    }
}

// Shows or hides the cursor, and remembers its medal for the next time
static void MedalBoxApp_SetCursorMode(MedalBoxApp *work, int mode, u8 medal) {
    work->cursorMode = mode;
    GameData_SetMedalBoxCursorMedal(work->param->gameData, medal);
    switch (work->cursorMode) {
    case CURSOR_TOUCH:
        MedalBoxApp_DrawInfo(work, NULL, FALSE);
        CellActor_SetVisible(work->actors[ACTOR_CURSOR], FALSE);
        break;
    case CURSOR_HIDDEN:
        CellActor_SetVisible(work->actors[ACTOR_CURSOR], FALSE);
        break;
    case CURSOR_SHOWN:
        GFL_SoundSEPlay(SEQ_SE_MD_03);
        CellActor_SetVisible(work->actors[ACTOR_CURSOR], TRUE);
        break;
    }
}

// Lets the medals that were not looked at yet sparkle
static void MedalBoxApp_UpdateSparkles(MedalBoxApp *work) {
    CellActor **actors = work->actors;
    CellActorPosition pos;
    int i;

    for (i = 0; i < SPARKLE_COUNT; i++) {
        if (GFL_RandomMTRange(10) == 0 && !CellActor_IsAnimActive(actors[ACTOR_SPARKLE + i])) {
            u8 shown = GFL_RandomMTRange(4) + 1;
            MedalBoxColumn *medals = &work->shown[shown];
            u8 slot = GFL_RandomMTRange(MEDALBOX_COLUMN_SIZE);

            if (medals->count > slot) {
                if (!medals->medals[slot]->special) {
                    continue;
                }
                MedalBoxApp_GetMedalPosition(slot + shown * MEDALBOX_COLUMN_SIZE, &pos);
                pos.x -= (s16)(work->scrollX + (GFL_RandomMTRange(26) - 13));
                pos.y -= (s16)(work->scrollX + (GFL_RandomMTRange(26) - 13));
                CellActor_SetSequence(actors[ACTOR_SPARKLE + i], 4);
                CellActor_SetSurfacePosition(actors[ACTOR_SPARKLE + i], &pos, 0);
                CellActor_SetVisible(work->actors[ACTOR_SPARKLE + i], TRUE);
                CellActor_SetAutoAnim(actors[ACTOR_SPARKLE + i], TRUE);
            } else {
                CellActor_SetSequence(actors[ACTOR_SPARKLE + i], 4);
                CellActor_SetSurfacePosition(actors[ACTOR_SPARKLE + i], &pos, 0);
                CellActor_SetVisible(work->actors[ACTOR_SPARKLE + i], FALSE);
                CellActor_SetAutoAnim(actors[ACTOR_SPARKLE + i], TRUE);
            }
        }
    }
}

// The shown column the cursor is in, and its medal there
static u8 MedalBoxApp_GetCursorColumn(MedalBoxApp *work) {
    return work->cursor / MEDALBOX_COLUMN_SIZE + 1;
}

static u8 MedalBoxApp_GetCursorSlot(MedalBoxApp *work) {
    return work->cursor % MEDALBOX_COLUMN_SIZE;
}

static void MedalBoxApp_SetScrollCount(MedalBoxApp *work, int count) {
    work->scrollCount = count;
}

static void MedalBoxApp_SetCursorEdge(MedalBoxApp *work, int edge) {
    work->cursorEdge = edge;
}

static void MedalBoxApp_SetScrollSpeed(MedalBoxApp *work, u32 speed) {
    work->scrollSpeed = speed;
}

enum {
    EXIT_STEP_PRESS,
    EXIT_STEP_PRESS_WAIT,
    EXIT_STEP_FADE_OUT,
    EXIT_STEP_FADE_WAIT,
};

static BOOL MedalBoxApp_SequenceExit(MedalBoxApp *work) {
    CellActor *button = work->actors[ACTOR_EXIT];

    switch (work->subSequence) {
    case EXIT_STEP_PRESS:
        CellActor_SetSequence(button, 8);
        CellActor_SetAutoAnim(button, TRUE);
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        work->subSequence++;
        break;
    case EXIT_STEP_PRESS_WAIT:
        if (!CellActor_IsAnimActive(button)) {
            work->subSequence++;
        }
        break;
    case EXIT_STEP_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 0);
        work->subSequence++;
        break;
    case EXIT_STEP_FADE_WAIT:
        if (!GFL_FadeIsRunning()) {
            work->param->result = MEDALBOX_RESULT_EXIT;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

enum {
    RETURN_STEP_PRESS,
    RETURN_STEP_PRESS_WAIT,
    RETURN_STEP_FADE_OUT,
    RETURN_STEP_FADE_WAIT,
};

static BOOL MedalBoxApp_SequenceReturn(MedalBoxApp *work) {
    CellActor *button = work->actors[ACTOR_RETURN];

    switch (work->subSequence) {
    case RETURN_STEP_PRESS:
        CellActor_SetSequence(button, 9);
        CellActor_SetAutoAnim(button, TRUE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->subSequence++;
        break;
    case RETURN_STEP_PRESS_WAIT:
        if (!CellActor_IsAnimActive(button)) {
            work->subSequence++;
        }
        break;
    case RETURN_STEP_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 0);
        work->subSequence++;
        break;
    case RETURN_STEP_FADE_WAIT:
        if (!GFL_FadeIsRunning()) {
            work->param->result = MEDALBOX_RESULT_RETURN;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

enum {
    SLIDER_STEP_START,
    SLIDER_STEP_HELD,
    SLIDER_STEP_SETTLE,
};

// The slider is held: the columns run after it, and go on to its column once it is let go
static BOOL MedalBoxApp_SequenceSlider(MedalBoxApp *work) {
    u32 x;
    u32 y;

    switch (work->subSequence) {
    case SLIDER_STEP_START:
        MedalBoxApp_ClearNames(work);
        MedalBoxApp_SetCursorMode(work, CURSOR_HIDDEN, 0xff);
        work->scrollSpeed = FX32_CONST(9);
        work->subSequence++;
        // fallthrough
    case SLIDER_STEP_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
            if (x < SLIDER_X) {
                work->sliderX = 0;
            } else if (x - SLIDER_X > SLIDER_WIDTH) {
                work->sliderX = SLIDER_WIDTH;
            } else {
                work->sliderX = x - SLIDER_X;
            }
            if (work->column == FX_Mul((work->data.columnCount - 1) << FX32_SHIFT,
                                       FX_Div(work->sliderX << FX32_SHIFT, FX32_CONST(SLIDER_WIDTH))) >>
                                    FX32_SHIFT) {
                return FALSE;
            }
            MedalBoxApp_UpdateSlider(work);
        } else {
            work->subSequence++;
        }
        break;
    case SLIDER_STEP_SETTLE:
        if (MedalBoxApp_UpdateSlider(work) == TRUE) {
            work->previousCursor = work->cursor;
            MedalBoxApp_SetCursorMode(work, CURSOR_TOUCH, 0xff);
            MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
        }
        break;
    }
    return FALSE;
}

// Scrolls toward the slider's column, faster while it is far, and returns whether the columns are there
static BOOL MedalBoxApp_UpdateSlider(MedalBoxApp *work) {
    CellActorPosition pos;
    u32 distance;
    fx32 target;

    target = FX_Mul((work->data.columnCount - 1) << FX32_SHIFT,
                    FX_Div(work->sliderX << FX32_SHIFT, FX32_CONST(SLIDER_WIDTH)));
    pos.x = work->sliderX + SLIDER_X;
    pos.y = SLIDER_Y;
    CellActor_SetSurfacePosition(work->actors[ACTOR_SLIDER], &pos, 0);
    if ((target >> FX32_SHIFT) < work->column) {
        MedalBoxApp_SetScrollDirection(work, -1);
    } else if ((target >> FX32_SHIFT) > work->column) {
        MedalBoxApp_SetScrollDirection(work, 1);
    } else {
        work->scrollX = 0;
        MedalBoxApp_MoveMedals(work);
        MedalBoxApp_MoveSparkles(work, work->scrollX >> FX32_SHIFT);
        MedalBoxApp_DrawColumns(work, TRUE, FALSE);
        return TRUE;
    }
    distance = MATH_ABS((target >> FX32_SHIFT) - work->column);
    if (distance > 5) {
        work->scrollSpeed += FX32_CONST(2);
        if (work->scrollSpeed > FX32_CONST(32)) {
            work->scrollSpeed = FX32_CONST(32);
        }
    } else {
        work->scrollSpeed -= 0x1500;
        if (work->scrollSpeed < FX32_CONST(9)) {
            work->scrollSpeed = FX32_CONST(9);
        }
    }
    if (MedalBoxApp_Scroll(work, work->scrollSpeed * work->scrollDirection)) {
        GFL_SoundSEPlay(SEQ_SE_MD_02);
        // At full speed, columns are skipped
        if (work->scrollSpeed == FX32_CONST(32)) {
            u16 skip = distance / 3;

            if ((target >> FX32_SHIFT) < work->column) {
                work->column -= skip;
            } else if ((target >> FX32_SHIFT) > work->column) {
                work->column += skip;
            } else {
                return TRUE;
            }
        }
    }
    return FALSE;
}

enum {
    MENU_STEP_PRESS,
    MENU_STEP_PRESS_WAIT,
    MENU_STEP_OPEN,
    MENU_STEP_CHOOSE,
};

// The menu of the view and the orders
static BOOL MedalBoxApp_SequenceMenu(MedalBoxApp *work) {
    switch (work->subSequence) {
    case MENU_STEP_PRESS: {
        u8 column = MedalBoxApp_GetCursorColumn(work);

        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), FALSE);
        CellActor_SetSequence(work->actors[ACTOR_MENU], 1);
        CellActor_SetAutoAnim(work->actors[ACTOR_MENU], TRUE);
        // A change of the view keeps the cursor's column
        if (work->shown[column].count != 0 && work->cursorMode == CURSOR_SHOWN) {
            work->nextColumn = work->shown[column].column;
        } else {
            work->nextColumn = 0;
        }
        work->previousCursor = work->cursor;
        MedalBoxApp_SetCursorMode(work, CURSOR_TOUCH, 0xff);
        work->subSequence++;
        break;
    }
    case MENU_STEP_PRESS_WAIT:
        if (!CellActor_IsAnimActive(work->actors[ACTOR_MENU])) {
            work->subSequence++;
        }
        break;
    case MENU_STEP_OPEN:
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
        GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), BG_MOVE_SET_X, 0);
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1d, -8);
        GFL_BGSystemClearBG(MedalBoxApp_GetBG(BG_MAIN_MESSAGE));
        MedalBoxApp_OpenMenu(work);
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), TRUE);
        work->subSequence++;
        break;
    case MENU_STEP_CHOOSE: {
        u8 pos;

        AppTaskMenu_Update(work->menu);
        if (!AppTaskMenu_IsFlashFinished(work->menu)) {
            break;
        }
        pos = AppTaskMenu_GetCursorPosition(work->menu);
        AppTaskMenu_Free(work->menu);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0);
        AppTaskMenuResource_Free(work->menuResource);
        BmpWindow_Free(work->messageWindow);
        MedalBoxApp_ReloadMenuBG(work);
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0, 0);
        work->menuItemCount = 0;
        GX_SetVisibleWnd(GX_WNDMASK_OW);
        GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 2);
        work->subSequence++;
        switch (sMedalBoxMenuItems[work->data.sort][pos]) {
        case MedalBox_Text_Browser:
        case MedalBox_Text_Columns:
            MedalBoxApp_SetSequence(work, SEQUENCE_CHANGE_VIEW);
            break;
        case MedalBox_Text_MedalsOnly:
            MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_MEDALS_ONLY);
            MedalBoxApp_SetSequence(work, SEQUENCE_SORT);
            break;
        case MedalBox_Text_HintMedalsOnly:
            MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_HINTS_ONLY);
            MedalBoxApp_SetSequence(work, SEQUENCE_SORT);
            break;
        case MedalBox_Text_DisplayByType:
            MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_TYPE);
            MedalBoxApp_SetSequence(work, SEQUENCE_SORT);
            break;
        case MedalBox_Text_NewestFirst:
            MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_NEWEST);
            MedalBoxApp_SetSequence(work, SEQUENCE_SORT);
            break;
        case MedalBox_Text_DisplayByName:
            MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_NAME);
            MedalBoxApp_SetSequence(work, SEQUENCE_SORT);
            break;
        case MedalBox_Text_Revert:
            MedalBoxDataSystem_Sort(&work->data, MEDALBOX_SORT_OLDEST);
            MedalBoxApp_SetSequence(work, SEQUENCE_SORT);
            break;
        case MedalBox_Text_Back:
        default:
            if (!GCTX_HIDIsUsingTouch()) {
                MedalBoxApp_SetCursor(work, work->cursor, TRUE);
            } else {
                work->previousCursor = work->cursor;
            }
            MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
            break;
        }
        break;
    }
    }
    return FALSE;
}

static void MedalBoxApp_OpenMenu(MedalBoxApp *work) {
    int sort = work->data.sort;
    u16 color = MedalBoxApp_GetInfoColor();
    AppTaskMenuInit init;
    StringBuf *str;
    int i;

    work->menuItemCount = 0;
    for (i = 0; i < APP_TASKMENU_ITEM_MAX; i++) {
        if (sMedalBoxMenuItems[sort][i] != MENU_ITEM_NONE) {
            // The first button changes the view
            if (i == 0) {
                if (work->view == VIEW_NAMES) {
                    work->menuItems[work->menuItemCount].str =
                        GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_Browser);
                } else {
                    work->menuItems[work->menuItemCount].str =
                        GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_Columns);
                }
            } else {
                work->menuItems[work->menuItemCount].str =
                    GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], sMedalBoxMenuItems[sort][i]);
            }
            work->menuItems[work->menuItemCount].color = COLOR_MENU;
            work->menuItems[work->menuItemCount].type = 0;
            work->menuItemCount++;
        }
    }
    (work->menuItems + work->menuItemCount - 1)->type = APP_TASKMENU_ITEM_RETURN;
    init.heapId = work->heapId;
    init.itemCount = work->menuItemCount;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 13;
    init.height = 3;
    work->menuResource =
        AppTaskMenuResource_Create(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 13, work->font, work->printQueue, work->heapId);
    work->menu = AppTaskMenu_Create(&init, work->menuResource);
    work->messageWindow = BmpWindow_CreateDynamic(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 1, 19, 17, 4, 11, 1);
    BmpWindow_FlushMap(work->messageWindow);
    LoadSystemMessageBox(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 1, 12, 0, work->heapId);
    BmpWindow_DrawFrame(work->messageWindow, 1, 1, 12);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_HowShouldMedalsDisplayed);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_FlushChar(work->messageWindow);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->messageWindow), 0, 0, str, work->font);
    BmpWindow_FlushChar(work->messageWindow);
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_MAIN_MESSAGE));
    GFL_StringBufFree(str);
    for (i = 0; i < work->menuItemCount; i++) {
        GFL_StringBufFree(work->menuItems[i].str);
    }
}

enum {
    VIEW_STEP_START,
    VIEW_STEP_COVER,
    VIEW_STEP_SWITCH,
    VIEW_STEP_WAIT,
    VIEW_STEP_UNCOVER,
};

// Changes the view behind the cover: with five columns the touch screen's back moves aside
static BOOL MedalBoxApp_SequenceChangeView(MedalBoxApp *work) {
    switch (work->subSequence) {
    case VIEW_STEP_START:
        GFL_SoundSEPlay(SEQ_SE_MD_04);
        MedalBoxApp_ClearNames(work);
        CellActor_SetVisible(work->actors[ACTOR_FAVORITE], FALSE);
        work->subSequence++;
        // fallthrough
    case VIEW_STEP_COVER: {
        CellActorPosition pos;
        BOOL backDone = TRUE;
        BOOL coverDone = FALSE;

        work->coverX += FX32_CONST(4);
        pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
        pos.y = 0x60;
        if (pos.x > 0x80) {
            work->coverX = 0;
            pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
            pos.y = 0x60;
            coverDone = TRUE;
        }
        CellActor_SetSurfacePosition(work->actors[ACTOR_COVER], &pos, 0);
        if (work->view == VIEW_COLUMNS) {
            backDone = FALSE;
            work->backX += 0x8ccc;
            if ((work->backX >> FX32_SHIFT) > 0) {
                work->backX = 0;
                backDone = TRUE;
            }
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_BACK), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_TEXT), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
        }
        if (coverDone && backDone) {
            work->subSequence++;
        }
        break;
    }
    case VIEW_STEP_SWITCH:
        if (work->view == VIEW_NAMES) {
            work->view = VIEW_COLUMNS;
        } else {
            work->view = VIEW_NAMES;
        }
        work->column = work->nextColumn;
        MedalBoxApp_DrawColumns(work, FALSE, TRUE);
        MedalBoxApp_ClearNames(work);
        CellActor_SetVisible(work->actors[ACTOR_FAVORITE], FALSE);
        work->wait = 0;
        work->subSequence++;
        break;
    case VIEW_STEP_WAIT:
        work->wait++;
        if (work->wait > 6) {
            work->subSequence++;
        }
        break;
    case VIEW_STEP_UNCOVER: {
        CellActorPosition pos;
        BOOL coverDone = FALSE;
        BOOL backDone = TRUE;

        work->coverX -= FX32_CONST(4);
        pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
        pos.y = 0x60;
        if (pos.x < -0x50) {
            coverDone = TRUE;
            work->coverX = FX32_CONST(-0x50);
            pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
            pos.y = 0x60;
        }
        CellActor_SetSurfacePosition(work->actors[ACTOR_COVER], &pos, 0);
        if (work->view == VIEW_COLUMNS) {
            backDone = FALSE;
            work->backX -= 0x8ccc;
            if ((work->backX >> FX32_SHIFT) < -0xb8) {
                work->backX = FX32_CONST(-0xb8);
                backDone = TRUE;
            }
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_BACK), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_TEXT), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
        }
        if (work->view == VIEW_NAMES) {
            work->cursor %= MEDALBOX_COLUMN_SIZE;
        }
        if (coverDone && backDone) {
            MedalBoxApp_DrawColumns(work, TRUE, TRUE);
            if (!GCTX_HIDIsUsingTouch()) {
                MedalBoxApp_SetCursor(work, work->cursor, TRUE);
            } else {
                work->previousCursor = work->cursor;
            }
            MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
        }
        break;
    }
    }
    return FALSE;
}

enum {
    FAVORITE_STEP_START,
    FAVORITE_STEP_SHOW,
    FAVORITE_STEP_WAIT,
    FAVORITE_STEP_CLOSE,
};

// The message after a favorite medal was registered or removed
static BOOL MedalBoxApp_SequenceFavorite(MedalBoxApp *work) {
    StringBuf *str;

    switch (work->subSequence) {
    case FAVORITE_STEP_START:
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), FALSE);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
        GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), BG_MOVE_SET_X, 0);
        work->subSequence++;
        break;
    case FAVORITE_STEP_SHOW:
        if (work->favoriteResult != FAVORITE_HINT) {
            GFL_SoundSEPlay(SEQ_SE_SAVE);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        switch (work->favoriteResult) {
        case FAVORITE_SET:
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI],
                                                     MedalBox_Text_RegisteringFavoriteMedalWill);
            break;
        case FAVORITE_REMOVED:
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_Removed);
            break;
        case FAVORITE_HINT:
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI],
                                                     MedalBox_Text_HintMedalCannotRegistered);
            break;
        }
        MedalBoxApp_ShowMessage(work, str);
        GFL_StringBufFree(str);
        MedalBoxApp_DrawColumns(work, FALSE, TRUE);
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), TRUE);
        work->subSequence++;
        break;
    case FAVORITE_STEP_WAIT: {
        int i;

        for (i = 0; i < 4; i++) {
            BlinkPaletteAnim_Main(work->blinkAnim);
        }
        if (work->stream == NULL) {
            GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), FALSE);
            work->subSequence++;
        }
        break;
    }
    case FAVORITE_STEP_CLOSE:
        MedalBoxApp_CloseMessage(work);
        MedalBoxApp_ReloadMenuBG(work);
        GX_SetVisibleWnd(GX_WNDMASK_OW);
        GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 2);
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), TRUE);
        MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
        work->subSequence++;
        break;
    }
    return FALSE;
}

// Registers a medal as the favorite one, which the game's beacon sends, or removes it
static void MedalBoxApp_SetFavorite(MedalBoxApp *work, u16 medal, int result) {
    work->favoriteResult = result;
    if (result == FAVORITE_SET) {
        work->data.favoriteMedal = medal;
        GameBeaconSystem_SetFavoriteMedal(medal);
    } else if (result == FAVORITE_REMOVED) {
        work->data.favoriteMedal = 0xff;
        GameBeaconSystem_SetFavoriteMedal(0xff);
    }
}

enum {
    SORT_STEP_START,
    SORT_STEP_COVER,
    SORT_STEP_SORT,
    SORT_STEP_WAIT,
    SORT_STEP_UNCOVER,
};

// Shows the medals in their new order from the first column, behind the cover
static BOOL MedalBoxApp_SequenceSort(MedalBoxApp *work) {
    switch (work->subSequence) {
    case SORT_STEP_START:
        GFL_SoundSEPlay(SEQ_SE_MD_04);
        MedalBoxApp_ClearNames(work);
        CellActor_SetVisible(work->actors[ACTOR_FAVORITE], FALSE);
        work->subSequence++;
        // fallthrough
    case SORT_STEP_COVER: {
        CellActorPosition pos;
        BOOL backDone = TRUE;
        BOOL coverDone = FALSE;

        work->coverX += FX32_CONST(4);
        pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
        pos.y = 0x60;
        if (pos.x > 0x80) {
            work->coverX = 0;
            pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
            pos.y = 0x60;
            coverDone = TRUE;
        }
        CellActor_SetSurfacePosition(work->actors[ACTOR_COVER], &pos, 0);
        if (work->view == VIEW_COLUMNS) {
            backDone = FALSE;
            work->backX += 0x8ccc;
            if ((work->backX >> FX32_SHIFT) > 0) {
                work->backX = 0;
                backDone = TRUE;
            }
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_BACK), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_TEXT), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
        }
        if (coverDone && backDone) {
            work->subSequence++;
        }
        break;
    }
    case SORT_STEP_SORT:
        work->column = 0;
        MedalBoxApp_DrawColumns(work, FALSE, TRUE);
        MedalBoxApp_ClearNames(work);
        CellActor_SetVisible(work->actors[ACTOR_FAVORITE], FALSE);
        work->wait = 0;
        work->subSequence++;
        break;
    case SORT_STEP_WAIT:
        work->wait++;
        if (work->wait > 6) {
            work->subSequence++;
        }
        break;
    case SORT_STEP_UNCOVER: {
        CellActorPosition pos;
        BOOL coverDone = FALSE;
        BOOL backDone = TRUE;

        work->coverX -= FX32_CONST(4);
        pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
        pos.y = 0x60;
        if (pos.x < -0x50) {
            coverDone = TRUE;
            work->coverX = FX32_CONST(-0x50);
            pos.x = (work->coverX >> FX32_SHIFT) + 0x80;
            pos.y = 0x60;
        }
        CellActor_SetSurfacePosition(work->actors[ACTOR_COVER], &pos, 0);
        if (work->view == VIEW_COLUMNS) {
            backDone = FALSE;
            work->backX -= 0x8ccc;
            if ((work->backX >> FX32_SHIFT) < -0xb8) {
                work->backX = FX32_CONST(-0xb8);
                backDone = TRUE;
            }
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_BACK), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
            GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_TEXT), BG_MOVE_SET_X, work->backX >> FX32_SHIFT);
        }
        if (coverDone && backDone) {
            if (!GCTX_HIDIsUsingTouch()) {
                MedalBoxApp_SetCursor(work, 0, TRUE);
            } else {
                work->previousCursor = 0;
            }
            MedalBoxApp_DrawColumns(work, TRUE, TRUE);
            MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
        }
        break;
    }
    }
    return FALSE;
}

enum {
    MANUAL_STEP_START,
    MANUAL_STEP_SHOW,
    MANUAL_STEP_WAIT,
    MANUAL_STEP_CLOSE,
};

// The message of the manual, the first time the box is opened
static BOOL MedalBoxApp_SequenceManual(MedalBoxApp *work) {
    switch (work->subSequence) {
    case MANUAL_STEP_START:
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), FALSE);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
        GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 0);
        GFL_BGSystemMoveBGRequest(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), BG_MOVE_SET_X, 0);
        work->subSequence++;
        break;
    case MANUAL_STEP_SHOW: {
        StringBuf *str =
            GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_UI], MedalBox_Text_ManualWedgedInsideMedal);

        MedalBoxApp_ShowMessage(work, str);
        GFL_StringBufFree(str);
        MedalBoxApp_DrawColumns(work, FALSE, TRUE);
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), TRUE);
        work->subSequence++;
        break;
    }
    case MANUAL_STEP_WAIT:
        BlinkPaletteAnim_Main(work->blinkAnim);
        if (work->stream == NULL) {
            GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), FALSE);
            work->subSequence++;
        }
        break;
    case MANUAL_STEP_CLOSE:
        MedalBoxApp_CloseMessage(work);
        MedalBoxApp_ReloadMenuBG(work);
        GX_SetVisibleWnd(GX_WNDMASK_OW);
        GFL_BGSystemSetBGPriority(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 2);
        GFL_BGSystemSetBGEnabled(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), TRUE);
        MedalBox_SetManualShown(work->medalBox);
        MedalBoxApp_RestoreCursor(work);
        MedalBoxApp_SetSequence(work, SEQUENCE_MAIN);
        work->subSequence++;
        break;
    }
    return FALSE;
}

static void MedalBoxApp_ShowMessage(MedalBoxApp *work, StringBuf *str) {
    work->messageWindow = BmpWindow_CreateDynamic(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 2, 18, 28, 4, 11, 1);
    BmpWindow_FlushMap(work->messageWindow);
    LoadSystemMessageBox(MedalBoxApp_GetBG(BG_MAIN_MESSAGE), 1, 12, 0, work->heapId);
    BmpWindow_DrawFrame(work->messageWindow, 1, 1, 12);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_FlushChar(work->messageWindow);
    work->stream = PrintStream_Create(work->messageWindow, 0, 0, str, work->font, TextSpeed_GetCurrentWait(),
                                      work->tcbManager, 0, work->heapId, 15);
    BmpWindow_FlushChar(work->messageWindow);
    GFL_BGSystemQueueScriptLoad(MedalBoxApp_GetBG(BG_MAIN_MESSAGE));
}

static void MedalBoxApp_CloseMessage(MedalBoxApp *work) {
    BmpWindow_Free(work->messageWindow);
}
