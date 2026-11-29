#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_PROC_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "gfl/task/task_proc_system.h"

// The Battle Recorder's battle video screen (br_record_proc.c, overlay 268), which br_core.c runs as
// BATTLE_RECORDER_PROCID_RECORD with a BattleRecorderRecordProcParam. The name is a guess: the ROM gives none

// The ROM's name for the last of the saved slots, BATTLE_RECORDER_RECORD_MODE_OTHER3, which an assert of the screen
// keeps
#define BATTLE_RECORDER_RECODE_PROC_OTHER_02 BATTLE_RECORDER_RECORD_MODE_OTHER3

extern const GameProcFunctions BATTLE_RECORDER_RECORD_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_PROC_H
