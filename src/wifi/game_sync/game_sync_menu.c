// The ROM names this file gsync_menu.c.
// The Game Sync menu: three touch buttons, Game Sync itself (whose button also reflects the detected AP category), the
// Wi-Fi settings and return. The name is the ROM's string, from GFL_HeapAllocate's calls. Function names are ours.

#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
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
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"
#include "text/system/game_sync_menu.h"
#include "text/system/wifi_error.h"
#include "wifi/game_sync/game_sync.h"

// The menu shares the IR battle menu's heap
#define HEAPID_GAME_SYNC_MENU HEAPID_IRC_BATTLE_MENU

#define GAME_SYNC_MENU_BUTTON_WIN_MAX 4
#define GAME_SYNC_MENU_ACTOR_COUNT 3

// The touch buttons, and the actors drawn on them
enum {
    GAME_SYNC_MENU_BUTTON_GAME_SYNC,
    GAME_SYNC_MENU_BUTTON_WIFI_SETTINGS,
    GAME_SYNC_MENU_BUTTON_RETURN,
};

// The actors' first sequences. The Game Sync button also reflects the detected AP category
#define GAME_SYNC_MENU_SEQUENCE_GAME_SYNC 14
#define GAME_SYNC_MENU_SEQUENCE_WIFI_SETTINGS 13

// Sequences selected by WirelessScanDwc_GetStatus's AP categories, not link strength.
// 23 is never selected
enum {
    GAME_SYNC_MENU_SEQUENCE_KNOWN_ACCESS_POINT = 24,
    GAME_SYNC_MENU_SEQUENCE_HOTSPOT = 22,
    GAME_SYNC_MENU_SEQUENCE_OTHER_ACCESS_POINT = 21,
};

typedef struct GameSyncMenuWork GameSyncMenuWork;
typedef void (*GameSyncMenuStateFunction)(GameSyncMenuWork *work);
typedef BOOL (*GameSyncMenuTouchFunction)(u32 button, GameSyncMenuWork *work);

// A window's rectangle, in tiles
typedef struct {
    u32 x;
    u32 y;
    u32 width;
    u32 height;
} GameSyncMenuWindowRect;

struct GameSyncMenuWork {
    GameSyncMenuStateFunction state;
    // What a touched button does
    GameSyncMenuTouchFunction touchFunction;
    // The proc's result, a GSYNC_RESULT_*
    u32 result;
    u16 heapId;
    BmpWindow *buttonWins[GAME_SYNC_MENU_BUTTON_WIN_MAX];
    ButtonManager *buttonManager;
    MessageData *messageData;
    // The messages for the Wi-Fi settings on a DSi
    MessageData *dsiMessageData;
    u32 unk2C;
    Font *font;
    u32 unk34;
    StringBuf *stringBuf;
    // The message window's frame, as LoadCursorImageEndOfHeap gives it
    u32 frameChars;
    // The sub screen BG's characters
    u32 bgChars;
    // The sub screen's first 7 palettes, as loaded and brightened
    u16 palettes[2][7][16];
    u8 unk204[0x20];
    BmpWindow *messageWindow;
    PrintStream *printStream;
    KeyCursor *keyCursor;
    TCBExManager *tcbManager;
    PrintQueue *printQueue;
    AppTaskMenu *yesNoMenu;
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *menuResource;
    EventGameSync *param;
    u32 buttonCount;
    GameData *gameData;
    GameSystem *gsys;
    // The scroll of the sub screen's background
    s32 bgScroll;
    u32 unk26C;
    // The button touched
    u32 selected;
    u32 unk274;
    // The wireless status, from WirelessScanDwc_GetStatus, and the last frame's
    u32 wifiStatus;
    u32 previousWifiStatus;
    // The sub screen's palettes kept while they are dimmed
    u16 *objPalettes;
    u16 *bgPalettes;
    WaitIcon *waitIcon;
    // Set once the menu ends and no longer boots the game's communication
    BOOL ending;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u32 unk29C;
    CellActor *actors[GAME_SYNC_MENU_ACTOR_COUNT];
    CellActorUnit *cellUnit;
    TCB *vblankTask;
};

static void GameSyncMenu_SetState(GameSyncMenuWork *work, GameSyncMenuStateFunction state);
static void GameSyncMenu_ChangeState(GameSyncMenuWork *work, GameSyncMenuStateFunction state, int line);
static void GameSyncMenu_CreateBGs(GameSyncMenuWork *work);
static void GameSyncMenu_StartWaitIcon(GameSyncMenuWork *work);
static void GameSyncMenu_BrightenPalettes(u16 (*palettes)[16], const u16 *add, int count);
static void GameSyncMenu_StateFadeOut(GameSyncMenuWork *work);
static void GameSyncMenu_StateWifiSettingsAnswer(GameSyncMenuWork *work);
static void GameSyncMenu_StateWifiSettingsYesNumber(GameSyncMenuWork *work);
static void GameSyncMenu_OnButtonAnimEnd(u32 param, fx32 frame);
static void GameSyncMenu_StateWaitButtonAnim(GameSyncMenuWork *work);
static void GameSyncMenu_CreateButtons(int count, const u32 *messageIds, GameSyncMenuWork *work,
                                       GameSyncMenuWindowRect *rects, const s32 *centerX, const s32 *centerY);
static void GameSyncMenu_FreeButtons(GameSyncMenuWork *work);
static void GameSyncMenu_ButtonCallback(u32 button, u32 event, void *work);
static void GameSyncMenu_CreateActors(GameSyncMenuWork *work);
static void GameSyncMenu_LoadGraphics(GameSyncMenuWork *work);
static void GameSyncMenu_StateShowButtons(GameSyncMenuWork *work);
static void GameSyncMenu_FreeGraphics(GameSyncMenuWork *work);
static void GameSyncMenu_StateWaitFadeOut(GameSyncMenuWork *work);
static void GameSyncMenu_StateWaitMessageTouch(GameSyncMenuWork *work);
static void GameSyncMenu_StatePressButton(GameSyncMenuWork *work);
static BOOL GameSyncMenu_OnTouch(u32 button, GameSyncMenuWork *work);
static void GameSyncMenu_SetAccessPointSequence(GameSyncMenuWork *work, int sequence);
static void GameSyncMenu_UpdateAccessPointIndicator(GameSyncMenuWork *work);
static void GameSyncMenu_StateSelect(GameSyncMenuWork *work);
static void GameSyncMenu_DimPalettes(GameSyncMenuWork *work, u16 buffer, int count);
static void GameSyncMenu_DimSubScreen(GameSyncMenuWork *work, BOOL dim);
static void GameSyncMenu_CreateYesNumber(GameSyncMenuWork *work);
static void GameSyncMenu_ClearMessage(GameSyncMenuWork *work);
static void GameSyncMenu_FreeMessage(GameSyncMenuWork *work);
static BOOL GameSyncMenu_IsMessageFinished(GameSyncMenuWork *work);
static void GameSyncMenu_PrintMessage(GameSyncMenuWork *work, int height, BOOL stream);
static void GameSyncMenu_PrintMessageStream(GameSyncMenuWork *work);
static void GameSyncMenu_StateSaveAsk(GameSyncMenuWork *work);
static void GameSyncMenu_StateWaitSave(GameSyncMenuWork *work);
static void GameSyncMenu_StateStartSave(GameSyncMenuWork *work);
static void GameSyncMenu_StateSaveAnswer(GameSyncMenuWork *work);
static void GameSyncMenu_StateSaveYesNumber(GameSyncMenuWork *work);
static void GameSyncMenu_VBlank(TCB *task, void *work);
static BOOL GameSyncMenu_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSyncMenu_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSyncMenu_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

// What the Game Sync button's palettes are brightened by in each color
static u16 sBrightenAmounts[16] = { 0, 5, 15, 15, 15, 15, 15, 5, 5, 0, 0, 0, 0, 15, 15, 15 };

static BGSystemVRAMConfig sGameSyncMenuVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const CellActorSystemSetup sGameSyncMenuCellActorSetup = { 0, 0,   0,   512, 4,   124, 4, 124,
                                                                  0, 100, 100, 100, 100, 16,  16 };

static void GameSyncMenu_SetState(GameSyncMenuWork *work, GameSyncMenuStateFunction state) {
    work->state = state;
}

// Changes the state, from a line that the debug build reported
static void GameSyncMenu_ChangeState(GameSyncMenuWork *work, GameSyncMenuStateFunction state, int line) {
    GameSyncMenu_SetState(work, state);
}

static void GameSyncMenu_CreateBGs(GameSyncMenuWork *work) {
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0x6800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(0);
        GFL_BGSystemLoadScript(0);
        GFL_BGSystemSetBGPriority(0, 0);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    {
        BGSetup setup = {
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
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemLoadScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemFillChar(5, 0, 1, 0);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(5);
        GFL_BGSystemSetBGEnabled(5, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemLoadScript(6);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemLoadScript(7);
    }
}

static void GameSyncMenu_StartWaitIcon(GameSyncMenuWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    work->waitIcon = WaitIcon_CreateTCBEx(work->tcbManager, work->messageWindow, 15, 16, work->heapId);
}

// Adds add's amount to each color's components, up to 31
static void GameSyncMenu_BrightenPalettes(u16 (*palettes)[16], const u16 *add, int count) {
    int i, j;

    for (i = 0; i < count; i++) {
        u16 *palette = palettes[i];

        for (j = 0; j < 16; j++) {
            u16 r = palette[j] & 0x1f;
            u16 g = (palette[j] & 0x3e0) >> 5;
            u16 b = (palette[j] & 0x7c00) >> 10;

            r += add[j];
            g += add[j];
            b += add[j];
            if (r > 31) {
                r = 31;
            }
            if (g > 31) {
                g = 31;
            }
            if (b > 31) {
                b = 31;
            }
            palette[j] = r + (g << 5) + (b << 10);
        }
    }
}

static void GameSyncMenu_StateFadeOut(GameSyncMenuWork *work) {
    work->ending = TRUE;
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    switch (work->result) {
    case GAME_SYNC_RESULT_CONNECT:
    case GAME_SYNC_RESULT_WIFI_SETTINGS:
        if (GFL_NetIsInitialized()) {
            GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(work->gsys));
        }
        break;
    }
    GameSyncMenu_ChangeState(work, GameSyncMenu_StateWaitFadeOut, 426);
}

static void GameSyncMenu_StateWifiSettingsAnswer(GameSyncMenuWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->yesNoMenu)) {
        if (AppTaskMenu_GetCursorPosition(work->yesNoMenu) == 0) {
            GameSyncMenu_ChangeState(work, GameSyncMenu_StateSaveAsk, 438);
        } else {
            GFL_BGSystemClearScript(5);
            work->result = GAME_SYNC_RESULT_NONE;
            GameSyncMenu_ChangeState(work, GameSyncMenu_StateShowButtons, 443);
        }
        AppTaskMenu_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
        GameSyncMenu_DimSubScreen(work, FALSE);
    }
}

static void GameSyncMenu_StateWifiSettingsYesNumber(GameSyncMenuWork *work) {
    if (GameSyncMenu_IsMessageFinished(work)) {
        GameSyncMenu_CreateYesNumber(work);
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateWifiSettingsAnswer, 457);
    }
}

// Called by the touched button's actor once its animation ends
static void GameSyncMenu_OnButtonAnimEnd(u32 param, fx32 frame) {
    GameSyncMenuWork *work = (GameSyncMenuWork *)param;

    CellActor_ClearAnimCallback(work->actors[work->selected]);
    CellActor_SetAutoAnim(work->actors[work->selected], FALSE);
    if (work->result == GAME_SYNC_RESULT_WIFI_SETTINGS) {
        if (work->messageWindow != NULL) {
            BmpWindow_Free(work->messageWindow);
            work->messageWindow = NULL;
        }
        if (OS_IsRunOnTwl()) {
            // A DSi's own settings can't be opened from here
            GFL_MessageDataLoadStringBuffer(work->dsiMessageData, WifiError_Text_PleaseConfigureConnectionSettings,
                                            work->stringBuf);
            GameSyncMenu_PrintMessage(work, 10, FALSE);
            GameSyncMenu_DimSubScreen(work, TRUE);
            GameSyncMenu_ChangeState(work, GameSyncMenu_StateWaitMessageTouch, 479);
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, GameSyncMenu_Text_WantChooseNintendoWi, work->stringBuf);
            GameSyncMenu_PrintMessageStream(work);
            GameSyncMenu_DimSubScreen(work, TRUE);
            GameSyncMenu_ChangeState(work, GameSyncMenu_StateWifiSettingsYesNumber, 486);
        }
    } else if (work->result == GAME_SYNC_RESULT_CONNECT || work->result == GAME_SYNC_RESULT_WIFI_SETTINGS) {
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateSaveAsk, 498);
    } else {
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateFadeOut, 501);
    }
}

static void GameSyncMenu_StateWaitButtonAnim(GameSyncMenuWork *work) {
}

// Creates the buttons' windows, with their messages centered on centerX and centerY where they are given
static void GameSyncMenu_CreateButtons(int count, const u32 *messageIds, GameSyncMenuWork *work,
                                       GameSyncMenuWindowRect *rects, const s32 *centerX, const s32 *centerY) {
    int i;

    work->buttonCount = count;
    GFL_TextRndResetColorIndexLUT();
    for (i = 0; i < GAME_SYNC_MENU_BUTTON_WIN_MAX; i++) {
        if (work->buttonWins[i] != NULL) {
            BmpWindow_ClearScreen(work->buttonWins[i]);
            BmpWindow_ClearFrame(work->buttonWins[i], 2);
            BmpWindow_Free(work->buttonWins[i]);
        }
        work->buttonWins[i] = NULL;
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 8 * 0x20, 0x20, work->heapId);
    for (i = 0; i < count; i++) {
        s32 x;
        s32 y;

        work->buttonWins[i] =
            BmpWindow_CreateDynamic(7, rects[i].x, rects[i].y, rects[i].width, rects[i].height, 8, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->buttonWins[i]), 0);
        GFL_MessageDataLoadStringBuffer(work->messageData, messageIds[i], work->stringBuf);
        GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
        if (centerX != NULL) {
            x = centerX[i] - GFL_FontGetBlockWidth(work->stringBuf, work->font, 0) / 2;
        } else {
            x = 0;
        }
        if (centerY != NULL) {
            y = centerY[i] - GFL_FontGetBlockHeight(work->stringBuf, work->font) / 2;
        } else {
            y = 0;
        }
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->buttonWins[i]), x, y, work->stringBuf, work->font);
        BmpWindow_FlushChar(work->buttonWins[i]);
        BmpWindow_FlushMap(work->buttonWins[i]);
    }
    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    GFL_BGSystemLoadScript(7);
}

static void GameSyncMenu_FreeButtons(GameSyncMenuWork *work) {
    int i;

    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    for (i = 0; i < GAME_SYNC_MENU_BUTTON_WIN_MAX; i++) {
        if (work->buttonWins[i] != NULL) {
            BmpWindow_ClearScreen(work->buttonWins[i]);
            GFL_BGSystemQueueScriptLoad(5);
            BmpWindow_ClearFrame(work->buttonWins[i], 2);
            BmpWindow_Free(work->buttonWins[i]);
        }
        work->buttonWins[i] = NULL;
    }
    work->buttonCount = 0;
}

static void GameSyncMenu_ButtonCallback(u32 button, u32 event, void *data) {
    GameSyncMenuWork *work = data;

    switch (event) {
    case BMN_EVENT_TOUCH:
        if (work->touchFunction != NULL) {
            if (work->touchFunction(button, work)) {
                return;
            }
        }
        break;
    }
}

static void GameSyncMenu_CreateActors(GameSyncMenuWork *work) {
    u8 x[] = { 128, 128, 224 };
    u8 y[] = { 96, 96, 177 };
    u8 sequences[] = { GAME_SYNC_MENU_SEQUENCE_GAME_SYNC, GAME_SYNC_MENU_SEQUENCE_WIFI_SETTINGS, 0 };
    CellActorSetup setup;
    int i;

    for (i = 0; i < GAME_SYNC_MENU_ACTOR_COUNT; i++) {
        setup.x = x[i];
        setup.y = y[i];
        setup.sequence = sequences[i];
        setup.priority = 0;
        setup.bgPriority = 2;
        work->actors[i] = CellActor_Create(work->cellUnit, work->chars, work->palette, work->cellAnims, &setup,
                                           CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], 1);
    }
}

static void GameSyncMenu_LoadGraphics(GameSyncMenuWork *work) {
    ArcTool *arc;
    void *file;
    NNSG2dPaletteData *palette;

    work->stringBuf = GFL_StringBufCreate(300, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_GAME_SYNC_MENU, work->heapId);
    work->dsiMessageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_ERROR, work->heapId);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, work->heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 1, &palette, work->heapId);
    MI_CpuCopy8(palette->pRawData, work->palettes[0], sizeof(work->palettes[0]));
    MI_CpuCopy8(palette->pRawData, work->palettes[1], sizeof(work->palettes[1]));
    GameSyncMenu_BrightenPalettes(work->palettes[1], sBrightenAmounts, 7);
    GFL_HeapFree(file);
    work->bgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 9, 4, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 14, 6, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);

    work->frameChars = LoadCursorImageEndOfHeap(5, 12, 0, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 13 * 0x20, 0x20, work->heapId);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);
    work->chars = CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_SUB, work->heapId);
    work->palette = CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_SUB, 0, 0, 10, work->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 7, 16, work->heapId);
    GFL_ArcToolFree(arc);
    GameSyncMenu_CreateActors(work);
}

static void GameSyncMenu_StateShowButtons(GameSyncMenuWork *work) {
    static const s32 sButtonTextX[] = { 72 };
    static const s32 sButtonTextY[] = { 8 };
    static const TouchRect sTouchRects[] = {
        { 72, 136, 40, 216 },
        { 160, 192, 0, 56 },
        { 160, 192, 192, 255 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    static GameSyncMenuWindowRect sButtonWindowRects[] = {
        { 7, 12, 18, 5 },
    };
    u32 messageIds[] = { 0 };

    GameSyncMenu_CreateButtons(1, messageIds, work, sButtonWindowRects, sButtonTextX, sButtonTextY);
    work->buttonManager = GFL_BMN_Create(sTouchRects, GameSyncMenu_ButtonCallback, work, work->heapId);
    work->touchFunction = GameSyncMenu_OnTouch;
    GameSyncMenu_ChangeState(work, GameSyncMenu_StateSelect, 801);
}

static void GameSyncMenu_FreeGraphics(GameSyncMenuWork *work) {
    GFL_TextRndResetColorIndexLUT();
    GameSyncMenu_FreeButtons(work);
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeCharMemory(5, CHAR_POSITION(work->frameChars), CHAR_SIZE(work->frameChars));
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_MessageDataFree(work->messageData);
    GFL_MessageDataFree(work->dsiMessageData);
    GFL_FontFree(work->font);
    GFL_StringBufFree(work->stringBuf);
}

static void GameSyncMenu_StateWaitFadeOut(GameSyncMenuWork *work) {
    if (GFL_WipeIsFinished()) {
        switch (work->result) {
        case GAME_SYNC_RESULT_CONNECT:
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(work->gsys))) {
                GameSyncMenu_ChangeState(work, NULL, 837);
            }
            break;
        default:
            GameSyncMenu_ChangeState(work, NULL, 841);
            break;
        }
    }
}

static void GameSyncMenu_StateWaitMessageTouch(GameSyncMenuWork *work) {
    if (GameSyncMenu_IsMessageFinished(work) && GFL_HIDIsTouchPressed()) {
        GameSyncMenu_FreeMessage(work);
        work->previousWifiStatus = 0;
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        GameSyncMenu_DimSubScreen(work, FALSE);
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateShowButtons, 864);
    }
}

static void GameSyncMenu_StatePressButton(GameSyncMenuWork *work) {
    CellActorCallback callback;

    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = GameSyncMenu_OnButtonAnimEnd;
    CellActor_SetAutoAnim(work->actors[work->selected], TRUE);
    CellActor_SetAnimCallback(work->actors[work->selected], &callback);
    CellActor_RestartAnim(work->actors[work->selected]);
    GameSyncMenu_ChangeState(work, GameSyncMenu_StateWaitButtonAnim, 886);
}

static BOOL GameSyncMenu_OnTouch(u32 button, GameSyncMenuWork *work) {
    work->selected = button;
    switch (button) {
    case GAME_SYNC_MENU_BUTTON_GAME_SYNC:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        CellActor_SetSequence(work->actors[GAME_SYNC_MENU_BUTTON_GAME_SYNC], GAME_SYNC_MENU_SEQUENCE_GAME_SYNC);
        GameSyncMenu_ChangeState(work, GameSyncMenu_StatePressButton, 905);
        work->result = GAME_SYNC_RESULT_CONNECT;
        break;
    case GAME_SYNC_MENU_BUTTON_WIFI_SETTINGS:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->result = GAME_SYNC_RESULT_WIFI_SETTINGS;
        GameSyncMenu_ChangeState(work, GameSyncMenu_StatePressButton, 915);
        break;
    case GAME_SYNC_MENU_BUTTON_RETURN:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        work->result = GAME_SYNC_RESULT_NONE;
        GameSyncMenu_ChangeState(work, GameSyncMenu_StatePressButton, 921);
        break;
    }
    return TRUE;
}

static void GameSyncMenu_SetAccessPointSequence(GameSyncMenuWork *work, int sequence) {
    if (sequence != CellActor_GetSequence(work->actors[GAME_SYNC_MENU_BUTTON_GAME_SYNC])) {
        CellActor_SetAutoAnim(work->actors[GAME_SYNC_MENU_BUTTON_GAME_SYNC], TRUE);
        CellActor_SetSequence(work->actors[GAME_SYNC_MENU_BUTTON_GAME_SYNC], sequence);
    }
}

// Shows WirelessScanDwc_GetStatus's detected AP category on the Game Sync button: known, hotspot, then other APs.
// The provider tracks link level separately.
static void GameSyncMenu_UpdateAccessPointIndicator(GameSyncMenuWork *work) {
    if (work->wifiStatus != work->previousWifiStatus) {
        if (work->wifiStatus & 0x40) {
            GameSyncMenu_SetAccessPointSequence(work, GAME_SYNC_MENU_SEQUENCE_KNOWN_ACCESS_POINT);
        } else if (work->wifiStatus & 0x80) {
            GameSyncMenu_SetAccessPointSequence(work, GAME_SYNC_MENU_SEQUENCE_HOTSPOT);
        } else if (work->wifiStatus & 0x100) {
            GameSyncMenu_SetAccessPointSequence(work, GAME_SYNC_MENU_SEQUENCE_OTHER_ACCESS_POINT);
        } else if (work->wifiStatus & 0x200) {
            GameSyncMenu_SetAccessPointSequence(work, GAME_SYNC_MENU_SEQUENCE_OTHER_ACCESS_POINT);
        } else {
            GameSyncMenu_SetAccessPointSequence(work, GAME_SYNC_MENU_SEQUENCE_GAME_SYNC);
        }
    }
}

static void GameSyncMenu_StateSelect(GameSyncMenuWork *work) {
    if (GFL_WipeIsFinished()) {
        GFL_BMN_Main(work->buttonManager);
    }
    GameSyncMenu_UpdateAccessPointIndicator(work);
}

// Dims the first count palettes of the sub screen's BG or OBJ palettes. buffer is both the PaletteFade buffer and the
// VRAM it loads from, whose IDs are the same for the sub screen
static void GameSyncMenu_DimPalettes(GameSyncMenuWork *work, u16 buffer, int count) {
    PaletteFade *fade = PaletteFade_Create(work->heapId);
    u16 *faded;

    PaletteFade_AllocBuffer(fade, buffer, 0x200, work->heapId);
    PaletteFade_LoadFromVRAM(fade, buffer, 0, count * 32);
    PaletteFade_BlendBuffer(fade, buffer, 0, count * 16, 6, 0);
    faded = PaletteFade_GetFadedBuffer(fade, buffer);
    DC_FlushRange(faded, count * 32);
    switch (buffer) {
    case PALFADE_BUFFER_SUB_OBJ:
        GXS_LoadOBJPltt(faded, 0, count * 32);
        break;
    case PALFADE_BUFFER_SUB_BG:
        GXS_LoadBGPltt(faded, 0, count * 32);
        break;
    }
    PaletteFade_FreeBuffer(fade, buffer);
    PaletteFade_Free(fade);
}

// Dims the sub screen behind a message, or restores it
static void GameSyncMenu_DimSubScreen(GameSyncMenuWork *work, BOOL dim) {
    if (dim) {
        MI_CpuCopy8((void *)HW_DB_OBJ_PLTT, work->objPalettes, 0x200);
        MI_CpuCopy8((void *)HW_DB_BG_PLTT, work->bgPalettes, 0x200);
        GameSyncMenu_DimPalettes(work, PALFADE_BUFFER_SUB_OBJ, 14);
        GameSyncMenu_DimPalettes(work, PALFADE_BUFFER_SUB_BG, 9);
    } else {
        GXS_LoadOBJPltt(work->objPalettes, 0, 14 * 32);
        GXS_LoadBGPltt(work->bgPalettes, 0, 9 * 32);
    }
}

static void GameSyncMenu_CreateYesNumber(GameSyncMenuWork *work) {
    AppTaskMenuInit init;

    init.heapId = work->heapId;
    init.itemCount = 2;
    init.items = work->yesNoItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 14;
    init.width = 13;
    init.height = 3;
    work->yesNoItems[0].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, GameSyncMenu_Text_Yes, work->yesNoItems[0].str);
    work->yesNoItems[0].color = PRINT_COLOR(14, 15, 0);
    work->yesNoItems[1].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, GameSyncMenu_Text_No, work->yesNoItems[1].str);
    work->yesNoItems[1].color = PRINT_COLOR(14, 15, 0);
    work->yesNoMenu = AppTaskMenu_Create(&init, work->menuResource);
    AppTaskMenu_SetLocked(work->yesNoMenu, TRUE);
    GFL_StringBufFree(work->yesNoItems[0].str);
    GFL_StringBufFree(work->yesNoItems[1].str);
}

static void GameSyncMenu_ClearMessage(GameSyncMenuWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    BmpWindow_ClearFrame(work->messageWindow, 2);
    BmpWindow_ClearScreen(work->messageWindow);
    GFL_BGSystemQueueScriptLoad(5);
}

static void GameSyncMenu_FreeMessage(GameSyncMenuWork *work) {
    GameSyncMenu_ClearMessage(work);
    BmpWindow_Free(work->messageWindow);
    work->messageWindow = NULL;
}

static BOOL GameSyncMenu_IsMessageFinished(GameSyncMenuWork *work) {
    if (work->printStream != NULL) {
        if (work->messageWindow != NULL) {
            KeyCursor_Update(work->keyCursor, work->printStream, work->messageWindow);
        }
        switch (PrintStream_GetState(work->printStream)) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(work->printStream);
            work->printStream = NULL;
            break;
        case PRINT_STREAM_PAUSED:
            if (GFL_HIDIsTouchPressed()) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Continue(work->printStream);
            }
            break;
        case PRINT_STREAM_RUNNING:
            if (GFL_HIDIsTouchHeld()) {
                PrintStream_SkipWait(work->printStream, 0);
            }
            break;
        }
        return FALSE;
    }
    return TRUE;
}

// Prints stringBuf in the message window, at once or a character at a time
static void GameSyncMenu_PrintMessage(GameSyncMenuWork *work, int height, BOOL stream) {
    BmpWindow *win;

    if (work->messageWindow == NULL) {
        work->messageWindow = BmpWindow_CreateDynamic(5, 1, 3, 30, height, 13, TRUE);
    }
    win = work->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    if (stream) {
        work->printStream = PrintStream_Create(win, 0, 0, work->stringBuf, work->font, TextSpeed_GetCurrentWait(),
                                               work->tcbManager, 2, work->heapId, 15);
    } else {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, work->stringBuf, work->font);
    }
    BmpWindow_DrawFrame(win, TRUE, work->frameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(5);
}

static void GameSyncMenu_PrintMessageStream(GameSyncMenuWork *work) {
    GameSyncMenu_PrintMessage(work, 4, TRUE);
}

static void GameSyncMenu_StateSaveAsk(GameSyncMenuWork *work) {
    GameSyncMenu_DimSubScreen(work, TRUE);
    GFL_BGSystemFillScriptAsync(5, 0);
    GFL_MessageDataLoadStringBuffer(work->messageData, GameSyncMenu_Text_WouldLikeSaveGame, work->stringBuf);
    GameSyncMenu_PrintMessageStream(work);
    GameSyncMenu_ChangeState(work, GameSyncMenu_StateSaveYesNumber, 1232);
}

static void GameSyncMenu_StateWaitSave(GameSyncMenuWork *work) {
    if (GameData_UpdateSave(work->gameData) == SAVE_RESULT_OK) {
        GameSyncMenu_FreeMessage(work);
        GameSyncMenu_DimSubScreen(work, FALSE);
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateFadeOut, 1258);
    }
}

static void GameSyncMenu_StateStartSave(GameSyncMenuWork *work) {
    if (GameSyncMenu_IsMessageFinished(work)) {
        GameData_StartSave(work->gameData);
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateWaitSave, 1274);
    }
}

static void GameSyncMenu_StateSaveAnswer(GameSyncMenuWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->yesNoMenu)) {
        if (AppTaskMenu_GetCursorPosition(work->yesNoMenu) == 0) {
            if (SaveControl_IsNewGameOverSave(GameData_GetSaveControl(work->gameData))) {
                GFL_MessageDataLoadStringBuffer(work->messageData, GameSyncMenu_Text_ThereAlreadySavedGame,
                                                work->stringBuf);
                GameSyncMenu_PrintMessageStream(work);
                GameSyncMenu_ChangeState(work, GameSyncMenu_StateWaitMessageTouch, 1293);
            } else {
                GFL_MessageDataLoadStringBuffer(work->messageData, GameSyncMenu_Text_SavingDontTurnOff,
                                                work->stringBuf);
                GameSyncMenu_PrintMessage(work, 4, FALSE);
                GameSyncMenu_StartWaitIcon(work);
                GameSyncMenu_ChangeState(work, GameSyncMenu_StateStartSave, 1305);
            }
        } else {
            GFL_BGSystemClearScript(5);
            work->result = GAME_SYNC_RESULT_NONE;
            GameSyncMenu_ChangeState(work, GameSyncMenu_StateShowButtons, 1311);
            GameSyncMenu_DimSubScreen(work, FALSE);
        }
        AppTaskMenu_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
    }
}

static void GameSyncMenu_StateSaveYesNumber(GameSyncMenuWork *work) {
    if (GameSyncMenu_IsMessageFinished(work)) {
        GameSyncMenu_CreateYesNumber(work);
        GameSyncMenu_ChangeState(work, GameSyncMenu_StateSaveAnswer, 1334);
    }
}

static void GameSyncMenu_VBlank(TCB *task, void *data) {
    CellActorSystem_VBlank();
}

static BOOL GameSyncMenu_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    EventGameSync *event = param;
    GameSyncMenuWork *work;
    s32 brightness;
    u32 color;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_SYNC_MENU, 0x18000);
    work = GFL_ProcInitSubsystem(proc, sizeof(GameSyncMenuWork), HEAPID_GAME_SYNC_MENU);
    MI_CpuFill8(work, 0, sizeof(GameSyncMenuWork));
    work->heapId = HEAPID_GAME_SYNC_MENU;
    work->gameData = event->gameData;
    work->gsys = event->gsys;
    GFL_BGSystemSetDisplayLayout(1);
    if (event->fromWifiSettings) {
        brightness = 16;
    } else {
        brightness = -16;
    }
    GX_SetMasterBrightness(brightness);
    GXS_SetMasterBrightness(brightness);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&sGameSyncMenuVRAMConfig);
    {
        BGSystemLCDConfig lcd = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        GFL_BGSystemSetLCDConfig(&lcd);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    CellActorSystem_Create(&sGameSyncMenuCellActorSetup, &sGameSyncMenuVRAMConfig, work->heapId);
    work->cellUnit = CellActorUnit_Create(40, 0, work->heapId);
    work->vblankTask = GFL_VBlankTCBAdd(GameSyncMenu_VBlank, work, 0);
    GameSyncMenu_CreateBGs(work);
    GameSyncMenu_LoadGraphics(work);
    work->objPalettes = GFL_HeapAllocate(work->heapId, 0x200, FALSE, "gsync_menu.c", 1446);
    work->bgPalettes = GFL_HeapAllocate(work->heapId, 0x200, FALSE, "gsync_menu.c", 1447);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 3, 0);
    work->keyCursor = KeyCursor_Create(15, FALSE, TRUE, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->menuResource = AppTaskMenuResource_Create(5, 9, work->font, work->printQueue, work->heapId);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG0, 15, 4);
    color = WIPE_COLOR_BLACK;
    if (event->fromWifiSettings) {
        color = WIPE_COLOR_WHITE;
    }
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, color, 6, 1, work->heapId);
    event->fromWifiSettings = FALSE;
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    GameSyncMenu_ChangeState(work, GameSyncMenu_StateShowButtons, 1471);
    work->param = event;
    GFL_NetSetIconScreen(FALSE, work->heapId);
    GCTX_HIDSetUsingTouch(TRUE);
    return TRUE;
}

static BOOL GameSyncMenu_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    GameSyncMenuWork *work = data;
    GameSyncMenuStateFunction func = work->state;
    BOOL done = TRUE;

    if (func != NULL) {
        func(work);
        done = FALSE;
    }
    if (work->yesNoMenu != NULL) {
        AppTaskMenu_Update(work->yesNoMenu);
    }
    if (GFL_NetIsInitialized()) {
        work->previousWifiStatus = work->wifiStatus;
        work->wifiStatus = WirelessScanDwc_GetStatus(NULL);
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    PrintQueue_Main(work->printQueue);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->bgScroll);
    work->bgScroll--;
    CellActorSystem_Draw();
    if (!work->ending) {
        GSYS_TryBootGameComm(work->gsys);
    }
    if (GFL_WipeIsFinished() && GSYS_IsLowBatteryCGearOff(work->gsys)) {
        work->result = GAME_SYNC_RESULT_NONE;
        done = TRUE;
        Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
        Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
    }
    return done;
}

static BOOL GameSyncMenu_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    EventGameSync *event = param;
    GameSyncMenuWork *work = data;
    int i;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    for (i = 0; i < GAME_SYNC_MENU_ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreePltt(work->palette);
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreeCellAnims(work->cellAnims);
    GFL_TCBRemove(work->vblankTask);
    CellActorUnit_Delete(work->cellUnit);
    CellActorSystem_Delete();
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
    }
    if (work->yesNoMenu != NULL) {
        AppTaskMenu_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
    }
    GameSyncMenu_FreeGraphics(work);
    event->gameSyncResult = work->result;
    GFL_HeapFree(work->objPalettes);
    GFL_HeapFree(work->bgPalettes);
    KeyCursor_Free(work->keyCursor);
    GFL_BGSystemReleaseBG(5);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    if (work->messageWindow != NULL) {
        BmpWindow_Free(work->messageWindow);
    }
    GFL_TCBExManagerFree(work->tcbManager);
    AppTaskMenuResource_Free(work->menuResource);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_SYNC_MENU);
    return TRUE;
}

const GameProcFunctions GAME_SYNC_MENU_PROC_FUNCTIONS = {
    GameSyncMenu_ProcInit,
    GameSyncMenu_ProcMain,
    GameSyncMenu_ProcExit,
};
