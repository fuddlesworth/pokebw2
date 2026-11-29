#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"

// The Pokémon World Tournament's downloaded tournaments (t_download.c), of overlay 326: the tournaments received over
// Wi-Fi, the ones kept in the save, and their details. It runs with a WorldTournamentOv326Param2 of field/wbt.h. The
// names are ours
#define OVERLAY_WORLD_TOURNAMENT_DOWNLOAD OVERLAY_ID(326)

extern const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_PROC_FUNCTIONS;

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_H
