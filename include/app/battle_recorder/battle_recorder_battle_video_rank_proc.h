#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's battle video list screen (br_bvrank_proc.c, overlay 268), which br_core.c runs as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK with a BattleRecorderBattleVideoRankProcParam. The name is a guess: the ROM
// gives none

// The list the screen downloads from the Global Link, in its mode: one of the server's three lists, which the menu
// chooses, or the videos that the search screen asked for
enum {
    BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST1,
    BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST3,
    BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST2,
    BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH,
};

extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_H
