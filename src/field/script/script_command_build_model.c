// The script commands of build models, the map's props: the Hall of Fame machine, the Pokémon Center's healing and
// PC, and finding, animating, showing and swapping props by their tile. The ROM has no name for the file;
// scrcmd_buildmodel.c is descriptive, after field_buildmodel.c. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/event/event_hall_of_fame_machine.h"
#include "field/event/event_pc.h"
#include "field/event/event_pokemon_center.h"
#include "field/field_grid.h"
#include "field/map/map.h"
#include "field/map/map_build_model.h"
#include "field/map/map_g3d_mapper.h"
#include "field/script/script.h"
#include "field/script/script_command_build_model.h"
#include "nitro/fx.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/sound/sound_system.h"

u16 g_ScriptBMAnimWaitHandleID;

// The world position of a tile

static FieldPropSystem *GetScriptEnvBMSystem(FieldScriptEnv *env);
static FieldChunkPropHolder *FieldPropSystem_FindPropAtGPosition(FieldPropSystem *system, u32 propId, u16 x, u16 z);
static BOOL ScriptNative_BMHndAnimWait(VM *vm, void *env);

BOOL ScriptCommand_Buildmodel_BMPlayHOFMachineSequence(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work, EventHallOfFameMachine_Create(gsys, ScriptWork_GetEvent(work)));
    return TRUE;
}

BOOL ScriptCommand_Buildmodel_PokecenPlayHealingSequence(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 ballCount = ScriptReadAny(vm, env);

    Field_GetPlayer(GSYS_GetField(gsys));
    ScriptWork_CallEvent(work, EventPokemonCenterHeal_Create(gsys, ScriptWork_GetEvent(work), ballCount));
    return TRUE;
}

BOOL ScriptCommand_Buildmodel_PokecenPCOpen(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Field *field = GSYS_GetField(gsys);

    ScriptWork_CallEvent(work, CreatePCSoundCallEvent(ScriptWork_GetEvent(work), gsys, field));
    return TRUE;
}

BOOL ScriptCommand_Buildmodel_PokecenPCIdle(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Field *field = GSYS_GetField(gsys);

    ScriptWork_CallEvent(work, CreatePCIdleCallEvent(ScriptWork_GetEvent(work), gsys, field));
    return TRUE;
}

BOOL ScriptCommand_Buildmodel_PokecenPCClose(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Field *field = GSYS_GetField(gsys);
    u16 skipSound = ScriptReadAny(vm, env);

    ScriptWork_CallEvent(work, CreatePCLogOffCallEvent(ScriptWork_GetEvent(work), gsys, field, skipSound));
    return TRUE;
}

static FieldPropSystem *GetScriptEnvBMSystem(FieldScriptEnv *env) {
    return FieldG3DMapper_GetBMSystem(Field_GetG3DMapper(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))));
}

static FieldChunkPropHolder *FieldPropSystem_FindPropAtGPosition(FieldPropSystem *system, u32 propId, u16 x, u16 z) {
    VecFx32 pos;

    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = 0;
    pos.z = FIELD_GRID_TO_FX32(z);
    return FieldPropSystem_FindPropAtPosition(system, propId, &pos);
}

BOOL ScriptCommand_Buildmodel_BMAnimPlayInv(VM *vm, FieldScriptEnv *env) {
    u16 propId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    FieldPropSystem *system = GetScriptEnvBMSystem(env);
    FieldChunkPropHolder *prop = FieldPropSystem_FindPropAtGPosition(system, propId, x, z);

    if (prop != NULL) {
        FieldChunkPropHolder_CallAnimCommand(system, prop, 0, 1);
        FieldChunkPropHolder_CallAnimCommand(system, prop, 0, 3);
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMAnimPlayLoop(VM *vm, FieldScriptEnv *env) {
    u16 propId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    FieldPropSystem *system = GetScriptEnvBMSystem(env);
    FieldChunkPropHolder *prop = FieldPropSystem_FindPropAtGPosition(system, propId, x, z);

    if (prop != NULL) {
        FieldChunkPropHolder_CallAnimCommand(system, prop, 0, 2);
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMSetVisible(VM *vm, FieldScriptEnv *env) {
    u16 propId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    u16 visible = ScriptReadAny(vm, env);
    FieldChunkPropHolder *prop = FieldPropSystem_FindPropAtGPosition(GetScriptEnvBMSystem(env), propId, x, z);

    if (prop != NULL) {
        FieldChunkPropHolder_SetVisible(prop, visible);
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMChangeMdlID(VM *vm, FieldScriptEnv *env) {
    u16 propId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    u16 resourceId = ScriptReadAny(vm, env);
    FieldPropSystem *system = GetScriptEnvBMSystem(env);
    FieldChunkPropHolder *prop = FieldPropSystem_FindPropAtGPosition(system, propId, x, z);

    if (prop != NULL) {
        FieldChunkPropHolder_ChangeResourceID(system, prop, resourceId);
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMCreateHandleByGPosition(VM *vm, FieldScriptEnv *env) {
    VecFx32 pos;
    u16 *result = ScriptReadVar(vm, env);
    u16 propId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    FieldPropSystem *system =
        FieldG3DMapper_GetBMSystem(Field_GetG3DMapper(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))));

    pos.x = FIELD_GRID_TO_FX32(x);
    pos.y = 0;
    pos.z = FIELD_GRID_TO_FX32(z);
    *result = FieldPropSystem_GetHandleID(system, FieldPropSystem_CreateHandleAtPosition(system, propId, &pos));
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMReleaseHandle(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    FieldPropHandle *handle = FieldPropSystem_FindHandleByID(GetScriptEnvBMSystem(env), id);

    if (handle != NULL) {
        FieldPropHandle_Free(handle);
    }
    return FALSE;
}

// Play the handle's animation and its sound
BOOL ScriptCommand_Buildmodel_BMHndAudioVisualAnimPlay(VM *vm, FieldScriptEnv *env) {
    u16 soundId;
    u16 id = ScriptReadAny(vm, env);
    u16 animation = ScriptReadAny(vm, env);
    FieldPropHandle *handle = FieldPropSystem_FindHandleByID(GetScriptEnvBMSystem(env), id);

    if (handle != NULL) {
        FieldPropHandle_CallAnimCommand(handle, animation, 0);
        if (FieldPropHandle_GetAnimSoundID(handle, &soundId)) {
            GFL_SoundSEPlay(soundId);
        }
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMHndAnimPlay(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    u16 animation = ScriptReadAny(vm, env);
    FieldPropHandle *handle = FieldPropSystem_FindHandleByID(GetScriptEnvBMSystem(env), id);

    if (handle != NULL) {
        FieldPropHandle_CallAnimCommand(handle, animation, 2);
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMHndAnimPause(VM *vm, FieldScriptEnv *env) {
    u16 id = ScriptReadAny(vm, env);
    FieldPropHandle *handle = FieldPropSystem_FindHandleByID(GetScriptEnvBMSystem(env), id);

    if (handle != NULL) {
        FieldPropHandle_CallAnimCommandSilent(handle, 3);
    }
    return FALSE;
}

BOOL ScriptCommand_Buildmodel_BMHndAnimWait(VM *vm, FieldScriptEnv *env) {
    g_ScriptBMAnimWaitHandleID = ScriptReadAny(vm, env);
    VM_SetNativeCallback(vm, ScriptNative_BMHndAnimWait);
    return TRUE;
}

// Wait for the handle's animation and its sound to end
static BOOL ScriptNative_BMHndAnimWait(VM *vm, void *env) {
    FieldPropHandle *handle = FieldPropSystem_FindHandleByID(GetScriptEnvBMSystem(env), g_ScriptBMAnimWaitHandleID);

    if (handle == NULL) {
        return TRUE;
    }
    if (!FieldPropHandle_IsAnimFinished(handle)) {
        return FALSE;
    }
    if (!FieldPropHandle_IsAnimSoundFinished(handle)) {
        return TRUE;
    }
    return FALSE;
}
