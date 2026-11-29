#include "battle/record/record_move_record.h"
#include "types.h"
#include "constants/moves.h"
#include "gfl/gfl_gf_standard.h"

void BattleMoveRecord_Init(BattleMoveRecord *record) {
    u32 i;

    MI_CpuFill8(record, 0, sizeof(BattleMoveRecord));
    record->head = 0;
    for (i = 0; i < BATTLE_MOVE_RECORD_MAX; i++) {
        record->records[i].move = MOVE_NONE;
    }
}

void BattleMoveRecord_Add(BattleMoveRecord *record, u16 move, u32 turn, u8 monId) {
    record->records[record->head].move = move;
    record->records[record->head].turn = turn;
    record->records[record->head].monId = monId;
    record->records[record->head].succeeded = FALSE;
    record->head++;
    if (record->head >= BATTLE_MOVE_RECORD_MAX) {
        record->head = 0;
    }
}

void BattleMoveRecord_MarkLastSucceeded(BattleMoveRecord *record) {
    int last = record->head - 1;

    if (last < 0) {
        last = BATTLE_MOVE_RECORD_MAX - 1;
    }
    record->records[last].succeeded = TRUE;
}

BOOL BattleMoveRecord_IsUsed(BattleMoveRecord *record, u16 move, u32 turn) {
    int i = record->head;
    int end = record->head;

    while (TRUE) {
        i--;
        if (i < 0) {
            i = BATTLE_MOVE_RECORD_MAX - 1;
        }
        if (i == end || record->records[i].move == MOVE_NONE) {
            break;
        }
        if (record->records[i].move == move && record->records[i].turn == turn) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 GetUsedMoveCount(BattleMoveRecord *record, u16 move, u32 turn) {
    int i = record->head;
    int end = record->head;
    u32 count = 0;

    while (TRUE) {
        i--;
        if (i < 0) {
            i = BATTLE_MOVE_RECORD_MAX - 1;
        }
        if (i == end || record->records[i].move == MOVE_NONE) {
            break;
        }
        if (record->records[i].move == move && record->records[i].turn == turn) {
            count++;
        }
    }
    return count;
}

u16 BattleMoveRecord_GetSucceededMove(BattleMoveRecord *record, u32 turn) {
    int i = record->head;
    int end = record->head;

    while (TRUE) {
        i--;
        if (i < 0) {
            i = BATTLE_MOVE_RECORD_MAX - 1;
        }
        if (i == end || record->records[i].move == MOVE_NONE) {
            break;
        }
        if (record->records[i].succeeded && record->records[i].turn == turn) {
            return record->records[i].move;
        }
    }
    return MOVE_NONE;
}
