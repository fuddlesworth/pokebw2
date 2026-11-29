#include "types.h"
#include "app/name_input/name_input_setup.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "demo/intro/intro.h"
#include "demo/title/title_background_save.h"
#include "demo/title/title_game_start.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_config.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_outside.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// Starting the game: a new game runs the intro and the name entries while it creates the save data, and a continue
// loads the save. Both then start the game system. A debug screen, whose questions are blank outside Japan, can set
// the text, the gender and whether the C-Gear is on first

// The most sound sequences that the intro and the name entry can load together
#define PRELOAD_SEQUENCE_MAX 30

// The new game's steps
enum {
    NEW_GAME_INTRO,
    NEW_GAME_WAIT_INTRO,
    NEW_GAME_NAME_ENTRY,
    NEW_GAME_WAIT_NAME_ENTRY,
    NEW_GAME_INTRO_PLAYER_NAMED,
    NEW_GAME_AFTER_PLAYER_NAMED,
    NEW_GAME_WAIT_INTRO_PLAYER_NAMED,
    NEW_GAME_RIVAL_NAME_ENTRY,
    NEW_GAME_WAIT_RIVAL_NAME_ENTRY,
    NEW_GAME_INTRO_RIVAL_NAMED,
    NEW_GAME_AFTER_RIVAL_NAMED,
    NEW_GAME_WAIT_INTRO_RIVAL_NAMED,
    NEW_GAME_END,
};

// The continue's parameters: show the debug screen first, or start with the C-Gear off or on, as the start menu asks
enum {
    CONTINUE_DEBUG,
    CONTINUE_CGEAR_OFF,
    CONTINUE_CGEAR_ON,
};

// The debug screen's questions
enum {
    DEBUG_QUESTION_TEXT,
    DEBUG_QUESTION_GENDER,
    DEBUG_QUESTION_CGEAR,
    DEBUG_QUESTION_END,
};

// The work of the new game and the continue. The first fields are the debug screen's parameter
typedef struct {
    // FALSE asks every question of the debug screen, TRUE only the last
    BOOL onlyCGearQuestion;
    Config *config;
    PlayerInfo *playerInfo;
    TrainerGameInfoSave *gameInfo;
    IntroParam introParam;
    NameEntryParam *nameEntryParam;
    SaveControlInterrupt *saveTask;
    GameProcManager *procManager;
    u32 preloadedSeqs;
    u8 unk3C[0x18];
    u32 pokemonVoice;
    // The new game's player and config, which are copied into the save at the end
    PlayerInfo *newPlayerInfo;
    Config *newConfig;
    SaveControl *save;
    u16 rivalName[8];
} GameStartWork;

typedef struct {
    TouchRect rects[3];
} TouchRectTable;

typedef struct {
    u8 cursor;
    u32 question;
    Font *font;
    BmpWindow *questionWindow;
    BmpWindow *answerWindows[2];
    u16 cursorColorAngle;
    GXRgb cursorColor;
} DebugGameStartWork;

static BOOL NewGame_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL NewGame_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL NewGame_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Continue_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Continue_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Continue_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void NewGame_SetUpPlayer(PlayerInfo *info, StringBuf *name, u32 gender);
static void NewGame_EraseOutsideKeys(SaveControl *save);
static void NewGame_ImportOutsideData(SaveControl *save);
static BOOL DebugGameStart_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DebugGameStart_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DebugGameStart_Main(GameProc *proc, u32 *state, void *param, void *work);
static void DebugGameStart_InitBG(DebugGameStartWork *work);
static void DebugGameStart_CreateBG(const BGSetup *setup, u8 bg);
static void DebugGameStart_CreateWindows(DebugGameStartWork *work);
static void DebugGameStart_FreeWindows(DebugGameStartWork *work);
static void DebugGameStart_DrawCursor(DebugGameStartWork *work);
static u32 DebugGameStart_UpdateMenu(DebugGameStartWork *work);
static void DebugGameStart_CycleCursorColor(DebugGameStartWork *work);

// The static data is declared in this order to keep the original layout (tools/decomp/rodata_order.py)
static const TouchRectTable sDebugTouchRects = { {
    { 96, 112, 48, 208 },
    { 128, 144, 48, 208 },
    { TOUCH_RECT_END, 0, 0, 0 },
} };

static const BGSystemVRAMConfig sDebugVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const BGSystemLCDConfig sDebugLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const BGSetup sDebugBG3Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0800),
    GX_BG_CHARBASE(0x0c000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sDebugBG1Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sDebugBG5Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

const GameProcFunctions CONTINUE_PROC_FUNCTIONS = { Continue_Init, Continue_Main, Continue_Exit };
const GameProcFunctions NEW_GAME_PROC_FUNCTIONS = { NewGame_Init, NewGame_Main, NewGame_Exit };
const GameProcFunctions DEBUG_GAME_START_PROC_FUNCTIONS = { DebugGameStart_Init, DebugGameStart_Main,
                                                            DebugGameStart_Exit };

void GameStart_NewGame(void) {
    GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &NEW_GAME_PROC_FUNCTIONS, NULL);
}

void GameStart_ContinueCGearOff(void) {
    GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &CONTINUE_PROC_FUNCTIONS, (void *)CONTINUE_CGEAR_OFF);
}

void GameStart_ContinueCGearOn(void) {
    GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &CONTINUE_PROC_FUNCTIONS, (void *)CONTINUE_CGEAR_ON);
}

static BOOL NewGame_Init(GameProc *proc, u32 *state, void *param, void *data) {
    SaveControl *save = SaveControl_GetInstance();
    GameStartWork *work = GFL_ProcInitSubsystem(proc, sizeof(GameStartWork), HEAPID_USER);
    u32 seqs[PRELOAD_SEQUENCE_MAX];
    u32 nameEntryCount;
    u32 introCount;
    u32 i;
    u32 pokemonVoice;

    work->saveTask = SaveControlInterrupt_Create(HEAPID_USER, save);
    NewGame_EraseOutsideKeys(save);
    SaveControl_InitNewGame(save);
    work->save = save;
    work->newPlayerInfo = PlayerInfo_Create(HEAPID_USER);
    work->newConfig = Config_Create(HEAPID_USER);
    MI_CpuFill8(work->rivalName, 0, sizeof(work->rivalName));
    work->onlyCGearQuestion = FALSE;
    work->config = work->newConfig;
    work->playerInfo = work->newPlayerInfo;
    work->nameEntryParam = setupNameEntry(1, NAME_ENTRY_PLAYER, 0, 0, 7, 0, 0);
    work->procManager = CreateGameProcManager(HEAPID_USER);

    // The name entry's and the intro's sounds, loaded now so that they play at once
    i = 0;
    GFL_OvlLoad(OVERLAY_ID(280));
    nameEntryCount = NAME_ENTRY_SOUND_COUNT;
    for (; i < nameEntryCount; i++) {
        seqs[i] = NAME_ENTRY_SOUNDS[i];
    }
    GFL_OvlUnload(OVERLAY_ID(280));
    GFL_OvlLoad(OVERLAY_ID(294));
    introCount = INTRO_SOUND_COUNT;
    for (i = 0; i < introCount; i++) {
        seqs[nameEntryCount + i] = INTRO_SOUNDS[i];
    }
    GFL_OvlUnload(OVERLAY_ID(294));
    work->preloadedSeqs = GFL_SoundBGMStack_Preload(seqs, nameEntryCount + introCount);

    // The intro's Pokémon
    pokemonVoice = PokemonVoice_Load(SPECIES_CINCCINO, 0, 64, 0, 0, 0, 0, 0);
    work->pokemonVoice = pokemonVoice;
    work->introParam.playerInfo = work->newPlayerInfo;
    work->introParam.config = work->newConfig;
    work->introParam.mode = INTRO_MODE_START;
    work->introParam.saveTask = work->saveTask;
    work->introParam.pokemonVoice = pokemonVoice;
    work->introParam.rivalName = work->rivalName;
    return TRUE;
}

static BOOL NewGame_Main(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *work = data;
    BOOL procResult;
    MessageData *messageData;
    StringBuf *name;

    SaveControlInterrupt_Update(work->saveTask);
    procResult = GFL_ProcManagerUpdate(work->procManager);
    switch (*state) {
    case NEW_GAME_INTRO:
        QueueGameProc(work->procManager, OVERLAY_ID(294), &INTRO_PROC_FUNCTIONS, &work->introParam);
        *state = NEW_GAME_WAIT_INTRO;
        break;
    case NEW_GAME_WAIT_INTRO:
        if (procResult == PROCMGR_RUNNING) {
            break;
        }
        *state = NEW_GAME_NAME_ENTRY;
        break;
    case NEW_GAME_NAME_ENTRY:
        work->nameEntryParam->gender = getTrainerGender(work->playerInfo);
        work->nameEntryParam->saveTask = work->saveTask;
        QueueGameProc(work->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, work->nameEntryParam);
        *state = NEW_GAME_WAIT_NAME_ENTRY;
        break;
    case NEW_GAME_WAIT_NAME_ENTRY:
        if (procResult == PROCMGR_RUNNING) {
            break;
        }
        *state = NEW_GAME_INTRO_PLAYER_NAMED;
        break;
    case NEW_GAME_INTRO_PLAYER_NAMED:
        NewGame_SetUpPlayer(work->newPlayerInfo, work->nameEntryParam->name, getTrainerGender(work->newPlayerInfo));
        work->introParam.mode = INTRO_MODE_PLAYER_NAMED;
        QueueGameProc(work->procManager, OVERLAY_ID(294), &INTRO_PROC_FUNCTIONS, &work->introParam);
        *state = NEW_GAME_WAIT_INTRO_PLAYER_NAMED;
        break;
    case NEW_GAME_WAIT_INTRO_PLAYER_NAMED:
        if (procResult == PROCMGR_RUNNING) {
            break;
        }
        *state = NEW_GAME_AFTER_PLAYER_NAMED;
        break;
    case NEW_GAME_AFTER_PLAYER_NAMED:
        if (work->introParam.result == INTRO_RESULT_ENTER_RIVAL_NAME) {
            *state = NEW_GAME_RIVAL_NAME_ENTRY;
        } else {
            *state = NEW_GAME_NAME_ENTRY;
        }
        break;
    case NEW_GAME_RIVAL_NAME_ENTRY:
        // Hugh
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_GAME_START, HEAPID_USER);
        name = GFL_MessageDataLoadStringBufferNew(messageData, 25);
        GFL_StringBufCopy(work->nameEntryParam->name, name);
        GFL_StringBufFree(name);
        GFL_MessageDataFree(messageData);
        work->nameEntryParam->mode = NAME_ENTRY_RIVAL;
        QueueGameProc(work->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, work->nameEntryParam);
        *state = NEW_GAME_WAIT_RIVAL_NAME_ENTRY;
        break;
    case NEW_GAME_WAIT_RIVAL_NAME_ENTRY:
        if (procResult == PROCMGR_RUNNING) {
            break;
        }
        *state = NEW_GAME_INTRO_RIVAL_NAMED;
        break;
    case NEW_GAME_INTRO_RIVAL_NAMED:
        GFL_StringBufStoreString(work->nameEntryParam->name, work->rivalName, NELEMS(work->rivalName));
        work->introParam.mode = INTRO_MODE_RIVAL_NAMED;
        QueueGameProc(work->procManager, OVERLAY_ID(294), &INTRO_PROC_FUNCTIONS, &work->introParam);
        *state = NEW_GAME_WAIT_INTRO_RIVAL_NAMED;
        break;
    case NEW_GAME_WAIT_INTRO_RIVAL_NAMED:
        if (procResult == PROCMGR_RUNNING) {
            break;
        }
        *state = NEW_GAME_AFTER_RIVAL_NAMED;
        break;
    case NEW_GAME_AFTER_RIVAL_NAMED:
        if (work->introParam.result == INTRO_RESULT_DONE) {
            *state = NEW_GAME_END;
        } else {
            *state = NEW_GAME_RIVAL_NAME_ENTRY;
        }
        break;
    case NEW_GAME_END:
        return TRUE;
    }
    return FALSE;
}

// Puts the new player, config and rival name into the save, and starts the game system from the opening
static BOOL NewGame_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *work = data;
    SaveControl *save = SaveControl_GetInstance();
    VecFx32 spawnPosition = { 0, 0, 0 };
    GameSystemProcData *procData;

    GFL_SoundBGMStack_Unload(work->preloadedSeqs);
    SaveControlInterrupt_Free(work->saveTask);
    PlayerInfo_Copy(work->newPlayerInfo, SaveControl_GetPlayerInfo(save));
    initConfig(work->newConfig, (Config *)getTrainerDataBlkAddress(save));
    copyRivalNameIntoHollowBlock(getHollow_RivalData(save), work->rivalName);
    GFL_HeapFree(work->newPlayerInfo);
    GFL_HeapFree(work->newConfig);
    FreeGameProcManager(work->procManager);
    NewGame_ImportOutsideData(save);
    procData = GameSystem_CreateProcData(GAME_ENTRYPOINT_OPENING, 0, &spawnPosition, 0);
    NameEntryParam_Free(work->nameEntryParam);
    GFL_ProcReleaseSubsystem(proc);
    GCTX_ProcManagerReplaceProc(OVERLAY_NONE, &GAMESYSTEM_PROC_FUNCTIONS, procData);
    return TRUE;
}

static BOOL Continue_Init(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *work = GFL_ProcInitSubsystem(proc, sizeof(GameStartWork), HEAPID_USER);

    work->onlyCGearQuestion = TRUE;
    work->config = (Config *)getTrainerDataBlkAddress(SaveControl_GetInstance());
    work->gameInfo = getTrainerGameInfoAddress(SaveControl_GetInstance());
    work->playerInfo = NULL;
    return TRUE;
}

// The continue process configures the C-Gear and then finishes.
enum {
    CONTINUE_STATE_CONFIGURE = 0,
    CONTINUE_STATE_END,
};

static BOOL Continue_Main(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *work = data;

    switch (*state) {
    case CONTINUE_STATE_CONFIGURE:
        if ((u32)param == CONTINUE_DEBUG) {
            GCTX_ProcManagerQueueProc(OVERLAY_NONE, &DEBUG_GAME_START_PROC_FUNCTIONS, work);
        } else if ((u32)param == CONTINUE_CGEAR_OFF) {
            Config_SetCGearOn(work->config, FALSE);
        } else if ((u32)param == CONTINUE_CGEAR_ON) {
            Config_SetCGearOn(work->config, TRUE);
        }
        (*state)++;
        break;
    case CONTINUE_STATE_END:
        return TRUE;
    }
    return TRUE;
}

// Loads the save and starts the game system where the player saved. Whether the C-Gear is on and two values of the
// game info keep the values of this session across the load
static BOOL Continue_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *work = data;
    SaveControl *save = SaveControl_GetInstance();
    u32 cgearOn = Config_GetCGearOn(work->config);
    u32 gameInfoValues[2];
    SaveLocation location;

    gameInfoValues[0] = TrainerGameInfo_GetStartMenuFlags(work->gameInfo);
    gameInfoValues[1] = TrainerGameInfo_GetKeyNotice(work->gameInfo);
    SaveControl_Reload(save);
    Config_ApplyMessageLanguage((Config *)getTrainerDataBlkAddress(save));
    SaveControl_GetPlayerLocation(save, &location);
    GCTX_ProcManagerReplaceProc(
        OVERLAY_NONE, &GAMESYSTEM_PROC_FUNCTIONS,
        GameSystem_CreateProcData(GAME_ENTRYPOINT_FIELD_CONTINUE, location.zoneId, &location.pos, location.rotation));
    Config_SetCGearOn(work->config, cgearOn);
    TrainerGameInfo_SetStartMenuFlags(work->gameInfo, gameInfoValues[0]);
    TrainerGameInfo_SetKeyNotice(work->gameInfo, gameInfoValues[1]);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static void NewGame_SetUpPlayer(PlayerInfo *info, StringBuf *name, u32 gender) {
    copyTrainerNameFromStringBuffer(info, name);
    setTrainerGender(info, gender);
    setIDAsUInt(info, GFL_RandomLCAlt(0xffffffff));
    PlayerInfo_SetUnionView(info, GFL_RandomMTRange(8) + getTrainerGender(info) * 8);
}

static void NewGame_EraseOutsideKeys(SaveControl *save) {
    void *data;

    if (SaveControl_GetErrors(save) & SAVE_CONTROL_ERROR_BROKEN) {
        GFL_OvlLoad(OVERLAY_ID(331));
        data = SaveOutside_Load(HEAPID_USER);
        if (SaveOutside_IsKeysLoaded(data)) {
            SaveOutside_EraseKeys(HEAPID_USER);
        }
        SaveOutside_Free(data);
        GFL_OvlUnload(OVERLAY_ID(331));
    }
}

static void NewGame_ImportOutsideData(SaveControl *save) {
    void *data;

    if (SaveControl_GetStatus(save) == TRUE && !SaveControl_IsDataAlreadyPresent(save)) {
        GFL_OvlLoad(OVERLAY_ID(331));
        data = SaveOutside_Load(HEAPID_USER);
        if (SaveOutside_IsGiftsLoaded(data)) {
            SaveOutside_CopyGiftsToSave(data, save);
        }
        if (SaveOutside_IsKeysLoaded(data)) {
            SaveOutside_CopyKeysToSave(data, save);
        }
        SaveOutside_Free(data);
        GFL_OvlUnload(OVERLAY_ID(331));
    }
}

static BOOL DebugGameStart_Init(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *gameStart = param;
    DebugGameStartWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_DEBUG_GENDER_SELECT, 0x80000);
    work = GFL_ProcInitSubsystem(proc, sizeof(DebugGameStartWork), HEAPID_DEBUG_GENDER_SELECT);
    if (gameStart->onlyCGearQuestion == FALSE) {
        work->question = DEBUG_QUESTION_TEXT;
    } else {
        work->question = DEBUG_QUESTION_CGEAR;
    }
    work->cursorColorAngle = 0;
    DebugGameStart_InitBG(work);
    DebugGameStart_CreateWindows(work);
    return TRUE;
}

static BOOL DebugGameStart_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    DebugGameStartWork *work = data;

    DebugGameStart_FreeWindows(work);
    GFL_FontFree(work->font);
    BmpWindow_FreeAllocator();
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemFree();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_DEBUG_GENDER_SELECT);
    return TRUE;
}

// The debug picker results are distinct from its zero-based cursor and touch rows.
enum {
    DEBUG_MENU_NONE = 0,
    DEBUG_MENU_FIRST,
    DEBUG_MENU_SECOND,
};

// Answers come as 1 for the first option and 2 for the second
static BOOL DebugGameStart_Main(GameProc *proc, u32 *state, void *param, void *data) {
    GameStartWork *gameStart = param;
    DebugGameStartWork *work = data;
    u32 answer;

    switch (work->question) {
    case DEBUG_QUESTION_TEXT:
        answer = DebugGameStart_UpdateMenu(work);
        if (answer == DEBUG_MENU_NONE) {
            break;
        }
        if (answer == DEBUG_MENU_FIRST) {
            Config_SetKanji(gameStart->config, 0);
        } else {
            Config_SetKanji(gameStart->config, 1);
        }
        DebugGameStart_FreeWindows(work);
        work->question = DEBUG_QUESTION_GENDER;
        DebugGameStart_CreateWindows(work);
        break;
    case DEBUG_QUESTION_GENDER:
        answer = DebugGameStart_UpdateMenu(work);
        if (answer == DEBUG_MENU_NONE) {
            break;
        }
        if (answer == DEBUG_MENU_FIRST) {
            setTrainerGender(gameStart->playerInfo, GENDER_MALE);
        } else {
            setTrainerGender(gameStart->playerInfo, GENDER_FEMALE);
        }
        DebugGameStart_FreeWindows(work);
        work->question = DEBUG_QUESTION_CGEAR;
        DebugGameStart_CreateWindows(work);
        break;
    case DEBUG_QUESTION_CGEAR:
        answer = DebugGameStart_UpdateMenu(work);
        if (answer == DEBUG_MENU_NONE) {
            break;
        }
        if (answer == DEBUG_MENU_FIRST) {
            Config_SetCGearOn(gameStart->config, TRUE);
        } else {
            Config_SetCGearOn(gameStart->config, FALSE);
        }
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 12, 1,
                    HEAPID_DEBUG_GENDER_SELECT);
        work->question = DEBUG_QUESTION_END;
        break;
    case DEBUG_QUESTION_END:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    }
    DebugGameStart_CycleCursorColor(work);
    return FALSE;
}

static void DebugGameStart_InitBG(DebugGameStartWork *work) {
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_BGSystemSetVRAMBanks(&sDebugVRAMConfig);
    GFL_BGSystemCreate(HEAPID_DEBUG_GENDER_SELECT);
    GFL_BGSystemSetLCDConfig(&sDebugLCDConfig);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    DebugGameStart_CreateBG(&sDebugBG3Setup, 3);
    DebugGameStart_CreateBG(&sDebugBG1Setup, 1);
    DebugGameStart_CreateBG(&sDebugBG5Setup, 5);
    BmpWindow_InitAllocator(HEAPID_DEBUG_GENDER_SELECT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0, 0x20, HEAPID_DEBUG_GENDER_SELECT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0, 0x20, HEAPID_DEBUG_GENDER_SELECT);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, HEAPID_DEBUG_GENDER_SELECT);
    LoadSystemMessageBox(1, 1, 3, 0, HEAPID_DEBUG_GENDER_SELECT);
    LoadSystemMessageBox(1, 31, 4, 0, HEAPID_DEBUG_GENDER_SELECT);
    LoadSystemMessageBox(5, 1, 1, 0, HEAPID_DEBUG_GENDER_SELECT);
    *(vu16 *)HW_BG_PLTT = GX_RGB(12, 12, 31);
    *(vu16 *)HW_DB_BG_PLTT = GX_RGB(12, 12, 31);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
}

static void DebugGameStart_CreateBG(const BGSetup *setup, u8 bg) {
    GFL_BGSystemCreateBG(bg, setup, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

// The question on the sub screen, and the two answers on the main screen. The messages are those of system message
// file 363: the questions from 0, and their answers from 5, two to a question
static void DebugGameStart_CreateWindows(DebugGameStartWork *work) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_GAME_START_DEBUG, HEAPID_DEBUG_GENDER_SELECT);
    StringBuf *stringBuffer;
    u8 i;

    work->cursor = 0;
    work->questionWindow = BmpWindow_CreateDynamic(5, 1, 19, 29, 4, 0, 1);
    BmpWindow_FlushMap(work->questionWindow);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->questionWindow), 15);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, work->question);
    BmpWindow_DrawFrame(work->questionWindow, WINDOW_FRAME_TRANSFER_NOW, 1, 1);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->questionWindow), 2, 2, stringBuffer, work->font);
    GFL_StringBufFree(stringBuffer);
    BmpWindow_FlushChar(work->questionWindow);
    for (i = 0; i < 2; i++) {
        work->answerWindows[i] = BmpWindow_CreateDynamic(1, 6, 12 + i * 4, 20, 2, 0, 1);
        BmpWindow_FlushMap(work->answerWindows[i]);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->answerWindows[i]), 15);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, 5 + i + work->question * 2);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->answerWindows[i]), 2, 2, stringBuffer, work->font);
        GFL_StringBufFree(stringBuffer);
        BmpWindow_FlushChar(work->answerWindows[i]);
    }
    GFL_MessageDataFree(messageData);
    DebugGameStart_DrawCursor(work);
}

static void DebugGameStart_FreeWindows(DebugGameStartWork *work) {
    u8 i;

    BmpWindow_Free(work->questionWindow);
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(work->answerWindows[i]);
    }
}

// The chosen answer gets a frame in palette 3, whose color cycles, and the other in palette 4
static void DebugGameStart_DrawCursor(DebugGameStartWork *work) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (i == work->cursor) {
            BmpWindow_DrawFrame(work->answerWindows[i], WINDOW_FRAME_TRANSFER_NOW, 1, 3);
        } else {
            BmpWindow_DrawFrame(work->answerWindows[i], WINDOW_FRAME_TRANSFER_NOW, 31, 4);
        }
    }
}

// Returns 1 or 2 for the answer that A or a touch chose, or 0
static u32 DebugGameStart_UpdateMenu(DebugGameStartWork *work) {
    u32 answer;
    s32 touched;

    if ((GCTX_HIDGetPressedKeys() & PAD_KEY_UP) || (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN)) {
        work->cursor = work->cursor == 0 ? 1 : 0;
        DebugGameStart_DrawCursor(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        answer = DEBUG_MENU_FIRST;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (work->cursor != 0) {
            answer = DEBUG_MENU_SECOND;
        }
        return answer;
    }
    {
        TouchRectTable table = sDebugTouchRects;

        touched = GFL_HIDGetTouchPressedRect(table.rects);
    }
    if (touched != TOUCH_RECT_NONE) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (touched == 0) {
            return DEBUG_MENU_FIRST;
        }
        return DEBUG_MENU_SECOND;
    }
    return DEBUG_MENU_NONE;
}

// Cycles the chosen answer's frame color, through palette 3 of the main screen
static void DebugGameStart_CycleCursorColor(DebugGameStartWork *work) {
    fx16 t;
    u8 r;
    u8 g;
    u8 b;

    if (work->cursorColorAngle + 0x400 >= 0x10000) {
        work->cursorColorAngle = work->cursorColorAngle + 0x400 - 0x10000;
    } else {
        work->cursorColorAngle += 0x400;
    }
    t = (FX_CosIdx(work->cursorColorAngle) + FX16_ONE) / 2;
    b = 29 + ((-8 * t) >> FX32_SHIFT);
    r = 25 + ((-20 * t) >> FX32_SHIFT);
    g = 30 + ((-15 * t) >> FX32_SHIFT);
    work->cursorColor = GX_RGB(r, g, b);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 3 * 0x20 + 6 * 2, &work->cursorColor,
                                       sizeof(GXRgb));
}
