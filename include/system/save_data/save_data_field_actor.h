#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_FIELD_ACTOR_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_FIELD_ACTOR_H

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// Block 0x29, the field's actors (field_actor_savedata.c, a descriptive name).

#define FIELD_ACTOR_SAVE_COUNT 64

// What is kept of an actor, with the fields of FieldActor narrowed
typedef struct {
    u32 flags;
    u8 collisionWidth;
    u8 collisionHeight;
    u16 padding6;
    u8 uid;
    u8 moveCode;
    s8 areaW;
    s8 areaH;
    s8 defaultDirection;
    s8 faceDirection;
    s8 motionDirection;
    u16 zoneId;
    u16 modelId;
    u16 evType;
    u16 spawnFlag;
    u16 scriptId;
    u16 userParam0;
    u16 userParam1;
    u16 userParam2;
    s16 defaultGPositionX;
    s16 defaultGPositionY;
    s16 defaultGPositionZ;
    s16 gPositionX;
    s16 gPositionY;
    s16 gPositionZ;
    fx32 wPositionY;
    // The actor's rail position and the word after it
    u8 railPosition[0x10];
    // The actor's move sub-proc work, as FieldActor.moveSubProcWork
    u8 moveSubProcWork[0x10];
} FieldActorSaveEntry;

typedef struct FieldActorSave {
    FieldActorSaveEntry actors[FIELD_ACTOR_SAVE_COUNT];
} FieldActorSave;

u32 ActorSave_GetBlockSize(void);
void ActorSave_Init(FieldActorSave *save);
// Saves the system's actors, but for those with movement flag 0x100000, and makes the system's actors those of a save
void ActorSave_Save(MMSystem *system, FieldActorSave *save);
void ActorSave_Load(MMSystem *system, FieldActorSave *save);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_FIELD_ACTOR_H
