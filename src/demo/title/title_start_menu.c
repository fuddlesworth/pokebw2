// The ROM names this file startmenu.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent_data_convert_system.h"
#include "app/mystery_gift/mystery_gift.h"
#include "app/unova_link/unova_link.h"
#include "communication/xtransceiver/xtransceiver_microphone_test.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "demo/title/title.h"
#include "demo/title/title_game_start.h"
#include "demo/title/title_start_menu.h"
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
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/game/game_dsi.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_outside.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_key_info.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "text/system/start_menu.h"
#include "text/system/wifi_error.h"
#include "wifi/battle_match/battle_match.h"
#include "wifi/device/device_dwc_utility.h"
#include "wifi/game_sync/game_sync.h"

// The menu after the title screen. Its items scroll on the main engine's BGs 1 and 2, and the sub engine shows the
// saved game. Picking an item ends the menu, and its exit starts what the item leads to

enum {
    STATE_SETUP,
    STATE_FREE,
    STATE_WAIT_WIPE,
    STATE_BLINK,
    STATE_WAIT_PRINT,
    STATE_SELECT,
    STATE_SCROLL,
    STATE_CONTINUE,
    STATE_NEW_GAME,
    STATE_KEY_NOTICE,
    STATE_WFC_SETTINGS,
    STATE_BROKEN_SAVE,
    STATE_LEAVE,
    STATE_END,
};

// The items, in the order of their names in the message file. The list of items ends with ITEM_NONE, which is also
// the selection that goes back to the title screen
enum {
    ITEM_CONTINUE,
    ITEM_NEW_GAME,
    ITEM_MYSTERY_GIFT,
    ITEM_BATTLE_COMPETITION,
    ITEM_GAME_SYNC_SETTINGS,
    ITEM_WFC_SETTINGS,
    ITEM_MICROPHONE_TEST,
    // Blank in this version, and never added
    ITEM_MULTIBOOT_PARENT,
    ITEM_UNOVA_LINK,
    ITEM_NONE,
    ITEM_COUNT = ITEM_NONE,
};

// The windows: one with the name of each item, then these
enum {
    WINDOW_MESSAGE = 9,
    WINDOW_SAVED_GAME,
    WINDOW_PLAYER_NAME,
    WINDOW_LOCATION,
    WINDOW_TIME,
    WINDOW_POKEDEX,
    WINDOW_BADGES,
    WINDOW_KEY_SYSTEM,
    // The keys that are set, one per window
    WINDOW_KEYS,
};
#define WINDOW_COUNT 20

// The cell actors: markers of new items, for the items that TrainerGameInfo_GetStartMenuItemFlags tells about, then
// these
enum {
    ACTOR_WFC_SETTINGS = 4,
    ACTOR_PLAYER,
    // Icons of the keys that are set
    ACTOR_KEYS,
};
#define ACTOR_COUNT 9

// The graphics of the actors
enum {
    OBJ_RESOURCE_PLAYER,
    OBJ_RESOURCE_NEW,
    OBJ_RESOURCE_WFC_SETTINGS,
    OBJ_RESOURCE_KEYS,
    OBJ_RESOURCE_COUNT,
};

// The width of an item in tiles
#define ITEM_WIDTH 26
// The screen row that the items start at, and the row that the list scrolls to keep the cursor within
#define FIRST_ITEM_ROW 2
#define LAST_ITEM_ROW 24
// Frames to scroll the list by one item
#define SCROLL_FRAMES 3
#define SCROLL_HEIGHT 512

// Palettes of the items' screens
enum {
    ITEM_PALETTE_NORMAL = 1,
    ITEM_PALETTE_SELECTED,
    ITEM_PALETTE_BLINK,
};

// The cleanup flow waits until the network is no longer initialized.
enum {
    FREE_BEGIN = 0,
    FREE_WAIT_NET,
};

// The two flashes of the selected item before entering a menu flow.
enum {
    BLINK_HIGHLIGHT_FIRST = 0,
    BLINK_NORMAL_FIRST,
    BLINK_HIGHLIGHT_SECOND,
    BLINK_NORMAL_SECOND,
    BLINK_END,
};

// The continue flow asks whether the C-Gear should be on.
enum {
    CONTINUE_CHECK_CGEAR = 0,
    CONTINUE_SHOW_CGEAR_WARNING,
    CONTINUE_WAIT_CGEAR_WARNING,
    CONTINUE_ASK_CGEAR_ON,
    CONTINUE_CLOSE_CGEAR_WARNING,
    CONTINUE_WAIT_WIRELESS_MESSAGE,
    CONTINUE_WAIT_WIRELESS_MESSAGE_INPUT,
    CONTINUE_WAIT_CGEAR_OFF_QUESTION,
    CONTINUE_ASK_CGEAR_OFF,
};

// The new-game warning, when a save already exists.
enum {
    NEW_GAME_CHECK_SAVE = 0,
    NEW_GAME_WAIT_WARNING,
    NEW_GAME_WAIT_INPUT,
};

// The key notice refreshes the list after its message is read.
enum {
    KEY_NOTICE_PRINT = 0,
    KEY_NOTICE_WAIT_PRINT,
    KEY_NOTICE_CLEAR_MESSAGE,
    KEY_NOTICE_REFRESH_ITEMS,
    KEY_NOTICE_SHOW_ITEMS,
};

// The connection-settings notice shown on a DSi.
enum {
    WFC_NOTICE_OPEN = 0,
    WFC_NOTICE_WAIT_PRINT,
    WFC_NOTICE_WAIT_INPUT,
};

// The broken-save flow prints each applicable block message.
enum {
    BROKEN_SAVE_HIDE_MENU = 0,
    BROKEN_SAVE_PRINT_NEXT,
    BROKEN_SAVE_WAIT_MESSAGE,
    BROKEN_SAVE_RESTORE_MENU,
};

typedef struct {
    u16 screenFile;
    u16 rows;
} ItemLayout;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} WindowLayout;

// The messages about save data that was erased, for the blocks that SaveControl_GetErrors reports
typedef struct {
    u32 blocks;
    u32 message;
} BrokenSaveMessage;

typedef struct {
    SaveControl *save;
    PlayerInfo *playerInfo;
    TrainerGameInfoSave *gameInfo;
    CGearSettings *cgearSettings;
    EventWork *eventWork;
    KeyInfoSave *keyInfo;
    TCB *vblankTask;
    CellActorUnit *cellActorUnit;
    CellActor *actors[ACTOR_COUNT];
    u32 chars[OBJ_RESOURCE_COUNT];
    u32 palettes[OBJ_RESOURCE_COUNT];
    u32 cellAnims[OBJ_RESOURCE_COUNT];
    Font *font;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    PrintQueue *printQueue;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    KeyCursor *keyCursor;
    // Whether the message was already told to go on past its pause
    BOOL continued;
    BmpMenu *dialog;
    PrintWindow windows[WINDOW_COUNT];
    // A window over the menu, with a warning or a notice
    PrintWindow notice;
    u16 *itemScreens[ITEM_COUNT];
    // Makes a screen for each item from the window with its name, which BG 1 shows
    BGWindowFrame *textScreens;
    BlinkPaletteAnim *selectionPaletteAnim;
    u8 items[ITEM_COUNT];
    u8 cursor;
    u8 selection;
    u8 seq;
    u8 wait;
    // Whether to continue with the C-Gear off, which clears bit 10 of the config
    u8 cgearOff;
    u8 blinkSequence;
    u8 blinkWait;
    // The screen row of the selected item
    s8 cursorRow;
    s32 scrollY;
    u32 scrollFrames;
    s32 scrollSpeed;
    u32 state;
    u32 blinkNextState;
    u32 wipeNextState;
    u32 brokenBlocks;
    u32 brokenIndex;
} StartMenuWork;

static BOOL StartMenu_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL StartMenu_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL StartMenu_Exit(GameProc *proc, u32 *state, void *param, void *work);
static u32 StartMenu_Setup(StartMenuWork *work);
static u32 StartMenu_Free(StartMenuWork *work);
static u32 StartMenu_WaitWipe(StartMenuWork *work);
static u32 StartMenu_Blink(StartMenuWork *work);
static u32 StartMenu_WaitPrint(StartMenuWork *work);
static u32 StartMenu_Select(StartMenuWork *work);
static u32 StartMenu_Scroll(StartMenuWork *work);
static u32 StartMenu_Continue(StartMenuWork *work);
static u32 StartMenu_NewGame(StartMenuWork *work);
static u32 StartMenu_KeyNotice(StartMenuWork *work);
static u32 StartMenu_WFCSettings(StartMenuWork *work);
static u32 StartMenu_BrokenSave(StartMenuWork *work);
static u32 StartMenu_Leave(StartMenuWork *work);
static void StartMenu_VBlank(TCB *tcb, void *data);
static void StartMenu_AddVBlankTask(StartMenuWork *work);
static void StartMenu_RemoveVBlankTask(StartMenuWork *work);
static void StartMenu_InitVRAM(void);
static void StartMenu_InitBG(void);
static void StartMenu_FreeBG(void);
static void StartMenu_LoadBGGraphics(void);
static void StartMenu_InitSelectionPaletteAnim(StartMenuWork *work);
static void StartMenu_FreeSelectionPaletteAnim(StartMenuWork *work);
static void StartMenu_InitMessage(StartMenuWork *work);
static void StartMenu_FreeMessage(StartMenuWork *work);
static void StartMenu_InitWindows(StartMenuWork *work);
static void StartMenu_FreeWindows(StartMenuWork *work);
static void StartMenu_InitObj(StartMenuWork *work);
static void StartMenu_FreeObj(StartMenuWork *work);
static void StartMenu_InitTextScreens(StartMenuWork *work);
static void StartMenu_FreeTextScreens(StartMenuWork *work);
static void StartMenu_SetBlend(void);
static void StartMenu_InitItems(StartMenuWork *work);
static void StartMenu_LoadItemScreens(StartMenuWork *work);
static void StartMenu_FreeItemScreens(StartMenuWork *work);
static void StartMenu_SetActorY(StartMenuWork *work, u32 actor, s16 y);
static void StartMenu_DrawItems(StartMenuWork *work);
static void StartMenu_DrawItem(StartMenuWork *work, u32 item, u32 row);
static void StartMenu_SetItemPalette(StartMenuWork *work, unsigned int item, s8 row, u8 palette);
static s8 StartMenu_GetScreenRow(StartMenuWork *work, s8 row);
static void StartMenu_ShowSavedGame(StartMenuWork *work);
static void StartMenu_HideSavedGame(StartMenuWork *work);
static void StartMenu_MoveItemActors(StartMenuWork *work, s32 dy);
static BOOL StartMenu_MoveCursor(StartMenuWork *work, int dir);
static void StartMenu_SetItemActorsVisible(StartMenuWork *work, BOOL visible);
static void StartMenu_DrawFrame(u8 x, u8 y, u8 width, u8 height, u8 bg);
static void StartMenu_ClearFrame(u8 x, u8 y, u8 width, u8 height, u8 bg);
static void StartMenu_OpenNewGameWarning(StartMenuWork *work);
static void StartMenu_CloseNotice(StartMenuWork *work, BOOL leaving);
static void StartMenu_OpenCGearWarning(StartMenuWork *work);
static void StartMenu_CloseCGearWarning(StartMenuWork *work);
static void StartMenu_OpenDSiNotice(StartMenuWork *work);
static void StartMenu_Print(StartMenuWork *work, u32 messageId);
static void StartMenu_ClearMessage(StartMenuWork *work);
static BOOL StartMenu_UpdatePrint(StartMenuWork *work);
static void StartMenu_OpenYesNumber(StartMenuWork *work);
static u32 StartMenu_WipeIn(StartMenuWork *work, u32 next);
static u32 StartMenu_WipeOut(StartMenuWork *work, u32 next);
static u32 StartMenu_StartBlink(StartMenuWork *work, u32 next);
static BOOL StartMenu_CheckBrokenSave(StartMenuWork *work);

// Declared in an order that gives the original layout of the data (tools/decomp/rodata_order.py)

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static u32 (*const sStateFuncs[])(StartMenuWork *work) = {
    StartMenu_Setup,       StartMenu_Free,       StartMenu_WaitWipe, StartMenu_Blink,   StartMenu_WaitPrint,
    StartMenu_Select,      StartMenu_Scroll,     StartMenu_Continue, StartMenu_NewGame, StartMenu_KeyNotice,
    StartMenu_WFCSettings, StartMenu_BrokenSave, StartMenu_Leave,
};

static const WindowLayout sWindowLayouts[WINDOW_COUNT] = {
    { 1, 2, 0, 19, 3, 5 },  { 1, 2, 0, 19, 3, 5 },   { 1, 2, 0, 19, 3, 5 },   { 1, 2, 0, 19, 3, 5 },
    { 1, 2, 0, 22, 3, 5 },  { 1, 2, 0, 22, 3, 5 },   { 1, 2, 0, 19, 3, 5 },   { 1, 2, 0, 19, 3, 5 },
    { 1, 2, 0, 19, 3, 5 },  { 0, 1, 19, 30, 4, 15 }, { 4, 5, 2, 18, 3, 5 },   { 4, 10, 5, 8, 2, 5 },
    { 4, 10, 7, 15, 2, 5 }, { 4, 5, 12, 18, 2, 5 },  { 4, 15, 10, 13, 2, 5 }, { 4, 5, 10, 10, 2, 5 },
    { 4, 5, 15, 19, 3, 5 }, { 4, 7, 18, 19, 2, 5 },  { 4, 7, 20, 19, 2, 5 },  { 4, 7, 22, 19, 2, 5 },
};

static const ItemLayout sItemLayouts[ITEM_COUNT] = {
    { 7, 3 }, { 7, 3 }, { 7, 3 }, { 7, 3 }, { 7, 3 }, { 7, 3 }, { 7, 3 }, { 7, 3 }, { 7, 3 },
};

static const BrokenSaveMessage sBrokenSaveMessages[] = {
    { SAVE_CONTROL_ERROR_BROKEN, 38 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_BATTLE_RECORD_0) |
          SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_BATTLE_RECORD_1) |
          SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_BATTLE_RECORD_2) |
          SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_BATTLE_RECORD_3),
      39 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_CGEAR_PICTURE), 40 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_BATTLE_EXAMINATION), 41 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_MUSICAL_DISTRIBUTION), 42 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_POKEDEX_SKIN), 43 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_HALL_OF_FAME), 44 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_POKESTAR_0) * 0xff, 46 },
    { SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_TOURNAMENT_0) | SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_TOURNAMENT_1) |
          SAVE_CONTROL_ERROR_EXTRA(SAVE_EXTRA_ID_TOURNAMENT_2),
      48 },
    { SAVE_CONTROL_ERROR_GIFTS_BROKEN, 45 },
    { SAVE_CONTROL_ERROR_KEYS_BROKEN, 47 },
};

static const CellActorSetup sPlayerActorSetup = { 48, 52, 1, 0, 1 };

static const CellActorSetup sWFCSettingsActorSetup = { 208, 0, 1, 0, 1 };

static const CellActorSetup sNewActorSetup = { 208, 0, 0, 0, 1 };

static const CellActorSetup sKeyActorSetups[] = {
    { 48, 152, 0, 0, 0 },
    { 48, 168, 0, 0, 0 },
    { 48, 184, 0, 0, 0 },
};

const GameProcFunctions START_MENU_PROC_FUNCTIONS = { StartMenu_Init, StartMenu_Main, StartMenu_Exit };

static BOOL StartMenu_Init(GameProc *proc, u32 *state, void *param, void *data) {
    StartMenuWork *work;
    void *ov331;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_START_MENU, 0x80000);
    work = GFL_ProcInitSubsystem(proc, sizeof(StartMenuWork), HEAPID_START_MENU);
    MI_CpuFill8(work, 0, sizeof(StartMenuWork));
    work->save = SaveControl_GetInstance();
    work->playerInfo = SaveControl_GetPlayerInfo(work->save);
    work->gameInfo = getTrainerGameInfoAddress(work->save);
    work->cgearSettings = CGearSettings_GetFromSave(work->save);
    work->eventWork = getConstDataBlock(work->save);
    if (SaveControl_IsDataAlreadyPresent(work->save)) {
        work->keyInfo = getKeyInfoSaveBlk(work->save);
    } else {
        GFL_OvlLoad(OVERLAY_ID(331));
        ov331 = SaveOutside_Load(HEAPID_START_MENU);
        work->keyInfo = KeySystemData_GetKeyInfo(SaveOutside_GetKeyData(ov331));
        SaveOutside_Free(ov331);
        GFL_OvlUnload(OVERLAY_ID(331));
    }
    return TRUE;
}

static BOOL StartMenu_Main(GameProc *proc, u32 *state, void *param, void *data) {
    StartMenuWork *work = data;

    work->state = sStateFuncs[work->state](work);
    if (work->state == STATE_END) {
        return TRUE;
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    CellActorSystem_Draw();
    return FALSE;
}

static BOOL StartMenu_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    StartMenuWork *work = data;
    u8 selection = work->selection;
    u8 cgearOff = work->cgearOff;
    WifiBattleMatchParam *battleMatchParam;
    MBParentParam *multibootParentParam;

    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_START_MENU);
    switch (selection) {
    case ITEM_CONTINUE:
        GameBeaconSystem_CheckGenuineCard();
        if (cgearOff == FALSE) {
            GameStart_ContinueCGearOn();
        } else {
            GameStart_ContinueCGearOff();
        }
        break;
    case ITEM_NEW_GAME:
        GameBeaconSystem_CheckGenuineCard();
        GameStart_NewGame();
        break;
    case ITEM_MYSTERY_GIFT:
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(197), &MYSTERY_GIFT_PROC_FUNCTIONS, NULL);
        break;
    case ITEM_BATTLE_COMPETITION:
        battleMatchParam = GFL_HeapAllocate(HEAPID_USER, sizeof(WifiBattleMatchParam), FALSE, "startmenu.c", 583);
        MI_CpuFill8(battleMatchParam, 0, sizeof(WifiBattleMatchParam));
        battleMatchParam->startFrom = START_TITLE;
        battleMatchParam->freeParam = TRUE;
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(290), &WIFIBATTLEMATCH_PROC_FUNCTIONS, battleMatchParam);
        break;
    case ITEM_GAME_SYNC_SETTINGS:
        GCTX_ProcManagerReplaceProc(OVERLAY_NONE, &GAME_SYNC_SETTINGS_PROC_FUNCTIONS, NULL);
        break;
    case ITEM_WFC_SETTINGS:
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(182), &DWC_UTILITY_RESET_PROC_FUNCTIONS, NULL);
        break;
    case ITEM_MICROPHONE_TEST:
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(253), &MIC_TEST_PROC_FUNCTIONS, NULL);
        break;
    case ITEM_MULTIBOOT_PARENT:
        multibootParentParam = GFL_HeapAllocate(HEAPID_USER, sizeof(MBParentParam), TRUE, "startmenu.c", 605);
        multibootParentParam->startMenu = TRUE;
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(181), &MULTIBOOT_PARENT_PROC_FUNCTIONS, multibootParentParam);
        break;
    case ITEM_UNOVA_LINK:
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(332), &UNOVA_LINK_PROC_FUNCTIONS, NULL);
        break;
    default:
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &TITLE_PROC_FUNCTIONS, NULL);
        break;
    }
    return TRUE;
}

static u32 StartMenu_Setup(StartMenuWork *work) {
    if (DreamWorldSave_GetIDShown(getDreamWorldStuffAddress(work->save)) == TRUE) {
        TrainerGameInfo_AddStartMenuItemFlags(work->gameInfo, 2, 2);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
    StartMenu_InitVRAM();
    StartMenu_InitBG();
    StartMenu_LoadBGGraphics();
    StartMenu_InitMessage(work);
    StartMenu_InitItems(work);
    StartMenu_LoadItemScreens(work);
    StartMenu_InitWindows(work);
    StartMenu_InitObj(work);
    StartMenu_InitTextScreens(work);
    StartMenu_DrawItems(work);
    StartMenu_InitSelectionPaletteAnim(work);
    StartMenu_SetBlend();
    StartMenu_AddVBlankTask(work);
    if (SaveControl_IsDataAlreadyPresent(work->save) == TRUE) {
        StartMenu_ShowSavedGame(work);
    }
    return STATE_WAIT_PRINT;
}

static u32 StartMenu_Free(StartMenuWork *work) {
    switch (work->seq) {
    case FREE_BEGIN:
        work->seq++;
    case FREE_WAIT_NET:
        if (GFL_NetIsNotInitialized()) {
            StartMenu_RemoveVBlankTask(work);
            StartMenu_FreeSelectionPaletteAnim(work);
            StartMenu_FreeTextScreens(work);
            StartMenu_FreeObj(work);
            StartMenu_FreeWindows(work);
            StartMenu_FreeItemScreens(work);
            StartMenu_FreeMessage(work);
            StartMenu_FreeBG();
            G2_BlendNone();
            G2S_BlendNone();
            GFL_BGSystemSetEnabledBGsA(0);
            GFL_BGSystemSetEnabledBGsB(0);
            return STATE_END;
        }
        break;
    }
    return STATE_FREE;
}

static u32 StartMenu_WaitWipe(StartMenuWork *work) {
    if (GFL_WipeIsFinished() == TRUE) {
        return work->wipeNextState;
    }
    return STATE_WAIT_WIPE;
}

// Blinks the selected item before going on
static u32 StartMenu_Blink(StartMenuWork *work) {
    switch (work->blinkSequence) {
    case BLINK_HIGHLIGHT_FIRST:
    case BLINK_HIGHLIGHT_SECOND:
        if (work->blinkWait == 0) {
            StartMenu_SetItemPalette(work, work->items[work->cursor], StartMenu_GetScreenRow(work, work->cursorRow),
                                     ITEM_PALETTE_BLINK);
            work->blinkWait = 4;
            work->blinkSequence++;
        } else {
            work->blinkWait--;
        }
        break;
    case BLINK_NORMAL_FIRST:
    case BLINK_NORMAL_SECOND:
        if (work->blinkWait == 0) {
            StartMenu_SetItemPalette(work, work->items[work->cursor], StartMenu_GetScreenRow(work, work->cursorRow),
                                     ITEM_PALETTE_NORMAL);
            work->blinkWait = 4;
            work->blinkSequence++;
        } else {
            work->blinkWait--;
        }
        break;
    case BLINK_END:
        return work->blinkNextState;
    }
    return STATE_BLINK;
}

static u32 StartMenu_WaitPrint(StartMenuWork *work) {
    u32 i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->printQueue);
    }
    if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        if (StartMenu_CheckBrokenSave(work) == TRUE) {
            return STATE_BROKEN_SAVE;
        }
        if (TrainerGameInfo_GetKeyNotice(work->gameInfo) == TRUE) {
            TrainerGameInfo_SetKeyNotice(work->gameInfo, 0);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, FALSE);
            StartMenu_SetItemActorsVisible(work, FALSE);
            return StartMenu_WipeIn(work, STATE_KEY_NOTICE);
        }
        return StartMenu_WipeIn(work, STATE_SELECT);
    }
    return STATE_WAIT_PRINT;
}

static u32 StartMenu_Select(StartMenuWork *work) {
    BlinkPaletteAnim_Main(work->selectionPaletteAnim);
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        switch (work->items[work->cursor]) {
        case ITEM_CONTINUE:
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_CONTINUE);
        case ITEM_NEW_GAME:
            return StartMenu_StartBlink(work, STATE_NEW_GAME);
        case ITEM_MYSTERY_GIFT:
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_LEAVE);
        case ITEM_BATTLE_COMPETITION:
            TrainerGameInfo_AddStartMenuItemFlags(work->gameInfo, 1, 2);
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_LEAVE);
        case ITEM_GAME_SYNC_SETTINGS:
            TrainerGameInfo_AddStartMenuItemFlags(work->gameInfo, 2, 2);
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_LEAVE);
        case ITEM_MULTIBOOT_PARENT:
            TrainerGameInfo_AddStartMenuItemFlags(work->gameInfo, 3, 2);
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_LEAVE);
        case ITEM_WFC_SETTINGS:
            return StartMenu_StartBlink(work, STATE_WFC_SETTINGS);
        case ITEM_MICROPHONE_TEST:
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_LEAVE);
        case ITEM_UNOVA_LINK:
            work->selection = work->items[work->cursor];
            return StartMenu_StartBlink(work, STATE_LEAVE);
        }
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->selection = ITEM_NONE;
        return StartMenu_WipeOut(work, STATE_FREE);
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (StartMenu_MoveCursor(work, -1) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return STATE_SCROLL;
        }
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (StartMenu_MoveCursor(work, 1) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return STATE_SCROLL;
        }
    }
    return STATE_SELECT;
}

static u32 StartMenu_Scroll(StartMenuWork *work) {
    if (work->scrollFrames == SCROLL_FRAMES) {
        work->scrollFrames = 0;
        work->scrollSpeed = 0;
        BlinkPaletteAnim_InitAnim(work->selectionPaletteAnim);
        StartMenu_SetItemPalette(work, work->items[work->cursor], StartMenu_GetScreenRow(work, work->cursorRow),
                                 ITEM_PALETTE_SELECTED);
        return STATE_SELECT;
    }
    work->scrollY += work->scrollSpeed;
    if (work->scrollY < 0) {
        work->scrollY += SCROLL_HEIGHT;
    } else if (work->scrollY >= SCROLL_HEIGHT) {
        work->scrollY -= SCROLL_HEIGHT;
    }
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, work->scrollY);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_Y, work->scrollY);
    StartMenu_MoveItemActors(work, -work->scrollSpeed);
    work->scrollFrames++;
    return STATE_SCROLL;
}

// Asks whether to start the C-Gear, if it was on when the game was saved
static u32 StartMenu_Continue(StartMenuWork *work) {
    switch (work->seq) {
    case CONTINUE_CHECK_CGEAR:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, FALSE);
        StartMenu_SetItemActorsVisible(work, FALSE);
        if (CGearSettings_IsOn(work->cgearSettings) == FALSE) {
            work->cgearOff = TRUE;
            work->seq = FREE_BEGIN;
            return StartMenu_WipeOut(work, STATE_FREE);
        }
        work->wait = 8;
        work->seq++;
        break;
    case CONTINUE_SHOW_CGEAR_WARNING:
        if (work->wait != 0) {
            work->wait--;
            break;
        }
        StartMenu_HideSavedGame(work);
        StartMenu_Print(work, 36);
        StartMenu_OpenCGearWarning(work);
        work->seq++;
        break;
    case CONTINUE_WAIT_CGEAR_WARNING:
        if (StartMenu_UpdatePrint(work) == FALSE) {
            StartMenu_OpenYesNumber(work);
            work->seq++;
        }
        break;
    case CONTINUE_ASK_CGEAR_ON:
        switch (ConfirmDialog_Update(work->dialog)) {
        case CONFIRM_DIALOG_RESULT_YES:
            if (isWirelessEnabled() == FALSE) {
                StartMenu_Print(work, 27);
                work->seq = CONTINUE_WAIT_WIRELESS_MESSAGE;
            } else {
                work->cgearOff = FALSE;
                work->seq = CONTINUE_CLOSE_CGEAR_WARNING;
            }
            break;
        case BMP_MENU_CANCEL:
            StartMenu_Print(work, 37);
            work->seq = CONTINUE_WAIT_CGEAR_OFF_QUESTION;
            break;
        }
        break;
    case CONTINUE_CLOSE_CGEAR_WARNING:
        StartMenu_CloseCGearWarning(work);
        StartMenu_ClearMessage(work);
        work->seq = FREE_BEGIN;
        return StartMenu_WipeOut(work, STATE_FREE);
    case CONTINUE_WAIT_WIRELESS_MESSAGE:
        if (StartMenu_UpdatePrint(work) == FALSE) {
            work->seq++;
        }
        break;
    case CONTINUE_WAIT_WIRELESS_MESSAGE_INPUT:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            work->cgearOff = TRUE;
            work->seq = CONTINUE_CLOSE_CGEAR_WARNING;
        }
        break;
    case CONTINUE_WAIT_CGEAR_OFF_QUESTION:
        if (StartMenu_UpdatePrint(work) == FALSE) {
            StartMenu_OpenYesNumber(work);
            work->seq++;
        }
        break;
    case CONTINUE_ASK_CGEAR_OFF:
        switch (ConfirmDialog_Update(work->dialog)) {
        case CONFIRM_DIALOG_RESULT_YES:
            work->cgearOff = TRUE;
            work->seq = CONTINUE_CLOSE_CGEAR_WARNING;
            break;
        case BMP_MENU_CANCEL:
            StartMenu_Print(work, 36);
            work->seq = CONTINUE_WAIT_CGEAR_WARNING;
            break;
        }
        break;
    }
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->notice, work->printQueue);
    return STATE_CONTINUE;
}

// Warns that a new game cannot be saved over the saved one
static u32 StartMenu_NewGame(StartMenuWork *work) {
    switch (work->seq) {
    case NEW_GAME_CHECK_SAVE:
        if (work->items[0] == ITEM_NEW_GAME) {
            work->selection = ITEM_NEW_GAME;
            work->seq = FREE_BEGIN;
            return StartMenu_WipeOut(work, STATE_FREE);
        }
        StartMenu_OpenNewGameWarning(work);
        work->seq++;
        break;
    case NEW_GAME_WAIT_WARNING:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            work->seq++;
        }
        break;
    case NEW_GAME_WAIT_INPUT:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            StartMenu_CloseNotice(work, TRUE);
            work->selection = ITEM_NEW_GAME;
            work->seq = FREE_BEGIN;
            return StartMenu_WipeOut(work, STATE_FREE);
        }
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            StartMenu_CloseNotice(work, FALSE);
            StartMenu_SetItemPalette(work, work->items[work->cursor], StartMenu_GetScreenRow(work, work->cursorRow),
                                     ITEM_PALETTE_SELECTED);
            work->seq = 0;
            return STATE_SELECT;
        }
        break;
    }
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->notice, work->printQueue);
    return STATE_NEW_GAME;
}

// Tells that Unova Link can now send the keys
static u32 StartMenu_KeyNotice(StartMenuWork *work) {
    switch (work->seq) {
    case KEY_NOTICE_PRINT:
        StartMenu_Print(work, 29);
        work->seq++;
        break;
    case KEY_NOTICE_WAIT_PRINT:
        if (StartMenu_UpdatePrint(work) == FALSE) {
            work->seq++;
        }
        break;
    case KEY_NOTICE_CLEAR_MESSAGE:
        StartMenu_ClearMessage(work);
        work->seq++;
        break;
    case KEY_NOTICE_REFRESH_ITEMS:
        TrainerGameInfo_AddStartMenuItemFlags(work->gameInfo, 0, 1);
        StartMenu_InitItems(work);
        StartMenu_DrawItems(work);
        GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, work->scrollY);
        GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_Y, work->scrollY);
        BlinkPaletteAnim_InitAnim(work->selectionPaletteAnim);
        work->seq++;
        break;
    case KEY_NOTICE_SHOW_ITEMS:
        StartMenu_SetItemActorsVisible(work, TRUE);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, TRUE);
        work->seq = 0;
        return STATE_SELECT;
    }
    return STATE_KEY_NOTICE;
}

// On a DSi, the connection settings are in the System Settings instead
static u32 StartMenu_WFCSettings(StartMenuWork *work) {
    if (isRunningOnDSi() == TRUE) {
        switch (work->seq) {
        case WFC_NOTICE_OPEN:
            StartMenu_OpenDSiNotice(work);
            work->seq++;
            break;
        case WFC_NOTICE_WAIT_PRINT:
            if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
                work->seq++;
            }
            break;
        case WFC_NOTICE_WAIT_INPUT:
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                StartMenu_CloseNotice(work, FALSE);
                StartMenu_SetItemPalette(work, work->items[work->cursor], StartMenu_GetScreenRow(work, work->cursorRow),
                                         ITEM_PALETTE_SELECTED);
                work->seq = 0;
                return STATE_SELECT;
            }
            break;
        }
        PrintQueue_Main(work->printQueue);
        PrintWindow_Flush(&work->notice, work->printQueue);
        return STATE_WFC_SETTINGS;
    }
    work->selection = work->items[work->cursor];
    return STATE_LEAVE;
}

// Tells about each part of the save data that was erased
static u32 StartMenu_BrokenSave(StartMenuWork *work) {
    switch (work->seq) {
    case BROKEN_SAVE_HIDE_MENU:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, FALSE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, FALSE);
        GFL_BGSystemResetStdPalette(0, GX_RGB(12, 12, 31));
        GFL_BGSystemResetStdPalette(4, GX_RGB(12, 12, 31));
        work->seq++;
        return StartMenu_WipeIn(work, STATE_BROKEN_SAVE);
    case BROKEN_SAVE_PRINT_NEXT:
        while (TRUE) {
            if (work->brokenIndex >= NELEMS(sBrokenSaveMessages)) {
                StartMenu_ClearMessage(work);
                work->seq = BROKEN_SAVE_RESTORE_MENU;
                return StartMenu_WipeOut(work, STATE_BROKEN_SAVE);
            }
            if (sBrokenSaveMessages[work->brokenIndex].blocks & work->brokenBlocks) {
                break;
            }
            work->brokenIndex++;
        }
        StartMenu_Print(work, sBrokenSaveMessages[work->brokenIndex].message);
        work->brokenIndex++;
        work->seq++;
        break;
    case BROKEN_SAVE_WAIT_MESSAGE:
        if (StartMenu_UpdatePrint(work) == FALSE && (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            work->seq = BROKEN_SAVE_PRINT_NEXT;
        }
        break;
    case BROKEN_SAVE_RESTORE_MENU:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, TRUE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, TRUE);
        work->seq = 0;
        return StartMenu_WipeIn(work, STATE_SELECT);
    }
    return STATE_BROKEN_SAVE;
}

static u32 StartMenu_Leave(StartMenuWork *work) {
    return StartMenu_WipeOut(work, STATE_FREE);
}

static void StartMenu_VBlank(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void StartMenu_AddVBlankTask(StartMenuWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(StartMenu_VBlank, work, 0);
}

static void StartMenu_RemoveVBlankTask(StartMenuWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void StartMenu_InitVRAM(void) {
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
}

// The main engine's BG 0 has the messages and notices, BGs 1 and 2 the items' names and screens, and BG 3 the
// background. The sub engine's BG 0 has the warning about the C-Gear, BG 1 the saved game and BG 2 its background
static void StartMenu_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_START_MENU);
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        GFL_BGSystemSetLCDConfig(&config);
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
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x2000,
            0,
            BGRES_512x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x2000,
            0,
            BGRES_512x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xb000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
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
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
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
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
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
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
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
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, TRUE);
}

static void StartMenu_FreeBG(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

static void StartMenu_LoadBGGraphics(void) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_STARTMENU, HEAPID_TAIL(HEAPID_START_MENU));

    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 0, 0, 0xc0, HEAPID_START_MENU);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 2, 0, 0, TRUE, HEAPID_START_MENU);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, 3, 0, 0, TRUE, HEAPID_START_MENU);
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 4, 0, 0xc0, HEAPID_START_MENU);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 5, 0, 0, TRUE, HEAPID_START_MENU);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0, 6, 0, 0, TRUE, HEAPID_START_MENU);
    GFL_ArcToolFree(arc);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_START_MENU);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, HEAPID_START_MENU);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 15 * 0x20, 0x20, HEAPID_START_MENU);
#ifdef WHITE2
    // White 2 draws BGs 3 and 6, one on each screen, in palette 4
    GFL_BGSystemSetScriptPaletteNumber(3, 0, 0, 32, 24, 4);
    GFL_BGSystemSetScriptPaletteNumber(6, 0, 0, 32, 24, 4);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemQueueScriptLoad(6);
#endif
}

static void StartMenu_InitSelectionPaletteAnim(StartMenuWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_STARTMENU, HEAPID_TAIL(HEAPID_START_MENU));

    work->selectionPaletteAnim = BlinkPaletteAnim_Create(0x20, 0x10, 2, HEAPID_START_MENU);
    BlinkPaletteAnim_SetPaletteBufferArcTool(work->selectionPaletteAnim, arc, 4, 0x20, 0x30);
    GFL_ArcToolFree(arc);
}

static void StartMenu_FreeSelectionPaletteAnim(StartMenuWork *work) {
    BlinkPaletteAnim_Free(work->selectionPaletteAnim);
}

static void StartMenu_InitMessage(StartMenuWork *work) {
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_START_MENU, HEAPID_START_MENU);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, HEAPID_START_MENU);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_START_MENU);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_START_MENU);
    work->stringBuffer = GFL_StringBufCreate(1024, HEAPID_START_MENU);
    work->tcbManager = GFL_TCBExManagerCreate(HEAPID_START_MENU, HEAPID_START_MENU, 1, 4);
    work->keyCursor = KeyCursor_Create(15, TRUE, FALSE, HEAPID_START_MENU);
}

static void StartMenu_FreeMessage(StartMenuWork *work) {
    KeyCursor_Free(work->keyCursor);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_StringBufFree(work->stringBuffer);
    PrintQueue_Free(work->printQueue);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData);
}

static void StartMenu_InitWindows(StartMenuWork *work) {
    u32 i;
    StringBuf *str;
    StringBuf *fmt;
    BOOL joinAvenue;
    ZoneSpawnInfo *spawn;
    SaveLocation location;
    JoinAvenueInfo *joinAvenueInfo;
    StringBuf *name;
    PlayTime *time;
    u32 row;
    u32 msg;
    u32 difficulty;

    BmpWindow_InitAllocator(HEAPID_START_MENU);
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i].window =
            BmpWindow_CreateDynamic(sWindowLayouts[i].bg, sWindowLayouts[i].x, sWindowLayouts[i].y,
                                    sWindowLayouts[i].width, sWindowLayouts[i].height, sWindowLayouts[i].palette, 1);
    }

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Continue);
    PrintWindow_Print(&work->windows[ITEM_CONTINUE], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_SavedGame);
    PrintWindow_Print(&work->windows[WINDOW_SAVED_GAME], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);

    fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Empty_3);
    copyVarForText(work->wordSet, 0, work->playerInfo);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
    if (getTrainerGender(work->playerInfo) == GENDER_MALE) {
        PrintWindow_Print(&work->windows[WINDOW_PLAYER_NAME], work->printQueue, 0, 0, work->stringBuffer, work->font,
                          PRINT_COLOR(3, 4, 0));
    } else {
        PrintWindow_Print(&work->windows[WINDOW_PLAYER_NAME], work->printQueue, 0, 0, work->stringBuffer, work->font,
                          PRINT_COLOR(5, 6, 0));
    }
    GFL_StringBufFree(fmt);

    // Where the player saved, or where the player goes next after flag 0x965 is set
    fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Empty_7);
    joinAvenue = FALSE;
    InitZoneDataSystem(HEAPID_TAIL(HEAPID_START_MENU));
    if (EventWork_FlagGet(work->eventWork, 0x965) == TRUE) {
        spawn = PlayerSave_GetNextSpawnZone(SaveControl_GetPlayerSave(work->save));
        if (IsZoneJoinAvenue(spawn->zoneId) || IsZoneJoinAvenueSubZone(spawn->zoneId)) {
            joinAvenue = TRUE;
        } else {
            loadLocationNameToStringBuffer(work->wordSet, 0, ZoneData_GetPlaceNameID(spawn->zoneId));
        }
    } else {
        SaveControl_GetPlayerLocation(work->save, &location);
        if (IsZoneJoinAvenue(location.zoneId) || IsZoneJoinAvenueSubZone(location.zoneId)) {
            joinAvenue = TRUE;
        } else {
            loadLocationNameToStringBuffer(work->wordSet, 0, ZoneData_GetPlaceNameID(location.zoneId));
        }
    }
    FreeZoneDataSystem();
    // The Join Avenue is shown by the name the player gave it
    if (joinAvenue) {
        joinAvenueInfo = JoinAvenue_GetInfo(SaveControl_GetJoinAvenue(work->save));
        name = GFL_StringBufCreate(64, HEAPID_START_MENU);
        GFL_StringBufLoadString(name, (const u16 *)JoinAvenue_GetParam(joinAvenueInfo, JOIN_AVENUE_INFO_NAME, 0));
        GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 2, 1, 2);
        GFL_StringBufFree(name);
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
    PrintWindow_Print(&work->windows[WINDOW_LOCATION], work->printQueue, 0, 0, work->stringBuffer, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(fmt);

    fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Time);
    time = SaveControl_GetPlayTime(work->save);
    WordSetNumber(work->wordSet, 0, PlayTime_GetHours(time), 3, NUMBER_PAD_NONE, 1);
    WordSetNumber(work->wordSet, 1, PlayTime_GetMinutes(time), 2, NUMBER_PAD_ZERO, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
    PrintWindow_Print(&work->windows[WINDOW_TIME], work->printQueue, 0, 0, work->stringBuffer, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(fmt);

    // The Pokédex after flag 0x962 is set
    if (EventWork_FlagGet(work->eventWork, 0x962) == TRUE) {
        fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Pokedex);
        WordSetNumber(work->wordSet, 0, countSeenDexPokes(getPokedexSaveAddress(work->save), HEAPID_START_MENU), 3,
                      NUMBER_PAD_NONE, 1);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
        PrintWindow_Print(&work->windows[WINDOW_POKEDEX], work->printQueue, 0, 0, work->stringBuffer, work->font,
                          PRINT_COLOR(1, 2, 0));
        GFL_StringBufFree(fmt);
    }

    fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Badges);
    WordSetNumber(work->wordSet, 0, getBadgeCount(getTrainerGameInfoAddress(work->save)), 2, NUMBER_PAD_NONE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
    PrintWindow_Print(&work->windows[WINDOW_BADGES], work->printQueue, 0, 0, work->stringBuffer, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(fmt);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_KeySystemSettings);
    PrintWindow_Print(&work->windows[WINDOW_KEY_SYSTEM], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);

    // The keys that are set, each in the next window
    row = WINDOW_KEYS;
    msg = 0;
    difficulty = GetGameDifficulty(work->keyInfo);
    if (difficulty == GAME_DIFFICULTY_EASY) {
        msg = 20;
    } else if (difficulty == GAME_DIFFICULTY_CHALLENGE) {
        msg = 21;
    }
    if (msg != 0) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, msg);
        PrintWindow_Print(&work->windows[WINDOW_KEYS], work->printQueue, 1, 0, str, work->font, PRINT_COLOR(1, 2, 0));
        GFL_StringBufFree(str);
        row++;
    }
    {
        u32 cityKey = KeyInfo_GetCityKey(work->keyInfo);
        u32 cityMessage = 0;

        if (cityKey != 0) {
#ifdef BLACK2
            cityMessage = 22;
#else
            cityMessage = 23;
#endif
        }
        if (cityMessage != 0) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, cityMessage);
            PrintWindow_Print(&work->windows[row], work->printQueue, 1, 0, str, work->font, PRINT_COLOR(1, 2, 0));
            GFL_StringBufFree(str);
            row++;
        }
    }
    {
        u32 chamber = KeyInfo_GetChamberKey(work->keyInfo);
        u32 chamberMessage = 0;

        if (chamber == KEY_INFO_CHAMBER_IRON) {
            chamberMessage = 25;
        } else if (chamber == KEY_INFO_CHAMBER_ICEBERG) {
            chamberMessage = 26;
        }
        if (chamberMessage != 0) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, chamberMessage);
            PrintWindow_Print(&work->windows[row], work->printQueue, 1, 0, str, work->font, PRINT_COLOR(1, 2, 0));
            GFL_StringBufFree(str);
        }
    }
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_NewGame);
    PrintWindow_Print(&work->windows[ITEM_NEW_GAME], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_MysteryGift);
    PrintWindow_Print(&work->windows[ITEM_MYSTERY_GIFT], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_BattleCompetition);
    PrintWindow_Print(&work->windows[ITEM_BATTLE_COMPETITION], work->printQueue, 0, 4, str, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_GameSyncSettings);
    PrintWindow_Print(&work->windows[ITEM_GAME_SYNC_SETTINGS], work->printQueue, 0, 4, str, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_NintendoWfcSettings);
    PrintWindow_Print(&work->windows[ITEM_WFC_SETTINGS], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_MicTest);
    PrintWindow_Print(&work->windows[ITEM_MICROPHONE_TEST], work->printQueue, 0, 4, str, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Empty);
    PrintWindow_Print(&work->windows[ITEM_MULTIBOOT_PARENT], work->printQueue, 0, 4, str, work->font,
                      PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_UnovaLink);
    PrintWindow_Print(&work->windows[ITEM_UNOVA_LINK], work->printQueue, 0, 4, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
}

static void StartMenu_FreeWindows(StartMenuWork *work) {
    u32 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
    BmpWindow_FreeAllocator();
}

static void StartMenu_InitObj(StartMenuWork *work) {
    CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 4, 4, 4, 0, 16, 16 };
    ArcTool *arc;
    u32 i;

    CellActorSystem_Create(&setup, &sVRAMConfig, HEAPID_START_MENU);
    // Archive 30 has the player's icon for each gender
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_2DCHAR, HEAPID_TAIL(HEAPID_START_MENU));
    if (getTrainerGender(work->playerInfo) == GENDER_MALE) {
        work->chars[OBJ_RESOURCE_PLAYER] = CellActorSystem_LoadChars(arc, 5, 0, 1, HEAPID_START_MENU);
        work->palettes[OBJ_RESOURCE_PLAYER] = CellActorSystem_LoadPltt(arc, 4, 1, 0, HEAPID_START_MENU);
        work->cellAnims[OBJ_RESOURCE_PLAYER] = CellActorSystem_LoadCellAnims(arc, 0, 1, HEAPID_START_MENU);
    } else {
        work->chars[OBJ_RESOURCE_PLAYER] = CellActorSystem_LoadChars(arc, 7, 0, 1, HEAPID_START_MENU);
        work->palettes[OBJ_RESOURCE_PLAYER] = CellActorSystem_LoadPltt(arc, 6, 1, 0, HEAPID_START_MENU);
        work->cellAnims[OBJ_RESOURCE_PLAYER] = CellActorSystem_LoadCellAnims(arc, 2, 3, HEAPID_START_MENU);
    }
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_STARTMENU, HEAPID_TAIL(HEAPID_START_MENU));
    work->chars[OBJ_RESOURCE_NEW] = CellActorSystem_LoadChars(arc, 10, 1, 0, HEAPID_START_MENU);
    work->palettes[OBJ_RESOURCE_NEW] = CellActorSystem_LoadPltt(arc, 11, 0, 0x20, HEAPID_START_MENU);
    work->cellAnims[OBJ_RESOURCE_NEW] = CellActorSystem_LoadCellAnims(arc, 12, 13, HEAPID_START_MENU);
    work->chars[OBJ_RESOURCE_WFC_SETTINGS] = CellActorSystem_LoadChars(arc, 18, 1, 0, HEAPID_START_MENU);
    work->palettes[OBJ_RESOURCE_WFC_SETTINGS] = CellActorSystem_LoadPltt(arc, 19, 0, 0x40, HEAPID_START_MENU);
    work->cellAnims[OBJ_RESOURCE_WFC_SETTINGS] = CellActorSystem_LoadCellAnims(arc, 20, 21, HEAPID_START_MENU);
    work->chars[OBJ_RESOURCE_KEYS] = CellActorSystem_LoadChars(arc, 14, 1, 1, HEAPID_START_MENU);
    work->palettes[OBJ_RESOURCE_KEYS] = CellActorSystem_LoadPltt(arc, 15, 1, 0x20, HEAPID_START_MENU);
    work->cellAnims[OBJ_RESOURCE_KEYS] = CellActorSystem_LoadCellAnims(arc, 16, 17, HEAPID_START_MENU);
    GFL_ArcToolFree(arc);
    work->cellActorUnit = CellActorUnit_Create(ACTOR_COUNT, 0, HEAPID_START_MENU);
    work->actors[ACTOR_PLAYER] =
        CellActor_Create(work->cellActorUnit, work->chars[OBJ_RESOURCE_PLAYER], work->palettes[OBJ_RESOURCE_PLAYER],
                         work->cellAnims[OBJ_RESOURCE_PLAYER], &sPlayerActorSetup, 1, HEAPID_START_MENU);
    CellActor_SetVisible(work->actors[ACTOR_PLAYER], FALSE);
    for (i = 0; i <= 3; i++) {
        work->actors[i] =
            CellActor_Create(work->cellActorUnit, work->chars[OBJ_RESOURCE_NEW], work->palettes[OBJ_RESOURCE_NEW],
                             work->cellAnims[OBJ_RESOURCE_NEW], &sNewActorSetup, 0, HEAPID_START_MENU);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    work->actors[ACTOR_WFC_SETTINGS] = CellActor_Create(
        work->cellActorUnit, work->chars[OBJ_RESOURCE_WFC_SETTINGS], work->palettes[OBJ_RESOURCE_WFC_SETTINGS],
        work->cellAnims[OBJ_RESOURCE_WFC_SETTINGS], &sWFCSettingsActorSetup, 0, HEAPID_START_MENU);
    for (i = ACTOR_KEYS; i <= ACTOR_KEYS + 2; i++) {
        work->actors[i] = CellActor_Create(work->cellActorUnit, work->chars[OBJ_RESOURCE_KEYS],
                                           work->palettes[OBJ_RESOURCE_KEYS], work->cellAnims[OBJ_RESOURCE_KEYS],
                                           &sKeyActorSetups[i - ACTOR_KEYS], 1, HEAPID_START_MENU);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void StartMenu_FreeObj(StartMenuWork *work) {
    u32 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorUnit_Delete(work->cellActorUnit);
    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        CellActorSystem_FreeChars(work->chars[i]);
    }
    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        CellActorSystem_FreePltt(work->palettes[i]);
    }
    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        CellActorSystem_FreeCellAnims(work->cellAnims[i]);
    }
    CellActorSystem_Delete();
}

static void StartMenu_InitTextScreens(StartMenuWork *work) {
    u32 i;

    work->textScreens = BGWindowFrame_Create(BGWINFRAME_TRANSFER_NONE, ITEM_COUNT, HEAPID_START_MENU);
    for (i = 0; i < ITEM_COUNT; i++) {
        BGWindowFrame_InitFrame(work->textScreens, i, 1, ITEM_WIDTH, sItemLayouts[i].rows);
    }
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_CONTINUE, work->windows[ITEM_CONTINUE].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_NEW_GAME, work->windows[ITEM_NEW_GAME].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_MYSTERY_GIFT, work->windows[ITEM_MYSTERY_GIFT].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_BATTLE_COMPETITION,
                                 work->windows[ITEM_BATTLE_COMPETITION].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_GAME_SYNC_SETTINGS,
                                 work->windows[ITEM_GAME_SYNC_SETTINGS].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_WFC_SETTINGS, work->windows[ITEM_WFC_SETTINGS].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_MICROPHONE_TEST, work->windows[ITEM_MICROPHONE_TEST].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_MULTIBOOT_PARENT, work->windows[ITEM_MULTIBOOT_PARENT].window);
    BGWindowFrame_WriteBmpWindow(work->textScreens, ITEM_UNOVA_LINK, work->windows[ITEM_UNOVA_LINK].window);
}

static void StartMenu_FreeTextScreens(StartMenuWork *work) {
    BGWindowFrame_Delete(work->textScreens);
}

static void StartMenu_SetBlend(void) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 16, 3);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG2, 16, 3);
}

// Lists the items that the menu has: continue with a saved game, then the items that are always there, then the ones
// that are added later
static void StartMenu_InitItems(StartMenuWork *work) {
    u32 n = 0;

    if (SaveControl_IsDataAlreadyPresent(work->save) == TRUE) {
        work->items[n] = ITEM_CONTINUE;
        n++;
    }
    work->items[n] = ITEM_NEW_GAME;
    *(work->items + n + 1) = ITEM_MYSTERY_GIFT;
    *(work->items + n + 2) = ITEM_UNOVA_LINK;
    n += 3;
    if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 1)) {
        work->items[n] = ITEM_BATTLE_COMPETITION;
        n++;
    }
    if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 2)) {
        work->items[n] = ITEM_GAME_SYNC_SETTINGS;
        n++;
    }
    work->items[n] = ITEM_WFC_SETTINGS;
    *(work->items + n + 1) = ITEM_MICROPHONE_TEST;
    n += 2;
    while (n < ITEM_COUNT) {
        work->items[n++] = ITEM_NONE;
    }
}

static void StartMenu_LoadItemScreens(StartMenuWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_STARTMENU, HEAPID_TAIL(HEAPID_START_MENU));
    u32 i;
    u32 size;
    void *file;
    NNSG2dScreenData *screen;

    for (i = 0; i < ITEM_COUNT; i++) {
        size = ITEM_WIDTH * sizeof(u16) * sItemLayouts[i].rows;
        work->itemScreens[i] = GFL_HeapAllocate(HEAPID_START_MENU, size, FALSE, "startmenu.c", 2240);
        file = GFL_G2DIOReadNSCRArc(arc, sItemLayouts[i].screenFile, TRUE, &screen, HEAPID_START_MENU);
        MIi_CpuCopy16(screen->rawData, work->itemScreens[i], size);
        GFL_HeapFree(file);
    }
    GFL_ArcToolFree(arc);
}

static void StartMenu_FreeItemScreens(StartMenuWork *work) {
    u32 i;

    for (i = 0; i < ITEM_COUNT; i++) {
        GFL_HeapFree(work->itemScreens[i]);
    }
}

static void StartMenu_SetActorY(StartMenuWork *work, u32 actor, s16 y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(work->actors[actor], &pos, 0);
    pos.y = y;
    CellActor_SetSurfacePosition(work->actors[actor], &pos, 0);
}

static void StartMenu_DrawItems(StartMenuWork *work) {
    u32 i;
    s8 row = FIRST_ITEM_ROW;

    work->cursor = 0;
    work->scrollY = 0;
    work->cursorRow = FIRST_ITEM_ROW;
    for (i = 0; i < ITEM_COUNT; i++) {
        if (work->items[i] == ITEM_NONE) {
            break;
        }
        StartMenu_DrawItem(work, work->items[i], row);
        if (work->items[i] != ITEM_CONTINUE) {
            if (work->items[i] == ITEM_WFC_SETTINGS) {
                StartMenu_SetActorY(work, ACTOR_WFC_SETTINGS, row * 8 + sItemLayouts[work->items[i]].rows * 8 / 2);
                CellActor_SetVisible(work->actors[ACTOR_WFC_SETTINGS], TRUE);
            } else if (work->items[i] == ITEM_BATTLE_COMPETITION) {
                if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 1) == TRUE) {
                    StartMenu_SetActorY(work, 1, row * 8 + sItemLayouts[work->items[i]].rows * 8 / 2);
                    CellActor_SetVisible(work->actors[1], TRUE);
                }
            } else if (work->items[i] == ITEM_GAME_SYNC_SETTINGS) {
                if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 2) == TRUE) {
                    StartMenu_SetActorY(work, 2, row * 8 + sItemLayouts[work->items[i]].rows * 8 / 2);
                    CellActor_SetVisible(work->actors[2], TRUE);
                }
            } else if (work->items[i] == ITEM_MULTIBOOT_PARENT) {
                if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 3) == TRUE) {
                    StartMenu_SetActorY(work, 3, row * 8 + sItemLayouts[work->items[i]].rows * 8 / 2);
                    CellActor_SetVisible(work->actors[3], TRUE);
                }
            }
        }
        row += (s8)sItemLayouts[work->items[i]].rows;
    }
    StartMenu_SetItemPalette(work, work->items[0], work->cursorRow, ITEM_PALETTE_SELECTED);
}

// Draws an item's screen on BG 2 and its name on BG 1
static void StartMenu_DrawItem(StartMenuWork *work, u32 item, u32 row) {
    u16 rows = sItemLayouts[item].rows;
    u8 y = row;

    GFL_BGSystemLoadScriptArea(2, 3, y, ITEM_WIDTH, rows, work->itemScreens[item], 0, 0, ITEM_WIDTH, rows);
    GFL_BGSystemLoadScriptArea(1, 3, y, ITEM_WIDTH, rows, BGWindowFrame_GetScreen(work->textScreens, item), 0, 0,
                               ITEM_WIDTH, rows);
    GFL_BGSystemQueueScriptLoad(1);
    GFL_BGSystemQueueScriptLoad(2);
}

static void StartMenu_SetItemPalette(StartMenuWork *work, unsigned int item, s8 row, u8 palette) {
    GFL_BGSystemSetScriptPaletteNumber(2, 3, row, ITEM_WIDTH, sItemLayouts[item].rows, palette);
    GFL_BGSystemQueueScriptLoad(2);
}

// The row of the BG's screen that is shown at a screen row
static s8 StartMenu_GetScreenRow(StartMenuWork *work, s8 row) {
    return row + work->scrollY / 8;
}

// Shows the saved game on the sub screen, with the keys that are set
static void StartMenu_ShowSavedGame(StartMenuWork *work) {
    BOOL anyKey;
    u32 actor;
    u32 window;
    s32 i;

    CellActor_SetVisible(work->actors[ACTOR_PLAYER], TRUE);
    anyKey = FALSE;
    actor = ACTOR_KEYS;
    window = WINDOW_KEYS;
    for (i = WINDOW_SAVED_GAME; i <= WINDOW_BADGES; i++) {
        BmpWindow_FlushMap(work->windows[i].window);
    }
    if (GetGameDifficulty(work->keyInfo) != GAME_DIFFICULTY_NORMAL) {
        BmpWindow_FlushMap(work->windows[WINDOW_KEYS].window);
        CellActor_SetVisible(work->actors[ACTOR_KEYS], TRUE);
        anyKey = TRUE;
        actor++;
        window++;
    }
    if (KeyInfo_GetCityKey(work->keyInfo) == TRUE) {
        BmpWindow_FlushMap(work->windows[window].window);
        CellActor_SetVisible(work->actors[actor], TRUE);
        anyKey = TRUE;
        actor++;
        window++;
    }
    if (KeyInfo_GetChamberKey(work->keyInfo) != KEY_INFO_CHAMBER_ROCK_PEAK) {
        BmpWindow_FlushMap(work->windows[window].window);
        CellActor_SetVisible(work->actors[actor], TRUE);
        anyKey = TRUE;
    }
    if (anyKey) {
        BmpWindow_FlushMap(work->windows[WINDOW_KEY_SYSTEM].window);
        loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_STARTMENU, 9, 5, 0, 0, TRUE, HEAPID_START_MENU);
    } else {
        loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_STARTMENU, 8, 5, 0, 0, TRUE, HEAPID_START_MENU);
    }
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemQueueScriptLoad(5);
}

static void StartMenu_HideSavedGame(StartMenuWork *work) {
    s32 i;

    for (i = WINDOW_SAVED_GAME; i <= WINDOW_KEYS + 2; i++) {
        BmpWindow_ClearScreen(work->windows[i].window);
    }
    CellActor_SetVisible(work->actors[ACTOR_KEYS], FALSE);
    CellActor_SetVisible(work->actors[ACTOR_KEYS + 1], FALSE);
    CellActor_SetVisible(work->actors[ACTOR_KEYS + 2], FALSE);
    CellActor_SetVisible(work->actors[ACTOR_PLAYER], FALSE);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemFillScriptAsync(5, 0);
}

// Moves the markers and the icon with the items as they scroll
static void StartMenu_MoveItemActors(StartMenuWork *work, s32 dy) {
    u32 i;
    CellActorPosition pos;

    for (i = 0; i < ACTOR_WFC_SETTINGS + 1; i++) {
        CellActor_GetSurfacePosition(work->actors[i], &pos, 0);
        pos.y += (s16)dy;
        CellActor_SetSurfacePosition(work->actors[i], &pos, 0);
    }
}

// Moves the cursor up or down an item. The list only scrolls when it has the saved game, and so more items than fit
static BOOL StartMenu_MoveCursor(StartMenuWork *work, int dir) {
    u8 item = work->items[work->cursor];
    s8 row = 0;
    u16 rows;
    u8 nextItem;
    s8 next;

    work->scrollFrames = 0;
    if (dir < 0) {
        if (work->cursor == 0) {
            return FALSE;
        }
        next = work->cursor + dir;
        rows = sItemLayouts[work->items[next]].rows;
        row = work->cursorRow - rows;
        StartMenu_SetItemPalette(work, item, StartMenu_GetScreenRow(work, work->cursorRow), ITEM_PALETTE_NORMAL);
        if (work->items[0] == ITEM_CONTINUE) {
            if (row < FIRST_ITEM_ROW) {
                if (next == 0) {
                    work->scrollSpeed = -((rows - (work->cursorRow - FIRST_ITEM_ROW)) / SCROLL_FRAMES * 8);
                    work->cursorRow = FIRST_ITEM_ROW;
                } else {
                    work->scrollSpeed = -(rows / SCROLL_FRAMES * 8);
                }
            } else {
                work->cursorRow = row;
            }
        } else {
            work->cursorRow = row;
        }
    } else {
        if (work->cursor + dir >= ITEM_COUNT) {
            return FALSE;
        }
        if (work->items[work->cursor + dir] == ITEM_NONE) {
            return FALSE;
        }
        nextItem = work->items[(s8)(work->cursor + dir)];
        row = work->cursorRow + sItemLayouts[item].rows;
        StartMenu_SetItemPalette(work, item, StartMenu_GetScreenRow(work, work->cursorRow), ITEM_PALETTE_NORMAL);
        if (work->items[0] == ITEM_CONTINUE) {
            if (row == LAST_ITEM_ROW) {
                work->scrollSpeed = sItemLayouts[nextItem].rows / SCROLL_FRAMES * 8;
            } else if (row + sItemLayouts[nextItem].rows > LAST_ITEM_ROW) {
                work->scrollSpeed = sItemLayouts[nextItem].rows / SCROLL_FRAMES * 8;
            } else {
                work->cursorRow = row;
            }
        } else {
            work->cursorRow = row;
        }
    }
    work->cursor += dir;
    return TRUE;
}

static void StartMenu_SetItemActorsVisible(StartMenuWork *work, BOOL visible) {
    u32 i;

    if (visible == FALSE) {
        for (i = 0; i <= ACTOR_WFC_SETTINGS; i++) {
            CellActor_SetVisible(work->actors[i], visible);
        }
        return;
    }
    for (i = 0; i < ITEM_COUNT; i++) {
        if (work->items[i] == ITEM_NONE) {
            return;
        }
        if (work->items[i] == ITEM_BATTLE_COMPETITION) {
            if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 1) == TRUE) {
                CellActor_SetVisible(work->actors[1], TRUE);
            }
        } else if (work->items[i] == ITEM_GAME_SYNC_SETTINGS) {
            if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 2) == TRUE) {
                CellActor_SetVisible(work->actors[2], TRUE);
            }
        } else if (work->items[i] == ITEM_MULTIBOOT_PARENT) {
            if (TrainerGameInfo_GetStartMenuItemFlags(work->gameInfo, 3) == TRUE) {
                CellActor_SetVisible(work->actors[3], TRUE);
            }
        } else if (work->items[i] == ITEM_WFC_SETTINGS) {
            CellActor_SetVisible(work->actors[ACTOR_WFC_SETTINGS], TRUE);
        }
    }
}

// Draws the frame of a notice with the characters of the frame loaded to the BG
static void StartMenu_DrawFrame(u8 x, u8 y, u8 width, u8 height, u8 bg) {
    GFL_BGSystemFillScriptArea(bg, 1, x, y, 1, 1, 1);
    GFL_BGSystemFillScriptArea(bg, 3, x + width - 1, y, 1, 1, 1);
    GFL_BGSystemFillScriptArea(bg, 7, x, y + height - 1, 1, 1, 1);
    GFL_BGSystemFillScriptArea(bg, 9, x + width - 1, y + height - 1, 1, 1, 1);
    GFL_BGSystemFillScriptArea(bg, 2, x + 1, y, width - 2, 1, 1);
    GFL_BGSystemFillScriptArea(bg, 8, x + 1, y + height - 1, width - 2, 1, 1);
    GFL_BGSystemFillScriptArea(bg, 4, x, y + 1, 1, height - 2, 1);
    GFL_BGSystemFillScriptArea(bg, 6, x + width - 1, y + 1, 1, height - 2, 1);
    GFL_BGSystemFillScriptArea(bg, 5, x + 1, y + 1, width - 2, height - 2, 1);
    GFL_BGSystemQueueScriptLoad(bg);
}

static void StartMenu_ClearFrame(u8 x, u8 y, u8 width, u8 height, u8 bg) {
    GFL_BGSystemFillScriptArea(bg, 0, x, y, width, height, 0);
    GFL_BGSystemQueueScriptLoad(bg);
}

// The notice goes on the main engine's BG 0 over a frame on the part of BGs 1 and 2 past the items, which they are
// scrolled to
static void StartMenu_OpenNewGameWarning(StartMenuWork *work) {
    StringBuf *str;

    work->notice.window = BmpWindow_CreateDynamic(0, 2, 2, 30, 20, 5, 1);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Warning_2);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 0, str, work->font, PRINT_COLOR(5, 6, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_TheresAlreadySavedGame);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 24, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_ButtonBeginAdventure);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 128, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_BButtonReturnMenu);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 144, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    BmpWindow_FlushMap(work->notice.window);
    GFL_BGSystemQueueScriptLoad(0);
    StartMenu_DrawFrame(32, 1, 32, 22, 2);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, 256);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, 0);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, 256);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_Y, 0);
    StartMenu_SetItemActorsVisible(work, FALSE);
}

// Closes the notice, and unless the menu is being left, brings the items back
static void StartMenu_CloseNotice(StartMenuWork *work, BOOL leaving) {
    BmpWindow_Free(work->notice.window);
    if (leaving == TRUE) {
        return;
    }
    StartMenu_ClearFrame(32, 1, 32, 22, 2);
    GFL_BGSystemFillScriptAsync(0, 0);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, work->scrollY);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_Y, work->scrollY);
    if (work->items[0] == ITEM_CONTINUE) {
        StartMenu_SetItemActorsVisible(work, TRUE);
    }
}

// The warning about wireless communications on the sub screen, over the saved game
static void StartMenu_OpenCGearWarning(StartMenuWork *work) {
    StringBuf *str;

    work->notice.window = BmpWindow_CreateDynamic(4, 2, 3, 30, 19, 5, 1);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_Warning);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 0, str, work->font, PRINT_COLOR(5, 6, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, StartMenu_Text_CanEnjoyGameIts);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 24, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    BmpWindow_FlushMap(work->notice.window);
    GFL_BGSystemQueueScriptLoad(4);
    StartMenu_DrawFrame(0, 1, 32, 22, 5);
}

static void StartMenu_CloseCGearWarning(StartMenuWork *work) {
    BmpWindow_Free(work->notice.window);
}

static void StartMenu_OpenDSiNotice(StartMenuWork *work) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_ERROR, HEAPID_TAIL(HEAPID_START_MENU));
    StringBuf *str;

    work->notice.window = BmpWindow_CreateDynamic(0, 2, 2, 30, 20, 5, 1);
    str = GFL_MessageDataLoadStringBufferNew(messageData, WifiError_Text_PleaseConfigureConnectionSettings);
    PrintWindow_Print(&work->notice, work->printQueue, 0, 0, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    BmpWindow_FlushMap(work->notice.window);
    GFL_BGSystemQueueScriptLoad(0);
    StartMenu_DrawFrame(32, 1, 32, 22, 2);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, 256);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_Y, 0);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, 256);
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_Y, 0);
    StartMenu_SetItemActorsVisible(work, FALSE);
}

static void StartMenu_Print(StartMenuWork *work, u32 messageId) {
    BmpWindow *window;

    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->stringBuffer);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_MESSAGE].window), 15);
    BmpWindow_DrawFrame(work->windows[WINDOW_MESSAGE].window, WINDOW_FRAME_TRANSFER_NONE, 1, 14);
    work->printStream = PrintStream_Create(work->windows[WINDOW_MESSAGE].window, 0, 0, work->stringBuffer, work->font,
                                           TextSpeed_GetCurrentWait(), work->tcbManager, 10, HEAPID_START_MENU, 15);
    work->continued = FALSE;
    window = work->windows[WINDOW_MESSAGE].window;
    BmpWindow_Transfer(window);
}

static void StartMenu_ClearMessage(StartMenuWork *work) {
    BmpWindow_ClearFrame(work->windows[WINDOW_MESSAGE].window, WINDOW_FRAME_TRANSFER_VBLANK);
}

// Returns FALSE once the message has been printed and read, or when there is none
static BOOL StartMenu_UpdatePrint(StartMenuWork *work) {
    if (work->printStream == NULL) {
        return FALSE;
    }
    KeyCursor_Update(work->keyCursor, work->printStream, work->windows[WINDOW_MESSAGE].window);
    switch (PrintStream_GetState(work->printStream)) {
    case PRINT_STREAM_RUNNING:
        if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            PrintStream_SkipWait(work->printStream, 0);
        }
        work->continued = FALSE;
        break;
    case PRINT_STREAM_PAUSED:
        if (work->continued == FALSE && (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            PrintStream_Continue(work->printStream);
            work->continued = TRUE;
        }
        break;
    case PRINT_STREAM_DONE:
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
        work->continued = FALSE;
        return FALSE;
    }
    return TRUE;
}

static void StartMenu_OpenYesNumber(StartMenuWork *work) {
    ConfirmDialogSetup setup;

    setup.bg = 0;
    setup.x = 24;
    setup.y = 13;
    setup.palette = 15;
    setup.frameChar = 0;
    work->dialog = ShopUI_CreateConfirmDialog(&setup, 1, 14, 0, HEAPID_START_MENU);
}

static u32 StartMenu_WipeIn(StartMenuWork *work, u32 next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_START_MENU);
    work->wipeNextState = next;
    return STATE_WAIT_WIPE;
}

static u32 StartMenu_WipeOut(StartMenuWork *work, u32 next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_START_MENU);
    work->wipeNextState = next;
    return STATE_WAIT_WIPE;
}

static u32 StartMenu_StartBlink(StartMenuWork *work, u32 next) {
    work->blinkWait = 0;
    work->blinkSequence = BLINK_HIGHLIGHT_FIRST;
    work->blinkNextState = next;
    return STATE_BLINK;
}

static BOOL StartMenu_CheckBrokenSave(StartMenuWork *work) {
    work->brokenBlocks = SaveControl_GetErrors(work->save);
    if (work->brokenBlocks != 0) {
        return TRUE;
    }
    return FALSE;
}
