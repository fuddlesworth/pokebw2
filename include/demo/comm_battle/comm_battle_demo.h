#ifndef POKEBW2_DEMO_COMM_BATTLE_COMM_BATTLE_DEMO_H
#define POKEBW2_DEMO_COMM_BATTLE_COMM_BATTLE_DEMO_H

#include "types.h"
#include "battle/battle_proc.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The screen before and after a link battle, overlay 305 (comm_btl_demo.c): the trainers' names and their parties as
// rows of Poké Balls around a "VS", and after the battle the Pokémon each side has left and who won
#define OVERLAY_COMM_BATTLE_DEMO OVERLAY_ID(305)

// The screen's heap. Our name, not swan's
#define HEAPID_COMM_BATTLE_DEMO 0x74

// What the screen shows, BattlePlayers' demoType: the introduction or the result, of a battle of two or of four players
enum {
    COMM_BATTLE_DEMO_TYPE_NONE,
    COMM_BATTLE_DEMO_TYPE_SINGLE_START,
    COMM_BATTLE_DEMO_TYPE_SINGLE_END,
    COMM_BATTLE_DEMO_TYPE_MULTI_START,
    COMM_BATTLE_DEMO_TYPE_MULTI_END,
};

// BattlePlayers' result, for the first player's side
enum {
    COMM_BATTLE_DEMO_RESULT_WINDOW,
    COMM_BATTLE_DEMO_RESULT_LOSE,
    COMM_BATTLE_DEMO_RESULT_DRAW,
};

// What the result screen shows a Pokémon as, a BattlePlayer's order[]
enum {
    COMM_BATTLE_DEMO_POKEMON_HEALTHY,
    COMM_BATTLE_DEMO_POKEMON_SICK,
    COMM_BATTLE_DEMO_POKEMON_FAINTED,
    COMM_BATTLE_DEMO_POKEMON_NONE,
};

// What the screen is called with
typedef struct {
    BattlePlayers battle;
    // Set for the Wi-Fi competition, which has its own background and sounds
    BOOL competition;
    // Where the result screen counts the battle and its result, or NULL
    GameRecords *records;
} CommBattleDemoParam;

extern const GameProcFunctions CommBattleDemoProc;

#endif // POKEBW2_DEMO_COMM_BATTLE_COMM_BATTLE_DEMO_H
