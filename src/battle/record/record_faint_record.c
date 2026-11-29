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

void BattleFaintRecord_Init(BattleFaintRecord *rec) {
    u32 i;

    for (i = 0; i < BATTLE_FAINT_RECORD_TURNS; i++) {
        BattleFaintRecordTurn_Init(&rec->turns[i]);
    }
}

void BattleFaintRecord_NextTurn(BattleFaintRecord *rec) {
    u32 i;

    for (i = BATTLE_FAINT_RECORD_TURNS - 1; i > 0; i--) {
        rec->turns[i] = rec->turns[i - 1];
    }
    BattleFaintRecordTurn_Init(&rec->turns[0]);
}

void BattleFaintRecord_Add(BattleFaintRecord *rec, u8 monId) {
    u8 count = rec->turns[0].count;

    if (count < BATTLE_FAINT_RECORD_MAX_MONS) {
        rec->turns[0].monIds[count] = monId;
        rec->turns[0].handled[count] = FALSE;
        rec->turns[0].count++;
    }
}

u32 BattleFaintRecord_GetCount(BattleFaintRecord *rec, u32 turn) {
    if (turn < BATTLE_FAINT_RECORD_TURNS) {
        return rec->turns[turn].count;
    }
    return 0;
}

u8 BattleFaintRecord_GetMonId(BattleFaintRecord *rec, u32 turn, u8 index) {
    if (turn < BATTLE_FAINT_RECORD_TURNS && index < rec->turns[turn].count) {
        return rec->turns[turn].monIds[index];
    }
    return BATTLE_FAINT_RECORD_NO_MON;
}

BOOL BattleFaintRecord_IsHandled(BattleFaintRecord *rec, u32 turn, u8 index) {
    if (turn < BATTLE_FAINT_RECORD_TURNS && index < rec->turns[turn].count) {
        return rec->turns[turn].handled[index];
    }
    return FALSE;
}

void BattleFaintRecord_SetHandled(BattleFaintRecord *rec, u32 turn, u8 index) {
    if (turn < BATTLE_FAINT_RECORD_TURNS && index < rec->turns[turn].count) {
        rec->turns[turn].handled[index] = TRUE;
    }
}

u8 BattleFaintRecord_GetLastFainted(BattleFaintRecord *rec) {
    u32 i;

    for (i = 0; i < BATTLE_FAINT_RECORD_TURNS; i++) {
        if (rec->turns[i].count != 0) {
            return rec->turns[i].monIds[rec->turns[i].count - 1];
        }
    }
    return BATTLE_FAINT_RECORD_NO_MON;
}
