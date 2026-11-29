#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's screen for entering a battle video's number (br_codein_proc.c, overlay 268), which br_core.c
// runs as BR_PROCID_CODEIN with a BrCodeInProcParam. The name is a guess: the ROM gives none

extern const GameProcFunctions BR_CODEIN_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PROC_H
