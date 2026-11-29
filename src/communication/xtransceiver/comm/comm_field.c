#include "types.h"
#include "communication/xtransceiver/comm/comm_field.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "entralink/entralink_intrude_work.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/net/net_wifi_list.h"
#include "system/net/net_xtransceiver_comm_beacon.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/0026.h"
#include "wifi/device/device_net_wh_pipe.h"

// The field's wireless screen: Entralink, Xtransceiver calls and nearby wireless status.
// The ROM has no string for the file, so the name is a guess.
// Function names are ours

#define WINDOW_COUNT 11
#define ROOM_BEACON_COUNT 16
#define ACTOR_COUNT 6
#define PALETTE_COUNT 7
#define TEXT_COLOR 0x39e3

// The frames a Union Room beacon is kept after its last reception
#define ROOM_BEACON_FRAMES 600

// The heap of the screen
#define HEAPID_COMM_XTRANSCEIVER_FIELD 0x1f

enum {
    COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK = 0,
    COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER = 1,
    COMM_XTRANSCEIVER_FIELD_TOUCH_CLOSE = 2,
    COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK_ALTERNATE = 3,
    COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER_ALTERNATE = 4,
};

enum {
    COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON = 0,
    COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON = 1,
    COMM_XTRANSCEIVER_FIELD_ACTOR_CLOSE_BUTTON = 2,
    COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR = 3,
    COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR = 4,
    COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE = 5,
};

enum {
    COMM_XTRANSCEIVER_FIELD_ANIM_CLOSE_BUTTON = 0,
    COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_BUTTON = 11,
    COMM_XTRANSCEIVER_FIELD_ANIM_ENTRALINK_BUTTON = 12,
    COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE = 15,
    COMM_XTRANSCEIVER_FIELD_ANIM_CALL_RINGING = 16,
    COMM_XTRANSCEIVER_FIELD_ANIM_CALLER_INDICATOR = 18,
    COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_RINGING = 19,
    COMM_XTRANSCEIVER_FIELD_ANIM_LEGACY_NOTICE = 25,
};

enum {
    COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK = 0,
    COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_LABEL = 4,
    COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_COUNT = 5,
    COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_LABEL = 6,
    COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS = 7,
    COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_LABEL = 8,
    COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS = 9,
    COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE = 10,
};

// Where a window goes: its position and size in tiles
typedef struct {
    u32 x;
    u32 y;
    u32 width;
    u32 height;
} CommXtransceiverFieldWindowParam;

// A received Union Room beacon, kept until its timer expires
typedef struct {
    u8 mac[6];
    u8 padding6[2];
    // The frames until the call is forgotten
    u16 timer;
    // The childCount value advertised by that beacon
    u16 count;
} CommXtransceiverFieldRoomBeacon;

typedef struct CommXtransceiverFieldWork CommXtransceiverFieldWork;
typedef void (*CommXtransceiverFieldFunction)(CommXtransceiverFieldWork *wk);
typedef BOOL (*CommXtransceiverFieldButtonFunction)(u32 button, CommXtransceiverFieldWork *wk);

struct CommXtransceiverFieldWork {
    // The function that runs each frame, none to leave
    CommXtransceiverFieldFunction func;
    CommXtransceiverFieldButtonFunction buttonFunction;
    // What the screen leaves to do: 0 to wait, 1 to start the video chat
    int mode;
    HeapID heapId;
    BmpWin *windows[WINDOW_COUNT];
    BmpWin *nameWindow;
    ButtonMan *buttonManager;
    MsgData *msgData;
    WordSet *wordSet;
    Font *font;
    StrBuf *formatBuffer;
    StrBuf *textBuffer;
    StrBuf *callerName;
    u32 frameChars;
    u32 backgroundChars;
    CommXtransceiverFieldRoomBeacon roomBeacons[ROOM_BEACON_COUNT];
    // The Intrude alert state and CountEventPeers result last drawn by the legacy panel
    u32 shownAlertState;
    u32 shownPeerResult;
    u16 palettes[PALETTE_COUNT][16];
    u16 adjustedPalettes[PALETTE_COUNT][16];
    u8 padding2EC[0x20];
    CellActorUnit *unit;
    TCB *vblankTask;
    // A window freed on exit, never created here
    BmpWin *bmpWindow;
    PrintStream *stream;
    TCBExManager *tcbManager;
    PrintQueue *queue;
    AppTaskMenu *taskMenu;
    StrBuf *unusedMessage;
    // The status text's color, set but never read
    u16 statusColor;
    // The status text's flags, set but never read
    int statusFlags;
    u8 padding334[0xc];
    AppTaskMenuRes *taskMenuResource;
    CommXtransceiverFieldParam *param;
    int windowCount;
    u8 padding34C[4];
    GameData *gameData;
    GameSystem *gsys;
    int scroll;
    int selected;
    u8 padding360[4];
    u32 wifiState;
    u32 previousWifiState;
    u32 roomPlayerCount;
    u32 previousRoomPlayerCount;
    int newBeaconSeen;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u8 padding384[8];
    BOOL leaving;
    CellActor *actors[ACTOR_COUNT];
};

static BOOL CommXtransceiverFieldApp_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CommXtransceiverFieldApp_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CommXtransceiverFieldApp_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void CommXtransceiverField_SetFunction(CommXtransceiverFieldWork *wk, CommXtransceiverFieldFunction func);
static void CommXtransceiverField_SetFunctionLine(CommXtransceiverFieldWork *wk, CommXtransceiverFieldFunction func,
                                                  int line);
static void CommXtransceiverField_InitBG(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_CreateWindows(int count, const u32 *messageIds, CommXtransceiverFieldWork *wk,
                                                CommXtransceiverFieldWindowParam *params, const int *centersX,
                                                const int *centersY);
static void CommXtransceiverField_CreateWindow(u32 index, CommXtransceiverFieldWork *wk,
                                               CommXtransceiverFieldWindowParam *param, const int *centersX,
                                               const int *centersY);
static void CommXtransceiverField_FreeWindow5(u32 index, CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_FreeWindow7(u32 index, CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_FreeWindows(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_ButtonCallback(u32 button, u32 event, void *work);
static void CommXtransceiverField_AddPaletteOffsets(u16 (*palettes)[16], const u16 *offsets, int count);
static void CommXtransceiverField_InitActors(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_InitGraphics(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_InitUI(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_FreeGraphics(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_WaitExitWipe(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_StartExit(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_QueueStartExit(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_Idle(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_StartPress(CommXtransceiverFieldWork *wk);
static BOOL CommXtransceiverField_OnButton(u32 button, CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_DrawWindowText(u32 index, u32 msgId, BOOL redraw, BOOL format,
                                                 CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_UpdateStatus(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_Run(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_InitMessage(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_AnimateIcon(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_SetAnswerMode(CommXtransceiverFieldWork *wk, int index);
static void CommXtransceiverField_SetCallMode(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_UpdateCalls(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_OnBeacon(void *arg, const void *beacon, int gameCommandBase, u8 childCount);
static void CommXtransceiverField_TickRoomBeacons(CommXtransceiverFieldWork *wk);
static u32 CommXtransceiverField_CountRoomPlayers(CommXtransceiverFieldWork *wk);
static void CommXtransceiverField_VBlank(TCB *tcb, void *data);

static const int sTitleCenterX[1] = { 40 };

static const int sButtonCenterX[2] = { 40, 40 };

static const int sButtonCenterY[2] = { 16, 16 };

static CommXtransceiverFieldWindowParam sMessageWindow = { 5, 5, 10, 4 };

static CommXtransceiverFieldWindowParam sNoticeWindow = { 9, 10, 10, 2 };

static CommXtransceiverFieldWindowParam sCallWindow = { 5, 5, 10, 4 };

static BGSystemVRAMConfig sCommXtransceiverFieldVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// The colors of the palettes that the screen brightens
static u16 sPaletteOffsets[16] = { 0, 5, 15, 15, 15, 15, 15, 5, 5, 0, 0, 0, 0, 15, 15, 15 };

static CommXtransceiverFieldWindowParam sButtonWindows[2] = { { 5, 5, 10, 4 }, { 17, 5, 11, 4 } };

// The windows of the status texts, from index 4
static CommXtransceiverFieldWindowParam sStatusWindows[10] = {
    { 0, 0, 0, 0 },   { 0, 0, 0, 0 },   { 0, 0, 0, 0 },   { 0, 0, 0, 0 },   { 2, 15, 16, 2 },
    { 18, 15, 8, 2 }, { 2, 18, 16, 2 }, { 18, 18, 8, 2 }, { 2, 21, 16, 2 }, { 18, 21, 8, 2 },
};

static void CommXtransceiverField_SetFunction(CommXtransceiverFieldWork *wk, CommXtransceiverFieldFunction func) {
    wk->func = func;
}

static void CommXtransceiverField_SetFunctionLine(CommXtransceiverFieldWork *wk, CommXtransceiverFieldFunction func,
                                                  int line) {
    CommXtransceiverField_SetFunction(wk, func);
}

static void CommXtransceiverField_InitBG(CommXtransceiverFieldWork *wk) {
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0x6800),
                          GX_BG_CHARBASE(0),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(0);
        GFL_BGSystemLoadScript(0);
        GFL_BGSystemSetBGPriority(0, 0);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          3,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemLoadScript(4);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf000),
                          GX_BG_CHARBASE(0x8000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemFillChar(5, 0, 1, 0);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, 17);
        GFL_BGSystemLoadScript(5);
        GFL_BGSystemSetBGEnabled(5, TRUE);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe000),
                          GX_BG_CHARBASE(0),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemLoadScript(6);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe800),
                          GX_BG_CHARBASE(0x8000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          1,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemLoadScript(7);
    }
}

static void CommXtransceiverField_CreateWindows(int count, const u32 *messageIds, CommXtransceiverFieldWork *wk,
                                                CommXtransceiverFieldWindowParam *params, const int *centersX,
                                                const int *centersY) {
    int i;
    int j;

    wk->windowCount = count;
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x180, 0x20, wk->heapId);
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (wk->windows[i] != NULL) {
            BmpWindow_ClearScreen(wk->windows[i]);
            BmpWindow_ClearFrame(wk->windows[i], 2);
            BmpWindow_Free(wk->windows[i]);
        }
        wk->windows[i] = NULL;
    }
    for (j = 0; j < count; j++) {
        s32 x;
        s32 y;

        wk->windows[j] =
            BmpWindow_CreateDynamic(7, params[j].x, params[j].y, params[j].width, params[j].height, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[j]), 0);
        GFL_MessageDataLoadStringBuffer(wk->msgData, messageIds[j], wk->textBuffer);
        if (centersX != NULL) {
            x = centersX[j] - GFL_FontGetBlockWidth(wk->textBuffer, wk->font, 0) / 2;
        } else {
            x = 0;
        }
        if (centersY != NULL) {
            y = centersY[j] - GFL_FontGetBlockHeight(wk->textBuffer, wk->font) / 2;
        } else {
            y = 0;
        }
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(wk->windows[j]), x, y, wk->textBuffer, wk->font, TEXT_COLOR);
        BmpWindow_FlushChar(wk->windows[j]);
        BmpWindow_FlushMap(wk->windows[j]);
    }
    if (wk->buttonManager != NULL) {
        GFL_BMN_Delete(wk->buttonManager);
    }
    wk->buttonManager = NULL;
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_CreateWindow(u32 index, CommXtransceiverFieldWork *wk,
                                               CommXtransceiverFieldWindowParam *param, const int *centersX,
                                               const int *centersY) {
    s32 x;
    s32 y;

    if (wk->windows[index] != NULL) {
        BmpWindow_ClearScreen(wk->windows[index]);
        BmpWindow_ClearFrame(wk->windows[index], 2);
        BmpWindow_Free(wk->windows[index]);
        wk->windows[index] = NULL;
    }
    wk->windows[index] = BmpWindow_CreateDynamic(7, param->x, param->y, param->width, param->height, 13, FALSE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[index]), 0);
    if (centersX != NULL) {
        x = centersX[index] - GFL_FontGetBlockWidth(wk->textBuffer, wk->font, 0) / 2;
    } else {
        x = 0;
    }
    if (centersY != NULL) {
        y = centersY[index] - GFL_FontGetBlockHeight(wk->textBuffer, wk->font) / 2;
    } else {
        y = 0;
    }
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(wk->windows[index]), x, y, wk->textBuffer, wk->font, TEXT_COLOR);
    BmpWindow_FlushChar(wk->windows[index]);
    BmpWindow_FlushMap(wk->windows[index]);
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_FreeWindow5(u32 index, CommXtransceiverFieldWork *wk) {
    if (wk->windows[index] != NULL) {
        BmpWindow_ClearScreen(wk->windows[index]);
        BmpWindow_ClearFrame(wk->windows[index], 2);
        BmpWindow_Free(wk->windows[index]);
    }
    wk->windows[index] = NULL;
    GFL_BGSystemQueueScriptLoad(5);
}

static void CommXtransceiverField_FreeWindow7(u32 index, CommXtransceiverFieldWork *wk) {
    if (wk->windows[index] != NULL) {
        BmpWindow_ClearScreen(wk->windows[index]);
        BmpWindow_ClearFrame(wk->windows[index], 2);
        BmpWindow_Free(wk->windows[index]);
    }
    wk->windows[index] = NULL;
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_FreeWindows(CommXtransceiverFieldWork *wk) {
    int i;

    if (wk->buttonManager != NULL) {
        GFL_BMN_Delete(wk->buttonManager);
    }
    wk->buttonManager = NULL;
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (wk->windows[i] != NULL) {
            BmpWindow_ClearScreen(wk->windows[i]);
            GFL_BGSystemQueueScriptLoad(5);
            BmpWindow_ClearFrame(wk->windows[i], 2);
            BmpWindow_Free(wk->windows[i]);
        }
        wk->windows[i] = NULL;
    }
    wk->windowCount = 0;
}

static void CommXtransceiverField_ButtonCallback(u32 button, u32 event, void *work) {
    CommXtransceiverFieldWork *wk = work;

    if (event == BMN_EVENT_TOUCH && wk->buttonFunction != NULL) {
        if (!wk->buttonFunction(button, wk)) {
            return;
        }
    }
}

static void CommXtransceiverField_AddPaletteOffsets(u16 (*palettes)[16], const u16 *offsets, int count) {
    int i;
    int j;

    for (i = 0; i < count; i++) {
        for (j = 0; j < 16; j++) {
            u16 color = palettes[i][j];
            u16 r = color & GX_RGB_R_MASK;
            u16 g = (color & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
            u16 b = (color & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;

            r += offsets[j];
            g += offsets[j];
            b += offsets[j];
            if (r > 31) {
                r = 31;
            }
            if (g > 31) {
                g = 31;
            }
            if (b > 31) {
                b = 31;
            }
            palettes[i][j] = r + (g << GX_RGB_G_SHIFT) + (b << GX_RGB_B_SHIFT);
        }
    }
}

static void CommXtransceiverField_InitActors(CommXtransceiverFieldWork *wk) {
    u8 xs[3] = { 0x80, 0x80, 0xe0 };
    u8 ys[3] = { 0x60, 0x60, 0xb1 };
    u8 sequences[3] = { COMM_XTRANSCEIVER_FIELD_ANIM_ENTRALINK_BUTTON, COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_BUTTON,
                        COMM_XTRANSCEIVER_FIELD_ANIM_CLOSE_BUTTON };
    CellActorSetup setup;
    int i;

    for (i = 0; i < 3; i++) {
        setup.x = xs[i];
        setup.y = ys[i];
        setup.sequence = sequences[i];
        setup.priority = 1;
        setup.bgPriority = 2;
        wk->actors[i] = CellActor_Create(wk->unit, wk->chars, wk->palette, wk->cellAnims, &setup,
                                         CELL_ACTOR_SURFACE_SUB, wk->heapId);
        CellActor_SetAutoAnim(wk->actors[i], FALSE);
        CellActor_SetVisible(wk->actors[i], TRUE);
        CellActor_SetObjMode(wk->actors[i], TRUE);
    }
    setup.x = 128;
    setup.y = 96;
    setup.sequence = COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE;
    setup.priority = 0;
    setup.bgPriority = 2;
    wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR] =
        CellActor_Create(wk->unit, wk->chars, wk->palette, wk->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, wk->heapId);
    CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR], TRUE);
    CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR], TRUE);
    CellActor_SetObjMode(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR], TRUE);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = COMM_XTRANSCEIVER_FIELD_ANIM_CALLER_INDICATOR;
    setup.priority = 0;
    setup.bgPriority = 2;
    wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR] =
        CellActor_Create(wk->unit, wk->chars, wk->palette, wk->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, wk->heapId);
    CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], TRUE);
    CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], FALSE);
    CellActor_SetObjMode(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], TRUE);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = COMM_XTRANSCEIVER_FIELD_ANIM_LEGACY_NOTICE;
    setup.priority = 0;
    setup.bgPriority = 2;
    wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE] =
        CellActor_Create(wk->unit, wk->chars, wk->palette, wk->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, wk->heapId);
    CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], TRUE);
    CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
    CellActor_SetObjMode(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], TRUE);
}

static void CommXtransceiverField_InitGraphics(CommXtransceiverFieldWork *wk) {
    ArcTool *arc;
    NNSG2dPaletteData *palette;
    void *file;

    wk->textBuffer = GFL_StringBufCreate(200, wk->heapId);
    wk->callerName = GFL_StringBufCreate(200, wk->heapId);
    wk->formatBuffer = GFL_StringBufCreate(200, wk->heapId);
    wk->nameWindow = BmpWindow_CreateDynamic(5, 16, 10, 10, 2, 13, FALSE);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, 26, wk->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0, wk->heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 1, &palette, wk->heapId);
    MI_CpuCopy8(palette->pRawData, wk->palettes, sizeof(wk->palettes));
    MI_CpuCopy8(palette->pRawData, wk->adjustedPalettes, sizeof(wk->palettes));
    CommXtransceiverField_AddPaletteOffsets(wk->adjustedPalettes, sPaletteOffsets, PALETTE_COUNT);
    GFL_HeapFree(file);
    wk->backgroundChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, wk->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 9, 4, 0, (u16)wk->backgroundChars, 0, FALSE, wk->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 15, 6, 0, (u16)wk->backgroundChars, 0, FALSE, wk->heapId);
    wk->chars = CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_SUB, wk->heapId);
    wk->palette = CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_SUB, 0, 0, 10, wk->heapId);
    wk->cellAnims = CellActorSystem_LoadCellAnims(arc, 7, 16, wk->heapId);
    GFL_ArcToolFree(arc);
    wk->frameChars = LoadCursorImageEndOfHeap(5, 11, 0, wk->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x180, 0x20, wk->heapId);
    CommXtransceiverField_InitActors(wk);
}

static const int sTitleCenterY[1] = { 16 };

static const TouchRect sCommXtransceiverFieldTouchRects[6] = {
    { 32, 80, 24, 128 }, { 32, 80, 128, 232 },  { 160, 192, 192, 255 },
    { 80, 104, 8, 64 },  { 80, 104, 192, 248 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static void CommXtransceiverField_InitUI(CommXtransceiverFieldWork *wk) {
    u32 messageIds[2] = { Bank0026_Text_Entralink, Bank0026_Text_Xtransceiver };

    CommXtransceiverField_CreateWindows(2, messageIds, wk, sButtonWindows, sButtonCenterX, sButtonCenterY);
    wk->buttonManager =
        GFL_BMN_Create(sCommXtransceiverFieldTouchRects, CommXtransceiverField_ButtonCallback, wk, wk->heapId);
    wk->buttonFunction = CommXtransceiverField_OnButton;
    CommXtransceiverField_InitMessage(wk);
    CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_Run, 795);
}

static void CommXtransceiverField_FreeGraphics(CommXtransceiverFieldWork *wk) {
    GFL_TextRndResetColorIndexLUT();
    CommXtransceiverField_FreeWindows(wk);
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeCharMemory(5, (u16)wk->frameChars, (u16)(wk->frameChars >> 16));
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_MessageDataFree(wk->msgData);
    GFL_FontFree(wk->font);
    GFL_StringBufFree(wk->textBuffer);
    GFL_StringBufFree(wk->formatBuffer);
    GFL_StringBufFree(wk->callerName);
    BmpWindow_Free(wk->nameWindow);
}

static void CommXtransceiverField_WaitExitWipe(CommXtransceiverFieldWork *wk) {
    if (GFL_WipeIsFinished()) {
        if (wk->mode == COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT) {
            if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(wk->gsys))) {
                CommXtransceiverField_SetFunctionLine(wk, NULL, 833);
            }
        } else {
            CommXtransceiverField_SetFunctionLine(wk, NULL, 837);
        }
    }
}

static void CommXtransceiverField_StartExit(CommXtransceiverFieldWork *wk) {
    wk->leaving = TRUE;
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
    NetWhpipe_SetScanCallback(NULL, NULL);
    if (wk->mode == COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT) {
        if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(wk->gsys))) {
            GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(wk->gsys));
        }
    }
    CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_WaitExitWipe, 862);
}

static void CommXtransceiverField_QueueStartExit(CommXtransceiverFieldWork *wk) {
    CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_StartExit, 879);
}

static void CommXtransceiverField_Idle(CommXtransceiverFieldWork *wk) {
}

static void CommXtransceiverField_StartPress(CommXtransceiverFieldWork *wk) {
    CellActorCallback callback;
    int index = wk->selected;

    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)wk;
    callback.func = (NNSG2dAnmCallBackPtr)CommXtransceiverField_QueueStartExit;
    if (index == COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK_ALTERNATE) {
        index = COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON;
    } else if (index == COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER_ALTERNATE) {
        index = COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON;
    }
    CellActor_SetAutoAnim(wk->actors[index], TRUE);
    CellActor_SetAnimCallback(wk->actors[index], &callback);
    CellActor_RestartAnim(wk->actors[index]);
    CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_Idle, 912);
}

static BOOL CommXtransceiverField_OnButton(u32 button, CommXtransceiverFieldWork *wk) {
    GameCommSys *comm = GSYS_GetGameCommSystem(wk->gsys);

    wk->selected = button;
    switch (button) {
    case COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK:
    case COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK_ALTERNATE:
        wk->param->exitArgument = Intrude_GetAlertState(comm);
        wk->mode = COMM_XTRANSCEIVER_FIELD_MODE_ENTRALINK_RETURN;
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_StartPress, 964);
        break;
    case COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER:
    case COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER_ALTERNATE:
        wk->mode = COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT;
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_StartPress, 973);
        break;
    case COMM_XTRANSCEIVER_FIELD_TOUCH_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        wk->mode = COMM_XTRANSCEIVER_FIELD_MODE_CLOSE;
        CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_StartPress, 979);
        break;
    }
    return TRUE;
}

static void CommXtransceiverField_DrawWindowText(u32 index, u32 msgId, BOOL redraw, BOOL format,
                                                 CommXtransceiverFieldWork *wk) {
    if (wk->windows[index] != NULL && redraw == 0) {
        return;
    }
    if (wk->windows[index] == NULL) {
        wk->windows[index] =
            BmpWindow_CreateDynamic(7, sStatusWindows[index].x, sStatusWindows[index].y, sStatusWindows[index].width,
                                    sStatusWindows[index].height, 13, FALSE);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[index]), 0);
    if (format != 0) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, msgId, wk->formatBuffer);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->textBuffer, wk->formatBuffer);
    } else {
        GFL_MessageDataLoadStringBuffer(wk->msgData, msgId, wk->textBuffer);
    }
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(wk->windows[index]), 0, 0, wk->textBuffer, wk->font, TEXT_COLOR);
    BmpWindow_FlushChar(wk->windows[index]);
    BmpWindow_FlushMap(wk->windows[index]);
}

static void CommXtransceiverField_UpdateStatus(CommXtransceiverFieldWork *wk) {
    BOOL changed = FALSE;
    int newIndex = 0;
    GameCommSys *comm = GSYS_GetGameCommSystem(wk->gsys);
    u32 state = Intrude_GetAlertState(comm);

    if (wk->newBeaconSeen == 0) {
        newIndex = 0;
        if (GameBeaconSystem_GetNextNew(&newIndex) != GAME_BEACON_LOG_MAX) {
            wk->newBeaconSeen = 1;
        }
    }
    if (wk->roomPlayerCount != wk->previousRoomPlayerCount) {
        changed = TRUE;
    }
    if (wk->previousWifiState != wk->wifiState) {
        changed = TRUE;
    }
    CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_LABEL, Bank0026_Text_UnionRoom, FALSE,
                                         FALSE, wk);
    CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_LABEL,
                                         Bank0026_Text_WirelessDistribution, FALSE, FALSE, wk);
    CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_LABEL, Bank0026_Text_CGearDetected, FALSE,
                                         FALSE, wk);
    if (state == 0) {
        WordSetNumber(wk->wordSet, 0, wk->roomPlayerCount, 2, 0, TRUE);
        CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_COUNT, Bank0026_Text_Ppl, changed,
                                             TRUE, wk);
        if (wk->wifiState & 0x20) {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS, Bank0026_Text_Yes,
                                                 changed, TRUE, wk);
        } else {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS, Bank0026_Text_No,
                                                 changed, TRUE, wk);
        }
        if (wk->newBeaconSeen != 0) {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS, Bank0026_Text_Yes,
                                                 changed, TRUE, wk);
        } else {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS, Bank0026_Text_No, changed,
                                                 TRUE, wk);
        }
    } else {
        CommXtransceiverField_FreeWindow5(COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_COUNT, wk);
        CommXtransceiverField_FreeWindow5(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS, wk);
        CommXtransceiverField_FreeWindow5(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS, wk);
    }
    if (state == 2) {
        if (wk->shownPeerResult != Intrude_CountEventPeers(comm)) {
            wk->shownAlertState = 0;
        }
    }
    if (wk->shownAlertState != state) {
        switch (state) {
        case 0:
            CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
            CommXtransceiverField_FreeWindow7(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, wk);
            GFL_MessageDataLoadStringBuffer(wk->msgData, Bank0026_Text_Entralink, wk->textBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, wk, &sMessageWindow,
                                               sTitleCenterX, sTitleCenterY);
            break;
        case 1:
            CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
            CommXtransceiverField_FreeWindow7(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, wk);
            GFL_MessageDataLoadStringBuffer(wk->msgData, Bank0026_Text_Empty_8, wk->textBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, wk, &sCallWindow,
                                               sTitleCenterX, sTitleCenterY);
            break;
        case 2: {
            u32 caller = Intrude_CountEventPeers(comm);

            wk->shownPeerResult = caller;
            CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
            CommXtransceiverField_FreeWindow7(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, wk);
            WordSetNumber(wk->wordSet, 0, caller, 1, 0, TRUE);
            GFL_MessageDataLoadStringBuffer(wk->msgData, Bank0026_Text_Empty_9, wk->formatBuffer);
            GFL_WordSetFormatStringBuffer(wk->wordSet, wk->textBuffer, wk->formatBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, wk, &sCallWindow,
                                               sTitleCenterX, sTitleCenterY);
            break;
        }
        case 3:
            GFL_MessageDataLoadStringBuffer(wk->msgData, Bank0026_Text_Empty_10, wk->textBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, wk, &sCallWindow,
                                               sTitleCenterX, sTitleCenterY);
            if (Intrude_GetRequesterStatus(comm, wk->textBuffer)) {
                CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, wk, &sNoticeWindow,
                                                   NULL, NULL);
                CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], TRUE);
            }
            break;
        }
        wk->shownAlertState = state;
    }
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_Run(CommXtransceiverFieldWork *wk) {
    if (GFL_WipeIsFinished()) {
        GFL_BMN_Main(wk->buttonManager);
    }
    CommXtransceiverField_AnimateIcon(wk);
    CommXtransceiverField_UpdateStatus(wk);
}

static void CommXtransceiverField_InitMessage(CommXtransceiverFieldWork *wk) {
    wk->unusedMessage = GFL_StringBufCreate(100, wk->heapId);
    GFL_MessageDataLoadStringBuffer(wk->msgData, Bank0026_Text_Empty_3, wk->unusedMessage);
    wk->statusColor = TEXT_COLOR;
    wk->statusFlags = 1;
    GFL_StringBufFree(wk->unusedMessage);
}

static void CommXtransceiverField_AnimateIcon(CommXtransceiverFieldWork *wk) {
    switch (Intrude_GetAlertState(GSYS_GetGameCommSystem(wk->gsys))) {
    case 0:
    case 1:
        if (CellActor_GetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON]) == 20) {
            CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON], FALSE);
            CellActor_SetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_ENTRALINK_BUTTON);
        }
        break;
    case 2:
    case 3:
        if (CellActor_GetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_ENTRALINK_BUTTON) {
            CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON], TRUE);
            CellActor_SetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON], 20);
        }
        break;
    }
}

static void CommXtransceiverField_SetAnswerMode(CommXtransceiverFieldWork *wk, int index) {
    u8 *mac;

    GFL_NetGetInitData();
    mac = GFL_NetGetBeaconMac(index);
    wk->param->commParam.startMode = COMM_XTRANSCEIVER_START_ANSWER;
    MI_CpuCopy8(mac, wk->param->commParam.parentMac, 6);
}

static void CommXtransceiverField_SetCallMode(CommXtransceiverFieldWork *wk) {
    u8 mac[6] = { 0, 0, 0, 0, 0, 0 };

    GFL_NetGetInitData();
    wk->param->commParam.startMode = COMM_XTRANSCEIVER_START_CALL;
    MI_CpuCopy8(mac, wk->param->commParam.parentMac, 6);
}

static void CommXtransceiverField_UpdateCalls(CommXtransceiverFieldWork *wk) {
    int found = WirelessScanDwc_FindFriendInvite(GameData_GetWifiList(wk->gameData));

    if (found != -1) {
        void *beacon = GFL_NetGetBeaconData(found);
        StrBuf *name = GFL_StringBufCreate(200, wk->heapId);

        GFL_StringBufLoadFixedString(name, XtransceiverCommBeacon_GetPlayerName(beacon), 8);
        if (!CellActor_IsVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR])) {
            GFL_StringBufLoadFixedString(wk->callerName, XtransceiverCommBeacon_GetPlayerName(beacon), 8);
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->nameWindow), 0);
            GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(wk->nameWindow), 0, 0, wk->callerName, wk->font,
                                           TEXT_COLOR);
            BmpWindow_FlushChar(wk->nameWindow);
            BmpWindow_FlushMap(wk->nameWindow);
            CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], TRUE);
            GFL_BGSystemQueueScriptLoad(5);
            CommXtransceiverField_SetAnswerMode(wk, found);
        }
        GFL_StringBufFree(name);
        FieldSound_RingRingtone(GameData_GetFieldSoundSystem(wk->gameData));
        if (CellActor_GetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE) {
            CellActor_SetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_CALL_RINGING);
        }
        if (CellActor_GetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_BUTTON) {
            CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON], TRUE);
            CellActor_SetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_RINGING);
        }
    } else {
        FieldSound_StopRingtone(GameData_GetFieldSoundSystem(wk->gameData));
        CellActor_SetVisible(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->nameWindow), 0);
        BmpWindow_FlushChar(wk->nameWindow);
        CommXtransceiverField_SetCallMode(wk);
        if (CellActor_GetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_RINGING) {
            CellActor_SetAutoAnim(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON], FALSE);
            CellActor_SetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_BUTTON);
        }
        if (CellActor_GetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_CALL_RINGING) {
            CellActor_SetSequence(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE);
        }
    }
}

static void CommXtransceiverField_OnBeacon(void *arg, const void *beacon, int gameCommandBase, u8 childCount) {
    CommXtransceiverFieldWork *wk = arg;
    int i;
    int j;

    if (gameCommandBase >= 20 && gameCommandBase <= 27) {
        for (i = 0; i < ROOM_BEACON_COUNT; i++) {
            if (wk->roomBeacons[i].timer != 0 &&
                GFL_STD_MemCmp(wk->roomBeacons[i].mac, (const u8 *)beacon + 4, 6) == 0) {
                wk->roomBeacons[i].timer = ROOM_BEACON_FRAMES;
                wk->roomBeacons[i].count = childCount;
                return;
            }
        }
        for (j = 0; j < ROOM_BEACON_COUNT; j++) {
            if (wk->roomBeacons[j].timer == 0) {
                MI_CpuCopy8((const u8 *)beacon + 4, wk->roomBeacons[j].mac, 6);
                wk->roomBeacons[j].timer = ROOM_BEACON_FRAMES;
                wk->roomBeacons[j].count = childCount;
                return;
            }
        }
    }
}

static void CommXtransceiverField_TickRoomBeacons(CommXtransceiverFieldWork *wk) {
    int i;

    for (i = 0; i < ROOM_BEACON_COUNT; i++) {
        if (wk->roomBeacons[i].timer != 0) {
            wk->roomBeacons[i].timer--;
        }
    }
}

static u32 CommXtransceiverField_CountRoomPlayers(CommXtransceiverFieldWork *wk) {
    int i;
    u32 total = 0;

    for (i = 0; i < ROOM_BEACON_COUNT; i++) {
        if (wk->roomBeacons[i].timer != 0) {
            total += wk->roomBeacons[i].count;
        }
    }
    return total;
}

static void CommXtransceiverField_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

static const CellActorSystemSetup sCommXtransceiverFieldCellActorSetup = { 0, 0,   0,   512, 4,   124, 4, 124,
                                                                           0, 100, 100, 100, 100, 16,  16 };

const GameProcFunctions COMM_XTRANSCEIVER_FIELD_PROC_FUNCTIONS = {
    CommXtransceiverFieldApp_Init,
    CommXtransceiverFieldApp_Main,
    CommXtransceiverFieldApp_Exit,
};

static BOOL CommXtransceiverFieldApp_Init(GameProc *proc, u32 *state, void *param, void *work) {
    CommXtransceiverFieldWork *wk;
    CommXtransceiverFieldParam *fieldParam = param;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_COMM_XTRANSCEIVER_FIELD, 0x18000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(CommXtransceiverFieldWork), HEAPID_COMM_XTRANSCEIVER_FIELD);
    MI_CpuFill8(wk, 0, sizeof(CommXtransceiverFieldWork));
    wk->heapId = HEAPID_COMM_XTRANSCEIVER_FIELD;
    wk->gameData = fieldParam->gameData;
    wk->gsys = fieldParam->gsys;
    GFL_BGSystemSetDisplayLayout(1);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(wk->heapId);
    BmpWindow_InitAllocator(wk->heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&sCommXtransceiverFieldVRAMConfig);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    CellActorSystem_Create(&sCommXtransceiverFieldCellActorSetup, &sCommXtransceiverFieldVRAMConfig, wk->heapId);
    wk->unit = CellActorUnit_Create(40, 0, wk->heapId);
    wk->vblankTask = GFL_VBlankTCBAdd(CommXtransceiverField_VBlank, wk, 0);
    CommXtransceiverField_InitBG(wk);
    CommXtransceiverField_InitGraphics(wk);
    wk->wordSet = GFL_WordSetSystemCreate(11, 200, wk->heapId);
    wk->tcbManager = GFL_TCBExManagerCreate(wk->heapId, wk->heapId, 1, 0);
    wk->queue = PrintQueue_CreateDefault(wk->heapId);
    wk->taskMenuResource = AppTaskMenuResource_Create(5, 13, wk->font, wk->queue, wk->heapId);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG0, 15, 4);
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    CommXtransceiverField_SetFunctionLine(wk, CommXtransceiverField_InitUI, 1739);
    wk->param = fieldParam;
    GFL_NetGetInitData();
    wk->param->commParam.startMode = COMM_XTRANSCEIVER_START_CALL;
    wk->param->commParam.gameData = wk->gameData;
    GFL_NetSetIconScreen(FALSE, wk->heapId);
    if (GFL_NetIsInitialized()) {
        // The callback takes the command as an int; net_whpipe.h says u8
        NetWhpipe_SetScanCallback((void (*)(void *, const void *, u8, u8))CommXtransceiverField_OnBeacon, wk);
    }
    GCTX_HIDSetUsingTouch(TRUE);
    return TRUE;
}

static BOOL CommXtransceiverFieldApp_Main(GameProc *proc, u32 *state, void *param, void *work) {
    CommXtransceiverFieldWork *wk = work;
    BOOL result = TRUE;

    if (wk->func != NULL) {
        wk->func(wk);
        result = FALSE;
    }
    if (wk->taskMenu != NULL) {
        AppTaskMenu_Update(wk->taskMenu);
    }
    if (wk->mode != COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT) {
        CommXtransceiverField_UpdateCalls(wk);
    }
    CommXtransceiverField_TickRoomBeacons(wk);
    CellActorSystem_Draw();
    if (GFL_NetIsInitialized()) {
        wk->previousWifiState = wk->wifiState;
        wk->wifiState = WirelessScanDwc_GetStatus(GameData_GetWifiList(wk->gameData));
        wk->previousRoomPlayerCount = wk->roomPlayerCount;
        wk->roomPlayerCount = CommXtransceiverField_CountRoomPlayers(wk);
    }
    GFL_TCBExManagerUpdate(wk->tcbManager);
    PrintQueue_Main(wk->queue);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, wk->scroll);
    wk->scroll--;
    if (GFL_WipeIsFinished() && !wk->leaving) {
        GSYS_TryBootGameComm(wk->gsys);
    }
    if (GFL_WipeIsFinished() && GSYS_IsLowBatteryCGearOff(wk->gsys)) {
        wk->mode = COMM_XTRANSCEIVER_FIELD_MODE_CLOSE;
        result = TRUE;
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
    }
    return result;
}

static BOOL CommXtransceiverFieldApp_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    CommXtransceiverFieldWork *wk = work;
    CommXtransceiverFieldParam *fieldParam = param;
    int i;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        NetWhpipe_SetScanCallback(NULL, NULL);
    }
    CommXtransceiverField_FreeGraphics(wk);
    fieldParam->mode = wk->mode;
    GFL_TCBExManagerFree(wk->tcbManager);
    GFL_BGSystemReleaseBG(5);
    PrintQueue_Clear(wk->queue);
    PrintQueue_Free(wk->queue);
    for (i = 0; i < 3; i++) {
        CellActor_Delete(wk->actors[i]);
    }
    CellActor_Delete(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR]);
    CellActor_Delete(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR]);
    CellActor_Delete(wk->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE]);
    CellActorSystem_FreePltt(wk->palette);
    CellActorSystem_FreeChars(wk->chars);
    CellActorSystem_FreeCellAnims(wk->cellAnims);
    GFL_TCBRemove(wk->vblankTask);
    CellActorUnit_Delete(wk->unit);
    CellActorSystem_Delete();
    if (wk->stream != NULL) {
        PrintStream_Delete(wk->stream);
    }
    GFL_WordSetSystemFree(wk->wordSet);
    if (wk->taskMenu != NULL) {
        AppTaskMenu_Free(wk->taskMenu);
        wk->taskMenu = NULL;
    }
    if (wk->bmpWindow != NULL) {
        BmpWindow_Free(wk->bmpWindow);
    }
    AppTaskMenuResource_Free(wk->taskMenuResource);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_COMM_XTRANSCEIVER_FIELD);
    return TRUE;
}
