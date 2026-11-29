#ifndef POKEBW2_BATTLE_VIEW_VIEW_TIMER_H
#define POKEBW2_BATTLE_VIEW_VIEW_TIMER_H

// Overlay 168's btlv_timer.c (named by its string), the two countdowns of a timed battle on the upper screen: the
// battle's time and the time to choose a command, as minutes and seconds. The names are ours; swan has none for this
// file

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

BattleViewTimer *BattleViewTimer_Create(HeapID heapId);
void BattleViewTimer_Delete(BattleViewTimer *timer);
// Creates the digits of each countdown whose limit isn't 0, at most 5999 seconds (99:59), starts both and hides them
void BattleViewTimer_Start(BattleViewTimer *timer, s32 battleLimit, s32 commandLimit);
// Shows or hides a countdown, restarting it from its limit when both visible and restart are TRUE
void BattleViewTimer_SetVisible(BattleViewTimer *timer, int which, BOOL visible, BOOL restart);
// Whether a countdown has run out
BOOL BattleViewTimer_IsTimeUp(BattleViewTimer *timer, int which);

// The battle countdown and command-selection countdown, respectively.
enum {
    BATTLE_VIEW_TIMER_BATTLE = 0,
    BATTLE_VIEW_TIMER_COMMAND = 1,
};

#endif // POKEBW2_BATTLE_VIEW_VIEW_TIMER_H
