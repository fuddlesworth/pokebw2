// The ROM names this file scrcmd_resort.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/script_text_banks.h"
#include "constants/version.h"
#include "field/actor/actor.h"
#include "field/join_avenue/join_avenue.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "field/script_facility/script_facility_script_command_join_avenue.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_layout.h"
#include "system/join_avenue/join_avenue_work.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_word_set.h"

// The script plugin of the Join Avenue (plugin 8), commands from 1000. Its command table is in overlay 58, so that
// the shops' overlay 60 can take this overlay's place

// The records window lifecycle; allocation clears the initial state to CREATE.
enum {
    JOIN_AVENUE_RECORDS_STATE_CREATE = 0,
    JOIN_AVENUE_RECORDS_STATE_PRINT = 1,
    JOIN_AVENUE_RECORDS_STATE_WAIT_PRINT = 2,
    JOIN_AVENUE_RECORDS_STATE_INPUT = 3,
    JOIN_AVENUE_RECORDS_STATE_CLOSE = 4,
    JOIN_AVENUE_RECORDS_STATE_FINISH = 5,
};

// The page of records that ScriptCommand_JoinAvenue_ShowRecords shows, while the script waits
typedef struct {
    MoneyWindow *window;
    s16 page;
    u16 state;
    u16 *var;
} JoinAvenueRecordsWork;

// By version: Black 2's row, then White 2's
static const u16 sPlayerShopIdsByVersion[2][8] = {
    { 161, 171, 181, 191, 201, 211, 221, 231 },
    { 241, 251, 261, 271, 281, 291, 301, 311 },
};

static JoinAvenuePeople *JoinAvenueCommand_GetPeople(Field *field);
static u16 JoinAvenueCommand_GetActorUID(FieldScriptEnv *env);
static JoinAvenueNPC *JoinAvenueCommand_GetNPC(Field *field);
static int JoinAvenueCommand_ApplyEffortChange(int value, int others, int change);

BOOL ScriptCommand_JoinAvenue_StartTalk(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    JoinAvenueFieldPerson *person =
        JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(GSYS_GetField(gsys)));

    JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_TALKING, 1);
    JoinAvenuePerson_SetTalking(person, 1);
    if (checkForMidnight(GSYS_GetGameData(gsys)) && JoinAvenuePerson_GetAttribute(person, 0) == 0) {
        JoinAvenueShop_SetField(JoinAvenueFieldPerson_GetShop(person), 3, -1);
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_EndTalk(VM *vm, FieldScriptEnv *env) {
    JoinAvenueFieldPerson *person = JoinAvenueSystem_GetScriptPerson(
        env, JoinAvenueCommand_GetPeople(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))));

    if (person != NULL) {
        JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_TALKING, 0);
        JoinAvenuePerson_SetTalking(person, 0);
    }
    return FALSE;
}

// Sets a variable to one of 65 things about the avenue and the person the script is about
BOOL ScriptCommand_JoinAvenue_GetValue(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u32 which = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    JoinAvenueSystem *sys = JoinAvenueSystem_Get(field);
    JoinAvenueInfo *info = JoinAvenueSystem_GetInfo(sys);
    JoinAvenueOccupants *occupants = JoinAvenueSystem_GetOccupants(sys);
    JoinAvenuePeople *people = JoinAvenueCommand_GetPeople(field);
    void *shops = JoinAvenueSystem_GetShopData(sys);
    void *table = JoinAvenueSystem_GetRanks(sys);
    JoinAvenueFieldPerson *person = JoinAvenueSystem_GetScriptPerson(env, people);
    JoinAvenuePersonData *data = NULL;
    GameData *gameData = GSYS_GetGameData(gsys);
    void *texts;
    int i;

    GetGameDataPlayerInfo(gameData);
    SaveControl_GetMedalBox(GameData_GetSaveControl(gameData));
    texts = JoinAvenueSystem_GetTexts(sys);
    if (person != NULL) {
        data = JoinAvenuePerson_GetData(person);
    }
    switch (which) {
    case JOIN_AVENUE_VALUE_ACTOR_UID:
        *var = (u16)JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_SLOT, NULL) + 80;
        break;
    case 1: {
        JoinAvenueRecord *a = JoinAvenueOccupants_GetEmptyRecord(occupants);
        u32 b = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_5, 0);

        *var = a == NULL && b != 0 ? TRUE : FALSE;
        break;
    }
    case JOIN_AVENUE_VALUE_CAN_CHANGE_SHOP: {
        u16 a = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_SHOP_ID, NULL);
        u16 b = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_TRAINER_ID, NULL);
        u16 c = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_VERSION, NULL);
        u16 d = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_KEEP_SHOP_LEVEL, NULL);
        u16 id1 = JoinAvenue_ChooseShop(a, b, c, d, info, shops);
        u16 id2 = JoinAvenueShop_GetField(JoinAvenueFieldPerson_GetShop(person), 0);
        const u16 *row1 = JoinAvenueShopData_GetShop(shops, id1);
        const u16 *row2 = JoinAvenueShopData_GetShop(shops, id2);
        u16 kind1 = JoinAvenueShopData_GetShopParam(row1, 0);
        u16 kind2 = JoinAvenueShopData_GetShopParam(row2, 0);
        u32 shopChangeBlocked = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_SHOP_CHANGE_BLOCKED, NULL);
        u32 shopKind5Unlocked = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_6, 0);

        if (kind1 == 5 && shopKind5Unlocked == 0) {
            shopChangeBlocked = 1;
        }
        *var = kind1 != kind2 && shopChangeBlocked == 0 ? TRUE : FALSE;
        break;
    }
    case JOIN_AVENUE_VALUE_RAFFLE_SHOP_ITEM:
        if (JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_RAFFLED, NULL) == 0) {
            *var = JoinAvenueData_RaffleShopItem(data, JoinAvenueSystem_GetRaffles(sys), JoinAvenueSystem_GetRanks(sys),
                                                 info);
            JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_RAFFLED, 1);
        } else {
            *var = 0;
        }
        break;
    case JOIN_AVENUE_VALUE_NO_OCCUPANTS:
        *var = JoinAvenueOccupants_CountPeople(occupants) == 0 ? TRUE : FALSE;
        break;
    case 7:
        *var = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_UNK_32, NULL);
        break;
    case JOIN_AVENUE_VALUE_PERSON_SHOP_KIND:
        *var = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
        break;
    case JOIN_AVENUE_VALUE_SHOP_FLAG:
        *var = JoinAvenueShop_GetFlag(JoinAvenuePerson_GetShop(JoinAvenueData_GetPerson(data)), 0);
        break;
    case JOIN_AVENUE_VALUE_ALL_OCCUPANTS:
        *var = JoinAvenueOccupants_CountPeople(occupants) == 8 ? TRUE : FALSE;
        break;
    case JOIN_AVENUE_VALUE_CURRENT_SHOP_KIND: {
        u16 id = JoinAvenueShop_GetField(JoinAvenueFieldPerson_GetShop(person), 0);

        *var = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shops, id), 0);
        break;
    }
    case JOIN_AVENUE_VALUE_RECENT_ACTIVITY_COUNT: {
        BOOL flag = JoinAvenuePerson_HasExtraData(JoinAvenuePerson_GetJoinAvenuePerson(person), 4);
        JoinAvenuePersonParam param;

        *var = 0;
        if (flag) {
            for (param = 80; param <= 83; param++) {
                if (JoinAvenuePerson_GetParam(person, param, NULL) != 0) {
                    (*var)++;
                }
            }
        }
        break;
    }
    case JOIN_AVENUE_VALUE_HAS_MEDAL: {
        BOOL flag = JoinAvenuePerson_HasExtraData(JoinAvenuePerson_GetJoinAvenuePerson(person), 0);
        u32 lastMedal = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_LAST_MEDAL, NULL);

        *var = flag && lastMedal != 255 ? TRUE : FALSE;
        break;
    }
    case JOIN_AVENUE_VALUE_RANK_COMPARISON: {
        u32 a = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_RANK, NULL);
        u32 b = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, 0);

        if (a == 0) {
            *var = 2;
        } else if (a <= b) {
            *var = 0;
        } else {
            *var = 1;
        }
        break;
    }
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_0:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 0);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_1:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 1);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_3:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 3);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_2:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 2);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_4:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 4);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_5:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 5);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_6:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 6);
        break;
    case JOIN_AVENUE_VALUE_HAS_SHOP_KIND_7:
        *var = JoinAvenueSystem_HasShopKind(sys, gameData, 7);
        break;
    case JOIN_AVENUE_VALUE_OCCUPANT_0_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_1_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_2_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_3_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_4_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_5_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_6_PRESENT:
    case JOIN_AVENUE_VALUE_OCCUPANT_7_PRESENT:
        which -= JOIN_AVENUE_VALUE_OCCUPANT_0_PRESENT;
        *var = JoinAvenuePerson_IsEmpty(JoinAvenueOccupants_GetPerson(occupants, which)) == FALSE ? TRUE : FALSE;
        break;
    case 33:
        *var = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_4, 0);
        break;
    case 34:
        *var = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_3, 0);
        break;
    case JOIN_AVENUE_VALUE_SHOP_KIND_0_RECORD_GENDER: {
        u32 value = 0;

        for (i = 0; i < 4; i++) {
            void *record = JoinAvenueOccupants_GetRecord(occupants, i);

            if (!JoinAvenueRecord_IsEmpty(record) &&
                JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_SHOP_KIND, NULL) == 0) {
                value = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_GENDER, NULL);
                break;
            }
        }
        *var = value;
        break;
    }
    case JOIN_AVENUE_VALUE_SHOP_KIND_2_RECORD_GENDER: {
        u32 value = 0;

        for (i = 0; i < 4; i++) {
            void *record = JoinAvenueOccupants_GetRecord(occupants, i);

            if (!JoinAvenueRecord_IsEmpty(record) &&
                JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_SHOP_KIND, NULL) == 2) {
                value = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_GENDER, NULL);
                break;
            }
        }
        *var = value;
        break;
    }
    case JOIN_AVENUE_VALUE_SHOP_KIND_0_RECORD_INDEX:
        for (i = 0; i < 4; i++) {
            void *record = JoinAvenueOccupants_GetRecord(occupants, i);

            if (!JoinAvenueRecord_IsEmpty(record) &&
                JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_SHOP_KIND, NULL) == 0) {
                *var = i;
                break;
            }
        }
        break;
    case JOIN_AVENUE_VALUE_SHOP_KIND_2_RECORD_INDEX:
        for (i = 0; i < 4; i++) {
            void *record = JoinAvenueOccupants_GetRecord(occupants, i);

            if (!JoinAvenueRecord_IsEmpty(record) &&
                JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_SHOP_KIND, NULL) == 2) {
                *var = i;
                break;
            }
        }
        break;
    case 39:
        *var = JoinAvenueSystem_GetTrainerTypeText(texts, data, 10);
        break;
    case JOIN_AVENUE_VALUE_DATA_INDEX:
        *var = JoinAvenueData_GetIndex(data);
        break;
    case JOIN_AVENUE_VALUE_PERSON_TYPE:
        *var = JoinAvenuePerson_GetAttribute(person, JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE);
        break;
    case JOIN_AVENUE_VALUE_OCCUPANT_0_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_1_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_2_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_3_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_4_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_5_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_6_ACTOR_UID:
    case JOIN_AVENUE_VALUE_OCCUPANT_7_ACTOR_UID:
        which -= JOIN_AVENUE_VALUE_OCCUPANT_0_ACTOR_UID;
        *var =
            (u16)joinAveTextHandler(JoinAvenueOccupants_GetPerson(occupants, which), JOIN_AVENUE_PARAM_SLOT, NULL) + 80;
        break;
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 59: {
        u16 id;

        which -= 52;
        id = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(JoinAvenueOccupants_GetPerson(occupants, which)), 0);
        *var = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetShop(shops, id), 5);
        break;
    }
    case JOIN_AVENUE_VALUE_IS_ENTRY_SHOP_KIND_5: {
        u16 kind = JoinAvenueData_GetType(data);
        u16 shopKind = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);

        *var = kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5 ? TRUE : FALSE;
        break;
    }
    case 61:
        *var = JoinAvenueBinary_Get(
            table, JoinAvenueBinary_FindRange(table, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, 0)), 11);
        break;
    case 62:
        *var = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_7, 0);
        break;
    case 63:
        *var = JoinAvenueBinary_Get(
                   table, JoinAvenueBinary_FindRange(table, JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, 0)), 6) -
               1753;
        break;
    case JOIN_AVENUE_VALUE_OCCUPANT_COUNT:
        *var = JoinAvenueOccupants_CountPeople(occupants);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_GetScriptValue(VM *vm, FieldScriptEnv *env) {
    ScriptWork *arg = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u16 query = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    JoinAvenuePeople *people = JoinAvenueCommand_GetPeople(field);
    HeapID heapId = Field_GetHeapID(field);
    WordSet *wordSet = ScriptWork_GetWordSet(arg);
    JoinAvenueSystem *sys = JoinAvenueSystem_Get(field);
    JoinAvenuePersonData *data = NULL;
    GameData *gameData = GSYS_GetGameData(gsys);
    JoinAvenueFieldPerson *person = JoinAvenueSystem_GetScriptPerson(env, people);

    if (person != NULL) {
        data = JoinAvenuePerson_GetData(person);
    }
    *var = JoinAvenueSystem_GetScriptValue(query, sys, data, gameData, wordSet, heapId);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_MakeData(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u16 mode = VM_Read16(vm);
    u16 *var = ScriptReadVar(vm, env);
    JoinAvenueSystem *sys = JoinAvenueSystem_Get(field);
    JoinAvenueFieldPerson *person;
    JoinAvenuePersonData *data;

    JoinAvenueSystem_GetSlots(sys);
    person = JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    data = JoinAvenuePerson_GetData(person);
    switch (mode) {
    case JOIN_AVENUE_MAKE_DATA_OCCUPANT_MOVE_PLAYER: {
        VecFx32 pos;
        u16 x;
        u16 z;
        u16 dir;
        FieldPlayer *player;

        *var = JoinAvenueSystem_MakeData(sys, data, JOIN_AVENUE_PERSON_OCCUPANT);
        player = Field_GetPlayer(field);
        JoinAvenuePerson_MoveToHome(person);
        JoinAvenuePerson_GetFacingPosition(person, &x, &z, &dir);
        x = x <= 11 ? 11 : 19;
        FieldPlayer_GetWPosition(player, &pos);
        pos.x = x * (16 * FX32_ONE) + 8 * FX32_ONE;
        pos.z = z * (16 * FX32_ONE) + 8 * FX32_ONE;
        FieldPlayer_SetWPosition(player, &pos);
        FieldPlayer_SetDirection(player, dir);
        break;
    }
    case JOIN_AVENUE_MAKE_DATA_OCCUPANT:
        *var = JoinAvenueSystem_MakeData(sys, data, JOIN_AVENUE_PERSON_OCCUPANT);
        break;
    case JOIN_AVENUE_MAKE_DATA_RECORD:
        *var = JoinAvenueSystem_MakeData(sys, data, JOIN_AVENUE_PERSON_RECORD);
        break;
    }
    JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_SHOP_CHANGE_BLOCKED, 1);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_SetWord(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    WordSet *wordSet = ScriptWork_GetWordSet(data);
    HeapID heapId = Field_GetHeapID(field);
    u16 type = VM_Read16(vm);
    u16 who = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);
    u16 wordIndex = VM_Read16(vm);
    JoinAvenueSystem *sys = JoinAvenueSystem_Get(field);
    JoinAvenueFieldPerson *person = JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));

    JoinAvenueSystem_SetScriptWord(type, who, index, wordIndex, sys, person, wordSet, GSYS_GetGameData(gsys), heapId);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_RemovePerson(VM *vm, FieldScriptEnv *env) {
    Field *field;
    JoinAvenueSystem *sys;
    JoinAvenuePeople *people;
    void *datas;
    void *slots;
    u16 mode;
    int which;
    u16 index;
    JoinAvenueFieldPerson *person;
    JoinAvenuePersonData *data;

    FieldScriptEnv_GetScriptWork(env);
    field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    sys = JoinAvenueSystem_Get(field);
    people = JoinAvenueCommand_GetPeople(field);
    datas = JoinAvenueSystem_GetDatas(sys);
    JoinAvenueSystem_GetOccupants(sys);
    slots = JoinAvenueSystem_GetSlots(sys);
    mode = ScriptReadAny(vm, env);
    which = ScriptReadAny(vm, env);
    index = ScriptReadAny(vm, env);
    person = NULL;
    data = NULL;
    switch (which) {
    case JOIN_AVENUE_REMOVE_CURRENT_PERSON:
        person = JoinAvenueSystem_GetScriptPerson(env, people);
        data = JoinAvenuePerson_GetData(person);
        break;
    case JOIN_AVENUE_PERSON_OCCUPANT:
    case JOIN_AVENUE_PERSON_ENTRY:
    case JOIN_AVENUE_PERSON_VISITOR:
    case JOIN_AVENUE_PERSON_RECORD:
        data = JoinAvenueDatas_GetByScript(datas, which, index);
        person = JoinAvenuePeople_FindByData(people, data);
        break;
    }
    if (person != NULL) {
        if (Field_CheckGimmickWorkPassword(field, 1)) {
            JoinAvenueField_RemoveWalker(field, person);
        }
        JoinAvenuePeople_Delete(people, person);
    }
    if (data != NULL) {
        if (mode == 0) {
            JoinAvenueData_Clear(data);
        } else {
            JoinAvenueData_SetParam(data, JOIN_AVENUE_PARAM_SLOT, 0);
            JoinAvenueData_SetParam(data, JOIN_AVENUE_PARAM_ROW, 0);
        }
    }
    JoinAvenueSlots_Fill(slots);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_SaveShopId(VM *vm, FieldScriptEnv *env) {
    JoinAvenueFieldPerson *person;
    u16 value;

    FieldScriptEnv_GetScriptWork(env);
    person = JoinAvenueSystem_GetScriptPerson(
        env, JoinAvenueCommand_GetPeople(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))));
    value = JoinAvenueShop_GetField(JoinAvenueFieldPerson_GetShop(person), 0);
    JoinAvenueFieldPerson_SetParam(person, JOIN_AVENUE_PARAM_SHOP_ID, value);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_RaffleShopItem(VM *vm, FieldScriptEnv *env) {
    Field *field;
    JoinAvenueSystem *sys;
    void *shops;
    void *table;
    u16 index;
    u16 *prizeValueOut;
    u16 *prizeNumberOut;
    JoinAvenueFieldPerson *person;
    JoinAvenuePersonData *data;
    const u16 *row;
    u16 id;
    u32 prize;

    FieldScriptEnv_GetScriptWork(env);
    field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    sys = JoinAvenueSystem_Get(field);
    shops = JoinAvenueSystem_GetShopData(sys);
    table = JoinAvenueSystem_GetRaffles(sys);
    index = ScriptReadAny(vm, env);
    prizeValueOut = ScriptReadVar(vm, env);
    prizeNumberOut = ScriptReadVar(vm, env);
    person = JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    data = JoinAvenuePerson_GetData(person);
    *prizeNumberOut = 0;
    row = JoinAvenueShopData_GetGoods(
        shops, JoinAvenueShopData_GetPersonShop(shops, JoinAvenuePerson_GetJoinAvenuePerson(person)), 0);
    id = JoinAvenueShopData_GetGoodsParam(row, 6);
    JoinAvenueShopData_GetGoodsParam(row, 5);
    prize = JoinAvenueRaffleShop(table, id, JoinAvenueData_Roll(data, index + 5, JoinAvenueBinary_Get(table, id, 0)));
    *prizeNumberOut = prize + 1;
    if (prize != JOIN_AVENUE_RAFFLE_PRIZE_COUNT) {
        *prizeValueOut = JoinAvenueBinary_Get(table, id, prize * 2 + 3);
    }
    return FALSE;
}

// Sets a Pokémon's friendship
BOOL ScriptCommand_JoinAvenue_SetFriendship(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 slot;
    u16 value;
    u16 *var;
    PartyPkm *pkm;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    GSYS_GetField(gsys);
    slot = ScriptReadAny(vm, env);
    value = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    pkm = PokemonParty_GetPkm(GameData_GetParty(GSYS_GetGameData(gsys)), slot);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL) == 255) {
        *var = FALSE;
    } else {
        setPkmBattleData(pkm, PKM_PARAM_HAPPINESS, value);
        *var = TRUE;
    }
    return FALSE;
}

// Raises a Pokémon's level, up to 100
BOOL ScriptCommand_JoinAvenue_RaiseLevel(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 slot;
    s16 levels;
    u16 *var;
    PartyPkm *pkm;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    GSYS_GetField(gsys);
    slot = ScriptReadAny(vm, env);
    levels = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    pkm = PokemonParty_GetPkm(GameData_GetParty(GSYS_GetGameData(gsys)), slot);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL) < 100) {
        u32 level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
        u32 species;
        u32 exp;

        level += levels;
        if (level > 100) {
            level = 100;
        }
        species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        exp = PML_UtilGetPkmLvExp(species, PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL), level);
        JoinAvenue_RecordActivity(9);
        PokemonParty_SetParam(pkm, PKM_PARAM_EXP, exp);
        PokemonParty_RecalcStats(pkm);
        *var = TRUE;
    } else {
        *var = FALSE;
    }
    return FALSE;
}

// Raises or, for stats from 6, lowers one of a Pokémon's effort values
BOOL ScriptCommand_JoinAvenue_ChangeEffortValue(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 slot;
    u16 stat;
    s32 change;
    u16 *var;
    PartyPkm *pkm;
    int total;
    int current;
    int i;
    int value;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    GSYS_GetField(gsys);
    slot = ScriptReadAny(vm, env);
    stat = VM_Read16(vm);
    change = (s16)ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    pkm = PokemonParty_GetPkm(GameData_GetParty(GSYS_GetGameData(gsys)), slot);
    if (stat >= 6) {
        stat -= 6;
        change *= -1;
    }
    total = 0;
    for (i = 0; i < STAT_COUNT; i++) {
        total += PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + i, NULL);
        if (i == stat) {
            current = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + i, NULL);
        }
    }
    value = JoinAvenueCommand_ApplyEffortChange(current, total - current, change);
    if (value != -1) {
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + stat, value);
        PokemonParty_RecalcStats(pkm);
        *var = TRUE;
    } else {
        *var = FALSE;
    }
    return FALSE;
}

// Shortens the steps an egg of the party needs to hatch, by the shop's rate
BOOL ScriptCommand_JoinAvenue_ShortenEggSteps(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    JoinAvenueSystem *sys;
    u16 index;
    u16 slot;
    u16 *var;
    JoinAvenueFieldPerson *person;
    JoinAvenuePersonData *data;
    u32 rate;
    void *shops;
    void *table;
    const u16 *row;
    u16 id;
    u32 prize;
    PartyPkm *pkm;
    u32 species;
    u32 form;
    PersonalData *personal;
    u32 cycles;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    field = GSYS_GetField(gsys);
    sys = JoinAvenueSystem_Get(field);
    index = ScriptReadAny(vm, env);
    slot = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    person = JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    data = JoinAvenuePerson_GetData(person);
    rate = 0;
    shops = JoinAvenueSystem_GetShopData(sys);
    table = JoinAvenueSystem_GetRaffles(sys);
    row = JoinAvenueShopData_GetGoods(
        shops, JoinAvenueShopData_GetPersonShop(shops, JoinAvenuePerson_GetJoinAvenuePerson(person)), index);
    id = JoinAvenueShopData_GetGoodsParam(row, 6);
    JoinAvenueShopData_GetGoodsParam(row, 5);
    prize = JoinAvenueRaffleShop(table, id, JoinAvenueData_Roll(data, index + 5, JoinAvenueBinary_Get(table, id, 0)));
    if (prize != JOIN_AVENUE_RAFFLE_PRIZE_COUNT) {
        rate = JoinAvenueBinary_Get(table, id, prize * 2 + 3);
    }
    pkm = PokemonParty_GetPkm(GameData_GetParty(GSYS_GetGameData(gsys)), slot);
    species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    personal = PML_PersonalLoad(species, form, Field_GetHeapID(field));
    cycles = PML_PersonalGetParam(personal, PERSONAL_HATCH_CYCLES);
    PML_PersonalFree(personal);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE) {
        int steps = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);
        u32 left = 0;

        steps = steps - (int)(cycles * rate) / 100;
        if (steps > 0) {
            left = steps;
        }
        PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, left);
        *var = left;
    } else {
        *var = 200;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_SetShopFlag(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetScriptWork(env);
    JoinAvenueShop_SetFlag(
        JoinAvenuePerson_GetShop(JoinAvenuePerson_GetJoinAvenuePerson(JoinAvenueSystem_GetScriptPerson(
            env, JoinAvenueCommand_GetPeople(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)))))),
        0, TRUE);
    return FALSE;
}

// Takes ten times the amount from the player's money, and sets a flag of the person
BOOL ScriptCommand_JoinAvenue_PayAndSetShopFlag(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    Field *field = GSYS_GetField(gsys);
    JoinAvenuePeople *people = JoinAvenueCommand_GetPeople(field);
    JoinAvenueFieldPerson *person = JoinAvenueSystem_GetScriptPerson(env, people);
    WordSet *wordSet = ScriptWork_GetWordSet(data);
    u16 amount = ScriptReadAny(vm, env);
    u16 bit = ScriptReadAny(vm, env);
    u32 cost = amount * 10;
    GameRecords *records;
    TrainerCardSave *card;

    card = getTrainerCardDataBlkAddress(gameData);
    subCashFromTotal(card, cost);
    records = GameData_GetRecords(gameData);
    RecordAdd(records, 0x16, cost);
    RecordAddOne(records, 0x15);
    WordSetNumber(wordSet, 1, cost, 6, 0, 1);
    JoinAvenueShop_SetFlag(JoinAvenuePerson_GetShop(JoinAvenuePerson_GetJoinAvenuePerson(person)), bit, TRUE);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_GetPersonVisit(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    JoinAvenueFieldPerson *person;
    JoinAvenueSystem *sys;
    JoinAvenueOccupants *occupants;
    u16 index;
    u16 *foundOut;
    u16 *messageOut;
    u16 *shopMessageOut;
    u16 *pointsOut;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    person = JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    sys = JoinAvenueSystem_Get(field);
    occupants = JoinAvenueSystem_GetOccupants(sys);
    Field_GetHeapID(field);
    index = ScriptReadAny(vm, env);
    foundOut = ScriptReadVar(vm, env);
    messageOut = ScriptReadVar(vm, env);
    shopMessageOut = ScriptReadVar(vm, env);
    pointsOut = ScriptReadVar(vm, env);
    *foundOut = JoinAvenueSystem_GetPersonVisit(JoinAvenuePerson_GetData(person),
                                                JoinAvenueOccupants_GetPerson(occupants, index), sys, messageOut,
                                                shopMessageOut, pointsOut);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_AddShopExperience(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    JoinAvenueSystem *sys;
    JoinAvenueOccupants *occupants;
    u16 index;
    u16 points;
    u16 *var;
    u16 *levelOut;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    sys = JoinAvenueSystem_Get(field);
    occupants = JoinAvenueSystem_GetOccupants(sys);
    index = ScriptReadAny(vm, env);
    points = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    levelOut = ScriptReadVar(vm, env);
    *var = JoinAvenueSystem_AddShopExperience(JoinAvenueOccupants_GetPerson(occupants, index), sys, points, levelOut);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_AddPopularity(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    JoinAvenueSystem *sys;
    u16 points;
    u16 *var;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    sys = JoinAvenueSystem_Get(field);
    JoinAvenueSystem_GetOccupants(sys);
    points = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    *var = JoinAvenueSystem_AddPopularity(sys, gameData, points, ScriptReadVar(vm, env));
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_SetOccupantsLocked(VM *vm, FieldScriptEnv *env) {
    JoinAvenueOccupants *occupants;

    FieldScriptEnv_GetScriptWork(env);
    occupants = JoinAvenueSystem_GetOccupants(JoinAvenueSystem_Get(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))));
    JoinAvenueOccupants_SetLocked(occupants, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_HideActors(VM *vm, FieldScriptEnv *env) {
    Field *field;
    JoinAvenuePeople *people;
    void *npc;
    JoinAvenueFieldPerson *person;

    FieldScriptEnv_GetScriptWork(env);
    field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    people = JoinAvenueCommand_GetPeople(field);
    npc = JoinAvenueCommand_GetNPC(field);
    person = JoinAvenueSystem_GetScriptPerson(env, people);
    switch (ScriptReadAny(vm, env)) {
    case JOIN_AVENUE_HIDE_ACTORS_EXCEPT_SCRIPT_PERSON:
        JoinAvenueSystem_HideOverlappingActors(people, npc, field, person, JOIN_AVENUE_HIDE_WALKERS);
        break;
    case JOIN_AVENUE_HIDE_ACTORS_ALL_OVERLAPPING:
        JoinAvenueSystem_HideOverlappingActors(people, npc, field, NULL, JOIN_AVENUE_HIDE_WALKERS);
        break;
    case JOIN_AVENUE_HIDE_ACTORS_PEOPLE:
        JoinAvenueSystem_HideOverlappingActors(people, npc, field, NULL, JOIN_AVENUE_HIDE_PEOPLE);
        break;
    case JOIN_AVENUE_HIDE_ACTORS_CAMERA_FILTERED:
        JoinAvenueSystem_HideOverlappingActors(people, npc, field, NULL, JOIN_AVENUE_HIDE_CAMERA_FILTERED);
        break;
    case JOIN_AVENUE_HIDE_ACTORS_RESTORE:
        JoinAvenuePeople_ApplyVisibility(people);
        JoinAvenueNPC_SetVisible(npc, 1);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_Visit(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    JoinAvenueSystem *sys;
    JoinAvenuePersonData *data;
    JoinAvenueWork *joinAvenueWork;
    void *texts;
    void *datas;
    u16 argument;
    u16 mode;
    u16 *var;
    u16 *targetIndexOut;
    u16 kind;
    u16 shopKind;
    BOOL flag;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    field = GSYS_GetField(gsys);
    sys = JoinAvenueSystem_Get(field);
    JoinAvenueSystem_GetInfo(sys);
    data = JoinAvenuePerson_GetData(JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field)));
    joinAvenueWork = JoinAvenueSystem_GetWork(sys);
    texts = JoinAvenueSystem_GetTexts(sys);
    datas = JoinAvenueSystem_GetDatas(sys);
    argument = ScriptReadAny(vm, env);
    mode = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    targetIndexOut = ScriptReadVar(vm, env);
    kind = JoinAvenueData_GetType(data);
    shopKind = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
    flag = FALSE;
    if (kind == JOIN_AVENUE_PERSON_ENTRY && shopKind == 5) {
        flag = TRUE;
    }
    switch (mode) {
    case JOIN_AVENUE_VISIT_CHECK: {
        JoinAvenuePersonData *other = JoinAvenueDatas_Get(datas, JOIN_AVENUE_DATA_OCCUPANT, argument);
        u16 visitCount = JoinAvenueWork_Get(JoinAvenueSystem_GetWork(sys), JOIN_AVENUE_WORK_VISITS);
        u32 score;
        u32 value;
        u32 limit;

        JoinAvenueSystem_GetOccupants(sys);
        score = JoinAvenueData_RollPair(other, data, 27, 100);
        if (checkForMidnight(GSYS_GetGameData(gsys))) {
            *var = 1;
            return FALSE;
        }
        if (flag) {
            *var = 1;
            return FALSE;
        }
        if (!JoinAvenueSystem_IsFull(sys)) {
            *var = 1;
            return FALSE;
        }
        if (!JoinAvenueSystem_PickPersonToMeet(sys, other, data, &value)) {
            *var = 1;
            return FALSE;
        }
        if (visitCount == 0) {
            limit = JoinAvenueSystem_GetVisitPoints(sys, other);
        } else {
            limit = JoinAvenueSystem_GetVisitScore(sys, other);
        }
        if (score < limit) {
            *var = 0;
        } else if (score < limit + limit / 2) {
            *var = 2;
        } else {
            *var = 1;
        }
        *targetIndexOut = value;
        return FALSE;
    }
    case JOIN_AVENUE_VISIT_SCALE_POINTS:
        *var = (argument *
                (((u16)JoinAvenueWork_Get(joinAvenueWork, JOIN_AVENUE_WORK_VISITS) + 1) * (FX32_ONE / 4) + FX32_ONE)) >>
               FX32_SHIFT;
        break;
    case JOIN_AVENUE_VISIT_ROLL_ACCEPTANCE:
        *var = JoinAvenueData_Roll(data, 26, 100) < 85 ? TRUE : FALSE;
        break;
    case JOIN_AVENUE_VISIT_GET_MESSAGE: {
        u16 gender = JoinAvenueData_GetParam(data, JOIN_AVENUE_PARAM_GENDER, NULL);

        if (argument != 0) {
            if (flag) {
                *var = JoinAvenueSystem_GetTrainerTypeText(texts, data, 15);
            } else {
                *var = 253;
            }
        } else if (flag) {
            *var = JoinAvenueSystem_GetTrainerTypeText(texts, data, 16);
        } else if (gender == GENDER_MALE) {
            *var = 256;
        } else {
            *var = 257;
        }
        break;
    }
    case JOIN_AVENUE_VISIT_CHOOSE_GROUP:
        JoinAvenueSystem_ChooseVisitGroup(sys, JoinAvenueDatas_Get(datas, JOIN_AVENUE_DATA_OCCUPANT, argument), data);
        break;
    case JOIN_AVENUE_VISIT_MARK_MET:
        JoinAvenueSystem_MarkMet(sys, JoinAvenueDatas_Get(datas, JOIN_AVENUE_DATA_OCCUPANT, argument), argument);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_CheckRank100Unlock(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    JoinAvenueSystem *sys;
    JoinAvenueInfo *info;
    u16 *var;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    sys = JoinAvenueSystem_Get(GSYS_GetField(gsys));
    info = JoinAvenueSystem_GetInfo(sys);
    var = ScriptReadVar(vm, env);
    *var = FALSE;
    if (JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_RANK, 0) >= 100) {
        u32 result = JoinAvenueSystem_GetUnlockForRank(sys, gameData, 100);

        if (result != 0 && result != 8) {
            JoinAvenueInfo_SetParam(info, result + JOIN_AVENUE_INFO_UNLOCK_PENDING_1 - 1, 1);
            *var = TRUE;
        }
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_NameEntry(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 target = VM_Read16(vm);
    u16 useCurrent = VM_Read16(vm);

    ScriptWork_CallEvent(data, JoinAvenueNameEntry_Create(target, gsys, 0, useCurrent));
    return TRUE;
}

BOOL ScriptCommand_JoinAvenue_MarkRaffled(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    JoinAvenueFieldPerson_SetParam(
        JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(GSYS_GetField(gsys))),
        JOIN_AVENUE_PARAM_RAFFLED, 1);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_GetNPCValue(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    void *npc;
    u16 id;
    u16 mode;
    u16 *var;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    npc = JoinAvenueCommand_GetNPC(GSYS_GetField(gsys));
    id = ScriptReadAny(vm, env);
    mode = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    switch (mode) {
    case JOIN_AVENUE_NPC_VALUE_ACTOR_UID:
        *var = JoinAvenueCommand_GetActorUID(env);
        break;
    case JOIN_AVENUE_NPC_VALUE_ACTOR_INDEX:
        *var = JoinAvenueCommand_GetActorUID(env) - 148;
        break;
    case JOIN_AVENUE_NPC_VALUE_QUESTION:
        *var = JoinAvenueNPC_GetTextEntry(npc, id - 148, 5);
        break;
    case JOIN_AVENUE_NPC_VALUE_CHOICE_COUNT:
        *var = JoinAvenueNPC_GetTextEntry(npc, id - 148, 6);
        break;
    case JOIN_AVENUE_NPC_VALUE_CHOICE_0:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_1:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_2:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_3:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_4:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_5:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_6:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_7:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_8:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_9:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_10:
    case JOIN_AVENUE_NPC_VALUE_CHOICE_11:
        mode -= JOIN_AVENUE_NPC_VALUE_CHOICE_0;
        *var = JoinAvenueNPC_GetTextEntry(npc, id - 148, mode + 7);
        break;
    case JOIN_AVENUE_NPC_VALUE_RUMOR_0:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_1:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_2:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_3:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_4:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_5:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_6:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_7:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_8:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_9:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_10:
    case JOIN_AVENUE_NPC_VALUE_RUMOR_11:
        mode -= JOIN_AVENUE_NPC_VALUE_RUMOR_0;
        *var = JoinAvenueNPC_GetTextEntry(npc, id - 148, mode + 7) + 59;
        break;
    case JOIN_AVENUE_NPC_VALUE_FIRST_GREETING:
    case JOIN_AVENUE_NPC_VALUE_MENU_GREETING:
    case JOIN_AVENUE_NPC_VALUE_ANSWER_REACTION:
    case JOIN_AVENUE_NPC_VALUE_MORE_RUMORS_PROMPT:
    case JOIN_AVENUE_NPC_VALUE_NO_RUMORS:
        mode -= JOIN_AVENUE_NPC_VALUE_FIRST_GREETING;
        *var = JoinAvenueNPC_GetTextEntry(npc, id - 148, mode);
        break;
    case JOIN_AVENUE_NPC_VALUE_QUESTION_INDEX:
        *var = JoinAvenueNPC_GetTextRow(npc, id - 148);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_SetOccupantWords(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data;
    GameSystem *gsys;
    Field *field;
    u16 param;
    u16 n;
    u16 *var;
    JoinAvenueOccupants *occupants;
    int count;
    HeapID heapId;
    int i;
    JoinAvenuePerson *person;

    data = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    param = ScriptReadAny(vm, env);
    n = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    occupants =
        getAddressOfBeginningOfOccupants(SaveControl_GetJoinAvenue(GameData_GetSaveControl(GSYS_GetGameData(gsys))));
    count = 0;
    heapId = Field_GetHeapID(field);
    *var = 0;
    for (i = 7; i >= 0; i--) {
        person = JoinAvenueOccupants_GetPerson(occupants, i);
        if (!JoinAvenuePerson_IsEmpty(person) &&
            joinAveTextHandler(person, param + JOIN_AVENUE_PARAM_VALUE, NULL) != 0) {
            count++;
        }
    }
    if (count == 0) {
        return FALSE;
    }
    if (n >= count) {
        return FALSE;
    }
    i = 7;
    while (TRUE) {
        person = JoinAvenueOccupants_GetPerson(occupants, i);
        if (!JoinAvenuePerson_IsEmpty(person)) {
            u32 value = joinAveTextHandler(person, param + JOIN_AVENUE_PARAM_VALUE, NULL);

            if (value != 0) {
                if (n == 0) {
                    WordSet *wordSet = ScriptWork_GetWordSet(data);
                    StringBuf *stringBuffer = GFL_StringBufCreate(8, HEAPID_TAIL(heapId));
                    u32 gender = joinAveTextHandler(person, JOIN_AVENUE_PARAM_GENDER, NULL);
                    u16 text[64];

                    joinAveTextHandler(person, JOIN_AVENUE_PARAM_NAME, text);
                    GFL_StringBufLoadString(stringBuffer, text);
                    GFL_WordSetSetStringBuffer(wordSet, 0, stringBuffer, gender, 1, 2);
                    GFL_StringBufFree(stringBuffer);
                    stringBuffer = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
                    joinAveTextHandler(person, JOIN_AVENUE_PARAM_MESSAGE1, text);
                    GFL_StringBufLoadString(stringBuffer, text);
                    GFL_WordSetSetStringBuffer(wordSet, 1, stringBuffer, 2, 1, 2);
                    GFL_StringBufFree(stringBuffer);
                    stringBuffer = GFL_StringBufCreate(9, HEAPID_TAIL(heapId));
                    joinAveTextHandler(person, JOIN_AVENUE_PARAM_MESSAGE2, text);
                    GFL_StringBufLoadString(stringBuffer, text);
                    GFL_WordSetSetStringBuffer(wordSet, 2, stringBuffer, 2, 1, 2);
                    GFL_StringBufFree(stringBuffer);
                    *var = value;
                    break;
                }
                n--;
            }
        }
        if (--i < 0) {
            i = 7;
        }
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_SetNPCWord(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field;
    u16 id;
    u16 column;
    u16 index;
    WordSet *wordSet;
    HeapID heapId;
    void *npc;
    MessageData *messageData;
    StringBuf *stringBuffer;

    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    id = ScriptReadAny(vm, env);
    column = ScriptReadAny(vm, env);
    index = VM_Read16(vm);
    wordSet = ScriptWork_GetWordSet(data);
    heapId = Field_GetHeapID(field);
    npc = JoinAvenueCommand_GetNPC(field);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP,
                                            HEAPID_TAIL(heapId));
    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, JoinAvenueNPC_GetTextEntry(npc, id, column + 7));
    GFL_WordSetSetStringBuffer(wordSet, index, stringBuffer, 2, 1, 2);
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(messageData);
    return FALSE;
}

// Puts things about one of the avenue's people in the script's WordSet, and sets a variable to the message that
// tells them
BOOL ScriptCommand_JoinAvenue_DescribeOccupant(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data;
    GameSystem *gsys;
    Field *field;
    JoinAvenueOccupants *occupants;
    WordSet *wordSet;
    HeapID heapId;
    u16 index;
    u16 value;
    BOOL found;
    u16 number;
    // NTH_SHOP_COUNT_0 is the first nonzero shop count; zero-count kinds are skipped.
    // 4 is unused
    enum {
        JOIN_AVENUE_DESCRIBE_START_DATE = 0,
        JOIN_AVENUE_DESCRIBE_HALL_OF_FAME_DATE = 1,
        JOIN_AVENUE_DESCRIBE_PLAY_TIME = 2,
        JOIN_AVENUE_DESCRIBE_DEX_CAUGHT = 3,
        JOIN_AVENUE_DESCRIBE_SPECIES = 5,
        JOIN_AVENUE_DESCRIBE_LOCATION = 6,
        JOIN_AVENUE_DESCRIBE_JOB = 7,
        JOIN_AVENUE_DESCRIBE_HOBBY = 8,
        JOIN_AVENUE_DESCRIBE_AVENUE_RANK = 9,
        JOIN_AVENUE_DESCRIBE_HAS_SHOP_COUNTS = 10,
        JOIN_AVENUE_DESCRIBE_SHOP_KIND_COUNT = 11,
        JOIN_AVENUE_DESCRIBE_TOTAL_SHOP_COUNT = 12,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_0 = 13,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_1 = 14,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_2 = 15,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_3 = 16,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_4 = 17,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_5 = 18,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_6 = 19,
        JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_7 = 20,
    } mode;
    MessageData *messageData;
    BOOL any;
    u16 *var;
    JoinAvenuePerson *person;
    u16 date;
    u16 a;
    u16 b;
    u32 total;
    JoinAvenuePersonParam param;
    int i;
    u32 n;
    u32 count;
    StringBuf *stringBuffer;

    data = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    JoinAvenueCommand_GetNPC(field);
    occupants =
        getAddressOfBeginningOfOccupants(SaveControl_GetJoinAvenue(GameData_GetSaveControl(GSYS_GetGameData(gsys))));
    wordSet = ScriptWork_GetWordSet(data);
    heapId = Field_GetHeapID(field);
    index = ScriptReadAny(vm, env);
    mode = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    person = JoinAvenueOccupants_GetPerson(occupants, index);
    switch (mode) {
    case JOIN_AVENUE_DESCRIBE_START_DATE:
        date = joinAveTextHandler(person, JOIN_AVENUE_PARAM_START_DATE, NULL);
        if (date == 0) {
            *var = 1725;
            break;
        }
        WordSetNumber(wordSet, 1, (date >> 9) & 0x7f, 2, 2, 1);
        WordSetNumber(wordSet, 2, (date >> 5) & 0xf, 2, 0, 1);
        WordSetNumber(wordSet, 3, date & 0x1f, 2, 0, 1);
        *var = 1724;
        break;
    case JOIN_AVENUE_DESCRIBE_HALL_OF_FAME_DATE:
        date = joinAveTextHandler(person, JOIN_AVENUE_PARAM_HALL_OF_FAME_DATE, NULL);
        if (date == 0) {
            *var = 1727;
            break;
        }
        WordSetNumber(wordSet, 1, (date >> 9) & 0x7f, 2, 2, 1);
        WordSetNumber(wordSet, 2, (date >> 5) & 0xf, 2, 0, 1);
        WordSetNumber(wordSet, 3, date & 0x1f, 2, 0, 1);
        *var = 1726;
        break;
    case JOIN_AVENUE_DESCRIBE_PLAY_TIME:
        a = joinAveTextHandler(person, JOIN_AVENUE_PARAM_PLAY_HOURS, NULL);
        b = joinAveTextHandler(person, JOIN_AVENUE_PARAM_PLAY_MINUTES, NULL);
        if (a == 0 && b == 0) {
            *var = 1729;
            break;
        }
        WordSetNumber(wordSet, 1, a, 3, 0, 1);
        WordSetNumber(wordSet, 2, b, 3, 0, 1);
        *var = 1728;
        break;
    case JOIN_AVENUE_DESCRIBE_DEX_CAUGHT:
        value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_DEX_CAUGHT, NULL);
        if (value == 0) {
            *var = 1731;
            break;
        }
        WordSetNumber(wordSet, 1, value, 3, 0, 1);
        *var = 1730;
        break;
    case JOIN_AVENUE_DESCRIBE_SPECIES:
        value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_SPECIES, NULL);
        if (value == 0) {
            *var = 1733;
            break;
        }
        WordSet_LoadSpeciesName(wordSet, 1, value);
        *var = 1732;
        break;
    case JOIN_AVENUE_DESCRIBE_LOCATION:
        a = joinAveTextHandler(person, JOIN_AVENUE_PARAM_COUNTRY, NULL);
        b = joinAveTextHandler(person, JOIN_AVENUE_PARAM_AREA, NULL);
        if (a == 0 && b == 0) {
            *var = 1737;
        } else if (b == 0) {
            loadCountryToStringBuffer(wordSet, 1, a);
            *var = 1736;
        } else {
            loadCountryToStringBuffer(wordSet, 1, a);
            loadCountryAreaToStringBuffer(wordSet, 2, a, b);
            *var = 1735;
        }
        break;
    case JOIN_AVENUE_DESCRIBE_JOB:
        value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_JOB, NULL);
        if (value == 0) {
            *var = 1739;
            break;
        }
        loadJobAnswerToStringBuffer(wordSet, 1, value);
        *var = 1738;
        break;
    case JOIN_AVENUE_DESCRIBE_HOBBY:
        value = joinAveTextHandler(person, JOIN_AVENUE_PARAM_HOBBY, NULL);
        if (value == 0) {
            *var = 1741;
            break;
        }
        loadHobbyNameToStringBuffer(wordSet, 1, value);
        *var = 1740;
        break;
    case JOIN_AVENUE_DESCRIBE_AVENUE_RANK:
        number = joinAveTextHandler(person, JOIN_AVENUE_PARAM_RANK, NULL);
        found = FALSE;
        if (number != 0) {
            if (number == 1) {
                for (param = JOIN_AVENUE_PARAM_SHOP_COUNT; param <= 55; param++) {
                    if (joinAveTextHandler(person, param, NULL) != 0) {
                        found = TRUE;
                        break;
                    }
                }
            } else {
                found = TRUE;
            }
        }
        if (!found) {
            *var = 1743;
            break;
        }
        WordSetNumber(wordSet, 1, number, 3, 0, 1);
        *var = 1742;
        break;
    case JOIN_AVENUE_DESCRIBE_HAS_SHOP_COUNTS:
        total = 0;
        for (i = 0; i < 8; i++) {
            total += joinAveTextHandler(person, i + JOIN_AVENUE_PARAM_SHOP_COUNT, NULL);
        }
        any = FALSE;
        if (total != 0) {
            any = TRUE;
        }
        *var = any;
        break;
    case JOIN_AVENUE_DESCRIBE_SHOP_KIND_COUNT:
        count = 0;
        for (i = 0; i < 8; i++) {
            if (joinAveTextHandler(person, i + JOIN_AVENUE_PARAM_SHOP_COUNT, NULL) != 0) {
                count++;
            }
        }
        *var = count;
        break;
    case JOIN_AVENUE_DESCRIBE_TOTAL_SHOP_COUNT:
        total = 0;
        for (i = 0; i < 8; i++) {
            total += joinAveTextHandler(person, i + JOIN_AVENUE_PARAM_SHOP_COUNT, NULL);
        }
        WordSetNumber(wordSet, 2, total, 1, 0, 1);
        *var = 1745;
        break;
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_0:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_1:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_2:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_3:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_4:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_5:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_6:
    case JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_7:
        mode -= JOIN_AVENUE_DESCRIBE_NTH_SHOP_COUNT_0;
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP,
                                                HEAPID_TAIL(heapId));
        n = 0;
        for (i = 0; i < 8; i++) {
            u32 target = joinAveTextHandler(person, i + JOIN_AVENUE_PARAM_SHOP_COUNT, NULL);
            int wanted = mode + 1;

            if (target != 0 && wanted == ++n) {
                stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, i + 280);
                GFL_WordSetSetStringBuffer(wordSet, 1, stringBuffer, 2, 1, 2);
                WordSetNumber(wordSet, 2, target, 1, 0, 1);
                GFL_StringBufFree(stringBuffer);
                break;
            }
        }
        GFL_MessageDataFree(messageData);
        if (mode + 1 < n) {
            *var = 1747;
        } else {
            *var = 1746;
        }
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_GetGoodsValue(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    void *shops;
    JoinAvenueFieldPerson *person;
    const u16 *row;
    u16 index;
    u16 mode;
    u16 *var;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    shops = JoinAvenueSystem_GetShopData(JoinAvenueSystem_Get(field));
    person = JoinAvenueSystem_GetScriptPerson(env, JoinAvenueCommand_GetPeople(field));
    row = JoinAvenueShopData_GetPersonShop(shops, JoinAvenuePerson_GetJoinAvenuePerson(person));
    index = ScriptReadAny(vm, env);
    mode = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    if (mode == 0) {
        const u16 *item = JoinAvenueShopData_GetGoods(shops, row, index);

        if (JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_GENDER, NULL) == 0) {
            *var = JoinAvenueShopData_GetGoodsParam(item, 8);
        } else {
            *var = JoinAvenueShopData_GetGoodsParam(item, 9);
        }
    }
    return FALSE;
}

// Sets a field of the player's own entry or the avenue's info
BOOL ScriptCommand_JoinAvenue_SetOwnValue(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    Field *field = GSYS_GetField(gsys);
    u32 param = ScriptReadAny(vm, env);
    u16 value = ScriptReadAny(vm, env);
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(GSYS_GetGameData(gsys)));
    JoinAvenuePerson *own = JoinAvenueOccupants_GetPlayerPerson(getAddressOfBeginningOfOccupants(joinAvenue));
    JoinAvenueInfo *info = JoinAvenue_GetInfo(joinAvenue);

    switch (param) {
    case 0:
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
        JoinAvenuePerson_SetParam(own, (u16)param + JOIN_AVENUE_PARAM_VALUE, value);
        break;
    case JOIN_AVENUE_OWN_SHOP_ID:
        JoinAvenuePerson_SetParam(own, JOIN_AVENUE_PARAM_SHOP_ID,
                                  sPlayerShopIdsByVersion[VERSION_BLACK2 - GAME_VERSION][value]);
        break;
    case JOIN_AVENUE_OWN_SEASON:
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_SEASON, value);
        break;
    case JOIN_AVENUE_OWN_UNOPENED:
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_UNOPENED, value);
        if (value == 0) {
            JoinAvenueField_RefreshPeople(field);
        }
        break;
    case JOIN_AVENUE_OWN_CONFIRM_UNLOCK:
        JoinAvenueInfo_SetParam(info, value + JOIN_AVENUE_INFO_UNLOCK_PENDING_1 - 1, 0);
        JoinAvenueInfo_SetParam(info, value + JOIN_AVENUE_INFO_UNLOCKED_1 - 1, 1);
        break;
    case JOIN_AVENUE_OWN_UNK_DC_13:
        JoinAvenueInfo_SetParam(info, JOIN_AVENUE_INFO_UNK_DC_13, value);
        break;
    case JOIN_AVENUE_OWN_ENTER_EVENT_MODE:
        if (Field_CheckGimmickWorkPassword(field, 1)) {
            JoinAvenueField_EnterEventMode(field);
        }
        break;
    case JOIN_AVENUE_OWN_BUBBLES_ACTIVE:
        if (Field_CheckGimmickWorkPassword(field, 1)) {
            JoinAvenueField_SetBubblesActive(field, value);
        }
        break;
    case JOIN_AVENUE_OWN_PARENT_ACTOR:
        ScriptWork_SetParentActor(data, FindFieldActor(GameData_GetMMSystem(gameData), value));
        break;
    }
    return FALSE;
}

// Sets a variable to a field of the player's own entry or the avenue's info
BOOL ScriptCommand_JoinAvenue_GetOwnValue(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    u32 param;
    u16 *var;
    JoinAvenueSave *joinAvenue;
    JoinAvenueOccupants *occupants;
    JoinAvenueInfo *info;
    JoinAvenuePerson *own;
    JoinAvenueSystem *sys;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    param = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(GSYS_GetGameData(gsys)));
    occupants = getAddressOfBeginningOfOccupants(joinAvenue);
    info = JoinAvenue_GetInfo(joinAvenue);
    own = JoinAvenueOccupants_GetPlayerPerson(occupants);
    sys = JoinAvenueSystem_Get(field);
    switch (param) {
    case 0:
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
        *var = joinAveTextHandler(own, (u16)param + JOIN_AVENUE_PARAM_VALUE, NULL);
        break;
    case JOIN_AVENUE_OWN_SHOP_ID:
        *var = JoinAvenuePerson_GetShopId(own, GetGameDataPlayerInfo(gameData));
        break;
    case JOIN_AVENUE_OWN_MAX_LEVEL_WEEK:
        *var = JoinAvenueSystem_GetMaxLevelWeek(sys);
        break;
    case JOIN_AVENUE_OWN_UNLOCK:
        *var = JoinAvenueSystem_GetUnlock(sys, gameData);
        break;
    case JOIN_AVENUE_OWN_UNK_DC_13:
        *var = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNK_DC_13, 0);
        break;
    case JOIN_AVENUE_OWN_SHOP_KIND_5_UNLOCKED:
        *var = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_UNLOCKED_6, 0);
        break;
    case JOIN_AVENUE_OWN_SEASON:
        *var = JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_SEASON, 0);
        break;
    case JOIN_AVENUE_OWN_IS_FULL:
        *var = JoinAvenueSystem_IsFull(sys);
        break;
    case JOIN_AVENUE_OWN_ALL_SHOPS_MAX_LEVEL:
        *var = JoinAvenueSystem_AreAllShopsMaxLevel(sys);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_StartSceneAnim(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    JoinAvenueField_StartSceneAnim(field, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_IsSceneAnimDone(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    u16 animation;
    u16 *var;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    animation = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    *var = JoinAvenueField_IsSceneAnimDone(field, animation);
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_EndSceneAnim(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    JoinAvenueField_EndSceneAnim(field, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_AddEntryOrRecord(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    JoinAvenueSystem *sys;
    HeapID heapId;
    PlayerInfo *playerInfo;
    u16 mode;
    u16 shopKind;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    sys = JoinAvenueSystem_Get(field);
    heapId = Field_GetHeapID(field);
    playerInfo = GetGameDataPlayerInfo(gameData);
    mode = ScriptReadAny(vm, env);
    shopKind = ScriptReadAny(vm, env);
    JoinAvenueSystem_AddEntryOrRecord(sys, playerInfo, mode, shopKind, heapId);
    if (shopKind <= 1) {
        JoinAvenueField_MarkPeopleChanged(field);
    }
    return FALSE;
}

static BOOL JoinAvenueCommand_UpdateRecords(VM *vm, void *data) {
    FieldScriptEnv *env = data;
    ScriptWork *arg = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    Field *field = GSYS_GetField(gsys);
    JoinAvenueSystem *sys = JoinAvenueSystem_Get(field);
    void **ptr = ScriptWork_GetUserHeapPtr(arg);
    HeapID heapId = Field_GetHeapID(field);
    JoinAvenueRecordsWork *work = *ptr;
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(field);
    WordSet *wordSet = ScriptWork_GetWordSet(arg);

    switch (work->state) {
    case JOIN_AVENUE_RECORDS_STATE_CREATE:
        work->window = JoinAvenueRecords_CreateWindow(messageBGSystem, heapId);
        work->state++;
        break;
    case JOIN_AVENUE_RECORDS_STATE_PRINT:
        JoinAvenueWork_UpdateRecords(GameData_GetJoinAvenueWork(gameData), GameData_GetSaveControl(gameData));
        JoinAvenueRecords_PrintPage(work->window, JoinAvenueSystem_GetOccupants(sys), messageBGSystem, wordSet,
                                    gameData, work->page, heapId);
        work->state++;
        break;
    case JOIN_AVENUE_RECORDS_STATE_WAIT_PRINT:
        if (MessageBGPrinter_IsMessageWindowTransDone(work->window)) {
            GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(MessageBGPrinter_GetMessageWindowBmpWindow(work->window)));
            work->state++;
        }
        break;
    case JOIN_AVENUE_RECORDS_STATE_INPUT:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GFL_SoundSEPlay(1361);
            work->state = JOIN_AVENUE_RECORDS_STATE_CLOSE;
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            GFL_SoundSEPlay(1352);
            work->page++;
            work->page %= 9;
            work->state = JOIN_AVENUE_RECORDS_STATE_PRINT;
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            GFL_SoundSEPlay(1352);
            work->page--;
            work->page = work->page < 0 ? 8 : work->page;
            work->state = JOIN_AVENUE_RECORDS_STATE_PRINT;
        }
        break;
    case JOIN_AVENUE_RECORDS_STATE_CLOSE:
        MessageBGPrinter_ClearMessageWindow(work->window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(MessageBGPrinter_GetMessageWindowBmpWindow(work->window)));
        MessageBGPrinter_DeleteMessageWindow(work->window);
        work->state++;
        break;
    case JOIN_AVENUE_RECORDS_STATE_FINISH:
        *work->var = work->page;
        GFL_HeapFree(work);
        *ptr = NULL;
        return TRUE;
    }
    return FALSE;
}

// Shows the avenue's records, from the page, and sets a variable to the page it closes on
BOOL ScriptCommand_JoinAvenue_ShowRecords(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field;
    HeapID heapId;
    void **ptr;
    u16 page;
    u16 *var;
    JoinAvenueRecordsWork *work;

    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    JoinAvenueSystem_GetSlots(JoinAvenueSystem_Get(field));
    heapId = Field_GetHeapID(field);
    ptr = ScriptWork_GetUserHeapPtr(data);
    page = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    work = GFL_HeapAllocate(heapId, sizeof(JoinAvenueRecordsWork), TRUE, "scrcmd_resort.c", 2716);
    work->page = page;
    work->var = var;
    *ptr = work;
    VM_SetNativeCallback(vm, JoinAvenueCommand_UpdateRecords);
    return TRUE;
}

BOOL ScriptCommand_JoinAvenue_AddRecordPerson(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    JoinAvenueSystem *sys;
    JoinAvenuePeople *people;
    void *datas;
    u16 zoneId;
    u32 index;
    u16 *var;
    JoinAvenuePersonSource key;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    sys = JoinAvenueSystem_Get(field);
    people = JoinAvenueCommand_GetPeople(field);
    datas = JoinAvenueSystem_GetDatas(sys);
    zoneId = Field_GetPlayerStateZoneID(field);
    index = ScriptReadAny(vm, env);
    var = ScriptReadVar(vm, env);
    MI_CpuFill8(&key, 0, sizeof(key));
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
        key.data = JoinAvenueDatas_Get(datas, JOIN_AVENUE_DATA_RECORD, index);
        key.zone = JoinAvenueLayout_GetZoneIndex(zoneId);
        *var = (u16)JoinAvenuePerson_GetParam(JoinAvenuePeople_AddAtEmptySlot(people, &key), JOIN_AVENUE_PARAM_SLOT,
                                              NULL) +
               80;
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_JoinAvenue_RecreatePeople(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    Field *field;
    void *datas;
    JoinAvenuePeople *people;
    u32 index;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    datas = JoinAvenueSystem_GetDatas(JoinAvenueSystem_Get(field));
    people = JoinAvenueCommand_GetPeople(field);
    index = ScriptReadAny(vm, env);
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        JoinAvenuePeople_Recreate(
            people, JoinAvenuePeople_FindByJoinAvenuePerson(people, JoinAvenueData_GetPerson(JoinAvenueDatas_Get(
                                                                        datas, JOIN_AVENUE_DATA_OCCUPANT, index))));
        break;
    case JOIN_AVENUE_RECREATE_RECORD_PEOPLE: {
        u32 i;

        for (i = 0; i < JoinAvenuePeople_GetCount(people); i++) {
            JoinAvenueFieldPerson *person = JoinAvenuePeople_GetByIndex(people, i);

            if (person != NULL &&
                JoinAvenuePerson_GetAttribute(person, JOIN_AVENUE_PERSON_ATTRIBUTE_TYPE) == JOIN_AVENUE_PERSON_RECORD) {
                JoinAvenuePeople_Recreate(people, person);
            }
        }
        break;
    }
    }
    return FALSE;
}

static JoinAvenuePeople *JoinAvenueCommand_GetPeople(Field *field) {
    JoinAvenuePeople *people = NULL;

    if (Field_CheckGimmickWorkPassword(field, 0)) {
        return JoinAvenueField0_GetPeople(field);
    }
    if (Field_CheckGimmickWorkPassword(field, 1)) {
        people = JoinAvenueField_GetPeople(field);
    }
    return people;
}

// The UID of the script's actor
static u16 JoinAvenueCommand_GetActorUID(FieldScriptEnv *env) {
    return GetActorUID(ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env)));
}

static JoinAvenueNPC *JoinAvenueCommand_GetNPC(Field *field) {
    void *npc;

    if (Field_CheckGimmickWorkPassword(field, 1)) {
        return JoinAvenueField_GetNPC(field);
    }
    npc = NULL;
    if (Field_CheckGimmickWorkPassword(field, 0)) {
        npc = JoinAvenueField0_GetNPC(field);
    }
    return npc;
}

// Changes an effort value, keeping it to 252 and the total to 510, or returns -1 if it can't change
static int JoinAvenueCommand_ApplyEffortChange(int value, int others, int change) {
    if (value == 0 && change < 0) {
        return -1;
    }
    if (value == 255 && change > 0) {
        return -1;
    }
    if (value + others >= 510 && change > 0) {
        return -1;
    }
    if (value >= 252 && change > 0) {
        return -1;
    }
    if (value + change >= 252) {
        change = 252 - value;
    }
    value += change;
    if (value < 0) {
        value = 0;
    }
    if (value + others > 510) {
        value = 510 - others;
    }
    return value;
}
