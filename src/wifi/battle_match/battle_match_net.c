// The ROM names this file wifibattlematch_net.c.
#include "types.h"
#include "battle/battle_result.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "dwc/dwc.h"
#include "dwc/gdb.h"
#include "dwc/nd.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_regulation.h"
#include "system/game/game_data.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "text/system/name_input.h"
#include "text/system/wifi_error.h"
#include "wifi/battle_match/battle_match_live_battle_match_flow.h"
#include "wifi/battle_match/battle_match_net.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_nhttp_wrapper.h"

enum {
    WIFI_BATTLE_MATCH_WIFI_STATUS_CONNECTING = 0,
    WIFI_BATTLE_MATCH_WIFI_STATUS_CONNECTED = 1,
};

enum {
    WIFI_BATTLE_MATCH_GDB_STATE_ERROR = 4,
};

enum {
    WIFI_BATTLE_MATCH_GDB_ERROR_OUT_OF_MEMORY = 1,
    WIFI_BATTLE_MATCH_GDB_ERROR_SERVICE_UNAVAILABLE = 2,
    WIFI_BATTLE_MATCH_GDB_ERROR_CORE_SHUTDOWN = 3,
    WIFI_BATTLE_MATCH_GDB_ERROR_NO_LOGIN_TICKET = 4,
    WIFI_BATTLE_MATCH_GDB_ERROR_NOT_AUTHENTICATED = 5,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_INPUT = 6,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_TABLE_ID = 7,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELDS = 8,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_COUNT = 9,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_NAME = 10,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_TYPE = 11,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_VALUE = 12,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_OFFSET = 13,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_MAXIMUM = 14,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_RECORD_IDS = 15,
    WIFI_BATTLE_MATCH_GDB_ERROR_BAD_RECORD_ID_COUNT = 16,
    WIFI_BATTLE_MATCH_GDB_ERROR_UNKNOWN_ERROR = 17,
    WIFI_BATTLE_MATCH_GDB_ERROR_ALREADY_INITIALIZED = 18,
    WIFI_BATTLE_MATCH_GDB_ERROR_NOT_INITIALIZED = 19,
    // The client is in a request ("in async process") or cancelling one ("in cancel process"), Gdb's 0x14 and
    // 0x17. 21 has no producer
    WIFI_BATTLE_MATCH_GDB_ERROR_BUSY = 20,
    WIFI_BATTLE_MATCH_GDB_ERROR_DWC_ERROR = 22,
    WIFI_BATTLE_MATCH_GDB_ERROR_CANCELING = 23,
};

// 23 to 29 have cases, but the client never gives them
enum {
    WIFI_BATTLE_MATCH_GDB_RESULT_PENDING = 0,
    WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS = 1,
    WIFI_BATTLE_MATCH_GDB_RESULT_SECRET_KEY_INVALID = 2,
    WIFI_BATTLE_MATCH_GDB_RESULT_SERVICE_DISABLED = 3,
    WIFI_BATTLE_MATCH_GDB_RESULT_CONNECTION_TIMEOUT = 4,
    WIFI_BATTLE_MATCH_GDB_RESULT_CONNECTION_ERROR = 5,
    WIFI_BATTLE_MATCH_GDB_RESULT_MALFORMED_RESPONSE = 6,
    WIFI_BATTLE_MATCH_GDB_RESULT_OUT_OF_MEMORY = 7,
    WIFI_BATTLE_MATCH_GDB_RESULT_DATABASE_UNAVAILABLE = 8,
    WIFI_BATTLE_MATCH_GDB_RESULT_LOGIN_TICKET_INVALID = 9,
    WIFI_BATTLE_MATCH_GDB_RESULT_LOGIN_TICKET_EXPIRED = 10,
    WIFI_BATTLE_MATCH_GDB_RESULT_TABLE_NOT_FOUND = 11,
    WIFI_BATTLE_MATCH_GDB_RESULT_RECORD_NOT_FOUND = 12,
    WIFI_BATTLE_MATCH_GDB_RESULT_FIELD_NOT_FOUND = 13,
    WIFI_BATTLE_MATCH_GDB_RESULT_FIELD_TYPE_INVALID = 14,
    WIFI_BATTLE_MATCH_GDB_RESULT_NO_PERMISSION = 15,
    WIFI_BATTLE_MATCH_GDB_RESULT_RECORD_LIMIT_REACHED = 16,
    WIFI_BATTLE_MATCH_GDB_RESULT_ALREADY_RATED = 17,
    WIFI_BATTLE_MATCH_GDB_RESULT_NOT_RATEABLE = 18,
    WIFI_BATTLE_MATCH_GDB_RESULT_NOT_OWNED = 19,
    WIFI_BATTLE_MATCH_GDB_RESULT_FILTER_INVALID = 20,
    WIFI_BATTLE_MATCH_GDB_RESULT_SORT_INVALID = 21,
    WIFI_BATTLE_MATCH_GDB_RESULT_UNKNOWN_ERROR = 22,
    WIFI_BATTLE_MATCH_GDB_RESULT_TARGET_FILTER_INVALID = 30,
};

enum {
    WIFI_BATTLE_MATCH_HTTP_RESULT_OK = 0,
    WIFI_BATTLE_MATCH_HTTP_RESULT_SERVICE_DISCONTINUED = 6,
};

enum {
    WIFI_BATTLE_MATCH_NET_ERROR_END_CONNECTION = 2,
};

#define WIFI_BATTLE_MATCH_GAMESPY_GAME_ID 2911

enum {
    WIFI_BATTLE_MATCH_REPORT_FIELD_SINGLE_WINS = 5,
    WIFI_BATTLE_MATCH_REPORT_FIELD_SINGLE_LOSSES = 6,
    WIFI_BATTLE_MATCH_REPORT_FIELD_DOUBLE_LOSSES = 7,
    WIFI_BATTLE_MATCH_REPORT_FIELD_DOUBLE_WINS = 8,
    WIFI_BATTLE_MATCH_REPORT_FIELD_ROTATION_WINS = 9,
    WIFI_BATTLE_MATCH_REPORT_FIELD_ROTATION_LOSSES = 10,
    WIFI_BATTLE_MATCH_REPORT_FIELD_TRIPLE_WINS = 11,
    WIFI_BATTLE_MATCH_REPORT_FIELD_TRIPLE_LOSSES = 12,
    WIFI_BATTLE_MATCH_REPORT_FIELD_SHOOTER_WINS = 13,
    WIFI_BATTLE_MATCH_REPORT_FIELD_SHOOTER_LOSSES = 14,
    WIFI_BATTLE_MATCH_REPORT_FIELD_SINGLE_NON_DRAW_MATCH = 15,
    WIFI_BATTLE_MATCH_REPORT_FIELD_DOUBLE_NON_DRAW_MATCH = 16,
    WIFI_BATTLE_MATCH_REPORT_FIELD_ROTATION_NON_DRAW_MATCH = 17,
    WIFI_BATTLE_MATCH_REPORT_FIELD_TRIPLE_NON_DRAW_MATCH = 18,
    WIFI_BATTLE_MATCH_REPORT_FIELD_SHOOTER_NON_DRAW_MATCH = 19,
    WIFI_BATTLE_MATCH_REPORT_FIELD_RATING_COMMAND_CHECK_ERROR = 20,
    WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_NON_DRAW_MATCH = 21,
    WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_WINS = 22,
    WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_LOSSES = 23,
    WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_COMMAND_CHECK_ERROR = 24,
    WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_START = 25,
    WIFI_BATTLE_MATCH_REPORT_FIELD_RATING_START = 26,
};

enum {
    WIFI_BATTLE_MATCH_REPORT_PLAYER_OWN = 0,
    WIFI_BATTLE_MATCH_REPORT_PLAYER_OTHER = 1,
};

// wifibattlematch_net.c, named by its embedded string, in overlay 260: the net part of the Wi-Fi battle competitions.
// It matches two players through the Wi-Fi Connection, keeps their stats and teams in the Sake database through the
// Gdb client that follows it in the overlay (dwc/gdb.h), sends the teams from one to the other and downloads the
// competitions' files. The work is called p_work, as its assertions' texts show

// The most fields that a request on a table can have
#define WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX 0x26

// The table that the players' stats are in
#define WIFI_BATTLE_MATCH_GDB_TABLE_NAME "PlayerStats_v1"

// The commands that the two players send each other, from the first of the table
enum {
    WIFI_BATTLE_MATCH_NET_COMMAND_INFO = 0x2400,
    WIFI_BATTLE_MATCH_NET_COMMAND_PLAYER_INFO,
    WIFI_BATTLE_MATCH_NET_COMMAND_CANCEL_SEARCH,
    WIFI_BATTLE_MATCH_NET_COMMAND_PARTY,
    WIFI_BATTLE_MATCH_NET_COMMAND_VALIDATION_ERRORS,
    WIFI_BATTLE_MATCH_NET_COMMAND_COMMAND_CHECK_ERROR,
    WIFI_BATTLE_MATCH_NET_COMMAND_PERSON,
};

// The matching keys, by the number the work gives them, with their names
enum {
    WIFI_BATTLE_MATCH_MATCH_KEY_MOD,
    WIFI_BATTLE_MATCH_MATCH_KEY_RUL,
    WIFI_BATTLE_MATCH_MATCH_KEY_DEB,
    WIFI_BATTLE_MATCH_MATCH_KEY_RAT,
    WIFI_BATTLE_MATCH_MATCH_KEY_CUP,
    WIFI_BATTLE_MATCH_MATCH_KEY_DIS,
    WIFI_BATTLE_MATCH_MATCH_KEY_COUNT,
    WIFI_BATTLE_MATCH_MATCH_KEY_VER,
    WIFI_BATTLE_MATCH_MATCH_KEY_MAX,
};

// The steps of WifiBattleMatchNet_LoginMain: read the player's record ID, and create the record if there is none
enum {
    WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_READ_RECORD_ID,
    WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_READ,
    WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_CREATE_RECORD,
    WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_CREATE,
    WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_DONE,
};

// The steps of WifiBattleMatchNet_MatchMain: the query, the match, the negotiation of the two machines and their sync,
// or the end of the connection when it fails
enum {
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_START_QUERY,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_QUERY_STARTED,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_MATCH,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_NEGOTIATE,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_SYNC,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_NEGOTIATION,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END,
    WIFI_BATTLE_MATCH_MATCH_SEQUENCE_DONE,
};

// The steps of WifiBattleMatchNet_EndMain: a last sync, the disconnect error turned off, a wait and the disconnect
enum {
    WIFI_BATTLE_MATCH_END_SEQUENCE_SYNC,
    WIFI_BATTLE_MATCH_END_SEQUENCE_WAIT_SYNC,
    WIFI_BATTLE_MATCH_END_SEQUENCE_STOP_ERRORS,
    WIFI_BATTLE_MATCH_END_SEQUENCE_WAIT,
    WIFI_BATTLE_MATCH_END_SEQUENCE_DISCONNECT,
    WIFI_BATTLE_MATCH_END_SEQUENCE_DONE,
};

// The steps of WifiBattleMatchNet_ReportMain: the exchange of local and peer command-check errors, the competition
// service's start, its session and the intention to report, which the two machines share, and the report built and
// submitted, each shared step followed by a sync
enum {
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_VALUE,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_TAKE_VALUE,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_GET_CERTIFICATE,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_SESSION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_INTENTION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INTENTION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INTENTION,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_PARENT,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INFO,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SUBMIT_REPORT,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SUBMIT,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_END,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_END,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_END,
    WIFI_BATTLE_MATCH_REPORT_SEQUENCE_DONE,
};

// The steps of WifiBattleMatchNet_ReadMain and WifiBattleMatchNet_WriteMain: the Gdb client's start, the request, its
// wait and its result, and the cancel of a request that failed
enum {
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_END,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL,
    WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED,
};

// The steps of WifiBattleMatchNet_CreateRecordMain, as WBM_GDB_SEQ_* without the end
enum {
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_STARTUP,
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_REQUEST,
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT,
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_RESULT,
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL,
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT_CANCEL,
    WIFI_BATTLE_MATCH_CREATE_SEQUENCE_FAILED,
};

// The steps of WifiBattleMatchNet_DownloadMain: the download library's start, the attribute, the list of files, the
// file and its download, the check of its CRC, and how it ends. The waits for the library's callback, its cleanup and
// its cancel go on to the step kept in the work
enum {
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_INIT,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_SET_ATTRIBUTE,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE_LIST,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVE,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVED,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_CHECK,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_NO_FILE,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT = 100,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CLEANUP = 200,
    WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CANCEL = 300,
};

// The steps of WifiBattleMatchNet_AccountRequestMain: the request's sending, its start, the poll for its answer, and
// how it ends
enum {
    WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SEND,
    WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_START,
    WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_POLL,
    WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SUCCESS,
    WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR,
};

// The steps of WifiBattleMatchNet_PostRequestMain, as WBM_ACCOUNT_SEQ_* with the two ends in the other order
enum {
    WIFI_BATTLE_MATCH_POST_SEQUENCE_SEND,
    WIFI_BATTLE_MATCH_POST_SEQUENCE_START,
    WIFI_BATTLE_MATCH_POST_SEQUENCE_POLL,
    WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR,
    WIFI_BATTLE_MATCH_POST_SEQUENCE_SUCCESS,
};

// The steps of WifiBattleMatchNet_PokemonCheckMain: the request's sending, the poll for its answer and the answer
enum {
    WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND,
    WIFI_BATTLE_MATCH_CHECK_SEQUENCE_POLL,
    WIFI_BATTLE_MATCH_CHECK_SEQUENCE_ANSWER,
};

// The kinds of the error that the work keeps
enum {
    WIFI_BATTLE_MATCH_ERROR_NONE,
    WIFI_BATTLE_MATCH_ERROR_DWC,
    WIFI_BATTLE_MATCH_ERROR_GDB,
    WIFI_BATTLE_MATCH_ERROR_UNUSED_3,
    WIFI_BATTLE_MATCH_ERROR_HTTP,
    WIFI_BATTLE_MATCH_ERROR_TIMEOUT,
};

// The error that was found, by its kind
typedef struct {
    s32 dwcCode;
    s32 gdbCode;
    s32 gdbSubCode1;
    s32 gdbSubCode2;
    u32 padding10;
    s32 httpCode;
    s32 timeoutCode;
    u32 kind;
} WifiBattleMatchNetError;

// A key of the matching query: its value, the ID the DWC library gave it and its three letters
typedef struct {
    s32 value;
    u8 keyId;
    u8 padding5;
    char name[6];
} WifiBattleMatchNetKey;

// The rule of a match (WBM_RULE_*), how it ended (0 to 6) and local and peer command-check errors
typedef struct {
    u32 format;
    u32 outcome;
    u32 ownCommandCheckError;
    u32 otherCommandCheckError;
} WifiBattleMatchNetParam;

// Sets a battle's fields in the exchange with the other player
typedef int (*WifiBattleMatchNetResultFunction)(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param,
                                                int isMine, int partialReport);

// Two values that the server answers with, and that are sent back
typedef struct {
    u32 value1;
    u32 value2;
} WifiBattleMatchNetValues;

// What an NHTTP answer starts with: its result, and the two values at its end
typedef struct {
    u32 result;
    u8 padding4[0x7c];
    WifiBattleMatchNetValues values;
} WifiBattleMatchNetAnswer;

// What the download's callback sets, which is in the .bss and not in the work
typedef struct {
    u8 done;
    u8 done2;
    u32 code;
} WifiBattleMatchNetDownload;

// The name that the bad word check reads and its result
typedef struct {
    u16 name[12];
    const u16 *words;
    u8 result;
    int badWordCount;
    u16 heapId;
} WifiBattleMatchNetNameCheck;

// The value of the matching key "ver", which only players of the same version match with
#ifdef BLACK2
#define WIFI_BATTLE_MATCH_MATCH_VERSION 0x20017
#else
#define WIFI_BATTLE_MATCH_MATCH_VERSION 0x20016
#endif

// The name that a player gets when the check refuses theirs, by the version
#ifdef BLACK2
#define WIFI_BATTLE_MATCH_DEFAULT_NAME NameInput_Text_Kuro
#else
#define WIFI_BATTLE_MATCH_DEFAULT_NAME NameInput_Text_Shiro
#endif

struct WifiBattleMatchNet {
    DWCUserData *userData;
    WifiList *wifiList;
    GameData *gameData;
    s32 profileId;
    void *loginBuffer;
    u32 syncId;
    WifiBattleMatchNetError error;
    u8 loginDate[6];
    u32 matchState;
    char matchQuery[0x80];
    WifiBattleMatchNetKey matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_MAX];
    HeapID messageHeapId;
    u32 phase;
    u32 state;
    u32 resumeState;
    u32 counter;
    u32 flagInfoReceived;
    u32 flagPlayerInfoReceived;
    u32 cancelSearchReceived;
    u32 flagPartyReceived;
    u32 validationErrorsReceived;
    u32 commandCheckErrorReceived;
    u32 flagPersonReceived;
    u32 receivedCommandCheckError;
    u32 phaseB;
    WifiBattleMatchNetResultFunction resultFunction;
    s32 errorCode;
    u32 partialReport;
    u32 requestSent;
    u32 hasPeerReportInfo;
    u32 reportSubmitted;
    u32 competitionServiceOpen;
    u32 checkPokemonCount;
    void *recordOutput;
    GdbRecordsFunc recordsFunction;
    WifiBattleMatchNetParam param;
    GdbField *record;
    const char **tableNames;
    s32 tableNameNumber;
    u32 initWord;
    u32 timer;
    u32 matchTimer;
    u32 authoritativeReport;
    u32 mode;
    s32 recordIdArg;
    u8 padding1B4[0x10];
    WifiBattleMatchNetRecordData recordData;
    u8 recvBuffer[0x1000];
    DWCEvalPlayerCallback evalFunction;
    NHttpRap *p_nhttp;
    WifiBattleMatchNetValues httpValues;
    WifiBattleMatchNetValues postData;
    TournamentEntry downloadBuffer;
    DWCNdFileInfo downloadFile;
    u32 downloadPercent;
    u32 downloadReceived;
    u32 downloadSize;
    char downloadAttribute[0xc];
    u32 downloading;
    u32 padding145C;
    u32 padding1460;
    WifiBattleMatchNetData *data;
    WifiBattleMatchNetNameCheck nameCheck;
    PlayerInfo *namePlayerInfo;
    u32 reportFlag;
    u32 padding1498;
    JoinAvenuePerson person;
    u32 opponentNameRejected;
};

static void WifiBattleMatchNet_GetLoginDate(u8 *dest);
static void WifiBattleMatchNet_SetMatchKey(WifiBattleMatchNet *work, u32 index, s32 value);
static int WifiBattleMatchNet_EvalAlias(int index, void *work);
static int WifiBattleMatchNet_EvalAny(int index, void *work);
static int WifiBattleMatchNet_Eval(int index, void *work);
static void WifiBattleMatchNet_OnRequestDone(int error, void *work);
static void WifiBattleMatchNet_OnRequestDoneWithData(int error, void *work);
static void WifiBattleMatchNet_OnRequestDone2(int error, void *work);
static void WifiBattleMatchNet_EndRequests(WifiBattleMatchNet *work);
static int WifiBattleMatchNet_SendBattleResult(WifiBattleMatchNetInfo *info, WifiBattleMatchNetInfo *theirs,
                                               WifiBattleMatchNetParam *param, int authoritativeReport,
                                               WifiBattleMatchNetResultFunction func, int partialReport, int mode,
                                               int includeOtherPlayer);
static int WifiBattleMatchNet_SetBattleResult(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                              int partialReport);
static int WifiBattleMatchNet_SetCupBattleResult(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param,
                                                 int isMine, int partialReport);
static int WifiBattleMatchNet_SetRatingStart(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                             int partialReport);
static int WifiBattleMatchNet_SetCompetitionStart(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param,
                                                  int isMine, int partialReport);
static int WifiBattleMatchNet_SetNoRating1B(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                            int partialReport);
static int WifiBattleMatchNet_SetNoRating1C(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                            int partialReport);
static void WifiBattleMatchNet_OnInfoReceived(int netId, int size, const void *data, void *work, NetHandle *handle);
static void WifiBattleMatchNet_OnPlayerInfoReceived(int netId, int size, const void *data, void *work,
                                                    NetHandle *handle);
static void *WifiBattleMatchNet_GetRecvBuffer(int netId, void *work, int size);
static void WifiBattleMatchNet_OnCancelSearchReceived(int netId, int size, const void *data, void *work,
                                                      NetHandle *handle);
static void WifiBattleMatchNet_OnPartyReceived(int netId, int size, const void *data, void *work, NetHandle *handle);
static void WifiBattleMatchNet_OnValidationErrorsReceived(int netId, int size, const void *data, void *work,
                                                          NetHandle *handle);
static void WifiBattleMatchNet_OnCommandCheckErrorReceived(int netId, int size, const void *data, void *work,
                                                           NetHandle *handle);
static void WifiBattleMatchNet_OnPersonReceived(int netId, int size, const void *data, void *work, NetHandle *handle);
static void WifiBattleMatchNet_EndGdb(WifiBattleMatchNet *work);
static void WifiBattleMatchNet_BuildProfileRecord(WifiBattleMatchNet *work);
static void WifiBattleMatchNet_OnRecords(int recordNum, GdbField **records, void *work, int fieldNum);
static void WifiBattleMatchNet_ReadArena(int recordNum, GdbField **records, void *work, int fieldNum);
static void WifiBattleMatchNet_ReadWifiCup(int recordNum, GdbField **records, void *work, int fieldNum);
static void WifiBattleMatchNet_ReadRecordId(int recordNum, GdbField **records, void *work, int fieldNum);
static void WifiBattleMatchNet_ReadWifiCupParty(int recordNum, GdbField **records, void *work, int fieldNum);
static void WifiBattleMatchNet_ReadLastLogin(int recordNum, GdbField **records, void *work, int fieldNum);
static BOOL WifiBattleMatchNet_IsAllZero(const u32 *data, u32 size);
static void WifiBattleMatchNet_OnDwcError(void *work, int code, int type, int error);
static u32 WifiBattleMatchNet_OnDwcEvent(void *work, int code, int type, int error);
static u32 WifiBattleMatchNet_GetHttpResultMessage(u32 result);
static void WifiBattleMatchNet_StartDownloadWait(WifiBattleMatchNet *work, u32 nextState);
static void WifiBattleMatchNet_StartDownloadEnd(WifiBattleMatchNet *work, u32 nextState);
static void WifiBattleMatchNet_StartDownloadCancel(WifiBattleMatchNet *work, u32 nextState);
static void WifiBattleMatchNet_OnDownload(DWCNdCallbackReason reason, DWCNdError error, int serverError);
static u32 WifiBattleMatchNet_GetDwcResult(u32 code);
static u32 WifiBattleMatchNet_GetGdbResult(u32 code, u32 subCode1, u32 subCode2);
static u32 WifiBattleMatchNet_GetTimeoutResult(u32 code);
static void WifiBattleMatchNet_ClearError(WifiBattleMatchNetError *error);
static void WifiBattleMatchNet_SetTimeoutError(WifiBattleMatchNetError *error, int code, int line);
static void WifiBattleMatchNet_SetDwcError(WifiBattleMatchNetError *error, int code, int line);
static void WifiBattleMatchNet_SetGdbError(WifiBattleMatchNetError *error, int code, int line);
static void WifiBattleMatchNet_SetGdbSubError1(WifiBattleMatchNetError *error, int code, int line);
static void WifiBattleMatchNet_SetGdbSubError2(WifiBattleMatchNetError *error, int code, int line);
static void WifiBattleMatchNet_SetHttpError(WifiBattleMatchNetError *error, int code, int line);

// What WBM_NET_CMD_2402 sends, and the receivers of the commands
static const u32 sCancelSearchData = 0;

static const NetCommand sNetCommands[] = {
    [WIFI_BATTLE_MATCH_NET_COMMAND_INFO - WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnInfoReceived,
                                                                                  NULL },
    [WIFI_BATTLE_MATCH_NET_COMMAND_PLAYER_INFO -
     WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnPlayerInfoReceived,
                                             WifiBattleMatchNet_GetRecvBuffer },
    [WIFI_BATTLE_MATCH_NET_COMMAND_CANCEL_SEARCH -
     WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnCancelSearchReceived, NULL },
    [WIFI_BATTLE_MATCH_NET_COMMAND_PARTY - WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnPartyReceived,
                                                                                   WifiBattleMatchNet_GetRecvBuffer },
    [WIFI_BATTLE_MATCH_NET_COMMAND_VALIDATION_ERRORS -
     WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnValidationErrorsReceived,
                                             WifiBattleMatchNet_GetRecvBuffer },
    [WIFI_BATTLE_MATCH_NET_COMMAND_COMMAND_CHECK_ERROR -
     WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnCommandCheckErrorReceived, NULL },
    [WIFI_BATTLE_MATCH_NET_COMMAND_PERSON - WIFI_BATTLE_MATCH_NET_COMMAND_INFO] = { WifiBattleMatchNet_OnPersonReceived,
                                                                                    WifiBattleMatchNet_GetRecvBuffer },
};

// The tables are declared, and their names listed, in the order that lays them out as the ROM's .data has them: MWCC
// sorts a file's data objects and string literals by size, so the order of the definitions and of an initializer's
// literals decides where each goes. The designators keep every name in its own place in its table, so the tables still
// say what they said; "ver" and "dis" are literals of the last one, where two `char[]` statics would grow the shared
// section by their eight bytes
static const char *sLastLoginTable = "LAST_LOGIN_DATETIME";
static const char *sRecordIdTable = "recordid";
static const char *sRecordDataTables[6] = {
    [3] = "RECORD_DATA_04", [2] = "RECORD_DATA_03", [4] = "RECORD_DATA_05",
    [5] = "RECORD_DATA_06", [0] = "RECORD_DATA_01", [1] = "RECORD_DATA_02",
};
static const char *sWifiCupPartyTable = "WIFICUP_POKEMON_PARTY";
// The names of the matching keys, by the number the work gives them
static const char *sMatchKeyNames[WIFI_BATTLE_MATCH_MATCH_KEY_MAX] = {
    [WIFI_BATTLE_MATCH_MATCH_KEY_CUP] = "cup", [WIFI_BATTLE_MATCH_MATCH_KEY_MOD] = "mod",
    [WIFI_BATTLE_MATCH_MATCH_KEY_DEB] = "deb", [WIFI_BATTLE_MATCH_MATCH_KEY_DIS] = "dis",
    [WIFI_BATTLE_MATCH_MATCH_KEY_VER] = "ver", [WIFI_BATTLE_MATCH_MATCH_KEY_RUL] = "rul",
    [WIFI_BATTLE_MATCH_MATCH_KEY_RAT] = "rat", [WIFI_BATTLE_MATCH_MATCH_KEY_COUNT] = "cnt",
};

static WifiBattleMatchNetDownload sDownload;

WifiBattleMatchNet *WifiBattleMatchNet_Create(WifiBattleMatchNetData *data, GameData *gameData, void *loginBuffer,
                                              HeapID heapId) {
    WifiBattleMatchNet *work;

    work = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchNet), FALSE, "wifibattlematch_net.c", 700);
    MI_CpuFill8(work, 0, sizeof(WifiBattleMatchNet));
    work->wifiList = GameData_GetWifiList(gameData);
    work->userData = WifiList_GetMyUserData(work->wifiList);
    work->profileId = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(gameData));
    work->gameData = gameData;
    work->loginBuffer = loginBuffer;
    work->data = data;
    work->initWord = 0x573;
    work->record = GFL_HeapAllocate(heapId, sizeof(GdbField) * WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX, FALSE,
                                    "wifibattlematch_net.c", 716);
    MI_CpuFill8(work->record, 0, sizeof(GdbField) * WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX);
    if (!GFL_NetIsInitialized()) {
        GFL_ASSERT(0);
    }
    NetCommand_AddTable(WIFI_BATTLE_MATCH_NET_COMMAND_INFO, sNetCommands, NELEMS(sNetCommands), work);
    GFL_NetSetMPSendEnabled(0);
    DWCWrapper_SetErrorFunc(WifiBattleMatchNet_OnDwcError, work);
    DWCWrapper_SetEventFunc(WifiBattleMatchNet_OnDwcEvent, work);
    return work;
}

void WifiBattleMatchNet_Delete(WifiBattleMatchNet *work) {
    DWCWrapper_SetEventFunc(NULL, NULL);
    DWCWrapper_SetErrorFunc(NULL, NULL);
    NetCommand_RemoveTable(WIFI_BATTLE_MATCH_NET_COMMAND_INFO);
    GFL_HeapFree(work->record);
    GFL_HeapFree(work);
}

void WifiBattleMatchNet_Nop(WifiBattleMatchNet *work) {
}

void WifiBattleMatchNet_StartSync(WifiBattleMatchNet *work, u32 syncId) {
    work->syncId = syncId;
    NetHandle_SendTimingPair(NetHandle_GetOwn(), (u8)work->syncId, WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
}

BOOL WifiBattleMatchNet_CheckSync(WifiBattleMatchNet *work) {
    return NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), (u8)work->syncId, WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
}

u32 WifiBattleMatchNet_CheckError(WifiBattleMatchNet *work, u32 deferErrorScreen, u32 reportPeerDisconnect) {
    WifiBattleMatchNetError *error = &work->error;
    WifiBattleMatchNetResult result = WIFI_BATTLE_MATCH_RESULT_OK;

    if (GFL_NetIsInitialized()) {
        if (GFL_NetErrorCheck()) {
            GflNet_SetAutoExit(0);
            GFL_NetSetDisconnectError(0);
            GFL_SoundStop();
            if (GameData_CheckEventsPaused(work->gameData)) {
                GameData_CancelSave(work->gameData);
                GFL_NetErrorShowWifi(0x29);
            }
        }
        switch (DWCWrapperCommon_CheckError(deferErrorScreen, reportPeerDisconnect)) {
        case DWC_WRAPPER_RESULT_OK:
            result = WIFI_BATTLE_MATCH_RESULT_OK;
            break;
        case DWC_WRAPPER_RESULT_DISCONNECTED:
            result = WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
            break;
        case DWC_WRAPPER_RESULT_FAILED:
            result = WIFI_BATTLE_MATCH_RESULT_FAILED;
            break;
        case DWC_WRAPPER_RESULT_NET_ERROR:
            result = WIFI_BATTLE_MATCH_RESULT_NET_ERROR;
            break;
        case DWC_WRAPPER_RESULT_TIMEOUT:
            result = WIFI_BATTLE_MATCH_RESULT_TIMEOUT;
            break;
        }
        return result;
    }
    if (result == WIFI_BATTLE_MATCH_RESULT_OK) {
        switch (error->kind) {
        case WIFI_BATTLE_MATCH_ERROR_NONE:
            result = WIFI_BATTLE_MATCH_RESULT_OK;
            break;
        case WIFI_BATTLE_MATCH_ERROR_DWC:
            result = WifiBattleMatchNet_GetDwcResult(error->dwcCode);
            break;
        case WIFI_BATTLE_MATCH_ERROR_GDB:
            result = WifiBattleMatchNet_GetGdbResult(error->gdbCode, error->gdbSubCode1, error->gdbSubCode2);
            break;
        case WIFI_BATTLE_MATCH_ERROR_UNUSED_3:
        case WIFI_BATTLE_MATCH_ERROR_HTTP:
            result = WIFI_BATTLE_MATCH_RESULT_OK;
            break;
        case WIFI_BATTLE_MATCH_ERROR_TIMEOUT:
            result = WifiBattleMatchNet_GetTimeoutResult(error->timeoutCode);
            break;
        default:
            result = WIFI_BATTLE_MATCH_RESULT_OK;
            break;
        }
        if (result != WIFI_BATTLE_MATCH_RESULT_OK) {
            GflNet_SetAutoExit(0);
            GFL_NetSetDisconnectError(0);
            GFL_SoundStop();
            if (GameData_CheckEventsPaused(work->gameData)) {
                GameData_CancelSave(work->gameData);
                GFL_NetErrorShowWifi(0x29);
            }
        }
        switch (result) {
        case WIFI_BATTLE_MATCH_RESULT_DISCONNECTED:
            NetState_ClearError();
            NetState_ClearWifiError();
            GFL_NetErrorShowScreen();
            GFL_NetErrorClear();
            break;
        case WIFI_BATTLE_MATCH_RESULT_FAILED:
            if (!GFL_NetErrorCheck()) {
                NetState_RecordError(0, 0, 0, 0x3f7);
                GFL_NetErrorRecord();
            }
            GFL_NetErrorMarkShown();
            break;
        case WIFI_BATTLE_MATCH_RESULT_NET_ERROR:
            GFL_NetErrorAbort();
            break;
        }
        if (result != WIFI_BATTLE_MATCH_RESULT_OK) {
            WifiBattleMatchNet_ClearError(error);
        }
    }
    return result;
}

void WifiBattleMatchNet_ResetLogin(WifiBattleMatchNet *work) {
    work->state = 0;
    work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_READ_RECORD_ID;
}

u32 WifiBattleMatchNet_LoginMain(WifiBattleMatchNet *work) {
    switch (work->phase) {
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_READ_RECORD_ID:
        WifiBattleMatchNet_StartRead(work, -1, WIFI_BATTLE_MATCH_READ_RECORD_ID, work->data);
        work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_READ;
        break;
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_READ: {
        u32 result = WifiBattleMatchNet_ReadMain(work);

        if (result == WIFI_BATTLE_MATCH_NET_SUCCESS) {
            if (work->data->sake_recordID != 0) {
                work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_DONE;
            } else {
                work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_CREATE_RECORD;
            }
        } else if (result == WIFI_BATTLE_MATCH_NET_FAILED) {
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_CREATE_RECORD:
        WifiBattleMatchNet_StartCreateRecord(work);
        work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_CREATE;
        break;
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_CREATE: {
        u32 result = WifiBattleMatchNet_CreateRecordMain(work);

        if (result == WIFI_BATTLE_MATCH_NET_SUCCESS) {
            work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_DONE;
        } else if (result == WIFI_BATTLE_MATCH_NET_FAILED) {
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_StartMatch(WifiBattleMatchNet *work, u32 mode, u32 modeOffset, u32 rule,
                                   const WifiBattleMatchNetKeys *keys) {
    u32 modValue = mode;

    if (mode == WIFI_BATTLE_MATCH_MATCH_MODE_UNUSED) {
        modValue += modeOffset;
    }
    if (!GFL_NetIsInitialized()) {
        GFL_NetErrorAbort();
    }
    DWC_CloseAllConnectionsHard();
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_MOD, modValue);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_RUL, rule);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_DEB, 1);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_RAT, keys->rating);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_DIS, keys->disconnects);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_CUP, keys->cup);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_COUNT, keys->matches);
    WifiBattleMatchNet_SetMatchKey(work, WIFI_BATTLE_MATCH_MATCH_KEY_VER, WIFI_BATTLE_MATCH_MATCH_VERSION);
    STD_TSPrintf(work->matchQuery, "mod=%d And rul=%d And deb=%d", modValue, rule, 1);
    work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_START_QUERY;
    work->timer = 0;
    work->matchTimer = 0;
    MI_CpuFill8(&work->flagInfoReceived, 0, 7 * sizeof(u32));
    switch (mode) {
    case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
        work->evalFunction = WifiBattleMatchNet_Eval;
        break;
    case WIFI_BATTLE_MATCH_MATCH_MODE_UNUSED:
        GFL_ASSERT(0);
        break;
    case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
        work->evalFunction = WifiBattleMatchNet_EvalAlias;
        break;
    case WIFI_BATTLE_MATCH_MATCH_MODE_FREE:
        work->evalFunction = WifiBattleMatchNet_EvalAny;
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
}

u32 WifiBattleMatchNet_MatchMain(WifiBattleMatchNet *work) {
    switch (work->matchState) {
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_START_QUERY:
        if (DWCWrapper_StartMatchQuery(work->matchQuery, 2, work->evalFunction, work)) {
            NetState_WaitWifiMatch();
            DWCWrapper_SetVoiceChatEnabled(0);
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_QUERY_STARTED;
        } else {
            NetState_WifiDisconnect(TRUE);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_QUERY_STARTED:
        work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_MATCH;
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_MATCH:
        switch (NetState_GetWifiStatus()) {
        case WIFI_BATTLE_MATCH_WIFI_STATUS_CONNECTING: {
            GFLNetErrorInfo *info = NetState_GetErrorInfo();

            if ((u32)(info->type - 0x3f0) <= 1) {
                WifiBattleMatchNet_ResetEnd(work);
                work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
            }
            break;
        }
        case WIFI_BATTLE_MATCH_WIFI_STATUS_CONNECTED:
            work->matchTimer = 0;
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_NEGOTIATE;
            GflNet_SetAutoExit(1);
            GFL_NetSetDisconnectError(1);
            break;
        default:
            WifiBattleMatchNet_ResetEnd(work);
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
            break;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_NEGOTIATE:
        if (NetSystem_GetNetId()) {
            if (NetHandle_SendNegotiation()) {
                work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_SYNC;
            }
            if (work->matchTimer++ > 3600) {
                WifiBattleMatchNet_ResetEnd(work);
                work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
            }
        } else {
            work->matchTimer = 0;
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_NEGOTIATION;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_SYNC:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        work->matchTimer = 0;
        work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC;
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_NEGOTIATION:
        if (work->matchTimer++ > 3600) {
            WifiBattleMatchNet_ResetEnd(work);
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
        } else if (NetHandle_CountNegotiated() && NetHandle_SendNegotiation()) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            work->matchTimer = 0;
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC:
        if (work->matchTimer++ > 3600) {
            WifiBattleMatchNet_ResetEnd(work);
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
        } else if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED,
                                              WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH)) {
            work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_DONE;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END:
        if (WifiBattleMatchNet_EndMain(work)) {
            GFLNetErrorInfo *info = NetState_GetErrorInfo();

            if ((u32)(info->type - 0x3f0) <= 1) {
                NetState_ClearWifiError();
                NetState_ClearError();
                GFL_NetErrorClear();
                NetState_WifiDisconnect(TRUE);
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_DONE:
        GFL_NetIsParent();
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_CancelMatch(WifiBattleMatchNet *work) {
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(0);
    NetState_WifiDisconnect(TRUE);
}

void WifiBattleMatchNet_ResetEnd(WifiBattleMatchNet *work) {
    work->phaseB = WIFI_BATTLE_MATCH_END_SEQUENCE_SYNC;
}

BOOL WifiBattleMatchNet_EndMain(WifiBattleMatchNet *work) {
    switch (work->phaseB) {
    case WIFI_BATTLE_MATCH_END_SEQUENCE_SYNC:
        WifiBattleMatchNet_StartSync(work, WIFI_BATTLE_MATCH_SYNC_DISCONNECT);
        work->timer = 0;
        work->phaseB++;
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_WAIT_SYNC:
        if (WifiBattleMatchNet_CheckSync(work)) {
            work->phaseB++;
        } else if (work->timer++ > 600) {
            work->phaseB++;
        }
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_STOP_ERRORS:
        GflNet_SetAutoExit(0);
        GFL_NetSetDisconnectError(0);
        work->counter = 0;
        work->phaseB++;
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_WAIT:
        if (work->counter++ > 30) {
            work->phaseB++;
        }
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_DISCONNECT:
        NetState_WifiDisconnect(TRUE);
        work->phaseB++;
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

BOOL WifiBattleMatchNet_SendCancelSearch(WifiBattleMatchNet *work) {
    if (DWCWrapper_IsConnected()) {
        return GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_CANCEL_SEARCH, 4,
                                  &sCancelSearchData);
    }
    return TRUE;
}

BOOL WifiBattleMatchNet_TakeCancelSearch(WifiBattleMatchNet *work) {
    u32 flag = work->cancelSearchReceived;

    if (flag != 0) {
        work->cancelSearchReceived = 0;
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendPerson(WifiBattleMatchNet *work) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;

    JoinAvenuePerson_InitPlayer(&work->person, work->gameData);
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), toServer, WIFI_BATTLE_MATCH_NET_COMMAND_PERSON, 0xc4,
                                       &work->person, TRUE, FALSE, TRUE);
}

BOOL WifiBattleMatchNet_TakePerson(WifiBattleMatchNet *work) {
    u32 flag = work->flagPersonReceived;

    if (flag != 0) {
        work->flagPersonReceived = 0;
    }
    return flag;
}

void WifiBattleMatchNet_SetOpponentNameRejected(WifiBattleMatchNet *work, u32 rejected) {
    work->opponentNameRejected = rejected;
}

static void WifiBattleMatchNet_GetLoginDate(u8 *dest) {
    RTCDate date;
    RTCTime time;

    if (!GFL_NetIsInitialized()) {
        GFL_NetErrorAbort();
    }
    if (!DWC_GetDateTime(&date, &time)) {
        GFL_NetErrorAbort();
    }
    MI_CpuFill8(dest, 0, 6);
    dest[0] = date.year;
    dest[1] = date.month;
    dest[2] = date.day;
    dest[3] = time.hour;
    dest[4] = time.minute;
    dest[5] = time.second;
}

static void WifiBattleMatchNet_SetMatchKey(WifiBattleMatchNet *work, u32 index, s32 value) {
    WifiBattleMatchNetKey *key;

    work->matchKeys[index].value = value;
    key = &work->matchKeys[index];
    MI_CpuCopy8(sMatchKeyNames[index], key->name, 3);
    key->name[3] = '\0';
    key->keyId = DWC_AddMatchKeyInt(key->keyId, key->name, &key->value);
}

static int WifiBattleMatchNet_EvalAlias(int index, void *data) {
    return WifiBattleMatchNet_Eval(index, data);
}

static int WifiBattleMatchNet_EvalAny(int index, void *data) {
    return 1000;
}

static int WifiBattleMatchNet_Eval(int index, void *data) {
    WifiBattleMatchNet *work = data;
    int disconnects;
    int rating;
    int matches;
    int cup;
    int ratio;
    int myRatio;
    int ratingGap;
    int ratioGap;
    int score;

    rating = DWC_GetMatchIntValue(index, work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_RAT].name, -1);
    disconnects = DWC_GetMatchIntValue(index, work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_DIS].name, -1);
    matches = DWC_GetMatchIntValue(index, work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_COUNT].name, -1);
    cup = DWC_GetMatchIntValue(index, work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_CUP].name, -1);

    if (rating == -1 && disconnects == -1 && cup == -1 && matches == -1) {
        return 0;
    }
    if (cup == work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_CUP].value) {
        ratio = disconnects * 50 / (matches + 5);
        myRatio = work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_DIS].value * 50 /
                  (work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_COUNT].value + 5);
        ratingGap = MATH_ABS(rating - work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_RAT].value);
        ratioGap = MATH_ABS(ratio - myRatio);
        score = 1000 - ratingGap - ratioGap * 32;
        if (score < 0) {
            return 0;
        }
        return score;
    }
    return 0;
}

void WifiBattleMatchNet_StartReport(WifiBattleMatchNet *work, u32 mode, u32 kind, u32 rule,
                                    const WifiBattleMatchBattleResult *battleResult, u32 partialReport) {
    work->reportFlag = 0;
    work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC;
    work->authoritativeReport = 1;
    work->commandCheckErrorReceived = 0;
    work->flagInfoReceived = 0;
    work->mode = mode;
    work->partialReport = partialReport;
    work->requestSent = 0;
    work->hasPeerReportInfo = 0;
    work->reportSubmitted = 0;
    if (mode == WIFI_BATTLE_MATCH_REPORT_MODE_START) {
        switch (kind) {
        case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
            work->resultFunction = WifiBattleMatchNet_SetCompetitionStart;
            break;
        case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
            work->resultFunction = WifiBattleMatchNet_SetRatingStart;
            break;
        default:
            GFL_ASSERT(0);
            break;
        }
    } else if (mode == WIFI_BATTLE_MATCH_REPORT_MODE_RESULT) {
        if (partialReport != 0) {
            switch (kind) {
            case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
                work->resultFunction = WifiBattleMatchNet_SetNoRating1C;
                break;
            case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
                work->resultFunction = WifiBattleMatchNet_SetNoRating1B;
                break;
            default:
                GFL_ASSERT(0);
                break;
            }
        } else {
            GFL_NetIsParent();
            work->param.format = rule;
            work->param.outcome = battleResult->result;
            work->param.ownCommandCheckError = battleResult->ownCommandCheckError;
            switch (kind) {
            case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
                work->resultFunction = WifiBattleMatchNet_SetCupBattleResult;
                break;
            case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
                work->resultFunction = WifiBattleMatchNet_SetBattleResult;
                break;
            default:
                GFL_ASSERT(0);
                break;
            }
        }
    }
}

static inline void WifiBattleMatchNet_CopySessionId(u8 *dest) {
    const char *src = Sc_GetSessionId();

    MI_CpuCopy8(src, dest, 0x28);
}

static inline void WifiBattleMatchNet_CopyConnectionId(u8 *dest) {
    const char *src = Sc_GetConnectionId();

    MI_CpuCopy8(src, dest, 0x28);
}

u32 WifiBattleMatchNet_ReportMain(WifiBattleMatchNet *work, u32 *out) {
    GFLNetErrorInfo *netError;
    int err;

    if (out != NULL) {
        *out = work->reportSubmitted;
    }
    netError = NetState_GetErrorInfo();
    if ((u32)(netError->type - 0x3f0) <= 1) {
        work->partialReport = TRUE;
    }
    if (GFL_NetErrorCheck() == 1) {
        if (netError->errorType == DWC_ETYPE_DISCONNECT || netError->errorType == DWC_ETYPE_SHUTDOWN_FM) {
            WifiBattleMatchNet_EndRequests(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
    } else if (work->partialReport == 0 && GFL_NetErrorCheck() == WIFI_BATTLE_MATCH_NET_ERROR_END_CONNECTION) {
        WifiBattleMatchNet_EndRequests(work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    if (work->partialReport != 0 && work->mode != WIFI_BATTLE_MATCH_REPORT_MODE_START && work->requestSent == 0 &&
        work->state > WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION &&
        work->state < WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION) {
        work->hasPeerReportInfo = 0;
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION;
    }
    switch (work->state) {
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC:
        if (work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_START,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC:
        if (work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_START,
                                              WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
                   work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_VALUE;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_VALUE:
        if (work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else if (WifiBattleMatchNet_SendCommandCheckError(work, &work->param.ownCommandCheckError) ||
                   work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_TAKE_VALUE;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_TAKE_VALUE:
        if (work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else if (WifiBattleMatchNet_TakeCommandCheckError(work, &work->param.otherCommandCheckError) ||
                   work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP:
        work->counter = 0;
        work->competitionServiceOpen = TRUE;
        err = Sc_Startup(0xb5f, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&work->error, err, 1937);
            WifiBattleMatchNet_EndRequests(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_GET_CERTIFICATE;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_GET_CERTIFICATE:
        err = Sc_GetCertificate(&work->data->mine.certificate);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&work->error, err, 1953);
            WifiBattleMatchNet_EndRequests(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION:
        if (GFL_NetIsParent() || work->partialReport != 0) {
            work->counter++;
            err = Sc_CreateSession(WifiBattleMatchNet_OnRequestDone, 100, work);
            work->requestSent = TRUE;
            if (err != 0) {
                WifiBattleMatchNet_SetDwcError(&work->error, err, 1971);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            work->timer = 0;
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION;
        } else {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION:
        if (work->counter == 0) {
            WifiBattleMatchNet_CopySessionId(work->data->mine.sessionId);
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION;
        } else {
            if (work->timer++ > 3600) {
                WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 1999);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            Sc_Update();
            if (work->errorCode != 0) {
                WifiBattleMatchNet_SetDwcError(&work->error, work->errorCode, 2007);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION:
        if (work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION;
        } else {
            WifiBattleMatchNet_CopyConnectionId(work->data->mine.connectionId);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_SESSION,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_SESSION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_SESSION:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_SESSION,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION:
        if (GFL_NetIsParent() || work->partialReport != 0) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_INFO, 0x68, &work->data->mine) ||
                work->partialReport != 0) {
                work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION;
            }
        } else if (work->flagInfoReceived != 0 || work->partialReport != 0) {
            work->flagInfoReceived = 0;
            err = Sc_SetSessionId(work->data->theirs.sessionId);
            WifiBattleMatchNet_CopySessionId(work->data->mine.sessionId);
            if (err != 0) {
                WifiBattleMatchNet_SetDwcError(&work->error, err, 2061);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION:
        work->counter++;
        err = Sc_SetReportIntention(work->authoritativeReport, WifiBattleMatchNet_OnRequestDoneWithData, 100, work);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&work->error, err, 2077);
            WifiBattleMatchNet_EndRequests(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->timer = 0;
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_INTENTION;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_INTENTION:
        if (work->counter == 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INTENTION;
        } else {
            if (work->timer++ > 3600) {
                WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 2098);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            Sc_Update();
            if (work->errorCode != 0) {
                WifiBattleMatchNet_SetDwcError(&work->error, work->errorCode, 2106);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INTENTION:
        if (work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT;
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INTENTION,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INTENTION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INTENTION:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INTENTION,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_PARENT;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_PARENT:
        if (GFL_NetIsParent()) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_INFO, 0x68, &work->data->mine) ||
                work->partialReport != 0) {
                work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD;
            }
        } else if (work->flagInfoReceived != 0 || work->partialReport != 0) {
            if (work->partialReport == 0) {
                work->hasPeerReportInfo = TRUE;
            }
            work->flagInfoReceived = 0;
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD:
        if (!GFL_NetIsParent()) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_INFO, 0x68, &work->data->mine) ||
                work->partialReport != 0) {
                work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO;
            }
        } else if (work->flagInfoReceived != 0 || work->partialReport != 0) {
            if (work->partialReport == 0) {
                work->hasPeerReportInfo = TRUE;
            }
            work->flagInfoReceived = 0;
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INFO,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INFO;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INFO:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INFO,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT:
        err = WifiBattleMatchNet_SendBattleResult(&work->data->mine, &work->data->theirs, &work->param,
                                                  work->authoritativeReport, work->resultFunction, work->partialReport,
                                                  work->mode, work->hasPeerReportInfo);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&work->error, err, 2221);
            WifiBattleMatchNet_EndRequests(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SUBMIT_REPORT;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SUBMIT_REPORT:
        work->counter++;
        err = Sc_SubmitReport(work->data->mine.connection, work->authoritativeReport, WifiBattleMatchNet_OnRequestDone2,
                              100, work);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&work->error, err, 2236);
            WifiBattleMatchNet_EndRequests(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->timer = 0;
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SUBMIT;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SUBMIT:
        if (work->counter == 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_END;
        } else {
            if (work->timer++ > 3600) {
                WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 2256);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            Sc_Update();
            if (work->errorCode != 0) {
                WifiBattleMatchNet_SetDwcError(&work->error, work->errorCode, 2264);
                WifiBattleMatchNet_EndRequests(work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_END:
        work->reportSubmitted = TRUE;
        WifiBattleMatchNet_EndRequests(work);
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_END;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_END:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_END,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_END;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_END:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_END,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            work->partialReport != 0) {
            work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_DONE;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

u32 WifiBattleMatchNet_GetPeerCommandCheckError(WifiBattleMatchNet *work) {
    return work->receivedCommandCheckError;
}

static void WifiBattleMatchNet_OnRequestDone(int error, void *data) {
    WifiBattleMatchNet *work = data;

    if (error != 0) {
        work->errorCode = error;
    }
    work->counter--;
}

static void WifiBattleMatchNet_OnRequestDoneWithData(int error, void *data) {
    WifiBattleMatchNet *work = data;
    WifiBattleMatchNetInfo *mine = &work->data->mine;

    if (error == 0) {
        MI_CpuCopy8(Sc_GetConnectionId(), mine->connectionId, 0x28);
    } else {
        work->errorCode = error;
    }
    work->counter--;
}

static void WifiBattleMatchNet_OnRequestDone2(int error, void *data) {
    WifiBattleMatchNet *work = data;

    if (error != 0) {
        work->errorCode = error;
    }
    work->counter--;
}

static void WifiBattleMatchNet_EndRequests(WifiBattleMatchNet *work) {
    if (work->competitionServiceOpen == 1) {
        if (work->state > WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT) {
            Sc_FreeReport(work->data->mine.connection);
        }
        if (work->state >= WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP) {
            Sc_Shutdown();
        }
        work->competitionServiceOpen = 0;
    }
}

static int WifiBattleMatchNet_SendBattleResult(WifiBattleMatchNetInfo *info, WifiBattleMatchNetInfo *theirs,
                                               WifiBattleMatchNetParam *param, int authoritativeReport,
                                               WifiBattleMatchNetResultFunction func, int partialReport, int mode,
                                               int includeOtherPlayer) {
    int err;
    int resultMode;

    err = Sc_CreateReport(1, 2, 0, &info->connection);
    if (err != 0) {
        return err;
    }
    err = Sc_BeginGame(info->connection);
    if (err != 0) {
        return err;
    }
    err = Sc_BeginPlayers(info->connection);
    if (err != 0) {
        return err;
    }
    err = Sc_BeginGroup(info->connection);
    if (err != 0) {
        return err;
    }
    if (partialReport != 0 || mode == WIFI_BATTLE_MATCH_REPORT_MODE_START) {
        resultMode = SCGameResult_NONE;
    } else {
        switch (param->outcome) {
        case BATTLE_RESULT_VICTORY:
        case BATTLE_RESULT_FLEE_FOE:
            resultMode = SCGameResult_WIN;
            break;
        case BATTLE_RESULT_DEFEAT:
        case BATTLE_RESULT_FLEE:
            resultMode = SCGameResult_LOSS;
            break;
        case BATTLE_RESULT_DRAW:
            resultMode = SCGameResult_DRAW;
            break;
        default:
            GFL_ASSERT_MESSAGE(0, "\x83\x6f\x83\x67\x83\x8b\x8c\x8b\x89\xca\x95\x73\x90\xb3\x92\x6c %d\n",
                               param->outcome);
            break;
        }
    }
    err = Sc_SetPlayer(info->connection, WIFI_BATTLE_MATCH_REPORT_PLAYER_OWN, info->connectionId, 0, resultMode,
                       info->certificate, info->authHash);
    if (err != 0) {
        return err;
    }
    err = func(info, param, 1, partialReport);
    if (err != 0) {
        return err;
    }
    err = Sc_BeginGroup(info->connection);
    if (err != 0) {
        return err;
    }
    if (includeOtherPlayer == 1) {
        int theirsMode;

        if (mode == WIFI_BATTLE_MATCH_REPORT_MODE_START) {
            theirsMode = SCGameResult_NONE;
        } else if (partialReport != 0) {
            theirsMode = SCGameResult_DISCONNECT;
        } else {
            switch (param->outcome) {
            case BATTLE_RESULT_VICTORY:
            case BATTLE_RESULT_FLEE_FOE:
                theirsMode = SCGameResult_LOSS;
                break;
            case BATTLE_RESULT_DEFEAT:
            case BATTLE_RESULT_FLEE:
                theirsMode = SCGameResult_WIN;
                break;
            case BATTLE_RESULT_DRAW:
                theirsMode = SCGameResult_DRAW;
                break;
            default:
                // clang-format off
                GFL_ASSERT_MESSAGE(0, "\x83\x6f\x83\x67\x83\x8b\x8c\x8b\x89\xca\x95\x73\x90\xb3\x92\x6c %d\n", param->outcome);
                // clang-format on
                break;
            }
        }
        err = Sc_SetPlayer(info->connection, WIFI_BATTLE_MATCH_REPORT_PLAYER_OTHER, theirs->connectionId, 0, theirsMode,
                           theirs->certificate, theirs->authHash);
        if (err != 0) {
            return err;
        }
        err = func(info, param, 0, partialReport);
        if (err != 0) {
            return err;
        }
    }
    err = Sc_BeginTeams(info->connection);
    if (err != 0) {
        return err;
    }
    if (partialReport != 0) {
        return Sc_FinishReport(info->connection, authoritativeReport, SCGameStatus_PARTIAL);
    }
    return Sc_FinishReport(info->connection, authoritativeReport, SCGameStatus_COMPLETE);
}

static int WifiBattleMatchNet_SetBattleResult(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                              int partialReport) {
    int win;
    int loss;
    int skipMatchCount;
    int commandCheckError;
    int hasWinner;
    int err;

    hasWinner = 0;
    skipMatchCount = 0;
    commandCheckError = 1;
    if (param->ownCommandCheckError == 0 && param->otherCommandCheckError == 0) {
        commandCheckError = 0;
    }
    switch (param->outcome) {
    case BATTLE_RESULT_DEFEAT:
    case BATTLE_RESULT_FLEE:
        win = 0;
        loss = 1;
        hasWinner = 1;
        break;
    case BATTLE_RESULT_VICTORY:
    case BATTLE_RESULT_FLEE_FOE:
        win = 1;
        loss = 0;
        hasWinner = 1;
        break;
    case BATTLE_RESULT_DRAW:
        win = 0;
        loss = 0;
        skipMatchCount = 1;
        break;
    case BATTLE_RESULT_CAPTURE:
    case BATTLE_RESULT_6:
    default:
        win = 0;
        loss = 0;
        break;
    }
    if (isMine == 0 && hasWinner) {
        win ^= 1;
        loss ^= 1;
    }
    switch (param->format) {
    case WIFI_BATTLE_MATCH_RULE_SINGLE:
        if (skipMatchCount == 0) {
            err = Sc_AddByte(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_SINGLE_NON_DRAW_MATCH, 1);
            if (err != 0) {
                return err;
            }
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_SINGLE_WINS, win);
        if (err != 0) {
            return err;
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_SINGLE_LOSSES, loss);
        if (err != 0) {
            return err;
        }
        break;
    case WIFI_BATTLE_MATCH_RULE_DOUBLE:
        if (skipMatchCount == 0) {
            err = Sc_AddByte(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_DOUBLE_NON_DRAW_MATCH, 1);
            if (err != 0) {
                return err;
            }
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_DOUBLE_WINS, win);
        if (err != 0) {
            return err;
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_DOUBLE_LOSSES, loss);
        if (err != 0) {
            return err;
        }
        break;
    case WIFI_BATTLE_MATCH_RULE_TRIPLE:
        if (skipMatchCount == 0) {
            err = Sc_AddByte(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_TRIPLE_NON_DRAW_MATCH, 1);
            if (err != 0) {
                return err;
            }
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_TRIPLE_WINS, win);
        if (err != 0) {
            return err;
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_TRIPLE_LOSSES, loss);
        if (err != 0) {
            return err;
        }
        break;
    case WIFI_BATTLE_MATCH_RULE_ROTATION:
        if (skipMatchCount == 0) {
            err = Sc_AddByte(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_ROTATION_NON_DRAW_MATCH, 1);
            if (err != 0) {
                return err;
            }
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_ROTATION_WINS, win);
        if (err != 0) {
            return err;
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_ROTATION_LOSSES, loss);
        if (err != 0) {
            return err;
        }
        break;
    case WIFI_BATTLE_MATCH_RULE_SHOOTER:
        if (skipMatchCount == 0) {
            err = Sc_AddByte(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_SHOOTER_NON_DRAW_MATCH, 1);
            if (err != 0) {
                return err;
            }
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_SHOOTER_WINS, win);
        if (err != 0) {
            return err;
        }
        err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_SHOOTER_LOSSES, loss);
        if (err != 0) {
            return err;
        }
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    err =
        Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_RATING_COMMAND_CHECK_ERROR, commandCheckError != 0);
    if (err != 0) {
        return err;
    }
    return Sc_AddInt(info->connection, 0x1b, -1);
}

static int WifiBattleMatchNet_SetCupBattleResult(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param,
                                                 int isMine, int partialReport) {
    int win;
    int loss;
    int commandCheckError;
    int hasWinner;
    int skipMatchCount;
    int err;

    hasWinner = 0;
    skipMatchCount = 0;
    commandCheckError = 1;
    if (param->ownCommandCheckError == 0 && param->otherCommandCheckError == 0) {
        commandCheckError = 0;
    }
    switch (param->outcome) {
    case BATTLE_RESULT_DEFEAT:
    case BATTLE_RESULT_FLEE:
        win = 0;
        loss = 1;
        hasWinner = 1;
        break;
    case BATTLE_RESULT_VICTORY:
    case BATTLE_RESULT_FLEE_FOE:
        win = 1;
        loss = 0;
        hasWinner = 1;
        break;
    case BATTLE_RESULT_DRAW:
        win = 0;
        loss = 0;
        skipMatchCount = 1;
        break;
    case BATTLE_RESULT_CAPTURE:
    case BATTLE_RESULT_6:
    default:
        win = 0;
        loss = 0;
        break;
    }
    if (isMine == 0 && hasWinner) {
        win ^= 1;
        loss ^= 1;
    }
    if (skipMatchCount == 0) {
        err = Sc_AddByte(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_NON_DRAW_MATCH, 1);
        if (err != 0) {
            return err;
        }
    }
    err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_WINS, win);
    if (err != 0) {
        return err;
    }
    err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_LOSSES, loss);
    if (err != 0) {
        return err;
    }
    err = Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_COMMAND_CHECK_ERROR,
                    commandCheckError != 0);
    if (err != 0) {
        return err;
    }
    return Sc_AddInt(info->connection, 0x1c, -1);
}

static int WifiBattleMatchNet_SetRatingStart(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                             int partialReport) {
    return Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_RATING_START, 1);
}

static int WifiBattleMatchNet_SetCompetitionStart(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param,
                                                  int isMine, int partialReport) {
    return Sc_AddInt(info->connection, WIFI_BATTLE_MATCH_REPORT_FIELD_COMPETITION_START, 1);
}

static int WifiBattleMatchNet_SetNoRating1B(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                            int partialReport) {
    return Sc_AddInt(info->connection, 0x1b, -1);
}

static int WifiBattleMatchNet_SetNoRating1C(WifiBattleMatchNetInfo *info, WifiBattleMatchNetParam *param, int isMine,
                                            int partialReport) {
    return Sc_AddInt(info->connection, 0x1c, -1);
}

static void WifiBattleMatchNet_OnInfoReceived(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiBattleMatchNet *work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        MI_CpuCopy8(data, &work->data->theirs, 0x68);
        work->flagInfoReceived = 1;
    }
}

static void WifiBattleMatchNet_OnPlayerInfoReceived(int netId, int size, const void *data, void *arg,
                                                    NetHandle *handle) {
    WifiBattleMatchNet *work = arg;
    PlayerInfo *info = GameData_GetPlayerInfoByNetID(work->gameData, netId);

    MI_CpuCopy8(data, info, PlayerInfo_GetSize());
    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        work->flagPlayerInfoReceived = 1;
    }
}

static void *WifiBattleMatchNet_GetRecvBuffer(int netId, void *data, int size) {
    WifiBattleMatchNet *work = data;

    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        GFL_ASSERT(0);
        return NULL;
    }
    return work->recvBuffer;
}

static void WifiBattleMatchNet_OnCancelSearchReceived(int netId, int size, const void *data, void *arg,
                                                      NetHandle *handle) {
    WifiBattleMatchNet *work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        work->cancelSearchReceived = 1;
    }
}

static void WifiBattleMatchNet_OnPartyReceived(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiBattleMatchNet *work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        work->flagPartyReceived = 1;
    }
}

static void WifiBattleMatchNet_OnValidationErrorsReceived(int netId, int size, const void *data, void *arg,
                                                          NetHandle *handle) {
    WifiBattleMatchNet *work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        work->validationErrorsReceived = 1;
    }
}

static void WifiBattleMatchNet_OnCommandCheckErrorReceived(int netId, int size, const void *data, void *arg,
                                                           NetHandle *handle) {
    WifiBattleMatchNet *work = arg;
    u32 value = *(const u32 *)data;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        work->receivedCommandCheckError = value;
        work->commandCheckErrorReceived = 1;
    }
}

static void WifiBattleMatchNet_OnPersonReceived(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiBattleMatchNet *work = arg;
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(work->gameData));

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        JoinAvenuePerson *person = (JoinAvenuePerson *)data;

        JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_ARRIVAL_METHOD, JOIN_AVENUE_ARRIVAL_RANDOM_MATCHUP);
        if (work->opponentNameRejected != 0) {
            MessageData *messageData =
                GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, work->messageHeapId);
            StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, WIFI_BATTLE_MATCH_DEFAULT_NAME);

            GFL_MessageDataFree(messageData);
            JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_NAME, (u32)GFL_StringBufGetStringPtr(name));
            GFL_StringBufFree(name);
        }
        JoinAvenue_Add(joinAvenue, work->gameData, person, 1);
        work->flagPersonReceived = 1;
    }
}

void WifiBattleMatchNet_StartRead(WifiBattleMatchNet *work, int recordId, int kind, void *out) {
    work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP;
    work->recordOutput = out;
    work->recordIdArg = recordId;
    switch (kind) {
    case WIFI_BATTLE_MATCH_READ_ARENA:
        work->tableNames = WifiBattleMatchNet_GetArenaFieldNames();
        work->tableNameNumber = WifiBattleMatchNet_GetArenaFieldCount();
        work->recordsFunction = WifiBattleMatchNet_ReadArena;
        break;
    case WIFI_BATTLE_MATCH_READ_WIFICUP:
        work->tableNames = WifiBattleMatchNet_GetWifiCupFieldNames();
        work->tableNameNumber = WifiBattleMatchNet_GetWifiCupFieldCount();
        work->recordsFunction = WifiBattleMatchNet_ReadWifiCup;
        break;
    case WIFI_BATTLE_MATCH_READ_RECORD_ID:
        work->tableNames = &sRecordIdTable;
        work->tableNameNumber = 1;
        work->recordsFunction = WifiBattleMatchNet_ReadRecordId;
        break;
    case WIFI_BATTLE_MATCH_READ_WIFICUP_PARTY:
        work->tableNames = &sWifiCupPartyTable;
        work->tableNameNumber = 1;
        work->recordsFunction = WifiBattleMatchNet_ReadWifiCupParty;
        break;
    case WIFI_BATTLE_MATCH_READ_LAST_LOGIN:
        work->tableNames = &sLastLoginTable;
        work->tableNameNumber = 1;
        work->recordsFunction = WifiBattleMatchNet_ReadLastLogin;
        break;
    }
}

u32 WifiBattleMatchNet_ReadMain(WifiBattleMatchNet *work) {
    int err;

    switch (work->state) {
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP:
        err = Gdb_Startup(WIFI_BATTLE_MATCH_GAMESPY_GAME_ID, work->userData, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 3674);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST:
        // GFL_ASSERT written out: the game prints the names this code had before, for table_name_number
        // (table_name_num)
        if (!(work->tableNameNumber < WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX)) {
            GFL_DebugAssertFail("", 0, "p_wk->table_name_num < WBM_GDB_FIELD_TABLE_MAX");
        }
        if (work->recordIdArg == -1) {
            err = Gdb_GetMyRecords(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, work->tableNames, work->tableNameNumber,
                                   WifiBattleMatchNet_OnRecords, work);
        } else {
            err = Gdb_GetSpecificRecords(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, &work->recordIdArg, 1, work->tableNames,
                                         work->tableNameNumber, WifiBattleMatchNet_OnRecords, work);
        }
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 3701);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT;
        work->timer = 0;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT:
        if (work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 3714);
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else {
            Gdb_Update();
            err = Gdb_GetState();
            if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
                WifiBattleMatchNet_SetGdbSubError1(&work->error, err, 3729);
                work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
            } else if (err == GDB_STATE_IDLE) {
                work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT:
        err = Gdb_GetResult();
        if (err == WIFI_BATTLE_MATCH_GDB_RESULT_PENDING) {
            WifiBattleMatchNet_SetGdbSubError2(&work->error, err, 3748);
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else if (err != WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS) {
            WifiBattleMatchNet_SetGdbSubError2(&work->error, err, 3754);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else {
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_END;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_END:
        WifiBattleMatchNet_EndGdb(work);
        work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL:
        err = Gdb_Cancel();
        if (err == 0) {
            work->timer = 0;
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL;
        } else {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 3785);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL:
        if (work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 3797);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        Gdb_Update();
        err = Gdb_GetState();
        if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else if (err == GDB_STATE_IDLE) {
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED:
        WifiBattleMatchNet_EndGdb(work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

static void WifiBattleMatchNet_EndGdb(WifiBattleMatchNet *work) {
    Gdb_Shutdown();
}

static void WifiBattleMatchNet_BuildProfileRecord(WifiBattleMatchNet *work) {
    PlayerInfo *info = GetGameDataPlayerInfo(work->gameData);

    work->record[0].name = "MYSTATUS";
    work->record[0].type = GDB_FIELD_BINARY;
    work->record[0].value.binaryData.data = info;
    work->record[0].value.binaryData.size = 0x20;
    WifiBattleMatchNet_GetLoginDate(work->loginDate);
    work->record[1].name = "LAST_LOGIN_DATETIME";
    work->record[1].type = GDB_FIELD_BINARY;
    work->record[1].value.binaryData.data = work->loginDate;
    work->record[1].value.binaryData.size = 6;
    work->record[2].name = "INITIAL_PROFILE_ID";
    work->record[2].type = GDB_FIELD_INT;
    work->record[2].value.intValue = work->profileId;
    work->record[3].name = "NOW_PROFILE_ID";
    work->record[3].type = GDB_FIELD_INT;
    work->record[3].value.intValue = WifiBattleMatchNet_GetGSID(work);
    work->tableNameNumber = 4;
}

static void WifiBattleMatchNet_OnRecords(int recordNum, GdbField **records, void *data, int fieldNum) {
    WifiBattleMatchNet *work = data;
    int i;
    int j;

    work->recordsFunction(recordNum, records, work->recordOutput, work->tableNameNumber);
    if (work->recordIdArg == -1) {
        for (i = 0; i < recordNum; i++) {
            for (j = 0; j < work->tableNameNumber; j++) {
                GdbField *field = &records[i][j];

                if (_STD_CompareNString(field->name, "recordid") == 0) {
                    work->data->sake_recordID = field->value.intValue;
                }
            }
        }
    }
}

static void WifiBattleMatchNet_ReadArena(int recordNum, GdbField **records, void *data, int fieldNum) {
    WifiBattleMatchNetStats *stats = data;
    int i;
    int j;

    for (i = 0; i < recordNum; i++) {
        for (j = 0; j < fieldNum; j++) {
            GdbField *field = &records[i][j];

            if (!_STD_CompareNString(field->name, WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_SINGLE_WIN))) {
                stats->numberSingleWin = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_SINGLE_LOSE))) {
                stats->numberSingleLose = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_DOUBLE_WIN))) {
                stats->numberDoubleWin = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_DOUBLE_LOSE))) {
                stats->numberDoubleLose = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_ROTATE_WIN))) {
                stats->numberRotateWin = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_ROTATE_LOSE))) {
                stats->numberRotateLose = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_TRIPLE_WIN))) {
                stats->numberTripleWin = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_TRIPLE_LOSE))) {
                stats->numberTripleLose = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_SHOOTER_WIN))) {
                stats->numberShooterWin = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_SHOOTER_LOSE))) {
                stats->numberShooterLose = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_SINGLE))) {
                stats->eloRatingSingle = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_DOUBLE))) {
                stats->eloRatingDouble = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_ROTATE))) {
                stats->eloRatingRotate = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_TRIPLE))) {
                stats->eloRatingTriple = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_SHOOTER))) {
                stats->eloRatingShooter = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_DISCONNECTS_COUNTER))) {
                stats->disconnectsCounter = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, WifiBattleMatchNet_GetArenaFieldName(ARENA_CHEATS_COUNTER))) {
                stats->cheatsCounter = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, "INITIAL_PROFILE_ID")) {
                stats->initialProfileId = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, "NOW_PROFILE_ID")) {
                stats->nowProfileId = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, "RECORD_SAVE_IDX")) {
                stats->recordSaveIdx = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, "recordid")) {
                stats->recordId = field->value.intValue;
            }
        }
    }
}

static void WifiBattleMatchNet_ReadWifiCup(int recordNum, GdbField **records, void *data, int fieldNum) {
    WifiBattleMatchNetCupStats *stats = data;
    int i;
    int j;

    for (i = 0; i < recordNum; i++) {
        for (j = 0; j < fieldNum; j++) {
            GdbField *field = &records[i][j];

            if (!_STD_CompareNString(field->name, WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_WIFICUP_WIN))) {
                stats->numberWin = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_WIFICUP_LOSE))) {
                stats->numberLose = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_WIFICUP))) {
                stats->eloRating = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_DISCONNECTS_WIFICUP_COUNTER))) {
                stats->disconnectsCounter = field->value.intValue;
            } else if (!_STD_CompareNString(field->name,
                                            WifiBattleMatchNet_GetArenaFieldName(ARENA_CHEATS_WIFICUP_COUNTER))) {
                stats->cheatsCounter = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, "RECORD_SAVE_IDX")) {
                stats->recordSaveIdx = field->value.intValue;
            } else if (!_STD_CompareNString(field->name, "WIFICUP_POKEMON_PARTY")) {
                GdbBinaryData *bin = &field->value.binaryData;

                MI_CpuCopy8(bin->data, stats->party, bin->size);
            }
        }
    }
}

static void WifiBattleMatchNet_ReadRecordId(int recordNum, GdbField **records, void *data, int fieldNum) {
    int i;
    int j;

    for (i = 0; i < recordNum; i++) {
        for (j = 0; j < fieldNum; j++) {
            GdbField *field = &records[i][j];

            if (_STD_CompareNString(field->name, "recordid") == 0) {
                *(s32 *)data = field->value.intValue;
            }
        }
    }
}

static void WifiBattleMatchNet_ReadWifiCupParty(int recordNum, GdbField **records, void *data, int fieldNum) {
    int i;
    int j;

    for (i = 0; i < recordNum; i++) {
        for (j = 0; j < fieldNum; j++) {
            GdbField *field = &records[i][j];

            if (_STD_CompareNString(field->name, "WIFICUP_POKEMON_PARTY") == 0) {
                MI_CpuCopy8(field->value.binaryData.data, data, field->value.binaryData.size);
            }
        }
    }
}

static void WifiBattleMatchNet_ReadLastLogin(int recordNum, GdbField **records, void *data, int fieldNum) {
    int i;
    int j;

    for (i = 0; i < recordNum; i++) {
        for (j = 0; j < fieldNum; j++) {
            GdbField *field = &records[i][j];

            if (_STD_CompareNString(field->name, "LAST_LOGIN_DATETIME") == 0) {
                MI_CpuCopy8(field->value.binaryData.data, data, field->value.binaryData.size);
            }
        }
    }
}

void WifiBattleMatchNet_StartWrite(WifiBattleMatchNet *work, int kind, void *data) {
    work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP;
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->data->sake_recordID != 0)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_data->sake_recordID != 0");
    }
    switch (kind) {
    case WIFI_BATTLE_MATCH_WRITE_WIFICUP:
        work->record[0].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_WIFICUP);
        work->record[0].type = GDB_FIELD_INT;
        work->record[0].value.intValue = 1500;
        work->record[1].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_CHEATS_WIFICUP_COUNTER);
        work->record[1].type = GDB_FIELD_INT;
        work->record[1].value.intValue = 0;
        work->record[2].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_DISCONNECTS_WIFICUP_COUNTER);
        work->record[2].type = GDB_FIELD_INT;
        work->record[2].value.intValue = 0;
        work->record[3].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_WIFICUP_LOSE);
        work->record[3].type = GDB_FIELD_INT;
        work->record[3].value.intValue = 0;
        work->record[4].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_WIFICUP_WIN);
        work->record[4].type = GDB_FIELD_INT;
        work->record[4].value.intValue = 0;
        work->record[5].name = "WIFICUP_POKEMON_PARTY";
        work->record[5].type = GDB_FIELD_BINARY;
        work->record[5].value.binaryData.data = data;
        work->record[5].value.binaryData.size = 1332;
        work->tableNameNumber = 6;
        break;
    case WIFI_BATTLE_MATCH_WRITE_LAST_LOGIN:
        WifiBattleMatchNet_GetLoginDate(work->loginDate);
        work->tableNameNumber = 1;
        work->record[0].name = "LAST_LOGIN_DATETIME";
        work->record[0].type = GDB_FIELD_BINARY;
        work->record[0].value.binaryData.data = work->loginDate;
        work->record[0].value.binaryData.size = 6;
        break;
    case WIFI_BATTLE_MATCH_WRITE_PROFILE:
        WifiBattleMatchNet_BuildProfileRecord(work);
        break;
    case WIFI_BATTLE_MATCH_WRITE_RECORD_DATA:
        work->recordData = *(WifiBattleMatchNetRecordData *)data;
        work->tableNameNumber = 2;
        work->record[0].name = sRecordDataTables[work->recordData.slot];
        work->record[0].type = GDB_FIELD_BINARY;
        work->record[0].value.binaryData.data = work->recordData.data;
        work->record[0].value.binaryData.size = 0x50;
        work->record[1].name = "RECORD_SAVE_IDX";
        work->record[1].type = GDB_FIELD_BYTE;
        work->record[1].value.byteValue = (work->recordData.slot + 1) % 6;
        break;
    }
}

u32 WifiBattleMatchNet_WriteMain(WifiBattleMatchNet *work) {
    int err;

    switch (work->state) {
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP:
        err = Gdb_Startup(WIFI_BATTLE_MATCH_GAMESPY_GAME_ID, work->userData, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 4556);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST:
        // GFL_ASSERT written out: the game prints the names this code had before, for table_name_number
        // (table_name_num)
        if (!(work->tableNameNumber < WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX)) {
            GFL_DebugAssertFail("", 0, "p_wk->table_name_num < WBM_GDB_FIELD_TABLE_MAX");
        }
        err = Gdb_UpdateRecord(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, work->data->sake_recordID, work->record,
                               work->tableNameNumber);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 4569);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->timer = 0;
        work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT:
        if (work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 4582);
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else {
            Gdb_Update();
            err = Gdb_GetState();
            if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
                WifiBattleMatchNet_SetGdbSubError1(&work->error, err, 4593);
                work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
            } else if (err == GDB_STATE_IDLE) {
                work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT:
        err = Gdb_GetResult();
        if (err == WIFI_BATTLE_MATCH_GDB_RESULT_PENDING) {
            WifiBattleMatchNet_SetGdbSubError2(&work->error, err, 4612);
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else if (err != WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS) {
            WifiBattleMatchNet_EndGdb(work);
            WifiBattleMatchNet_SetGdbSubError2(&work->error, err, 4619);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else {
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_END;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_END:
        WifiBattleMatchNet_EndGdb(work);
        work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE;
        // fall through
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL:
        err = Gdb_Cancel();
        if (err == 0) {
            work->timer = 0;
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL;
        } else {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 4649);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL:
        if (work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 4661);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        Gdb_Update();
        err = Gdb_GetState();
        if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else if (err == GDB_STATE_IDLE) {
            work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED:
        WifiBattleMatchNet_EndGdb(work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_StartCreateRecord(WifiBattleMatchNet *work) {
    work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_STARTUP;
    WifiBattleMatchNet_BuildProfileRecord(work);
}

u32 WifiBattleMatchNet_CreateRecordMain(WifiBattleMatchNet *work) {
    int err;

    switch (work->state) {
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_STARTUP:
        err = Gdb_Startup(WIFI_BATTLE_MATCH_GAMESPY_GAME_ID, work->userData, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 4736);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_REQUEST;
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_REQUEST:
        err = Gdb_CreateRecord(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, work->record, work->tableNameNumber,
                               &work->data->sake_recordID);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 4750);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        work->timer = 0;
        work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT;
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT:
        if (work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 4762);
            work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL;
        } else {
            Gdb_Update();
            err = Gdb_GetState();
            if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
                WifiBattleMatchNet_SetGdbSubError1(&work->error, err, 4774);
                work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL;
            } else if (err == GDB_STATE_IDLE) {
                work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_RESULT;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_RESULT:
        err = Gdb_GetResult();
        if (err == WIFI_BATTLE_MATCH_GDB_RESULT_PENDING) {
            WifiBattleMatchNet_SetGdbSubError2(&work->error, err, 4794);
            work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL;
        } else if (err != WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS) {
            WifiBattleMatchNet_EndGdb(work);
            WifiBattleMatchNet_SetGdbSubError2(&work->error, err, 4801);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else {
            if (work->data->sake_recordID == 0) {
                WifiBattleMatchNet_SetTimeoutError(&work->error, 2, 4807);
            }
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_SUCCESS;
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL:
        err = Gdb_Cancel();
        if (err == 0) {
            work->timer = 0;
            work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT_CANCEL;
        } else {
            WifiBattleMatchNet_SetGdbError(&work->error, err, 4826);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT_CANCEL:
        if (work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&work->error, 1, 4838);
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        Gdb_Update();
        err = Gdb_GetState();
        if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
            WifiBattleMatchNet_EndGdb(work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else if (err == GDB_STATE_IDLE) {
            work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_FAILED:
        WifiBattleMatchNet_EndGdb(work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

u32 WifiBattleMatchNet_GetRecordId(WifiBattleMatchNet *work) {
    return work->data->sake_recordID;
}

BOOL WifiBattleMatchNet_SendPlayerInfo(WifiBattleMatchNet *work, const WifiBattleMatchPlayer *data) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToMachine(handle, toServer, WIFI_BATTLE_MATCH_NET_COMMAND_PLAYER_INFO,
                                       PokemonParty_GetSaveDataSize() + 0xd4, data, TRUE, TRUE, TRUE);
}

BOOL WifiBattleMatchNet_TakePlayerInfo(WifiBattleMatchNet *work, void **out) {
    u32 flag = work->flagPlayerInfoReceived;

    if (flag != 0) {
        work->flagPlayerInfoReceived = 0;
        *out = work->recvBuffer;
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendParty(WifiBattleMatchNet *work, PokemonParty *party) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToMachine(handle, toServer, WIFI_BATTLE_MATCH_NET_COMMAND_PARTY,
                                       PokemonParty_GetSaveDataSize(), party, TRUE, TRUE, TRUE);
}

BOOL WifiBattleMatchNet_TakeParty(WifiBattleMatchNet *work, PokemonParty *party) {
    u32 flag = work->flagPartyReceived;

    if (flag != 0) {
        work->flagPartyReceived = 0;
        MI_CpuCopy8(work->recvBuffer, party, PokemonParty_GetSaveDataSize());
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendValidationErrors(WifiBattleMatchNet *work, const u32 *data) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;

    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), toServer, WIFI_BATTLE_MATCH_NET_COMMAND_VALIDATION_ERRORS, 4,
                                       data, TRUE, TRUE, TRUE);
}

BOOL WifiBattleMatchNet_TakeValidationErrors(WifiBattleMatchNet *work, u32 *out) {
    u32 flag = work->validationErrorsReceived;

    if (flag != 0) {
        work->validationErrorsReceived = 0;
        MI_CpuCopy8(work->recvBuffer, out, 4);
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendCommandCheckError(WifiBattleMatchNet *work, const void *data) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_COMMAND_CHECK_ERROR, 4, data);
}

BOOL WifiBattleMatchNet_TakeCommandCheckError(WifiBattleMatchNet *work, u32 *out) {
    u32 flag = work->commandCheckErrorReceived;

    if (flag != 0) {
        work->commandCheckErrorReceived = 0;
        *out = work->receivedCommandCheckError;
    }
    return flag;
}

void WifiBattleMatchNet_InitDownload(WifiBattleMatchNet *work, s32 profileId) {
    work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_INIT;
    work->downloading = 0;
    MI_CpuFill8(work->downloadAttribute, 0, 10);
    MI_CpuFill8(&work->downloadFile, 0, sizeof(DWCNdFileInfo));
    STD_TSPrintf(work->downloadAttribute, "%d", profileId);
}

u32 WifiBattleMatchNet_DownloadMain(WifiBattleMatchNet *work) {
    switch (work->state) {
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_INIT:
        if (!DWC_NdInitAsync(WifiBattleMatchNet_OnDownload, "IRAO", "WX9x7Zh6J3aBC4zQ")) {
            return WIFI_BATTLE_MATCH_DOWNLOAD_ERROR;
        }
        work->downloading = TRUE;
        WifiBattleMatchNet_StartDownloadWait(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_SET_ATTRIBUTE);
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_SET_ATTRIBUTE:
        if (!DWC_NdSetAttr("REGCARD_E", work->downloadAttribute, "")) {
            WifiBattleMatchNet_StartDownloadEnd(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        } else {
            work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE_LIST;
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE_LIST:
        if (!DWC_NdGetFileListAsync(&work->downloadFile, 0, 1)) {
            WifiBattleMatchNet_StartDownloadEnd(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        } else {
            WifiBattleMatchNet_StartDownloadWait(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE);
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE:
        if (!WifiBattleMatchNet_IsAllZero((const u32 *)&work->downloadFile, sizeof(DWCNdFileInfo))) {
            if (!DWC_NdGetFileAsync(&work->downloadFile, (char *)&work->downloadBuffer, sizeof(work->downloadBuffer))) {
                WifiBattleMatchNet_StartDownloadEnd(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
            } else {
                sDownload.done = 0;
                sDownload.code = 0;
                work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVE;
            }
        } else if (!DWC_NdCleanupAsync()) {
            work->downloading = FALSE;
            return WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE;
        } else {
            WifiBattleMatchNet_StartDownloadWait(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_NO_FILE);
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVE:
        NdReportResults();
        if (work->timer++ > 7200) {
            NetState_RecordError(0, 0, 0, 0x3f7);
            WifiBattleMatchNet_StartDownloadCancel(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        }
        if (sDownload.done == 0) {
            if (DWC_NdGetProgress(&work->downloadReceived, &work->downloadSize) == 1) {
                u32 percent = work->downloadReceived * 100 / work->downloadSize;

                if (work->downloadPercent != percent) {
                    work->downloadPercent = percent;
                }
            }
        } else if (sDownload.code != 0) {
            if (sDownload.code == DWC_ND_ERROR_FATAL) {
                GFL_NetErrorAbort();
            } else {
                WifiBattleMatchNet_StartDownloadEnd(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
            }
        } else {
            if (!DWC_NdCleanupAsync()) {
                work->downloading = FALSE;
                return WIFI_BATTLE_MATCH_DOWNLOAD_ERROR;
            }
            WifiBattleMatchNet_StartDownloadWait(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVED);
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVED:
        work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_CHECK;
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_CHECK:
        if (TournamentEntry_CheckCRC(&work->downloadBuffer)) {
            work->downloading = FALSE;
            return WIFI_BATTLE_MATCH_DOWNLOAD_SUCCESS;
        }
        work->downloading = FALSE;
        return WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_NO_FILE:
        work->downloading = FALSE;
        return WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR:
        work->downloading = FALSE;
        return WIFI_BATTLE_MATCH_DOWNLOAD_ERROR;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT:
        NdReportResults();
        if (work->timer++ > 7200) {
            NetState_RecordError(0, 0, 0, 0x3f7);
            WifiBattleMatchNet_StartDownloadCancel(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        }
        if (sDownload.code != 0) {
            if (sDownload.code == DWC_ND_ERROR_FATAL) {
                GFL_NetErrorAbort();
            } else {
                WifiBattleMatchNet_StartDownloadEnd(work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
            }
        }
        if (sDownload.done != 0) {
            sDownload.done = 0;
            if (sDownload.code == 0) {
                work->state = work->resumeState;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CLEANUP:
        NdReportResults();
        if (sDownload.done2 != 0) {
            sDownload.done2 = 0;
            work->state = work->resumeState;
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CANCEL:
        NdReportResults();
        if (sDownload.done != 0) {
            sDownload.done = 0;
            WifiBattleMatchNet_StartDownloadEnd(work, work->resumeState);
        }
        break;
    }
    return WIFI_BATTLE_MATCH_DOWNLOAD_RUNNING;
}

static BOOL WifiBattleMatchNet_IsAllZero(const u32 *data, u32 size) {
    u32 i;

    for (i = 0; i < size / 4; i++) {
        if (data[i] != 0) {
            return FALSE;
        }
    }
    return TRUE;
}

static void WifiBattleMatchNet_OnDwcError(void *data, int code, int type, int error) {
    WifiBattleMatchNet *work = data;

    if (type == DWC_ETYPE_SHUTDOWN_FM || type == DWC_ETYPE_DISCONNECT) {
        if (work->p_nhttp != NULL) {
            NHttpRap_EndRequest(work->p_nhttp);
            NHttpRap_Destroy(work->p_nhttp);
            work->p_nhttp = NULL;
        }
        WifiBattleMatchNet_EndRequests(work);
    }
}

static u32 WifiBattleMatchNet_OnDwcEvent(void *data, int code, int type, int error) {
    WifiBattleMatchNet *work = data;

    if (type == DWC_ETYPE_SHUTDOWN_FM || type == DWC_ETYPE_DISCONNECT) {
        return work->downloading;
    }
    return 0;
}

// Wire results select errors 13201 through 13209. Apart from service discontinuation, the retained messages
// do not distinguish the protocol meanings of these values.
static u32 WifiBattleMatchNet_GetHttpResultMessage(u32 result) {
    switch (result) {
    case WIFI_BATTLE_MATCH_HTTP_RESULT_OK:
        GFL_ASSERT(0);
        return 0;
    case 1:
        return WifiError_Text_ErrorOccurredServerPlease;
    case 2:
        return WifiError_Text_ErrorOccurredServerPlease_2;
    case 3:
        return WifiError_Text_CommunicationErrorOccurredPlease;
    case 4:
        return WifiError_Text_CommunicationErrorOccurredPlease_2;
    case 5:
        return WifiError_Text_ErrorOccurredServerPlease_3;
    case WIFI_BATTLE_MATCH_HTTP_RESULT_SERVICE_DISCONTINUED:
        return WifiError_Text_ServiceHasBeenDiscontinued;
    case 7:
        return WifiError_Text_CommunicationErrorOccurredPlease_3;
    case 8:
        return WifiError_Text_ErrorOccurredServerPlease_4;
    case 9:
    default:
        return WifiError_Text_CommunicationErrorOccurredPlease_4;
    }
}

void WifiBattleMatchNet_GetDownload(WifiBattleMatchNet *work, TournamentEntry *dest) {
    MI_CpuCopy8(&work->downloadBuffer, dest, sizeof(work->downloadBuffer));
}

static void WifiBattleMatchNet_StartDownloadWait(WifiBattleMatchNet *work, u32 nextState) {
    sDownload.done = 0;
    sDownload.code = 0;
    work->resumeState = nextState;
    work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT;
    work->timer = 0;
}

static void WifiBattleMatchNet_StartDownloadEnd(WifiBattleMatchNet *work, u32 nextState) {
    sDownload.done = 0;
    sDownload.code = 0;
    work->resumeState = nextState;
    work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CLEANUP;
    if (!DWC_NdCleanupAsync()) {
        work->resumeState = nextState;
    }
}

static void WifiBattleMatchNet_StartDownloadCancel(WifiBattleMatchNet *work, u32 nextState) {
    sDownload.done = 0;
    sDownload.code = 0;
    work->resumeState = nextState;
    work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CANCEL;
    if (!DWC_NdCancelAsync()) {
        work->resumeState = nextState;
    }
}

static void WifiBattleMatchNet_OnDownload(DWCNdCallbackReason reason, DWCNdError error, int serverError) {
    switch (error) {
    case DWC_ND_ERROR_NONE:
    case DWC_ND_ERROR_ALLOC:
    case DWC_ND_ERROR_BUSY:
    case DWC_ND_ERROR_HTTP:
    case DWC_ND_ERROR_BUFFULL:
    case DWC_ND_ERROR_PARAM:
    case DWC_ND_ERROR_DLSERVER:
        break;
    case DWC_ND_ERROR_CANCELED:
    case DWC_ND_ERROR_FATAL:
        GFL_NetErrorAbort();
        break;
    }
    sDownload.done = 1;
    sDownload.code = error;
    sDownload.done2 = 1;
}

void WifiBattleMatchNet_StartAccountRequest(WifiBattleMatchNet *work, HeapID heapId) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->p_nhttp == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_nhttp == NULL");
    }
    work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SEND;
    work->p_nhttp =
        NHttpRap_Create(heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(work->gameData)), work->loginBuffer);
}

u32 WifiBattleMatchNet_AccountRequestMain(WifiBattleMatchNet *work) {
    NHttpRap *nhttp = work->p_nhttp;

    if (nhttp == NULL) {
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    switch (work->state) {
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SEND:
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_WORLDBATTLE_DOWNLOAD, nhttp)) {
            work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_START;
        }
        break;
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_START:
        if (NHttpRap_StartRequest(nhttp) == 0) {
            work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_POLL;
        } else {
            if (work->p_nhttp != NULL) {
                NHttpRap_Destroy(work->p_nhttp);
                work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_POLL: {
        int status = NHttpRap_GetStatus(nhttp);
        int result = NHttpRap_Poll(work->p_nhttp);

        if (result == 0) {
            WifiBattleMatchNetAnswer *answer = NHttpRap_GetAnswer(work->p_nhttp);

            switch (status) {
            case HTTP_STATUS_SERVICE_UNAVAILABLE:
                work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerExperiencingHighTraffic);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            case HTTP_STATUS_BAD_GATEWAY:
                work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerUndergoingMaintenanceCan);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            }
            work->httpValues = answer->values;
            if (answer->result == WIFI_BATTLE_MATCH_HTTP_RESULT_OK) {
                work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SUCCESS;
            } else {
                GFL_NetErrorRecordWifi(WifiBattleMatchNet_GetHttpResultMessage(answer->result));
                work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR;
            }
        } else if (result != NHTTP_STATUS_RUNNING) {
            if (work->p_nhttp != NULL) {
                NHttpRap_Destroy(work->p_nhttp);
                work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR:
        MI_CpuFill8(&work->httpValues, 0, sizeof(work->httpValues));
        if (work->p_nhttp != NULL) {
            NHttpRap_EndRequest(work->p_nhttp);
            NHttpRap_Destroy(work->p_nhttp);
            work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SUCCESS:
        if (nhttp != NULL) {
            NHttpRap_Destroy(nhttp);
            work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_GetAccountValues(WifiBattleMatchNet *work, void *out) {
    WifiBattleMatchNetValues *values = out;

    *values = work->httpValues;
}

void WifiBattleMatchNet_StartPostRequest(WifiBattleMatchNet *work, const void *in, HeapID heapId) {
    const WifiBattleMatchNetValues *values = in;

    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->p_nhttp == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_nhttp == NULL");
    }
    work->p_nhttp =
        NHttpRap_Create(heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(work->gameData)), work->loginBuffer);
    work->postData = *values;
    work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SEND;
}

u32 WifiBattleMatchNet_PostRequestMain(WifiBattleMatchNet *work) {
    NHttpRap *nhttp = work->p_nhttp;

    if (nhttp == NULL) {
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    switch (work->state) {
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_SEND:
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_WORLDBATTLE_UPLOAD, nhttp)) {
            NHTTPSetPostDataRaw(NHttpRap_GetConnection(work->p_nhttp), &work->postData, sizeof(work->postData));
            work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_START;
        }
        break;
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_START:
        if (NHttpRap_StartRequest(nhttp) == 0) {
            work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_POLL;
        } else {
            if (work->p_nhttp != NULL) {
                NHttpRap_Destroy(work->p_nhttp);
                work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_POLL: {
        int status = NHttpRap_GetStatus(nhttp);
        int result = NHttpRap_Poll(work->p_nhttp);

        if (result == 0) {
            WifiBattleMatchNetAnswer *answer = NHttpRap_GetAnswer(work->p_nhttp);

            switch (status) {
            case HTTP_STATUS_SERVICE_UNAVAILABLE:
                work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerExperiencingHighTraffic);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            case HTTP_STATUS_BAD_GATEWAY:
                work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerUndergoingMaintenanceCan);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            }
            if (answer->result == WIFI_BATTLE_MATCH_HTTP_RESULT_OK) {
                work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SUCCESS;
            } else {
                GFL_NetErrorRecordWifi(WifiBattleMatchNet_GetHttpResultMessage(answer->result));
                work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR;
            }
        } else if (result != NHTTP_STATUS_RUNNING) {
            WifiBattleMatchNet_SetHttpError(&work->error, result, 5899);
            if (work->p_nhttp != NULL) {
                NHttpRap_Destroy(work->p_nhttp);
                work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR:
        if (nhttp != NULL) {
            NHttpRap_EndRequest(nhttp);
            NHttpRap_Destroy(work->p_nhttp);
            work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_SUCCESS:
        if (nhttp != NULL) {
            NHttpRap_Destroy(nhttp);
            work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_StartNameCheck(WifiBattleMatchNet *work, PlayerInfo *info, u16 heapId) {
    StringBuf *name;
    const u16 *chars;
    u32 i;

    work->namePlayerInfo = info;
    name = copyTrainerNameToNewStringBuffer(info->name, work->messageHeapId);
    MI_CpuFill8(&work->nameCheck, 0, sizeof(work->nameCheck));
    work->nameCheck.heapId = heapId;
    chars = GFL_StringBufGetStringPtr(name);
    for (i = 0; i < GFL_StringBufGetCharCount(name) + 1; i++) {
        if (chars[i] == GFL_StringBufGetTerminator()) {
            work->nameCheck.name[i] = 0;
        } else {
            work->nameCheck.name[i] = chars[i];
        }
    }
    work->nameCheck.words = work->nameCheck.name;
    work->nameCheck.badWordCount = 0;
    DWC_CheckProfanityExAsync(&work->nameCheck.words, 1, NULL, 0, &work->nameCheck.result,
                              &work->nameCheck.badWordCount, 0x80);
    GFL_StringBufFree(name);
}

BOOL WifiBattleMatchNet_NameCheckMain(WifiBattleMatchNet *work, u32 *out) {
    BOOL done = DWC_CheckProfanityProcess() == DWC_PROF_STATE_SUCCESS;

    if (done) {
        *out = work->nameCheck.badWordCount > 0;
    }
    if (done == 1 && *out == 1) {
        MessageData *messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, work->messageHeapId);
        StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, WIFI_BATTLE_MATCH_DEFAULT_NAME);

        GFL_MessageDataFree(messageData);
        copyTrainerNameFromStringBuffer(work->namePlayerInfo, name);
        GFL_StringBufFree(name);
    }
    return done;
}

void WifiBattleMatchNet_StartPokemonCheck(WifiBattleMatchNet *work, void *data, int kind) {
    work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
    work->p_nhttp = NHttpRap_Create(work->messageHeapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(work->gameData)),
                                    work->loginBuffer);
    switch (kind) {
    case WIFI_BATTLE_MATCH_POKEMON_CHECK_ONE:
        NHttpRap_BeginPost(work->p_nhttp, work->messageHeapId, PokemonParty_GetPkmRawSize(), 0);
        NHttpRap_AddPostData(work->p_nhttp, data, PokemonParty_GetPkmRawSize());
        work->checkPokemonCount = 1;
        break;
    case WIFI_BATTLE_MATCH_POKEMON_CHECK_PARTY: {
        PokemonParty *party = data;
        u32 size = PokemonParty_GetPkmRawSize();
        int i;

        NHttpRap_BeginPost(work->p_nhttp, work->messageHeapId, PokemonParty_GetPkmCount(party) * size, 0);
        for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
            PartyPkm *pkm = PokemonParty_GetPkm(party, i);

            NHttpRap_AddPostData(work->p_nhttp, pkm, PokemonParty_GetPkmRawSize());
        }
        work->checkPokemonCount = PokemonParty_GetPkmCount(party);
        break;
    }
    }
}

u32 WifiBattleMatchNet_PokemonCheckMain(WifiBattleMatchNet *work, WifiBattleMatchNetCheck *out) {
    switch (work->state) {
    case WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND:
        if (NHttpRap_SendValidate(work->p_nhttp)) {
            if (NHttpRap_StartRequest(work->p_nhttp) == 0) {
                work->state++;
            } else {
                if (work->p_nhttp != NULL) {
                    NHttpRap_Destroy(work->p_nhttp);
                    work->p_nhttp = NULL;
                    work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        } else {
            if (work->p_nhttp != NULL) {
                NHttpRap_Destroy(work->p_nhttp);
                work->p_nhttp = NULL;
                work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_CHECK_SEQUENCE_POLL: {
        int status = NHttpRap_GetStatus(work->p_nhttp);
        int result = NHttpRap_Poll(work->p_nhttp);

        if (result == 0) {
            switch (status) {
            case HTTP_STATUS_BAD_REQUEST:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_2);
                if (work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(work->p_nhttp);
                    NHttpRap_Destroy(work->p_nhttp);
                    NHttpRap_EndRequest(work->p_nhttp);
                    work->p_nhttp = NULL;
                    work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            case HTTP_STATUS_UNAUTHORIZED:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_3);
                if (work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(work->p_nhttp);
                    NHttpRap_Destroy(work->p_nhttp);
                    NHttpRap_EndRequest(work->p_nhttp);
                    work->p_nhttp = NULL;
                    work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            case HTTP_STATUS_REQUEST_TIMEOUT:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_5);
                if (work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(work->p_nhttp);
                    NHttpRap_Destroy(work->p_nhttp);
                    NHttpRap_EndRequest(work->p_nhttp);
                    work->p_nhttp = NULL;
                    work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            default:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_4);
                if (work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(work->p_nhttp);
                    NHttpRap_Destroy(work->p_nhttp);
                    NHttpRap_EndRequest(work->p_nhttp);
                    work->p_nhttp = NULL;
                    work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            case HTTP_STATUS_OK:
                work->state++;
                break;
            }
        } else if (result != NHTTP_STATUS_RUNNING) {
            WifiBattleMatchNet_SetHttpError(&work->error, result, 6159);
            NHttpRap_FreePostData(work->p_nhttp);
            if (work->p_nhttp != NULL) {
                NHttpRap_Destroy(work->p_nhttp);
                work->p_nhttp = NULL;
                work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_CHECK_SEQUENCE_ANSWER: {
        void *answer = NHttpRap_GetAnswer(work->p_nhttp);
        u32 i;

        out->status = NHttpRap_GetCheckStatus(answer);
        for (i = 0; i < work->checkPokemonCount; i++) {
            out->result[i] = NHttpRap_GetCheckResult(answer, i);
        }
        if (out->status == 0) {
            MI_CpuCopy8(NHttpRap_GetCheckSignature(answer, work->checkPokemonCount), out->signature, 0x80);
        }
        NHttpRap_FreePostData(work->p_nhttp);
        if (work->p_nhttp != NULL) {
            NHttpRap_Destroy(work->p_nhttp);
            work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

static void WifiBattleMatchNet_SetTimeoutError(WifiBattleMatchNetError *error, int code, int line) {
    error->timeoutCode = code;
    error->kind = WIFI_BATTLE_MATCH_ERROR_TIMEOUT;
    NetState_RecordError(0, 0, 0, 0x3f5);
}

static void WifiBattleMatchNet_SetDwcError(WifiBattleMatchNetError *error, int code, int line) {
    error->dwcCode = code;
    error->kind = WIFI_BATTLE_MATCH_ERROR_DWC;
    NetState_RecordError(0, 0, 0, 0x3f7);
}

static void WifiBattleMatchNet_SetGdbError(WifiBattleMatchNetError *error, int code, int line) {
    error->gdbCode = code;
    error->kind = WIFI_BATTLE_MATCH_ERROR_GDB;
}

static void WifiBattleMatchNet_SetGdbSubError1(WifiBattleMatchNetError *error, int code, int line) {
    error->gdbSubCode1 = code;
    error->kind = WIFI_BATTLE_MATCH_ERROR_GDB;
}

static void WifiBattleMatchNet_SetGdbSubError2(WifiBattleMatchNetError *error, int code, int line) {
    error->gdbSubCode2 = code;
    error->kind = WIFI_BATTLE_MATCH_ERROR_GDB;
}

static void WifiBattleMatchNet_SetHttpError(WifiBattleMatchNetError *error, int code, int line) {
    error->httpCode = code;
    error->kind = WIFI_BATTLE_MATCH_ERROR_HTTP;
}

static u32 WifiBattleMatchNet_GetDwcResult(u32 code) {
    switch (code) {
    case SCResult_NO_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_OK;
    case SCResult_NO_AVAILABILITY_CHECK:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_INVALID_PARAMETERS:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_NOT_INITIALIZED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_CORE_NOT_INITIALIZED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_OUT_OF_MEMORY:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_CALLBACK_PENDING:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_HTTP_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_UNKNOWN_RESPONSE:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_RESPONSE_INVALID:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_REPORT_INCOMPLETE:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_REPORT_INVALID:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_SUBMISSION_FAILED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResult_UNKNOWN_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case SCResultMax:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    default:
        GFL_ASSERT(0);
        return WIFI_BATTLE_MATCH_RESULT_OK;
    }
}

static u32 WifiBattleMatchNet_GetGdbResult(u32 code, u32 subCode1, u32 subCode2) {
    switch (code) {
    case WIFI_BATTLE_MATCH_GDB_ERROR_OUT_OF_MEMORY:
    case WIFI_BATTLE_MATCH_GDB_ERROR_SERVICE_UNAVAILABLE:
    case WIFI_BATTLE_MATCH_GDB_ERROR_CORE_SHUTDOWN:
    case WIFI_BATTLE_MATCH_GDB_ERROR_NO_LOGIN_TICKET:
    case WIFI_BATTLE_MATCH_GDB_ERROR_NOT_AUTHENTICATED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_INPUT:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_TABLE_ID:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELDS:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_COUNT:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_NAME:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_TYPE:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_FIELD_VALUE:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_OFFSET:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_MAXIMUM:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_RECORD_IDS:
    case WIFI_BATTLE_MATCH_GDB_ERROR_BAD_RECORD_ID_COUNT:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case WIFI_BATTLE_MATCH_GDB_ERROR_UNKNOWN_ERROR:
    case WIFI_BATTLE_MATCH_GDB_ERROR_ALREADY_INITIALIZED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_ERROR_NOT_INITIALIZED:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    // This code has no producer in the retained Gdb client.
    case 21:
    case WIFI_BATTLE_MATCH_GDB_ERROR_DWC_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    }
    switch (subCode1) {
    case GDB_STATE_OFF:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case GDB_STATE_IDLE:
    case GDB_STATE_BUSY:
    case GDB_STATE_CANCELING:
        break;
    case WIFI_BATTLE_MATCH_GDB_STATE_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    }
    switch (subCode2) {
    case WIFI_BATTLE_MATCH_GDB_RESULT_SECRET_KEY_INVALID:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_SERVICE_DISABLED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_CONNECTION_TIMEOUT:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_CONNECTION_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_MALFORMED_RESPONSE:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_OUT_OF_MEMORY:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_DATABASE_UNAVAILABLE:
    case WIFI_BATTLE_MATCH_GDB_RESULT_LOGIN_TICKET_INVALID:
    case WIFI_BATTLE_MATCH_GDB_RESULT_LOGIN_TICKET_EXPIRED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_TABLE_NOT_FOUND:
    case WIFI_BATTLE_MATCH_GDB_RESULT_RECORD_NOT_FOUND:
    case WIFI_BATTLE_MATCH_GDB_RESULT_FIELD_NOT_FOUND:
    case WIFI_BATTLE_MATCH_GDB_RESULT_FIELD_TYPE_INVALID:
    case WIFI_BATTLE_MATCH_GDB_RESULT_NO_PERMISSION:
    case WIFI_BATTLE_MATCH_GDB_RESULT_RECORD_LIMIT_REACHED:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_ALREADY_RATED:
    case WIFI_BATTLE_MATCH_GDB_RESULT_NOT_RATEABLE:
    case WIFI_BATTLE_MATCH_GDB_RESULT_NOT_OWNED:
    case WIFI_BATTLE_MATCH_GDB_RESULT_FILTER_INVALID:
    case WIFI_BATTLE_MATCH_GDB_RESULT_SORT_INVALID:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_UNKNOWN_ERROR:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    // Codes 23 through 29 are not produced by the retained Gdb result converter.
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case 28:
    case 29:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    case WIFI_BATTLE_MATCH_GDB_RESULT_TARGET_FILTER_INVALID:
    // Code 31 likewise has no retained producer.
    case 31:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    }
    return WIFI_BATTLE_MATCH_RESULT_OK;
}

static u32 WifiBattleMatchNet_GetTimeoutResult(u32 code) {
    switch (code) {
    case WIFI_BATTLE_MATCH_RESULT_OK:
        return WIFI_BATTLE_MATCH_RESULT_OK;
    case WIFI_BATTLE_MATCH_RESULT_DISCONNECTED:
        return WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
    case WIFI_BATTLE_MATCH_RESULT_FAILED:
        return WIFI_BATTLE_MATCH_RESULT_FAILED;
    }
    return WIFI_BATTLE_MATCH_RESULT_OK;
}

static void WifiBattleMatchNet_ClearError(WifiBattleMatchNetError *error) {
    MI_CpuFill8(error, 0, sizeof(WifiBattleMatchNetError));
}

void WifiBattleMatchNet_ShowIcon(WifiBattleMatchNet *work, int show) {
    if (show != 0) {
        GFL_NetSetIconScreen(TRUE, work->messageHeapId);
    }
}

s32 WifiBattleMatchNet_GetGSID(WifiBattleMatchNet *work) {
    return WifiList_GetMyGSID(work->wifiList);
}
