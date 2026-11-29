#ifndef POKEBW2_FIELD_MAP_MAP_CONTROL_HYBRID_H
#define POKEBW2_FIELD_MAP_MAP_CONTROL_HYBRID_H

// The controller of maps with both grid and rail movement, overlay 36's fieldmap_ctrl_hybrid.c. Function names from
// swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"

typedef struct {
    // The controller type in use, 0 for the grid and 1 for a rail, 2 until the first is set
    u32 activeType;
    FieldPlayer *player;
    // On a rail, what FieldPlayer_IsNoGridForcedMove last returned: then the player keeps moving its way
    u32 forcedMove;
} FieldMapControlHybrid;

u32 FieldMapControlHybrid_GetActiveTypeID(FieldMapControlHybrid *controller);
void FieldMapControlHybrid_Create(Field *field, VecFx32 *pos, u16 dir);
void FieldMapControlHybrid_Free(Field *field);
void FieldMapControlHybrid_Update(Field *field, VecFx32 *pos);
VecFx32 *FieldMapControlHybrid_GetPosition(Field *field);
// Moves the player to the other kind of movement where it stands, if it can
void FieldMapControlHybrid_ReplacePlayer(FieldMapControlHybrid *controller, Field *field);

#endif // POKEBW2_FIELD_MAP_MAP_CONTROL_HYBRID_H
