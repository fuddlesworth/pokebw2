#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_NET_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_NET_H

#include "types.h"
#include "dwc/competition.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "wifi/battle_match/battle_match_link.h"

// The high number every sync of the Wi-Fi battles pairs with its own
#define WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH 36

enum {
    WIFI_BATTLE_MATCH_SYNC_REPORT_SESSION = 1,
    WIFI_BATTLE_MATCH_SYNC_REPORT_INTENTION = 2,
    WIFI_BATTLE_MATCH_SYNC_REPORT_INFO = 3,
    WIFI_BATTLE_MATCH_SYNC_REPORT_START = 4,
    WIFI_BATTLE_MATCH_SYNC_REPORT_END = 5,
    WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED = 15,
    // The party exchange: before the link is made, once it is, once the parties are taken and once it is gone
    WIFI_BATTLE_MATCH_SYNC_EXCHANGE_START = 16,
    WIFI_BATTLE_MATCH_SYNC_EXCHANGE_LINKED = 17,
    WIFI_BATTLE_MATCH_SYNC_EXCHANGE_PARTIES_TAKEN = 18,
    WIFI_BATTLE_MATCH_SYNC_EXCHANGE_UNLINKED = 19,
    WIFI_BATTLE_MATCH_SYNC_CONNECTED_PLAYERS = 20,
    WIFI_BATTLE_MATCH_SYNC_VALIDATED_PLAYERS = 21,
    WIFI_BATTLE_MATCH_SYNC_MATCH_READY = 22,
    WIFI_BATTLE_MATCH_SYNC_TEAM_DOWNLOADED = 23,
    WIFI_BATTLE_MATCH_SYNC_DISCONNECT = 24,
};

enum {
    WIFI_BATTLE_MATCH_POKEMON_VALIDATION_OK = 0,
};

// Overlay 260's wifibattlematch_net.c (named by its embedded string): the net part of the Wi-Fi battle competitions.
// It manages matchmaking, peer messages, competition reports and server requests

typedef struct WifiBattleMatchNet WifiBattleMatchNet;

// What the machines' and the requests' main functions return: 0 while they run, 1 once done and 2 when they failed.
// The HTTP requests and the check of Pokémon return 3 when the server answered with an error
enum {
    WIFI_BATTLE_MATCH_NET_RUNNING,
    WIFI_BATTLE_MATCH_NET_SUCCESS,
    WIFI_BATTLE_MATCH_NET_FAILED,
    WIFI_BATTLE_MATCH_NET_SERVER_ERROR,
};

// What WifiBattleMatchNet_DownloadMain returns: 0 while it runs, 1 once the file is in, 2 when there was no file or
// its CRC was wrong, and 3 on an error
enum {
    WIFI_BATTLE_MATCH_DOWNLOAD_RUNNING,
    WIFI_BATTLE_MATCH_DOWNLOAD_SUCCESS,
    WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE,
    WIFI_BATTLE_MATCH_DOWNLOAD_ERROR,
};

// How an error ends for the player, as WifiBattleMatchNet_CheckError returns it: nothing, the Wi-Fi connection lost,
// the competition failed or the game's network error. They are what DWCWrapperCommon_CheckError and the error
// converters answer
typedef enum {
    WIFI_BATTLE_MATCH_RESULT_OK,
    WIFI_BATTLE_MATCH_RESULT_DISCONNECTED,
    WIFI_BATTLE_MATCH_RESULT_FAILED,
    WIFI_BATTLE_MATCH_RESULT_NET_ERROR,
    WIFI_BATTLE_MATCH_RESULT_TIMEOUT,
} WifiBattleMatchNetResult;

// The modes of WifiBattleMatchNet_StartMatch, which are the value of the matching key "mod": the Wi-Fi competition's
// and the rating battle's match on the players' ratings, disconnects and cup, and the free battle's takes anybody.
// Mode 1 asserts. WifiBattleMatchNet_StartReport's kind is the competition's or the rating battle's
enum {
    WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION,
    WIFI_BATTLE_MATCH_MATCH_MODE_UNUSED,
    WIFI_BATTLE_MATCH_MATCH_MODE_RATING,
    WIFI_BATTLE_MATCH_MATCH_MODE_FREE,
};

// The rules of a battle, the matching key "rul" and the format of a report: the report of each has the fields of its
// numbers of wins and losses and of its rating
enum {
    WIFI_BATTLE_MATCH_RULE_SINGLE,
    WIFI_BATTLE_MATCH_RULE_DOUBLE,
    WIFI_BATTLE_MATCH_RULE_TRIPLE,
    WIFI_BATTLE_MATCH_RULE_ROTATION,
    WIFI_BATTLE_MATCH_RULE_SHOOTER,
};

// The reports of WifiBattleMatchNet_StartReport: the one when a battle starts, and the one with its result
enum {
    WIFI_BATTLE_MATCH_REPORT_MODE_START,
    WIFI_BATTLE_MATCH_REPORT_MODE_RESULT,
};

// What WifiBattleMatchNet_StartPokemonCheck checks: one Pokémon's data, or a PokemonParty
enum {
    WIFI_BATTLE_MATCH_POKEMON_CHECK_ONE,
    WIFI_BATTLE_MATCH_POKEMON_CHECK_PARTY,
};

// What a player offers in a match, which is sent to the other player whole
typedef struct {
    const GSLoginCertificate *certificate;
    SCIReport *connection;
    u8 sessionId[0x28];
    u8 connectionId[0x28];
    // Sc_SetPlayer accepts this buffer, but its retained implementation never reads it.
    u8 authHash[0x10];
} WifiBattleMatchNetInfo;

// What overlay 290 shares with this file: the player's ID in the Sake database, the player's side and the other
// player's
struct WifiBattleMatchNetData {
    s32 sake_recordID;
    WifiBattleMatchNetInfo mine;
    WifiBattleMatchNetInfo theirs;
};

// What the matching of two players is looking for: the rating, the disconnects, the cup and the number of matches
typedef struct {
    s32 rating;
    s32 disconnects;
    s32 cup;
    s32 matches;
} WifiBattleMatchNetKeys;

// The check of a team that the server answers: its status, the result of each Pokémon and the signature
typedef struct {
    u8 status;
    u32 result[6];
    u8 signature[0x80];
} WifiBattleMatchNetCheck;

// The fields of the arena's table, by the number that WifiBattleMatchNet_GetArenaFieldName gives their names for
// 1, 2 and 5 to 8 are unused
typedef enum {
    ARENA_FIELD_NONE = 0,
    ARENA_DISCONNECTS_COUNTER = 3,
    ARENA_COMPLETE_MATCHES_COUNTER = 4,
    ARENA_NUMBER_SINGLE_WIN = 9,
    ARENA_NUMBER_SINGLE_LOSE = 10,
    ARENA_NUMBER_DOUBLE_LOSE = 11,
    ARENA_NUMBER_DOUBLE_WIN = 12,
    ARENA_NUMBER_ROTATE_WIN = 13,
    ARENA_NUMBER_ROTATE_LOSE = 14,
    ARENA_NUMBER_TRIPLE_WIN = 15,
    ARENA_NUMBER_TRIPLE_LOSE = 16,
    ARENA_NUMBER_SHOOTER_WIN = 17,
    ARENA_NUMBER_SHOOTER_LOSE = 18,
    ARENA_ELO_RATING_1V1_SINGLE = 19,
    ARENA_ELO_RATING_1V1_DOUBLE = 20,
    ARENA_ELO_RATING_1V1_ROTATE = 21,
    ARENA_ELO_RATING_1V1_TRIPLE = 22,
    ARENA_ELO_RATING_1V1_SHOOTER = 23,
    ARENA_CHEATS_COUNTER = 24,
    ARENA_ELO_RATING_MAXIMUM_STAT = 25,
    ARENA_ELO_RATING_MINIMUM_STAT = 26,
    ARENA_SCORE_WEIGHT_NORMAL = 27,
    ARENA_FLOOR_MODIFIER = 28,
    ARENA_INTERMED_MODIFIER = 29,
    ARENA_ADVANCED_MODIFIER = 30,
    ARENA_MASTER_MODIFIER = 31,
    ARENA_RATING_DIFF_HIGH = 32,
    ARENA_RATING_DIFF_LOW = 33,
    ARENA_NUMBER_WINLOSE_COUNTER_MINIMUM_STAT = 34,
    ARENA_INITIAL_RATING = 35,
    ARENA_ELO_RATING_1V1_WIFICUP = 36,
    ARENA_NUMBER_WIFICUP_WIN = 37,
    ARENA_NUMBER_WIFICUP_LOSE = 38,
    ARENA_CHEATS_WIFICUP_COUNTER = 39,
    ARENA_DISCONNECTS_WIFICUP_COUNTER = 40,
} WifiBattleMatchNetArenaField;

// The kinds of read that WifiBattleMatchNet_StartRead starts: it fills a WifiBattleMatchNetStats, a
// WifiBattleMatchNetCupStats, a record ID, the team of the Wi-Fi cup and the date of the last login
enum {
    WIFI_BATTLE_MATCH_READ_ARENA,
    WIFI_BATTLE_MATCH_READ_WIFICUP,
    WIFI_BATTLE_MATCH_READ_RECORD_ID,
    WIFI_BATTLE_MATCH_READ_WIFICUP_PARTY,
    WIFI_BATTLE_MATCH_READ_LAST_LOGIN,
};

// The kinds of record that WifiBattleMatchNet_StartWrite writes, with the data it takes: the team of the Wi-Fi cup,
// nothing (the date is the current one), nothing, and a WifiBattleMatchNetRecordData
enum {
    WIFI_BATTLE_MATCH_WRITE_WIFICUP,
    WIFI_BATTLE_MATCH_WRITE_LAST_LOGIN,
    WIFI_BATTLE_MATCH_WRITE_PROFILE,
    WIFI_BATTLE_MATCH_WRITE_RECORD_DATA,
};

// The stats of a player in the arena
typedef struct {
    s32 eloRatingDouble;
    s32 eloRatingRotate;
    s32 eloRatingShooter;
    s32 eloRatingSingle;
    s32 eloRatingTriple;
    s32 padding14;
    s32 cheatsCounter;
    s32 padding1C;
    s32 disconnectsCounter;
    s32 numberDoubleLose;
    s32 numberDoubleWin;
    s32 numberRotateLose;
    s32 numberRotateWin;
    s32 numberShooterLose;
    s32 numberShooterWin;
    s32 numberSingleLose;
    s32 numberSingleWin;
    s32 numberTripleLose;
    s32 numberTripleWin;
    s32 initialProfileId;
    s32 nowProfileId;
    s32 recordSaveIdx;
    s32 recordId;
} WifiBattleMatchNetStats;

// The stats of a player in the Wi-Fi cup, followed by the team that was registered
typedef struct {
    s32 cheatsCounter;
    s32 disconnectsCounter;
    s32 numberWin;
    s32 numberLose;
    s32 eloRating;
    s32 recordSaveIdx;
    u8 party[1];
} WifiBattleMatchNetCupStats;

// A record that the competition keeps in one of six slots
typedef struct {
    u8 data[0x50];
    u32 slot;
} WifiBattleMatchNetRecordData;

WifiBattleMatchNet *WifiBattleMatchNet_Create(WifiBattleMatchNetData *data, GameData *gameData, void *loginBuffer,
                                              HeapID heapId);
void WifiBattleMatchNet_Delete(WifiBattleMatchNet *work);
// Does nothing
void WifiBattleMatchNet_Nop(WifiBattleMatchNet *work);
// Starts a timing sync with the number, and checks whether the other machine reached it too
void WifiBattleMatchNet_StartSync(WifiBattleMatchNet *work, u32 syncId);
BOOL WifiBattleMatchNet_CheckSync(WifiBattleMatchNet *work);
// Checks the network and returns a WifiBattleMatchNetResult. deferErrorScreen leaves recoverable errors for
// the caller; reportPeerDisconnect shows the error when the other player is lost.
u32 WifiBattleMatchNet_CheckError(WifiBattleMatchNet *work, u32 deferErrorScreen, u32 reportPeerDisconnect);
// Resets the state of the machines that follow, whose main functions return WBM_NET_*
void WifiBattleMatchNet_ResetLogin(WifiBattleMatchNet *work);
u32 WifiBattleMatchNet_LoginMain(WifiBattleMatchNet *work);
// Sets the match query and its keys for the mode (WBM_MATCH_MODE_*) and the rule (WBM_RULE_*), and the machine that
// runs it; WIFI_BATTLE_MATCH_NET_SUCCESS once matched
void WifiBattleMatchNet_StartMatch(WifiBattleMatchNet *work, u32 mode, u32 modeOffset, u32 rule,
                                   const WifiBattleMatchNetKeys *keys);
u32 WifiBattleMatchNet_MatchMain(WifiBattleMatchNet *work);
void WifiBattleMatchNet_CancelMatch(WifiBattleMatchNet *work);
void WifiBattleMatchNet_ResetEnd(WifiBattleMatchNet *work);
BOOL WifiBattleMatchNet_EndMain(WifiBattleMatchNet *work);
BOOL WifiBattleMatchNet_SendCancelSearch(WifiBattleMatchNet *work);
BOOL WifiBattleMatchNet_TakeCancelSearch(WifiBattleMatchNet *work);
BOOL WifiBattleMatchNet_SendPerson(WifiBattleMatchNet *work);
BOOL WifiBattleMatchNet_TakePerson(WifiBattleMatchNet *work);
void WifiBattleMatchNet_SetOpponentNameRejected(WifiBattleMatchNet *work, u32 rejected);
// Starts a report (WBM_REPORT_MODE_*) of a kind (WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION or
// WIFI_BATTLE_MATCH_MATCH_MODE_RATING), with the battle's rule (WBM_RULE_*) and result for
// WIFI_BATTLE_MATCH_REPORT_MODE_RESULT
void WifiBattleMatchNet_StartReport(WifiBattleMatchNet *work, u32 mode, u32 kind, u32 rule,
                                    const WifiBattleMatchBattleResult *battleResult, u32 partialReport);
u32 WifiBattleMatchNet_ReportMain(WifiBattleMatchNet *work, u32 *out);
u32 WifiBattleMatchNet_GetPeerCommandCheckError(WifiBattleMatchNet *work);
// Reads the table of fields of a kind (WBM_READ_*) into out
void WifiBattleMatchNet_StartRead(WifiBattleMatchNet *work, int recordId, int kind, void *out);
u32 WifiBattleMatchNet_ReadMain(WifiBattleMatchNet *work);
// Writes a record of a kind (WBM_WRITE_*)
void WifiBattleMatchNet_StartWrite(WifiBattleMatchNet *work, int kind, void *data);
u32 WifiBattleMatchNet_WriteMain(WifiBattleMatchNet *work);
void WifiBattleMatchNet_StartCreateRecord(WifiBattleMatchNet *work);
u32 WifiBattleMatchNet_CreateRecordMain(WifiBattleMatchNet *work);
u32 WifiBattleMatchNet_GetRecordId(WifiBattleMatchNet *work);
BOOL WifiBattleMatchNet_SendPlayerInfo(WifiBattleMatchNet *work, const WifiBattleMatchPlayer *data);
BOOL WifiBattleMatchNet_TakePlayerInfo(WifiBattleMatchNet *work, void **out);
// Sends the team picked, and then is TRUE once it is sent
BOOL WifiBattleMatchNet_SendParty(WifiBattleMatchNet *work, PokemonParty *party);
// Copies the other player's team into party, and then is TRUE, once it has arrived
BOOL WifiBattleMatchNet_TakeParty(WifiBattleMatchNet *work, PokemonParty *party);
BOOL WifiBattleMatchNet_SendValidationErrors(WifiBattleMatchNet *work, const u32 *data);
BOOL WifiBattleMatchNet_TakeValidationErrors(WifiBattleMatchNet *work, u32 *out);
BOOL WifiBattleMatchNet_SendCommandCheckError(WifiBattleMatchNet *work, const void *data);
BOOL WifiBattleMatchNet_TakeCommandCheckError(WifiBattleMatchNet *work, u32 *out);
void WifiBattleMatchNet_InitDownload(WifiBattleMatchNet *work, s32 profileId);
u32 WifiBattleMatchNet_DownloadMain(WifiBattleMatchNet *work);
void WifiBattleMatchNet_GetDownload(WifiBattleMatchNet *work, TournamentEntry *dest);
void WifiBattleMatchNet_StartAccountRequest(WifiBattleMatchNet *work, HeapID heapId);
u32 WifiBattleMatchNet_AccountRequestMain(WifiBattleMatchNet *work);
void WifiBattleMatchNet_GetAccountValues(WifiBattleMatchNet *work, void *out);
void WifiBattleMatchNet_StartPostRequest(WifiBattleMatchNet *work, const void *in, HeapID heapId);
u32 WifiBattleMatchNet_PostRequestMain(WifiBattleMatchNet *work);
void WifiBattleMatchNet_StartNameCheck(WifiBattleMatchNet *work, PlayerInfo *info, u16 heapId);
BOOL WifiBattleMatchNet_NameCheckMain(WifiBattleMatchNet *work, u32 *out);
// Checks a Pokémon or a team, by the kind (WBM_POKEMON_CHECK_*)
void WifiBattleMatchNet_StartPokemonCheck(WifiBattleMatchNet *work, void *data, int kind);
u32 WifiBattleMatchNet_PokemonCheckMain(WifiBattleMatchNet *work, WifiBattleMatchNetCheck *out);
void WifiBattleMatchNet_ShowIcon(WifiBattleMatchNet *work, int show);
s32 WifiBattleMatchNet_GetGSID(WifiBattleMatchNet *work);

// wifibattlematch_net_fields.c, which follows: the names of the Sake fields. The first two give the arena's table of
// them and its length, and the next two the Wi-Fi cup's; the last gives the name of one of the numbered fields
const char **WifiBattleMatchNet_GetArenaFieldNames(void);
int WifiBattleMatchNet_GetArenaFieldCount(void);
const char **WifiBattleMatchNet_GetWifiCupFieldNames(void);
int WifiBattleMatchNet_GetWifiCupFieldCount(void);
const char *WifiBattleMatchNet_GetArenaFieldName(WifiBattleMatchNetArenaField field);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_NET_H
