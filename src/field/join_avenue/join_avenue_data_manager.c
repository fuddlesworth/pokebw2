// The ROM names this file resort_data_manager.c.
#include "types.h"
#include "field/join_avenue/join_avenue.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"

// The raffle result with no winning prize
#define JOIN_AVENUE_RAFFLE_NO_PRIZE 10

#define JOIN_AVENUE_DATA_COUNT 40
#define JOIN_AVENUE_KIND_COUNT 5

#define JOIN_AVENUE_SLOT_ROWS 3
#define JOIN_AVENUE_SLOTS 64
#define JOIN_AVENUE_SLOT_NO_KIND 5
#define JOIN_AVENUE_SLOT_NO_INDEX 0xff

// The functions of a type of data, called with the data's person, entry or record (a JoinAvenuePerson,
// JoinAvenueEntry or JoinAvenueRecord). Each type's functions take their own, so the table casts them
typedef void *(*JoinAvenuePersonCreateFunction)(HeapID heapId);
typedef void (*JoinAvenuePersonFunction)(void *person);
typedef BOOL (*JoinAvenuePersonIsEmptyFunction)(void *person);
typedef u32 (*JoinAvenuePersonGetParamFunction)(void *person, u32 param, void *buffer);
typedef void (*JoinAvenuePersonSetParamFunction)(void *person, u32 param, u32 value);
typedef u32 (*JoinAvenuePersonRandomFunction)(void *person, u32 count, u32 max);

typedef struct {
    JoinAvenuePersonCreateFunction create;
    JoinAvenuePersonFunction free;
    JoinAvenuePersonFunction clear;
    JoinAvenuePersonIsEmptyFunction isEmpty;
    JoinAvenuePersonGetParamFunction getParam;
    JoinAvenuePersonSetParamFunction setParam;
    void *unk18;
    JoinAvenuePersonRandomFunction random;
} JoinAvenuePersonFuncs;

struct JoinAvenuePersonData {
    // A JoinAvenuePerson, JoinAvenueEntry or JoinAvenueRecord, by the type
    void *person;
    const JoinAvenuePersonFuncs *funcs;
    u32 kind;
    u32 index;
    u32 type;
};

// The data at the slots of a row, by kind and index
typedef struct {
    u8 index[JOIN_AVENUE_SLOTS];
    u8 kind[JOIN_AVENUE_SLOTS];
} JoinAvenueSlotRow;

struct JoinAvenueSlots {
    JoinAvenueSlotRow rows[JOIN_AVENUE_SLOT_ROWS];
    JoinAvenuePersonData **datas;
};

// The data of each kind, among the 40
typedef struct {
    u16 start;
    u16 end;
    u32 count;
} JoinAvenueDataRange;

static void JoinAvenueData_Init(JoinAvenuePersonData *data, void *person, u32 kind, u16 index);

static const u32 sMakeDataKinds[] = { JOIN_AVENUE_DATA_OCCUPANT, JOIN_AVENUE_DATA_ENTRY, JOIN_AVENUE_DATA_LIST,
                                      JOIN_AVENUE_DATA_RECORD };
static const u32 sKindsOfScript[] = { JOIN_AVENUE_DATA_OCCUPANT, JOIN_AVENUE_DATA_ENTRY, JOIN_AVENUE_DATA_LIST,
                                      JOIN_AVENUE_DATA_RECORD };
static const u32 sTypes[JOIN_AVENUE_KIND_COUNT] = { JOIN_AVENUE_PERSON_OCCUPANT, JOIN_AVENUE_PERSON_RECORD,
                                                    JOIN_AVENUE_PERSON_VISITOR, JOIN_AVENUE_PERSON_VISITOR,
                                                    JOIN_AVENUE_PERSON_ENTRY };
static const u32 sKinds[JOIN_AVENUE_KIND_COUNT] = { JOIN_AVENUE_DATA_OCCUPANT, JOIN_AVENUE_DATA_RECORD,
                                                    JOIN_AVENUE_DATA_LIST, JOIN_AVENUE_DATA_LIST2,
                                                    JOIN_AVENUE_DATA_ENTRY };
// clang-format off
static const JoinAvenueDataRange sRanges[JOIN_AVENUE_KIND_COUNT] = {
    {0, 8, 8},
    {8, 12, 4},
    {12, 20, 8},
    {20, 28, 8},
    {28, 40, 12},
};

// clang-format on
static const JoinAvenuePersonFuncs sFuncs[] = {
    {
        (JoinAvenuePersonCreateFunction)JoinAvenuePerson_Create,
        (JoinAvenuePersonFunction)JoinAvenuePerson_Free,
        (JoinAvenuePersonFunction)JoinAvenuePerson_Clear,
        (JoinAvenuePersonIsEmptyFunction)JoinAvenuePerson_IsEmpty,
        (JoinAvenuePersonGetParamFunction)joinAveTextHandler,
        (JoinAvenuePersonSetParamFunction)JoinAvenuePerson_SetParam,
        NULL,
        (JoinAvenuePersonRandomFunction)JoinAvenuePerson_Random,
    },
    {
        (JoinAvenuePersonCreateFunction)JoinAvenueEntry_Create,
        (JoinAvenuePersonFunction)JoinAvenueEntry_Free,
        (JoinAvenuePersonFunction)JoinAvenueEntry_Clear,
        (JoinAvenuePersonIsEmptyFunction)JoinAvenueEntry_IsEmpty,
        (JoinAvenuePersonGetParamFunction)JoinAvenueEntry_GetParam,
        (JoinAvenuePersonSetParamFunction)JoinAvenueEntry_SetParam,
        NULL,
        (JoinAvenuePersonRandomFunction)JoinAvenueEntry_Random,
    },
    {
        (JoinAvenuePersonCreateFunction)JoinAvenuePerson_Create,
        (JoinAvenuePersonFunction)JoinAvenuePerson_Free,
        (JoinAvenuePersonFunction)JoinAvenuePerson_Clear,
        (JoinAvenuePersonIsEmptyFunction)JoinAvenuePerson_IsEmpty,
        (JoinAvenuePersonGetParamFunction)joinAveTextHandler,
        (JoinAvenuePersonSetParamFunction)JoinAvenuePerson_SetParam,
        NULL,
        (JoinAvenuePersonRandomFunction)JoinAvenuePerson_Random,
    },
    {
        (JoinAvenuePersonCreateFunction)JoinAvenueRecord_Create,
        (JoinAvenuePersonFunction)JoinAvenueRecord_Free,
        (JoinAvenuePersonFunction)JoinAvenueRecord_Clear,
        (JoinAvenuePersonIsEmptyFunction)JoinAvenueRecord_IsEmpty,
        (JoinAvenuePersonGetParamFunction)JoinAvenueRecord_GetParam,
        (JoinAvenuePersonSetParamFunction)JoinAvenueRecord_SetParam,
        NULL,
        (JoinAvenuePersonRandomFunction)JoinAvenueRecord_Random,
    },
};

JoinAvenueSlots *JoinAvenueSlots_Create(JoinAvenuePersonData **datas, HeapID heapId) {
    JoinAvenueSlots *slots = GFL_HeapAllocate(heapId, sizeof(JoinAvenueSlots), TRUE, "resort_data_manager.c", 79);
    slots->datas = datas;
    JoinAvenueSlots_Fill(slots);
    return slots;
}

void JoinAvenueSlots_Free(JoinAvenueSlots *slots) {
    GFL_HeapFree(slots);
}

void JoinAvenueSlots_Fill(JoinAvenueSlots *slots) {
    int row;
    int pos;
    JoinAvenueDataIter iter;
    JoinAvenuePersonData *data;

    for (row = 0; row < JOIN_AVENUE_SLOT_ROWS; row++) {
        JoinAvenueSlotRow *slotRow = &slots->rows[row];

        for (pos = 0; pos < JOIN_AVENUE_SLOTS; pos++) {
            slotRow->kind[pos] = JOIN_AVENUE_SLOT_NO_KIND;
            slotRow->index[pos] = JOIN_AVENUE_SLOT_NO_INDEX;
        }
    }
    iter = JoinAvenueDatas_StartIter(slots->datas, sKinds, JOIN_AVENUE_KIND_COUNT);
    while (TRUE) {
        u16 slot;
        int dataRow;

        data = JoinAvenueDatas_NextIter(slots->datas, &iter, sKinds, JOIN_AVENUE_KIND_COUNT);
        if (data == NULL) {
            break;
        }
        if (JoinAvenueData_IsEmpty(data)) {
            continue;
        }
        slot = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SLOT, NULL);
        dataRow = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ROW, NULL);
        if (dataRow < 1 || dataRow >= JOIN_AVENUE_SLOT_ROWS) {
            continue;
        }
        slots->rows[dataRow].kind[slot] = JoinAvenueData_GetKind(data);
        slots->rows[dataRow].index[slot] = JoinAvenueData_GetIndex(data);
    }
}

u16 JoinAvenueData_GetTypeOfKind(u32 kind) {
    return sTypes[kind];
}

u32 JoinAvenueData_GetMakeKind(u32 kind) {
    return sMakeDataKinds[kind];
}

BOOL JoinAvenueSlots_IsEmpty(JoinAvenueSlots *slots, u32 row, u32 pos) {
    BOOL empty = FALSE;
    if (slots->rows[row].index[pos] == JOIN_AVENUE_SLOT_NO_INDEX &&
        slots->rows[row].kind[pos] == JOIN_AVENUE_SLOT_NO_KIND) {
        empty = TRUE;
    }
    return empty;
}

JoinAvenuePersonData *JoinAvenueSlots_GetData(JoinAvenueSlots *slots, u32 row, u32 pos) {
    u8 kind = slots->rows[row].kind[pos];
    u8 index = slots->rows[row].index[pos];
    if (kind == JOIN_AVENUE_SLOT_NO_KIND || index == JOIN_AVENUE_SLOT_NO_INDEX) {
        return NULL;
    }
    return JoinAvenueDatas_Get(slots->datas, kind, index);
}

u32 JoinAvenueSlots_FindEmpty(JoinAvenueSlots *slots, u32 row) {
    u16 pos;
    for (pos = 0; pos < JOIN_AVENUE_SLOTS; pos++) {
        if (JoinAvenueSlots_IsEmpty(slots, row, pos)) {
            return pos;
        }
    }
    return 0xffff;
}

u16 JoinAvenueData_RaffleShopItem(JoinAvenuePersonData *data, JoinAvenueBinary *raffles, JoinAvenueBinary *ranks,
                                  JoinAvenueInfo *info) {
    u32 value = JoinAvenueData_Roll(data, 0, 100);
    u32 row = JoinAvenueBinary_FindRange(ranks, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, 0));
    if (value < JoinAvenueBinary_Get(ranks, row, 8)) {
        u16 shopRow = JoinAvenueBinary_Get(ranks, row, 7);
        u32 prize = JoinAvenueRaffleShop(raffles, shopRow,
                                         JoinAvenueData_Roll(data, 1, JoinAvenueBinary_Get(raffles, shopRow, 0)));
        if (prize != JOIN_AVENUE_RAFFLE_NO_PRIZE) {
            return JoinAvenueBinary_Get(raffles, shopRow, prize * 2 + 3);
        }
    }
    return 0;
}

JoinAvenuePersonData *JoinAvenueData_Create(HeapID heapId, void *person, u32 kind, u16 index) {
    JoinAvenuePersonData *data =
        GFL_HeapAllocate(heapId, sizeof(JoinAvenuePersonData), TRUE, "resort_data_manager.c", 467);
    JoinAvenueData_Init(data, person, kind, index);
    return data;
}

void JoinAvenueData_Free(JoinAvenuePersonData *data) {
    GFL_HeapFree(data);
}

static void JoinAvenueData_Init(JoinAvenuePersonData *data, void *person, u32 kind, u16 index) {
    data->kind = kind;
    data->index = index;
    data->type = JoinAvenueData_GetTypeOfKind(kind);
    data->funcs = &sFuncs[data->type];
    if (person != NULL) {
        data->person = person;
    }
}

void JoinAvenueData_Clear(JoinAvenuePersonData *data) {
    data->funcs->clear(data->person);
}

BOOL JoinAvenueData_IsEmpty(JoinAvenuePersonData *data) {
    return data->funcs->isEmpty(data->person);
}

u32 JoinAvenueData_GetParam(JoinAvenuePersonData *data, JoinAvenuePersonParam param, void *buffer) {
    return data->funcs->getParam(data->person, param, buffer);
}

void JoinAvenueData_SetParam(JoinAvenuePersonData *data, JoinAvenuePersonParam param, u32 value) {
    data->funcs->setParam(data->person, param, value);
}

void *JoinAvenueData_GetPerson(JoinAvenuePersonData *data) {
    return data->person;
}

u32 JoinAvenueData_GetType(JoinAvenuePersonData *data) {
    return data->type;
}

u32 JoinAvenueData_GetKind(JoinAvenuePersonData *data) {
    return data->kind;
}

u32 JoinAvenueData_GetIndex(JoinAvenuePersonData *data) {
    return data->index;
}

u32 JoinAvenueData_Roll(JoinAvenuePersonData *data, u32 count, u32 max) {
    return data->funcs->random(data->person, count, max);
}

u32 JoinAvenueData_RollPair(JoinAvenuePersonData *data, JoinAvenuePersonData *other, u32 count, u32 max) {
    return JoinAvenue_RandomFromSeed(JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SEED, NULL) +
                                         JoinAvenueData_GetParam(other, JOIN_AVENUE_PARAM_SEED, NULL),
                                     count, max);
}

JoinAvenuePersonData **JoinAvenueDatas_Create(const JoinAvenueSystemSetup *setup, HeapID heapId) {
    int i;
    JoinAvenuePersonData **datas = GFL_HeapAllocate(heapId, sizeof(JoinAvenuePersonData *) * JOIN_AVENUE_DATA_COUNT,
                                                    TRUE, "resort_data_manager.c", 735);

    for (i = 0; i < 8; i++) {
        u16 index = i;

        datas[i] = JoinAvenueData_Create(heapId, JoinAvenueOccupants_GetPerson(setup->occupants, index),
                                         JOIN_AVENUE_DATA_OCCUPANT, index);
    }
    for (i = 8; i < 12; i++) {
        u16 index = i - 8;

        datas[i] = JoinAvenueData_Create(heapId, JoinAvenueOccupants_GetRecord(setup->occupants, index),
                                         JOIN_AVENUE_DATA_RECORD, index);
    }
    for (i = 12; i < 20; i++) {
        u16 index = i - 12;

        datas[i] =
            JoinAvenueData_Create(heapId, JoinAvenuePersonList_Get(setup->list, index), JOIN_AVENUE_DATA_LIST, index);
    }
    if (setup->list2 != NULL) {
        for (i = 20; i < 28; i++) {
            u16 index = i - 20;

            datas[i] = JoinAvenueData_Create(heapId, JoinAvenuePersonList_Get(setup->list2, index),
                                             JOIN_AVENUE_DATA_LIST2, index);
        }
    }
    for (i = 28; i < 40; i++) {
        u16 index = i - 28;

        datas[i] = JoinAvenueData_Create(heapId, JoinAvenueEntryList_Get(setup->entries, index), JOIN_AVENUE_DATA_ENTRY,
                                         index);
    }
    return datas;
}

void JoinAvenueDatas_Free(JoinAvenuePersonData **datas) {
    int i;
    for (i = 0; i < JOIN_AVENUE_DATA_COUNT; i++) {
        if (datas[i] != NULL) {
            JoinAvenueData_Free(datas[i]);
        }
    }
    GFL_HeapFree(datas);
}

JoinAvenueDataIter JoinAvenueDatas_StartIter(JoinAvenuePersonData **datas, const u32 *kinds, u32 count) {
    JoinAvenueDataIter iter;
    MI_CpuFill8(&iter, 0, sizeof(JoinAvenueDataIter));
    iter.kindIndex = 0;
    iter.pos = sRanges[kinds[0]].start;
    return iter;
}

JoinAvenuePersonData *JoinAvenueDatas_NextIter(JoinAvenuePersonData **datas, JoinAvenueDataIter *iter, const u32 *kinds,
                                               u32 count) {
    if (iter->kindIndex < count) {
        u32 kind = kinds[iter->kindIndex];
        if (sRanges[kind].start <= iter->pos && iter->pos < sRanges[kind].end) {
            return datas[iter->pos++];
        }
        iter->kindIndex++;
        if (iter->kindIndex < count) {
            iter->pos = sRanges[kinds[iter->kindIndex]].start;
            return datas[iter->pos++];
        }
    }
    return NULL;
}

JoinAvenuePersonData *JoinAvenueDatas_FindByPerson(JoinAvenuePersonData **datas, JoinAvenuePerson *person) {
    int i;
    for (i = 0; i < JOIN_AVENUE_DATA_COUNT; i++) {
        if (datas[i] != NULL && person == JoinAvenueData_GetPerson(datas[i])) {
            return datas[i];
        }
    }
    return NULL;
}

JoinAvenuePersonData *JoinAvenueDatas_Get(JoinAvenuePersonData **datas, u32 kind, u16 index) {
    return datas[sRanges[kind].start + index];
}

JoinAvenuePersonData *JoinAvenueDatas_GetByScript(JoinAvenuePersonData **datas, u32 which, u16 index) {
    u32 kind;
    if (which == JOIN_AVENUE_PERSON_VISITOR) {
        if (index < 8) {
            kind = JOIN_AVENUE_DATA_LIST;
        } else {
            kind = JOIN_AVENUE_DATA_LIST2;
            index -= 8;
        }
    } else {
        kind = sKindsOfScript[which];
    }
    return JoinAvenueDatas_Get(datas, kind, index);
}

JoinAvenuePersonData *JoinAvenueDatas_FindEmpty(JoinAvenuePersonData **datas, u32 kind) {
    JoinAvenueDataIter iter = JoinAvenueDatas_StartIter(datas, &kind, 1);
    JoinAvenuePersonData *data;

    while (TRUE) {
        data = JoinAvenueDatas_NextIter(datas, &iter, &kind, 1);
        if (data == NULL) {
            return NULL;
        }
        if (JoinAvenueData_IsEmpty(data)) {
            return data;
        }
    }
}
