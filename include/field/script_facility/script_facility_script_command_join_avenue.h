#ifndef POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_JOIN_AVENUE_H
#define POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_JOIN_AVENUE_H

#include "types.h"
#include "struct_decls.h"

// The commands of the Join Avenue's script plugin (plugin 8), which JOIN_AVENUE_SCRIPT_COMMANDS lists. Overlay 59's
// scrcmd_resort.c and scrcmd_medalinfo.c have them, and while the shops are open, overlay 60 takes overlay 59's place
// and runs its own command from the first entry's address

// The established queries of ScriptCommand_JoinAvenue_GetValue; gaps keep their original script values.
enum {
    JOIN_AVENUE_VALUE_ACTOR_UID = 0,
    JOIN_AVENUE_VALUE_CAN_CHANGE_SHOP = 2,
    JOIN_AVENUE_VALUE_RAFFLE_SHOP_ITEM = 3,
    JOIN_AVENUE_VALUE_NO_OCCUPANTS = 6,
    JOIN_AVENUE_VALUE_PERSON_SHOP_KIND = 8,
    JOIN_AVENUE_VALUE_SHOP_FLAG = 9,
    JOIN_AVENUE_VALUE_ALL_OCCUPANTS = 10,
    JOIN_AVENUE_VALUE_CURRENT_SHOP_KIND = 11,
    JOIN_AVENUE_VALUE_HAS_MEDAL = 13,
    JOIN_AVENUE_VALUE_RECENT_ACTIVITY_COUNT = 15,
    JOIN_AVENUE_VALUE_RANK_COMPARISON = 16,
    JOIN_AVENUE_VALUE_SHOP_KIND_0_RECORD_GENDER = 35,
    JOIN_AVENUE_VALUE_SHOP_KIND_2_RECORD_GENDER = 36,
    JOIN_AVENUE_VALUE_SHOP_KIND_0_RECORD_INDEX = 37,
    JOIN_AVENUE_VALUE_SHOP_KIND_2_RECORD_INDEX = 38,
    JOIN_AVENUE_VALUE_DATA_INDEX = 40,
    JOIN_AVENUE_VALUE_PERSON_TYPE = 41,
    JOIN_AVENUE_VALUE_IS_ENTRY_SHOP_KIND_5 = 60,
    JOIN_AVENUE_VALUE_OCCUPANT_COUNT = 64,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_0 = 17,
    JOIN_AVENUE_VALUE_OCCUPANT_0_PRESENT = 25,
    JOIN_AVENUE_VALUE_OCCUPANT_0_ACTOR_UID = 44,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_1 = 18,
    JOIN_AVENUE_VALUE_OCCUPANT_1_PRESENT = 26,
    JOIN_AVENUE_VALUE_OCCUPANT_1_ACTOR_UID = 45,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_3 = 19,
    JOIN_AVENUE_VALUE_OCCUPANT_2_PRESENT = 27,
    JOIN_AVENUE_VALUE_OCCUPANT_2_ACTOR_UID = 46,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_2 = 20,
    JOIN_AVENUE_VALUE_OCCUPANT_3_PRESENT = 28,
    JOIN_AVENUE_VALUE_OCCUPANT_3_ACTOR_UID = 47,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_4 = 21,
    JOIN_AVENUE_VALUE_OCCUPANT_4_PRESENT = 29,
    JOIN_AVENUE_VALUE_OCCUPANT_4_ACTOR_UID = 48,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_5 = 22,
    JOIN_AVENUE_VALUE_OCCUPANT_5_PRESENT = 30,
    JOIN_AVENUE_VALUE_OCCUPANT_5_ACTOR_UID = 49,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_6 = 23,
    JOIN_AVENUE_VALUE_OCCUPANT_6_PRESENT = 31,
    JOIN_AVENUE_VALUE_OCCUPANT_6_ACTOR_UID = 50,
    JOIN_AVENUE_VALUE_HAS_SHOP_KIND_7 = 24,
    JOIN_AVENUE_VALUE_OCCUPANT_7_PRESENT = 32,
    JOIN_AVENUE_VALUE_OCCUPANT_7_ACTOR_UID = 51,
};

// How ScriptCommand_JoinAvenue_MakeData converts the current person.
enum {
    JOIN_AVENUE_MAKE_DATA_OCCUPANT = 0,
    JOIN_AVENUE_MAKE_DATA_RECORD = 1,
    JOIN_AVENUE_MAKE_DATA_OCCUPANT_MOVE_PLAYER = 2,
};

// Visibility actions of ScriptCommand_JoinAvenue_HideActors.
enum {
    JOIN_AVENUE_HIDE_ACTORS_EXCEPT_SCRIPT_PERSON = 0,
    JOIN_AVENUE_HIDE_ACTORS_ALL_OVERLAPPING = 1,
    JOIN_AVENUE_HIDE_ACTORS_RESTORE = 2,
    JOIN_AVENUE_HIDE_ACTORS_PEOPLE = 3,
    JOIN_AVENUE_HIDE_ACTORS_CAMERA_FILTERED = 4,
};

// The visit operations selected by ScriptCommand_JoinAvenue_Visit.
enum {
    JOIN_AVENUE_VISIT_CHECK = 0,
    JOIN_AVENUE_VISIT_SCALE_POINTS = 1,
    JOIN_AVENUE_VISIT_ROLL_ACCEPTANCE = 2,
    JOIN_AVENUE_VISIT_GET_MESSAGE = 3,
    JOIN_AVENUE_VISIT_CHOOSE_GROUP = 4,
    JOIN_AVENUE_VISIT_MARK_MET = 5,
};

// The established avenue/player selectors. Selectors 0 to 15 index the saved player values.
enum {
    JOIN_AVENUE_OWN_SHOP_ID = 16,
    JOIN_AVENUE_OWN_SEASON = 17,
    JOIN_AVENUE_OWN_UNOPENED = 18,
    JOIN_AVENUE_OWN_MAX_LEVEL_WEEK = 19,
    JOIN_AVENUE_OWN_UNLOCK = 20,
    JOIN_AVENUE_OWN_CONFIRM_UNLOCK = 21,
    // JOIN_AVENUE_INFO_UNK_DC_13, which no script sets and whose one reader drops it
    JOIN_AVENUE_OWN_UNK_DC_13 = 22,
    JOIN_AVENUE_OWN_ENTER_EVENT_MODE = 23,
    JOIN_AVENUE_OWN_BUBBLES_ACTIVE = 24,
    JOIN_AVENUE_OWN_SHOP_KIND_5_UNLOCKED = 25,
    JOIN_AVENUE_OWN_PARENT_ACTOR = 26,
    JOIN_AVENUE_OWN_IS_FULL = 27,
    JOIN_AVENUE_OWN_ALL_SHOPS_MAX_LEVEL = 28,
};

// NPC text queries: TEXT_0 begins at column 7; the second group adds 59 to the message ID.
enum {
    JOIN_AVENUE_NPC_VALUE_ACTOR_UID = 0,
    JOIN_AVENUE_NPC_VALUE_ACTOR_INDEX = 1,
    JOIN_AVENUE_NPC_VALUE_QUESTION = 2,
    JOIN_AVENUE_NPC_VALUE_CHOICE_COUNT = 3,
    JOIN_AVENUE_NPC_VALUE_QUESTION_INDEX = 33,
    JOIN_AVENUE_NPC_VALUE_CHOICE_0 = 4,
    JOIN_AVENUE_NPC_VALUE_RUMOR_0 = 16,
    JOIN_AVENUE_NPC_VALUE_CHOICE_1 = 5,
    JOIN_AVENUE_NPC_VALUE_RUMOR_1 = 17,
    JOIN_AVENUE_NPC_VALUE_CHOICE_2 = 6,
    JOIN_AVENUE_NPC_VALUE_RUMOR_2 = 18,
    JOIN_AVENUE_NPC_VALUE_CHOICE_3 = 7,
    JOIN_AVENUE_NPC_VALUE_RUMOR_3 = 19,
    JOIN_AVENUE_NPC_VALUE_CHOICE_4 = 8,
    JOIN_AVENUE_NPC_VALUE_RUMOR_4 = 20,
    JOIN_AVENUE_NPC_VALUE_CHOICE_5 = 9,
    JOIN_AVENUE_NPC_VALUE_RUMOR_5 = 21,
    JOIN_AVENUE_NPC_VALUE_CHOICE_6 = 10,
    JOIN_AVENUE_NPC_VALUE_RUMOR_6 = 22,
    JOIN_AVENUE_NPC_VALUE_CHOICE_7 = 11,
    JOIN_AVENUE_NPC_VALUE_RUMOR_7 = 23,
    JOIN_AVENUE_NPC_VALUE_CHOICE_8 = 12,
    JOIN_AVENUE_NPC_VALUE_RUMOR_8 = 24,
    JOIN_AVENUE_NPC_VALUE_CHOICE_9 = 13,
    JOIN_AVENUE_NPC_VALUE_RUMOR_9 = 25,
    JOIN_AVENUE_NPC_VALUE_CHOICE_10 = 14,
    JOIN_AVENUE_NPC_VALUE_RUMOR_10 = 26,
    JOIN_AVENUE_NPC_VALUE_CHOICE_11 = 15,
    JOIN_AVENUE_NPC_VALUE_RUMOR_11 = 27,
    JOIN_AVENUE_NPC_VALUE_FIRST_GREETING = 28,
    JOIN_AVENUE_NPC_VALUE_MENU_GREETING = 29,
    JOIN_AVENUE_NPC_VALUE_ANSWER_REACTION = 30,
    JOIN_AVENUE_NPC_VALUE_MORE_RUMORS_PROMPT = 31,
    JOIN_AVENUE_NPC_VALUE_NO_RUMORS = 32,
};

// A removal uses the script's selected person rather than a data range.
#define JOIN_AVENUE_REMOVE_CURRENT_PERSON 255

// After the eight occupant indices, recreates all record people.
enum {
    JOIN_AVENUE_RECREATE_RECORD_PEOPLE = 8,
};

BOOL ScriptCommand_JoinAvenue_StartTalk(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_EndTalk(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_GetValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_GetScriptValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_MakeData(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetWord(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_RemovePerson(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SaveShopId(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_RaffleShopItem(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetFriendship(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_RaiseLevel(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_ChangeEffortValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_ShortenEggSteps(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetShopFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_PayAndSetShopFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_GetPersonVisit(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_AddShopExperience(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_AddPopularity(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetOccupantsLocked(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_HideActors(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_Visit(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_CheckRank100Unlock(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_NameEntry(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_MarkRaffled(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_GetNPCValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetOccupantWords(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetNPCWord(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_DescribeOccupant(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_GetGoodsValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_SetOwnValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_GetOwnValue(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_StartSceneAnim(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_IsSceneAnimDone(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_EndSceneAnim(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_AddEntryOrRecord(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_ShowRecords(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_AddRecordPerson(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenue_RecreatePeople(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Medalinfo_ShowMedalInfo(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_JOIN_AVENUE_H
