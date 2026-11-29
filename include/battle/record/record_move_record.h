#ifndef POKEBW2_BATTLE_RECORD_RECORD_MOVE_RECORD_H
#define POKEBW2_BATTLE_RECORD_RECORD_MOVE_RECORD_H

// Overlay 169's btl_move_rec.c, named after the ring of move records it keeps: every move a
// mon uses in the battle, with the turn it was used in. Names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0) where it has them

#include "types.h"
#include "struct_decls.h"

#define BATTLE_MOVE_RECORD_MAX 120

typedef struct BattleMoveRecordEntry {
    u32 turn;
    u16 move;
    u8 monId;
    u8 succeeded; // set when the move took effect (BattleMoveRecord_MarkLastSucceeded)
} BattleMoveRecordEntry;

// The newest record is the one before head; head wraps around over the oldest
typedef struct BattleMoveRecord {
    u32 head;
    BattleMoveRecordEntry records[BATTLE_MOVE_RECORD_MAX];
} BattleMoveRecord;

// Empties the ring
void BattleMoveRecord_Init(BattleMoveRecord *record);
// Records a use of a move by a mon in a turn
void BattleMoveRecord_Add(BattleMoveRecord *record, u16 move, u32 turn, u8 monId);
// Marks the newest record as a move that took effect
void BattleMoveRecord_MarkLastSucceeded(BattleMoveRecord *record);
// Whether a move was used in a turn
BOOL BattleMoveRecord_IsUsed(BattleMoveRecord *record, u16 move, u32 turn);
// How many times a move was used in a turn
u32 GetUsedMoveCount(BattleMoveRecord *record, u16 move, u32 turn);
// The newest move of a turn that took effect, or MOVE_NONE
u16 BattleMoveRecord_GetSucceededMove(BattleMoveRecord *record, u32 turn);

#endif // POKEBW2_BATTLE_RECORD_RECORD_MOVE_RECORD_H
