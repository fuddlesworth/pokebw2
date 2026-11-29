#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_GYM_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_GYM_H

// Overlay 36's scrcmd_gym.c: the script commands of the gyms' puzzles

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_Gym_GymElecReapplyProgress(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_GymElecSetFollower(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_GymElecSetProgress(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_GymElecSetStage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_GymInsectPlayObject(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_GymInsectShowEffect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_DriftveilGymCallElevator(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_DriftveilGymCallFreight(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_DriftveilLiftCallMove(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_DriftveilGymPrepareFreight(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_DriftveilLiftPlaceAtBottom(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_MistraltonGymFireCannon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_Gym0601FanAmbienceStart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_IcirrusGymCallSwitchAnim(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_IcirrusGymCallFlipSwitch(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_IcirrusGymToggleMovementAtPlace(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_OpelucidGymCallMove(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_OpelucidGymCallButton(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_OpelucidGymRefreshVars(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_OpelucidGymFreeHeap(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_OpelucidGymCreateHeap(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_VirbankGymStopModelAnimations(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_VirbankGymSetActorFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_HumilauGymPlayLeaderSplash(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_HumilauGymPlayLeaderWaves(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_RollerCoasterCallSwitch(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_RollerCoasterSetCarIntroSeen(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Gym_RollerCoasterAmbienceStart(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_GYM_H
