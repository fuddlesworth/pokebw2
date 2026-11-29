#include "battle/record/record_faint_record.h"
#include "types.h"

static void BattleFaintRecordTurn_Init(BattleFaintRecordTurn *turn);

static void BattleFaintRecordTurn_Init(BattleFaintRecordTurn *turn) {
    u32 i;

    turn->count = 0;
    for (i = 0; i < BATTLE_FAINT_RECORD_MAX_MONS; i++) {
        turn->monIds[i] = BATTLE_FAINT_RECORD_NO_MON;
        turn->handled[i] = FALSE;
    }
}

void BattleFaintRecord_Init(BattleFaintRecord *record) {
    u32 i;

    for (i = 0; i < BATTLE_FAINT_RECORD_TURNS; i++) {
        BattleFaintRecordTurn_Init(&record->turns[i]);
    }
}

void BattleFaintRecord_NextTurn(BattleFaintRecord *record) {
    u32 i;

    for (i = BATTLE_FAINT_RECORD_TURNS - 1; i > 0; i--) {
        record->turns[i] = record->turns[i - 1];
    }
    BattleFaintRecordTurn_Init(&record->turns[0]);
}

void BattleFaintRecord_Add(BattleFaintRecord *record, u8 monId) {
    u8 count = record->turns[0].count;

    if (count < BATTLE_FAINT_RECORD_MAX_MONS) {
        record->turns[0].monIds[count] = monId;
        record->turns[0].handled[count] = FALSE;
        record->turns[0].count++;
    }
}

u32 BattleFaintRecord_GetCount(BattleFaintRecord *record, u32 turn) {
    if (turn < BATTLE_FAINT_RECORD_TURNS) {
        return record->turns[turn].count;
    }
    return 0;
}

u8 BattleFaintRecord_GetMonId(BattleFaintRecord *record, u32 turn, u8 index) {
    if (turn < BATTLE_FAINT_RECORD_TURNS && index < record->turns[turn].count) {
        return record->turns[turn].monIds[index];
    }
    return BATTLE_FAINT_RECORD_NO_MON;
}

BOOL BattleFaintRecord_IsHandled(BattleFaintRecord *record, u32 turn, u8 index) {
    if (turn < BATTLE_FAINT_RECORD_TURNS && index < record->turns[turn].count) {
        return record->turns[turn].handled[index];
    }
    return FALSE;
}

void BattleFaintRecord_SetHandled(BattleFaintRecord *record, u32 turn, u8 index) {
    if (turn < BATTLE_FAINT_RECORD_TURNS && index < record->turns[turn].count) {
        record->turns[turn].handled[index] = TRUE;
    }
}

u8 BattleFaintRecord_GetLastFainted(BattleFaintRecord *record) {
    u32 i;

    for (i = 0; i < BATTLE_FAINT_RECORD_TURNS; i++) {
        if (record->turns[i].count != 0) {
            return record->turns[i].monIds[record->turns[i].count - 1];
        }
    }
    return BATTLE_FAINT_RECORD_NO_MON;
}
