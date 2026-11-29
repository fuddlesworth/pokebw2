// The ROM names this file resort_work.c.
#include "system/join_avenue/join_avenue_work.h"
#include "types.h"
#include "field/event/event_one_time_gifts.h"
#include "gfl/heap/heap.h"
#include "system/game/game_record.h"
#include "system/save_data/save_data_save_control.h"

// The Join Avenue's values that GameData keeps. Our names

JoinAvenueWork *JoinAvenueWork_Create(HeapID heapId, SaveControl *save) {
    JoinAvenueWork *work = GFL_HeapAllocate(heapId, sizeof(JoinAvenueWork), TRUE, "resort_work.c", 50);

    JoinAvenueWork_UpdateRecords(work, save);
    return work;
}

void JoinAvenueWork_Free(JoinAvenueWork *work) {
    GFL_HeapFree(work);
}

void JoinAvenueWork_UpdateRecords(JoinAvenueWork *work, SaveControl *save) {
    GameRecords *records = getTrainerCardInfoBlkAddress(save);
    TrainerCardSave *trainerCard = getTrainerCardData_wrapper(save);
    u64 sum;

    sum = 0;
    sum += RecordGet(records, 0xc);
    sum += RecordGet(records, 0x10);
    sum += RecordGet(records, 0x24);
    if (sum > JOIN_AVENUE_WORK_RECORD_MAX) {
        sum = JOIN_AVENUE_WORK_RECORD_MAX;
    }
    work->values[0] = sum;
    work->values[1] = RecordGet(records, 0x1e);
    work->values[2] = RecordGet(records, 0x7f) + RecordGet(records, 0x80);
    work->values[3] = RecordGet(records, 0x16);
    work->values[4] = TrainerCard_GetPasserbyCount(trainerCard);

    sum = 0;
    sum += RecordGet(records, GAME_RECORD_UNION_BATTLES);
    sum += RecordGet(records, GAME_RECORD_WIFI_BATTLES);
    sum += RecordGet(records, GAME_RECORD_IR_BATTLES);
    if (sum > JOIN_AVENUE_WORK_RECORD_MAX) {
        sum = JOIN_AVENUE_WORK_RECORD_MAX;
    }
    work->values[5] = sum;
    work->values[6] = RecordGet(records, 7);
    work->values[7] = RecordGet(records, 9);
}

u32 JoinAvenueWork_Get(JoinAvenueWork *work, u32 index) {
    return work->values[index];
}

void JoinAvenueWork_Set(JoinAvenueWork *work, u32 index, u32 value) {
    work->values[index] = value;
}
