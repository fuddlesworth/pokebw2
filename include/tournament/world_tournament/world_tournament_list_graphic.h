#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_LIST_GRAPHIC_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_LIST_GRAPHIC_H

// The BGs and cell actors of the Pokémon World Tournament's list of Trainers (overlay 320), named after the ROM's
// "wbt_list_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct WorldTournamentListGraphic WorldTournamentListGraphic;

WorldTournamentListGraphic *WorldTournamentListGraphic_Create(u32 layout, HeapID heapId);
void WorldTournamentListGraphic_Free(WorldTournamentListGraphic *graphic);
void WorldTournamentListGraphic_Update(WorldTournamentListGraphic *graphic);
// Around the frame's 3D drawing, of which the screen has none
void WorldTournamentListGraphic_Begin3D(WorldTournamentListGraphic *graphic);
void WorldTournamentListGraphic_End3D(WorldTournamentListGraphic *graphic);
CellActorUnit *WorldTournamentListGraphic_GetCellActorUnit(WorldTournamentListGraphic *graphic);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_LIST_GRAPHIC_H
