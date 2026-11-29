#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_SELECT_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_SELECT_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The screen that asks whether to save the battle that just ended as the Battle Video, overlay 306, named after the
// ROM's "btl_rec_sel.c". Battles against another player, the Battle Subway and Wi-Fi matches show it

#define OVERLAY_BATTLE_RECORD_SELECT OVERLAY_ID(306)

// The screen's heap. Our name
#define HEAPID_BATTLE_RECORD_SELECT 0x75

// What the screen is called with
typedef struct {
    GameData *gameData;
    // Whether the other player's game can record the battle; "You cannot record videos with this Trainer" if not
    BOOL compatible;
    // Whether the other player is at the same screen, which puts a time limit on the choice and waits for them at the
    // end
    BOOL comm;
    // Whether the battle was recorded at all; "The last battle cannot be recorded" if not
    BOOL recorded;
    // The battle mode's index and the header's counter, for BattleRecord_FinishAndSaveSlot
    u32 mode;
    s32 counter;
} BattleRecordSelectParam;

extern const GameProcFunctions BattleRecordSelectProcFunctions;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RECORD_SELECT_H
