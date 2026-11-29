#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_ENCOUNTER_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_ENCOUNTER_H

// Overlay 36's scrcmd_encount.c: the script commands of wild encounters. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_Encounter_CallWildBattle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_CallWildBattleEx(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_CallWildBattleEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_CallCaptureDemo(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_PhenomenonGetItemID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_SpawnMovePokemonIfInactive(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_FishingChallengeGetRandomPkm(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Encounter_RepelRearm(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_ENCOUNTER_H
