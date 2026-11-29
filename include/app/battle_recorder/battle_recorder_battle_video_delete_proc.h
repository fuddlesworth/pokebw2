#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's battle video deletion screen (br_bvdelete_proc.c, overlay 268), which br_core.c runs as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE with a BattleRecorderBattleVideoDeleteProcParam. The name is a guess: the
// ROM gives none

// The number of saved slots, which the screen's mode is one of. The name is the ROM's, from an assert of the screen
#define BATTLE_RECORDER_BATTLE_VIDEO_DELETE_MODE_MAX BATTLE_RECORDER_RECORD_NUMBER

extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_DELETE_PROC_H
