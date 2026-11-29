#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's battle video saving screen (br_bvsave_proc.c, overlay 268), which br_core.c runs as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SAVE with a BattleRecorderBattleVideoSaveProcParam. The name is a guess: the ROM
// gives none

extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SAVE_PROC_H
