#include "types.h"
#include "constants/types.h"
#include "field/script/script.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_world_tournament.h"
#include "system/ui/ui_word_set.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_event_world_tournament.h"
#include "tournament/world_tournament/world_tournament_make_match.h"
#include "tournament/world_tournament/world_tournament_script_command_world_tournament.h"

// The commands of the Pokémon World Tournament's script plugins (plugins 6 and 7), from 1000, that both plugins use

WbtSystem *WbtCmd_GetSystem(FieldScriptEnv *env) {
    return *GameData_GetWbtSystemPtr(FieldScriptEnv_GetGameData(env));
}

// Counts a win of the tournament in the save
static void WorldTournamentCommand_IncrementWinCount(WbtSystem *sys, FieldScriptEnv *env) {
    WbtSave *save = GameData_GetWbtSave(FieldScriptEnv_GetGameData(env));
    int record = WorldTournamentTournament_GetRecord(WbtSystem_GetTournament(sys), WorldTournamentSystem_GetType(sys));

    if (record < WBT_TOURNAMENT_COUNT) {
        WbtSave_IncrementCount(save, record);
    }
}

// The save's count of wins of the tournament, of all tournaments for 0, or of every type for the Type Expert
// Tournament with type 17. It stops at 9999
static u16 WorldTournamentCommand_CountWins(FieldScriptEnv *env, int tournament, u8 type) {
    u32 total = 0;
    WbtSave *save = GameData_GetWbtSave(FieldScriptEnv_GetGameData(env));
    u32 start;
    u32 end;
    u32 i;

    if (tournament == WORLD_TOURNAMENT_TOURNAMENT_NONE || tournament >= WORLD_TOURNAMENT_TOURNAMENT_MAX) {
        start = 0;
        end = WBT_TOURNAMENT_COUNT;
    } else if (tournament == WBT_TOURNAMENT_TYPE_EXPERT) {
        if (type == TYPE_NULL) {
            start = total;
            end = 17;
        } else {
            start = type;
            end = start + 1;
        }
    } else {
        start = WorldTournamentTournament_GetRecord(tournament, total);
        end = start + 1;
    }
    for (i = start; i < end; i++) {
        total += WbtSave_GetCount(save, i);
        if (total >= WBT_COUNT_MAX) {
            total = WBT_COUNT_MAX;
            break;
        }
    }
    return total;
}

static BOOL ScriptCommand_WorldTournament_Create(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    BOOL flag = EventWork_FlagGet(GameData_GetEventWork(gameData), 2441);
    WbtSystem **sys = GameData_GetWbtSystemPtr(gameData);

    *sys = WorldTournamentSystem_Create(HEAPID_GAMEEVENT, flag);
    WorldTournamentMakeMatch_LoadBattleBoxParty(*sys, gameData);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_Free(VM *vm, FieldScriptEnv *env) {
    WbtSystem **sys = GameData_GetWbtSystemPtr(FieldScriptEnv_GetGameData(env));

    WorldTournamentSystem_Free(*sys);
    *sys = NULL;
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_IsCreated(VM *vm, FieldScriptEnv *env) {
    WbtSystem **sys = GameData_GetWbtSystemPtr(FieldScriptEnv_GetGameData(env));
    u16 *var = ScriptReadVar(vm, env);

    *var = *sys != NULL ? TRUE : FALSE;
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetRound(VM *vm, FieldScriptEnv *env) {
    u16 round = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetRound(WbtCmd_GetSystem(env), round);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetRound(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WbtSystem_GetRound(WbtCmd_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_MakeMatch(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);

    WorldTournamentSystem_SetPickedParty(sys, gameData);
    WorldTournamentMakeMatch_Make(sys, gameData);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetStyle(VM *vm, FieldScriptEnv *env) {
    u16 style = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetStyle(WbtCmd_GetSystem(env), style);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetStyle(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetStyle(WbtCmd_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetTournament(VM *vm, FieldScriptEnv *env) {
    u16 tournament = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetTournament(WbtCmd_GetSystem(env), tournament);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetTournament(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WbtSystem_GetTournament(WbtCmd_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetType(VM *vm, FieldScriptEnv *env) {
    u16 value = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetType(WbtCmd_GetSystem(env), value);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetType(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetType(WbtCmd_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetCategory(VM *vm, FieldScriptEnv *env) {
    u16 value = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetCategory(WbtCmd_GetSystem(env), value);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetCategory(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WbtSystem_GetCategory(WbtCmd_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_RecordWin(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);

    WbtSystem_GetRound(sys);
    WorldTournamentCommand_IncrementWinCount(sys, env);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetWinCount(VM *vm, FieldScriptEnv *env) {
    u16 tournament = ScriptReadAny(vm, env);
    u16 type = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentCommand_CountWins(env, tournament, type);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetEntryCount(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WbtSystem_GetEntryCount(sys);
    return FALSE;
}

// Puts the tournament's name in a word of the script's WordSet
static BOOL ScriptCommand_WorldTournament_SetTournamentNameWord(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u8 index = VM_Read8(vm);
    u16 tournament = ScriptReadAny(vm, env);
    StrBuf *stringBuffer = ScriptWork_GetAltStrBuf(work);

    WorldTournamentSystem_LoadTournamentName(sys, tournament, stringBuffer);
    GFL_WordSetSetStrbuf(wordSet, index, stringBuffer, 2, 1, 2);
    return FALSE;
}

// Shows the tournament's Trainers
static BOOL ScriptCommand_WorldTournament_ShowTrainerList(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    HeapID heapId;
    WbtSystem *sys;
    WorldTournamentSetup *setup;

    ScriptReadAny(vm, env);
    work = FieldScriptEnv_GetScriptWork(env);
    gsys = ScriptWork_GetGameSystem(work);
    GSYS_GetField(gsys);
    heapId = FieldScriptEnv_GetHeapID(env);
    sys = WbtCmd_GetSystem(env);
    setup = WorldTournamentSetup_Create(heapId, gsys);
    WorldTournamentSetup_Load(gsys, sys, setup);
    ScriptWork_CallEvent(work,
                         GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWorldTournamentList_Create, setup));
    return TRUE;
}

const FieldScriptCommand WBT_SCRIPT_COMMANDS[] = {
    ScriptCommand_WorldTournament_Create,
    ScriptCommand_WorldTournament_Free,
    ScriptCommand_WorldTournament_IsCreated,
    ScriptCommand_WorldTournament_SetRound,
    ScriptCommand_WorldTournament_GetRound,
    ScriptCommand_WorldTournament_MakeMatch,
    Scrcmd_WbtEntrance_IsTournamentAvailable,
    Scrcmd_WbtEntrance_WouldOpenTournament,
    Scrcmd_WbtEntrance_CheckRegulation,
    ScriptCommand_WorldTournament_SetStyle,
    ScriptCommand_WorldTournament_GetStyle,
    ScriptCommand_WorldTournament_SetTournament,
    ScriptCommand_WorldTournament_GetTournament,
    ScriptCommand_WorldTournament_SetType,
    ScriptCommand_WorldTournament_GetType,
    ScriptCommand_WorldTournament_SetCategory,
    ScriptCommand_WorldTournament_GetCategory,
    ScriptCommand_WorldTournament_RecordWin,
    ScriptCommand_WorldTournament_GetWinCount,
    Scrcmd_WbtStadium_GetRoundRemaining,
    Scrcmd_WbtEntrance_AwardBattlePoints,
    NULL,
    Scrcmd_WbtEntrance_GetSlot,
    Scrcmd_WbtEntrance_GetSlotTrainerObjCodes,
    ScriptCommand_WorldTournament_GetEntryCount,
    Scrcmd_WbtEntrance_CountDownloads,
    Scrcmd_WbtEntrance_SetDownloadSlot,
    Scrcmd_WbtEntrance_GetDownloadSlot,
    Scrcmd_WbtEntrance_SetUseBattleBox,
    Scrcmd_WbtStadium_ShowPartyList,
    Scrcmd_WbtStadium_ClosePartyList,
    Scrcmd_WbtStadium_ResetPicks,
    Scrcmd_WbtStadium_RandomPick,
    Scrcmd_WbtStadium_SetPick,
    Scrcmd_WbtStadium_WordSetPickSpecies,
    Scrcmd_WbtStadium_ListPartyPokemon,
    Scrcmd_WbtStadium_Dummy,
    Scrcmd_WbtStadium_SwapPickedPokemon,
    Scrcmd_WbtEntrance_MakeRentalParty,
    Scrcmd_WbtStadium_MakeOpponentParty,
    Scrcmd_WbtStadium_GetOpponentObjCode,
    Scrcmd_WbtStadium_ShowOpponentLine,
    Scrcmd_WbtStadium_CallBattle,
    Scrcmd_WbtStadium_ShowOpponentLine7,
    ScriptCommand_WorldTournament_SetTournamentNameWord,
    Scrcmd_WbtStadium_WordSetOpponentName,
    Scrcmd_WbtEntrance_CallEntryPartySelect,
    ScriptCommand_WorldTournament_ShowTrainerList,
    Scrcmd_WbtEntrance_CallPokeSelect,
    Scrcmd_WbtEntrance_ShowDownloads,
    Scrcmd_WbtEntrance_ShowWinRecord,
    Scrcmd_WbtEntrance_Download,
    Scrcmd_WbtStadium_ShowPortraits,
    Scrcmd_WbtStadium_LoadPortraitScene,
    Scrcmd_WbtStadium_PlayStadiumIntro,
    Scrcmd_WbtStadium_SwitchLights,
    Scrcmd_WbtStadium_PlayCrowd,
    Scrcmd_WbtEntrance_GetRegulationId,
    Scrcmd_WbtEntrance_GetCantEnterMessage,
    Scrcmd_WbtEntrance_CheckEntryParties,
    Scrcmd_WbtStadium_SetNamePlates,
    (FieldScriptCommand)0xFFFFFFFF,
};
