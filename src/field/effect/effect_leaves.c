// The fallen leaves an actor kicks up, and the player sinking into a pile of leaves. The ROM names it fldeff_ochiba.c,
// by GFL_HeapAllocate's file argument ("ochiba" is fallen leaves). Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except the FldeffOchiba_ functions, which are ours
#include "types.h"
#include "constants/directions.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/player/player.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_leaves.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "nitro/fx.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

typedef struct {
    FieldEffects *effects;
    u16 resourceGroup;
} FieldEffectLeaves;

// What a leaf effect starts from
typedef struct {
    FieldEffectLeaves *effect;
    FieldActor *actor;
    u16 dir;
    VecFx32 pos;
} LeavesTaskParams;

typedef struct {
    FieldEffectLeaves *effect;
    FieldG3DObjSystem *objSystem;
    u16 objIdx;
    u16 dir;
} LeavesTask;

typedef struct {
    LeavesEffectArgs args;
    u32 unk8;
    u32 unkC;
    u16 frames;
    fx32 y;
    fx32 targetY;
    fx32 speed;
} LeafPileStuckWork;

// The steps of the player stuck in a pile of leaves: return the player to walking, start the leaves, sink,
// struggle with the keys for 40 frames, get out, wait until the player's animation ends, end
enum {
    LEAF_PILE_STATE_CHECK_FORM,
    LEAF_PILE_STATE_RESET_FORM,
    LEAF_PILE_STATE_START_LEAVES,
    LEAF_PILE_STATE_SINK,
    LEAF_PILE_STATE_STRUGGLE,
    LEAF_PILE_STATE_LEAVE,
    LEAF_PILE_STATE_WAIT_LEAVE,
    LEAF_PILE_STATE_END,
};

static void FieldEffectLeaves_LoadResource(FieldEffectLeaves *effect);
static void FieldEffectLeaves_FreeResource(FieldEffectLeaves *effect);
static void FieldEffectLeaves_Init(FieldEffectTask *task, void *work);
static void FieldEffectLeaves_Exit(FieldEffectTask *task, void *work);
static void FieldEffectLeaves_Update(FieldEffectTask *task, void *work);
static void FieldEffectLeaves_Draw(FieldEffectTask *task, void *work);
static GameEvent *EventLeafPileStuck_Create(GameEvent *parent, GameSystem *gsys);
static GameEventReturnCode EventLeafPileStuck_Callback(GameEvent *event, u32 *state, void *data);

static const FieldEffectTaskVTable LEAVES_TASK_VTABLE = {
    sizeof(LeavesTask),       FieldEffectLeaves_Init, FieldEffectLeaves_Exit,
    FieldEffectLeaves_Update, FieldEffectLeaves_Draw,
};

void *FieldEffectLeaves_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectLeaves *effect = GFL_HeapAllocate(heapId, sizeof(FieldEffectLeaves), TRUE, "fldeff_ochiba.c", 109);

    effect->effects = effects;
    FieldEffectLeaves_LoadResource(effect);
    return effect;
}

void FieldEffectLeaves_Delete(FieldEffects *effects, void *data) {
    FieldEffectLeaves_FreeResource(data);
    GFL_HeapFree(data);
}

static void FieldEffectLeaves_LoadResource(FieldEffectLeaves *effect) {
    FieldG3DObjResourceRequest request;
    FieldG3DObjSystem *objSystem = FieldEffects_GetFieldMapData(effect->effects);
    ArcTool *arc = FieldEffects_GetArc(effect->effects);

    FieldG3DObjResourceRequest_Clear(&request);
    FieldG3DObjResourceRequest_SetModel(&request, arc, 0x60);
    FieldG3DObjResourceRequest_SetAnimArc(&request, arc);
    FieldG3DObjResourceRequest_AddAnim(&request, 0x84);
    effect->resourceGroup = FieldG3DObjSystem_AddResourceGroup(objSystem, &request, FALSE);
}

static void FieldEffectLeaves_FreeResource(FieldEffectLeaves *effect) {
    FieldG3DObjSystem_FreeResourceGroup(FieldEffects_GetFieldMapData(effect->effects), effect->resourceGroup);
}

// Leaves under the actor, which face the way it does
void FieldEffectLeaves_Start(FieldEffects *effects, FieldActor *actor) {
    VecFx32 pos;
    LeavesTaskParams params;
    fx32 height;
    s16 gx = GetGPositionX(actor);
    s16 gz = GetGPositionZ(actor);
    u16 dir;

    CopyActorWPosition(actor, &pos);
    ConvGXZToVector(gx, gz, &pos);
    height = 0;
    GetHeightFromMap(actor, &pos, &height);
    pos.y = height;
    dir = GetActorFaceDirection(actor);
    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_LEAVES);
    params.actor = actor;
    params.pos = pos;
    params.dir = dir;
    FieldEffects_TCBCreate(effects, &LEAVES_TASK_VTABLE, &params.pos, 0, &params, 0);
}

static void FieldEffectLeaves_Init(FieldEffectTask *task, void *work) {
    LeavesTask *leavesTask = work;
    LeavesTaskParams *params = FieldEffects_GetObjectParam(task);
    FieldEffectLeaves *effect = params->effect;
    FieldG3DObjSystem *objSystem;

    leavesTask->effect = effect;
    objSystem = FieldEffects_GetFieldMapData(effect->effects);
    leavesTask->dir = params->dir;
    leavesTask->objSystem = objSystem;
    FieldEffects_SetObjectPosition(task, &params->pos);
    leavesTask->objIdx = FieldG3DObjSystem_AddObj(objSystem, leavesTask->effect->resourceGroup, 0, &params->pos);
    FieldG3DObjSystem_SetObjectManualDraw(objSystem, leavesTask->objIdx, TRUE);
}

static void FieldEffectLeaves_Exit(FieldEffectTask *task, void *work) {
    LeavesTask *leavesTask = work;

    FieldG3DObjSystem_FreeObj(leavesTask->objSystem, leavesTask->objIdx);
}

// End when the animation does
static void FieldEffectLeaves_Update(FieldEffectTask *task, void *work) {
    LeavesTask *leavesTask = work;

    if (!FieldG3DObjSystem_StepObjAnim(leavesTask->objSystem, leavesTask->objIdx, FX32_ONE)) {
        FieldEffects_DeleteObject(task);
    }
}

static void FieldEffectLeaves_Draw(FieldEffectTask *task, void *work) {
    LeavesTask *leavesTask = work;
    u16 rotations[4][3] = { { 0, 0xc000, 0 }, { 0, 0x4000, 0 }, { 0, 0, 0 }, { 0, 0x8000, 0 } };
    u16 *rot = rotations[leavesTask->dir];
    SRTMatrix *srt = FieldG3DObjSystem_GetObjTransform(leavesTask->objSystem, leavesTask->objIdx);

    MAT3_RotationEulerZYX(rot[0], rot[1], rot[2], &srt->rotation);
    FieldEffects_GetObjectPosition(task, &srt->translation);
    FieldG3DObjSystem_DrawObj(leavesTask->objSystem, leavesTask->objIdx);
}

BOOL ScriptCommand_FieldEffectLeaves_CallLeafPileStuck(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(scriptWork, EventLeafPileStuck_Create(NULL, FieldScriptEnv_GetGameSystem(env)));
    return TRUE;
}

static GameEvent *EventLeafPileStuck_Create(GameEvent *parent, GameSystem *gsys) {
    Field *field = GSYS_GetField(gsys);
    FieldPlayer *player = Field_GetPlayer(field);
    VecFx32 pos;
    GameEvent *event;
    LeafPileStuckWork *work;

    FieldPlayer_GetWPosition(player, &pos);
    event = GameEvent_Create(gsys, parent, EventLeafPileStuck_Callback, sizeof(LeafPileStuckWork));
    work = GameEvent_GetData(event);
    work->args.field = field;
    work->args.player = player;
    work->frames = 0;
    work->y = pos.y;
    work->targetY = pos.y - FX32_CONST(10);
    work->speed = FX32_CONST(10) / 2;
    return event;
}

static GameEventReturnCode EventLeafPileStuck_Callback(GameEvent *event, u32 *state, void *data) {
    LeafPileStuckWork *work = data;
    VecFx32 pos;
    FieldActor *actor;
    u32 keys;

    switch (*state) {
    case LEAF_PILE_STATE_CHECK_FORM:
        if (FieldPlayer_DeriveExState(work->args.player) == FIELD_PLAYER_EXSTATE_NONE) {
            *state = LEAF_PILE_STATE_START_LEAVES;
        } else {
            *state = LEAF_PILE_STATE_RESET_FORM;
        }
        break;
    case LEAF_PILE_STATE_RESET_FORM:
        FieldPlayer_SetSpecialSequence(work->args.player, 1);
        FieldPlayer_FinishFormChange(work->args.player);
        *state = LEAF_PILE_STATE_START_LEAVES;
        break;
    case LEAF_PILE_STATE_START_LEAVES:
        LeavesEffect_Start(&work->args);
        *state = LEAF_PILE_STATE_SINK;
    case LEAF_PILE_STATE_SINK:
        work->y -= work->speed;
        if (work->y <= work->targetY) {
            work->y = work->targetY;
            *state = LEAF_PILE_STATE_STRUGGLE;
        }
        FieldPlayer_GetWPosition(work->args.player, &pos);
        pos.y = work->y;
        FieldPlayer_SetWPosition(work->args.player, &pos);
        break;
    case LEAF_PILE_STATE_STRUGGLE:
        actor = FieldPlayer_GetActor(work->args.player);
        keys = GCTX_HIDGetHeldKeys();
        if (keys & PAD_KEY_UP) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_UP);
        }
        if (keys & PAD_KEY_DOWN) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_DOWN);
        }
        if (keys & PAD_KEY_LEFT) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_LEFT);
        }
        if (keys & PAD_KEY_RIGHT) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_RIGHT);
        }
        if (work->frames++ > 40) {
            *state = LEAF_PILE_STATE_LEAVE;
        }
        break;
    case LEAF_PILE_STATE_LEAVE: {
        u32 dir = FieldPlayer_GetFaceDirection(work->args.player);

        actor = FieldPlayer_GetActor(work->args.player);
        FieldActor_SetActionCommand(actor, dir + 0x30);
        CheckRecalcActorY(actor);
        *state = LEAF_PILE_STATE_WAIT_LEAVE;
        break;
    }
    case LEAF_PILE_STATE_WAIT_LEAVE:
        if (FieldPlayer_CheckAnimPaused(work->args.player) == TRUE) {
            *state = LEAF_PILE_STATE_END;
        }
        break;
    case LEAF_PILE_STATE_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
