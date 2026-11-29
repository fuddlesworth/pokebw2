#ifndef POKEBW2_FIELD_COMM_COMM_ACTOR_H
#define POKEBW2_FIELD_COMM_COMM_ACTOR_H

// Overlay 36's actors of the other players in a field communication. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

FieldCommActorSystem *FieldCommActorSystem_Create(u8 count, MMSystem *actorSystem, HeapID heapId, BOOL allowRun);
void FieldCommActorSystem_Free(FieldCommActorSystem *sys);
void FieldCommActorSystem_CreateActor(FieldCommActorSystem *sys, u32 netId, u16 modelId, const u16 *dir,
                                      const VecFx32 *pos, const u32 *hidden);
void FieldCommActorSystem_DeleteActor(FieldCommActorSystem *sys, u32 netId);
// Whether an actor is at a grid position, with its network ID; *index is the entry to look from, and moves past it
BOOL FieldCommActorSystem_FindActor(FieldCommActorSystem *sys, s16 x, s16 y, s16 z, u32 *netId, u32 *index);
// The init, delete and update functions of the move code of these actors, which follow their player's direction,
// position and visibility
void FieldCommActor_MoveInit(FieldActor *actor);
void FieldCommActor_MoveDelete(FieldActor *actor);
void FieldCommActor_Move(FieldActor *actor);

#endif // POKEBW2_FIELD_COMM_COMM_ACTOR_H
