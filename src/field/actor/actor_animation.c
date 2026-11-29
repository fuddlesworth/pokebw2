#include "types.h"
#include "constants/arc.h"
#include "field/actor/actor.h"
#include "field/actor/actor_animation.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "system/game/game_vm.h"
#include "system/zone/zone_data.h"

struct EventActorAnimProcWaitWork {
    FieldActorAnimProc *proc;
};

// Whether to clear the animation's shadow-hiding flag when its curve ends
static const u32 FIELD_ACTOR_ANIM_RESTORE_SHADOW_ON_END[6] = { TRUE, FALSE, FALSE, FALSE, FALSE, TRUE };

static const FieldAsyncProcDef FIELD_ACTOR_ANIM_ASYNC_PROC_TEMPLATE = {
    0, 0x1a0, NULL, NULL, FieldActorAnimProc_Update, FieldActorAnimProc_Draw,
};

BOOL ScriptCommand_FieldActorAnimation_ActorAnimationInit(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    HeapID heapId = Field_GetHeapID(fieldWork->field);
    u16 actorId = ScriptReadAny(vm, env);
    VecFx32 pos;

    FieldPlayer_GetWPosition(Field_GetPlayer(fieldWork->field), &pos);
    ScriptWork_SetActorAnimProc(work, FieldActorAnimProc_Create(fieldWork->field, actorId, &pos, heapId));
    return FALSE;
}

BOOL ScriptCommand_FieldActorAnimation_ActorAnimationFree(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    FieldActorAnimProc_Free(ScriptWork_GetActorAnimProc(work));
    ScriptWork_SetActorAnimProc(work, NULL);
    return FALSE;
}

BOOL ScriptCommand_FieldActorAnimation_ActorAnimationPlay(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 animation = ScriptReadAny(vm, env);

    FieldActorAnimProc_Play(ScriptWork_GetActorAnimProc(work), animation);
    return FALSE;
}

GameEventReturnCode EventActorAnimProcWait_Callback(GameEvent *event, u32 *state, void *data) {
    EventActorAnimProcWaitWork *work = data;

    return FieldActorAnimProc_IsFinished(work->proc) == TRUE ? GAMEEVENT_DONE : GAMEEVENT_CONTINUE;
}

BOOL ScriptCommand_FieldActorAnimation_ActorAnimationWait(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventActorAnimProcWait_Callback, sizeof(EventActorAnimProcWaitWork));
    EventActorAnimProcWaitWork *eventWork = GameEvent_GetData(event);

    eventWork->proc = ScriptWork_GetActorAnimProc(work);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

FieldActorAnimProc *FieldActorAnimProc_Create(Field *field, u16 actorId, const VecFx32 *pos, HeapID heapId) {
    MMSystem *actors = Field_GetActorSystem(field);
    FieldAsyncProc *asyncProc = FieldAsyncProcManager_AddProc(OVERLAY_NONE, Field_GetAsyncProcManager(field),
                                                              &FIELD_ACTOR_ANIM_ASYNC_PROC_TEMPLATE);
    FieldActorAnimProc *work = FieldAsyncProc_GetData(asyncProc);

    work->asyncProc = asyncProc;
    work->heapId = heapId;
    work->pos = *pos;
    work->actor = FindFieldActor(actors, actorId);
    return work;
}

void FieldActorAnimProc_Free(FieldActorAnimProc *proc) {
    FieldAsyncProc_End(proc->asyncProc);
}

void FieldActorAnimProc_Play(FieldActorAnimProc *proc, u16 animation) {
    proc->curve = GFL_G3DCurveCreateToLoadBuffer(proc->heapId, ARCID_FIELD_ACTOR_ANIMATION, animation, 0xa,
                                                 proc->curveBuffer, sizeof(proc->curveBuffer));
    proc->isPlaying = TRUE;
    proc->animation = animation;
    FieldActorAnimProc_CommitTransform(proc->curve, proc->actor, &proc->pos);
    SetActorMovementFlag(proc->actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
}

BOOL FieldActorAnimProc_IsFinished(FieldActorAnimProc *proc) {
    return proc->isPlaying == 0;
}

void FieldActorAnimProc_Update(FieldAsyncProc *asyncProc, Field *field, void *data) {
    FieldActorAnimProc *work = data;

    if (work->isPlaying != 0 && work->isPlaying == 1) {
        if (GFL_G3DCurveFrameStepLoop(work->curve, FX32_ONE) == 0) {
            FieldActorAnimProc_CommitTransform(work->curve, work->actor, &work->pos);
        } else {
            VecFx32 pos;

            GFL_G3DCurveFree(work->curve);
            work->curve = NULL;
            work->isPlaying = 0;
            CopyActorWPosition(work->actor, &pos);
            SetActorWPositionAll(work->actor, &pos, GetActorFaceDirection(work->actor));
            if (FIELD_ACTOR_ANIM_RESTORE_SHADOW_ON_END[work->animation] != 0) {
                ClearActorMovementFlag(work->actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
            }
        }
        FieldActor_InvokeUpdateCallback(work->actor);
    }
}

void FieldActorAnimProc_Draw(FieldAsyncProc *asyncProc, Field *field, void *data) {
}

void FieldActorAnimProc_CommitTransform(G3DCurve *curve, FieldActor *actor, VecFx32 *pos) {
    VecFx32 translation;
    VecFx32 rotation;

    GFL_G3DCurveGetNowTranslation(curve, &translation);
    GFL_G3DCurveGetNowRotation(curve, &rotation);
    VEC_Add(&translation, pos, &translation);
    SetActorWPositionValue(actor, &translation);

    switch (rotation.y) {
    case 0:
        ChangeActorDirection(actor, DIR_DOWN);
        break;
    case 90 * FX32_ONE:
    case -270 * FX32_ONE:
        ChangeActorDirection(actor, DIR_RIGHT);
        break;
    case 180 * FX32_ONE:
    case -180 * FX32_ONE:
        ChangeActorDirection(actor, DIR_UP);
        break;
    case 270 * FX32_ONE:
    case -90 * FX32_ONE:
        ChangeActorDirection(actor, DIR_LEFT);
        break;
    }
}
