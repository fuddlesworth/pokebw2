#ifndef POKEBW2_BATTLE_RECORD_RECORD_FAINT_RECORD_H
#define POKEBW2_BATTLE_RECORD_RECORD_FAINT_RECORD_H

// Overlay 169's btl_faintrec.c, named descriptively: the record of the mons that fainted in the last four turns,
// kept by the battle server flow (the "dead record" of other Gen 5 battle decomps). Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "struct_decls.h"

#define BATTLE_FAINT_RECORD_TURNS 4
#define BATTLE_FAINT_RECORD_MAX_MONS 24
#define BATTLE_FAINT_RECORD_NO_MON 0x1f

// The mons that fainted in one turn, in the order they did
typedef struct BattleFaintRecordTurn {
    u8 count;
    u8 handled[BATTLE_FAINT_RECORD_MAX_MONS]; // set once the server flow has dealt with the faint
    u8 monIds[BATTLE_FAINT_RECORD_MAX_MONS];
} BattleFaintRecordTurn;

// Turn 0 is the current turn, 1 the one before it, and so on
typedef struct BattleFaintRecord {
    BattleFaintRecordTurn turns[BATTLE_FAINT_RECORD_TURNS];
} BattleFaintRecord;

// Empties the record of all turns
void BattleFaintRecord_Init(BattleFaintRecord *record);
// Moves every turn one back, and starts an empty current turn
void BattleFaintRecord_NextTurn(BattleFaintRecord *record);
// Records a mon that fainted in the current turn
void BattleFaintRecord_Add(BattleFaintRecord *record, u8 monId);
// How many mons fainted in a turn
u32 BattleFaintRecord_GetCount(BattleFaintRecord *record, u32 turn);
// The mon that fainted in a turn at an index, or BATTLE_FAINT_RECORD_NO_MON
u8 BattleFaintRecord_GetMonId(BattleFaintRecord *record, u32 turn, u8 index);
BOOL BattleFaintRecord_IsHandled(BattleFaintRecord *record, u32 turn, u8 index);
void BattleFaintRecord_SetHandled(BattleFaintRecord *record, u32 turn, u8 index);
// The mon that fainted last, in the newest turn where one did, or BATTLE_FAINT_RECORD_NO_MON
u8 BattleFaintRecord_GetLastFainted(BattleFaintRecord *record);

#endif // POKEBW2_BATTLE_RECORD_RECORD_FAINT_RECORD_H
