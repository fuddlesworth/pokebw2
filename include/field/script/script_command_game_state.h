#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_GAME_STATE_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_GAME_STATE_H

// Overlay 12's scrcmd_game_state.c (a descriptive name): the script commands of the game's state: the version, random
// numbers, the clock, the Trainer Card, zones, the Pokédex, saving, the Trainer flags and battle results. Names from
// swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

// What ScriptCommand_GameState_PokemonDexRegist, _PokeDexIsRegist and _PokeDexGetCount ask of a species: whether it is
// seen or caught. Regist's caught mode does nothing, as the scripts register a species as seen
enum {
    POKEDEX_REGIST_SEEN = 0,
    POKEDEX_REGIST_CAUGHT = 1,
};

// What ScriptCommand_GameState_SetSoftResetBlocked does with the system UI's 0x40 flag: blocks the soft reset or
// unblocks it
enum {
    SOFT_RESET_SET_BLOCKED = 0,
    SOFT_RESET_CLEAR_BLOCKED = 1,
};

// What ScriptCommand_GameState_HOFCheckIntegrity reports of the Hall of Fame's block: no teams, teams, or a block that
// would not open, which the record system's script checks
enum {
    HOF_INTEGRITY_NO_TEAMS = 0,
    HOF_INTEGRITY_HAS_TEAMS = 1,
    HOF_INTEGRITY_UNREADABLE = 2,
};

BOOL ScriptCommand_GameState_GameGetVersion(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_ConfigToggleKanji(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_ConfigGetKanji(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_Random(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTGetTextFile(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerCardGetStars(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTCGetDayPart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTCGetWeekDay(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTCGetDate(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTCGetTime(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTCGetSeason(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerCardGetBirthDate(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerCardGetSex(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerCardHasBadge(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerCardAddBadge(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerCardGetBadgeCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_SaveDataGetStatus(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_RTGetZoneID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_FieldSetTeleportZone(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_FieldSetNextZoneHere(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_FieldSetNextZone(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_MapReplaceSetEvent(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_MapReplaceIsEventSet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexRegist(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexIsRegist(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexGetCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexGiveNational(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexHaveNational(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexEnable(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_PokemonDexEnableHabitatList(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_SetSoftResetBlocked(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_SetOneShotDRObtained(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_IsOneShotDRObtained_02F2(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_SaveDataCheckRequired(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_GiveRunningShoes(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_BoxUnlockWallpapers(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_GetTrainerViewGroupAndMarkSeen(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_StartMenuIsItemUnlocked(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_StartMenuUnlockItem(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_StartMenuIsItemSelected(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_HOFCheckIntegrity(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_ObjInitPointGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_ObjInitWarpGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_ObjInitNPCGPosition(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerFlagSet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerFlagReset(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerFlagGet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_CallTrainerLose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_TrainerBattleIsVictory(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_CallWildLose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_WildBattleIsVictory(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_WildBattleGetResult(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_SeasonTrainerGetObjCode(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_SeasonTrainerGetTrainerID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_GameState_FieldOpenRestoreLCD(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_GAME_STATE_H
