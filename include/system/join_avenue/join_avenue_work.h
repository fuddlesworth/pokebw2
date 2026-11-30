#ifndef POKEBW2_SYSTEM_JOIN_AVENUE_JOIN_AVENUE_WORK_H
#define POKEBW2_SYSTEM_JOIN_AVENUE_JOIN_AVENUE_WORK_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Join Avenue's values that GameData keeps (resort_work.c): the first eight are taken from the player's records
// by JoinAvenueWork_UpdateRecords. Our names

#define JOIN_AVENUE_WORK_VALUE_COUNT 19

// The values that overlay 137's visits use: the group of the day's visits and their count, then a flag for each of the
// eight people who has had a visit
// 12 to 17 are JOIN_AVENUE_WORK_MET_FIRST + 1 to 6
enum {
    JOIN_AVENUE_WORK_GROUP = 9,
    JOIN_AVENUE_WORK_VISITS,
    JOIN_AVENUE_WORK_MET_FIRST,
    JOIN_AVENUE_WORK_MET_LAST = 18,
};
// The records' sums are capped at this
#define JOIN_AVENUE_WORK_RECORD_MAX 999999999

struct JoinAvenueWork {
    // 0 and 5: sums of records 0xc, 0x10 and 0x24, and of 0xd, 0x11 and 0x25. 1, 3, 6 and 7: records 0x1e, 0x16, 7
    // and 9. 2: records 0x7f and 0x80 summed. 4: TrainerCard_GetPasserbyCount of the trainer card. 8 is a flag the map
    // change sets
    u32 values[JOIN_AVENUE_WORK_VALUE_COUNT];
};

JoinAvenueWork *JoinAvenueWork_Create(HeapID heapId, SaveControl *save);
void JoinAvenueWork_Free(JoinAvenueWork *work);
void JoinAvenueWork_UpdateRecords(JoinAvenueWork *work, SaveControl *save);
u32 JoinAvenueWork_Get(JoinAvenueWork *work, u32 index);
void JoinAvenueWork_Set(JoinAvenueWork *work, u32 index, u32 value);

#endif // POKEBW2_SYSTEM_JOIN_AVENUE_JOIN_AVENUE_WORK_H
