#include "types.h"
#include "dsprot/dsprot.h"
#include "entralink/entralink_intrude_work.h"
#include "field/event/event_game_clear.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_irc_wireless.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_playtime_control.h"
#include "system/game/game_system.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/interactive_sound/interactive_sound_system.h"
#include "system/sound/sound_field_sound.h"
#include "system/system_aeabi.h"
#include "system/system_link_festival.h"
#include "system/zone/zone_data.h"

// The game system: the process that runs the game from the title screen's choice on, and the accessors of what it
// owns. The file's name is a guess, from the GameSystem and GSYS names: the ROM has no string for it. The functions'
// names are swan's

static void *GameSystem_DSProtTamper1(void *arg0, void *arg1);
static void *GameSystem_DSProtNop1(void *arg0, void *arg1);
static void *GameSystem_DSProtTamper2(void *arg0, void *arg1);
static void *GameSystem_DSProtNop2(void *arg0, void *arg1);
static BOOL GameSystem_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSystem_MainLoop(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSystem_End(GameProc *proc, u32 *state, void *param, void *work);
static u32 GameSystem_GetWorkSize(void);
static void GSYS_Create(GameSystem *gsys, HeapID heapId, GameSystemProcData *procData);
static void GSYS_Free(GameSystem *gsys);
static void SetupGameSystem(GameSystem *gsys, HeapID heapId, GameSystemProcData *procData);
static BOOL GSYS_Update(GameSystem *gsys);
static void GSYS_UpdateGameCommBoot(GameSystem *gsys);
static void GSYS_Terminate(GameSystem *gsys);
static void GSYS_UpdateEventRunningFlag(GameSystem *gsys);
static BOOL GSYS_CanBootGameComm(GameSystem *gsys);
static void GSYS_UICallback(void *work);
static void GSYS_SetupUICallback(GameSystem *gsys);
static void GSYS_ClearUICallback(GameSystem *gsys);
static BOOL GSYS_SleepCheckCallback(void *work);
static void GSYS_SetupSleepCheckCallback(GameSystem *gsys);
static void GSYS_ClearSleepCheckCallback(GameSystem *gsys);

u32 g_AntiPiracyTaskCount;
GameSystem *g_GameSystem;
GameSystemProcData g_GameSystemProcData;

const GameProcFunctions GAMESYSTEM_PROC_FUNCTIONS = {
    GameSystem_Init,
    GameSystem_MainLoop,
    GameSystem_End,
};

void get_mt(TCB *tcb, void *data) {
    GFL_RandomMT();
    GFL_RandomMT();
}

// What a failed anti-piracy check does: each one makes the random numbers of every frame after it skip two more
static void *GameSystem_DSProtTamper1(void *arg0, void *arg1) {
    u32 *seed = arg0;

    GFL_VBlankTCBAdd(get_mt, NULL, 0x7f);
    g_AntiPiracyTaskCount++;
    *seed += 0x47;
    return seed;
}

static void *GameSystem_DSProtNop1(void *arg0, void *arg1) {
    GFL_HeapCreateChild(HEAPID_DEVICE_ALLOC, HEAPID_GAME_SYSTEM_SMALL, 0x1400);
    GameSystem_GetWorkSize();
    GFL_HeapDelete(HEAPID_GAME_SYSTEM_SMALL);
    return arg1;
}

static void *GameSystem_DSProtTamper2(void *arg0, void *arg1) {
    u32 *seed = arg0;

    *seed += 0x191;
    return seed;
}

static void *GameSystem_DSProtNop2(void *arg0, void *arg1) {
    return arg0;
}

static BOOL GameSystem_Init(GameProc *proc, u32 *state, void *param, void *work) {
    GameSystem *gsys;
    u32 size = GameSystem_GetWorkSize();
    u32 seed;
    u8 flag = 0;
    s32 i;
    s32 badges;

    seed = 0xc35ffb;
    GFL_OvlLoad(OVERLAY_DSPROT);
    DSProt_Init();
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_SYSTEM, 0xc000);
    {
        u32 index = OS_GetVBlankCount() & 1;

        DSProt_NopIndex = index;
        DSProt_Callbacks[index] = GameSystem_DSProtNop1;
        DSProt_Callbacks[index ^ 1] = GameSystem_DSProtTamper1;
    }
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_EVENT, 0x10000);
    {
        u32 shift;
        u32 checksum;
        const u32 *code = (const u32 *)DSProt_CallRunChecks2;

        for (shift = 0x25, checksum = 0; shift != 0; shift--) {
            checksum ^= (*code >> shift) | (*code << (32 - shift));
            code++;
        }
        if (checksum == DSPROT_CHECKSUM) {
            DSProt_CallRunChecks2(&seed, &flag);
        } else {
            DSProt_Callbacks[DSProt_NopIndex ^ 1](&seed, &flag);
        }
    }
    {
        u32 index = OS_GetVBlankCount() & 1;

        DSProt_NopIndex = index;
        DSProt_Callbacks[index] = GameSystem_DSProtNop2;
        DSProt_Callbacks[index ^ 1] = GameSystem_DSProtTamper2;
    }
    GFL_HeapCreateChild(HEAPID_DEVICE_ALLOC, HEAPID_GAME_SYSTEM_SMALL, 0x1400);
    {
        u32 shift;
        u32 checksum;
        const u32 *code = (const u32 *)DSProt_CallRunChecks1;

        for (shift = 0x25, checksum = 0; shift != 0; shift--) {
            checksum ^= (*code >> shift) | (*code << (32 - shift));
            code++;
        }
        if (checksum == DSPROT_CHECKSUM) {
            DSProt_CallRunChecks1(&seed, &size);
        } else {
            DSProt_Callbacks[DSProt_NopIndex ^ 1](&seed, &size);
        }
    }
    GFL_OvlUnload(OVERLAY_DSPROT);

    gsys = GFL_ProcInitSubsystem(proc, size, HEAPID_GAME_SYSTEM);
    MI_CpuFill8(gsys, 0, size);
    g_GameSystem = gsys;
    SetupGameSystem(gsys, HEAPID_GAME_SYSTEM, param);
    GSYS_SetNowEvent(gsys, CallCreateGameEntryPointEvent(gsys, param));

    if (seed % 0x12af != 0) {
        badges = getBadgeCount(getTrainerCardDataBlkAddress(GSYS_GetGameData(gsys)));
        for (i = 0; i < badges; i++) {
            GameSystem_DSProtTamper1(&seed, &flag);
        }
    }
    return TRUE;
}

static BOOL GameSystem_MainLoop(GameProc *proc, u32 *state, void *param, void *work) {
    if (GSYS_Update(work)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL GameSystem_End(GameProc *proc, u32 *state, void *param, void *work) {
    GSYS_Terminate(work);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_SYSTEM);
    GFL_HeapDelete(HEAPID_GAME_EVENT);
    GFL_HeapDelete(HEAPID_GAME_SYSTEM_SMALL);
    OS_ResetSystem(0);
    return TRUE;
}

GameSystemProcData *GameSystem_CreateProcData(GameEntryPoint entryPoint, u16 zoneId, VecFx32 *spawnPosition,
                                              s16 rotation) {
    MI_CpuFill8(&g_GameSystemProcData, 0, sizeof(g_GameSystemProcData));
    g_GameSystemProcData.entryPoint = entryPoint;
    g_GameSystemProcData.zoneId = zoneId;
    g_GameSystemProcData.spawnPosition = *spawnPosition;
    g_GameSystemProcData.rotation = rotation;
    return &g_GameSystemProcData;
}

static u32 GameSystem_GetWorkSize(void) {
    return sizeof(GameSystem);
}

static void GSYS_Create(GameSystem *gsys, HeapID heapId, GameSystemProcData *procData) {
    gsys->heapId = heapId;
    gsys->procData = procData;
    gsys->procManager = CreateGameProcManager(gsys->heapId);
    gsys->procManagerState = 0;
    gsys->eventProvider = NULL;
    gsys->eventProviderData = NULL;
    gsys->event = NULL;
    gsys->gameData = GameData_Create(gsys->heapId);
    gsys->field = NULL;
    gsys->comm = GameCommSystem_Create(gsys->heapId, gsys->gameData);
    gsys->padding28 = 0;
    gsys->interactiveSound = InteractiveSound_Create(gsys->gameData, heapId);
    gsys->festival = CreateLinkFestival(heapId, gsys);
    gsys->gameCommPaused = 0;
    gsys->lowBatteryCGearOff = FALSE;
    GSYS_SetupUICallback(gsys);
    GSYS_SetupSleepCheckCallback(gsys);
    InitZoneDataSystem(heapId);
}

static void GSYS_Free(GameSystem *gsys) {
    GSYS_ClearSleepCheckCallback(gsys);
    GSYS_ClearUICallback(gsys);
    FreeLinkFestival(gsys->festival);
    InteractiveSound_Free(gsys->interactiveSound);
    GameData_Free(gsys->gameData);
    FreeGameComm(gsys->comm);
    FreeZoneDataSystem();
}

static void SetupGameSystem(GameSystem *gsys, HeapID heapId, GameSystemProcData *procData) {
    GSYS_Create(gsys, heapId, procData);
    GameBeaconSystem_SetGameSystem(gsys);
    GameBeaconSystem_SetGameData(gsys->gameData);
    GameSystemTimer_Disable();
}

// Runs a frame of the game. Whether it is over: no process and no event is left
static BOOL GSYS_Update(GameSystem *gsys) {
    GSYS_UpdateEventRunningFlag(gsys);
    if (GameData_Is30FPSMode(gsys->gameData)) {
        GCTX_HIDSetUpdateRate(30);
    }
    if (!GameData_Is30FPSSkipFrame(gsys->gameData)) {
        GSYS_FeedEventsFromProvider(gsys, gsys->eventProvider, gsys->eventProviderData);
        GSYS_UpdateGameCommBoot(gsys);
        GSYS_UpdateEvents(gsys);
        GameCommSystem_Main(gsys->comm);
    }
    gsys->procManagerState = GFL_ProcManagerUpdate(gsys->procManager);
    FieldSound_Update(GameData_GetFieldSoundSystem(gsys->gameData));
    InteractiveSound_Update(gsys->interactiveSound);
    GameSystemTimer_Update(gsys->gameData);
    LinkFestival_Update(gsys->festival);
    if (GameData_Is30FPSMode(gsys->gameData)) {
        GCTX_HIDSetUpdateRate(60);
    }
    if (gsys->procManagerState == 2 || gsys->procManagerState == 0) {
        GFL_NetErrorShow(0);
    }
    if (gsys->procManagerState == 0 && gsys->event == NULL) {
        return TRUE;
    }
    return FALSE;
}

// Starts the field's communication once the map is up and no event runs
static void GSYS_UpdateGameCommBoot(GameSystem *gsys) {
    if (!GSYS_GetEventRunningFlag(gsys) && GSYS_CheckField(gsys) == TRUE &&
        Field_CheckMapLoadFinished(GSYS_GetField(gsys)) == TRUE) {
        GSYS_TryBootGameComm(gsys);
    }
}

static void GSYS_Terminate(GameSystem *gsys) {
    FreeGameProcManager(gsys->procManager);
    GSYS_Free(gsys);
}

void GSYS_SetEventProvider(GameSystem *gsys, GameEventProvider provider, void *data) {
    gsys->eventProvider = provider;
    gsys->eventProviderData = data;
}

static void GSYS_UpdateEventRunningFlag(GameSystem *gsys) {
    gsys->eventRunning = GSYS_CheckNowEvent(gsys);
}

void GSYS_QueueProc(GameSystem *gsys, s32 overlayId, const GameProcFunctions *functions, void *param) {
    QueueGameProc(gsys->procManager, overlayId, functions, param);
}

void GSYS_StartFieldMapProc(GameSystem *gsys) {
    GSYS_QueueProc(gsys, OVERLAY_ID(36), &FIELD_MAP_PROC_FUNCS, gsys);
}

BOOL GSYS_GetEventRunningFlag(GameSystem *gsys) {
    if (GSYS_CheckNowEvent(gsys)) {
        return TRUE;
    }
    return gsys->eventRunning;
}

BOOL GSYS_GetProcManagerState(GameSystem *gsys) {
    return gsys->procManagerState;
}

GameData *GSYS_GetGameData(GameSystem *gsys) {
    return gsys->gameData;
}

PlayerState *GSYS_GetPlayerState(GameSystem *gsys) {
    return GameData_GetPlayerState(gsys->gameData);
}

GameEvent *GSYS_GetNowEvent(GameSystem *gsys) {
    return gsys->event;
}

void GSYS_SetNowEvent(GameSystem *gsys, GameEvent *event) {
    gsys->event = event;
}

Field *GSYS_GetField(GameSystem *gsys) {
    return gsys->field;
}

void GSYS_SetField(GameSystem *gsys, Field *field) {
    gsys->field = field;
}

BOOL GSYS_CheckField(GameSystem *gsys) {
    if (gsys->field != NULL) {
        return TRUE;
    }
    return FALSE;
}

LinkFestival *GSYS_GetLinkFestival(GameSystem *gsys) {
    return gsys->festival;
}

void GSYS_SetNetErrorPending(GameSystem *gsys, u32 pending) {
    gsys->netErrorPending = pending;
}

u8 GSYS_IsNetErrorPending(GameSystem *gsys) {
    return gsys->netErrorPending;
}

INTERACTIVE_SOUND *GameSystem_GetInteractiveSound(GameSystem *gsys) {
    return gsys->interactiveSound;
}

GameCommSystem *GSYS_GetGameCommSystem(GameSystem *gsys) {
    return gsys->comm;
}

void GSYS_SetGameCommPaused(GameSystem *gsys, u32 value) {
    gsys->gameCommPaused = value;
}

u8 GSYS_IsGameCommPaused(GameSystem *gsys) {
    return gsys->gameCommPaused;
}

u32 GSYS_IsCGearOn(GameSystem *gsys) {
    return GameData_IsCGearOn(gsys->gameData);
}

void GSYS_SetCGearOn(GameSystem *gsys, u32 value) {
    GameData_SetCGearOn(gsys->gameData, value);
}

static BOOL GSYS_CanBootGameComm(GameSystem *gsys) {
    GameCommSystem *comm = GSYS_GetGameCommSystem(gsys);
    u16 zoneId = PlayerState_GetZoneID(GSYS_GetPlayerState(gsys));

    if (gsys->gameCommPaused == 0 && !IsZoneGameCommDisabled(zoneId) && !GFL_NetErrorCheck() &&
        GSYS_IsCGearOn(gsys) == TRUE && Intrude_CanBootGameComm(gsys) == TRUE &&
        !(GCTX_HIDIsLidClosed() == TRUE && GetIsShouldUICallback() == TRUE) &&
        CGearSettings_IsOn(CGearSettings_GetFromGameData(gsys->gameData))) {
        return TRUE;
    }
    return FALSE;
}

BOOL GSYS_TryBootGameComm(GameSystem *gsys) {
    GameCommSystem *comm = GSYS_GetGameCommSystem(gsys);

    if (!GFL_NetIsInitialized() && !GameCommSystem_BootCheck(comm) && GSYS_CanBootGameComm(gsys) == TRUE) {
        GameCommSystem_Boot(comm, GAME_COMM_NO_BEACON_SEARCH, gsys);
        return TRUE;
    }
    return FALSE;
}

BOOL GSYS_IsLowBatteryCGearOff(GameSystem *gsys) {
    return gsys->lowBatteryCGearOff;
}

void GSYS_ClearLowBatteryCGearOff(GameSystem *gsys) {
    gsys->lowBatteryCGearOff = FALSE;
}

// The low battery callback: turns the C-Gear off and remembers that it did
static void GSYS_UICallback(void *work) {
    GameSystem *gsys = work;

    if (GSYS_IsCGearOn(gsys)) {
        GSYS_SetCGearOn(gsys, FALSE);
        GameData_SetCGearPowerRequest(GSYS_GetGameData(gsys), 0);
        gsys->lowBatteryCGearOff = TRUE;
    }
}

static void GSYS_SetupUICallback(GameSystem *gsys) {
    SetUICallbackStatic(GSYS_UICallback, gsys);
}

static void GSYS_ClearUICallback(GameSystem *gsys) {
    SetUICallbackStatic(NULL, NULL);
}

// The sleep check: whether closing the lid must not put the console to sleep
static BOOL GSYS_SleepCheckCallback(void *work) {
    GameSystem *gsys = work;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        return TRUE;
    }
    if (NetIw_IsRunning()) {
        return TRUE;
    }
    if (GetIsShouldUICallback()) {
        return FALSE;
    }
    if (GSYS_IsCGearOn(gsys)) {
        return TRUE;
    }
    return FALSE;
}

static void GSYS_SetupSleepCheckCallback(GameSystem *gsys) {
    GCTX_HIDSetSleepCheckCallback(GSYS_SleepCheckCallback, gsys);
}

static void GSYS_ClearSleepCheckCallback(GameSystem *gsys) {
    GCTX_HIDSetSleepCheckCallback(NULL, NULL);
}
