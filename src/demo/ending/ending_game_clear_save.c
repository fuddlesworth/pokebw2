#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "demo/ending/ending_game_clear_save.h"
#include "field/event/event_ev_time.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_playtime.h"
#include "system/game/game_record.h"
#include "system/game/game_rtc.h"
#include "system/game/game_system.h"
#include "system/game/game_version.h"
#include "system/save_data/save_data_hall_of_fame.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/system/game_clear_save.h"

// The records that the first clear sets
#define RECORD_CLEAR_PLAY_TIME 2
#define RECORD_HALL_OF_FAME_ENTRIES 0x47
// The Hall of Fame is extra save block 8
#define HALL_OF_FAME_BLOCK 8
#define MESSAGE_WAIT_FRAMES 120

enum {
    STATE_SETUP,
    STATE_START_FADE_IN,
    STATE_WAIT_FADE_IN,
    STATE_START_SAVE,
    STATE_REGISTER,
    STATE_FREE_BLOCKS,
    STATE_WAIT_SAVE,
    STATE_RESULT_MESSAGE,
    STATE_WAIT,
    STATE_START_FADE_OUT,
    STATE_WAIT_FADE_OUT,
    STATE_CLEANUP,
    STATE_END,
    STATE_WAIT_MESSAGE,
};

typedef struct {
    u16 heapId;
    u16 messageBank;
    GameData *gameData;
    PlayerInfo *playerInfo;
    StringBuf *stringBuf;
    Font *font;
    MessageData *messageData;
    WordSet *wordSet;
    BmpWindow *window;
    PrintStream *stream;
    TCBExManager *tcbManager;
    AppPrintSystemCommon printSystem;
    WaitIcon *waitIcon;
    // Whether the save succeeded
    BOOL saved;
    // Whether the team is in the Hall of Fame
    BOOL registered;
    // Whether the intermediate save blocks are freed
    BOOL blocksFreed;
    // Whether the game can't be saved
    BOOL cannotSave;
    // The state once the message is read
    u32 nextState;
    s32 waitFrames;
} GameClearSave;

static BOOL GameClearSave_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameClearSave_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameClearSave_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void GameClearSave_Setup(GameClearSave *save, GameClearSaveParam *param);
static void GameClearSave_Free(GameClearSave *save);
static void GameClearSave_InitBGs(HeapID heapId);
static void GameClearSave_FreeBGs(void);
static void GameClearSave_PrintMessage(GameClearSave *save, u32 messageId, s16 x, s16 y);
static void GameClearSave_SetClearPlayTime(GameClearSave *save);
static void GameClearSave_CountClear(GameClearSave *save);
static void GameClearSave_SetFirstClearTime(GameClearSave *save);
static void GameClearSave_RegisterTeam(GameClearSave *save);
static void GameClearSave_FreeBlocks(GameClearSave *save);

const GameProcFunctions GAME_CLEAR_SAVE_PROC_FUNCTIONS = {
    GameClearSave_Init,
    GameClearSave_Main,
    GameClearSave_Exit,
};

static BOOL GameClearSave_Init(GameProc *proc, u32 *state, void *param, void *work) {
    GameClearSaveParam *saveParam = param;
    GameSystem *gsys = saveParam->gsys;
    GameClearSave *save;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_CLEAR_SAVE, 0x40000);
    save = GFL_ProcInitSubsystem(proc, sizeof(GameClearSave), HEAPID_GAME_CLEAR_SAVE);
    MIi_CpuClear32(0, save, sizeof(GameClearSave));
    save->heapId = HEAPID_GAME_CLEAR_SAVE;
    save->messageBank = TEXT_BANK_GAME_CLEAR_SAVE;
    save->gameData = GSYS_GetGameData(gsys);
    save->playerInfo = GetGameDataPlayerInfo(save->gameData);
    if (SaveControl_IsNewGameOverSave(GameData_GetSaveControl(save->gameData))) {
        save->cannotSave = TRUE;
    }
    return TRUE;
}

static BOOL GameClearSave_Main(GameProc *proc, u32 *state, void *param, void *work) {
    GameClearSave *save = work;
    GameClearSaveParam *saveParam = param;
    BmpWindow *window;
    u32 keys = GCTX_HIDGetPressedKeys();

    switch (*state) {
    case STATE_SETUP:
        GameClearSave_Setup(save, saveParam);
        (*state)++;
        break;
    case STATE_START_FADE_IN:
        reg_G2_BLDCNT = 0;
        GX_SetVisiblePlane(GX_PLANEMASK_BG0);
        if (getGameVersion() == VERSION_BLACK2) {
            u16 black[1] = { 0 };

            GXS_LoadBGPltt(black, 0, 2);
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        } else {
            u16 white[1] = { 0xffff };

            GXS_LoadBGPltt(white, 0, 2);
            GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 0, 0);
        }
        (*state)++;
        break;
    case STATE_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            *state = STATE_START_SAVE;
        }
        break;
    case STATE_START_SAVE:
        if (save->cannotSave) {
            (*state)++;
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GameClearSave_PrintMessage(save, GameClearSave_Text_SavingDontTurnOff, 0, 0);
        window = save->window;
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        save->nextState = STATE_REGISTER;
        *state = STATE_WAIT_MESSAGE;
        GameData_StartSave(save->gameData);
        break;
    case STATE_REGISTER:
        if (!save->cannotSave) {
            if (saveParam->repeat == 0) {
                GameClearSave_SetFirstClearTime(save);
                GameClearSave_SetClearPlayTime(save);
            }
            GameClearSave_CountClear(save);
            GameClearSave_RegisterTeam(save);
        }
        save->waitIcon = WaitIcon_CreateTCBEx(save->tcbManager, save->window, 15, 16, save->heapId);
        (*state)++;
        break;
    case STATE_FREE_BLOCKS:
        if (!save->cannotSave && save->registered) {
            GameClearSave_FreeBlocks(save);
            if (!save->blocksFreed) {
                break;
            }
            (*state)++;
            break;
        }
        (*state)++;
        break;
    case STATE_WAIT_SAVE:
        if (!save->cannotSave) {
            switch (GameData_UpdateSave(save->gameData)) {
            case SAVE_RESULT_CONTINUE:
            case SAVE_RESULT_LAST:
                break;
            case SAVE_RESULT_OK:
                save->saved = TRUE;
                (*state)++;
                break;
            case SAVE_RESULT_NG:
                save->saved = FALSE;
                (*state)++;
                break;
            }
        } else {
            (*state)++;
        }
        break;
    case STATE_RESULT_MESSAGE:
        WaitIcon_Free(save->waitIcon);
        if (!save->cannotSave && save->saved) {
            GameClearSave_PrintMessage(save, GameClearSave_Text_SavedGame, 0, 0);
            window = save->window;
            BmpWindow_FlushChar(window);
            BmpWindow_FlushMap(window);
            GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
            save->nextState = STATE_WAIT;
            *state = STATE_WAIT_MESSAGE;
            GFL_SoundSEPlay(SEQ_SE_SAVE);
        } else {
            GameClearSave_PrintMessage(save, GameClearSave_Text_ThereAlreadySavedGame, 0, 0);
            window = save->window;
            BmpWindow_FlushChar(window);
            BmpWindow_FlushMap(window);
            GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
            save->nextState = STATE_WAIT;
            *state = STATE_WAIT_MESSAGE;
        }
        break;
    case STATE_WAIT:
        if (save->waitFrames > MESSAGE_WAIT_FRAMES) {
            (*state)++;
        }
        save->waitFrames++;
        break;
    case STATE_START_FADE_OUT:
        if (getGameVersion() == VERSION_BLACK2) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        } else {
            GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 0, 16, 0);
        }
        (*state)++;
        break;
    case STATE_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            GFL_BitmapFill(BmpWindow_GetBitmap(save->window), 15);
            (*state)++;
        }
        break;
    case STATE_CLEANUP:
        GameClearSave_Free(save);
        (*state)++;
        break;
    case STATE_END:
        return TRUE;
    case STATE_WAIT_MESSAGE:
        if (AppPrintSystemCommon_Update(&save->printSystem, save->stream)) {
            *state = save->nextState;
        }
        break;
    }
    if (save->tcbManager != NULL) {
        GFL_TCBExManagerUpdate(save->tcbManager);
    }
    if (save->waitIcon != NULL) {
        WaitIcon_Main(save->waitIcon);
    }
    return FALSE;
}

static BOOL GameClearSave_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_CLEAR_SAVE);
    return TRUE;
}

static void GameClearSave_Setup(GameClearSave *save, GameClearSaveParam *param) {
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);
    MIi_CpuClearFast(0, (void *)HW_LCDC_VRAM, HW_LCDC_VRAM_SIZE);
    GX_DisableBankForLCDC();
    GameClearSave_InitBGs(save->heapId);
    save->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, save->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, save->heapId);
    save->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, save->messageBank, save->heapId);
    save->wordSet = GFL_WordSetSystemCreateDefault(save->heapId);
    LoadSystemMessageBox(0, 1, 12, 0, save->heapId);
    save->window = BmpWindow_CreateDynamic(0, 2, 18, 27, 4, 13, 1);
    save->tcbManager = GFL_TCBExManagerCreate(save->heapId, save->heapId, 10, 32);
    save->stringBuf = GFL_StringBufCreate(0x400, save->heapId);
}

static void GameClearSave_Free(GameClearSave *save) {
    GFL_TCBExManagerFreeTasks(save->tcbManager);
    GFL_TCBExManagerFree(save->tcbManager);
    save->tcbManager = NULL;
    BmpWindow_ClearFrame(save->window, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_Free(save->window);
    GFL_StringBufFree(save->stringBuf);
    GFL_WordSetSystemFree(save->wordSet);
    GFL_MessageDataFree(save->messageData);
    GFL_BGSystemReleaseBG(0);
    GFL_FontFree(save->font);
    GameClearSave_FreeBGs();
}

static void GameClearSave_InitBGs(HeapID heapId) {
    static const BGSystemVRAMConfig sVRAMConfig = {
        GX_VRAM_BG_128_B, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_0_A,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
    };
    static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
    static const BGSetup sBGSetup = {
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
        1,
        GX_BG_AREAOVER_XLU,
        FALSE,
    };

    GFL_BGSystemCreate(heapId);
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    GFL_BGSystemCreateBG(0, &sBGSetup, BGMODE_TEXT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 7, 0, 0x1a0, 0x20, heapId);
    if (getGameVersion() == VERSION_WHITE2) {
        GFL_BGSystemResetStdPalette(0, 0xffff);
    } else {
        GFL_BGSystemResetStdPalette(0, 0);
    }
    BmpWindow_InitAllocator(heapId);
}

static void GameClearSave_FreeBGs(void) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void GameClearSave_PrintMessage(GameClearSave *save, u32 messageId, s16 x, s16 y) {
    StringBuf *message = GFL_StringBufCreate(0x400, save->heapId);

    GFL_BitmapFill(BmpWindow_GetBitmap(save->window), 15);
    GFL_MessageDataLoadStringBuffer(save->messageData, messageId, message);
    copyVarForText(save->wordSet, 0, save->playerInfo);
    GFL_WordSetFormatStringBuffer(save->wordSet, save->stringBuf, message);
    save->stream = PrintStream_Create(save->window, x, y, save->stringBuf, save->font, TextSpeed_GetCurrentWait(),
                                      save->tcbManager, 0, save->heapId, 0xf0f);
    GFL_StringBufFree(message);
    BmpWindow_DrawFrame(save->window, WINDOW_FRAME_TRANSFER_NONE, 1, 12);
}

// Sets the record of the play time of the first clear to hours, minutes and seconds in decimal
static void GameClearSave_SetClearPlayTime(GameClearSave *save) {
    GameRecords *records = GameData_GetRecords(save->gameData);
    PlayTime *playTime = GameData_GetPlayTime(save->gameData);
    u16 hours = PlayTime_GetHours(playTime);
    u8 minutes = PlayTime_GetMinutes(playTime);
    u8 seconds = PlayTime_GetSeconds(playTime);

    RecordSet(records, RECORD_CLEAR_PLAY_TIME, hours * 10000 + minutes * 100 + seconds);
}

static void GameClearSave_CountClear(GameClearSave *save) {
    SaveControl *saveControl = GameData_GetSaveControl(save->gameData);
    GameRecords *records = GameData_GetRecords(save->gameData);

    if (!SaveControl_IsNewGameOverSave(saveControl)) {
        RecordAdd(records, RECORD_HALL_OF_FAME_ENTRIES, 1);
    }
}

static void GameClearSave_SetFirstClearTime(GameClearSave *save) {
    GameRecords *records = GameData_GetRecords(save->gameData);

    if (RecordGet(records, RECORD_HALL_OF_FAME_ENTRIES) == 0) {
        setCurrentSeconds(save->gameData);
    }
}

static void GameClearSave_RegisterTeam(GameClearSave *save) {
    RTCDate date;
    PokemonParty *party;
    SaveControl *saveControl;
    HallOfFameSave *hallOfFame;

    RTC_GetDate(&date);
    party = GameData_GetParty(save->gameData);
    saveControl = GameData_GetSaveControl(save->gameData);
    SaveControl_OpenExtraBlock(saveControl, HALL_OF_FAME_BLOCK, HEAPID_GAME_EVENT);
    hallOfFame = getAddressOfExtraSaveBlk(saveControl, HALL_OF_FAME_BLOCK, 0);
    if (!SaveControl_IsNewGameOverSave(saveControl)) {
        HallOfFameSave_AddTeam(hallOfFame, party, &date, HEAPID_GAME_EVENT);
        GameData_StartSaveBlock(save->gameData, HALL_OF_FAME_BLOCK);
        save->registered = TRUE;
    }
}

static void GameClearSave_FreeBlocks(GameClearSave *save) {
    SaveControl *saveControl = GameData_GetSaveControl(save->gameData);

    if (!SaveControl_IsNewGameOverSave(saveControl)) {
        u32 state = GameData_UpdateSaveBlock(save->gameData, HALL_OF_FAME_BLOCK);

        if (state == SAVE_RESULT_OK || state == SAVE_RESULT_NG) {
            freeIntermediateSaveExtraBlksAfterLoad(saveControl, HALL_OF_FAME_BLOCK);
            save->blocksFreed = TRUE;
        }
    }
}
