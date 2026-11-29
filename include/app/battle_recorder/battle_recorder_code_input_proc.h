#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's screen for entering a battle video's number (br_codein_proc.c, overlay 268), which br_core.c
// runs as BATTLE_RECORDER_PROCID_CODE_INPUT with a BattleRecorderCodeInputProcParam. The name is a guess: the ROM gives
// none

extern const GameProcFunctions BATTLE_RECORDER_CODE_INPUT_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PROC_H
