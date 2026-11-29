#include "types.h"
#include "battle/battle_result.h"
#include "constants/obj_codes.h"
#include "constants/trainers.h"
#include "constants/version.h"
#include "field/actor/actor.h"
#include "field/event/event_battle_lose.h"
#include "field/event/event_one_time_gifts.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_game_state.h"
#include "field/script/script_trainer_script.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/save/save_backup_system.h"
#include "nitro/fx.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_config.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/net/net_union_view.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_hall_of_fame.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_data.h"

BOOL ScriptCommand_GameState_GameGetVersion(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
#if defined(BLACK2)
    *value = VERSION_BLACK2;
#else
    *value = VERSION_WHITE2;
#endif
    return FALSE;
}

BOOL ScriptCommand_GameState_ConfigToggleKanji(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    SaveControl *save;
    Config *trainerData;
    u32 mode;

    gameData = FieldScriptEnv_GetGameData(env);
    save = GameData_GetSaveControl(gameData);
    trainerData = (Config *)getTrainerDataBlkAddress(save);
    mode = Config_GetKanji(trainerData);
    if (mode == 0) {
        mode = 1;
    } else if (mode == 1) {
        mode = 0;
    }
    Config_SetKanji(trainerData, mode);
    return FALSE;
}

BOOL ScriptCommand_GameState_ConfigGetKanji(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    SaveControl *save;
    Config *trainerData;
    u16 *value;

    gameData = FieldScriptEnv_GetGameData(env);
    save = GameData_GetSaveControl(gameData);
    trainerData = (Config *)getTrainerDataBlkAddress(save);
    value = ScriptReadVar(vm, env);
    *value = Config_GetKanji(trainerData);
    return FALSE;
}

BOOL ScriptCommand_GameState_Random(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 range = ScriptReadAny(vm, env);
    *value = GFL_RandomLC(range);
    return FALSE;
}

BOOL ScriptCommand_GameState_RTGetTextFile(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    *value = GetFieldScriptMessageFileNumber(env);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerCardGetStars(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    u16 *value;

    gameData = FieldScriptEnv_GetGameData(env);
    value = ScriptReadVar(vm, env);
    *value = TrainerCard_CountStars(gameData);
    return FALSE;
}

BOOL ScriptCommand_GameState_RTCGetDayPart(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 *value = ScriptReadVar(vm, env);
    *value = GameData_GetDayPeriod(gameData);
    return FALSE;
}

BOOL ScriptCommand_GameState_RTCGetWeekDay(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 *value = ScriptReadVar(vm, env);
    *value = getCurrentDayOfWeek(gameData);
    return FALSE;
}

BOOL ScriptCommand_GameState_RTCGetDate(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 *month = ScriptReadVar(vm, env);
    u16 *day = ScriptReadVar(vm, env);
    *month = GameData_GetMonth(gameData);
    *day = GameData_GetDay(gameData);
    return FALSE;
}

BOOL ScriptCommand_GameState_RTCGetTime(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 *hour = ScriptReadVar(vm, env);
    u16 *minute = ScriptReadVar(vm, env);
    *hour = getCurrentHour(gameData);
    *minute = getCurrentMinute(gameData);
    return FALSE;
}

BOOL ScriptCommand_GameState_RTCGetSeason(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    *value = GameData_GetSeason(gameData);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerCardGetBirthDate(VM *vm, FieldScriptEnv *env) {
    u16 *month;
    u16 *day;
    OSOwnerInfoEx info;

    month = ScriptReadVar(vm, env);
    day = ScriptReadVar(vm, env);
    OS_GetOwnerInfoEx(&info);
    *month = info.birthday.month;
    *day = info.birthday.day;
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerCardGetSex(VM *vm, FieldScriptEnv *env) {
    u16 *value;
    GameData *gameData;
    PlayerState *state;

    value = ScriptReadVar(vm, env);
    gameData = FieldScriptEnv_GetGameData(env);
    state = GameData_GetPlayerState(gameData);
    *value = getTrainerGender(&state->playerInfo);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerCardHasBadge(VM *vm, FieldScriptEnv *env) {
    u16 *value;
    u16 badgeId;
    GameData *gameData;
    TrainerCardSave *card;

    value = ScriptReadVar(vm, env);
    badgeId = ScriptReadAny(vm, env);
    gameData = FieldScriptEnv_GetGameData(env);
    card = getTrainerCardDataBlkAddress(gameData);
    *value = isBadgeObtained(card, badgeId);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerCardAddBadge(VM *vm, FieldScriptEnv *env) {
    u16 badgeId;
    GameData *gameData;
    TrainerCardSave *card;
    RTCDate date;
    void *timeSig;

    badgeId = ScriptReadAny(vm, env);
    gameData = FieldScriptEnv_GetGameData(env);
    card = getTrainerCardDataBlkAddress(gameData);
    addBadge(card, badgeId);
    RTC_GetCachedDate(&date);
    timeSig = getTimeSigSaveBlock(gameData);
    setBadgeGetSecondsTime(timeSig, badgeId, date.year, date.month, date.day);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerCardGetBadgeCount(VM *vm, FieldScriptEnv *env) {
    u16 *value;
    GameData *gameData;
    TrainerCardSave *card;

    value = ScriptReadVar(vm, env);
    gameData = FieldScriptEnv_GetGameData(env);
    card = getTrainerCardDataBlkAddress(gameData);
    *value = getBadgeCount(card);
    return FALSE;
}

BOOL ScriptCommand_GameState_SaveDataGetStatus(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(FieldScriptEnv_GetGameData(env));
    u16 *present = ScriptReadVar(vm, env);
    u16 *status = ScriptReadVar(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    u32 total = 0;
    u32 changed = 0;

    *present = SaveControl_IsDataAlreadyPresent(save);
    *status = SaveControl_GetStatus(save);
    SaveControl_GetChangedSize(save, &changed, &total);
    if (changed * 3 < total) {
        *result = 0;
    } else {
        *result = 1;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_RTGetZoneID(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    *value = GetScriptEnvZoneID(env);
    return FALSE;
}

BOOL ScriptCommand_GameState_FieldSetTeleportZone(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 zone = ScriptReadAny(vm, env);
    if (RangeCheckTeleportZone(zone) == TRUE) {
        SetCurrentTeleportOrDeathZone(gameData, zone);
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_FieldSetNextZoneHere(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    PlayerState *playerState = GameData_GetPlayerState(gameData);
    VecFx32 *pos = PlayerState_GetWPosition(playerState);
    u16 zone = PlayerState_GetZoneID(playerState);
    u16 direction = PlayerState_CalculationDirection(playerState);
    ZoneSpawnInfo spawn;

    CreateZoneChangeData(&spawn, zone, direction, pos->x, pos->y, pos->z);
    GameData_SetNextZone(gameData, &spawn);
    return FALSE;
}

BOOL ScriptCommand_GameState_FieldSetNextZone(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 zone = ScriptReadAny(vm, env);
    u16 direction = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    ZoneSpawnInfo spawn;

    CreateZoneChangeData(&spawn, zone, (s16)direction, x << 16, y << 16, z << 16);
    GameData_SetNextZone(gameData, &spawn);
    return FALSE;
}

BOOL ScriptCommand_GameState_MapReplaceSetEvent(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 uid = ScriptReadAny(vm, env);
    u16 set = ScriptReadAny(vm, env);
    u16 reload = ScriptReadAny(vm, env);

    GameData_SetEventMapReplace(gameData, uid, set);
    if (reload != 0) {
        MapMatrix *matrix = GetMapMatrixSystem(gameData);
        PlayerState *playerState = GameData_GetPlayerState(gameData);
        u16 zoneId = PlayerState_GetZoneID(playerState);
        u16 matrixId = GetZoneMatrixId(zoneId);
        HeapID heapId = FieldScriptEnv_GetHeapID(env);

        MapMatrix_Load(matrix, matrixId, zoneId, heapId);
        MapMatrix_Patch(matrix, gsys, heapId);
    }

    return FALSE;
}

BOOL ScriptCommand_GameState_MapReplaceIsEventSet(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 uid = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    *result = GameData_IsMapReplaceEventSet(gameData, uid);
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexRegist(VM *vm, FieldScriptEnv *env) {
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u16 kind = ScriptReadAny(vm, env);
    u16 species = ScriptReadAny(vm, env);
    PartyPkm *pkm = PokemonParty_NewTempPkm(species, 1, 0xffffffff00000000ULL, heapId);

    switch (kind) {
    case POKEDEX_REGIST_SEEN:
        PokemonDex_RegistPkm(pokedex, pkm);
        break;
    case POKEDEX_REGIST_CAUGHT:
        break;
    }

    GFL_HeapFree(pkm);
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexIsRegist(VM *vm, FieldScriptEnv *env) {
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    u16 kind = ScriptReadAny(vm, env);
    u16 species = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    switch (kind) {
    case POKEDEX_REGIST_SEEN:
        *result = PokemonDex_IsSeen(pokedex, species);
        break;
    case POKEDEX_REGIST_CAUGHT:
        *result = PokemonDex_IsCaught(pokedex, species);
        break;
    default:
        *result = FALSE;
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexGetCount(VM *vm, FieldScriptEnv *env) {
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    u16 kind = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    switch (kind) {
    case POKEDEX_REGIST_SEEN:
        *result = PokemonDex_GetSeenNoNational(pokedex);
        break;
    case POKEDEX_REGIST_CAUGHT:
        *result = PokemonDex_GetCaughtNoNational(pokedex);
        break;
    default:
        *result = 0;
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexGiveNational(VM *vm, FieldScriptEnv *env) {
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    PokemonDex_EnableHabitatList(pokedex);
    PokemonDex_SetNationalObtained(pokedex);
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexHaveNational(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    *value = PokemonDex_IsNationalObtained(pokedex);
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexEnable(VM *vm, FieldScriptEnv *env) {
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    givePlayerPokedex(pokedex);
    return FALSE;
}

BOOL ScriptCommand_GameState_PokemonDexEnableHabitatList(VM *vm, FieldScriptEnv *env) {
    PokemonDexSave *pokedex = GameData_GetPokedex(FieldScriptEnv_GetGameData(env));
    PokemonDex_EnableHabitatList(pokedex);
    return FALSE;
}

// The system UI flags that ScriptCommand_GameState_SetSoftResetBlocked sets and clears
static const u32 sSystemUIFlags[1] = { 0x40 };

BOOL ScriptCommand_GameState_SetSoftResetBlocked(VM *vm, FieldScriptEnv *env) {
    u16 mode = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);

    switch (mode) {
    case SOFT_RESET_SET_BLOCKED:
        GCTX_HIDBlockSoftReset(sSystemUIFlags[index]);
        break;
    case SOFT_RESET_CLEAR_BLOCKED:
        GCTX_HIDUnblockSoftReset(sSystemUIFlags[index]);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_SetOneShotDRObtained(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    TrainerCardSave *card = getTrainerCardDataBlkAddress(gameData);

    setOneShotDRObtained(card, ScriptReadAny(vm, env), playerInfo);
    return FALSE;
}

BOOL ScriptCommand_GameState_IsOneShotDRObtained_02F2(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    TrainerCardSave *card = getTrainerCardDataBlkAddress(gameData);
    u16 flag = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    *result = isOneShotDRObtained(card, flag, playerInfo);
    return FALSE;
}

BOOL ScriptCommand_GameState_SaveDataCheckRequired(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    SaveControl *save = GameData_GetSaveControl(gameData);
    Config *config = (Config *)getTrainerDataBlkAddress(save);
    u16 *value = ScriptReadVar(vm, env);

    switch (Config_GetSaveBeforeIR(config)) {
    case FALSE:
        *value = FALSE;
        break;
    case TRUE:
        *value = TRUE;
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_GiveRunningShoes(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    EventWork_FlagSet(GameData_GetEventWork(gameData), 0x963);
    return FALSE;
}

BOOL ScriptCommand_GameState_BoxUnlockWallpapers(VM *vm, FieldScriptEnv *env) {
    u16 flags = ScriptReadAny(vm, env);
    BoxSaveAccessor *box = GameData_GetBoxSaveAccessor(FieldScriptEnv_GetGameData(env));

    if (flags == BOX_WALLPAPER_SET_1 || flags == BOX_WALLPAPER_SET_2) {
        BoxSaveAccessor_SetFlags(box, flags);
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_GetTrainerViewGroupAndMarkSeen(VM *vm, FieldScriptEnv *env) {
    u16 *flag = ScriptReadVar(vm, env);
    u16 *value = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    PlayerState *playerState = GameData_GetPlayerState(gameData);
    TimeSigSave *timeSig = getTimeSigBlkAddress(GameData_GetSaveControl(gameData));

    *value = UnionView_GetTrainerClass(PlayerInfo_GetUnionView(&playerState->playerInfo));
    *flag = TimeSigSave_IsUnionViewChanged(timeSig);
    TimeSigSave_SetUnionViewChanged(timeSig);
    return FALSE;
}

BOOL ScriptCommand_GameState_StartMenuIsItemUnlocked(VM *vm, FieldScriptEnv *env) {
    u16 item = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    *result =
        (TrainerGameInfo_GetStartMenuItemFlags(getTrainerCardDataBlkAddress(FieldScriptEnv_GetGameData(env)), item) & 1)
            ? TRUE
            : FALSE;
    return FALSE;
}

BOOL ScriptCommand_GameState_StartMenuUnlockItem(VM *vm, FieldScriptEnv *env) {
    u16 item = ScriptReadAny(vm, env);

    TrainerGameInfo_AddStartMenuItemFlags(getTrainerCardDataBlkAddress(FieldScriptEnv_GetGameData(env)), item, 1);
    return FALSE;
}

BOOL ScriptCommand_GameState_StartMenuIsItemSelected(VM *vm, FieldScriptEnv *env) {
    u16 item = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    if (TrainerGameInfo_GetStartMenuItemFlags(getTrainerCardDataBlkAddress(FieldScriptEnv_GetGameData(env)), item) ==
        3) {
        *result = TRUE;
    } else {
        *result = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_HOFCheckIntegrity(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    u16 *result = ScriptReadVar(vm, env);
    SaveControl *save;

    if (EventWork_FlagGet(eventWork, 0x960)) {
        save = GameData_GetSaveControl(gameData);
        switch (SaveControl_OpenExtraBlock(save, 8, HEAPID_GAME_EVENT)) {
        case SAVE_LOAD_RESULT_NONE:
            *result = HOF_INTEGRITY_NO_TEAMS;
            break;
        case SAVE_LOAD_RESULT_OK:
        case SAVE_LOAD_RESULT_OK_PARTIAL:
            if (HallOfFameSave_GetTeamCount(getAddressOfExtraSaveBlk(save, 8, 0)) == 0) {
                *result = HOF_INTEGRITY_NO_TEAMS;
            } else {
                *result = HOF_INTEGRITY_HAS_TEAMS;
            }
            break;
        default:
            *result = HOF_INTEGRITY_UNREADABLE;
            break;
        }
        freeIntermediateSaveExtraBlksAfterLoad(save, 8);
    } else {
        *result = 0;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_ObjInitPointGPosition(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);
    s16 x = ScriptReadAny(vm, env);
    s16 z = ScriptReadAny(vm, env);
    s16 y = ScriptReadAny(vm, env);

    SetBGEntityLocation(GameData_GetEventData(FieldScriptEnv_GetGameData(env)), index, x, z, y);
    return FALSE;
}

BOOL ScriptCommand_GameState_ObjInitWarpGPosition(VM *vm, FieldScriptEnv *env) {
    u16 warpId = ScriptReadAny(vm, env);
    s16 x = ScriptReadAny(vm, env);
    s16 y = ScriptReadAny(vm, env);
    s16 z = ScriptReadAny(vm, env);

    SetZoneWarpLocation(GameData_GetEventData(FieldScriptEnv_GetGameData(env)), warpId, x, y, z);
    return FALSE;
}

BOOL ScriptCommand_GameState_ObjInitNPCGPosition(VM *vm, FieldScriptEnv *env) {
    u16 npcId = ScriptReadAny(vm, env);
    u16 direction = ScriptReadAny(vm, env);
    s16 x = ScriptReadAny(vm, env);
    s16 y = ScriptReadAny(vm, env);
    s16 z = ScriptReadAny(vm, env);

    SetZoneNPCLocation(GameData_GetEventData(FieldScriptEnv_GetGameData(env)), npcId, direction, x, y << 16, z);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerFlagSet(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 trainerId = ScriptReadAny(vm, env);
    setTrainerBattleFlag(eventWork, trainerId);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerFlagReset(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 trainerId = ScriptReadAny(vm, env);
    clearTrainerBattleFlag(eventWork, trainerId);
    return FALSE;
}

BOOL ScriptCommand_GameState_TrainerFlagGet(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 trainerId = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    *result = TrainerFlagGet(eventWork, trainerId);
    return FALSE;
}

BOOL ScriptCommand_GameState_CallTrainerLose(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptWork_SetPostEvent(work, EventBattleLose_Create(gsys));
    VM_Halt(vm);
    return TRUE;
}

BOOL ScriptCommand_GameState_TrainerBattleIsVictory(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u32 battleResult = GameData_GetLastBattleResult(gameData);
    if (IsBattleResultDefeat(battleResult, 1) == TRUE) {
        *result = 0;
    } else {
        *result = 1;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_CallWildLose(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptWork_SetPostEvent(work, EventBattleLose_Create(gsys));
    VM_Halt(vm);
    return TRUE;
}

BOOL ScriptCommand_GameState_WildBattleIsVictory(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u32 battleResult = GameData_GetLastBattleResult(gameData);
    if (IsBattleResultDefeat(battleResult, 0) == TRUE) {
        *result = 0;
    } else {
        *result = 1;
    }
    return FALSE;
}

BOOL ScriptCommand_GameState_WildBattleGetResult(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u32 battleResult = GameData_GetLastBattleResult(gameData);
    u16 *result = ScriptReadVar(vm, env);
    *result = GetWildBattleResultByCombined(battleResult);
    return FALSE;
}

// A trainer for each season and the player's sex, by the season times 2 plus the sex as the scripts index them: its
// look and the trainer, which ScriptCommand_GameState_SeasonTrainerGetObjCode and _GetTrainerID give
static const u16 sSeasonTrainerObjCodes[8] = {
    OBJ_CODE_LASS,    OBJ_CODE_DANCER, OBJ_CODE_NURSERY_AIDE, OBJ_CODE_CLERK_M_67,
    OBJ_CODE_CLERK_F, OBJ_CODE_HIKER,  OBJ_CODE_303,          OBJ_CODE_GUITARIST,
};
static const u16 sSeasonTrainers[8] = {
    TRAINER_LASS_PERSEPHONE, TRAINER_DANCER_DIRK, TRAINER_NURSERY_AIDE_JUNE, TRAINER_CLERK_M_AUGUSTIN,
    TRAINER_CLERK_F_TRISHA,  TRAINER_HIKER_ANDY,  TRAINER_BEAUTY_DECEMBER,   TRAINER_GUITARIST_JANUARY,
};

BOOL ScriptCommand_GameState_SeasonTrainerGetObjCode(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);

    *ScriptReadVar(vm, env) = sSeasonTrainerObjCodes[index];
    return FALSE;
}

BOOL ScriptCommand_GameState_SeasonTrainerGetTrainerID(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);

    *ScriptReadVar(vm, env) = sSeasonTrainers[index];
    return FALSE;
}

BOOL ScriptCommand_GameState_FieldOpenRestoreLCD(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptWork_CallEvent(work, EventFieldOpenRestoreLCD_Create(gsys));
    return TRUE;
}
