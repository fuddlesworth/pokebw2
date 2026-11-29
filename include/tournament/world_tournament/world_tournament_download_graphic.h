#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_GRAPHIC_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_GRAPHIC_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

// t_download_graphic.c: the BGs and cell actors of the Pokémon World Tournament's downloaded tournaments. The names
// are ours

typedef struct WorldTournamentDownloadGraphic WorldTournamentDownloadGraphic;

WorldTournamentDownloadGraphic *WorldTournamentDownloadGraphic_Create(u32 layout, HeapID heapId);
void WorldTournamentDownloadGraphic_Delete(WorldTournamentDownloadGraphic *graphic);
// Called every frame
void WorldTournamentDownloadGraphic_Main(WorldTournamentDownloadGraphic *graphic);
// Begin and end the frame's 3D, which the screen doesn't draw
void WorldTournamentDownloadGraphic_Begin3D(WorldTournamentDownloadGraphic *graphic);
void WorldTournamentDownloadGraphic_End3D(WorldTournamentDownloadGraphic *graphic);
CellActorUnit *WorldTournamentDownloadGraphic_GetCellActorUnit(WorldTournamentDownloadGraphic *graphic);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_GRAPHIC_H
