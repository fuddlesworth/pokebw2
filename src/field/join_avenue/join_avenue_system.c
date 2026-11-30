// The ROM names this file resort_sys.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/flags.h"
#include "constants/script_text_banks.h"
#include "constants/species.h"
#include "constants/version.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/join_avenue/join_avenue.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/rtc.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_layout.h"
#include "system/join_avenue/join_avenue_work.h"
#include "system/net/net_union_view.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The visit priority also indexes the half, normal and double point multipliers
enum {
    JOIN_AVENUE_VISIT_PRIORITY_HALF = 0,
    JOIN_AVENUE_VISIT_PRIORITY_NORMAL = 1,
    JOIN_AVENUE_VISIT_PRIORITY_DOUBLE = 2,
};

#define JOIN_AVENUE_SHOP_MAX_LEVEL 9

// The conversions selected by sMakeKinds
enum {
    JOIN_AVENUE_MAKE_NONE = 0,
    JOIN_AVENUE_MAKE_PERSON_FROM_PERSON = 1,
    JOIN_AVENUE_MAKE_PERSON_FROM_ENTRY = 2,
    JOIN_AVENUE_MAKE_RECORD_FROM_PERSON = 3,
    JOIN_AVENUE_MAKE_RECORD_FROM_ENTRY = 4,
};

// The player follows the eight occupants in the ranking table
#define JOIN_AVENUE_RECORD_PLAYER_INDEX 8

// A visit request tests a shop kind, gender, one of sixteen values, or a ranking page
enum {
    JOIN_AVENUE_VISIT_CONDITION_SHOP_KIND = 0,
    JOIN_AVENUE_VISIT_CONDITION_GENDER = 1,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_0 = 2,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_1 = 3,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_2 = 4,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_3 = 5,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_4 = 6,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_5 = 7,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_6 = 8,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_7 = 9,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_8 = 10,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_9 = 11,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_10 = 12,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_11 = 13,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_12 = 14,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_13 = 15,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_14 = 16,
    JOIN_AVENUE_VISIT_CONDITION_ANSWER_15 = 17,
    JOIN_AVENUE_VISIT_CONDITION_LINK_TRADES = 19,
    JOIN_AVENUE_VISIT_CONDITION_NICKNAMES = 20,
    JOIN_AVENUE_VISIT_CONDITION_AVENUE_CUSTOMERS = 21,
    JOIN_AVENUE_VISIT_CONDITION_SHOPPING_MONEY = 22,
    JOIN_AVENUE_VISIT_CONDITION_PASSERSBY = 23,
    JOIN_AVENUE_VISIT_CONDITION_LINK_BATTLES = 24,
    JOIN_AVENUE_VISIT_CONDITION_POKEMON_CAUGHT = 25,
    JOIN_AVENUE_VISIT_CONDITION_EGGS_HATCHED = 26,
    JOIN_AVENUE_VISIT_CONDITION_MEDALS = 27,
};

// The Join Avenue's system (resort_sys.c, from its assert string): the avenue's people and their data, its tables and
// the questions the scripts ask about them. The scripts get a message of the avenue's texts,
// SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, by the number of the question, a man's or a woman's version by the person's
// gender

// The kinds of shop that the avenue's ranks unlock, and the people of the avenue
#define JOIN_AVENUE_SHOP_KIND_COUNT 8
#define JOIN_AVENUE_PERSON_COUNT 8

// The base of the messages of the page of a ranking in SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP
#define JOIN_AVENUE_MESSAGE_RANK_PAGE 2173

struct JoinAvenueSystem {
    JoinAvenueSystemSetup setup;
    JoinAvenueShopData *shopData;
    // The person types: their kinds of shop, what they wear and say
    JoinAvenueBinary *types;
    // The avenue's ranks: the popularity they need and the shops they bring
    JoinAvenueBinary *ranks;
    JoinAvenueBinary *positionOffsets;
    // The shops' raffles, which JoinAvenueRaffleShop draws from
    JoinAvenueBinary *raffles;
    // The texts of a trainer type, by column
    JoinAvenueBinary *texts;
    // The shops that open at a popularity
    JoinAvenueBinary *shopOpenings;
    JoinAvenuePersonData **datas;
    JoinAvenueSlots *slots;
    JoinAvenueWork *work;
};

// A value of a table, by the key before it
typedef struct {
    u16 key;
    u16 value;
} JoinAvenueKeyValue;

// What the avenue's ranks unlock, in order: the info's fields of the unlock's flags, pending and given
typedef struct {
    u32 pendingParam;
    u32 unlockedParam;
    u32 id;
    BOOL (*check)(JoinAvenueSystem *sys, GameData *gameData);
    BOOL flag;
} JoinAvenueUnlock;

// The people next to a person at the avenue, then the others, each ended by -1
typedef struct {
    s8 near[8];
    s8 far[8];
} JoinAvenuePeopleRow;

// A person of a ranking, and where the ranking puts them
typedef struct {
    u32 index;
    u32 value;
} JoinAvenueRankEntry;

// A person of the ranking of JoinAvenueSystem_GetRecordRank, who may be the one asked about
typedef struct {
    u32 index;
    u32 value;
    BOOL isSelf;
} JoinAvenueRankSelf;

static JoinAvenueBinary *JoinAvenueSystem_GetPersonTypes(JoinAvenueSystem *sys);
static u32 JoinAvenueSystem_PickByGender(u32 gender, u32 male, u32 female);
static BOOL JoinAvenueSystem_MatchCondition(u32 type, JoinAvenuePerson *person, JoinAvenueSystem *sys, u32 *row);
static u32 JoinAvenueSystem_RollTier(JoinAvenuePersonData *data, JoinAvenueSystem *sys);
static BOOL JoinAvenueSystem_IsTypeAvailable(JoinAvenueSystem *sys, JoinAvenueBinary *table, u16 row);
static u32 JoinAvenueSystem_PickTypeOfTier(JoinAvenuePersonData *data, JoinAvenueSystem *sys, u32 tier);
static u32 JoinAvenueSystem_ChoosePersonType(JoinAvenuePersonData *data, JoinAvenueSystem *sys, GameData *gameData);
static u32 JoinAvenueSystem_FindUnlockRow(JoinAvenueBinary *table, u32 id);
static u32 JoinAvenueSystem_GetRecordRank(JoinAvenueOccupants *occupants, JoinAvenuePerson *person, u32 page);
static BOOL JoinAvenueActor_IsBehindCamera(FieldActor *actor, FieldCamera *camera);
static BOOL JoinAvenueUnlock_Always(JoinAvenueSystem *sys, GameData *gameData);
static BOOL JoinAvenueUnlock_FlagSet(JoinAvenueSystem *sys, GameData *gameData);
static BOOL JoinAvenueUnlock_AllPeople(JoinAvenueSystem *sys, GameData *gameData);
static BOOL JoinAvenueSystem_GetEmptyData(JoinAvenueSystem *sys, u32 kind, u32 row, u16 *slot,
                                          JoinAvenuePersonData **data);
static void JoinAvenueEntry_Fill(JoinAvenueEntry *entry, u16 shopKind, JoinAvenueBinary *table, u16 row, HeapID heapId);
static void JoinAvenueEntry_Setup(JoinAvenueSystem *sys, GameData *gameData, JoinAvenueEntry *entry, u32 shopKind,
                                  u16 row, HeapID heapId);
static void JoinAvenueRecord_Setup(JoinAvenueSystem *sys, JoinAvenueRecord *record, u16 shopKind, u32 type, u16 slot,
                                   HeapID heapId);
static void JoinAvenueEntry_SetupFromType(JoinAvenueSystem *sys, JoinAvenueEntry *entry, u16 shopKind, u32 type,
                                          HeapID heapId);
static void JoinAvenueSystem_ResetWork(JoinAvenueSystem *sys, u32 value);

const u16 JOIN_AVENUE_SYSTEM_UNUSED[2] = { 0, 8 };
// The kinds of data of the occupants
static const u32 sOccupantKinds[1] = { JOIN_AVENUE_DATA_OCCUPANT };
// The shop kinds that need a row of the texts, and the type that row has
static const JoinAvenueKeyValue sShopKindTexts[2] = { { 4, 2 }, { 5, 3 } };
// The chance in 100 of a new shop of the kind in a tier
static const s32 sNewShopChances[3] = { 10, 15, 20 };
static const JoinAvenueKeyValue sEntryTypes[3] = { { 0, 2 }, { 1, 3 }, { 3, 5 } };
static const u8 sShopUnlockIndexByRank[13] = { 0, 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6 };
// How much a person's shop kind counts for, in 12-bit fixed point
static const s32 sShopKindMultipliers[3] = { 0x800, 0x1000, 0x2000 };
static const JoinAvenueKeyValue sRecordTypes[4] = { { 4, 0 }, { 5, 1 }, { 6, 2 }, { 7, 3 } };
// The kinds of people that hide, by the kind of the person that is hidden: the types before a 4
static const u32 sHiddenTypes[2][4] = {
    { JOIN_AVENUE_PERSON_VISITOR, JOIN_AVENUE_PERSON_ENTRY, JOIN_AVENUE_PERSON_TYPE_COUNT,
      JOIN_AVENUE_PERSON_OCCUPANT },
    { JOIN_AVENUE_PERSON_OCCUPANT, JOIN_AVENUE_PERSON_VISITOR, JOIN_AVENUE_PERSON_ENTRY,
      JOIN_AVENUE_PERSON_TYPE_COUNT },
};
static const u8 sShopUnlockOrderByTrainerId[7][7] = {
    { 0, 2, 7, 4, 6, 1, 3 }, { 1, 3, 0, 2, 7, 4, 6 }, { 4, 6, 1, 3, 0, 2, 7 }, { 2, 7, 4, 6, 1, 3, 0 },
    { 3, 0, 2, 7, 4, 6, 1 }, { 6, 1, 3, 0, 2, 7, 4 }, { 7, 4, 6, 1, 3, 0, 2 },
};
// The data that is made by the kind of the data it is made from and the kind it is made as
// clang-format off
static const u32 sMakeKinds[4][4] = {
    {JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_PERSON_FROM_ENTRY, JOIN_AVENUE_MAKE_PERSON_FROM_PERSON, JOIN_AVENUE_MAKE_NONE},
    {JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_NONE},
    {JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_NONE},
    {JOIN_AVENUE_MAKE_NONE, JOIN_AVENUE_MAKE_RECORD_FROM_ENTRY, JOIN_AVENUE_MAKE_RECORD_FROM_PERSON, JOIN_AVENUE_MAKE_NONE},
};

// clang-format on
// clang-format off
static const JoinAvenuePeopleRow sPeopleRows[JOIN_AVENUE_PERSON_COUNT] = {
    {{1, 2, -1}, {3, 4, 5, 6, 7, -1}}, {{0, 2, 3, -1}, {4, 5, 6, 7, -1}}, {{0, 1, 3, 4, -1}, {5, 6, 7, -1}},
    {{1, 2, 4, 5, -1}, {0, 6, 7, -1}}, {{2, 3, 5, 6, -1}, {0, 1, 7, -1}}, {{3, 4, 6, 7, -1}, {0, 1, 2, -1}},
    {{4, 5, 7, -1}, {0, 1, 2, 3, -1}}, {{5, 6, -1}, {0, 1, 2, 3, 4, -1}},
};

// clang-format on
// clang-format off
static const JoinAvenueUnlock sUnlocks[JOIN_AVENUE_SHOP_KIND_COUNT] = {
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_1, JOIN_AVENUE_INFO_UNLOCKED_1, 1, JoinAvenueUnlock_Always, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_2, JOIN_AVENUE_INFO_UNLOCKED_2, 2, JoinAvenueUnlock_Always, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_4, JOIN_AVENUE_INFO_UNLOCKED_4, 4, JoinAvenueUnlock_Always, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_5, JOIN_AVENUE_INFO_UNLOCKED_5, 5, JoinAvenueUnlock_Always, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_3, JOIN_AVENUE_INFO_UNLOCKED_3, 3, JoinAvenueUnlock_Always, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_6, JOIN_AVENUE_INFO_UNLOCKED_6, 6, JoinAvenueUnlock_FlagSet, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_7, JOIN_AVENUE_INFO_UNLOCKED_7, 7, JoinAvenueUnlock_AllPeople, FALSE},
    {JOIN_AVENUE_INFO_UNLOCK_PENDING_8, JOIN_AVENUE_INFO_UNLOCKED_7, 8, JoinAvenueUnlock_Always, TRUE},
};

// clang-format on

JoinAvenueSystem *JoinAvenueSystem_Create(const JoinAvenueSystemSetup *setup, JoinAvenueWork *joinAvenueWork,
                                          HeapID heapId) {
    JoinAvenueSystem *sys = GFL_HeapAllocate(heapId, sizeof(JoinAvenueSystem), TRUE, "resort_sys.c", 75);

    sys->setup = *setup;
    sys->work = joinAvenueWork;
    sys->shopData = JoinAvenueShopData_Load(heapId);
    sys->types = JoinAvenueBinary_Load(4, 42, heapId);
    sys->ranks = JoinAvenueBinary_Load(7, 13, heapId);
    sys->positionOffsets = JoinAvenueBinary_Load(3, 4, heapId);
    sys->raffles = JoinAvenueBinary_Load(8, 22, heapId);
    sys->texts = JoinAvenueBinary_Load(9, 23, heapId);
    sys->shopOpenings = JoinAvenueBinary_Load(5, 11, heapId);
    sys->datas = JoinAvenueDatas_Create(setup, heapId);
    sys->slots = JoinAvenueSlots_Create(sys->datas, heapId);
    return sys;
}

void JoinAvenueSystem_Free(JoinAvenueSystem *sys) {
    JoinAvenueSlots_Free(sys->slots);
    JoinAvenueDatas_Free(sys->datas);
    JoinAvenueBinary_Free(sys->shopOpenings);
    JoinAvenueBinary_Free(sys->texts);
    JoinAvenueBinary_Free(sys->raffles);
    JoinAvenueBinary_Free(sys->positionOffsets);
    JoinAvenueBinary_Free(sys->ranks);
    JoinAvenueBinary_Free(sys->types);
    JoinAvenueShopData_Free(sys->shopData);
    GFL_HeapFree(sys);
}

JoinAvenueShopData *JoinAvenueSystem_GetShopData(JoinAvenueSystem *sys) {
    return sys->shopData;
}

static JoinAvenueBinary *JoinAvenueSystem_GetPersonTypes(JoinAvenueSystem *sys) {
    return sys->types;
}

JoinAvenueBinary *JoinAvenueSystem_GetRanks(JoinAvenueSystem *sys) {
    return sys->ranks;
}

JoinAvenueBinary *JoinAvenueSystem_GetPositionOffsets(JoinAvenueSystem *sys) {
    return sys->positionOffsets;
}

JoinAvenueBinary *JoinAvenueSystem_GetRaffles(JoinAvenueSystem *sys) {
    return sys->raffles;
}

JoinAvenueBinary *JoinAvenueSystem_GetTexts(JoinAvenueSystem *sys) {
    return sys->texts;
}

JoinAvenueBinary *JoinAvenueSystem_GetShopOpenings(JoinAvenueSystem *sys) {
    return sys->shopOpenings;
}

JoinAvenuePersonData **JoinAvenueSystem_GetDatas(JoinAvenueSystem *sys) {
    return sys->datas;
}

JoinAvenueSlots *JoinAvenueSystem_GetSlots(JoinAvenueSystem *sys) {
    return sys->slots;
}

JoinAvenueOccupants *JoinAvenueSystem_GetOccupants(JoinAvenueSystem *sys) {
    return sys->setup.occupants;
}

JoinAvenuePersonList *JoinAvenueSystem_GetList(JoinAvenueSystem *sys) {
    return sys->setup.list;
}

JoinAvenuePersonList *JoinAvenueSystem_GetList2(JoinAvenueSystem *sys) {
    return sys->setup.list2;
}

JoinAvenueEntryList *JoinAvenueSystem_GetEntries(JoinAvenueSystem *sys) {
    return sys->setup.entries;
}

JoinAvenueInfo *JoinAvenueSystem_GetInfo(JoinAvenueSystem *sys) {
    return sys->setup.info;
}

JoinAvenueWork *JoinAvenueSystem_GetWork(JoinAvenueSystem *sys) {
    return sys->work;
}

// The version of a message for the person's gender
static u32 JoinAvenueSystem_PickByGender(u32 gender, u32 male, u32 female) {
    if (gender != 0) {
        male = female;
    }
    return male;
}

// The answer to a question of the scripts: a message of the avenue's texts for the person asked about, or a number
u16 JoinAvenueSystem_GetScriptValue(u32 query, JoinAvenueSystem *sys, JoinAvenuePersonData *data, GameData *gameData,
                                    WordSet *wordSet, HeapID heapId) {
    JoinAvenuePersonData **datas = JoinAvenueSystem_GetDatas(sys);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueBinary *types = JoinAvenueSystem_GetPersonTypes(sys);
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenueBinary *ranks = JoinAvenueSystem_GetRanks(sys);
    JoinAvenueBinary *texts = JoinAvenueSystem_GetTexts(sys);
    u32 kind;
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    u32 shopKind;
    u32 gender;

    kind = 0;
    shopKind = 0;
    gender = 0;
    if (data != NULL) {
        gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
        kind = (u16)JoinAvenueData_GetType(data);
        shopKind = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
    }

    switch (query) {
    case JOIN_AVENUE_QUERY_RECENT_ACTIVITY_0:
    case JOIN_AVENUE_QUERY_RECENT_ACTIVITY_1:
    case JOIN_AVENUE_QUERY_RECENT_ACTIVITY_2:
    case JOIN_AVENUE_QUERY_RECENT_ACTIVITY_3: {
        u16 result = 0;
        u32 activity = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_RECENT_ID + query, NULL);
        u16 date = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_RECENT_DATE + query, NULL);

        WordSetNumber(wordSet, 0, (date >> 9) & 0x7f, 2, NUMBER_PAD_ZERO, TRUE);
        WordSetNumber(wordSet, 2, (date >> 5) & 0xf, 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 3, date & 0x1f, 2, NUMBER_PAD_NONE, TRUE);
        if (activity != 0) {
            result = activity + JoinAvenueSystem_PickByGender(gender, 1048, 1081);
        }
        return result;
    }
    case JOIN_AVENUE_QUERY_VISIT_REQUEST: {
        u32 personType;

        if (kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5) {
            return JoinAvenueSystem_GetTrainerTypeText(texts, data, 12);
        }
        personType = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_VISIT_TYPE, NULL);
        if (personType == 0) {
            personType = JoinAvenueSystem_ChoosePersonType(data, sys, gameData);
            JoinAvenueData_SetParam(data, JOIN_AVENUE_PARAM_VISIT_TYPE, personType);
        }
        if (gender == 0) {
            return JoinAvenueBinary_Get(types, personType, 0);
        }
        return JoinAvenueBinary_Get(types, personType, 1);
    }
    case JOIN_AVENUE_QUERY_DESIRED_SHOP: {
        u16 shopId = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_ID, NULL);
        u16 trainerId = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_TRAINER_ID, NULL);
        u16 version = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_VERSION, NULL);
        u16 keepShopLevel = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, NULL);
        u32 shop = JoinAvenue_ChooseShop(shopId, trainerId, version, keepShopLevel, info, shopData);

        return JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shopData, shop), 0) +
               JoinAvenueSystem_PickByGender(gender, 1120, 1128);
    }
    case JOIN_AVENUE_QUERY_SHOP_DESCRIPTION: {
        u16 shopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(data)), 0);

        return JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shopData, shopId), 0) +
               JoinAvenueSystem_PickByGender(gender, 328, 336);
    }
    case JOIN_AVENUE_QUERY_SHOW_MEDAL:
        return JoinAvenueSystem_PickByGender(gender, 1116, 1117);
    case JOIN_AVENUE_QUERY_NO_MEDAL:
        return JoinAvenueSystem_PickByGender(gender, 1118, 1119);
    case JOIN_AVENUE_QUERY_MORE_TO_SAY:
        return JoinAvenueSystem_PickByGender(gender, 1114, 1115);
    case JOIN_AVENUE_QUERY_NO_RECENT_ACTIVITY:
        return JoinAvenueSystem_PickByGender(gender, 1048, 1081);
    case JOIN_AVENUE_QUERY_ARRIVAL_GREETING: {
        u32 message;
        u32 arrivalMethod = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ARRIVAL_METHOD, NULL);
        u32 dataCount = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_DATA_COUNT, NULL);
        u32 version = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_VERSION, NULL);

        if (version == VERSION_WHITE2 || version == VERSION_BLACK2) {
            if (arrivalMethod == JOIN_AVENUE_ARRIVAL_PASSERBY) {
                message = JoinAvenueSystem_PickByGender(gender, 8, 27);

                if (dataCount == 0) {
                    return JoinAvenueSystem_PickByGender(gender, 18, 37);
                }
                return message + dataCount - 1;
            } else if (arrivalMethod == JOIN_AVENUE_ARRIVAL_FUNFEST) {
                return JoinAvenueSystem_PickByGender(gender, 15, 34);
            } else if (arrivalMethod == JOIN_AVENUE_ARRIVAL_DREAM_WORLD) {
                u16 species = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ENTRY_SPECIES, NULL);

                if (species == 0) {
                    species = SPECIES_BULBASAUR;
                }
                WordSet_LoadSpeciesName(wordSet, 1, species);
                return JoinAvenueSystem_PickByGender(gender, 7, 26);
            } else if (arrivalMethod == JOIN_AVENUE_ARRIVAL_GTS) {
                u16 species = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ENTRY_SPECIES, NULL);

                if (species == 0) {
                    species = SPECIES_BULBASAUR;
                }
                WordSet_LoadSpeciesName(wordSet, 1, species);
                return JoinAvenueSystem_PickByGender(gender, 6, 25);
            } else if (arrivalMethod == JOIN_AVENUE_ARRIVAL_NONE) {
                break;
            }
            message = JoinAvenueSystem_PickByGender(gender, 1, 20);
            return message + arrivalMethod - 1;
        } else if (arrivalMethod == JOIN_AVENUE_ARRIVAL_GTS) {
            u16 species = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ENTRY_SPECIES, NULL);

            if (species == 0) {
                species = SPECIES_BULBASAUR;
            }
            WordSet_LoadSpeciesName(wordSet, 1, species);
            return JoinAvenueSystem_PickByGender(gender, 6, 25);
        } else if (arrivalMethod == JOIN_AVENUE_ARRIVAL_DREAM_WORLD) {
            u16 species = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ENTRY_SPECIES, NULL);

            if (species == 0) {
                species = SPECIES_BULBASAUR;
            }
            WordSet_LoadSpeciesName(wordSet, 1, species);
            return JoinAvenueSystem_PickByGender(gender, 7, 26);
        }
        return JoinAvenueSystem_PickByGender(gender, 19, 38);
    }
    case JOIN_AVENUE_QUERY_ORIGIN: {
        u32 country = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_COUNTRY, NULL);
        u32 area = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_AREA, NULL);

        if (country != 0 && area != 0) {
            loadCountryToStringBuffer(wordSet, 1, country);
            loadCountryAreaToStringBuffer(wordSet, 2, country, area);
            return JoinAvenueSystem_PickByGender(gender, 40, 40);
        }
        if (country != 0) {
            loadCountryToStringBuffer(wordSet, 1, country);
            return JoinAvenueSystem_PickByGender(gender, 41, 44);
        }
        return JoinAvenueSystem_PickByGender(gender, 39, 42);
    }
    case JOIN_AVENUE_QUERY_RECRUIT_ACCEPTED:
        return JoinAvenueSystem_PickByGender(gender, 51, 55);
    case JOIN_AVENUE_QUERY_RECRUIT_THANKS:
        return JoinAvenueSystem_PickByGender(gender, 52, 56);
    case JOIN_AVENUE_QUERY_RECRUIT_RANK_TOO_LOW:
        return JoinAvenueSystem_PickByGender(gender, 53, 57);
    case JOIN_AVENUE_QUERY_RECRUIT_REFUSED:
        return JoinAvenueSystem_PickByGender(gender, 54, 58);
    case JOIN_AVENUE_QUERY_DEPARTURE: {
        if (kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5) {
            return JoinAvenueSystem_GetTrainerTypeText(texts, data, 13);
        }
        return JoinAvenueSystem_PickByGender(gender, 75, 76);
    }
    case JOIN_AVENUE_QUERY_SOUVENIR:
        return JoinAvenueSystem_PickByGender(gender, 49, 50);
    case JOIN_AVENUE_QUERY_MESSAGE1: {
        if (kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5) {
            return JoinAvenueSystem_GetTrainerTypeText(texts, data, 22);
        }
        return JoinAvenueSystem_PickByGender(gender, 47, 48);
    }
    case JOIN_AVENUE_QUERY_THANKS:
        return JoinAvenueSystem_PickByGender(gender, 45, 46);
    case JOIN_AVENUE_QUERY_PERSON_NAME: {
        if (kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5) {
            return JoinAvenueSystem_GetTrainerTypeText(texts, data, 14);
        }
        return 268;
    }
    case JOIN_AVENUE_QUERY_RECOMMEND_THANKS:
        return JoinAvenueSystem_PickByGender(gender, 1484, 1485);
    case JOIN_AVENUE_QUERY_CALL_PLAYER:
        return JoinAvenueSystem_PickByGender(gender, 63, 64);
    case JOIN_AVENUE_QUERY_CALL_PERSON:
        return JoinAvenueSystem_PickByGender(gender, 65, 66);
    case JOIN_AVENUE_QUERY_CHANGE_SHOP_PROMPT:
        return JoinAvenueSystem_PickByGender(gender, 67, 68);
    case JOIN_AVENUE_QUERY_CHANGE_SHOP_CONFIRM:
        return JoinAvenueSystem_PickByGender(gender, 69, 70);
    case JOIN_AVENUE_QUERY_CHANGE_SHOP_ACCEPTED:
        return JoinAvenueSystem_PickByGender(gender, 71, 72);
    case JOIN_AVENUE_QUERY_KEEP_SHOP:
        return JoinAvenueSystem_PickByGender(gender, 73, 74);
    case JOIN_AVENUE_QUERY_ASSISTANT_GREETING: {
        switch (shopKind) {
        case 0:
        default:
            return JoinAvenueSystem_PickByGender(gender, 122, 126);
        case 1:
            return JoinAvenueSystem_PickByGender(gender, 123, 127);
        case 3:
            return JoinAvenueSystem_PickByGender(gender, 124, 128);
        case 2:
            return JoinAvenueSystem_PickByGender(gender, 125, 129);
        }
    }
    case JOIN_AVENUE_QUERY_ASSISTANT_ACKNOWLEDGE: {
        switch (shopKind) {
        case 0:
        default:
            return JoinAvenueSystem_PickByGender(gender, 130, 134);
        case 1:
            return JoinAvenueSystem_PickByGender(gender, 131, 135);
        case 3:
            return JoinAvenueSystem_PickByGender(gender, 132, 136);
        case 2:
            return JoinAvenueSystem_PickByGender(gender, 133, 137);
        }
    }
    case JOIN_AVENUE_QUERY_AVENUE_RANK: {
        u16 rank = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL);

        if (rank >= JoinAvenueBinary_GetLastRangeEnd(ranks)) {
            return JoinAvenueSystem_PickByGender(gender, 148, 165);
        }
        return JoinAvenueSystem_PickByGender(gender, 138, 155);
    }
    case JOIN_AVENUE_QUERY_CHANGE_ASSISTANT_ROLE:
        return JoinAvenueSystem_PickByGender(gender, 142, 159);
    case JOIN_AVENUE_QUERY_REORDER_SHOPS:
        return JoinAvenueSystem_PickByGender(gender, 143, 160);
    case JOIN_AVENUE_QUERY_CEILING_COLOR_CHANGED:
        return JoinAvenueSystem_PickByGender(gender, 145, 162);
    case JOIN_AVENUE_QUERY_CHOOSE_CEILING_COLOR:
        return JoinAvenueSystem_PickByGender(gender, 144, 161);
    case JOIN_AVENUE_QUERY_CHOOSE_RECORD_PAGE:
        return JoinAvenueSystem_PickByGender(gender, 146, 163);
    case JOIN_AVENUE_QUERY_AVENUE_PROMOTION:
        return JoinAvenueSystem_PickByGender(gender, 147, 164);
    case JOIN_AVENUE_QUERY_AVENUE_BUSY:
        return JoinAvenueSystem_PickByGender(gender, 141, 158);
    case JOIN_AVENUE_QUERY_CHANGE_TITLE:
        return JoinAvenueSystem_PickByGender(gender, 139, 156);
    case JOIN_AVENUE_QUERY_CHANGE_NAME:
        return JoinAvenueSystem_PickByGender(gender, 140, 157);
    case JOIN_AVENUE_QUERY_CHANGE_GREETING:
        return JoinAvenueSystem_PickByGender(gender, 153, 170);
    case JOIN_AVENUE_QUERY_CANNOT_REORDER_SHOPS:
        return JoinAvenueSystem_PickByGender(gender, 154, 171);
    case JOIN_AVENUE_QUERY_SHOP_RANK: {
        u16 level = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(data)), 1);

        if (level >= JOIN_AVENUE_SHOP_MAX_LEVEL) {
            return JoinAvenueSystem_PickByGender(gender, 80, 85);
        }
        return JoinAvenueSystem_PickByGender(gender, 79, 84);
    }
    case JOIN_AVENUE_QUERY_PROMOTION:
        return JoinAvenueSystem_PickByGender(gender, 77, 78);
    case JOIN_AVENUE_QUERY_NEW_AVENUE_SHOPKEEPER:
        return 61;
    case JOIN_AVENUE_QUERY_NEW_AVENUE_CUSTOMER:
        return 62;
    case JOIN_AVENUE_QUERY_FAN_GREETING:
        return JoinAvenueSystem_PickByGender(gender, 59, 60);
    case JOIN_AVENUE_QUERY_RAFFLE_PRIZE:
        return JoinAvenueSystem_PickByGender(gender, 361, 367);
    case JOIN_AVENUE_QUERY_RAFFLE_LOST:
        return JoinAvenueSystem_PickByGender(gender, 360, 366);
    case JOIN_AVENUE_QUERY_RAFFLE_ALREADY_PLAYED:
        return JoinAvenueSystem_PickByGender(gender, 362, 368);
    case JOIN_AVENUE_QUERY_RAFFLE_DRAW:
        return JoinAvenueSystem_PickByGender(gender, 363, 369);
    case JOIN_AVENUE_QUERY_RAFFLE_CONGRATULATIONS:
        return JoinAvenueSystem_PickByGender(gender, 364, 370);
    case JOIN_AVENUE_QUERY_RAFFLE_RUNNING:
        return JoinAvenueSystem_PickByGender(gender, 365, 371);
    case JOIN_AVENUE_QUERY_PAYMENT:
        return JoinAvenueSystem_PickByGender(gender, 344, 345);
    case JOIN_AVENUE_QUERY_CANNOT_SELECT_EGG:
        return JoinAvenueSystem_PickByGender(gender, 346, 347);
    case JOIN_AVENUE_QUERY_NOT_AN_EGG:
        return JoinAvenueSystem_PickByGender(gender, 348, 349);
    case JOIN_AVENUE_QUERY_ALREADY_STRONG:
        return JoinAvenueSystem_PickByGender(gender, 350, 351);
    case JOIN_AVENUE_QUERY_ALREADY_FRIENDLY:
        return JoinAvenueSystem_PickByGender(gender, 352, 353);
    case JOIN_AVENUE_QUERY_ALREADY_FRIENDLY_ALT:
        return JoinAvenueSystem_PickByGender(gender, 354, 355);
    case JOIN_AVENUE_QUERY_MAXIMUM_LEVEL:
        return JoinAvenueSystem_PickByGender(gender, 356, 357);
    case JOIN_AVENUE_QUERY_UNWELL:
        return JoinAvenueSystem_PickByGender(gender, 358, 359);
    case JOIN_AVENUE_QUERY_GROOM_DONE:
        return JoinAvenueSystem_PickByGender(gender, 373, 375);
    case JOIN_AVENUE_QUERY_GROOM_SELECT:
        return JoinAvenueSystem_PickByGender(gender, 372, 374);
    case JOIN_AVENUE_QUERY_MEAL_DONE:
        return JoinAvenueSystem_PickByGender(gender, 377, 379);
    case JOIN_AVENUE_QUERY_MEAL_SELECT:
        return JoinAvenueSystem_PickByGender(gender, 376, 378);
    case JOIN_AVENUE_QUERY_TRAINING_DONE:
        return JoinAvenueSystem_PickByGender(gender, 381, 383);
    case JOIN_AVENUE_QUERY_TRAINING_SELECT:
        return JoinAvenueSystem_PickByGender(gender, 380, 382);
    case JOIN_AVENUE_QUERY_EGG_READY:
        return JoinAvenueSystem_PickByGender(gender, 385, 392);
    case JOIN_AVENUE_QUERY_EGG_SELECT:
        return JoinAvenueSystem_PickByGender(gender, 384, 391);
    case JOIN_AVENUE_QUERY_EGG_ANY_SECOND:
        return JoinAvenueSystem_PickByGender(gender, 386, 393);
    case JOIN_AVENUE_QUERY_EGG_SOON:
        return JoinAvenueSystem_PickByGender(gender, 387, 394);
    case JOIN_AVENUE_QUERY_EGG_CLOSE:
        return JoinAvenueSystem_PickByGender(gender, 388, 395);
    case JOIN_AVENUE_QUERY_EGG_NOT_CLOSE:
        return JoinAvenueSystem_PickByGender(gender, 389, 396);
    case JOIN_AVENUE_QUERY_EGG_LONG_TIME:
        return JoinAvenueSystem_PickByGender(gender, 390, 397);
    case JOIN_AVENUE_QUERY_CELEBRITY_GREETING:
        return JoinAvenueSystem_GetTrainerTypeText(texts, data, 11);
    case JOIN_AVENUE_QUERY_TRAINER_TEXT_17:
        return JoinAvenueSystem_GetTrainerTypeText(texts, data, 17);
    case JOIN_AVENUE_QUERY_TRAINER_TEXT_18:
        return JoinAvenueSystem_GetTrainerTypeText(texts, data, 18);
    case JOIN_AVENUE_QUERY_TRAINER_TEXT_19:
        return JoinAvenueSystem_GetTrainerTypeText(texts, data, 19);
    case JOIN_AVENUE_QUERY_TRAINER_TEXT_20:
        return JoinAvenueSystem_GetTrainerTypeText(texts, data, 20);
    case JOIN_AVENUE_QUERY_TRAINER_TEXT_21:
        return JoinAvenueSystem_GetTrainerTypeText(texts, data, 21);
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_0:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_1:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_2:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_3:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_4:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_5:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_6:
    case JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_7: {
        JoinAvenuePersonData *occupant;
        StringBuf *name;
        u32 shopName;
        u16 shopId;

        query -= JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_0;
        occupant = JoinAvenueDatas_Get(datas, JOIN_AVENUE_DATA_OCCUPANT, query);
        shopName = JoinAvenueShopData_GetShopParam(
            JoinAvenueShopData_GetPersonShop(shopData, JoinAvenueData_GetPerson(occupant)), 0);
        shopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(occupant)), 0);
        name = JoinAvenueSystem_FormatShopText(shopData, occupant, shopId, heapId);
        GFL_WordSetSetStringBuffer(wordSet, 0, name, JoinAvenueData_GetParam(occupant, JOIN_AVENUE_PARAM_GENDER, NULL),
                                   1, 2);
        GFL_StringBufFree(name);
        return shopName + 2165;
    }
    case JOIN_AVENUE_QUERY_RECORD_RANK: {
        u32 message;
        u32 candidates[9] = { 0 };
        s32 count = 0;
        JoinAvenuePerson *person = JoinAvenueData_GetPerson(data);
        BOOL hasRecord = FALSE;
        s32 i;
        u32 pick;

        for (i = 0; i < JOIN_AVENUE_RECORD_COUNT; i++) {
            JoinAvenueRecord *record = JoinAvenueOccupants_GetRecord(occupants, i);

            if (!JoinAvenueRecord_IsEmpty(record) &&
                JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_SHOP_KIND, NULL) == 2) {
                hasRecord = TRUE;
                break;
            }
        }
        if (!hasRecord) {
            return 0;
        }
        for (i = 0; i <= 8; i++) {
            if (JoinAvenueSystem_GetRecordRank(occupants, person, i) == 0) {
                candidates[count] = i;
                count++;
            }
        }
        if (count == 0) {
            return 0;
        }
        pick = GFL_RandomLC(count);
        message = JoinAvenueSystem_PickByGender(gender, 103, 112);
        return message + candidates[pick];
    }
    case JOIN_AVENUE_QUERY_RECOMMEND_SHOP:
        return JoinAvenueSystem_PickByGender(gender, 89, 96);
    case JOIN_AVENUE_QUERY_RECOMMEND_VISIT:
        return JoinAvenueSystem_PickByGender(gender, 90, 97);
    case JOIN_AVENUE_QUERY_RECOMMEND_MESSAGE:
        return JoinAvenueSystem_PickByGender(gender, 91, 98);
    case JOIN_AVENUE_QUERY_RECOMMEND_NEXT_TIME:
        return JoinAvenueSystem_PickByGender(gender, 92, 99);
    case JOIN_AVENUE_QUERY_GRIN:
        return JoinAvenueSystem_PickByGender(gender, 93, 100);
    case JOIN_AVENUE_QUERY_SMILE:
        return JoinAvenueSystem_PickByGender(gender, 94, 101);
    case JOIN_AVENUE_QUERY_BIG_SMILE:
        return JoinAvenueSystem_PickByGender(gender, 95, 102);
    case JOIN_AVENUE_QUERY_MOTIVATION: {
        u32 level = JoinAvenueSystem_GetVisitPoints(sys, data);

        if (!JoinAvenueSystem_IsFull(sys)) {
            return 0;
        }
        if (level >= 20) {
            return JoinAvenueSystem_PickByGender(gender, 83, 88);
        }
        if (level >= 10) {
            return JoinAvenueSystem_PickByGender(gender, 82, 87);
        }
        if (level >= 5) {
            return JoinAvenueSystem_PickByGender(gender, 81, 86);
        }
        return 0;
    }
    }
    return 0;
}

// Whether a person matches one of the conditions of a type of person, and the row of the condition that is chosen: the
// one of priority 2, else the highest
static BOOL JoinAvenueSystem_MatchCondition(u32 type, JoinAvenuePerson *person, JoinAvenueSystem *sys, u32 *row) {
    s32 i;
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    JoinAvenueBinary *types = JoinAvenueSystem_GetPersonTypes(sys);
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenueShop *shop = JoinAvenuePerson_GetShop(person);
    const u16 *shopRow = JoinAvenueShopData_GetPersonShop(shopData, person);
    u32 shopKind;
    BOOL found;
    s32 best;
    u32 index;

    JoinAvenueShop_GetField(shop, 1);
    JoinAvenueShopData_GetShopParam(shopRow, 0);
    shopKind = JoinAvenueShopData_GetShopParam(shopRow, 0);
    found = FALSE;
    best = found - 1;
    index = 0;

    for (i = 0; i < 6; i++) {
        u16 condition = JoinAvenueBinary_Get(types, type, i * 6 + 6);
        u16 value = JoinAvenueBinary_Get(types, type, i * 6 + 7);
        u16 priority = JoinAvenueBinary_Get(types, type, i * 6 + 8);
        BOOL matches = FALSE;

        switch (condition) {
        case JOIN_AVENUE_VISIT_CONDITION_SHOP_KIND:
            if (shopKind == value) {
                matches = TRUE;
            }
            break;
        case JOIN_AVENUE_VISIT_CONDITION_GENDER:
            if (value == joinAveTextHandler(person, JOIN_AVENUE_PARAM_GENDER, NULL)) {
                matches = TRUE;
            }
            break;
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_0:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_1:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_2:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_3:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_4:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_5:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_6:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_7:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_8:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_9:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_10:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_11:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_12:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_13:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_14:
        case JOIN_AVENUE_VISIT_CONDITION_ANSWER_15:
            if (value + 1 ==
                joinAveTextHandler(
                    person, JOIN_AVENUE_PARAM_VALUE + (u16)(condition - JOIN_AVENUE_VISIT_CONDITION_ANSWER_0), NULL)) {
                matches = TRUE;
            }
            break;
        case JOIN_AVENUE_VISIT_CONDITION_LINK_TRADES:
        case JOIN_AVENUE_VISIT_CONDITION_NICKNAMES:
        case JOIN_AVENUE_VISIT_CONDITION_AVENUE_CUSTOMERS:
        case JOIN_AVENUE_VISIT_CONDITION_SHOPPING_MONEY:
        case JOIN_AVENUE_VISIT_CONDITION_PASSERSBY:
        case JOIN_AVENUE_VISIT_CONDITION_LINK_BATTLES:
        case JOIN_AVENUE_VISIT_CONDITION_POKEMON_CAUGHT:
        case JOIN_AVENUE_VISIT_CONDITION_EGGS_HATCHED:
        case JOIN_AVENUE_VISIT_CONDITION_MEDALS: {
            u16 record = condition - JOIN_AVENUE_VISIT_CONDITION_LINK_TRADES;

            if (value == 0) {
                if (JoinAvenueSystem_GetRecordRank(occupants, person, record) == 0) {
                    matches = TRUE;
                }
            } else if (record == JOIN_AVENUE_RECORD_MEDALS) {
                if (joinAveTextHandler(person, JOIN_AVENUE_PARAM_MEDAL_COUNT, NULL) >= value) {
                    matches = TRUE;
                }
            } else if (record < 8) {
                if (joinAveTextHandler(person, JOIN_AVENUE_PARAM_RECORD1 + record, NULL) >= value) {
                    matches = TRUE;
                }
            }
            break;
        }
        default:
            matches = FALSE;
            break;
        }

        if (matches) {
            found = TRUE;
            if (priority == JOIN_AVENUE_VISIT_PRIORITY_DOUBLE) {
                index = i;
                break;
            }
            if (best < priority) {
                best = priority;
                index = i;
            }
        }
    }

    if (row != NULL) {
        *row = index;
    }
    return found;
}

BOOL JoinAvenueSystem_GetPersonVisit(JoinAvenuePersonData *data, JoinAvenuePerson *person, JoinAvenueSystem *sys,
                                     u16 *message, u16 *shopMessage, u16 *points) {
    JoinAvenueBinary *types = JoinAvenueSystem_GetPersonTypes(sys);
    JoinAvenueBinary *texts = JoinAvenueSystem_GetTexts(sys);
    u16 personType;
    u16 gender;
    BOOL isShop5;
    u32 multiplier;
    BOOL found;
    u16 kind;
    u16 shopKind;
    u32 index;

    personType = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_VISIT_TYPE, NULL);
    isShop5 = FALSE;
    gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
    multiplier = 0;
    kind = JoinAvenueData_GetType(data);
    shopKind = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
    if (kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5) {
        isShop5 = TRUE;
    }

    found = JoinAvenueSystem_MatchCondition(personType, person, sys, &index);
    if (joinAveTextHandler(person, JOIN_AVENUE_PARAM_GENDER, NULL) == 0) {
        *shopMessage = JoinAvenueBinary_Get(types, personType, index * 6 + 9);
    } else {
        *shopMessage = JoinAvenueBinary_Get(types, personType, index * 6 + 10);
    }

    if (found) {
        *points = JoinAvenueBinary_Get(types, personType, 4);
        multiplier = JoinAvenueBinary_Get(types, personType, index * 6 + 8);
        *points = (*points * sShopKindMultipliers[multiplier]) >> 12;
        if (JoinAvenueData_GetType(data) == JOIN_AVENUE_PERSON_ENTRY) {
            switch (JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL)) {
            case 5:
                *points = (*points * 0x2000) >> 12;
                break;
            case 4:
                *points = (*points * 0xc00) >> 12;
                break;
            }
        }
    }

    if (found) {
        if (isShop5) {
            *message = JoinAvenueSystem_GetTrainerTypeText(texts, data, 15);
        } else {
            multiplier += 251;
            *message = multiplier;
        }
    } else if (isShop5) {
        *message = JoinAvenueSystem_GetTrainerTypeText(texts, data, 16);
    } else if (gender == 0) {
        *message = 256;
    } else {
        *message = 257;
    }
    return found;
}

// Adds points to the avenue's popularity, and returns what that brought: 0 nothing, 1 a new rank, 2 no more ranks, 3
// a new shop, 4 a new rank with new texts, 5 both
u32 JoinAvenueSystem_AddPopularity(JoinAvenueSystem *sys, GameData *gameData, u32 points, u16 *rank) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueBinary *ranks = JoinAvenueSystem_GetRanks(sys);
    BOOL newTexts = FALSE;
    u32 popularity = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_POPULARITY, NULL);
    u32 required;
    u32 range;
    u32 nextRange;
    u32 oldMessage;
    u32 shop;
    BOOL newShop;

    *rank = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL);
    if (*rank >= JoinAvenueBinary_GetLastRangeEnd(ranks)) {
        return JOIN_AVENUE_POPULARITY_MAX;
    }

    range = JoinAvenueBinary_FindRange(ranks, *rank);
    required = JoinAvenueBinary_Get(ranks, range, 5);
    if (popularity + points < required) {
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_POPULARITY, popularity + points);
        return JOIN_AVENUE_POPULARITY_NONE;
    }

    (*rank)++;
    JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_RANK, *rank);
    JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_POPULARITY, 0);
    nextRange = JoinAvenueBinary_FindRange(ranks, *rank);
    oldMessage = JoinAvenueBinary_Get(ranks, range, 6);
    shop = JoinAvenueSystem_GetUnlockForRank(sys, gameData, *rank);
    if (oldMessage != JoinAvenueBinary_Get(ranks, nextRange, 6)) {
        newTexts = TRUE;
    }

    if (shop != 0) {
        if (shop == 8) {
            JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_UNLOCK_PENDING_8, 1);
        }
        JoinAvenueInfo_SetParam(info, shop + JOIN_AVENUE_INFO_UNLOCK_PENDING_1 - 1, 1);
        newShop = TRUE;
    } else {
        newShop = FALSE;
    }

    if (newShop && newTexts) {
        return JOIN_AVENUE_POPULARITY_UNLOCK_TEXT;
    }
    if (newShop) {
        return JOIN_AVENUE_POPULARITY_UNLOCK;
    }
    return newTexts ? JOIN_AVENUE_POPULARITY_RANK_TEXT : JOIN_AVENUE_POPULARITY_RANK;
}

// Adds experience to a person's shop, and returns what that brought: 0 nothing, 1 a new level, 2 a new level of a
// different kind of shop, 3 the highest level already
u32 JoinAvenueSystem_AddShopExperience(JoinAvenuePerson *person, JoinAvenueSystem *sys, u32 points, u16 *level) {
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueShop *shop = JoinAvenuePerson_GetShop(person);
    u32 experience = JoinAvenueShop_GetField(shop, 2);
    const u16 *shopRow = JoinAvenueShopData_GetPersonShop(shopData, person);
    u32 needed = JoinAvenueShopData_GetShopParam(shopRow, 3);
    u32 kind = JoinAvenueShopData_GetShopParam(shopRow, 0);
    u32 column1 = JoinAvenueShopData_GetShopParam(shopRow, 1);
    const u16 *newRow;

    *level = JoinAvenueShop_GetField(shop, 1);
    if (*level >= JOIN_AVENUE_SHOP_MAX_LEVEL) {
        return JOIN_AVENUE_EXPERIENCE_COUNT;
    }
    if (experience + points < needed) {
        JoinAvenueShop_SetField(shop, 2, experience + points);
        return JOIN_AVENUE_EXPERIENCE_NONE;
    }

    (*level)++;
    JoinAvenueShop_SetField(shop, 1, *level);
    JoinAvenueShop_SetField(shop, 2, 0);
    JoinAvenueShop_SetField(shop, 3, 0);
    JoinAvenueShop_SetField(shop, 0, JoinAvenueShopData_FindShop(shopData, kind, *level, column1));
    newRow = JoinAvenueShopData_GetPersonShop(shopData, person);
    if (JoinAvenueSystem_AreAllShopsMaxLevel(sys)) {
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_MAX_LEVEL_WEEK, 1);
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_MAX_LEVEL_DAYS, 0);
    }
    if (JoinAvenueShopData_GetShopParam(shopRow, 6) != JoinAvenueShopData_GetShopParam(newRow, 6)) {
        return JOIN_AVENUE_EXPERIENCE_LAYOUT;
    }
    return JOIN_AVENUE_EXPERIENCE_LEVEL;
}

u32 JoinAvenueSystem_GetMaxLevelWeek(JoinAvenueSystem *sys) {
    return JoinAvenue_GetParam(JoinAvenueSystem_GetInfo(sys), JOIN_AVENUE_INFO_MAX_LEVEL_WEEK, NULL);
}

// Whether all of the occupants' shops are at the highest level
BOOL JoinAvenueSystem_AreAllShopsMaxLevel(JoinAvenueSystem *sys) {
    JoinAvenuePersonData **datas = JoinAvenueSystem_GetDatas(sys);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueDataIter iter = JoinAvenueDatas_StartIter(datas, sOccupantKinds, 1);
    JoinAvenuePersonData *data;

    for (;;) {
        data = JoinAvenueDatas_NextIter(datas, &iter, sOccupantKinds, 1);
        if (data == NULL) {
            break;
        }
        if (JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(data)), 1) !=
            JOIN_AVENUE_SHOP_MAX_LEVEL) {
            return FALSE;
        }
    }
    return TRUE;
}

// Puts a text in the word set: the one of the kind of the first parameter, about the person that the second one
// chooses: the script's own person (0xfe), none (0xff), or the one of a kind of data of the avenue by the third
void JoinAvenueSystem_SetScriptWord(u32 type, u32 who, u16 index, u32 wordIndex, JoinAvenueSystem *sys,
                                    JoinAvenueFieldPerson *person, WordSet *wordSet, GameData *gameData,
                                    HeapID heapId) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenueBinary *ranks = JoinAvenueSystem_GetRanks(sys);
    JoinAvenuePerson *player = JoinAvenueOccupants_GetPlayerPerson(JoinAvenueSystem_GetOccupants(sys));
    JoinAvenuePersonData *data;
    JoinAvenuePerson *joinPerson;

    switch (who) {
    case JOIN_AVENUE_WORD_NO_PERSON:
        data = NULL;
        break;
    case JOIN_AVENUE_WORD_CURRENT_PERSON:
        data = JoinAvenuePerson_GetData(person);
        joinPerson = JoinAvenueData_GetPerson(data);
        break;
    default:
        data = JoinAvenueDatas_GetByScript(JoinAvenueSystem_GetDatas(sys), who, index);
        joinPerson = JoinAvenueData_GetPerson(data);
        break;
    }

    switch (type) {
    case JOIN_AVENUE_WORD_PERSON_NAME: {
        StringBuf *buf = GFL_StringBufCreate(8, HEAPID_TAIL(heapId));
        u32 gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
        u16 name[8];

        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_NAME, name);
        GFL_StringBufLoadString(buf, name);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_SHOP_NAME: {
        u16 shopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(joinPerson), 0);
        StringBuf *buf = JoinAvenueSystem_FormatShopText(shopData, data, shopId, heapId);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf,
                                   JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL), 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_DESIRED_SHOP_NAME: {
        u16 shopId = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_ID, NULL);
        u16 trainerId = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_TRAINER_ID, NULL);
        u16 version = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_VERSION, NULL);
        u16 keepShopLevel = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, NULL);
        StringBuf *buf = JoinAvenueSystem_FormatShopText(
            shopData, data, JoinAvenue_ChooseShop(shopId, trainerId, version, keepShopLevel, info, shopData), heapId);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf,
                                   JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL), 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_GREETING: {
        StringBuf *buf = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
        u32 gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
        u16 greeting[9];

        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GREETING, greeting);
        GFL_StringBufLoadString(buf, greeting);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_AVENUE_TITLE: {
        StringBuf *buf = GFL_StringBufCreate(11, HEAPID_TAIL(heapId));
        u32 gender = getTrainerGender(GetGameDataPlayerInfo(gameData));
        u16 name[11];

        JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_TITLE, name);
        GFL_StringBufLoadString(buf, name);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_MESSAGE1: {
        StringBuf *buf = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
        u32 gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
        u16 message[9];

        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_MESSAGE1, message);
        GFL_StringBufLoadString(buf, message);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_MESSAGE2: {
        StringBuf *buf = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
        u32 gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
        u16 message[9];

        JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_MESSAGE2, message);
        GFL_StringBufLoadString(buf, message);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_PLAYER_MESSAGE1: {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
        StringBuf *buf = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
        u32 gender = getTrainerGender(playerInfo);
        u16 message[9];

        joinAveTextHandler(player, JOIN_AVENUE_PARAM_MESSAGE1, message);
        GFL_StringBufLoadString(buf, message);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_PLAYER_MESSAGE2: {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
        StringBuf *buf = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
        u32 gender = getTrainerGender(playerInfo);
        u16 message[9];

        joinAveTextHandler(player, JOIN_AVENUE_PARAM_MESSAGE2, message);
        GFL_StringBufLoadString(buf, message);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, gender, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_YEAR:
        WordSetNumber(wordSet, wordIndex, JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_YEAR, NULL), 2,
                      NUMBER_PAD_ZERO, TRUE);
        break;
    case JOIN_AVENUE_WORD_MONTH:
        WordSetNumber(wordSet, wordIndex, JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_MONTH, NULL), 2,
                      NUMBER_PAD_NONE, TRUE);
        break;
    case JOIN_AVENUE_WORD_DAY:
        WordSetNumber(wordSet, wordIndex, JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_DAY, NULL), 2,
                      NUMBER_PAD_NONE, TRUE);
        break;
    case JOIN_AVENUE_WORD_SHOP_KIND_DESCRIPTION: {
        u16 shopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(joinPerson), 0);
        u32 shopName = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shopData, shopId), 0);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                             SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
        StringBuf *buf = GFL_MessageDataLoadStringBufferNew(messageData, shopName + 280);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        GFL_MessageDataFree(messageData);
        break;
    }
    case JOIN_AVENUE_WORD_DESIRED_SHOP_KIND: {
        u16 shopId = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_ID, NULL);
        u16 trainerId = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_TRAINER_ID, NULL);
        u16 version = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_VERSION, NULL);
        u16 keepShopLevel = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, NULL);
        u32 shopName = JoinAvenueShopData_GetShopParam(
            JoinAvenueShopData_GetShop(
                shopData, JoinAvenue_ChooseShop(shopId, trainerId, version, keepShopLevel, info, shopData)),
            0);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                             SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
        StringBuf *buf = GFL_MessageDataLoadStringBufferNew(messageData, shopName + 280);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        GFL_MessageDataFree(messageData);
        break;
    }
    case JOIN_AVENUE_WORD_PLAYER_SHOP_KIND: {
        JoinAvenuePerson *occupant = JoinAvenueOccupants_GetPlayerPerson(JoinAvenueSystem_GetOccupants(sys));
        u32 shopName = JoinAvenueShopData_GetShopParam(
            JoinAvenueShopData_GetShop(shopData,
                                       (u16)JoinAvenuePerson_GetShopId(occupant, GetGameDataPlayerInfo(gameData))),
            0);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                             SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
        StringBuf *buf = GFL_MessageDataLoadStringBufferNew(messageData, shopName + 280);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        GFL_MessageDataFree(messageData);
        break;
    }
    case JOIN_AVENUE_WORD_AVENUE_NAME: {
        StringBuf *buf = GFL_StringBufCreate(21, HEAPID_TAIL(heapId));
        u16 name[21];

        JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_NAME, name);
        GFL_StringBufLoadString(buf, name);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        break;
    }
    case JOIN_AVENUE_WORD_PROMOTION_DAYS:
        WordSetNumber(wordSet, wordIndex, 7 - JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_MAX_LEVEL_DAYS, NULL), 1,
                      NUMBER_PAD_NONE, TRUE);
        break;
    case JOIN_AVENUE_WORD_SHOP_EXPERIENCE_REMAINING: {
        const u16 *shopRow = JoinAvenueShopData_GetPersonShop(shopData, joinPerson);
        JoinAvenueShop *shop = JoinAvenuePerson_GetShop(joinPerson);
        s32 remaining = JoinAvenueShopData_GetShopParam(shopRow, 3) - (u16)JoinAvenueShop_GetField(shop, 2);

        if (remaining < 0) {
            remaining = 0;
        }
        WordSetNumber(wordSet, wordIndex, remaining, 5, NUMBER_PAD_NONE, TRUE);
        break;
    }
    case JOIN_AVENUE_WORD_SHOP_LEVEL: {
        u16 level;

        JoinAvenueShopData_GetPersonShop(shopData, joinPerson);
        level = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(joinPerson), 1);
        WordSetNumber(wordSet, wordIndex, level + 1, 4, NUMBER_PAD_NONE, TRUE);
        break;
    }
    case JOIN_AVENUE_WORD_AVENUE_RANK:
        WordSetNumber(wordSet, wordIndex, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL), 4, NUMBER_PAD_NONE,
                      TRUE);
        break;
    case JOIN_AVENUE_WORD_AVENUE_RANK_TITLE: {
        u32 message = JoinAvenueBinary_Get(
            ranks, JoinAvenueBinary_FindRange(ranks, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL)), 6);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                             SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
        StringBuf *buf = GFL_MessageDataLoadStringBufferNew(messageData, message);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        GFL_MessageDataFree(messageData);
        break;
    }
    case JOIN_AVENUE_WORD_POPULARITY_REMAINING: {
        u32 rank = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL);
        u32 popularity = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_POPULARITY, NULL);
        s32 remaining = JoinAvenueBinary_Get(ranks, JoinAvenueBinary_FindRange(ranks, rank), 5) - popularity;

        if (remaining < 0) {
            remaining = 0;
        }
        WordSetNumber(wordSet, wordIndex, remaining, 5, NUMBER_PAD_NONE, TRUE);
        break;
    }
    case JOIN_AVENUE_WORD_SHOP_KIND: {
        u32 shopName = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetPersonShop(shopData, joinPerson), 0);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                             SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
        StringBuf *buf = GFL_MessageDataLoadStringBufferNew(messageData, shopName + 320);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        GFL_MessageDataFree(messageData);
        break;
    }
    case JOIN_AVENUE_WORD_ARRIVAL_METHOD: {
        u32 arrivalMethod = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_ARRIVAL_METHOD, NULL);
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                             SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
        StringBuf *buf = GFL_MessageDataLoadStringBufferNew(messageData, arrivalMethod + 1488);

        GFL_WordSetSetStringBuffer(wordSet, wordIndex, buf, 2, 1, 2);
        GFL_StringBufFree(buf);
        GFL_MessageDataFree(messageData);
        break;
    }
    }
}

// The tier of a new person, rolled with the weights of the avenue's rank
static u32 JoinAvenueSystem_RollTier(JoinAvenuePersonData *data, JoinAvenueSystem *sys) {
    JoinAvenueBinary *ranks = JoinAvenueSystem_GetRanks(sys);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    u32 total = 0;
    u32 range = JoinAvenueBinary_FindRange(ranks, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL));
    u32 roll = JoinAvenueData_Roll(data, 2, 100);
    s32 tier;

    for (tier = 0; tier < 4; tier++) {
        total += JoinAvenueBinary_Get(ranks, range, tier + 2);
        if (total > roll) {
            return tier;
        }
    }
    return 0;
}

// Whether a type of person is available at the avenue's popularity
static BOOL JoinAvenueSystem_IsTypeAvailable(JoinAvenueSystem *sys, JoinAvenueBinary *table, u16 row) {
    u32 unlock = JoinAvenueBinary_Get(table, row, 2);
    u16 rank;
    BOOL available;
    JoinAvenueBinary *shops;
    JoinAvenueInfo *info;

    switch (unlock) {
    default:
        return FALSE;
    case 0:
        return TRUE;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        info = JoinAvenueSystem_GetInfo(sys);
        shops = JoinAvenueSystem_GetShopOpenings(sys);
        available = FALSE;
        rank = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL);
        if (rank >= JoinAvenueBinary_Get(shops, unlock - 1, 4)) {
            available = TRUE;
        }
        return available;
    }
}

// A random type of person of the tier, among those available
static u32 JoinAvenueSystem_PickTypeOfTier(JoinAvenuePersonData *data, JoinAvenueSystem *sys, u32 tier) {
    JoinAvenueBinary *types = JoinAvenueSystem_GetPersonTypes(sys);
    u32 count = 0;
    u32 row;
    u32 pick;

    for (row = 1; row < JoinAvenueBinary_GetRowCount(types); row++) {
        u32 rowTier = JoinAvenueBinary_Get(types, row, 3);
        BOOL available = JoinAvenueSystem_IsTypeAvailable(sys, types, row);

        if (tier == rowTier && available) {
            count++;
        }
    }

    pick = JoinAvenueData_Roll(data, 3, count);
    count = 0;
    for (row = 1; row < JoinAvenueBinary_GetRowCount(types); row++) {
        u32 rowTier = JoinAvenueBinary_Get(types, row, 3);
        BOOL available = JoinAvenueSystem_IsTypeAvailable(sys, types, row);

        if (tier == rowTier && available) {
            if (count == pick) {
                return row;
            }
            count++;
        }
    }
    return 1;
}

// The type of person that a new person is made, by the tier it rolls
static u32 JoinAvenueSystem_ChoosePersonType(JoinAvenuePersonData *data, JoinAvenueSystem *sys, GameData *gameData) {
    u32 result;
    u32 tier = JoinAvenueSystem_RollTier(data, sys);
    BOOL hasPlayerShop = FALSE;
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenuePerson *player = JoinAvenueOccupants_GetPlayerPerson(JoinAvenueSystem_GetOccupants(sys));
    u32 playerShopKind = JoinAvenueShopData_GetShopParam(
        JoinAvenueShopData_GetShop(shopData, (u16)JoinAvenuePerson_GetShopId(player, GetGameDataPlayerInfo(gameData))),
        0);
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    s32 i;

    for (i = 0; i < JOIN_AVENUE_PERSON_COUNT; i++) {
        JoinAvenuePerson *person = JoinAvenueOccupants_GetPerson(occupants, i);

        if (!JoinAvenuePerson_IsEmpty(person)) {
            u32 shopKind;

            JoinAvenuePerson_GetShop(person);
            shopKind = JoinAvenueShopData_GetShopParam(
                JoinAvenueShopData_GetPersonShop(JoinAvenueSystem_GetShopData(sys), person), 0);
            if (shopKind == playerShopKind) {
                hasPlayerShop = TRUE;
                break;
            }
        }
    }

    if (hasPlayerShop) {
        s32 roll = JoinAvenueData_Roll(data, 4, 100);

        if (roll < sNewShopChances[tier]) {
            return playerShopKind + 1;
        }
    }

    result = JoinAvenueSystem_PickTypeOfTier(data, sys, tier);
    if (tier != 0) {
        JoinAvenueOccupants *occupants2;
        BOOL unused;
        u16 type = result;
        u32 row;

        JoinAvenueSystem_GetPersonTypes(sys);
        occupants2 = JoinAvenueSystem_GetOccupants(sys);
        unused = TRUE;
        for (i = 0; i < JOIN_AVENUE_PERSON_COUNT; i++) {
            JoinAvenuePerson *person = JoinAvenueOccupants_GetPerson(occupants2, i);

            if (!JoinAvenuePerson_IsEmpty(person) && JoinAvenueSystem_MatchCondition(type, person, sys, &row)) {
                unused = FALSE;
                break;
            }
        }
        if (unused) {
            result = JoinAvenueSystem_PickTypeOfTier(data, sys, 0);
        }
    }
    return result;
}

MoneyWindow *JoinAvenueRecords_CreateWindow(FieldMessageBG *messageBGSystem, HeapID heapId) {
    return FieldMessageBG_CreateMoneyWindow(messageBGSystem, NULL, 1, 1, 30, 22);
}

// Draws a page of the avenue's records: the people with the most of one thing, with their rank and number
void JoinAvenueRecords_PrintPage(MoneyWindow *window, JoinAvenueOccupants *occupants, FieldMessageBG *messageBGSystem,
                                 WordSet *wordSet, GameData *gameData, u32 page, HeapID heapId) {
    JoinAvenueRankEntry entries[JOIN_AVENUE_PERSON_COUNT + 1];
    s32 total;
    s32 count = 0;
    u32 rank = 0;
    u32 position = 0;
    JoinAvenueWork *work = GameData_GetJoinAvenueWork(gameData);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    StringBuf *nameBuf;
    MessageData *messageData;
    Font *font;
    StringBuf *templateBuf;
    StringBuf *lineBuf;
    s32 i;
    s32 j;

    for (i = 0; i < JOIN_AVENUE_PERSON_COUNT + 1; i++) {
        entries[i].index = -1;
        entries[i].value = -1;
    }

    for (j = JOIN_AVENUE_PERSON_COUNT - 1; j >= 0; j--) {
        JoinAvenuePerson *person = JoinAvenueOccupants_GetPerson(occupants, j);

        if (!JoinAvenuePerson_IsEmpty(person)) {
            if ((JoinAvenuePerson_HasExtraData(person, 1) && page < 4) ||
                (JoinAvenuePerson_HasExtraData(person, 2) && page >= 4) ||
                (JoinAvenuePerson_HasExtraData(person, 0) && page == JOIN_AVENUE_RECORD_MEDALS)) {
                JoinAvenueRankEntry *entry = &entries[count];

                entry->index = j;
                if (page < 8) {
                    entry->value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_RECORD1 + page, NULL);
                } else {
                    entry->value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_MEDAL_COUNT, NULL);
                }
                if (entry->value != 0) {
                    count++;
                }
            }
        }
    }

    entries[count].index = JOIN_AVENUE_PERSON_COUNT;
    if (page < 8) {
        entries[count].value = JoinAvenueWork_Get(work, page);
    } else {
        entries[count].value = MedalBox_GetObtainedCount(SaveControl_GetMedalBox(GameData_GetSaveControl(gameData)), 0);
    }

    for (i = 0; i < count; i++) {
        for (j = count; j > i; j--) {
            JoinAvenueRankEntry *upper = &entries[j - 1];
            u32 value = upper->value;
            JoinAvenueRankEntry *lower = &entries[j];

            if (value < lower->value) {
                u32 index = upper->index;

                *upper = *lower;
                lower->value = value;
                lower->index = index;
            }
        }
    }

    nameBuf = GFL_StringBufCreate(8, HEAPID_TAIL(heapId));
    templateBuf = GFL_StringBufCreate(128, HEAPID_TAIL(heapId));
    lineBuf = GFL_StringBufCreate(128, HEAPID_TAIL(heapId));
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP,
                                            HEAPID_TAIL(heapId));
    font = MessageBGPrinter_GetFont(messageBGSystem);
    MessageBGPrinter_ClearMessageWindow(window);
    GFL_MessageDataLoadStringBuffer(messageData, JOIN_AVENUE_MESSAGE_RANK_PAGE + page, lineBuf);
    MessageBGPrinter_MessageWindowPrintString(window, 120 - GFL_FontGetBlockWidth(lineBuf, font, 0) / 2, 0, lineBuf);

    total = count + 1;
    for (i = 0; i < total; i++) {
        JoinAvenueRankEntry *entry = &entries[i];
        u32 index = entry->index;
        JoinAvenuePerson *person;
        u32 width;
        u32 y;
        u32 value;
        BOOL shared;

        if (index == JOIN_AVENUE_RECORD_PLAYER_INDEX) {
            person = JoinAvenueOccupants_GetPlayerPerson(occupants);
        } else {
            person = JoinAvenueOccupants_GetPerson(occupants, index);
        }

        GFL_MessageDataLoadStringBuffer(messageData, JOIN_AVENUE_MESSAGE_RANK_PAGE + 9, templateBuf);
        WordSetNumber(wordSet, 0, rank + 1, 1, 1, 1);
        GFL_WordSetFormatStringBuffer(wordSet, lineBuf, templateBuf);
        width = GFL_FontGetBlockWidth(lineBuf, font, 0);
        y = (i * 2 + 3) * 8;
        MessageBGPrinter_MessageWindowPrintString(window, 40 - width, y, lineBuf);

        GFL_MessageDataLoadStringBuffer(messageData, JOIN_AVENUE_MESSAGE_RANK_PAGE + 10, templateBuf);
        if (index == JOIN_AVENUE_RECORD_PLAYER_INDEX) {
            copyVarForText(wordSet, 0, playerInfo);
        } else {
            u32 gender = joinAveTextHandler(person, JOIN_AVENUE_PARAM_GENDER, NULL);
            u16 name[8];

            joinAveTextHandler(person, JOIN_AVENUE_PARAM_NAME, name);
            GFL_StringBufLoadString(nameBuf, name);
            GFL_WordSetSetStringBuffer(wordSet, 0, nameBuf, gender, 1, 2);
        }
        GFL_WordSetFormatStringBuffer(wordSet, lineBuf, templateBuf);
        GFL_FontGetBlockWidth(lineBuf, font, 0);
        MessageBGPrinter_MessageWindowPrintString(window, 56, y, lineBuf);

        GFL_MessageDataLoadStringBuffer(messageData, JOIN_AVENUE_MESSAGE_RANK_PAGE + JOIN_AVENUE_WORK_MET_FIRST,
                                        lineBuf);
        MessageBGPrinter_MessageWindowPrintString(window, 128, y, lineBuf);

        GFL_MessageDataLoadStringBuffer(messageData, JOIN_AVENUE_MESSAGE_RANK_PAGE + 12, templateBuf);
        value = entry->value;
        WordSetNumber(wordSet, 0, value, 9, 1, 1);
        GFL_WordSetFormatStringBuffer(wordSet, lineBuf, templateBuf);
        MessageBGPrinter_MessageWindowPrintString(window, 216 - GFL_FontGetBlockWidth(lineBuf, font, 0), y, lineBuf);

        shared = TRUE;
        if (i + 1 < total && value == entries[i + 1].value) {
            shared = FALSE;
        }
        position++;
        if (shared) {
            rank = position;
        }
    }

    GFL_MessageDataFree(messageData);
    GFL_StringBufFree(lineBuf);
    GFL_StringBufFree(templateBuf);
    GFL_StringBufFree(nameBuf);
}

// The rank of the avenue's popularity that a tier gets
u32 JoinAvenueSystem_GetUnlock(JoinAvenueSystem *sys, GameData *gameData) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    u32 i;

    for (i = 0; i < JOIN_AVENUE_SHOP_KIND_COUNT; i++) {
        const JoinAvenueUnlock *unlock = &sUnlocks[i];

        if (unlock->check(sys, gameData) && JoinAvenue_GetParam(info, unlock->pendingParam, NULL) != 0) {
            return sUnlocks[i].id;
        }
    }
    return 0;
}

// The row of the table whose column 9 is an unlock
static u32 JoinAvenueSystem_FindUnlockRow(JoinAvenueBinary *table, u32 id) {
    u32 row;

    for (row = 0; row < JoinAvenueBinary_GetRowCount(table); row++) {
        if (id == JoinAvenueBinary_Get(table, row, 9)) {
            return row;
        }
    }
    return 0;
}

u32 JoinAvenueSystem_GetUnlockForRank(JoinAvenueSystem *sys, GameData *gameData, u32 rank) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueBinary *ranks = JoinAvenueSystem_GetRanks(sys);
    BOOL rankReached;
    BOOL blocked;
    BOOL available;
    const JoinAvenueUnlock *unlock;
    u32 i;

    for (i = 0; i < JOIN_AVENUE_SHOP_KIND_COUNT; i++) {
        rankReached = FALSE;
        unlock = &sUnlocks[i];
        blocked = FALSE;
        available = FALSE;
        if (rank >= JoinAvenueBinary_Get(ranks, JoinAvenueSystem_FindUnlockRow(ranks, unlock->id), 0)) {
            rankReached = TRUE;
        }
        if (JoinAvenue_GetParam(info, unlock->unlockedParam, NULL) != 0) {
            blocked = FALSE;
            if (unlock->flag == 0) {
                blocked = TRUE;
            }
        }
        if (JoinAvenue_GetParam(info, unlock->pendingParam, NULL) != 0) {
            blocked = TRUE;
        }
        if (unlock->check(sys, gameData)) {
            available = TRUE;
        }
        if (rankReached && available && !blocked) {
            return sUnlocks[i].id;
        }
    }
    return 0;
}

// The rank of a person among the occupants for a record, or 8 if the person has none
static u32 JoinAvenueSystem_GetRecordRank(JoinAvenueOccupants *occupants, JoinAvenuePerson *person, u32 page) {
    JoinAvenueRankSelf entries[JOIN_AVENUE_PERSON_COUNT];
    s32 count;
    u32 position;
    u32 result;
    s32 i;
    s32 j;

    count = 0;
    result = 0;
    position = 0;
    for (i = 0; i < JOIN_AVENUE_PERSON_COUNT; i++) {
        entries[i].index = -1;
        entries[i].value = -1;
        entries[i].isSelf = FALSE;
    }

    for (i = 0; i < JOIN_AVENUE_PERSON_COUNT; i++) {
        JoinAvenuePerson *other = JoinAvenueOccupants_GetPerson(occupants, i);

        if (!JoinAvenuePerson_IsEmpty(other)) {
            if ((JoinAvenuePerson_HasExtraData(other, 1) && page < 4) ||
                (JoinAvenuePerson_HasExtraData(other, 2) && page >= 4 && page < 8) ||
                (JoinAvenuePerson_HasExtraData(other, 0) && page == JOIN_AVENUE_RECORD_MEDALS)) {
                JoinAvenueRankSelf *entry = &entries[count];

                entry->index = i;
                if (page == JOIN_AVENUE_RECORD_MEDALS) {
                    entry->value = joinAveTextHandler(other, JOIN_AVENUE_PARAM_MEDAL_COUNT, NULL);
                } else {
                    entry->value = joinAveTextHandler(other, JOIN_AVENUE_PARAM_RECORD1 + page, NULL);
                }
                if (person == other) {
                    entry->isSelf = TRUE;
                }
                count++;
            }
        }
    }

    for (i = 0; i < count - 1; i++) {
        for (j = count - 1; j > i; j--) {
            s32 prev = j - 1;

            if (entries[prev].value < entries[j].value) {
                u32 value = entries[prev].value;
                u32 index = entries[prev].index;
#ifdef BUGFIX
                BOOL isSelf = entries[prev].isSelf;

                entries[prev] = entries[j];
                entries[j].value = value;
                entries[j].index = index;
                entries[j].isSelf = isSelf;
#else
                // BUG: only the value and the index are put back, so the person asked about loses isSelf when
                // moved down and the function returns 8. Its callers only test for 0, which it isn't then anyway
                entries[prev] = entries[j];
                entries[j].value = value;
                entries[j].index = index;
#endif
            }
        }
    }

    for (i = 0; i < count; i++) {
        BOOL shared;

        if (entries[i].isSelf) {
            if (entries[i].value == 0) {
                result = 8;
                return result;
            }
            return result;
        }

        shared = TRUE;
        if (i + 1 < count && entries[i].value == entries[i + 1].value) {
            shared = FALSE;
        }
        position++;
        if (shared) {
            result = position;
        }
    }
    return 8;
}

// The column of the texts for a person's trainer type
u32 JoinAvenueSystem_GetTrainerTypeText(JoinAvenueBinary *texts, JoinAvenuePersonData *data, u32 column) {
    u32 trainerType = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL);
    u32 row;

    for (row = 0; row < JoinAvenueBinary_GetRowCount(texts); row++) {
        if (trainerType == JoinAvenueBinary_Get(texts, row, 2)) {
            return JoinAvenueBinary_Get(texts, row, column);
        }
    }
    return 0;
}

// Hides the people and NPCs who would share the screen with the player's; mode 2 only hides those that are behind
// the camera
void JoinAvenueSystem_HideOverlappingActors(JoinAvenuePeople *people, JoinAvenueNPC *npc, Field *field,
                                            JoinAvenueFieldPerson *person, u32 mode) {
    FieldPlayer *player = Field_GetPlayer(field);
    FieldCamera *camera = Field_GetCameraSystem(field);
    BOOL cameraOnly = FALSE;
    u32 i;

    if (mode == JOIN_AVENUE_HIDE_CAMERA_FILTERED) {
        cameraOnly = TRUE;
        mode = JOIN_AVENUE_HIDE_PEOPLE;
    }

    for (i = 0; i < JoinAvenuePeople_GetCount(people); i++) {
        JoinAvenueFieldPerson *other = JoinAvenuePeople_GetByIndex(people, i);

        if (other != NULL) {
            u32 type = JoinAvenuePerson_GetAttribute(other, JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE);
            const u32 *hidden = sHiddenTypes[mode];
            s32 j;

            for (j = 0; j < 4 && hidden[j] != JOIN_AVENUE_PERSON_TYPE_COUNT; j++) {
                if (other != person && type == hidden[j]) {
                    BOOL hide = TRUE;

                    if (cameraOnly) {
                        if (JoinAvenueActor_IsBehindCamera(JoinAvenuePerson_GetActor(other), camera)) {
                            hide = FALSE;
                        }
                    }
                    if (hide) {
                        JoinAvenuePerson_ApplyVisibility(other, JOIN_AVENUE_VISIBILITY_HIDE);
                    }
                    break;
                }
            }
        }
    }

    if (cameraOnly) {
        FieldActor *actor = FieldPlayer_GetActor(player);

        if (!JoinAvenueActor_IsBehindCamera(actor, camera)) {
            SetActorHidden(actor, TRUE);
        }
    }

    if (cameraOnly) {
        for (i = 0; i < JoinAvenueNPC_GetCount(npc); i++) {
            FieldActor *actor = JoinAvenueNPC_GetActor(npc, i);

            if (actor != NULL && !JoinAvenueActor_IsBehindCamera(actor, camera)) {
                SetActorHidden(actor, TRUE);
            }
        }
    } else {
        JoinAvenueNPC_SetVisible(npc, FALSE);
    }
}

// Whether an actor is behind the camera's eye
static BOOL JoinAvenueActor_IsBehindCamera(FieldActor *actor, FieldCamera *camera) {
    VecFx32 pos;
    VecFx32 eye;

    FieldCamera_CoordsGetEye(camera, &eye);
    CopyActorWPosition(actor, &pos);
    if (pos.z < eye.z - 128 * FX32_ONE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL JoinAvenueUnlock_Always(JoinAvenueSystem *sys, GameData *gameData) {
    return TRUE;
}

static BOOL JoinAvenueUnlock_FlagSet(JoinAvenueSystem *sys, GameData *gameData) {
    return EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_GAME_CLEARED);
}

static BOOL JoinAvenueUnlock_AllPeople(JoinAvenueSystem *sys, GameData *gameData) {
    return JoinAvenueOccupants_CountPeople(JoinAvenueSystem_GetOccupants(sys)) == JOIN_AVENUE_PERSON_COUNT;
}

JoinAvenueSystem *JoinAvenueSystem_Get(Field *field) {
    if (Field_CheckGimmickWorkPassword(field, 1)) {
        return JoinAvenueField_GetSystem(field);
    }
    return JoinAvenueField0_GetSystem(field);
}

JoinAvenueFieldPerson *JoinAvenueSystem_GetScriptPerson(FieldScriptEnv *env, JoinAvenuePeople *people) {
    return JoinAvenuePeople_FindByActor(people, ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env)));
}

// Makes the person of a kind of data of the avenue from another, or gives the data a new shop of its kind. Returns the
// index of the data made, or 0
u32 JoinAvenueSystem_MakeData(JoinAvenueSystem *sys, JoinAvenuePersonData *data, u32 kind) {
    JoinAvenueSlots *slots = JoinAvenueSystem_GetSlots(sys);
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenuePersonData *made = NULL;
    u32 row = JoinAvenueLayout_GetSlotRow((u16)kind);
    u32 dataKind = JoinAvenueData_GetType(data);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    u16 slot;

    if (dataKind == kind) {
        JoinAvenuePerson *person = JoinAvenueData_GetPerson(data);
        u16 oldShopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(person), 0);
        const u16 *shop = JoinAvenueShopData_GetShop(shopData, oldShopId);
        u16 column2 = JoinAvenueShopData_GetShopParam(shop, 2);
        u16 column1 = JoinAvenueShopData_GetShopParam(shop, 1);
        u16 shopId = joinAveTextHandler(person, JOIN_AVENUE_PARAM_SHOP_ID, NULL);
        u16 trainerId = joinAveTextHandler(person, JOIN_AVENUE_PARAM_TRAINER_ID, NULL);
        u16 version = joinAveTextHandler(person, JOIN_AVENUE_PARAM_VERSION, NULL);
        u16 keepShopLevel = joinAveTextHandler(person, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, NULL);
        u16 newShop;
        u32 status;

        newShop = JoinAvenue_ChooseShop(shopId, trainerId, version, keepShopLevel, info, shopData);
        newShop = JoinAvenueShopData_FindShop(
            shopData, JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shopData, newShop), 0), column2,
            column1);
        JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_SHOP_ID, newShop);
        slot = joinAveTextHandler(person, JOIN_AVENUE_PARAM_SLOT, NULL);
        status = joinAveTextHandler(person, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, NULL);
        JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, 1);
        JoinAvenuePerson_InitFromPerson(person, person, shopData, slot, row);
        JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, status);
        return JoinAvenueData_GetIndex(data);
    }

    if (JoinAvenueSystem_GetEmptyData(sys, JoinAvenueData_GetMakeKind(kind), row, &slot, &made)) {
        switch (sMakeKinds[kind][dataKind]) {
        case JOIN_AVENUE_MAKE_PERSON_FROM_PERSON:
            JoinAvenuePerson_InitFromPerson(JoinAvenueData_GetPerson(made), JoinAvenueData_GetPerson(data), shopData,
                                            slot, row);
            break;
        case JOIN_AVENUE_MAKE_PERSON_FROM_ENTRY:
            JoinAvenuePerson_InitFromEntry(JoinAvenueData_GetPerson(made), JoinAvenueData_GetPerson(data), shopData,
                                           slot, row);
            break;
        case JOIN_AVENUE_MAKE_RECORD_FROM_PERSON: {
            JoinAvenueRecord *record = JoinAvenueData_GetPerson(made);
            u16 shopKind = JoinAvenueData_GetIndex(made);

            JoinAvenueRecord_InitFromPerson(record, JoinAvenueData_GetPerson(data), slot, (u16)row, shopKind);
            break;
        }
        case JOIN_AVENUE_MAKE_RECORD_FROM_ENTRY: {
            JoinAvenueRecord *record = JoinAvenueData_GetPerson(made);
            u16 shopKind = JoinAvenueData_GetIndex(made);

            JoinAvenueRecord_InitFromEntry(record, JoinAvenueData_GetPerson(data), slot, (u16)row, shopKind);
            break;
        }
        default:
            return 0;
        }

        JoinAvenueSlots_Fill(slots);
        return JoinAvenueData_GetIndex(made);
    }
    return 0;
}

// The first empty data of the kind, and the slot it would be placed in; both are returned when given
static BOOL JoinAvenueSystem_GetEmptyData(JoinAvenueSystem *sys, u32 kind, u32 row, u16 *slot,
                                          JoinAvenuePersonData **data) {
    JoinAvenueSlots *slots = JoinAvenueSystem_GetSlots(sys);
    JoinAvenuePersonData **datas = JoinAvenueSystem_GetDatas(sys);
    u16 emptySlot = JoinAvenueSlots_FindEmpty(slots, row);
    JoinAvenuePersonData *empty = JoinAvenueDatas_FindEmpty(datas, kind);

    if (emptySlot == JOIN_AVENUE_SLOT_NONE) {
        return FALSE;
    }
    if (empty == NULL) {
        return FALSE;
    }
    if (slot != NULL) {
        *slot = emptySlot;
    }
    if (data != NULL) {
        *data = empty;
    }
    return TRUE;
}

// The text of a shop for a person, with the person's name in it
StringBuf *JoinAvenueSystem_FormatShopText(JoinAvenueShopData *shops, JoinAvenuePersonData *data, u16 shopId,
                                           HeapID heapId) {
    const u16 *shop = JoinAvenueShopData_GetShop(shops, shopId);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(HEAPID_TAIL(heapId));
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE,
                                                         SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(heapId));
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(messageData, JoinAvenueShopData_GetShopParam(shop, 4));
    StringBuf *nameBuf = GFL_StringBufCreate(8, HEAPID_TAIL(heapId));
    StringBuf *dest = GFL_StringBufCreate(64, heapId);
    u32 gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);
    u16 name[8];

    JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_NAME, name);
    GFL_StringBufLoadString(nameBuf, name);
    GFL_WordSetSetStringBuffer(wordSet, 0, nameBuf, gender, 1, 2);
    GFL_WordSetFormatStringBuffer(wordSet, dest, src);
    GFL_StringBufFree(nameBuf);
    GFL_StringBufFree(src);
    GFL_MessageDataFree(messageData);
    GFL_WordSetSystemFree(wordSet);
    return dest;
}

// Fills an entry from a row of the texts
static void JoinAvenueEntry_Fill(JoinAvenueEntry *entry, u16 shopKind, JoinAvenueBinary *table, u16 row,
                                 HeapID heapId) {
    u32 nameMessage;
    u32 greetingMessage;
    u32 message1;
    u32 message2;
    u32 gender;
    u32 trainerType;
    u32 trainerId;
    u32 shopId;
    u32 visitType;
    MessageData *messageData;
    StringBuf *buf;
    RTCDate date;

    JoinAvenueEntry_Clear(entry);
    nameMessage = JoinAvenueBinary_Get(table, row, 1);
    greetingMessage = JoinAvenueBinary_Get(table, row, 7);
    message1 = JoinAvenueBinary_Get(table, row, 8);
    message2 = JoinAvenueBinary_Get(table, row, 9);
    gender = JoinAvenueBinary_Get(table, row, 3);
    trainerType = JoinAvenueBinary_Get(table, row, 2);
    trainerId = JoinAvenueBinary_Get(table, row, 4);
    shopId = JoinAvenueBinary_Get(table, row, 5);
    visitType = JoinAvenueBinary_Get(table, row, 6);

    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP,
                                            HEAPID_TAIL(heapId));
    buf = GFL_MessageDataLoadStringBufferNew(messageData, nameMessage);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_NAME, (u32)GFL_StringBufGetStringPtr(buf));
    GFL_StringBufFree(buf);
    buf = GFL_MessageDataLoadStringBufferNew(messageData, greetingMessage);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_GREETING, (u32)GFL_StringBufGetStringPtr(buf));
    GFL_StringBufFree(buf);
    buf = GFL_MessageDataLoadStringBufferNew(messageData, message1);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_MESSAGE1, (u32)GFL_StringBufGetStringPtr(buf));
    GFL_StringBufFree(buf);
    buf = GFL_MessageDataLoadStringBufferNew(messageData, message2);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_MESSAGE2, (u32)GFL_StringBufGetStringPtr(buf));
    GFL_StringBufFree(buf);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_GENDER, gender);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_TRAINER_TYPE, trainerType);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_TRAINER_ID, trainerId);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_SHOP_ID, shopId);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_VISIT_TYPE, visitType);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_SHOP_KIND, shopKind);
    GFL_MessageDataFree(messageData);

    RTC_GetCachedDate(&date);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_YEAR, date.year);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_MONTH, date.month);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_DAY, date.day);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_SEED, GFL_RandomLC(0));
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_VERSION, GAME_VERSION);
    JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_LANGUAGE, 2);
}

// Makes an entry of a kind of shop, for the kind's row of the texts that the avenue's rank picks
void JoinAvenueSystem_MakeShopEntry(JoinAvenueSystem *sys, GameData *gameData, JoinAvenueEntry *entry, u32 shopKind,
                                    u32 salt, HeapID heapId) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    JoinAvenueBinary *texts = JoinAvenueSystem_GetTexts(sys);
    u32 pick;
    u32 selected;
    u32 type;
    u32 count;
    u32 i;

    JoinAvenueOccupants_GetPlayerPerson(occupants);
    selected = 0xff;
    type = 0xff;
    for (i = 0; i < 2; i++) {
        if (shopKind == sShopKindTexts[i].key) {
            type = sShopKindTexts[i].value;
            break;
        }
    }

    count = 0;
    for (i = 0; i < JoinAvenueBinary_GetRowCount(texts); i++) {
        if (type == JoinAvenueBinary_Get(texts, i, 0)) {
            count++;
        }
    }

    pick = JoinAvenueInfo_Random(info, salt + 22, count);
    count = 0;
    for (i = 0; i < JoinAvenueBinary_GetRowCount(texts); i++) {
        if (type == JoinAvenueBinary_Get(texts, i, 0)) {
            if (count == pick) {
                selected = i;
                break;
            }
            count++;
        }
    }

    JoinAvenueEntry_Setup(sys, gameData, entry, shopKind, selected, heapId);
}

static void JoinAvenueEntry_Setup(JoinAvenueSystem *sys, GameData *gameData, JoinAvenueEntry *entry, u32 shopKind,
                                  u16 row, HeapID heapId) {
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    JoinAvenueBinary *texts = JoinAvenueSystem_GetTexts(sys);
    JoinAvenuePerson *player = JoinAvenueOccupants_GetPlayerPerson(occupants);
    u16 message[64];

    JoinAvenueEntry_Fill(entry, shopKind, texts, row, heapId);
    if (shopKind == 4) {
        JoinAvenueEntry_SetParam(
            entry, JOIN_AVENUE_PARAM_GREETING,
            (u32)TrainerGameInfo_GetGreeting(getTrainerGameInfoAddress(GameData_GetSaveControl(gameData))));
        joinAveTextHandler(player, JOIN_AVENUE_PARAM_MESSAGE1, message);
        JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_MESSAGE1, (u32)message);
        joinAveTextHandler(player, JOIN_AVENUE_PARAM_MESSAGE2, message);
        JoinAvenueEntry_SetParam(entry, JOIN_AVENUE_PARAM_MESSAGE2, (u32)message);
    }
}

static void JoinAvenueRecord_Setup(JoinAvenueSystem *sys, JoinAvenueRecord *record, u16 shopKind, u32 type, u16 slot,
                                   HeapID heapId) {
    JoinAvenueBinary *texts = JoinAvenueSystem_GetTexts(sys);
    u32 row;
    JoinAvenueEntry *entry;

    for (row = 0; row < JoinAvenueBinary_GetRowCount(texts); row++) {
        if (type == JoinAvenueBinary_Get(texts, row, 0)) {
            break;
        }
    }

    entry = JoinAvenueEntry_Create(HEAPID_TAIL(heapId));
    JoinAvenueEntry_Fill(entry, 0, texts, row, heapId);
    JoinAvenueRecord_InitFromEntry(record, entry, slot, 2, shopKind);
    JoinAvenueEntry_Free(entry);
}

static void JoinAvenueEntry_SetupFromType(JoinAvenueSystem *sys, JoinAvenueEntry *entry, u16 shopKind, u32 type,
                                          HeapID heapId) {
    JoinAvenueBinary *texts = JoinAvenueSystem_GetTexts(sys);
    u32 row;

    for (row = 0; row < JoinAvenueBinary_GetRowCount(texts); row++) {
        if (type == JoinAvenueBinary_Get(texts, row, 0)) {
            break;
        }
    }

    JoinAvenueEntry_Fill(entry, shopKind, texts, row, heapId);
}

// Adds an entry (a2 1) or a record (a2 3) of a kind of shop to the avenue
void JoinAvenueSystem_AddEntryOrRecord(JoinAvenueSystem *sys, PlayerInfo *playerInfo, u32 mode, u32 shopKind,
                                       HeapID heapId) {
    JoinAvenueSlots *slots = JoinAvenueSystem_GetSlots(sys);
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    JoinAvenueEntryList *entries = JoinAvenueSystem_GetEntries(sys);

    JoinAvenueSystem_GetTexts(sys);
    switch (mode) {
    case JOIN_AVENUE_PERSON_ENTRY: {
        u16 type = 0xff;
        JoinAvenueEntry *entry;
        u32 i;

        for (i = 0; i < 3; i++) {
            if (shopKind == sEntryTypes[i].key) {
                type = sEntryTypes[i].value;
            }
        }
        entry = JoinAvenueEntry_Create(HEAPID_TAIL(heapId));
        JoinAvenueEntry_SetupFromType(sys, entry, type, shopKind, heapId);
        if (shopKind == 0) {
            JoinAvenueEntry_SetParam(
                entry, JOIN_AVENUE_PARAM_SHOP_ID,
                JoinAvenuePerson_GetShopId(JoinAvenueOccupants_GetPlayerPerson(occupants), playerInfo));
        }
        JoinAvenueEntryList_Add(entries, entry);
        JoinAvenueEntry_Free(entry);
        break;
    }
    case JOIN_AVENUE_PERSON_RECORD: {
        u16 type = 0xff;
        JoinAvenueRecord *record;
        u32 i;

        for (i = 0; i < 4; i++) {
            if (shopKind == sRecordTypes[i].key) {
                type = sRecordTypes[i].value;
            }
        }
        record = JoinAvenueRecord_Create(HEAPID_TAIL(heapId));
        JoinAvenueRecord_Setup(sys, record, type, shopKind, JoinAvenueSlots_FindEmpty(slots, 2), heapId);
        MI_CpuCopy8(record, JoinAvenueOccupants_GetEmptyRecord(occupants), sizeof(JoinAvenueRecord));
        JoinAvenueSlots_Fill(slots);
        JoinAvenueRecord_Free(record);
        break;
    }
    }
}

// Picks a person from the table, to let in
void JoinAvenueSystem_ChooseVisitGroup(JoinAvenueSystem *sys, JoinAvenuePersonData *occupant,
                                       JoinAvenuePersonData *data) {
    JoinAvenueWork *work;
    u32 selected;
    u32 roll;
    u32 total;
    u32 i;
    JoinAvenueBinary *table;
    u16 index;

    JoinAvenueSystem_GetInfo(sys);
    work = JoinAvenueSystem_GetWork(sys);
    selected = 0xffff;
    roll = JoinAvenueData_RollPair(occupant, data, 25, 100);
    total = 0;
    table = JoinAvenueBinary_Load(12, 8, HEAPID_GAME_EVENT);
    for (i = 0; i < JoinAvenueBinary_GetRowCount(table); i++) {
        total += JoinAvenueBinary_Get(table, i, 0);
        if (roll < total) {
            selected = i;
            break;
        }
    }
    if (selected > JoinAvenueBinary_GetRowCount(table)) {
        selected = 0;
    }
    JoinAvenueBinary_Free(table);
    JoinAvenueSystem_ResetWork(sys, selected);
    index = JoinAvenueData_GetIndex(occupant);
    JoinAvenueWork_Set(work, index + JOIN_AVENUE_WORK_MET_FIRST, 1);
}

static void JoinAvenueSystem_ResetWork(JoinAvenueSystem *sys, u32 value) {
    JoinAvenueWork *work;
    s32 i;

    JoinAvenueSystem_GetInfo(sys);
    work = JoinAvenueSystem_GetWork(sys);
    JoinAvenueWork_Set(work, JOIN_AVENUE_WORK_GROUP, value);
    JoinAvenueWork_Set(work, JOIN_AVENUE_WORK_VISITS, 0);
    for (i = JOIN_AVENUE_WORK_MET_FIRST; i <= JOIN_AVENUE_WORK_MET_LAST; i++) {
        JoinAvenueWork_Set(work, i, 0);
    }
}

// Picks which of the people not yet met has something to say, among the people near the one asked about and then the
// others
BOOL JoinAvenueSystem_PickPersonToMeet(JoinAvenueSystem *sys, JoinAvenuePersonData *occupant,
                                       JoinAvenuePersonData *data, u32 *out) {
    JoinAvenueWork *work = JoinAvenueSystem_GetWork(sys);
    u16 index;
    s32 count;
    s32 i;
    u32 pick;

    JoinAvenueSystem_GetInfo(sys);
    index = JoinAvenueData_GetIndex(occupant);

    count = 0;
    for (i = 0; sPeopleRows[index].near[i] != -1; i++) {
        u8 id = sPeopleRows[index].near[i];

        if (JoinAvenueWork_Get(work, id + JOIN_AVENUE_WORK_MET_FIRST) == 0) {
            count++;
        }
    }
    if (count > 0) {
        u32 near;

        pick = JoinAvenueData_RollPair(occupant, data, 23, count);
        near = 0;

        for (i = 0; sPeopleRows[index].near[i] != -1; i++) {
            u8 id = sPeopleRows[index].near[i];

            if (JoinAvenueWork_Get(work, id + JOIN_AVENUE_WORK_MET_FIRST) == 0) {
                if (near == pick) {
                    *out = id;
                    return TRUE;
                }
                near++;
            }
        }
    }

    count = 0;
    for (i = 0; sPeopleRows[index].far[i] != -1; i++) {
        u8 id = sPeopleRows[index].far[i];

        if (JoinAvenueWork_Get(work, id + JOIN_AVENUE_WORK_MET_FIRST) == 0) {
            count++;
        }
    }
    if (count > 0) {
        u32 near;

        pick = JoinAvenueData_RollPair(occupant, data, 24, count);
        near = 0;

        for (i = 0; sPeopleRows[index].far[i] != -1; i++) {
            u8 id = sPeopleRows[index].far[i];

            if (JoinAvenueWork_Get(work, id + JOIN_AVENUE_WORK_MET_FIRST) == 0) {
                if (near == pick) {
                    *out = id;
                    return TRUE;
                }
                near++;
            }
        }
    }
    return FALSE;
}

// The points that a visit of a person brings: those of their trainer type and shop kind for the day of the week
u32 JoinAvenueSystem_GetVisitPoints(JoinAvenueSystem *sys, JoinAvenuePersonData *data) {
    JoinAvenueShopData *shopData = JoinAvenueSystem_GetShopData(sys);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    u32 base;
    RTCDate date;
    u16 shopId;
    u32 shopKind;
    u8 trainerType;
    JoinAvenueBinary *table;
    u32 typePoints;
    u32 shopPoints;

    JoinAvenueSystem_GetWork(sys);
    base = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_SEASON, NULL);
    RTC_GetCachedDate(&date);
    shopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(data)), 0);
    shopKind = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shopData, shopId), 0);
    trainerType = UnionView_FindTrainerType((u8)JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL));
    if (trainerType >= 8) {
        trainerType -= 8;
    }

    table = JoinAvenueBinary_Load(10, 7, HEAPID_GAME_EVENT);
    typePoints = JoinAvenueBinary_Get(table, trainerType, date.week);
    JoinAvenueBinary_Free(table);
    table = JoinAvenueBinary_Load(11, 7, HEAPID_GAME_EVENT);
    shopPoints = JoinAvenueBinary_Get(table, base + shopKind * 4, date.week);
    JoinAvenueBinary_Free(table);
    return typePoints + shopPoints;
}

// The points of a visit, plus those of the avenue's popularity, from 0 to 100
u32 JoinAvenueSystem_GetVisitScore(JoinAvenueSystem *sys, JoinAvenuePersonData *data) {
    JoinAvenueWork *work = JoinAvenueSystem_GetWork(sys);
    s16 visit = JoinAvenueSystem_GetVisitPoints(sys, data);
    u32 day = JoinAvenueWork_Get(work, JOIN_AVENUE_WORK_VISITS);
    u32 group = JoinAvenueWork_Get(work, JOIN_AVENUE_WORK_GROUP);
    JoinAvenueBinary *table = JoinAvenueBinary_Load(12, 8, HEAPID_GAME_EVENT);
    s16 bonus = JoinAvenueBinary_Get(table, group, day + 1);
    s32 points;

    JoinAvenueBinary_Free(table);
    points = visit + bonus;
    if (points > 100) {
        return 100;
    }
    if (points < 0) {
        return 0;
    }
    return points;
}

void JoinAvenueSystem_MarkMet(JoinAvenueSystem *sys, JoinAvenuePersonData *occupant, u32 index) {
    JoinAvenueWork *work = JoinAvenueSystem_GetWork(sys);

    JoinAvenueWork_Set(work, index + JOIN_AVENUE_WORK_MET_FIRST, 1);
    JoinAvenueWork_Set(work, JOIN_AVENUE_WORK_VISITS, JoinAvenueWork_Get(work, JOIN_AVENUE_WORK_VISITS) + 1);
}

BOOL JoinAvenueSystem_HasShopKind(JoinAvenueSystem *sys, GameData *gameData, u32 shopKind) {
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    s32 trainerIdMod;
    u32 rank;
    u32 i;

    if (shopKind == 5) {
        return JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_6, NULL);
    }

    trainerIdMod = getTrainerID(GetGameDataPlayerInfo(gameData)) % 7;
    rank = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, NULL);
    if (rank >= 13) {
        return 1;
    }
    for (i = 0; i <= rank; i++) {
        if (shopKind == sShopUnlockOrderByTrainerId[trainerIdMod][sShopUnlockIndexByRank[i]]) {
            return 1;
        }
    }
    return 0;
}

// Whether all eight of the avenue's people are there
BOOL JoinAvenueSystem_IsFull(JoinAvenueSystem *sys) {
    return JoinAvenueOccupants_CountPeople(JoinAvenueSystem_GetOccupants(sys)) == JOIN_AVENUE_PERSON_COUNT;
}
