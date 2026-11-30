#ifndef POKEBW2_FIELD_JOIN_AVENUE_JOIN_AVENUE_H
#define POKEBW2_FIELD_JOIN_AVENUE_JOIN_AVENUE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/join_avenue/join_avenue_data.h"

// The two hidden-type rows, or the people row with the camera predicate
enum {
    JOIN_AVENUE_HIDE_WALKERS = 0,
    JOIN_AVENUE_HIDE_PEOPLE = 1,
    JOIN_AVENUE_HIDE_CAMERA_FILTERED = 2,
};

// The local action a walker performs while paused at a shop
#define JOIN_AVENUE_SHOP_ACTION_COMMAND 0xbe

// The results of adding shop experience
enum {
    JOIN_AVENUE_EXPERIENCE_NONE = 0,
    JOIN_AVENUE_EXPERIENCE_LEVEL = 1,
    JOIN_AVENUE_EXPERIENCE_LAYOUT = 2,
    JOIN_AVENUE_EXPERIENCE_COUNT = 3,
};

// The results of adding avenue popularity
enum {
    JOIN_AVENUE_POPULARITY_NONE = 0,
    JOIN_AVENUE_POPULARITY_RANK = 1,
    JOIN_AVENUE_POPULARITY_MAX = 2,
    JOIN_AVENUE_POPULARITY_UNLOCK = 3,
    JOIN_AVENUE_POPULARITY_RANK_TEXT = 4,
    JOIN_AVENUE_POPULARITY_UNLOCK_TEXT = 5,
};

// The ranking pages, in the order of global_10685 messages2173 through2181
enum {
    JOIN_AVENUE_RECORD_LINK_TRADES = 0,
    JOIN_AVENUE_RECORD_NICKNAMES = 1,
    JOIN_AVENUE_RECORD_AVENUE_CUSTOMERS = 2,
    JOIN_AVENUE_RECORD_SHOPPING_MONEY = 3,
    JOIN_AVENUE_RECORD_PASSERSBY = 4,
    JOIN_AVENUE_RECORD_LINK_BATTLES = 5,
    JOIN_AVENUE_RECORD_POKEMON_CAUGHT = 6,
    JOIN_AVENUE_RECORD_EGGS_HATCHED = 7,
    JOIN_AVENUE_RECORD_MEDALS = 8,
};

// The person already selected by the field script
#define JOIN_AVENUE_WORD_CURRENT_PERSON 0xfe

// A script word that does not need a person
#define JOIN_AVENUE_WORD_NO_PERSON 0xff

// The words and numbers formatted by JoinAvenueSystem_SetScriptWord
enum {
    JOIN_AVENUE_WORD_PERSON_NAME = 0,
    JOIN_AVENUE_WORD_SHOP_NAME = 1,
    JOIN_AVENUE_WORD_SHOP_KIND = 2,
    JOIN_AVENUE_WORD_GREETING = 3,
    JOIN_AVENUE_WORD_AVENUE_TITLE = 4,
    JOIN_AVENUE_WORD_ARRIVAL_METHOD = 5,
    JOIN_AVENUE_WORD_MESSAGE1 = 6,
    JOIN_AVENUE_WORD_SHOP_KIND_DESCRIPTION = 7,
    JOIN_AVENUE_WORD_AVENUE_NAME = 8,
    JOIN_AVENUE_WORD_SHOP_EXPERIENCE_REMAINING = 9,
    JOIN_AVENUE_WORD_SHOP_LEVEL = 10,
    JOIN_AVENUE_WORD_AVENUE_RANK = 11,
    JOIN_AVENUE_WORD_AVENUE_RANK_TITLE = 12,
    JOIN_AVENUE_WORD_POPULARITY_REMAINING = 13,
    JOIN_AVENUE_WORD_DESIRED_SHOP_NAME = 14,
    JOIN_AVENUE_WORD_DESIRED_SHOP_KIND = 15,
    JOIN_AVENUE_WORD_PLAYER_SHOP_KIND = 16,
    JOIN_AVENUE_WORD_PROMOTION_DAYS = 17,
    JOIN_AVENUE_WORD_MESSAGE2 = 18,
    JOIN_AVENUE_WORD_PLAYER_MESSAGE1 = 19,
    JOIN_AVENUE_WORD_PLAYER_MESSAGE2 = 20,
    JOIN_AVENUE_WORD_YEAR = 21,
    JOIN_AVENUE_WORD_MONTH = 22,
    JOIN_AVENUE_WORD_DAY = 23,
};

// The values of JoinAvenueSystem_GetScriptValue, by their text or the data each formats
enum {
    JOIN_AVENUE_QUERY_RECENT_ACTIVITY_0 = 0,
    JOIN_AVENUE_QUERY_RECENT_ACTIVITY_1 = 1,
    JOIN_AVENUE_QUERY_RECENT_ACTIVITY_2 = 2,
    JOIN_AVENUE_QUERY_RECENT_ACTIVITY_3 = 3,
    JOIN_AVENUE_QUERY_VISIT_REQUEST = 4,
    JOIN_AVENUE_QUERY_DESIRED_SHOP = 5,
    JOIN_AVENUE_QUERY_SHOP_DESCRIPTION = 6,
    JOIN_AVENUE_QUERY_SHOW_MEDAL = 8,
    JOIN_AVENUE_QUERY_NO_MEDAL = 9,
    JOIN_AVENUE_QUERY_MORE_TO_SAY = 10,
    JOIN_AVENUE_QUERY_NO_RECENT_ACTIVITY = 11,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_0 = 12,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_1 = 13,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_2 = 14,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_3 = 15,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_4 = 16,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_5 = 17,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_6 = 18,
    JOIN_AVENUE_QUERY_OCCUPANT_WELCOME_7 = 19,
    JOIN_AVENUE_QUERY_ARRIVAL_GREETING = 50,
    JOIN_AVENUE_QUERY_ORIGIN = 51,
    JOIN_AVENUE_QUERY_RECRUIT_ACCEPTED = 52,
    JOIN_AVENUE_QUERY_RECRUIT_THANKS = 53,
    JOIN_AVENUE_QUERY_RECRUIT_RANK_TOO_LOW = 54,
    JOIN_AVENUE_QUERY_RECRUIT_REFUSED = 55,
    JOIN_AVENUE_QUERY_DEPARTURE = 56,
    JOIN_AVENUE_QUERY_SOUVENIR = 57,
    JOIN_AVENUE_QUERY_MESSAGE1 = 58,
    JOIN_AVENUE_QUERY_THANKS = 59,
    JOIN_AVENUE_QUERY_PERSON_NAME = 60,
    JOIN_AVENUE_QUERY_RECOMMEND_THANKS = 62,
    JOIN_AVENUE_QUERY_CALL_PLAYER = 80,
    JOIN_AVENUE_QUERY_CALL_PERSON = 81,
    JOIN_AVENUE_QUERY_CHANGE_SHOP_PROMPT = 82,
    JOIN_AVENUE_QUERY_CHANGE_SHOP_CONFIRM = 83,
    JOIN_AVENUE_QUERY_CHANGE_SHOP_ACCEPTED = 84,
    JOIN_AVENUE_QUERY_KEEP_SHOP = 85,
    JOIN_AVENUE_QUERY_SHOP_RANK = 86,
    JOIN_AVENUE_QUERY_PROMOTION = 87,
    JOIN_AVENUE_QUERY_RECORD_RANK = 88,
    JOIN_AVENUE_QUERY_RECOMMEND_SHOP = 89,
    JOIN_AVENUE_QUERY_RECOMMEND_VISIT = 90,
    JOIN_AVENUE_QUERY_RECOMMEND_MESSAGE = 91,
    JOIN_AVENUE_QUERY_RECOMMEND_NEXT_TIME = 92,
    JOIN_AVENUE_QUERY_BIG_SMILE = 93,
    JOIN_AVENUE_QUERY_SMILE = 94,
    JOIN_AVENUE_QUERY_GRIN = 95,
    JOIN_AVENUE_QUERY_MOTIVATION = 96,
    JOIN_AVENUE_QUERY_ASSISTANT_GREETING = 100,
    JOIN_AVENUE_QUERY_ASSISTANT_ACKNOWLEDGE = 101,
    JOIN_AVENUE_QUERY_AVENUE_RANK = 102,
    JOIN_AVENUE_QUERY_CHANGE_ASSISTANT_ROLE = 103,
    JOIN_AVENUE_QUERY_REORDER_SHOPS = 104,
    JOIN_AVENUE_QUERY_CEILING_COLOR_CHANGED = 105,
    JOIN_AVENUE_QUERY_CHOOSE_CEILING_COLOR = 106,
    JOIN_AVENUE_QUERY_CHOOSE_RECORD_PAGE = 107,
    JOIN_AVENUE_QUERY_AVENUE_PROMOTION = 108,
    JOIN_AVENUE_QUERY_AVENUE_BUSY = 112,
    JOIN_AVENUE_QUERY_CHANGE_TITLE = 113,
    JOIN_AVENUE_QUERY_CHANGE_NAME = 114,
    JOIN_AVENUE_QUERY_CHANGE_GREETING = 115,
    JOIN_AVENUE_QUERY_CANNOT_REORDER_SHOPS = 116,
    JOIN_AVENUE_QUERY_FAN_GREETING = 120,
    JOIN_AVENUE_QUERY_NEW_AVENUE_SHOPKEEPER = 125,
    JOIN_AVENUE_QUERY_NEW_AVENUE_CUSTOMER = 130,
    JOIN_AVENUE_QUERY_RAFFLE_PRIZE = 140,
    JOIN_AVENUE_QUERY_RAFFLE_LOST = 141,
    JOIN_AVENUE_QUERY_RAFFLE_ALREADY_PLAYED = 142,
    JOIN_AVENUE_QUERY_RAFFLE_DRAW = 143,
    JOIN_AVENUE_QUERY_RAFFLE_CONGRATULATIONS = 144,
    JOIN_AVENUE_QUERY_RAFFLE_RUNNING = 145,
    JOIN_AVENUE_QUERY_GROOM_DONE = 150,
    JOIN_AVENUE_QUERY_GROOM_SELECT = 151,
    JOIN_AVENUE_QUERY_MEAL_DONE = 152,
    JOIN_AVENUE_QUERY_MEAL_SELECT = 153,
    JOIN_AVENUE_QUERY_TRAINING_DONE = 154,
    JOIN_AVENUE_QUERY_TRAINING_SELECT = 155,
    JOIN_AVENUE_QUERY_EGG_READY = 156,
    JOIN_AVENUE_QUERY_EGG_SELECT = 157,
    JOIN_AVENUE_QUERY_EGG_ANY_SECOND = 158,
    JOIN_AVENUE_QUERY_EGG_SOON = 159,
    JOIN_AVENUE_QUERY_EGG_CLOSE = 160,
    JOIN_AVENUE_QUERY_EGG_NOT_CLOSE = 161,
    JOIN_AVENUE_QUERY_EGG_LONG_TIME = 162,
    JOIN_AVENUE_QUERY_PAYMENT = 163,
    JOIN_AVENUE_QUERY_CANNOT_SELECT_EGG = 164,
    JOIN_AVENUE_QUERY_NOT_AN_EGG = 165,
    JOIN_AVENUE_QUERY_ALREADY_STRONG = 166,
    JOIN_AVENUE_QUERY_ALREADY_FRIENDLY = 167,
    JOIN_AVENUE_QUERY_ALREADY_FRIENDLY_ALT = 168,
    JOIN_AVENUE_QUERY_MAXIMUM_LEVEL = 169,
    JOIN_AVENUE_QUERY_CELEBRITY_GREETING = 170,
    // Queries 171 to 175 read columns of the visitors table that are empty in every row; no script asks them
    JOIN_AVENUE_QUERY_TRAINER_TEXT_17 = 171,
    JOIN_AVENUE_QUERY_TRAINER_TEXT_18 = 172,
    JOIN_AVENUE_QUERY_TRAINER_TEXT_19 = 173,
    JOIN_AVENUE_QUERY_TRAINER_TEXT_20 = 174,
    JOIN_AVENUE_QUERY_TRAINER_TEXT_21 = 175,
    JOIN_AVENUE_QUERY_UNWELL = 176,
};

// No available slot in a row
#define JOIN_AVENUE_SLOT_NONE 0xffff

// Temporary visibility changes, or restoration of the saved visibility
enum {
    JOIN_AVENUE_VISIBILITY_SHOW = 0,
    JOIN_AVENUE_VISIBILITY_HIDE = 1,
    JOIN_AVENUE_VISIBILITY_RESTORE = 2,
};

// The attributes of JoinAvenuePerson_GetAttribute
enum {
    JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE = 0,
    JOIN_AVENUE_PERSON_ATTRIBUTE_FROM_SLOTS = 1,
};

// The four function tables of JoinAvenueFieldPerson and JoinAvenuePersonData
enum {
    JOIN_AVENUE_PERSON_OCCUPANT = 0,
    JOIN_AVENUE_PERSON_ENTRY = 1,
    JOIN_AVENUE_PERSON_VISITOR = 2,
    JOIN_AVENUE_PERSON_RECORD = 3,
    JOIN_AVENUE_PERSON_TYPE_COUNT = 4,
};

// The five data ranges of JoinAvenueDatas_Create
enum {
    JOIN_AVENUE_DATA_OCCUPANT = 0,
    JOIN_AVENUE_DATA_RECORD = 1,
    JOIN_AVENUE_DATA_LIST = 2,
    JOIN_AVENUE_DATA_LIST2 = 3,
    JOIN_AVENUE_DATA_ENTRY = 4,
};

// The Join Avenue's gimmick, overlay 137, whose files are resort_field.c, resort_people.c, resort_data_manager.c,
// resort_npc.c and resort_sys.c. Script plugin 8 (overlays 58 to 60) drives it. The objects are named after the file
// they come from: the system of resort_sys.c, and the people of resort_people.c, each with its data, which reads and
// writes its fields through a table of functions

typedef struct JoinAvenueSystem JoinAvenueSystem;
typedef struct JoinAvenuePeople JoinAvenuePeople;
typedef struct JoinAvenueFieldPerson JoinAvenueFieldPerson;
typedef struct JoinAvenuePersonData JoinAvenuePersonData;
typedef struct JoinAvenueNPC JoinAvenueNPC;
typedef struct JoinAvenueSlots JoinAvenueSlots;

// What the gimmick's system is created with
typedef struct {
    JoinAvenueOccupants *occupants;
    JoinAvenuePersonList *list;
    // A second list, or NULL
    JoinAvenuePersonList *list2;
    // The twelve entries of JoinAvenueEntryList_Get
    JoinAvenueEntryList *entries;
    JoinAvenueInfo *info;
} JoinAvenueSystemSetup;

// What the people are created with
typedef struct {
    MMSystem *mmSystem;
    JoinAvenueSlots *slots;
    JoinAvenuePersonData **datas;
    // The number of people
    u32 count;
    // The index of the avenue's zone, which is also the row of the slots
    u32 zone;
    JoinAvenueShopData *shops;
    // A table whose columns 1 and 2 are added to a person's x and z, by the person's index
    JoinAvenueBinary *positionOffsets;
} JoinAvenuePeopleSetup;

// A data and the zone of the person it makes
typedef struct {
    JoinAvenuePersonData *data;
    u32 zone;
} JoinAvenuePersonSource;

// A walk through the data of a list of kinds, for JoinAvenueDatas_StartIter and JoinAvenueDatas_NextIter
typedef struct {
    u16 kindIndex;
    u16 pos;
} JoinAvenueDataIter;

// What the avenue's NPCs are created with
typedef struct {
    MMSystem *mmSystem;
    u32 unk4;
    // The index of the avenue's zone, for JoinAvenueLayout_GetZoneId
    u32 zone;
    JoinAvenueInfo *info;
    // The NPCs' table, of JoinAvenueBinary_Load
    JoinAvenueBinary *table;
} JoinAvenueNPCSetup;

// The gimmick of the avenue's main zone, which the field sets up, ends and updates, and its parts
void JoinAvenueField_Setup(Field *field);
void JoinAvenueField_Delete(Field *field);
void JoinAvenueField_Update(Field *field);
JoinAvenuePeople *JoinAvenueField_GetPeople(Field *field);
JoinAvenueNPC *JoinAvenueField_GetNPC(Field *field);
JoinAvenueSystem *JoinAvenueField_GetSystem(Field *field);
void JoinAvenueField_RemoveWalker(Field *field, JoinAvenueFieldPerson *person);
// Starts, checks the end of and ends an animation of the scene, 0 or 1
void JoinAvenueField_StartSceneAnim(Field *field, u32 index);
BOOL JoinAvenueField_IsSceneAnimDone(Field *field, u32 index);
void JoinAvenueField_EndSceneAnim(Field *field, u32 index);
void JoinAvenueField_RefreshPeople(Field *field);
void JoinAvenueField_MarkPeopleChanged(Field *field);
void JoinAvenueField_EnterEventMode(Field *field);
// Starts or stops the people's balloons
void JoinAvenueField_SetBubblesActive(Field *field, BOOL start);
// The gimmick of the avenue's other zone
void JoinAvenueField0_Setup(Field *field);
void JoinAvenueField0_Delete(Field *field);
void JoinAvenueField0_Update(Field *field);
JoinAvenuePeople *JoinAvenueField0_GetPeople(Field *field);
JoinAvenueSystem *JoinAvenueField0_GetSystem(Field *field);
JoinAvenueNPC *JoinAvenueField0_GetNPC(Field *field);

// resort_people.c
JoinAvenuePerson *JoinAvenuePerson_GetJoinAvenuePerson(JoinAvenueFieldPerson *person);
void JoinAvenuePerson_UpdateObjCode(JoinAvenueFieldPerson *person);
void JoinAvenuePerson_SetTalking(JoinAvenueFieldPerson *person, u32 value);
JoinAvenueShop *JoinAvenueFieldPerson_GetShop(JoinAvenueFieldPerson *person);
// Moves the person's actor to where its type puts it
void JoinAvenuePerson_MoveToHome(JoinAvenueFieldPerson *person);
void JoinAvenuePerson_GetFacingPosition(JoinAvenueFieldPerson *person, u16 *x, u16 *z, u16 *dir);
void JoinAvenuePerson_SetVisible(JoinAvenueFieldPerson *person, BOOL visible);
// 0 shows the person's actor, 1 hides it, and 2 shows it if the person is visible
void JoinAvenuePerson_ApplyVisibility(JoinAvenueFieldPerson *person, u32 mode);
void JoinAvenueFieldPerson_SetParam(JoinAvenueFieldPerson *person, JoinAvenuePersonParam param, u32 value);
u32 JoinAvenuePerson_GetParam(JoinAvenueFieldPerson *person, JoinAvenuePersonParam param, void *buffer);
u32 JoinAvenuePerson_GetAttribute(JoinAvenueFieldPerson *person, u32 which);
FieldActor *JoinAvenuePerson_GetActor(JoinAvenueFieldPerson *person);
JoinAvenuePersonData *JoinAvenuePerson_GetData(JoinAvenueFieldPerson *person);
JoinAvenuePeople *JoinAvenuePeople_Create(const JoinAvenuePeopleSetup *setup, HeapID heapId);
void JoinAvenuePeople_Free(JoinAvenuePeople *people);
void JoinAvenuePeople_Update(JoinAvenuePeople *people, FieldPlayer *player);
u32 JoinAvenuePeople_GetCount(JoinAvenuePeople *people);
// Creates the people of the slots of the zone's row, and of the occupants and entries that have slots there
void JoinAvenuePeople_CreateFromSlots(JoinAvenuePeople *people);
void JoinAvenuePeople_CreateFromDatas(JoinAvenuePeople *people);
// Creates a person at the first empty slot of the source's zone, or returns NULL
JoinAvenueFieldPerson *JoinAvenuePeople_AddAtEmptySlot(JoinAvenuePeople *people, const JoinAvenuePersonSource *source);
void JoinAvenuePeople_ApplyVisibility(JoinAvenuePeople *people);
void JoinAvenuePeople_Recreate(JoinAvenuePeople *people, JoinAvenueFieldPerson *person);
void JoinAvenuePeople_Delete(JoinAvenuePeople *people, JoinAvenueFieldPerson *person);
JoinAvenueFieldPerson *JoinAvenuePeople_FindByActor(JoinAvenuePeople *people, FieldActor *actor);
JoinAvenueFieldPerson *JoinAvenuePeople_FindByJoinAvenuePerson(JoinAvenuePeople *people, JoinAvenuePerson *person);
JoinAvenueFieldPerson *JoinAvenuePeople_GetByIndex(JoinAvenuePeople *people, u32 index);
JoinAvenueFieldPerson *JoinAvenuePeople_FindByData(JoinAvenuePeople *people, JoinAvenuePersonData *data);

// resort_data_manager.c. The data of the avenue's people and records, 40 of them, for kinds 0 to 4: the eight
// occupants, the four records, the eight of each list and the twelve entries. Each calls the functions of its type
JoinAvenueSlots *JoinAvenueSlots_Create(JoinAvenuePersonData **datas, HeapID heapId);
void JoinAvenueSlots_Free(JoinAvenueSlots *slots);
// Places each data that is not empty in the slot of its params 0 and 1, the slot and the row (1 or 2)
void JoinAvenueSlots_Fill(JoinAvenueSlots *slots);
u16 JoinAvenueData_GetTypeOfKind(u32 kind);
u32 JoinAvenueData_GetMakeKind(u32 kind);
// Whether a slot of a row is empty, the data in it, and the first empty one (0xffff if none)
BOOL JoinAvenueSlots_IsEmpty(JoinAvenueSlots *slots, u32 row, u32 pos);
JoinAvenuePersonData *JoinAvenueSlots_GetData(JoinAvenueSlots *slots, u32 row, u32 pos);
u32 JoinAvenueSlots_FindEmpty(JoinAvenueSlots *slots, u32 row);
// The item that a raffle at the avenue's rank gives the person, from the raffle table (JoinAvenueSystem_GetRaffles) and
// the ranks' table, or 0
u16 JoinAvenueData_RaffleShopItem(JoinAvenuePersonData *data, JoinAvenueBinary *raffles, JoinAvenueBinary *ranks,
                                  JoinAvenueInfo *info);
// person is a JoinAvenuePerson, JoinAvenueRecord or JoinAvenueEntry, by the kind
JoinAvenuePersonData *JoinAvenueData_Create(HeapID heapId, void *person, u32 kind, u16 index);
void JoinAvenueData_Free(JoinAvenuePersonData *data);
void JoinAvenueData_Clear(JoinAvenuePersonData *data);
BOOL JoinAvenueData_IsEmpty(JoinAvenuePersonData *data);
u32 JoinAvenueData_GetParam(JoinAvenuePersonData *data, JoinAvenuePersonParam param, void *buffer);
void JoinAvenueData_SetParam(JoinAvenuePersonData *data, JoinAvenuePersonParam param, u32 value);
// The person, entry or record of the data, by its kind: a JoinAvenuePerson, JoinAvenueEntry or JoinAvenueRecord
void *JoinAvenueData_GetPerson(JoinAvenuePersonData *data);
u32 JoinAvenueData_GetType(JoinAvenuePersonData *data);
u32 JoinAvenueData_GetKind(JoinAvenuePersonData *data);
u32 JoinAvenueData_GetIndex(JoinAvenuePersonData *data);
// The count-th random number below max from the person's seed (JoinAvenuePerson_Random and the like), and from the
// sum of two persons' seeds
u32 JoinAvenueData_Roll(JoinAvenuePersonData *data, u32 count, u32 max);
u32 JoinAvenueData_RollPair(JoinAvenuePersonData *data, JoinAvenuePersonData *other, u32 count, u32 max);
JoinAvenuePersonData **JoinAvenueDatas_Create(const JoinAvenueSystemSetup *setup, HeapID heapId);
void JoinAvenueDatas_Free(JoinAvenuePersonData **datas);
JoinAvenueDataIter JoinAvenueDatas_StartIter(JoinAvenuePersonData **datas, const u32 *kinds, u32 count);
// The next data of the kinds, or NULL
JoinAvenuePersonData *JoinAvenueDatas_NextIter(JoinAvenuePersonData **datas, JoinAvenueDataIter *iter, const u32 *kinds,
                                               u32 count);
// The data of a person, among what JoinAvenueSystem_GetDatas returns
JoinAvenuePersonData *JoinAvenueDatas_FindByPerson(JoinAvenuePersonData **datas, JoinAvenuePerson *person);
JoinAvenuePersonData *JoinAvenueDatas_Get(JoinAvenuePersonData **datas, u32 kind, u16 index);
// The same for the scripts' numbering of the kinds: 0 the occupants, 1 the entries, 2 the people of both lists and 3
// the records
JoinAvenuePersonData *JoinAvenueDatas_GetByScript(JoinAvenuePersonData **datas, u32 which, u16 index);
// The first empty data of a kind, or NULL
JoinAvenuePersonData *JoinAvenueDatas_FindEmpty(JoinAvenuePersonData **datas, u32 kind);

// resort_npc.c
JoinAvenueNPC *JoinAvenueNPC_Create(const JoinAvenueNPCSetup *setup, HeapID heapId);
void JoinAvenueNPC_Free(JoinAvenueNPC *npc);
// Stops the NPCs' movement while an event is running
void JoinAvenueNPC_Update(JoinAvenueNPC *npc, Field *field);
// The actor of an NPC, or NULL
FieldActor *JoinAvenueNPC_GetActor(JoinAvenueNPC *npc, u32 index);
// The number of NPCs created
u32 JoinAvenueNPC_GetCount(JoinAvenueNPC *npc);
void JoinAvenueNPC_SetVisible(JoinAvenueNPC *npc, BOOL visible);
// A column of an NPC's row of texts
u16 JoinAvenueNPC_GetTextEntry(JoinAvenueNPC *npc, u32 row, u32 column);
u16 JoinAvenueNPC_GetTextRow(JoinAvenueNPC *npc, u32 row);

// resort_sys.c
JoinAvenueSystem *JoinAvenueSystem_Create(const JoinAvenueSystemSetup *setup, JoinAvenueWork *joinAvenueWork,
                                          HeapID heapId);
void JoinAvenueSystem_Free(JoinAvenueSystem *sys);
// The Join Avenue's tables of the system: the shops, and the binaries of its ranks, texts and the like
JoinAvenueShopData *JoinAvenueSystem_GetShopData(JoinAvenueSystem *sys);
JoinAvenueBinary *JoinAvenueSystem_GetRanks(JoinAvenueSystem *sys);
JoinAvenueBinary *JoinAvenueSystem_GetPositionOffsets(JoinAvenueSystem *sys);
JoinAvenueBinary *JoinAvenueSystem_GetRaffles(JoinAvenueSystem *sys);
JoinAvenueBinary *JoinAvenueSystem_GetTexts(JoinAvenueSystem *sys);
JoinAvenueBinary *JoinAvenueSystem_GetShopOpenings(JoinAvenueSystem *sys);
JoinAvenuePersonData **JoinAvenueSystem_GetDatas(JoinAvenueSystem *sys);
JoinAvenueSlots *JoinAvenueSystem_GetSlots(JoinAvenueSystem *sys);
JoinAvenueOccupants *JoinAvenueSystem_GetOccupants(JoinAvenueSystem *sys);
JoinAvenuePersonList *JoinAvenueSystem_GetList(JoinAvenueSystem *sys);
JoinAvenuePersonList *JoinAvenueSystem_GetList2(JoinAvenueSystem *sys);
JoinAvenueEntryList *JoinAvenueSystem_GetEntries(JoinAvenueSystem *sys);
JoinAvenueInfo *JoinAvenueSystem_GetInfo(JoinAvenueSystem *sys);
JoinAvenueWork *JoinAvenueSystem_GetWork(JoinAvenueSystem *sys);
// The answer to a question of the scripts: a message of SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP for the person, or a number
u16 JoinAvenueSystem_GetScriptValue(u32 query, JoinAvenueSystem *sys, JoinAvenuePersonData *data, GameData *gameData,
                                    WordSet *wordSet, HeapID heapId);
BOOL JoinAvenueSystem_GetPersonVisit(JoinAvenuePersonData *data, JoinAvenuePerson *person, JoinAvenueSystem *sys,
                                     u16 *message, u16 *shopMessage, u16 *points);
// Adds popularity points to the avenue: 0 nothing came of it, 1 a new rank, 2 no more ranks, 3 a new shop, 4 a new
// rank with new texts, 5 both
u32 JoinAvenueSystem_AddPopularity(JoinAvenueSystem *sys, GameData *gameData, u32 points, u16 *rank);
// Adds experience to a person's shop: 0 nothing, 1 a new level, 2 a new level of another kind of shop, 3 the highest
u32 JoinAvenueSystem_AddShopExperience(JoinAvenuePerson *person, JoinAvenueSystem *sys, u32 points, u16 *level);
u32 JoinAvenueSystem_GetMaxLevelWeek(JoinAvenueSystem *sys);
// Whether the occupants' shops are all at the highest level
BOOL JoinAvenueSystem_AreAllShopsMaxLevel(JoinAvenueSystem *sys);
void JoinAvenueSystem_SetScriptWord(u32 type, u32 who, u16 index, u32 wordIndex, JoinAvenueSystem *sys,
                                    JoinAvenueFieldPerson *person, WordSet *wordSet, GameData *gameData, HeapID heapId);
MoneyWindow *JoinAvenueRecords_CreateWindow(FieldMessageBG *messageBGSystem, HeapID heapId);
void JoinAvenueRecords_PrintPage(MoneyWindow *window, JoinAvenueOccupants *occupants, FieldMessageBG *messageBGSystem,
                                 WordSet *wordSet, GameData *gameData, u32 page, HeapID heapId);
u32 JoinAvenueSystem_GetUnlock(JoinAvenueSystem *sys, GameData *gameData);
u32 JoinAvenueSystem_GetUnlockForRank(JoinAvenueSystem *sys, GameData *gameData, u32 rank);
u32 JoinAvenueSystem_GetTrainerTypeText(JoinAvenueBinary *texts, JoinAvenuePersonData *data, u32 column);
void JoinAvenueSystem_HideOverlappingActors(JoinAvenuePeople *people, JoinAvenueNPC *npc, Field *field,
                                            JoinAvenueFieldPerson *person, u32 mode);
JoinAvenueSystem *JoinAvenueSystem_Get(Field *field);
// The person of the script's actor
JoinAvenueFieldPerson *JoinAvenueSystem_GetScriptPerson(FieldScriptEnv *env, JoinAvenuePeople *people);
u32 JoinAvenueSystem_MakeData(JoinAvenueSystem *sys, JoinAvenuePersonData *data, u32 kind);
StringBuf *JoinAvenueSystem_FormatShopText(JoinAvenueShopData *shops, JoinAvenuePersonData *data, u16 shopId,
                                           HeapID heapId);
void JoinAvenueSystem_MakeShopEntry(JoinAvenueSystem *sys, GameData *gameData, JoinAvenueEntry *entry, u32 shopKind,
                                    u32 salt, HeapID heapId);
// Adds an entry (mode 1) or a record (mode 3) of a kind of shop
void JoinAvenueSystem_AddEntryOrRecord(JoinAvenueSystem *sys, PlayerInfo *playerInfo, u32 mode, u32 shopKind,
                                       HeapID heapId);
void JoinAvenueSystem_ChooseVisitGroup(JoinAvenueSystem *sys, JoinAvenuePersonData *occupant,
                                       JoinAvenuePersonData *data);
BOOL JoinAvenueSystem_PickPersonToMeet(JoinAvenueSystem *sys, JoinAvenuePersonData *occupant,
                                       JoinAvenuePersonData *data, u32 *out);
u32 JoinAvenueSystem_GetVisitPoints(JoinAvenueSystem *sys, JoinAvenuePersonData *data);
u32 JoinAvenueSystem_GetVisitScore(JoinAvenueSystem *sys, JoinAvenuePersonData *data);
void JoinAvenueSystem_MarkMet(JoinAvenueSystem *sys, JoinAvenuePersonData *occupant, u32 index);
BOOL JoinAvenueSystem_HasShopKind(JoinAvenueSystem *sys, GameData *gameData, u32 shopKind);
// Whether all eight of the avenue's people are there
BOOL JoinAvenueSystem_IsFull(JoinAvenueSystem *sys);

#endif // POKEBW2_FIELD_JOIN_AVENUE_JOIN_AVENUE_H
