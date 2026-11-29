#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_UTIL_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_UTIL_H

#include "types.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// wbt_download_net_util.c, overlay 327: the process that downloads the tournaments from the Wi-Fi server, run by
// wbt_download_sys.c between the login and the logout. The name is the ROM's string, from GFL_HeapAllocate's call.
// Our names

// The download result consumed by wbt_download_sys.c.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_VALID_FILE = 0,
    WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_RETRY_LOGIN = 1,
    WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_NO_VALID_FILE = 2,
};

// What wbt_download_sys.c gives the download
typedef struct {
    GameData *gameData;
    // The buffer that the file is received into, 0xe000 bytes
    void *buffer;
    // 0 once a valid file is received, 1 if the network failed (log in again), 2 if no valid file came
    u32 result;
} WorldTournamentDownloadNetNetParam;

extern const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_NET_NET_PROC_FUNCTIONS;

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_NET_UTIL_H
