#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's battle video search screen (br_bvsearch_proc.c, overlay 268), which br_core.c runs as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH with a BattleRecorderBattleVideoSearchProcParam. The name is a guess: the
// ROM gives none

extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_H
