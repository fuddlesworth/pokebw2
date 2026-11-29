#ifndef POKEBW2_FIELD_PLAYER_PLAYER_NO_GRID_H
#define POKEBW2_FIELD_PLAYER_PLAYER_NO_GRID_H

// The field player's rail movement, overlay 36's field_player_nogrid.c. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

FieldPlayerNoGrid *FieldPlayerRail_Create(FieldPlayerCore *core, HeapID heapId);
void FieldPlayerRail_Delete(FieldPlayerNoGrid *noGrid);
void FieldPlayerRail_AttachActor(FieldPlayerNoGrid *noGrid, const RailPosition *pos);
void FieldPlayerRail_ClearRailWork(FieldPlayerNoGrid *noGrid);
void FieldPlayerRail_UpdateMovement(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys);
BOOL FieldPlayerRail_IsBlocked(FieldPlayerNoGrid *noGrid);
BOOL FieldPlayerRail_IsForcedMove(FieldPlayerNoGrid *noGrid);
void FieldPlayerRail_SetRailPosition(FieldPlayerNoGrid *noGrid, const RailPosition *pos);
// swan's name, though it takes the rail player
void FieldPlayerCore_GetRailPosition(FieldPlayerNoGrid *noGrid, RailPosition *pos);
void FieldPlayerRail_GetRailLocationByDirection(FieldPlayerNoGrid *noGrid, u16 dir, RailPosition *pos);
void FieldPlayerRail_GetWorldPosition(FieldPlayerNoGrid *noGrid, VecFx32 *pos);
RailUnit *FieldPlayerRail_GetRailWork(FieldPlayerNoGrid *noGrid);
void FieldPlayerRail_EndBlockedWalk(FieldPlayerNoGrid *noGrid);

#endif // POKEBW2_FIELD_PLAYER_PLAYER_NO_GRID_H
