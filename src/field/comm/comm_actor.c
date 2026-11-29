// The ROM names this file field_comm_actor.c.
// The actors of the other players in a field communication. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); FieldCommActor_MoveInit and FieldCommActor_Move are ours.
#include "types.h"
#include "constants/obj_codes.h"
#include "field/actor/actor.h"
#include "field/comm/comm_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/mi.h"

typedef struct {
    u32 netId;
    u16 actorDeleted;
    // Whether a player's actor that moves far in a frame is drawn running
    u16 allowRun;
    FieldActor *actor;
} FieldCommActorEntry;

struct FieldCommActorSystem {
    u16 count;
    u16 allowRun;
    MMSystem *actorSystem;
    FieldCommActorEntry *entries;
};

// What an actor's position block holds while it is another player's actor
typedef struct {
    const u16 *dir;
    const VecFx32 *pos;
    const u32 *hidden;
    FieldCommActorEntry *entry;
} FieldCommActorLink;

static void FieldCommActor_Reset(FieldCommActorEntry *entry);
static FieldActor *FieldCommActor_Add(FieldCommActorSystem *sys, u16 modelId, const u16 *dir, const VecFx32 *pos,
                                      const u32 *hidden, FieldCommActorEntry *entry);
static void FieldCommActor_SetMoveWork(FieldActor *actor, const u16 *dir, const VecFx32 *pos, const u32 *hidden,
                                       FieldCommActorEntry *entry);
static u16 FieldCommActor_ConvertDirection(u16 dir);

FieldCommActorSystem *FieldCommActorSystem_Create(u8 count, MMSystem *actorSystem, HeapID heapId, BOOL allowRun) {
    FieldCommActorSystem *sys = GFL_HeapAllocate(heapId, sizeof(FieldCommActorSystem), TRUE, "field_comm_actor.c", 93);

    sys->count = count;
    sys->allowRun = allowRun;
    sys->actorSystem = actorSystem;
    sys->entries = GFL_HeapAllocate(heapId, sizeof(FieldCommActorEntry) * count, TRUE, "field_comm_actor.c", 99);
    return sys;
}

void FieldCommActorSystem_Free(FieldCommActorSystem *sys) {
    u16 i;
    FieldCommActorEntry *entry = sys->entries;

    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->actor != NULL) {
            FieldCommActor_Reset(entry);
        }
    }
    GFL_HeapFree(sys->entries);
    GFL_HeapFree(sys);
}

void FieldCommActorSystem_CreateActor(FieldCommActorSystem *sys, u32 netId, u16 modelId, const u16 *dir,
                                      const VecFx32 *pos, const u32 *hidden) {
    u16 i;
    FieldCommActorEntry *entry = sys->entries;

    FieldCommActor_ConvertDirection(*dir);
    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->actor == NULL) {
            entry->actor = FieldCommActor_Add(sys, modelId, dir, pos, hidden, entry);
            entry->netId = netId;
            entry->allowRun = sys->allowRun;
            return;
        }
    }
}

void FieldCommActorSystem_DeleteActor(FieldCommActorSystem *sys, u32 netId) {
    u16 i;
    FieldCommActorEntry *entry = sys->entries;

    for (i = 0; i < sys->count; i++, entry++) {
        if (entry->actor != NULL && entry->netId == netId) {
            FieldCommActor_Reset(entry);
            return;
        }
    }
}

BOOL FieldCommActorSystem_FindActor(FieldCommActorSystem *sys, s16 x, s16 y, s16 z, u32 *netId, u32 *index) {
    u16 count = sys->count;
    FieldCommActorEntry *entry;

    if (*index < count) {
        entry = &sys->entries[*index];
        do {
            s16 dy;

            (*index)++;
            if (entry->actor == NULL) {
                // BUG: only the index moves past an empty entry, so the search stays on it to the end and misses the
                // actors of the entries after it
#ifdef BUGFIX
                entry++;
#endif
                continue;
            }
            dy = FieldActor_GetGPositionY(entry->actor) - y;
            if (dy < 0) {
                dy = -dy;
            }
            if (dy < 1 && CheckActorVolumeOverGPosition(entry->actor, x, z, TRUE)) {
                *netId = entry->netId;
                return TRUE;
            }
            entry++;
        } while (*index < count);
    }
    return FALSE;
}

static void FieldCommActor_Reset(FieldCommActorEntry *entry) {
    if (entry->actorDeleted == 0) {
        DeleteActor(entry->actor);
    }
    MI_CpuFill8(entry, 0, sizeof(FieldCommActorEntry));
}

// The entity that the actors are created from, with the model of each player filled in
static const ZoneNPC FIELD_COMM_ACTOR_NPC = {
    0xfc, 0, MOVE_CODE_COMM_ACTOR, ACTOR_EVENT_TYPE_NONE, 0, 0x7d0, 0, 0, 0, 0, 4, 4, FALSE, { { 0, 0, 0 } },
};

static FieldActor *FieldCommActor_Add(FieldCommActorSystem *sys, u16 modelId, const u16 *dir, const VecFx32 *pos,
                                      const u32 *hidden, FieldCommActorEntry *entry) {
    MMSystem *actorSystem = sys->actorSystem;
    ZoneNPC npc = FIELD_COMM_ACTOR_NPC;
    FieldActor *actor;

    npc.modelId = modelId;
    actor = CreateNewActorByEntityNoWKOBJCODE(actorSystem, &npc, 0);
    FieldCommActor_SetMoveWork(actor, dir, pos, hidden, entry);
    SetActorWPositionAll(actor, pos, FieldCommActor_ConvertDirection(*dir));
    FieldActor_SetHeightCalculationDisabled(actor, TRUE);
    FieldActor_SetMapAttributeDisabled(actor, TRUE);
    SetActorFlag32(actor, TRUE);
    SetActorCollisionEnabled(actor, FALSE);
    FieldActor_SetIgnoreDisableAll(actor, TRUE);
    FieldActor_SetMoveBitAttributeEffectOff(actor, TRUE);
    return actor;
}

void FieldCommActor_MoveInit(FieldActor *actor) {
    ClearActorPositionBlock(actor, sizeof(FieldCommActorLink));
}

void FieldCommActor_MoveDelete(FieldActor *actor) {
    FieldCommActorLink *link = GetNPCRailPositionPtrAddr(actor);

    link->entry->actorDeleted = 1;
}

void FieldCommActor_Move(FieldActor *actor) {
    FieldCommActorLink *link = GetNPCRailPositionPtrAddr(actor);
    VecFx32 pos;
    u32 state;

    CheckSetActorFaceDirection(actor, FieldCommActor_ConvertDirection(*link->dir));
    state = DRAW_STATUS_STOP;
    CopyActorWPosition(actor, &pos);
    if (pos.x != link->pos->x || pos.y != link->pos->y || pos.z != link->pos->z) {
        SetActorWPositionAll(actor, link->pos, GetActorFaceDirection(actor));
        state = DRAW_STATUS_WALK_8F;
        if (link->entry->allowRun != 0) {
            u16 objCode = FieldActor_GetObjCode(actor);

            if (objCode == OBJ_CODE_HERO || objCode == OBJ_CODE_HEROINE) {
                s32 dx;
                s32 dz;
                s32 distance = 0;

                dx = pos.x - link->pos->x;
                if (dx < 0) {
                    dx = -dx;
                }
                distance += dx;
                dz = pos.z - link->pos->z;
                if (dz < 0) {
                    dz = -dz;
                }
                if (distance + dz >= FX32_CONST(4)) {
                    state = DRAW_STATUS_ANIM_10;
                }
            }
        }
    }
    FieldActor_SetDrawStatus(actor, state);
    if (link->hidden != NULL) {
        BOOL hide = FALSE;

        if (*link->hidden == 1) {
            hide = TRUE;
        }
        SetActorHidden(actor, hide);
    }
}

static void FieldCommActor_SetMoveWork(FieldActor *actor, const u16 *dir, const VecFx32 *pos, const u32 *hidden,
                                       FieldCommActorEntry *entry) {
    FieldCommActorLink *link = GetNPCRailPositionPtrAddr(actor);

    link->dir = dir;
    link->pos = pos;
    link->hidden = hidden;
    link->entry = entry;
}

static u16 FieldCommActor_ConvertDirection(u16 dir) {
    return dir;
}
