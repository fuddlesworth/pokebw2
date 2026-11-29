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
typedef void (*CommXtransceiverFieldFunction)(CommXtransceiverFieldWork *work);
typedef BOOL (*CommXtransceiverFieldButtonFunction)(u32 button, CommXtransceiverFieldWork *work);

struct CommXtransceiverFieldWork {
    // The function that runs each frame, none to leave
    CommXtransceiverFieldFunction func;
    CommXtransceiverFieldButtonFunction buttonFunction;
    // What the screen leaves to do: 0 to wait, 1 to start the video chat
    int mode;
    HeapID heapId;
    BmpWindow *windows[WINDOW_COUNT];
    BmpWindow *nameWindow;
    ButtonManager *buttonManager;
    MessageData *messageData;
    WordSet *wordSet;
    Font *font;
    StringBuf *formatBuffer;
    StringBuf *textBuffer;
    StringBuf *callerName;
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
    BmpWindow *bmpWindow;
    PrintStream *stream;
    TCBExManager *tcbManager;
    PrintQueue *queue;
    AppTaskMenu *taskMenu;
    StringBuf *unusedMessage;
    // The status text's color, set but never read
    u16 statusColor;
    // The status text's flags, set but never read
    int statusFlags;
    u8 padding334[0xc];
    AppTaskMenuResource *taskMenuResource;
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
static void CommXtransceiverField_SetFunction(CommXtransceiverFieldWork *work, CommXtransceiverFieldFunction func);
static void CommXtransceiverField_SetFunctionLine(CommXtransceiverFieldWork *work, CommXtransceiverFieldFunction func,
                                                  int line);
static void CommXtransceiverField_InitBG(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_CreateWindows(int count, const u32 *messageIds, CommXtransceiverFieldWork *work,
                                                CommXtransceiverFieldWindowParam *params, const int *centersX,
                                                const int *centersY);
static void CommXtransceiverField_CreateWindow(u32 index, CommXtransceiverFieldWork *work,
                                               CommXtransceiverFieldWindowParam *param, const int *centersX,
                                               const int *centersY);
static void CommXtransceiverField_FreeWindow5(u32 index, CommXtransceiverFieldWork *work);
static void CommXtransceiverField_FreeWindow7(u32 index, CommXtransceiverFieldWork *work);
static void CommXtransceiverField_FreeWindows(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_ButtonCallback(u32 button, u32 event, void *work);
static void CommXtransceiverField_AddPaletteOffsets(u16 (*palettes)[16], const u16 *offsets, int count);
static void CommXtransceiverField_InitActors(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_InitGraphics(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_InitUI(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_FreeGraphics(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_WaitExitWipe(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_StartExit(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_QueueStartExit(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_Idle(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_StartPress(CommXtransceiverFieldWork *work);
static BOOL CommXtransceiverField_OnButton(u32 button, CommXtransceiverFieldWork *work);
static void CommXtransceiverField_DrawWindowText(u32 index, u32 messageId, BOOL redraw, BOOL format,
                                                 CommXtransceiverFieldWork *work);
static void CommXtransceiverField_UpdateStatus(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_Run(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_InitMessage(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_AnimateIcon(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_SetAnswerMode(CommXtransceiverFieldWork *work, int index);
static void CommXtransceiverField_SetCallMode(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_UpdateCalls(CommXtransceiverFieldWork *work);
static void CommXtransceiverField_OnBeacon(void *arg, const void *beacon, int gameCommandBase, u8 childCount);
static void CommXtransceiverField_TickRoomBeacons(CommXtransceiverFieldWork *work);
static u32 CommXtransceiverField_CountRoomPlayers(CommXtransceiverFieldWork *work);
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

static void CommXtransceiverField_SetFunction(CommXtransceiverFieldWork *work, CommXtransceiverFieldFunction func) {
    work->func = func;
}

static void CommXtransceiverField_SetFunctionLine(CommXtransceiverFieldWork *work, CommXtransceiverFieldFunction func,
                                                  int line) {
    CommXtransceiverField_SetFunction(work, func);
}

static void CommXtransceiverField_InitBG(CommXtransceiverFieldWork *work) {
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

static void CommXtransceiverField_CreateWindows(int count, const u32 *messageIds, CommXtransceiverFieldWork *work,
                                                CommXtransceiverFieldWindowParam *params, const int *centersX,
                                                const int *centersY) {
    int i;
    int j;

    work->windowCount = count;
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x180, 0x20, work->heapId);
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (work->windows[i] != NULL) {
            BmpWindow_ClearScreen(work->windows[i]);
            BmpWindow_ClearFrame(work->windows[i], 2);
            BmpWindow_Free(work->windows[i]);
        }
        work->windows[i] = NULL;
    }
    for (j = 0; j < count; j++) {
        s32 x;
        s32 y;

        work->windows[j] =
            BmpWindow_CreateDynamic(7, params[j].x, params[j].y, params[j].width, params[j].height, 13, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[j]), 0);
        GFL_MessageDataLoadStringBuffer(work->messageData, messageIds[j], work->textBuffer);
        if (centersX != NULL) {
            x = centersX[j] - GFL_FontGetBlockWidth(work->textBuffer, work->font, 0) / 2;
        } else {
            x = 0;
        }
        if (centersY != NULL) {
            y = centersY[j] - GFL_FontGetBlockHeight(work->textBuffer, work->font) / 2;
        } else {
            y = 0;
        }
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[j]), x, y, work->textBuffer, work->font,
                                       TEXT_COLOR);
        BmpWindow_FlushChar(work->windows[j]);
        BmpWindow_FlushMap(work->windows[j]);
    }
    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_CreateWindow(u32 index, CommXtransceiverFieldWork *work,
                                               CommXtransceiverFieldWindowParam *param, const int *centersX,
                                               const int *centersY) {
    s32 x;
    s32 y;

    if (work->windows[index] != NULL) {
        BmpWindow_ClearScreen(work->windows[index]);
        BmpWindow_ClearFrame(work->windows[index], 2);
        BmpWindow_Free(work->windows[index]);
        work->windows[index] = NULL;
    }
    work->windows[index] = BmpWindow_CreateDynamic(7, param->x, param->y, param->width, param->height, 13, FALSE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[index]), 0);
    if (centersX != NULL) {
        x = centersX[index] - GFL_FontGetBlockWidth(work->textBuffer, work->font, 0) / 2;
    } else {
        x = 0;
    }
    if (centersY != NULL) {
        y = centersY[index] - GFL_FontGetBlockHeight(work->textBuffer, work->font) / 2;
    } else {
        y = 0;
    }
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[index]), x, y, work->textBuffer, work->font,
                                   TEXT_COLOR);
    BmpWindow_FlushChar(work->windows[index]);
    BmpWindow_FlushMap(work->windows[index]);
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_FreeWindow5(u32 index, CommXtransceiverFieldWork *work) {
    if (work->windows[index] != NULL) {
        BmpWindow_ClearScreen(work->windows[index]);
        BmpWindow_ClearFrame(work->windows[index], 2);
        BmpWindow_Free(work->windows[index]);
    }
    work->windows[index] = NULL;
    GFL_BGSystemQueueScriptLoad(5);
}

static void CommXtransceiverField_FreeWindow7(u32 index, CommXtransceiverFieldWork *work) {
    if (work->windows[index] != NULL) {
        BmpWindow_ClearScreen(work->windows[index]);
        BmpWindow_ClearFrame(work->windows[index], 2);
        BmpWindow_Free(work->windows[index]);
    }
    work->windows[index] = NULL;
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_FreeWindows(CommXtransceiverFieldWork *work) {
    int i;

    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (work->windows[i] != NULL) {
            BmpWindow_ClearScreen(work->windows[i]);
            GFL_BGSystemQueueScriptLoad(5);
            BmpWindow_ClearFrame(work->windows[i], 2);
            BmpWindow_Free(work->windows[i]);
        }
        work->windows[i] = NULL;
    }
    work->windowCount = 0;
}

static void CommXtransceiverField_ButtonCallback(u32 button, u32 event, void *data) {
    CommXtransceiverFieldWork *work = data;

    if (event == BMN_EVENT_TOUCH && work->buttonFunction != NULL) {
        if (!work->buttonFunction(button, work)) {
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

static void CommXtransceiverField_InitActors(CommXtransceiverFieldWork *work) {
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
        work->actors[i] = CellActor_Create(work->unit, work->chars, work->palette, work->cellAnims, &setup,
                                           CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], TRUE);
    }
    setup.x = 128;
    setup.y = 96;
    setup.sequence = COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE;
    setup.priority = 0;
    setup.bgPriority = 2;
    work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR] = CellActor_Create(
        work->unit, work->chars, work->palette, work->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR], TRUE);
    CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR], TRUE);
    CellActor_SetObjMode(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR], TRUE);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = COMM_XTRANSCEIVER_FIELD_ANIM_CALLER_INDICATOR;
    setup.priority = 0;
    setup.bgPriority = 2;
    work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR] = CellActor_Create(
        work->unit, work->chars, work->palette, work->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], TRUE);
    CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], FALSE);
    CellActor_SetObjMode(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], TRUE);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = COMM_XTRANSCEIVER_FIELD_ANIM_LEGACY_NOTICE;
    setup.priority = 0;
    setup.bgPriority = 2;
    work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE] = CellActor_Create(
        work->unit, work->chars, work->palette, work->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], TRUE);
    CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
    CellActor_SetObjMode(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], TRUE);
}

static void CommXtransceiverField_InitGraphics(CommXtransceiverFieldWork *work) {
    ArcTool *arc;
    NNSG2dPaletteData *palette;
    void *file;

    work->textBuffer = GFL_StringBufCreate(200, work->heapId);
    work->callerName = GFL_StringBufCreate(200, work->heapId);
    work->formatBuffer = GFL_StringBufCreate(200, work->heapId);
    work->nameWindow = BmpWindow_CreateDynamic(5, 16, 10, 10, 2, 13, FALSE);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, 26, work->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0, work->heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 1, &palette, work->heapId);
    MI_CpuCopy8(palette->pRawData, work->palettes, sizeof(work->palettes));
    MI_CpuCopy8(palette->pRawData, work->adjustedPalettes, sizeof(work->palettes));
    CommXtransceiverField_AddPaletteOffsets(work->adjustedPalettes, sPaletteOffsets, PALETTE_COUNT);
    GFL_HeapFree(file);
    work->backgroundChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 9, 4, 0, (u16)work->backgroundChars, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 15, 6, 0, (u16)work->backgroundChars, 0, FALSE, work->heapId);
    work->chars = CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_SUB, work->heapId);
    work->palette = CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_SUB, 0, 0, 10, work->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 7, 16, work->heapId);
    GFL_ArcToolFree(arc);
    work->frameChars = LoadCursorImageEndOfHeap(5, 11, 0, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x180, 0x20, work->heapId);
    CommXtransceiverField_InitActors(work);
}

static const int sTitleCenterY[1] = { 16 };

static const TouchRect sCommXtransceiverFieldTouchRects[6] = {
    { 32, 80, 24, 128 }, { 32, 80, 128, 232 },  { 160, 192, 192, 255 },
    { 80, 104, 8, 64 },  { 80, 104, 192, 248 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static void CommXtransceiverField_InitUI(CommXtransceiverFieldWork *work) {
    u32 messageIds[2] = { Bank0026_Text_Entralink, Bank0026_Text_Xtransceiver };

    CommXtransceiverField_CreateWindows(2, messageIds, work, sButtonWindows, sButtonCenterX, sButtonCenterY);
    work->buttonManager =
        GFL_BMN_Create(sCommXtransceiverFieldTouchRects, CommXtransceiverField_ButtonCallback, work, work->heapId);
    work->buttonFunction = CommXtransceiverField_OnButton;
    CommXtransceiverField_InitMessage(work);
    CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_Run, 795);
}

static void CommXtransceiverField_FreeGraphics(CommXtransceiverFieldWork *work) {
    GFL_TextRndResetColorIndexLUT();
    CommXtransceiverField_FreeWindows(work);
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeCharMemory(5, (u16)work->frameChars, (u16)(work->frameChars >> 16));
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
    GFL_StringBufFree(work->textBuffer);
    GFL_StringBufFree(work->formatBuffer);
    GFL_StringBufFree(work->callerName);
    BmpWindow_Free(work->nameWindow);
}

static void CommXtransceiverField_WaitExitWipe(CommXtransceiverFieldWork *work) {
    if (GFL_WipeIsFinished()) {
        if (work->mode == COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT) {
            if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(work->gsys))) {
                CommXtransceiverField_SetFunctionLine(work, NULL, 833);
            }
        } else {
            CommXtransceiverField_SetFunctionLine(work, NULL, 837);
        }
    }
}

static void CommXtransceiverField_StartExit(CommXtransceiverFieldWork *work) {
    work->leaving = TRUE;
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
    NetWhpipe_SetScanCallback(NULL, NULL);
    if (work->mode == COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT) {
        if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(work->gsys))) {
            GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(work->gsys));
        }
    }
    CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_WaitExitWipe, 862);
}

static void CommXtransceiverField_QueueStartExit(CommXtransceiverFieldWork *work) {
    CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_StartExit, 879);
}

static void CommXtransceiverField_Idle(CommXtransceiverFieldWork *work) {
}

static void CommXtransceiverField_StartPress(CommXtransceiverFieldWork *work) {
    CellActorCallback callback;
    int index = work->selected;

    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = (NNSG2dAnmCallBackPtr)CommXtransceiverField_QueueStartExit;
    if (index == COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK_ALTERNATE) {
        index = COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON;
    } else if (index == COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER_ALTERNATE) {
        index = COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON;
    }
    CellActor_SetAutoAnim(work->actors[index], TRUE);
    CellActor_SetAnimCallback(work->actors[index], &callback);
    CellActor_RestartAnim(work->actors[index]);
    CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_Idle, 912);
}

static BOOL CommXtransceiverField_OnButton(u32 button, CommXtransceiverFieldWork *work) {
    GameCommSystem *comm = GSYS_GetGameCommSystem(work->gsys);

    work->selected = button;
    switch (button) {
    case COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK:
    case COMM_XTRANSCEIVER_FIELD_TOUCH_ENTRALINK_ALTERNATE:
        work->param->exitArgument = Intrude_GetAlertState(comm);
        work->mode = COMM_XTRANSCEIVER_FIELD_MODE_ENTRALINK_RETURN;
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_StartPress, 964);
        break;
    case COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER:
    case COMM_XTRANSCEIVER_FIELD_TOUCH_XTRANSCEIVER_ALTERNATE:
        work->mode = COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT;
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_StartPress, 973);
        break;
    case COMM_XTRANSCEIVER_FIELD_TOUCH_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        work->mode = COMM_XTRANSCEIVER_FIELD_MODE_CLOSE;
        CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_StartPress, 979);
        break;
    }
    return TRUE;
}

static void CommXtransceiverField_DrawWindowText(u32 index, u32 messageId, BOOL redraw, BOOL format,
                                                 CommXtransceiverFieldWork *work) {
    if (work->windows[index] != NULL && redraw == 0) {
        return;
    }
    if (work->windows[index] == NULL) {
        work->windows[index] =
            BmpWindow_CreateDynamic(7, sStatusWindows[index].x, sStatusWindows[index].y, sStatusWindows[index].width,
                                    sStatusWindows[index].height, 13, FALSE);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[index]), 0);
    if (format != 0) {
        GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->formatBuffer);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->textBuffer, work->formatBuffer);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->textBuffer);
    }
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[index]), 0, 0, work->textBuffer, work->font,
                                   TEXT_COLOR);
    BmpWindow_FlushChar(work->windows[index]);
    BmpWindow_FlushMap(work->windows[index]);
}

static void CommXtransceiverField_UpdateStatus(CommXtransceiverFieldWork *work) {
    BOOL changed = FALSE;
    int newIndex = 0;
    GameCommSystem *comm = GSYS_GetGameCommSystem(work->gsys);
    u32 state = Intrude_GetAlertState(comm);

    if (work->newBeaconSeen == 0) {
        newIndex = 0;
        if (GameBeaconSystem_GetNextNew(&newIndex) != GAME_BEACON_LOG_MAX) {
            work->newBeaconSeen = 1;
        }
    }
    if (work->roomPlayerCount != work->previousRoomPlayerCount) {
        changed = TRUE;
    }
    if (work->previousWifiState != work->wifiState) {
        changed = TRUE;
    }
    CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_LABEL, Bank0026_Text_UnionRoom, FALSE,
                                         FALSE, work);
    CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_LABEL,
                                         Bank0026_Text_WirelessDistribution, FALSE, FALSE, work);
    CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_LABEL, Bank0026_Text_CGearDetected, FALSE,
                                         FALSE, work);
    if (state == 0) {
        WordSetNumber(work->wordSet, 0, work->roomPlayerCount, 2, 0, TRUE);
        CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_COUNT, Bank0026_Text_Ppl, changed,
                                             TRUE, work);
        if (work->wifiState & 0x20) {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS, Bank0026_Text_Yes,
                                                 changed, TRUE, work);
        } else {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS, Bank0026_Text_No,
                                                 changed, TRUE, work);
        }
        if (work->newBeaconSeen != 0) {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS, Bank0026_Text_Yes,
                                                 changed, TRUE, work);
        } else {
            CommXtransceiverField_DrawWindowText(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS, Bank0026_Text_No, changed,
                                                 TRUE, work);
        }
    } else {
        CommXtransceiverField_FreeWindow5(COMM_XTRANSCEIVER_FIELD_WINDOW_ROOM_COUNT, work);
        CommXtransceiverField_FreeWindow5(COMM_XTRANSCEIVER_FIELD_WINDOW_DISTRIBUTION_STATUS, work);
        CommXtransceiverField_FreeWindow5(COMM_XTRANSCEIVER_FIELD_WINDOW_CGEAR_STATUS, work);
    }
    if (state == 2) {
        if (work->shownPeerResult != Intrude_CountEventPeers(comm)) {
            work->shownAlertState = 0;
        }
    }
    if (work->shownAlertState != state) {
        switch (state) {
        case 0:
            CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
            CommXtransceiverField_FreeWindow7(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, work);
            GFL_MessageDataLoadStringBuffer(work->messageData, Bank0026_Text_Entralink, work->textBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, work, &sMessageWindow,
                                               sTitleCenterX, sTitleCenterY);
            break;
        case 1:
            CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
            CommXtransceiverField_FreeWindow7(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, work);
            GFL_MessageDataLoadStringBuffer(work->messageData, Bank0026_Text_Empty_8, work->textBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, work, &sCallWindow,
                                               sTitleCenterX, sTitleCenterY);
            break;
        case 2: {
            u32 caller = Intrude_CountEventPeers(comm);

            work->shownPeerResult = caller;
            CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], FALSE);
            CommXtransceiverField_FreeWindow7(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, work);
            WordSetNumber(work->wordSet, 0, caller, 1, 0, TRUE);
            GFL_MessageDataLoadStringBuffer(work->messageData, Bank0026_Text_Empty_9, work->formatBuffer);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->textBuffer, work->formatBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, work, &sCallWindow,
                                               sTitleCenterX, sTitleCenterY);
            break;
        }
        case 3:
            GFL_MessageDataLoadStringBuffer(work->messageData, Bank0026_Text_Empty_10, work->textBuffer);
            CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_ENTRALINK, work, &sCallWindow,
                                               sTitleCenterX, sTitleCenterY);
            if (Intrude_GetRequesterStatus(comm, work->textBuffer)) {
                CommXtransceiverField_CreateWindow(COMM_XTRANSCEIVER_FIELD_WINDOW_LEGACY_NOTICE, work, &sNoticeWindow,
                                                   NULL, NULL);
                CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE], TRUE);
            }
            break;
        }
        work->shownAlertState = state;
    }
    GFL_BGSystemQueueScriptLoad(7);
}

static void CommXtransceiverField_Run(CommXtransceiverFieldWork *work) {
    if (GFL_WipeIsFinished()) {
        GFL_BMN_Main(work->buttonManager);
    }
    CommXtransceiverField_AnimateIcon(work);
    CommXtransceiverField_UpdateStatus(work);
}

static void CommXtransceiverField_InitMessage(CommXtransceiverFieldWork *work) {
    work->unusedMessage = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, Bank0026_Text_Empty_3, work->unusedMessage);
    work->statusColor = TEXT_COLOR;
    work->statusFlags = 1;
    GFL_StringBufFree(work->unusedMessage);
}

static void CommXtransceiverField_AnimateIcon(CommXtransceiverFieldWork *work) {
    switch (Intrude_GetAlertState(GSYS_GetGameCommSystem(work->gsys))) {
    case 0:
    case 1:
        if (CellActor_GetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON]) == 20) {
            CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON], FALSE);
            CellActor_SetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_ENTRALINK_BUTTON);
        }
        break;
    case 2:
    case 3:
        if (CellActor_GetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_ENTRALINK_BUTTON) {
            CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON], TRUE);
            CellActor_SetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_ENTRALINK_BUTTON], 20);
        }
        break;
    }
}

static void CommXtransceiverField_SetAnswerMode(CommXtransceiverFieldWork *work, int index) {
    u8 *mac;

    GFL_NetGetInitData();
    mac = GFL_NetGetBeaconMac(index);
    work->param->commParam.startMode = COMM_XTRANSCEIVER_START_ANSWER;
    MI_CpuCopy8(mac, work->param->commParam.parentMac, 6);
}

static void CommXtransceiverField_SetCallMode(CommXtransceiverFieldWork *work) {
    u8 mac[6] = { 0, 0, 0, 0, 0, 0 };

    GFL_NetGetInitData();
    work->param->commParam.startMode = COMM_XTRANSCEIVER_START_CALL;
    MI_CpuCopy8(mac, work->param->commParam.parentMac, 6);
}

static void CommXtransceiverField_UpdateCalls(CommXtransceiverFieldWork *work) {
    int found = WirelessScanDwc_FindFriendInvite(GameData_GetWifiList(work->gameData));

    if (found != -1) {
        void *beacon = GFL_NetGetBeaconData(found);
        StringBuf *name = GFL_StringBufCreate(200, work->heapId);

        GFL_StringBufLoadFixedString(name, XtransceiverCommBeacon_GetPlayerName(beacon), 8);
        if (!CellActor_IsVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR])) {
            GFL_StringBufLoadFixedString(work->callerName, XtransceiverCommBeacon_GetPlayerName(beacon), 8);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->nameWindow), 0);
            GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->nameWindow), 0, 0, work->callerName, work->font,
                                           TEXT_COLOR);
            BmpWindow_FlushChar(work->nameWindow);
            BmpWindow_FlushMap(work->nameWindow);
            CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], TRUE);
            GFL_BGSystemQueueScriptLoad(5);
            CommXtransceiverField_SetAnswerMode(work, found);
        }
        GFL_StringBufFree(name);
        FieldSound_RingRingtone(GameData_GetFieldSoundSystem(work->gameData));
        if (CellActor_GetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE) {
            CellActor_SetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_CALL_RINGING);
        }
        if (CellActor_GetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_BUTTON) {
            CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON], TRUE);
            CellActor_SetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_RINGING);
        }
    } else {
        FieldSound_StopRingtone(GameData_GetFieldSoundSystem(work->gameData));
        CellActor_SetVisible(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR], FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->nameWindow), 0);
        BmpWindow_FlushChar(work->nameWindow);
        CommXtransceiverField_SetCallMode(work);
        if (CellActor_GetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_RINGING) {
            CellActor_SetAutoAnim(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON], FALSE);
            CellActor_SetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_XTRANSCEIVER_BUTTON],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_XTRANSCEIVER_BUTTON);
        }
        if (CellActor_GetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR]) ==
            COMM_XTRANSCEIVER_FIELD_ANIM_CALL_RINGING) {
            CellActor_SetSequence(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR],
                                  COMM_XTRANSCEIVER_FIELD_ANIM_CALL_IDLE);
        }
    }
}

static void CommXtransceiverField_OnBeacon(void *arg, const void *beacon, int gameCommandBase, u8 childCount) {
    CommXtransceiverFieldWork *work = arg;
    int i;
    int j;

    if (gameCommandBase >= 20 && gameCommandBase <= 27) {
        for (i = 0; i < ROOM_BEACON_COUNT; i++) {
            if (work->roomBeacons[i].timer != 0 &&
                GFL_STD_MemCmp(work->roomBeacons[i].mac, (const u8 *)beacon + 4, 6) == 0) {
                work->roomBeacons[i].timer = ROOM_BEACON_FRAMES;
                work->roomBeacons[i].count = childCount;
                return;
            }
        }
        for (j = 0; j < ROOM_BEACON_COUNT; j++) {
            if (work->roomBeacons[j].timer == 0) {
                MI_CpuCopy8((const u8 *)beacon + 4, work->roomBeacons[j].mac, 6);
                work->roomBeacons[j].timer = ROOM_BEACON_FRAMES;
                work->roomBeacons[j].count = childCount;
                return;
            }
        }
    }
}

static void CommXtransceiverField_TickRoomBeacons(CommXtransceiverFieldWork *work) {
    int i;

    for (i = 0; i < ROOM_BEACON_COUNT; i++) {
        if (work->roomBeacons[i].timer != 0) {
            work->roomBeacons[i].timer--;
        }
    }
}

static u32 CommXtransceiverField_CountRoomPlayers(CommXtransceiverFieldWork *work) {
    int i;
    u32 total = 0;

    for (i = 0; i < ROOM_BEACON_COUNT; i++) {
        if (work->roomBeacons[i].timer != 0) {
            total += work->roomBeacons[i].count;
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

static BOOL CommXtransceiverFieldApp_Init(GameProc *proc, u32 *state, void *param, void *data) {
    CommXtransceiverFieldWork *work;
    CommXtransceiverFieldParam *fieldParam = param;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_COMM_XTRANSCEIVER_FIELD, 0x18000);
    work = GFL_ProcInitSubsystem(proc, sizeof(CommXtransceiverFieldWork), HEAPID_COMM_XTRANSCEIVER_FIELD);
    MI_CpuFill8(work, 0, sizeof(CommXtransceiverFieldWork));
    work->heapId = HEAPID_COMM_XTRANSCEIVER_FIELD;
    work->gameData = fieldParam->gameData;
    work->gsys = fieldParam->gsys;
    GFL_BGSystemSetDisplayLayout(1);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&sCommXtransceiverFieldVRAMConfig);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    CellActorSystem_Create(&sCommXtransceiverFieldCellActorSetup, &sCommXtransceiverFieldVRAMConfig, work->heapId);
    work->unit = CellActorUnit_Create(40, 0, work->heapId);
    work->vblankTask = GFL_VBlankTCBAdd(CommXtransceiverField_VBlank, work, 0);
    CommXtransceiverField_InitBG(work);
    CommXtransceiverField_InitGraphics(work);
    work->wordSet = GFL_WordSetSystemCreate(11, 200, work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 1, 0);
    work->queue = PrintQueue_CreateDefault(work->heapId);
    work->taskMenuResource = AppTaskMenuResource_Create(5, 13, work->font, work->queue, work->heapId);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG0, 15, 4);
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    CommXtransceiverField_SetFunctionLine(work, CommXtransceiverField_InitUI, 1739);
    work->param = fieldParam;
    GFL_NetGetInitData();
    work->param->commParam.startMode = COMM_XTRANSCEIVER_START_CALL;
    work->param->commParam.gameData = work->gameData;
    GFL_NetSetIconScreen(FALSE, work->heapId);
    if (GFL_NetIsInitialized()) {
        // The callback takes the command as an int; net_whpipe.h says u8
        NetWhpipe_SetScanCallback((void (*)(void *, const void *, u8, u8))CommXtransceiverField_OnBeacon, work);
    }
    GCTX_HIDSetUsingTouch(TRUE);
    return TRUE;
}

static BOOL CommXtransceiverFieldApp_Main(GameProc *proc, u32 *state, void *param, void *data) {
    CommXtransceiverFieldWork *work = data;
    BOOL result = TRUE;

    if (work->func != NULL) {
        work->func(work);
        result = FALSE;
    }
    if (work->taskMenu != NULL) {
        AppTaskMenu_Update(work->taskMenu);
    }
    if (work->mode != COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT) {
        CommXtransceiverField_UpdateCalls(work);
    }
    CommXtransceiverField_TickRoomBeacons(work);
    CellActorSystem_Draw();
    if (GFL_NetIsInitialized()) {
        work->previousWifiState = work->wifiState;
        work->wifiState = WirelessScanDwc_GetStatus(GameData_GetWifiList(work->gameData));
        work->previousRoomPlayerCount = work->roomPlayerCount;
        work->roomPlayerCount = CommXtransceiverField_CountRoomPlayers(work);
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    PrintQueue_Main(work->queue);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->scroll);
    work->scroll--;
    if (GFL_WipeIsFinished() && !work->leaving) {
        GSYS_TryBootGameComm(work->gsys);
    }
    if (GFL_WipeIsFinished() && GSYS_IsLowBatteryCGearOff(work->gsys)) {
        work->mode = COMM_XTRANSCEIVER_FIELD_MODE_CLOSE;
        result = TRUE;
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
    }
    return result;
}

static BOOL CommXtransceiverFieldApp_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    CommXtransceiverFieldWork *work = data;
    CommXtransceiverFieldParam *fieldParam = param;
    int i;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        NetWhpipe_SetScanCallback(NULL, NULL);
    }
    CommXtransceiverField_FreeGraphics(work);
    fieldParam->mode = work->mode;
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_BGSystemReleaseBG(5);
    PrintQueue_Clear(work->queue);
    PrintQueue_Free(work->queue);
    for (i = 0; i < 3; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActor_Delete(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALL_INDICATOR]);
    CellActor_Delete(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_CALLER_INDICATOR]);
    CellActor_Delete(work->actors[COMM_XTRANSCEIVER_FIELD_ACTOR_LEGACY_NOTICE]);
    CellActorSystem_FreePltt(work->palette);
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreeCellAnims(work->cellAnims);
    GFL_TCBRemove(work->vblankTask);
    CellActorUnit_Delete(work->unit);
    CellActorSystem_Delete();
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    GFL_WordSetSystemFree(work->wordSet);
    if (work->taskMenu != NULL) {
        AppTaskMenu_Free(work->taskMenu);
        work->taskMenu = NULL;
    }
    if (work->bmpWindow != NULL) {
        BmpWindow_Free(work->bmpWindow);
    }
    AppTaskMenuResource_Free(work->taskMenuResource);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_COMM_XTRANSCEIVER_FIELD);
    return TRUE;
}
