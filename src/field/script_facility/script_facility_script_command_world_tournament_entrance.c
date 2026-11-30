#include "types.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_world_tournament.h"
#include "system/zone/zone_data.h"
#include "text/script/global_world_tournament.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_event_world_tournament.h"
#include "tournament/world_tournament/world_tournament_event_world_tournament_wifi.h"
#include "tournament/world_tournament/world_tournament_make_match.h"
#include "tournament/world_tournament/world_tournament_script_command_world_tournament.h"

// The commands of the Pokémon World Tournament's entrance (plugin 6) that overlay 55 doesn't have. The name is
// descriptive

static BSubwayScoreData *WorldTournamentEntrance_GetBSubwayScoreData(FieldScriptEnv *env) {
    return SaveControl_GetBlockPtr(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)),
                                   SAVE_BLOCK_BATTLE_SUBWAY_SCORE);
}

// Awards the Battle Points for winning the tournament, and sets a variable to them
BOOL ScriptCommand_WorldTournamentEntrance_AwardBattlePoints(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);
    u16 battlePoints = WorldTournamentMakeMatch_GetBattlePoints(sys);

    if (battlePoints != 0) {
        BSubwayScoreData_AddBattlePoints(WorldTournamentEntrance_GetBSubwayScoreData(env), battlePoints);
        RecordAdd(getTrainerCardInfoBlkAddress(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env))), 0x21,
                  battlePoints);
    }
    *var = battlePoints;
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_IsTournamentAvailable(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 tournament = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);

    if (WorldTournamentTournament_IsInCategory(tournament, WorldTournamentSystem_GetCategory(sys)) == TRUE &&
        WorldTournamentTournament_IsOpen(gameData, tournament) == TRUE) {
        *var = TRUE;
    } else {
        *var = FALSE;
    }
    return FALSE;
}

// Sets a variable to whether winning the current tournament would open a tournament
BOOL ScriptCommand_WorldTournamentEntrance_WouldOpenTournament(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 tournament = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentTournament_WouldOpen(gameData, WorldTournamentSystem_GetTournament(sys), tournament);
    return FALSE;
}

// Sets a variable to whether the player's party meets the tournament's regulation
BOOL ScriptCommand_WorldTournamentEntrance_CheckRegulation(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    Regulation *regulation = WorldTournamentSystem_GetRegulation(sys);

    *var = PokemonRegulation_CheckPartyCanEnter(
               regulation, WorldTournamentMakeMatch_GetParty(sys, FieldScriptEnv_GetGameData(env))) == 0
               ? TRUE
               : FALSE;
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_GetRegulationId(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetRegulationId(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_CheckEntryParties(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 *var = ScriptReadVar(vm, env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);

    *var = Regulation_CheckTeams(gsys, 1, WorldTournamentSystem_GetRegulation(sys), heapId);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_CallEntryPartySelect(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 *var = ScriptReadVar(vm, env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    GameEvent *event = Regulation_CreatePartyCheckTask(gsys, 1, WorldTournamentSystem_GetRegulation(sys), var, heapId);

    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

// Sets a variable to the message that says why the player can't enter: one for a downloaded tournament, else one by the
// regulation, or the one four messages on for the Type Expert Tournament
BOOL ScriptCommand_WorldTournamentEntrance_GetCantEnterMessage(VM *vm, FieldScriptEnv *env) {
    // Pairs of a regulation and its message
    static const u16 sRegulationMessages[] = {
        29, GlobalWorldTournament_Text_DontMeetConditionsCant,
        30, GlobalWorldTournament_Text_DontMeetConditionsCant_2,
        31, GlobalWorldTournament_Text_DontMeetConditionsCant_3,
        32, GlobalWorldTournament_Text_DontMeetConditionsCannot,
        33, GlobalWorldTournament_Text_DontMeetConditionsCant_4,
        34, GlobalWorldTournament_Text_DontMeetConditionsCant_5,
        35, GlobalWorldTournament_Text_DontMeetConditionsCannot_2,
        36, GlobalWorldTournament_Text_DontMeetConditionsCant_6,
        37, GlobalWorldTournament_Text_DontMeetConditionsCant,
    };
    u16 *var = ScriptReadVar(vm, env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u32 message = GlobalWorldTournament_Text_DontMeetConditionsCant;
    unsigned int i;

    if (WorldTournamentSystem_GetTournament(sys) == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED) {
        message = GlobalWorldTournament_Text_DontMeetConditionsCant_11;
    } else {
        u8 regulation = WorldTournamentSystem_GetRegulationId(sys);

        for (i = 0; i < NELEMS(sRegulationMessages); i += 2) {
            if (regulation == sRegulationMessages[i]) {
                message = sRegulationMessages[i + 1];
                break;
            }
        }
        if (WorldTournamentSystem_GetTournament(sys) == WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT) {
            message += 4;
        }
    }
    *var = message;
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_SetUseBattleBox(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u8 value;

    FieldScriptEnv_GetGameData(env);
    switch (ScriptReadAny(vm, env)) {
    case TEAM_SELECT_PARTY:
    case TEAM_SELECT_CANCEL:
    case TEAM_SELECT_NONE:
    default:
        value = FALSE;
        break;
    case TEAM_SELECT_BATTLE_BOX:
        value = TRUE;
        break;
    }
    WorldTournamentSystem_SetUseBattleBox(sys, value);
    return FALSE;
}

// Makes the rental party
BOOL ScriptCommand_WorldTournamentEntrance_MakeRentalParty(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(FieldScriptEnv_GetGameData(env));
    u16 placeName = ZoneData_GetPlaceNameID(GetScriptEnvZoneID(env));
    u16 value = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetRentalMode(sys, value);
    WorldTournamentParty_MakeRentalParty(sys, value, playerInfo, placeName);
    return FALSE;
}

// Sets three variables to the Trainers that the save's three entries name, for those whose rank is at least 3
BOOL ScriptCommand_WorldTournamentEntrance_GetSlotTrainerObjCodes(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSave *save = GameData_GetWorldTournamentSave(FieldScriptEnv_GetGameData(env));
    u16 *objCode1 = ScriptReadVar(vm, env);
    u16 *objCode2 = ScriptReadVar(vm, env);
    u16 *objCode3 = ScriptReadVar(vm, env);
    u16 index1 = WorldTournamentSave_GetSlot(save, 0);
    u16 index2 = WorldTournamentSave_GetSlot(save, 1);
    u16 index3 = WorldTournamentSave_GetSlot(save, 2);
    WorldTournamentTrainers *trainers = WorldTournamentTrainers_Load(FieldScriptEnv_GetHeapID(env));

    *objCode1 = 0;
    *objCode2 = 0;
    *objCode3 = 0;
    if (WorldTournamentTrainers_IsValid(trainers, index1) && WorldTournamentTrainers_GetRank(trainers, index1) >= 3) {
        *objCode1 = WorldTournamentTrainers_GetObjCode(trainers, index1);
    }
    if (WorldTournamentTrainers_IsValid(trainers, index2) && WorldTournamentTrainers_GetRank(trainers, index2) >= 3) {
        *objCode2 = WorldTournamentTrainers_GetObjCode(trainers, index2);
    }
    if (WorldTournamentTrainers_IsValid(trainers, index3) && WorldTournamentTrainers_GetRank(trainers, index3) >= 3) {
        *objCode3 = WorldTournamentTrainers_GetObjCode(trainers, index3);
    }
    WorldTournamentTrainers_Free(trainers);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_GetSlot(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSave *save = GameData_GetWorldTournamentSave(FieldScriptEnv_GetGameData(env));
    u16 index = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSave_GetSlot(save, index);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_CountDownloads(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentMakeMatch_CountDownloads(sys, gameData);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_SetDownloadSlot(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);

    WorldTournamentSystem_SetDownloadSlot(sys, ScriptReadAny(vm, env));
    if (WorldTournamentSystem_GetTournament(sys) == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED) {
        WorldTournamentMakeMatch_LoadDownload(sys, gameData);
    }
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_GetDownloadSlot(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetDownloadSlot(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentEntrance_CallPokemonSelect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = ScriptWork_GetGameSystem(work);
    u16 *var = ScriptReadVar(vm, env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);

    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWorldTournamentPokemonSelect_Create, sys));
    WorldTournamentSystem_SetResultVar(sys, var);
    return TRUE;
}

BOOL ScriptCommand_WorldTournamentEntrance_ShowDownloads(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 *yesVar = ScriptReadVar(vm, env);
    u16 *slotVar = ScriptReadVar(vm, env);
    WorldTournamentOv326Param2 *param = WorldTournamentSetup_CreateDownloadParam(heapId, gsys, 2, yesVar, slotVar);

    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWorldTournamentDownloadNet_Create, param));
    return TRUE;
}

BOOL ScriptCommand_WorldTournamentEntrance_ShowWinRecord(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WorldTournamentOv326Param *param;

    GSYS_GetField(gsys);
    param = WorldTournamentSetup_CreateWinRecordParam(heapId, gsys, ScriptReadVar(vm, env));
    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWorldTournamentWinRecord_Create, param));
    return TRUE;
}

// Downloads a tournament
BOOL ScriptCommand_WorldTournamentEntrance_Download(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work;

    FieldScriptEnv_GetHeapID(env);
    work = FieldScriptEnv_GetScriptWork(env);
    ScriptReadAny(vm, env);
    ScriptReadVar(vm, env);
    ScriptWork_CallEvent(work,
                         GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(5), EventWorldTournamentWifi_Create, NULL));
    return TRUE;
}
