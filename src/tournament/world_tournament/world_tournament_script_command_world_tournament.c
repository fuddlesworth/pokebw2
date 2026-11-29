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

WorldTournamentSystem *WorldTournamentCommand_GetSystem(FieldScriptEnv *env) {
    return *GameData_GetWorldTournamentSystemPtr(FieldScriptEnv_GetGameData(env));
}

// Counts a win of the tournament in the save
static void WorldTournamentCommand_IncrementWinCount(WorldTournamentSystem *sys, FieldScriptEnv *env) {
    WorldTournamentSave *save = GameData_GetWorldTournamentSave(FieldScriptEnv_GetGameData(env));
    int record = WorldTournamentTournament_GetRecord(WorldTournamentSystem_GetTournament(sys),
                                                     WorldTournamentSystem_GetType(sys));

    if (record < WORLD_TOURNAMENT_TOURNAMENT_COUNT) {
        WorldTournamentSave_IncrementCount(save, record);
    }
}

// The save's count of wins of the tournament, of all tournaments for 0, or of every type for the Type Expert
// Tournament with type 17. It stops at 9999
static u16 WorldTournamentCommand_CountWins(FieldScriptEnv *env, int tournament, u8 type) {
    u32 total = 0;
    WorldTournamentSave *save = GameData_GetWorldTournamentSave(FieldScriptEnv_GetGameData(env));
    u32 start;
    u32 end;
    u32 i;

    if (tournament == WORLD_TOURNAMENT_TOURNAMENT_NONE || tournament >= WORLD_TOURNAMENT_TOURNAMENT_MAX) {
        start = 0;
        end = WORLD_TOURNAMENT_TOURNAMENT_COUNT;
    } else if (tournament == WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT) {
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
        total += WorldTournamentSave_GetCount(save, i);
        if (total >= WORLD_TOURNAMENT_COUNT_MAX) {
            total = WORLD_TOURNAMENT_COUNT_MAX;
            break;
        }
    }
    return total;
}

static BOOL ScriptCommand_WorldTournament_Create(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    BOOL flag = EventWork_FlagGet(GameData_GetEventWork(gameData), 2441);
    WorldTournamentSystem **sys = GameData_GetWorldTournamentSystemPtr(gameData);

    *sys = WorldTournamentSystem_Create(HEAPID_GAME_EVENT, flag);
    WorldTournamentMakeMatch_LoadBattleBoxParty(*sys, gameData);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_Free(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem **sys = GameData_GetWorldTournamentSystemPtr(FieldScriptEnv_GetGameData(env));

    WorldTournamentSystem_Free(*sys);
    *sys = NULL;
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_IsCreated(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem **sys = GameData_GetWorldTournamentSystemPtr(FieldScriptEnv_GetGameData(env));
    u16 *var = ScriptReadVar(vm, env);

    *var = *sys != NULL ? TRUE : FALSE;
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetRound(VM *vm, FieldScriptEnv *env) {
    u16 round = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetRound(WorldTournamentCommand_GetSystem(env), round);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetRound(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetRound(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_MakeMatch(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);

    WorldTournamentSystem_SetPickedParty(sys, gameData);
    WorldTournamentMakeMatch_Make(sys, gameData);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetStyle(VM *vm, FieldScriptEnv *env) {
    u16 style = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetStyle(WorldTournamentCommand_GetSystem(env), style);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetStyle(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetStyle(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetTournament(VM *vm, FieldScriptEnv *env) {
    u16 tournament = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetTournament(WorldTournamentCommand_GetSystem(env), tournament);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetTournament(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetTournament(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetType(VM *vm, FieldScriptEnv *env) {
    u16 value = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetType(WorldTournamentCommand_GetSystem(env), value);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetType(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetType(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_SetCategory(VM *vm, FieldScriptEnv *env) {
    u16 value = ScriptReadAny(vm, env);

    WorldTournamentSystem_SetCategory(WorldTournamentCommand_GetSystem(env), value);
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_GetCategory(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetCategory(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_WorldTournament_RecordWin(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);

    WorldTournamentSystem_GetRound(sys);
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
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentSystem_GetEntryCount(sys);
    return FALSE;
}

// Puts the tournament's name in a word of the script's WordSet
static BOOL ScriptCommand_WorldTournament_SetTournamentNameWord(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u8 index = VM_Read8(vm);
    u16 tournament = ScriptReadAny(vm, env);
    StringBuf *stringBuffer = ScriptWork_GetAltStringBuf(work);

    WorldTournamentSystem_LoadTournamentName(sys, tournament, stringBuffer);
    GFL_WordSetSetStringBuffer(wordSet, index, stringBuffer, 2, 1, 2);
    return FALSE;
}

// Shows the tournament's Trainers
static BOOL ScriptCommand_WorldTournament_ShowTrainerList(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    HeapID heapId;
    WorldTournamentSystem *sys;
    WorldTournamentSetup *setup;

    ScriptReadAny(vm, env);
    work = FieldScriptEnv_GetScriptWork(env);
    gsys = ScriptWork_GetGameSystem(work);
    GSYS_GetField(gsys);
    heapId = FieldScriptEnv_GetHeapID(env);
    sys = WorldTournamentCommand_GetSystem(env);
    setup = WorldTournamentSetup_Create(heapId, gsys);
    WorldTournamentSetup_Load(gsys, sys, setup);
    ScriptWork_CallEvent(work,
                         GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWorldTournamentList_Create, setup));
    return TRUE;
}

const FieldScriptCommand WORLD_TOURNAMENT_SCRIPT_COMMANDS[] = {
    ScriptCommand_WorldTournament_Create,
    ScriptCommand_WorldTournament_Free,
    ScriptCommand_WorldTournament_IsCreated,
    ScriptCommand_WorldTournament_SetRound,
    ScriptCommand_WorldTournament_GetRound,
    ScriptCommand_WorldTournament_MakeMatch,
    ScriptCommand_WorldTournamentEntrance_IsTournamentAvailable,
    ScriptCommand_WorldTournamentEntrance_WouldOpenTournament,
    ScriptCommand_WorldTournamentEntrance_CheckRegulation,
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
    ScriptCommand_WorldTournamentStadium_GetRoundRemaining,
    ScriptCommand_WorldTournamentEntrance_AwardBattlePoints,
    NULL,
    ScriptCommand_WorldTournamentEntrance_GetSlot,
    ScriptCommand_WorldTournamentEntrance_GetSlotTrainerObjCodes,
    ScriptCommand_WorldTournament_GetEntryCount,
    ScriptCommand_WorldTournamentEntrance_CountDownloads,
    ScriptCommand_WorldTournamentEntrance_SetDownloadSlot,
    ScriptCommand_WorldTournamentEntrance_GetDownloadSlot,
    ScriptCommand_WorldTournamentEntrance_SetUseBattleBox,
    ScriptCommand_WorldTournamentStadium_ShowPartyList,
    ScriptCommand_WorldTournamentStadium_ClosePartyList,
    ScriptCommand_WorldTournamentStadium_ResetPicks,
    ScriptCommand_WorldTournamentStadium_RandomPick,
    ScriptCommand_WorldTournamentStadium_SetPick,
    ScriptCommand_WorldTournamentStadium_WordSetPickSpecies,
    ScriptCommand_WorldTournamentStadium_ListPartyPokemon,
    ScriptCommand_WorldTournamentStadium_Dummy,
    ScriptCommand_WorldTournamentStadium_SwapPickedPokemon,
    ScriptCommand_WorldTournamentEntrance_MakeRentalParty,
    ScriptCommand_WorldTournamentStadium_MakeOpponentParty,
    ScriptCommand_WorldTournamentStadium_GetOpponentObjCode,
    ScriptCommand_WorldTournamentStadium_ShowOpponentLine,
    ScriptCommand_WorldTournamentStadium_CallBattle,
    ScriptCommand_WorldTournamentStadium_ShowOpponentLine7,
    ScriptCommand_WorldTournament_SetTournamentNameWord,
    ScriptCommand_WorldTournamentStadium_WordSetOpponentName,
    ScriptCommand_WorldTournamentEntrance_CallEntryPartySelect,
    ScriptCommand_WorldTournament_ShowTrainerList,
    ScriptCommand_WorldTournamentEntrance_CallPokemonSelect,
    ScriptCommand_WorldTournamentEntrance_ShowDownloads,
    ScriptCommand_WorldTournamentEntrance_ShowWinRecord,
    ScriptCommand_WorldTournamentEntrance_Download,
    ScriptCommand_WorldTournamentStadium_ShowPortraits,
    ScriptCommand_WorldTournamentStadium_LoadPortraitScene,
    ScriptCommand_WorldTournamentStadium_PlayStadiumIntro,
    ScriptCommand_WorldTournamentStadium_SwitchLights,
    ScriptCommand_WorldTournamentStadium_PlayCrowd,
    ScriptCommand_WorldTournamentEntrance_GetRegulationId,
    ScriptCommand_WorldTournamentEntrance_GetCantEnterMessage,
    ScriptCommand_WorldTournamentEntrance_CheckEntryParties,
    ScriptCommand_WorldTournamentStadium_SetNamePlates,
    (FieldScriptCommand)0xFFFFFFFF,
};
