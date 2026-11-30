#ifndef POKEBW2_SYSTEM_GAME_GAME_RECORD_H
#define POKEBW2_SYSTEM_GAME_GAME_RECORD_H

#include "types.h"
#include "struct_decls.h"

// RecordSave is the block that getRecordBlkAddress returns. The encrypted records that GameData_GetRecords returns
// are GameRecords: the counters of the first 0x47 records are words, and those of the rest halfwords. All but the
// first are encrypted, with the sum of them as the seed

#define RECORD_COUNT_WORD 0x47
#define RECORD_COUNT 0xa7

// The battle counters used by the link-battle result screens
enum {
    GAME_RECORD_UNION_BATTLES = 13,
    GAME_RECORD_UNION_WINS = 14,
    GAME_RECORD_UNION_LOSSES = 15,
    GAME_RECORD_WIFI_BATTLES = 17,
    GAME_RECORD_WIFI_WINS = 18,
    GAME_RECORD_WIFI_LOSSES = 19,
    GAME_RECORD_WIFI_DRAWS = 20,
    GAME_RECORD_IR_BATTLES = 37,
    GAME_RECORD_IR_WINS = 38,
    GAME_RECORD_IR_LOSSES = 39,
};

struct GameRecords {
    u32 words[RECORD_COUNT_WORD];
    u16 halfwords[RECORD_COUNT - RECORD_COUNT_WORD];
    u16 checksum;
    u16 seedHigh;
};

#define BATTLEMATCH_MAC_ADDRESS_SIZE 6
#define LIVEMATCH_COUNT_MAX 0xff
#define LIVEMATCH_OPPONENT_MAX 10

// The counts of the live competition's results, for LiveMatchData_GetCount and LiveMatchData_AddCount
enum {
    // The battles played, which is also the number of opponents met
    LIVEMATCH_COUNT_PLAYED,
    LIVEMATCH_COUNT_WON,
    LIVEMATCH_COUNT_LOST,
    // Never written: a live match counts only the played, won and lost (a draw only adds to played)
    LIVEMATCH_COUNT_UNK3,
    LIVEMATCH_COUNT_TYPE_COUNT,
};

// What the live competition keeps of an opponent, for LiveMatchData_SetOpponentParam: how many of the opponent's
// Pokémon were left at the end, and the percentage of their HP
enum {
    LIVEMATCH_OPPONENT_PARAM_ALIVE,
    LIVEMATCH_OPPONENT_PARAM_HP_PERCENT,
    LIVEMATCH_OPPONENT_PARAM_COUNT,
};

// An opponent of the live competition
typedef struct {
    u8 macAddress[BATTLEMATCH_MAC_ADDRESS_SIZE];
    u8 params[LIVEMATCH_OPPONENT_PARAM_COUNT];
} LiveMatchOpponent;

// The results of the live competition (livematch_savedata.c)
struct LiveMatchData {
    // The console the competition was entered on
    u8 macAddress[BATTLEMATCH_MAC_ADDRESS_SIZE];
    u8 counts[LIVEMATCH_COUNT_TYPE_COUNT];
    // A ring of the last opponents
    LiveMatchOpponent opponents[LIVEMATCH_OPPONENT_MAX];
}; // size: 0x5a

// The battle types that the random matches keep results for: single, double, triple, rotation and shooter
#define RANDOM_MATCH_BATTLE_TYPE_MAX 5
#define RANDOM_MATCH_VALUE_MAX 0xffff

// The results that the random matches and the Wi-Fi competition keep, for the index of RndMatchData_GetParam: the
// Free mode's of each battle type, then the Rating mode's, then the Wi-Fi competition's
enum {
    RANDOM_MATCH_RECORD_FREE,
    RANDOM_MATCH_RECORD_RATING = RANDOM_MATCH_RECORD_FREE + RANDOM_MATCH_BATTLE_TYPE_MAX,
    RANDOM_MATCH_RECORD_COMPETITION = RANDOM_MATCH_RECORD_RATING + RANDOM_MATCH_BATTLE_TYPE_MAX,
    RANDOM_MATCH_RECORD_MAX,
};

// The fields of a result, for the field of RndMatchData_GetParam
enum {
    RANDOM_MATCH_FIELD_RATING,
    RANDOM_MATCH_FIELD_WINDOW,
    RANDOM_MATCH_FIELD_LOSE,
    RANDOM_MATCH_FIELD_COUNT,
};

// The results of the random matches and the Wi-Fi competition (rndmatch_savedata.c)
struct RndMatchData {
    u16 values[RANDOM_MATCH_RECORD_MAX][RANDOM_MATCH_FIELD_COUNT];
};

// Block 0x3b (battlematch_savedata.c)
struct RecordSave {
    /* 0x00 */ LiveMatchData liveMatch;
    /* 0x5a */ RndMatchData rndMatch;
    // The console and the time, in seconds, a match was started at, and whether it is still in progress
    /* 0x9c */ u8 macAddress[BATTLEMATCH_MAC_ADDRESS_SIZE];
    /* 0xa2 */ u8 matchInProgress;
    // Set while a Random Matchup's result is still to be taken at the Pokémon Center
    /* 0xa3 */ u8 matchResultPending;
    /* 0xa4 */ s64 matchSeconds;
}; // size: 0xac

// The size of the records
u32 GameRecords_GetSize(void);
void initTrainerCardInfoBlk(GameRecords *records);
void EncryptRecordStorage(GameRecords *records, u32 id);
void DecryptRecordStorage(GameRecords *records, u32 id);
u32 GetRecordCounter(GameRecords *records, int id);
u32 SetRecordCounter(GameRecords *records, int id, u32 value);
u32 GetRecordCounterMax(u32 id);
// Sets a record to value, or to its maximum
u32 RecordSet(GameRecords *records, u32 id, u32 value);

// Clears the flag that is set, with the console's MAC address and the time, while a match is in progress
void RecordSave_ClearMatchInProgress(RecordSave *record);
// Sets that flag again, with the console's MAC address and the time
void RecordSave_UpdateMatchSeconds(RecordSave *record);

u32 RecordAddOne(GameRecords *records, u32 id);
u32 RecordGet(GameRecords *records, u32 id);
u32 RecordAdd(GameRecords *records, u32 id, u32 value);
// Sets a record to value if that is higher, up to the record's maximum
u32 RecordSetIfHigher(GameRecords *records, u32 id, u32 value);
// The Trial House's best rank and best points
void RecordSetTrialHouseRank(GameRecords *records, u8 rank);
// The Battle Test rank
u8 RecordGetTrialHouseRank(GameRecords *records);
// Record 0x7c
u32 RecordGetTrialHousePoints(GameRecords *records);
void RecordFinishDay(GameRecords *records);
void RecordSetTrialHousePoints(GameRecords *records, u32 points);
// The block's size and its initial state
u32 RecordSave_GetSize(void);
void RecordSave_Init(RecordSave *record);
// The same as getRecordBlkAddress, which save/save_control.h declares
RecordSave *SaveControl_GetRecordSave(SaveControl *save);
// The results of the random matches
RndMatchData *RecordSave_GetRndMatchData(RecordSave *record);
void RecordSave_SetMatchInProgress(RecordSave *record);
u8 RecordSave_IsMatchInProgress(RecordSave *record);
u32 RecordSave_IsMacAddressSame(RecordSave *record);
u32 RecordSave_IsMatchTimedOut(RecordSave *record);
void RecordSave_SetMatchResultPending(RecordSave *record, u32 value);
u8 RecordSave_IsMatchResultPending(RecordSave *record);
// The results of the random matches and the Wi-Fi competition, which the competition cards read, and the live
// competition's
RndMatchData *RecordSave_GetRndMatch(RecordSave *record);
LiveMatchData *RecordSave_GetLiveMatch(RecordSave *record);

// livematch_savedata.c, whose other functions app/livebattlematch_flow.h declares. A count of the live competition's
// results (a LIVEMATCH_COUNT_*)
u32 LiveMatchData_GetCount(LiveMatchData *data, u32 index);

// rndmatch_savedata.c
void RndMatchData_Init(RndMatchData *results);
// A field (a RNDMATCH_FIELD_*) of a result (a RNDMATCH_RECORD_*)
u16 RndMatchData_GetParam(RndMatchData *results, u32 index, u32 field);
// Sets a field of a result, from 0 to 0xffff
void RndMatchData_SetParam(RndMatchData *results, u32 index, u32 field, s32 value);
// Adds 1 to a field of a result, up to 0xffff
void RndMatchData_IncParam(RndMatchData *results, u32 index, u32 field);

#endif // POKEBW2_SYSTEM_GAME_GAME_RECORD_H
