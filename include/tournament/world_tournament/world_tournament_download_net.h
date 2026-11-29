#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// Downloads battle tournaments over Wi-Fi
#define OVERLAY_WORLD_TOURNAMENT_DOWNLOAD_NET OVERLAY_ID(327)

typedef struct {
    GameSystem *gsys;
    GameData *gameData;
} WorldTournamentDownloadNetParam;

extern const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_NET_PROC_FUNCTIONS;

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_H
