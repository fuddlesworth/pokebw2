#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's battle video upload screen (br_bvsend_proc.c, overlay 268), which br_core.c runs as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEND with a BattleRecorderBattleVideoSendProcParam. The name is a guess: the ROM
// gives none

extern const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BATTLE_VIDEO_SEND_PROC_H
