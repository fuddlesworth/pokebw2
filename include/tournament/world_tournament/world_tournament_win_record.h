#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_WIN_RECORD_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_WIN_RECORD_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"

// The Pokémon World Tournament's win record (win_record.c), of overlay 326, which runs with a WorldTournamentOv326Param
// of field/wbt.h. The names are ours
#define OVERLAY_WIN_RECORD OVERLAY_ID(326)

extern const GameProcFunctions WIN_RECORD_PROC_FUNCTIONS;

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_WIN_RECORD_H
