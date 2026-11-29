#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RANDOM_MATCH_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RANDOM_MATCH_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's Random Matchup records screen (br_rndmatch_proc.c, overlay 268), which br_core.c runs as
// BR_PROCID_RNDMATCH with a BrRndMatchProcParam. The name is a guess: the ROM gives none

extern const GameProcFunctions BR_RNDMATCH_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RANDOM_MATCH_PROC_H
