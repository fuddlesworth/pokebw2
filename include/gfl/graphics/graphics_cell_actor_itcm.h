#ifndef POKEBW2_GFL_GRAPHICS_GRAPHICS_CELL_ACTOR_ITCM_H
#define POKEBW2_GFL_GRAPHICS_GRAPHICS_CELL_ACTOR_ITCM_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"

// The renderers of a unit's actors, which clact.c picks by the unit's visibleAnimOnly and sharedParams. mainRenderer
// is swan's name
void mainRenderer(CellActorUnit *unit);
void visibleAnimRenderer(CellActorUnit *unit);
void sharedParamsRenderer(CellActorUnit *unit);
void sharedParamsVisibleAnimRenderer(CellActorUnit *unit);

#endif // POKEBW2_GFL_GRAPHICS_GRAPHICS_CELL_ACTOR_ITCM_H
