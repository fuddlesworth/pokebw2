#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_LIST_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_LIST_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"

// The Pokémon World Tournament's list of Trainers, overlay 320 (which names wbt_list_graphic.c). It runs with a
// WorldTournamentSetup of field/wbt.h
#define OVERLAY_WORLD_TOURNAMENT_LIST OVERLAY_ID(320)

// Not from swan: the screen's heap
#define HEAPID_WORLD_TOURNAMENT_LIST 0x9d

extern const GameProcFunctions WORLD_TOURNAMENT_LIST_PROC_FUNCTIONS;

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_LIST_H
