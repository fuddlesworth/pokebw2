#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_MUSICAL_SEND_PROC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_MUSICAL_SEND_PROC_H

#include "types.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The Battle Recorder's musical photo sending screen (br_musical_send_proc.c, overlay 269), which br_core.c runs as
// BATTLE_RECORDER_PROCID_MUSICAL_SEND. The name is a guess: the ROM gives none

typedef struct {
    BattleRecorderFade *fade;
    BattleRecorderSidebar *sidebar;
    BattleRecorderGraphic *graphic;
    BattleRecorderResource *res;
    BattleRecorderProcSystem *procSystem;
    BattleRecorderNet *net;
    GameData *gameData;
    // TRUE if the player chose to send the photo, FALSE if they went back, which makes the menu fade in differently
    BOOL isSend;
} BattleRecorderMusicalSendProcParam;

extern const GameProcFunctions BATTLE_RECORDER_MUSICAL_SEND_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_MUSICAL_SEND_PROC_H
