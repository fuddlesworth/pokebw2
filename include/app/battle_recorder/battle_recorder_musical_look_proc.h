#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_MUSICAL_LOOK_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_MUSICAL_LOOK_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The Battle Recorder's musical photo viewing screen (br_musical_look_proc.c, overlay 270), which br_core.c runs as
// BATTLE_RECORDER_PROCID_MUSICAL_LOOK. The name is a guess: the ROM gives none

typedef struct {
    BattleRecorderFade *fade;
    BattleRecorderSidebar *sidebar;
    BattleRecorderGraphic *graphic;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderNet *net;
    GameData *gameData;
} BattleRecorderMusicalLookProcParam;

extern const GameProcFunctions BATTLE_RECORDER_MUSICAL_LOOK_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_MUSICAL_LOOK_PROC_H
