#include "types.h"
#include "field/actor/actor.h"
#include "field/field_task.h"
#include "field/gimmick/gimmick_aspertia_city.h"
#include "field/gimmick/gimmick_dragonspiral_tower_9.h"
#include "field/gimmick/gimmick_giant_chasm_6.h"
#include "field/gimmick/gimmick_league_center.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "nitro/hw.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/sound/sound_system.h"

// Script plugin 14 (overlay 66), commands from 1000, of zones with story events: the release of the Dark Stone's power
// at the top of Dragonspiral Tower (zone 213, whose gimmick is overlay 132), the Giant Chasm's innermost cave (zone
// 604, overlay 116), and zones 139 and 427, whose gimmicks are overlays 115 and 112

typedef struct {
    u32 seq;
    s32 volume;
} Plugin14SequenceFadeOut;

static BOOL ScriptCommand_Plugin14_ShowGC6Model(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GimmickGC6_ShowModel01(gsys, VM_Read16(vm));
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_PlayGC6Model(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GimmickGC6_PlayModel01(gsys, VM_Read16(vm));
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_StartActorHover(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GimmickGC6_CallStartHover(gsys, VM_Read16(vm));
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_PlayGC6Model23(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GimmickGC6_PlayModel23(gsys, ScriptReadAny(vm, env) == TRUE);
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_HideGC6Model3(VM *vm, FieldScriptEnv *env) {
    GimmickGC6_HideModel3(FieldScriptEnv_GetGameSystem(env));
    return FALSE;
}

// Moves an actor by whole units along x and z
static BOOL ScriptCommand_Plugin14_ShiftActor(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u32 actorId = ScriptReadAny(vm, env);
    s16 dx = ScriptReadAny(vm, env);
    s16 dz = ScriptReadAny(vm, env);
    FieldActor *actor = FindFieldActor(GetScriptEnvActorSystem(env), actorId);

    if (actor == NULL) {
        return FALSE;
    } else {
        VecFx32 pos = { 0, 0, 0 };

        CopyActorWPosition(actor, &pos);
        pos.x += dx * FX32_ONE;
        pos.z += dz * FX32_ONE;
        SetActorWPositionValue(actor, &pos);
    }
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_ResetLCDToBlack(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u32 enabledA = GFL_BGSystemGetEnabledBGsA();
    u32 enabledB = GFL_BGSystemGetEnabledBGsB();

    FieldG2D_SetLCDConfig();
    GFL_BGSystemSetEnabledBGsA(enabledA);
    GFL_BGSystemSetEnabledBGsB(enabledB);
    FieldG2D_Prepare3DSurface(field);
    GX_SetMasterBrightness(0);
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x3d, -16);
    GXS_SetMasterBrightness(0);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x3f, -16);
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_StartAspertiaSeasonAnimations(VM *vm, FieldScriptEnv *env) {
    AspertiaCity_PlaySeasonModel(FieldScriptEnv_GetGameSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_StartLeagueCenterAnimations(VM *vm, FieldScriptEnv *env) {
    LeagueCenter_PlayModel(FieldScriptEnv_GetGameSystem(env));
    return FALSE;
}

static BOOL Plugin14_SequenceFadeOutTask(void *data);

// Fades a sound sequence out and stops it
static BOOL ScriptCommand_Plugin14_FadeOutSequence(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    HeapID heapId = Field_GetHeapID(field);
    u16 seq = ScriptReadAny(vm, env);
    FieldTaskManager *mgr = Field_GetTaskManager(field);
    FieldTask *task = FieldTask_Create(heapId, sizeof(Plugin14SequenceFadeOut), Plugin14_SequenceFadeOutTask);
    Plugin14SequenceFadeOut *fade = FieldTask_GetData(task);

    fade->seq = seq;
    fade->volume = 127;
    FieldTaskManager_AddTask(mgr, task, 0);
    return FALSE;
}

static BOOL Plugin14_SequenceFadeOutTask(void *data) {
    Plugin14SequenceFadeOut *fade = data;
    s32 volume = fade->volume - 2;

    fade->volume = volume;
    if (volume < 0) {
        GFL_SoundPlayerStop(GFL_SoundSequenceGetPlayerIndex(fade->seq));
        return TRUE;
    }
    GFL_SoundPlayerSetVolume(GFL_SoundSequenceGetPlayerIndex(fade->seq), volume);
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_LoadAspertiaBG3Picture(VM *vm, FieldScriptEnv *env) {
    AspertiaCity_RequestBG(FieldScriptEnv_GetGameSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_CallDT9ReleaseEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = GimmickDT9_CreateReleaseEvent(FieldScriptEnv_GetGameSystem(env));

    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Plugin14_CallDT9ThrowEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u16 actorId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    u16 height = ScriptReadAny(vm, env);
    u16 frames = ScriptReadAny(vm, env);
    FieldActor *actor = FindFieldActor(Field_GetActorSystem(field), actorId);
    VecFx32 from;
    VecFx32 to;
    GameEvent *event;

    if (actor != NULL) {
        CopyActorWPosition(actor, &from);
    }
    to.x = x * (16 * FX32_ONE) + 8 * FX32_ONE;
    to.y = y * (FX32_ONE / 2) * 16;
    to.z = z * (16 * FX32_ONE) + 8 * FX32_ONE;
    event = GimmickDT9_CreateThrowEvent(gsys, &from, &to, height * (FX32_ONE / 2) * 16, frames);
    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Plugin14_PlayDT9Thrown(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 z = ScriptReadAny(vm, env);
    VecFx32 pos;

    pos.x = x * (16 * FX32_ONE) + 8 * FX32_ONE;
    pos.y = y * (FX32_ONE / 2) * 16;
    pos.z = z * (16 * FX32_ONE) + 8 * FX32_ONE;
    GimmickDT9_PlayThrown(gsys, &pos);
    return FALSE;
}

static BOOL ScriptCommand_Plugin14_CallDT9WaitThrownDoneEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = GimmickDT9_CreateWaitThrownDoneEvent(FieldScriptEnv_GetGameSystem(env));

    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Plugin14_CallDT9WaitFifthFrameEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = GimmickDT9_CreateWaitFifthFrameEvent(FieldScriptEnv_GetGameSystem(env));

    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

const FieldScriptCommand PLUGIN_14_SCRIPT_COMMANDS[] = {
    ScriptCommand_Plugin14_StartAspertiaSeasonAnimations,
    ScriptCommand_Plugin14_ShowGC6Model,
    ScriptCommand_Plugin14_PlayGC6Model,
    ScriptCommand_Plugin14_StartActorHover,
    ScriptCommand_Plugin14_PlayGC6Model23,
    ScriptCommand_Plugin14_HideGC6Model3,
    ScriptCommand_Plugin14_ShiftActor,
    ScriptCommand_Plugin14_ResetLCDToBlack,
    NULL,
    ScriptCommand_Plugin14_StartLeagueCenterAnimations,
    ScriptCommand_Plugin14_FadeOutSequence,
    ScriptCommand_Plugin14_LoadAspertiaBG3Picture,
    ScriptCommand_Plugin14_CallDT9ReleaseEvent,
    ScriptCommand_Plugin14_CallDT9ThrowEvent,
    ScriptCommand_Plugin14_PlayDT9Thrown,
    ScriptCommand_Plugin14_CallDT9WaitThrownDoneEvent,
    ScriptCommand_Plugin14_CallDT9WaitFifthFrameEvent,
    (FieldScriptCommand)0xFFFFFFFF,
};
