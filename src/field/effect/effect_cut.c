// The slash that Cut leaves, and the script commands of the League's lift, the beacons and the Pass Powers that share
// its range. The ROM names it fldeff_iaigiri.c, by GFL_HeapAllocate's file argument; the commands' names are from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except ScriptCommand_FieldEffectCut_BroadcastGameBeacon and
// ScriptCommand_FieldEffectCut_CallPassPowerFlash, which are ours
#include "types.h"
#include "field/actor/actor.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/effect/effect.h"
#include "field/event/event_league_lift.h"
#include "field/pass_power/pass_power.h"
#include "field/player/player_grid_event.h"
#include "field/script/script.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_high_link.h"
#include "system/zone/zone_data.h"

#define CUT_ANIM_COUNT 3

// What ScriptCommand_FieldEffectCut_BroadcastGameBeacon broadcasts, each by its GameBeacon_Broadcast function
enum {
    BEACON_COMMAND_FOUND_ITEM,
    BEACON_COMMAND_FIELD_MOVE,
    BEACON_COMMAND_UNION_ROOM_RECEPTION,
    BEACON_COMMAND_BATTLE_INSTITUTE_CHALLENGE,
    BEACON_COMMAND_BATTLE_INSTITUTE_RANK,
    BEACON_COMMAND_POKEMON_TRANSFER,
    BEACON_COMMAND_BATTLE_SUBWAY_CHALLENGE,
    BEACON_COMMAND_BATTLE_SUBWAY_WIN_STREAK,
    BEACON_COMMAND_BATTLE_SUBWAY_TROPHY,
    BEACON_COMMAND_TOURNAMENT_CHALLENGE,
    BEACON_COMMAND_TOURNAMENT_WINDOW,
    BEACON_COMMAND_TOURNAMENT_LOSS,
    BEACON_COMMAND_AREA_CHALLENGE,
    BEACON_COMMAND_AREA_CLEARED,
    BEACON_COMMAND_POKESTAR_SHOOTING,
};

typedef struct {
    FieldEffects *effects;
    G3DResource *mdlResource;
    G3DResource *animResource[CUT_ANIM_COUNT];
    u32 unk14;
    u32 unk18;
} FieldEffectCut;

typedef struct {
    FieldEffectCut *effect;
    VecFx32 pos;
} CutTaskParams;

typedef struct {
    FieldEffectCut *effect;
    G3DActor *actor;
    G3DAnimation *anms[CUT_ANIM_COUNT];
    G3DModel *mdl;
} CutTask;

static void FieldEffectCut_LoadResources(FieldEffectCut *effect);
static void FieldEffectCut_FreeResources(FieldEffectCut *effect);
static void FieldEffectCut_Init(FieldEffectTask *task, void *data);
static void FieldEffectCut_Exit(FieldEffectTask *task, void *data);
static void FieldEffectCut_Update(FieldEffectTask *task, void *data);
static void FieldEffectCut_Draw(FieldEffectTask *task, void *data);

static const FieldEffectTaskVTable CUT_TASK_VTABLE;
static u32 CUT_ANIM_FILE_IDS[CUT_ANIM_COUNT];

void *FieldEffectCut_Create(FieldEffects *effects, HeapID heapId) {
    FieldEffectCut *effect = GFL_HeapAllocate(heapId, sizeof(FieldEffectCut), TRUE, "fldeff_iaigiri.c", 102);

    effect->effects = effects;
    FieldEffectCut_LoadResources(effect);
    return effect;
}

void FieldEffectCut_Delete(FieldEffects *effects, void *effect) {
    FieldEffectCut_FreeResources(effect);
    GFL_HeapFree(effect);
}

static void FieldEffectCut_LoadResources(FieldEffectCut *effect) {
    int i;
    ArcTool *arc = FieldEffects_GetArc(effect->effects);

    effect->mdlResource = GFL_G3DSystemReadArcToolResource(arc, 0x52);
    GFL_G3DResourceUploadTexData(effect->mdlResource);
    for (i = 0; i < CUT_ANIM_COUNT; i++) {
        effect->animResource[i] = GFL_G3DSystemReadArcToolResource(arc, CUT_ANIM_FILE_IDS[i]);
    }
}

static void FieldEffectCut_FreeResources(FieldEffectCut *effect) {
    int i;

    for (i = 0; i < CUT_ANIM_COUNT; i++) {
        GFL_G3DResourceFree(effect->animResource[i]);
    }
    GFL_G3DResourceFreeTexData(effect->mdlResource);
    GFL_G3DResourceFree(effect->mdlResource);
}

void FieldEffectCut_Start(FieldActor *actor, FieldEffects *effects) {
    VecFx32 pos;
    CutTaskParams params;

    CopyActorWPosition(actor, &pos);
    switch (GetActorFaceDirection(actor)) {
    case DIR_UP:
        pos.z -= FX32_CONST(16);
        break;
    case DIR_DOWN:
        pos.z += FX32_CONST(16);
        break;
    case DIR_LEFT:
        pos.x -= FX32_CONST(16);
        break;
    case DIR_RIGHT:
        pos.x += FX32_CONST(16);
        break;
    }
    params.effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_CUT);
    params.pos = pos;
    FieldEffects_TCBCreate(effects, &CUT_TASK_VTABLE, NULL, 0, &params, 0);
}

static void FieldEffectCut_Init(FieldEffectTask *task, void *data) {
    CutTask *work = data;
    int i;
    CutTaskParams *params = FieldEffects_GetObjectParam(task);

    work->effect = params->effect;
    FieldEffects_SetObjectPosition(task, &params->pos);
    work->mdl = GFL_G3DMdlCreate(work->effect->mdlResource, 0, work->effect->mdlResource);
    for (i = 0; i < CUT_ANIM_COUNT; i++) {
        work->anms[i] = GFL_G3DAnimCreate(work->mdl, work->effect->animResource[i], 0);
    }
    work->actor = GFL_G3DActorCreate(work->mdl, work->anms, CUT_ANIM_COUNT);
    for (i = 0; i < CUT_ANIM_COUNT; i++) {
        GFL_G3DActorBindAnim(work->actor, i);
    }
}

static void FieldEffectCut_Exit(FieldEffectTask *task, void *data) {
    CutTask *work = data;
    int i;

    for (i = 0; i < CUT_ANIM_COUNT; i++) {
        GFL_G3DAnimFree(work->anms[i]);
    }
    GFL_G3DActorFree(work->actor);
    GFL_G3DMdlFree(work->mdl);
}

// Steps the animations, and ends the task once every one has reached its end
static void FieldEffectCut_Update(FieldEffectTask *task, void *data) {
    CutTask *work = data;
    int i;
    BOOL done = TRUE;

    for (i = 0; i < CUT_ANIM_COUNT; i++) {
        if (GFL_G3DActorStepAnimFrame(work->actor, i, FX32_ONE) == TRUE) {
            done = FALSE;
        }
    }
    if (done) {
        FieldEffects_DeleteObject(task);
    }
}

static void FieldEffectCut_Draw(FieldEffectTask *task, void *data) {
    CutTask *work = data;
    SRTMatrix mtx = {
        { 0, 0, 0 },
        { FX32_ONE, FX32_ONE, FX32_ONE },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    };

    MTX_Identity33_(&mtx.rotation);
    FieldEffects_GetObjectPosition(task, &mtx.translation);
    GFL_G3DSystemDrawObjBBoxCull(work->actor, &mtx);
}

BOOL ScriptCommand_FieldEffectCut_CallLeagueLiftWarp(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, EventLeagueLiftWarp_Create(gsys, GSYS_GetField(gsys)));
    return TRUE;
}

BOOL ScriptCommand_FieldEffectCut_BroadcastGameBeacon(VM *vm, FieldScriptEnv *env) {
    u16 command = ScriptReadAny(vm, env);
    u16 value = ScriptReadAny(vm, env);
    u16 extra = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 zoneId;

    GSYS_GetGameData(gsys);
    GSYS_GetField(gsys);
    FieldScriptEnv_GetScriptWork(env);
    zoneId = GetScriptEnvZoneID(env);

    switch (command) {
    case BEACON_COMMAND_FOUND_ITEM:
        GameBeacon_BroadcastFoundItem(value);
        break;
    case BEACON_COMMAND_FIELD_MOVE:
        GameBeacon_BroadcastFieldMove(value);
        break;
    case BEACON_COMMAND_UNION_ROOM_RECEPTION:
        GameBeacon_BroadcastUnionRoomReception();
        break;
    case BEACON_COMMAND_BATTLE_INSTITUTE_CHALLENGE:
        GameBeacon_BroadcastBattleInstituteChallenge();
        break;
    case BEACON_COMMAND_BATTLE_INSTITUTE_RANK:
        GameBeacon_BroadcastBattleInstituteRank(value);
        break;
    case BEACON_COMMAND_POKEMON_TRANSFER:
        GameBeacon_BroadcastPokemonTransfer();
        break;
    case BEACON_COMMAND_BATTLE_SUBWAY_CHALLENGE:
        GameBeacon_BroadcastBattleSubwayChallenge();
        break;
    case BEACON_COMMAND_BATTLE_SUBWAY_WIN_STREAK:
        GameBeacon_BroadcastBattleSubwayWinStreak(value);
        break;
    case BEACON_COMMAND_BATTLE_SUBWAY_TROPHY:
        GameBeacon_BroadcastBattleSubwayTrophy();
        break;
    case BEACON_COMMAND_TOURNAMENT_CHALLENGE:
        GameBeacon_BroadcastTournamentChallenge(value);
        break;
    case BEACON_COMMAND_TOURNAMENT_WINDOW:
        GameBeacon_BroadcastTournamentWindow(value, extra);
        break;
    case BEACON_COMMAND_TOURNAMENT_LOSS:
        GameBeacon_BroadcastTournamentLoss(value, extra);
        break;
    case BEACON_COMMAND_AREA_CHALLENGE:
        GameBeacon_BroadcastAreaChallenge(value, zoneId);
        break;
    case BEACON_COMMAND_AREA_CLEARED:
        GameBeacon_BroadcastAreaCleared(value, zoneId);
        break;
    case BEACON_COMMAND_POKESTAR_SHOOTING:
        GameBeacon_BroadcastPokestarShooting(value);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldEffectCut_PassPowerPopDepletedID(VM *vm, FieldScriptEnv *env) {
    u16 *depletedId = ScriptReadVar(vm, env);
    u16 *remains = ScriptReadVar(vm, env);

    *depletedId = PassPower_GetDepletedID();
    if (*depletedId != PASS_POWER_NONE) {
        PassPowerData *data = PassPowerData_Create(HEAPID_TAIL(HEAPID_FIELD_MAP));

        PassPower_Deactivate(*depletedId, data);
        PassPowerData_Free(data);
        *remains = PassPower_GetDepletedID() != PASS_POWER_NONE;
    } else {
        *remains = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_FieldEffectCut_CallPassPowerFlash(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work, EventPassPowerFlash_Create(FieldScriptEnv_GetGameSystem(env)));
    return TRUE;
}

static const FieldEffectTaskVTable CUT_TASK_VTABLE = {
    sizeof(CutTask), FieldEffectCut_Init, FieldEffectCut_Exit, FieldEffectCut_Update, FieldEffectCut_Draw,
};

static u32 CUT_ANIM_FILE_IDS[CUT_ANIM_COUNT] = { 0x76, 0x89, 0x9c };
