#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_SCRIPT_COMMAND_WORLD_TOURNAMENT_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_SCRIPT_COMMAND_WORLD_TOURNAMENT_H

#include "types.h"
#include "struct_decls.h"

// The commands of the Pokémon World Tournament's script plugins, 6 for the entrance and 7 for the stadium, which
// WORLD_TOURNAMENT_SCRIPT_COMMANDS lists. Overlay 55 has the commands both plugins use, and overlays 56 and 57 the
// others

// The tournament's system, which the plugins' commands work on
WorldTournamentSystem *WorldTournamentCommand_GetSystem(FieldScriptEnv *env);

// Overlay 56
BOOL ScriptCommand_WorldTournamentEntrance_AwardBattlePoints(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_IsTournamentAvailable(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_WouldOpenTournament(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_CheckRegulation(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_GetRegulationId(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_CheckEntryParties(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_CallEntryPartySelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_GetCantEnterMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_SetUseBattleBox(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_MakeRentalParty(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_GetSlotTrainerObjCodes(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_GetSlot(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_CountDownloads(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_SetDownloadSlot(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_GetDownloadSlot(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_CallPokemonSelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_ShowDownloads(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_ShowWinRecord(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentEntrance_Download(VM *vm, FieldScriptEnv *env);

// Overlay 57
BOOL ScriptCommand_WorldTournamentStadium_GetOpponentObjCode(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ShowOpponentLine(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_CallBattle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ShowOpponentLine7(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_WordSetOpponentName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_MakeOpponentParty(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_GetRoundRemaining(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ShowPartyList(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ClosePartyList(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ResetPicks(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_RandomPick(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_SetPick(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_WordSetPickSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ListPartyPokemon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_Dummy(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_SwapPickedPokemon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_SetNamePlates(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_ShowPortraits(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_LoadPortraitScene(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_PlayStadiumIntro(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_SwitchLights(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_WorldTournamentStadium_PlayCrowd(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_SCRIPT_COMMAND_WORLD_TOURNAMENT_H
