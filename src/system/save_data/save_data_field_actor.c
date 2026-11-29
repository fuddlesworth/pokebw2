#include "types.h"
#include "field/actor/actor.h"
#include "field/actor/actor_internal.h"
#include "gfl/gfl_gf_standard.h"
#include "system/save_data/save_data_field_actor.h"

// The save block of the field's actors, and the index of an object code's record, which the actors' system reads its
// configs with. The ROM has no string for the file, so the name is descriptive. Block 0x29.

#define GRID_CENTER(n) ((n) * FX32_CONST(16) + FX32_CONST(8))

static void ActorSave_SaveActor(FieldActor *actor, FieldActorSaveEntry *entry);
static void ActorSave_LoadActor(FieldActor *actor, const FieldActorSaveEntry *entry, MMSystem *system);
static BOOL ActorSave_IterateSaveActor(const MMSystem *system, FieldActor **actor, u32 *index);
static FieldActor *ActorSave_IterateLoadActor(const MMSystem *system);

u32 ActorSave_GetBlockSize(void) {
    return sizeof(FieldActorSave);
}

void ActorSave_Init(FieldActorSave *save) {
    MI_CpuFill8(save, 0, ActorSave_GetBlockSize());
}

void ActorSave_Save(MMSystem *system, FieldActorSave *save) {
    u32 index = 0;
    FieldActor *actor;
    FieldActorSaveEntry *entry = save->actors;

    ActorSave_Init(save);
    while (ActorSave_IterateSaveActor(system, &actor, &index) == TRUE) {
        if (!(actor->movementFlags & 0x100000)) {
            ActorSave_SaveActor(actor, entry);
            entry++;
        }
    }
}

void ActorSave_Load(MMSystem *system, FieldActorSave *save) {
    u32 i;
    FieldActorSaveEntry *entry = save->actors;

    for (i = 0; i < FIELD_ACTOR_SAVE_COUNT; i++) {
        if (entry->flags & 1) {
            ActorSave_LoadActor(ActorSave_IterateLoadActor(system), entry, system);
        }
        entry++;
    }
    system->actorCount = i;
}

static void ActorSave_SaveActor(FieldActor *actor, FieldActorSaveEntry *entry) {
    entry->flags = actor->flags;
    entry->collisionWidth = actor->collisionWidth;
    entry->collisionHeight = actor->collisionHeight;
    entry->uid = actor->uid;
    entry->zoneId = actor->zoneId;
    entry->modelId = actor->modelId;
    entry->moveCode = actor->moveCode;
    entry->evType = actor->evType;
    entry->spawnFlag = actor->spawnFlag;
    entry->scriptId = actor->scriptId;
    entry->defaultDirection = actor->defaultDirection;
    entry->faceDirection = actor->faceDirection;
    entry->motionDirection = actor->motionDirection;
    entry->userParam0 = actor->userParam0;
    entry->userParam1 = actor->userParam1;
    entry->userParam2 = actor->userParam2;
    entry->areaW = actor->areaW;
    entry->areaH = actor->areaH;
    entry->defaultGPositionX = actor->defaultGPosition.x;
    entry->defaultGPositionY = actor->defaultGPosition.y;
    entry->defaultGPositionZ = actor->defaultGPosition.z;
    entry->gPositionX = actor->gPos.x;
    entry->gPositionY = actor->gPos.y;
    entry->gPositionZ = actor->gPos.z;
    entry->wPositionY = actor->wPosition.y;
    MI_CpuCopy8(&actor->defaultRailPosition, entry->railPosition, sizeof(entry->railPosition));
    MI_CpuCopy8(actor->moveSubProcWork, entry->moveSubProcWork, sizeof(entry->moveSubProcWork));
}

// Puts the actor at the center of its tile, at the saved height
static inline void ActorSave_SetActorPosition(FieldActor *actor, const FieldActorSaveEntry *entry) {
    VecFx32 pos = { 0, 0, 0 };

    actor->initGPosition.x = actor->gPos.x;
    pos.x = GRID_CENTER(actor->gPos.x);
    actor->initGPosition.y = actor->gPos.y;
    pos.y = entry->wPositionY;
    actor->initGPosition.z = actor->gPos.z;
    pos.z = GRID_CENTER(actor->gPos.z);
    actor->wPosition = pos;
}

static void ActorSave_LoadActor(FieldActor *actor, const FieldActorSaveEntry *entry, MMSystem *system) {
    const FieldActorConfig *config;

    MI_CpuFill8(actor, 0, sizeof(FieldActor));
    actor->flags = entry->flags;
    actor->collisionWidth = entry->collisionWidth;
    actor->collisionHeight = entry->collisionHeight;
    actor->uid = entry->uid;
    actor->zoneId = entry->zoneId;
    actor->modelId = entry->modelId;
    actor->moveCode = entry->moveCode;
    actor->evType = entry->evType;
    actor->spawnFlag = entry->spawnFlag;
    actor->scriptId = entry->scriptId;
    actor->defaultDirection = entry->defaultDirection;
    actor->faceDirection = entry->faceDirection;
    actor->motionDirection = entry->motionDirection;
    actor->userParam0 = entry->userParam0;
    actor->userParam1 = entry->userParam1;
    actor->userParam2 = entry->userParam2;
    actor->areaW = entry->areaW;
    actor->areaH = entry->areaH;
    actor->defaultGPosition.x = entry->defaultGPositionX;
    actor->defaultGPosition.y = entry->defaultGPositionY;
    actor->defaultGPosition.z = entry->defaultGPositionZ;
    actor->gPos.x = entry->gPositionX;
    actor->gPos.y = entry->gPositionY;
    actor->gPos.z = entry->gPositionZ;
    MI_CpuCopy8(entry->railPosition, &actor->defaultRailPosition, sizeof(entry->railPosition));
    MI_CpuCopy8(entry->moveSubProcWork, actor->moveSubProcWork, sizeof(entry->moveSubProcWork));
    actor->actorSystem = system;

    ActorSave_SetActorPosition(actor, entry);

    actor->flags &= ~1;
    GetNPCMdlInfoForOBJCODE(system, actor->modelId, &actor->config);
    actor->flags |= 1;
    config = &actor->config;
    actor->modelPositionOffsetX = config->wPositionOffsetX;
    actor->modelPositionOffsetY = config->wPositionOffsetY;
    actor->modelPositionOffsetZ = config->wPositionOffsetZ;

    actor->flags |= 1;
    actor->movementFlags |= 0x800;
    if (actor->flags & 2) {
        actor->movementFlags |= 1;
    }
}

// Steps through the system's actors from *index, as field_actor.c's NextActor does
static BOOL ActorSave_IterateSaveActor(const MMSystem *system, FieldActor **actor, u32 *index) {
    u32 limit = system->actorCapacity;
    FieldActor *candidate;

    if (*index < limit) {
        candidate = &system->actorHeap[*index];
        do {
            (*index)++;
            if (candidate->flags & 1) {
                *actor = candidate;
                return TRUE;
            }
            candidate++;
        } while (*index < limit);
    }
    return FALSE;
}

// The first actor of the system that isn't in use, or NULL
static FieldActor *ActorSave_IterateLoadActor(const MMSystem *system) {
    int i = 0;
    int limit = system->actorCapacity;
    FieldActor *actor = system->actorHeap;

    do {
        if (!(actor->flags & 1)) {
            return actor;
        }
        i++;
        actor++;
    } while (i < limit);
    return NULL;
}

u32 GetIndexOfObjID(u16 objCode) {
    if (objCode < 0x179) {
        return objCode;
    }
    if (objCode >= 0x1000 && objCode < 0x126c) {
        return (u16)(objCode - 0x1000 + 0x179);
    }
    if (objCode >= 0x2000 && objCode < 0x200b) {
        return (u16)(objCode - 0x2000 + 0x3e5);
    }
    return 10;
}
