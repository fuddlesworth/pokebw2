#ifndef POKEBW2_BATTLE_BATTLE_RESULT_H
#define POKEBW2_BATTLE_BATTLE_RESULT_H

#include "types.h"

// How a battle ended for the player, swan's BattleResult (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), and
// BATTLE_RESULT_NOT_SET (ours), the main module's result until one is set
enum {
    BATTLE_RESULT_DEFEAT,
    BATTLE_RESULT_VICTORY,
    BATTLE_RESULT_DRAW,
    BATTLE_RESULT_FLEE,
    BATTLE_RESULT_FLEE_FOE,
    BATTLE_RESULT_CAPTURE,
    BATTLE_RESULT_6,
    BATTLE_RESULT_NOT_SET,
};

BOOL IsBattleResultDefeat(u32 result, u32 battleType);
u32 GetWildBattleResultByCombined(u32 result);

#endif // POKEBW2_BATTLE_BATTLE_RESULT_H
