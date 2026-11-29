#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_GRAPHIC_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_GRAPHIC_H

#include "types.h"
#include "gfl/heap/heap.h"

// wbt_download_net_graphic.c, overlay 327: the BGs and the cell actor system of the tournament download's screens. The
// name is the ROM's string, from GFL_HeapAllocate's call. The function names are ours

typedef struct WorldTournamentDownloadNetGraphic WorldTournamentDownloadNetGraphic;

WorldTournamentDownloadNetGraphic *WorldTournamentDownloadNetGraphic_Create(u32 layout, HeapID heapId);
void WorldTournamentDownloadNetGraphic_Free(WorldTournamentDownloadNetGraphic *graphic);
void WorldTournamentDownloadNetGraphic_Update(WorldTournamentDownloadNetGraphic *graphic);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_GRAPHIC_H
