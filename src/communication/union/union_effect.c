// The ROM names this file union_eff.c.
// The Union Room's effects on the field (the file's name is from its heap allocation): a focus on the player that the
// others look at, and the marks over the players who are in a trade or a battle, drawn as models of one archive. The
// work is allocated by UnionEffect_Create and kept by the field. Before them, three checks for the Union Room's actors
#include "communication/union/union_effect.h"
#include "types.h"
#include "communication/union/union_oneself.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_system.h"
#include "system/net/net_wifi_list.h"

// The archive of the effects' models and animations
#define UNION_EFFECT_ARC_ID 0x58
enum {
    UNION_EFFECT_FOCUS_NSBMD = 0x14,
    UNION_EFFECT_FOCUS_NSBCA,
    UNION_EFFECT_MARK_FRIEND_NSBMD,
    UNION_EFFECT_MARK_PLAYED_NSBMD,
};

#define FOCUS_SLOT_MAX 1
#define MARK_SLOT_MAX 10
// The frames that the focus is shown for
#define FOCUS_FRAMES 0x5A

// One effect on an actor
typedef struct {
    FieldActor *actor;
    G3DModel *model;
    G3DAnimation *anm;
    G3DActor *g3dActor;
    u16 serial; // the oldest is freed when there is no room
    u16 frame;
} UnionEffectSlot;

typedef struct {
    UnionEffectSlot slot[FOCUS_SLOT_MAX];
    G3DResource *resource_nsbmd;
    G3DResource *resource_nsbca;
    u16 serial;
} FocusMan;

typedef struct {
    UnionEffectSlot slot[MARK_SLOT_MAX];
    G3DResource *resource_nsbmd_friend;
    G3DResource *resource_nsbmd_played;
    u16 serial;
} MarkMan;

struct UnionEffect {
    FocusMan focus;
    MarkMan mark;
};

static void UnionEffect_LoadFocus(FocusMan *focus_man, HeapID heapId);
static void UnionEffect_UnloadFocus(FocusMan *focus_man);
static void UnionEffect_StartFocus(FocusMan *focus_man, FieldActor *actor);
static void UnionEffect_InitFocusSlot(FocusMan *focus_man, UnionEffectSlot *slot, FieldActor *actor, u16 serial);
static void UnionEffect_FreeFocusSlot(UnionEffectSlot *slot);
static void UnionEffect_StepFocusSlot(UnionEffectSlot *slot);
static void UnionEffect_DrawFocusSlot(UnionEffectSlot *slot, SRTMatrix *mtx);
static void UnionEffect_ExitFocus(FocusMan *focus_man);
static void UnionEffect_UpdateFocus(FocusMan *focus_man);
static void UnionEffect_DrawFocus(FocusMan *focus_man);
static UnionEffectSlot *UnionEffect_GetFreeFocusSlot(FocusMan *focus_man);
static void UnionEffect_LoadMarks(MarkMan *mark_man, HeapID heapId);
static void UnionEffect_UnloadMarks(MarkMan *mark_man);
static void UnionEffect_StartMark(MarkMan *mark_man, FieldActor *actor, BOOL played);
static void UnionEffect_InitMarkSlot(MarkMan *mark_man, UnionEffectSlot *slot, FieldActor *actor, u16 serial,
                                     BOOL played);
static UnionEffectSlot *UnionEffect_GetFreeMarkSlot(MarkMan *mark_man);
static void UnionEffect_FreeMarkSlot(UnionEffectSlot *slot);
static void UnionEffect_StepMarkSlot(UnionEffectSlot *slot);
static void UnionEffect_DrawMarkSlot(UnionEffectSlot *slot, SRTMatrix *mtx);
static void UnionEffect_ExitMarks(MarkMan *mark_man);
static void UnionEffect_UpdateMarks(MarkMan *mark_man);
static void UnionEffect_DrawMarks(MarkMan *mark_man);

BOOL UnionEffect_IsPlayerOnSpot(Field *field) {
    static const s16 spots[1][2] = { { 11, 15 } };
    FieldPlayer *player = Field_GetPlayer(field);
    PlayerState *state = GSYS_GetPlayerState(Field_GetGameSystem(field));
    VecFx32 pos;
    u32 i;

    FieldPlayer_GetWPosition(player, &pos);
    pos.x = (pos.x >> 4) / FX32_ONE;
    pos.z = (pos.z >> 4) / FX32_ONE;
    PlayerState_GetRotation(state);
    for (i = 0; i < 1; i++) {
        if (pos.x == spots[i][0] && pos.z == spots[i][1]) {
            return TRUE;
        }
    }
    return FALSE;
}

int UnionEffect_GetKindStep(int activity) {
    if (activity >= UNION_ACTIVITY_SINGLE && activity <= UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER) {
        return UNION_WANT_BATTLE;
    }
    switch (activity) {
    case UNION_ACTIVITY_DRAW:
        return UNION_WANT_DRAW;
    case UNION_ACTIVITY_TRADE:
        return UNION_WANT_TRADE;
    case UNION_ACTIVITY_SPIN_TRADE:
        return UNION_WANT_SPIN_TRADE;
    // 0x1a: the activity between the spin trade and NONE, which no menu or step of the Union Room names
    case 0x1a:
        return UNION_WANT_3;
    default:
        return UNION_WANT_NONE;
    }
}

BOOL UnionEffect_IsFriendBeacon(WifiList *wifiList, const UnionBeacon *beacon) {
    u32 friendIndex;

    if (WifiList_FindFriend(wifiList, beacon->name, beacon->trainerId, beacon->gender, &friendIndex) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

UnionEffect *UnionEffect_Create(HeapID heapId) {
    UnionEffect *effect = GFL_HeapAllocate(heapId, sizeof(UnionEffect), TRUE, "union_eff.c", 142);

    UnionEffect_LoadFocus(&effect->focus, heapId);
    UnionEffect_LoadMarks(&effect->mark, heapId);
    return effect;
}

void UnionEffect_Free(UnionEffect *effect) {
    if (effect != NULL) {
        UnionEffect_ExitMarks(&effect->mark);
        UnionEffect_UnloadMarks(&effect->mark);
        UnionEffect_ExitFocus(&effect->focus);
        UnionEffect_UnloadFocus(&effect->focus);
        GFL_HeapFree(effect);
    }
}

void UnionEffect_Update(UnionEffect *effect) {
    if (effect != NULL) {
        UnionEffect_UpdateMarks(&effect->mark);
        UnionEffect_UpdateFocus(&effect->focus);
    }
}

void UnionEffect_Draw(UnionEffect *effect) {
    if (effect != NULL) {
        UnionEffect_DrawMarks(&effect->mark);
        UnionEffect_DrawFocus(&effect->focus);
    }
}

void UnionEffect_AddFocus(UnionEffect *effect, FieldActor *actor) {
    if (effect != NULL) {
        UnionEffect_StartFocus(&effect->focus, actor);
    }
}

void UnionEffect_AddMark(UnionEffect *effect, FieldActor *actor, BOOL played) {
    if (effect != NULL) {
        UnionEffect_StartMark(&effect->mark, actor, played);
    }
}

void UnionEffect_RemoveMark(UnionEffect *effect, FieldActor *actor) {
    MarkMan *mark_man = &effect->mark;
    int i;

    for (i = 0; i < MARK_SLOT_MAX; i++) {
        if (mark_man->slot[i].actor == actor) {
            UnionEffect_FreeMarkSlot(&mark_man->slot[i]);
            return;
        }
    }
}

static void UnionEffect_LoadFocus(FocusMan *focus_man, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(UNION_EFFECT_ARC_ID, heapId);
    BOOL ret;

    focus_man->resource_nsbmd = GFL_G3DSystemReadArcToolResource(arc, UNION_EFFECT_FOCUS_NSBMD);
    focus_man->resource_nsbca = GFL_G3DSystemReadArcToolResource(arc, UNION_EFFECT_FOCUS_NSBCA);
    ret = GFL_G3DResourceUploadTexData(focus_man->resource_nsbmd);
    GFL_ASSERT(ret);
    GFL_ArcToolFree(arc);
}

static void UnionEffect_UnloadFocus(FocusMan *focus_man) {
    GFL_G3DResourceFreeTexData(focus_man->resource_nsbmd);
    GFL_G3DResourceFree(focus_man->resource_nsbca);
    focus_man->resource_nsbca = NULL;
    GFL_G3DResourceFree(focus_man->resource_nsbmd);
    focus_man->resource_nsbmd = NULL;
}

static void UnionEffect_StartFocus(FocusMan *focus_man, FieldActor *actor) {
    UnionEffectSlot *slot;

    // GFL_ASSERT written out: the game prints the names this code had before, for resource_nsbmd (res_nsbmd)
    if (!(focus_man->resource_nsbmd != NULL)) {
        GFL_DebugAssertFail("", 0, "focus_man->res_nsbmd != NULL");
    }
    slot = UnionEffect_GetFreeFocusSlot(focus_man);
    UnionEffect_InitFocusSlot(focus_man, slot, actor, focus_man->serial);
    focus_man->serial++;
}

static void UnionEffect_InitFocusSlot(FocusMan *focus_man, UnionEffectSlot *slot, FieldActor *actor, u16 serial) {
    MI_CpuFill8(slot, 0, sizeof(UnionEffectSlot));
    slot->actor = actor;
    slot->serial = serial;
    slot->model = GFL_G3DMdlCreate(focus_man->resource_nsbmd, 0, focus_man->resource_nsbmd);
    slot->anm = GFL_G3DAnimCreate(slot->model, focus_man->resource_nsbca, 0);
    slot->g3dActor = GFL_G3DActorCreate(slot->model, &slot->anm, 1);
    GFL_G3DActorBindAnim(slot->g3dActor, 0);
}

static void UnionEffect_FreeFocusSlot(UnionEffectSlot *slot) {
    GFL_G3DAnimFree(slot->anm);
    GFL_G3DActorFree(slot->g3dActor);
    GFL_G3DMdlFree(slot->model);
    MI_CpuFill8(slot, 0, sizeof(UnionEffectSlot));
}

static void UnionEffect_StepFocusSlot(UnionEffectSlot *slot) {
    GFL_G3DActorStepAnimFrameLoop(slot->g3dActor, 0, FX32_ONE);
    slot->frame++;
    if (slot->frame > FOCUS_FRAMES) {
        UnionEffect_FreeFocusSlot(slot);
    }
}

static void UnionEffect_DrawFocusSlot(UnionEffectSlot *slot, SRTMatrix *mtx) {
    CopyActorWPosition(slot->actor, &mtx->translation);
    mtx->translation.y -= 6 * FX32_ONE;
    GFL_G3DSystemDrawObjBBoxCull(slot->g3dActor, mtx);
}

static void UnionEffect_ExitFocus(FocusMan *focus_man) {
    if (focus_man->slot[0].g3dActor != NULL) {
        UnionEffect_FreeFocusSlot(&focus_man->slot[0]);
    }
}

static void UnionEffect_UpdateFocus(FocusMan *focus_man) {
    UnionEffectSlot *slot = &focus_man->slot[0];

    if (slot->g3dActor != NULL) {
        if (FieldActor_IsInUse(slot->actor) == TRUE) {
            UnionEffect_StepFocusSlot(slot);
        } else {
            UnionEffect_FreeFocusSlot(slot);
        }
    }
}

static void UnionEffect_DrawFocus(FocusMan *focus_man) {
    SRTMatrix mtx = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE }, { 0 } };

    MTX_Identity33_(&mtx.rotation);
    if (focus_man->slot[0].g3dActor != NULL && FieldActor_IsInUse(focus_man->slot[0].actor) == TRUE) {
        UnionEffect_DrawFocusSlot(&focus_man->slot[0], &mtx);
    }
}

static UnionEffectSlot *UnionEffect_GetFreeFocusSlot(FocusMan *focus_man) {
    int i;
    int oldest = 0;

    for (i = 0; i < FOCUS_SLOT_MAX; i++) {
        if (focus_man->slot[i].g3dActor == NULL) {
            return &focus_man->slot[i];
        }
        if (focus_man->slot[i].serial < focus_man->slot[oldest].serial) {
            oldest = i;
        }
    }
    UnionEffect_FreeFocusSlot(&focus_man->slot[oldest]);
    return &focus_man->slot[oldest];
}

static void UnionEffect_LoadMarks(MarkMan *mark_man, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(UNION_EFFECT_ARC_ID, heapId);
    BOOL ret;

    mark_man->resource_nsbmd_friend = GFL_G3DSystemReadArcToolResource(arc, UNION_EFFECT_MARK_FRIEND_NSBMD);
    mark_man->resource_nsbmd_played = GFL_G3DSystemReadArcToolResource(arc, UNION_EFFECT_MARK_PLAYED_NSBMD);
    ret = GFL_G3DResourceUploadTexData(mark_man->resource_nsbmd_friend);
    GFL_ASSERT(ret);
    ret = GFL_G3DResourceUploadTexData(mark_man->resource_nsbmd_played);
    GFL_ASSERT(ret);
    GFL_ArcToolFree(arc);
}

static void UnionEffect_UnloadMarks(MarkMan *mark_man) {
    GFL_G3DResourceFreeTexData(mark_man->resource_nsbmd_friend);
    GFL_G3DResourceFreeTexData(mark_man->resource_nsbmd_played);
    GFL_G3DResourceFree(mark_man->resource_nsbmd_friend);
    GFL_G3DResourceFree(mark_man->resource_nsbmd_played);
    mark_man->resource_nsbmd_friend = NULL;
    mark_man->resource_nsbmd_played = NULL;
}

static void UnionEffect_StartMark(MarkMan *mark_man, FieldActor *actor, BOOL played) {
    UnionEffectSlot *slot;

    // GFL_ASSERT written out: the game prints Game Freak's name for res_nsbmd_friend, res_nsbmd_friend
    if (!(mark_man->resource_nsbmd_friend != NULL)) {
        GFL_DebugAssertFail("", 0, "mark_man->res_nsbmd_tomo != NULL");
    }
    // GFL_ASSERT written out: the game prints Game Freak's name for res_nsbmd_played, res_nsbmd_asonda
    if (!(mark_man->resource_nsbmd_played != NULL)) {
        GFL_DebugAssertFail("", 0, "mark_man->res_nsbmd_asonda != NULL");
    }
    slot = UnionEffect_GetFreeMarkSlot(mark_man);
    UnionEffect_InitMarkSlot(mark_man, slot, actor, mark_man->serial, played);
    mark_man->serial++;
}

static void UnionEffect_InitMarkSlot(MarkMan *mark_man, UnionEffectSlot *slot, FieldActor *actor, u16 serial,
                                     BOOL played) {
    MI_CpuFill8(slot, 0, sizeof(UnionEffectSlot));
    slot->actor = actor;
    slot->serial = serial;
    if (played == FALSE) {
        slot->model = GFL_G3DMdlCreate(mark_man->resource_nsbmd_friend, 0, mark_man->resource_nsbmd_friend);
    } else {
        slot->model = GFL_G3DMdlCreate(mark_man->resource_nsbmd_played, 0, mark_man->resource_nsbmd_played);
    }
    slot->g3dActor = GFL_G3DActorCreate(slot->model, NULL, 0);
}

static void UnionEffect_FreeMarkSlot(UnionEffectSlot *slot) {
    GFL_G3DActorFree(slot->g3dActor);
    GFL_G3DMdlFree(slot->model);
    MI_CpuFill8(slot, 0, sizeof(UnionEffectSlot));
}

static void UnionEffect_StepMarkSlot(UnionEffectSlot *slot) {
}

static void UnionEffect_DrawMarkSlot(UnionEffectSlot *slot, SRTMatrix *mtx) {
    CopyActorWPosition(slot->actor, &mtx->translation);
    mtx->translation.y -= FX32_CONST(6.5);
    GFL_G3DSystemDrawObjBBoxCull(slot->g3dActor, mtx);
}

static void UnionEffect_ExitMarks(MarkMan *mark_man) {
    int i;

    for (i = 0; i < MARK_SLOT_MAX; i++) {
        if (mark_man->slot[i].g3dActor != NULL) {
            UnionEffect_FreeMarkSlot(&mark_man->slot[i]);
        }
    }
}

static void UnionEffect_UpdateMarks(MarkMan *mark_man) {
    int i;

    for (i = 0; i < MARK_SLOT_MAX; i++) {
        UnionEffectSlot *slot = &mark_man->slot[i];

        if (slot->g3dActor != NULL) {
            if (FieldActor_IsInUse(slot->actor) == TRUE) {
                UnionEffect_StepMarkSlot(slot);
            } else {
                UnionEffect_FreeMarkSlot(slot);
            }
        }
    }
}

static void UnionEffect_DrawMarks(MarkMan *mark_man) {
    SRTMatrix mtx = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE }, { 0 } };
    int i;

    MTX_Identity33_(&mtx.rotation);
    for (i = 0; i < MARK_SLOT_MAX; i++) {
        UnionEffectSlot *slot = &mark_man->slot[i];

        if (slot->g3dActor != NULL && FieldActor_IsInUse(slot->actor) == TRUE) {
            UnionEffect_DrawMarkSlot(slot, &mtx);
        }
    }
}

static UnionEffectSlot *UnionEffect_GetFreeMarkSlot(MarkMan *mark_man) {
    int i;
    int oldest = 0;

    for (i = 0; i < MARK_SLOT_MAX; i++) {
        if (mark_man->slot[i].g3dActor == NULL) {
            return &mark_man->slot[i];
        }
        if (mark_man->slot[i].serial < mark_man->slot[oldest].serial) {
            oldest = i;
        }
    }
    UnionEffect_FreeMarkSlot(&mark_man->slot[oldest]);
    return &mark_man->slot[oldest];
}
