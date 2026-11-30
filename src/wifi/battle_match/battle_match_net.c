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
    WIFI_BATTLE_MATCH_GDB_ERROR_DWC_ERROR = 22,
};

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

#define WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH 36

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
    s32 table_name_number;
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
    WifiBattleMatchNetData *p_data;
    WifiBattleMatchNetNameCheck nameCheck;
    PlayerInfo *namePlayerInfo;
    u32 reportFlag;
    u32 padding1498;
    JoinAvenuePerson person;
    u32 opponentNameRejected;
};

static void WifiBattleMatchNet_GetLoginDate(u8 *dest);
static void WifiBattleMatchNet_SetMatchKey(WifiBattleMatchNet *p_work, u32 index, s32 value);
static int WifiBattleMatchNet_EvalAlias(int index, void *work);
static int WifiBattleMatchNet_EvalAny(int index, void *work);
static int WifiBattleMatchNet_Eval(int index, void *work);
static void WifiBattleMatchNet_OnRequestDone(int error, void *work);
static void WifiBattleMatchNet_OnRequestDoneWithData(int error, void *work);
static void WifiBattleMatchNet_OnRequestDone2(int error, void *work);
static void WifiBattleMatchNet_EndRequests(WifiBattleMatchNet *p_work);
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
static void WifiBattleMatchNet_EndGdb(WifiBattleMatchNet *p_work);
static void WifiBattleMatchNet_BuildProfileRecord(WifiBattleMatchNet *p_work);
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
static void WifiBattleMatchNet_StartDownloadWait(WifiBattleMatchNet *p_work, u32 nextState);
static void WifiBattleMatchNet_StartDownloadEnd(WifiBattleMatchNet *p_work, u32 nextState);
static void WifiBattleMatchNet_StartDownloadCancel(WifiBattleMatchNet *p_work, u32 nextState);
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
    WifiBattleMatchNet *p_work;

    p_work = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchNet), FALSE, "wifibattlematch_net.c", 700);
    MI_CpuFill8(p_work, 0, sizeof(WifiBattleMatchNet));
    p_work->wifiList = GameData_GetWifiList(gameData);
    p_work->userData = WifiList_GetMyUserData(p_work->wifiList);
    p_work->profileId = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(gameData));
    p_work->gameData = gameData;
    p_work->loginBuffer = loginBuffer;
    p_work->p_data = data;
    p_work->initWord = 0x573;
    p_work->record = GFL_HeapAllocate(heapId, sizeof(GdbField) * WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX, FALSE,
                                      "wifibattlematch_net.c", 716);
    MI_CpuFill8(p_work->record, 0, sizeof(GdbField) * WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX);
    if (!GFL_NetIsInitialized()) {
        GFL_ASSERT(0);
    }
    NetCommand_AddTable(WIFI_BATTLE_MATCH_NET_COMMAND_INFO, sNetCommands, NELEMS(sNetCommands), p_work);
    GFL_NetSetMPSendEnabled(0);
    DWCRap_SetErrorFunc(WifiBattleMatchNet_OnDwcError, p_work);
    DWCRap_SetEventFunc(WifiBattleMatchNet_OnDwcEvent, p_work);
    return p_work;
}

void WifiBattleMatchNet_Delete(WifiBattleMatchNet *p_work) {
    DWCRap_SetEventFunc(NULL, NULL);
    DWCRap_SetErrorFunc(NULL, NULL);
    NetCommand_RemoveTable(WIFI_BATTLE_MATCH_NET_COMMAND_INFO);
    GFL_HeapFree(p_work->record);
    GFL_HeapFree(p_work);
}

void WifiBattleMatchNet_Nop(WifiBattleMatchNet *p_work) {
}

void WifiBattleMatchNet_StartSync(WifiBattleMatchNet *p_work, u32 syncId) {
    p_work->syncId = syncId;
    NetHandle_SendTimingPair(NetHandle_GetOwn(), (u8)p_work->syncId, WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
}

BOOL WifiBattleMatchNet_CheckSync(WifiBattleMatchNet *p_work) {
    return NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), (u8)p_work->syncId, WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
}

u32 WifiBattleMatchNet_CheckError(WifiBattleMatchNet *p_work, u32 deferErrorScreen, u32 reportPeerDisconnect) {
    WifiBattleMatchNetError *error = &p_work->error;
    WifiBattleMatchNetResult result = WIFI_BATTLE_MATCH_RESULT_OK;

    if (GFL_NetIsInitialized()) {
        if (GFL_NetErrorCheck()) {
            GflNet_SetAutoExit(0);
            GFL_NetSetDisconnectError(0);
            GFL_SoundStop();
            if (GameData_CheckEventsPaused(p_work->gameData)) {
                GameData_CancelSave(p_work->gameData);
                GFL_NetErrorShowWifi(0x29);
            }
        }
        switch (DWCRapCommon_CheckError(deferErrorScreen, reportPeerDisconnect)) {
        case DWCRAP_RESULT_OK:
            result = WIFI_BATTLE_MATCH_RESULT_OK;
            break;
        case DWCRAP_RESULT_DISCONNECTED:
            result = WIFI_BATTLE_MATCH_RESULT_DISCONNECTED;
            break;
        case DWCRAP_RESULT_FAILED:
            result = WIFI_BATTLE_MATCH_RESULT_FAILED;
            break;
        case DWCRAP_RESULT_NET_ERROR:
            result = WIFI_BATTLE_MATCH_RESULT_NET_ERROR;
            break;
        case DWCRAP_RESULT_TIMEOUT:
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
            if (GameData_CheckEventsPaused(p_work->gameData)) {
                GameData_CancelSave(p_work->gameData);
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

void WifiBattleMatchNet_ResetLogin(WifiBattleMatchNet *p_work) {
    p_work->state = 0;
    p_work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_READ_RECORD_ID;
}

u32 WifiBattleMatchNet_LoginMain(WifiBattleMatchNet *p_work) {
    switch (p_work->phase) {
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_READ_RECORD_ID:
        WifiBattleMatchNet_StartRead(p_work, -1, WIFI_BATTLE_MATCH_READ_RECORD_ID, p_work->p_data);
        p_work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_READ;
        break;
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_READ: {
        u32 result = WifiBattleMatchNet_ReadMain(p_work);

        if (result == WIFI_BATTLE_MATCH_NET_SUCCESS) {
            if (p_work->p_data->sake_recordID != 0) {
                p_work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_DONE;
            } else {
                p_work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_CREATE_RECORD;
            }
        } else if (result == WIFI_BATTLE_MATCH_NET_FAILED) {
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_CREATE_RECORD:
        WifiBattleMatchNet_StartCreateRecord(p_work);
        p_work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_CREATE;
        break;
    case WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_WAIT_CREATE: {
        u32 result = WifiBattleMatchNet_CreateRecordMain(p_work);

        if (result == WIFI_BATTLE_MATCH_NET_SUCCESS) {
            p_work->phase = WIFI_BATTLE_MATCH_LOGIN_SEQUENCE_DONE;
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

void WifiBattleMatchNet_StartMatch(WifiBattleMatchNet *p_work, u32 mode, u32 modeOffset, u32 rule,
                                   const WifiBattleMatchNetKeys *keys) {
    u32 modValue = mode;

    if (mode == WIFI_BATTLE_MATCH_MATCH_MODE_UNUSED) {
        modValue += modeOffset;
    }
    if (!GFL_NetIsInitialized()) {
        GFL_NetErrorAbort();
    }
    DWC_CloseAllConnectionsHard();
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_MOD, modValue);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_RUL, rule);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_DEB, 1);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_RAT, keys->rating);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_DIS, keys->disconnects);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_CUP, keys->cup);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_COUNT, keys->matches);
    WifiBattleMatchNet_SetMatchKey(p_work, WIFI_BATTLE_MATCH_MATCH_KEY_VER, WIFI_BATTLE_MATCH_MATCH_VERSION);
    STD_TSPrintf(p_work->matchQuery, "mod=%d And rul=%d And deb=%d", modValue, rule, 1);
    p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_START_QUERY;
    p_work->timer = 0;
    p_work->matchTimer = 0;
    MI_CpuFill8(&p_work->flagInfoReceived, 0, 7 * sizeof(u32));
    switch (mode) {
    case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
        p_work->evalFunction = WifiBattleMatchNet_Eval;
        break;
    case WIFI_BATTLE_MATCH_MATCH_MODE_UNUSED:
        GFL_ASSERT(0);
        break;
    case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
        p_work->evalFunction = WifiBattleMatchNet_EvalAlias;
        break;
    case WIFI_BATTLE_MATCH_MATCH_MODE_FREE:
        p_work->evalFunction = WifiBattleMatchNet_EvalAny;
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
}

u32 WifiBattleMatchNet_MatchMain(WifiBattleMatchNet *p_work) {
    switch (p_work->matchState) {
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_START_QUERY:
        if (DWCRap_StartMatchQuery(p_work->matchQuery, 2, p_work->evalFunction, p_work)) {
            NetState_WaitWifiMatch();
            DWCRap_SetVoiceChatEnabled(0);
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_QUERY_STARTED;
        } else {
            NetState_WifiDisconnect(TRUE);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_QUERY_STARTED:
        p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_MATCH;
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_MATCH:
        switch (NetState_GetWifiStatus()) {
        case WIFI_BATTLE_MATCH_WIFI_STATUS_CONNECTING: {
            GFLNetErrorInfo *info = NetState_GetErrorInfo();

            if ((u32)(info->type - 0x3f0) <= 1) {
                WifiBattleMatchNet_ResetEnd(p_work);
                p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
            }
            break;
        }
        case WIFI_BATTLE_MATCH_WIFI_STATUS_CONNECTED:
            p_work->matchTimer = 0;
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_NEGOTIATE;
            GflNet_SetAutoExit(1);
            GFL_NetSetDisconnectError(1);
            break;
        default:
            WifiBattleMatchNet_ResetEnd(p_work);
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
            break;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_NEGOTIATE:
        if (NetSystem_GetNetId()) {
            if (NetHandle_SendNegotiation()) {
                p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_SYNC;
            }
            if (p_work->matchTimer++ > 3600) {
                WifiBattleMatchNet_ResetEnd(p_work);
                p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
            }
        } else {
            p_work->matchTimer = 0;
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_NEGOTIATION;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_SYNC:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        p_work->matchTimer = 0;
        p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC;
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_NEGOTIATION:
        if (p_work->matchTimer++ > 3600) {
            WifiBattleMatchNet_ResetEnd(p_work);
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
        } else if (NetHandle_CountNegotiated() && NetHandle_SendNegotiation()) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            p_work->matchTimer = 0;
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_WAIT_SYNC:
        if (p_work->matchTimer++ > 3600) {
            WifiBattleMatchNet_ResetEnd(p_work);
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END;
        } else if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_MATCH_NEGOTIATED,
                                              WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH)) {
            p_work->matchState = WIFI_BATTLE_MATCH_MATCH_SEQUENCE_DONE;
        }
        break;
    case WIFI_BATTLE_MATCH_MATCH_SEQUENCE_END:
        if (WifiBattleMatchNet_EndMain(p_work)) {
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

void WifiBattleMatchNet_CancelMatch(WifiBattleMatchNet *p_work) {
    GflNet_SetAutoExit(0);
    GFL_NetSetDisconnectError(0);
    NetState_WifiDisconnect(TRUE);
}

void WifiBattleMatchNet_ResetEnd(WifiBattleMatchNet *p_work) {
    p_work->phaseB = WIFI_BATTLE_MATCH_END_SEQUENCE_SYNC;
}

BOOL WifiBattleMatchNet_EndMain(WifiBattleMatchNet *p_work) {
    switch (p_work->phaseB) {
    case WIFI_BATTLE_MATCH_END_SEQUENCE_SYNC:
        WifiBattleMatchNet_StartSync(p_work, WIFI_BATTLE_MATCH_SYNC_DISCONNECT);
        p_work->timer = 0;
        p_work->phaseB++;
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_WAIT_SYNC:
        if (WifiBattleMatchNet_CheckSync(p_work)) {
            p_work->phaseB++;
        } else if (p_work->timer++ > 600) {
            p_work->phaseB++;
        }
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_STOP_ERRORS:
        GflNet_SetAutoExit(0);
        GFL_NetSetDisconnectError(0);
        p_work->counter = 0;
        p_work->phaseB++;
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_WAIT:
        if (p_work->counter++ > 30) {
            p_work->phaseB++;
        }
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_DISCONNECT:
        NetState_WifiDisconnect(TRUE);
        p_work->phaseB++;
        break;
    case WIFI_BATTLE_MATCH_END_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

BOOL WifiBattleMatchNet_SendCancelSearch(WifiBattleMatchNet *p_work) {
    if (DWCRap_IsConnected()) {
        return GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_CANCEL_SEARCH, 4,
                                  &sCancelSearchData);
    }
    return TRUE;
}

BOOL WifiBattleMatchNet_TakeCancelSearch(WifiBattleMatchNet *p_work) {
    u32 flag = p_work->cancelSearchReceived;

    if (flag != 0) {
        p_work->cancelSearchReceived = 0;
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendPerson(WifiBattleMatchNet *p_work) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;

    JoinAvenuePerson_InitPlayer(&p_work->person, p_work->gameData);
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), toServer, WIFI_BATTLE_MATCH_NET_COMMAND_PERSON, 0xc4,
                                       &p_work->person, TRUE, FALSE, TRUE);
}

BOOL WifiBattleMatchNet_TakePerson(WifiBattleMatchNet *p_work) {
    u32 flag = p_work->flagPersonReceived;

    if (flag != 0) {
        p_work->flagPersonReceived = 0;
    }
    return flag;
}

void WifiBattleMatchNet_SetOpponentNameRejected(WifiBattleMatchNet *p_work, u32 rejected) {
    p_work->opponentNameRejected = rejected;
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

static void WifiBattleMatchNet_SetMatchKey(WifiBattleMatchNet *p_work, u32 index, s32 value) {
    WifiBattleMatchNetKey *key;

    p_work->matchKeys[index].value = value;
    key = &p_work->matchKeys[index];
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
    WifiBattleMatchNet *p_work = data;
    int disconnects;
    int rating;
    int matches;
    int cup;
    int ratio;
    int myRatio;
    int ratingGap;
    int ratioGap;
    int score;

    rating = DWC_GetMatchIntValue(index, p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_RAT].name, -1);
    disconnects = DWC_GetMatchIntValue(index, p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_DIS].name, -1);
    matches = DWC_GetMatchIntValue(index, p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_COUNT].name, -1);
    cup = DWC_GetMatchIntValue(index, p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_CUP].name, -1);

    if (rating == -1 && disconnects == -1 && cup == -1 && matches == -1) {
        return 0;
    }
    if (cup == p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_CUP].value) {
        ratio = disconnects * 50 / (matches + 5);
        myRatio = p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_DIS].value * 50 /
                  (p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_COUNT].value + 5);
        ratingGap = MATH_ABS(rating - p_work->matchKeys[WIFI_BATTLE_MATCH_MATCH_KEY_RAT].value);
        ratioGap = MATH_ABS(ratio - myRatio);
        score = 1000 - ratingGap - ratioGap * 32;
        if (score < 0) {
            return 0;
        }
        return score;
    }
    return 0;
}

void WifiBattleMatchNet_StartReport(WifiBattleMatchNet *p_work, u32 mode, u32 kind, u32 rule,
                                    const WifiBattleMatchBattleResult *battleResult, u32 partialReport) {
    p_work->reportFlag = 0;
    p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC;
    p_work->authoritativeReport = 1;
    p_work->commandCheckErrorReceived = 0;
    p_work->flagInfoReceived = 0;
    p_work->mode = mode;
    p_work->partialReport = partialReport;
    p_work->requestSent = 0;
    p_work->hasPeerReportInfo = 0;
    p_work->reportSubmitted = 0;
    if (mode == WIFI_BATTLE_MATCH_REPORT_MODE_START) {
        switch (kind) {
        case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
            p_work->resultFunction = WifiBattleMatchNet_SetCompetitionStart;
            break;
        case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
            p_work->resultFunction = WifiBattleMatchNet_SetRatingStart;
            break;
        default:
            GFL_ASSERT(0);
            break;
        }
    } else if (mode == WIFI_BATTLE_MATCH_REPORT_MODE_RESULT) {
        if (partialReport != 0) {
            switch (kind) {
            case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
                p_work->resultFunction = WifiBattleMatchNet_SetNoRating1C;
                break;
            case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
                p_work->resultFunction = WifiBattleMatchNet_SetNoRating1B;
                break;
            default:
                GFL_ASSERT(0);
                break;
            }
        } else {
            GFL_NetIsParent();
            p_work->param.format = rule;
            p_work->param.outcome = battleResult->result;
            p_work->param.ownCommandCheckError = battleResult->ownCommandCheckError;
            switch (kind) {
            case WIFI_BATTLE_MATCH_MATCH_MODE_COMPETITION:
                p_work->resultFunction = WifiBattleMatchNet_SetCupBattleResult;
                break;
            case WIFI_BATTLE_MATCH_MATCH_MODE_RATING:
                p_work->resultFunction = WifiBattleMatchNet_SetBattleResult;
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

u32 WifiBattleMatchNet_ReportMain(WifiBattleMatchNet *p_work, u32 *out) {
    GFLNetErrorInfo *netError;
    int err;

    if (out != NULL) {
        *out = p_work->reportSubmitted;
    }
    netError = NetState_GetErrorInfo();
    if ((u32)(netError->type - 0x3f0) <= 1) {
        p_work->partialReport = TRUE;
    }
    if (GFL_NetErrorCheck() == 1) {
        if (netError->errorType == DWC_ETYPE_DISCONNECT || netError->errorType == DWC_ETYPE_SHUTDOWN_FM) {
            WifiBattleMatchNet_EndRequests(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
    } else if (p_work->partialReport == 0 && GFL_NetErrorCheck() == WIFI_BATTLE_MATCH_NET_ERROR_END_CONNECTION) {
        WifiBattleMatchNet_EndRequests(p_work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    if (p_work->partialReport != 0 && p_work->mode != WIFI_BATTLE_MATCH_REPORT_MODE_START && p_work->requestSent == 0 &&
        p_work->state > WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION &&
        p_work->state < WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION) {
        p_work->hasPeerReportInfo = 0;
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION;
    }
    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC:
        if (p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_START,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC:
        if (p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_START,
                                              WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
                   p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_VALUE;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_VALUE:
        if (p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else if (WifiBattleMatchNet_SendCommandCheckError(p_work, &p_work->param.ownCommandCheckError) ||
                   p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_TAKE_VALUE;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_TAKE_VALUE:
        if (p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        } else if (WifiBattleMatchNet_TakeCommandCheckError(p_work, &p_work->param.otherCommandCheckError) ||
                   p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP:
        p_work->counter = 0;
        p_work->competitionServiceOpen = TRUE;
        err = Sc_Startup(0xb5f, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&p_work->error, err, 1937);
            WifiBattleMatchNet_EndRequests(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_GET_CERTIFICATE;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_GET_CERTIFICATE:
        err = Sc_GetCertificate(&p_work->p_data->mine.certificate);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&p_work->error, err, 1953);
            WifiBattleMatchNet_EndRequests(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_CREATE_SESSION:
        if (GFL_NetIsParent() || p_work->partialReport != 0) {
            p_work->counter++;
            err = Sc_CreateSession(WifiBattleMatchNet_OnRequestDone, 100, p_work);
            p_work->requestSent = TRUE;
            if (err != 0) {
                WifiBattleMatchNet_SetDwcError(&p_work->error, err, 1971);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            p_work->timer = 0;
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION;
        } else {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SESSION:
        if (p_work->counter == 0) {
            WifiBattleMatchNet_CopySessionId(p_work->p_data->mine.sessionId);
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION;
        } else {
            if (p_work->timer++ > 3600) {
                WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 1999);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            Sc_Update();
            if (p_work->errorCode != 0) {
                WifiBattleMatchNet_SetDwcError(&p_work->error, p_work->errorCode, 2007);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_SESSION:
        if (p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION;
        } else {
            WifiBattleMatchNet_CopyConnectionId(p_work->p_data->mine.connectionId);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_SESSION,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_SESSION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_SESSION:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_SESSION,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SHARE_SESSION:
        if (GFL_NetIsParent() || p_work->partialReport != 0) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_INFO, 0x68,
                                   &p_work->p_data->mine) ||
                p_work->partialReport != 0) {
                p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION;
            }
        } else if (p_work->flagInfoReceived != 0 || p_work->partialReport != 0) {
            p_work->flagInfoReceived = 0;
            err = Sc_SetSessionId(p_work->p_data->theirs.sessionId);
            WifiBattleMatchNet_CopySessionId(p_work->p_data->mine.sessionId);
            if (err != 0) {
                WifiBattleMatchNet_SetDwcError(&p_work->error, err, 2061);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SET_INTENTION:
        p_work->counter++;
        err = Sc_SetReportIntention(p_work->authoritativeReport, WifiBattleMatchNet_OnRequestDoneWithData, 100, p_work);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&p_work->error, err, 2077);
            WifiBattleMatchNet_EndRequests(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->timer = 0;
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_INTENTION;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_INTENTION:
        if (p_work->counter == 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INTENTION;
        } else {
            if (p_work->timer++ > 3600) {
                WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 2098);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            Sc_Update();
            if (p_work->errorCode != 0) {
                WifiBattleMatchNet_SetDwcError(&p_work->error, p_work->errorCode, 2106);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INTENTION:
        if (p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT;
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INTENTION,
                                     WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INTENTION;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INTENTION:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INTENTION,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_PARENT;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_PARENT:
        if (GFL_NetIsParent()) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_INFO, 0x68,
                                   &p_work->p_data->mine) ||
                p_work->partialReport != 0) {
                p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD;
            }
        } else if (p_work->flagInfoReceived != 0 || p_work->partialReport != 0) {
            if (p_work->partialReport == 0) {
                p_work->hasPeerReportInfo = TRUE;
            }
            p_work->flagInfoReceived = 0;
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SEND_INFO_CHILD:
        if (!GFL_NetIsParent()) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_INFO, 0x68,
                                   &p_work->p_data->mine) ||
                p_work->partialReport != 0) {
                p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO;
            }
        } else if (p_work->flagInfoReceived != 0 || p_work->partialReport != 0) {
            if (p_work->partialReport == 0) {
                p_work->hasPeerReportInfo = TRUE;
            }
            p_work->flagInfoReceived = 0;
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_INFO:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INFO,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INFO;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_INFO:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_INFO,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT:
        err = WifiBattleMatchNet_SendBattleResult(&p_work->p_data->mine, &p_work->p_data->theirs, &p_work->param,
                                                  p_work->authoritativeReport, p_work->resultFunction,
                                                  p_work->partialReport, p_work->mode, p_work->hasPeerReportInfo);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&p_work->error, err, 2221);
            WifiBattleMatchNet_EndRequests(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SUBMIT_REPORT;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SUBMIT_REPORT:
        p_work->counter++;
        err = Sc_SubmitReport(p_work->p_data->mine.connection, p_work->authoritativeReport,
                              WifiBattleMatchNet_OnRequestDone2, 100, p_work);
        if (err != 0) {
            WifiBattleMatchNet_SetDwcError(&p_work->error, err, 2236);
            WifiBattleMatchNet_EndRequests(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->timer = 0;
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SUBMIT;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SUBMIT:
        if (p_work->counter == 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_END;
        } else {
            if (p_work->timer++ > 3600) {
                WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 2256);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
            Sc_Update();
            if (p_work->errorCode != 0) {
                WifiBattleMatchNet_SetDwcError(&p_work->error, p_work->errorCode, 2264);
                WifiBattleMatchNet_EndRequests(p_work);
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_END:
        p_work->reportSubmitted = TRUE;
        WifiBattleMatchNet_EndRequests(p_work);
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_END;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_SYNC_END:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_END,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_END;
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_WAIT_SYNC_END:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_REPORT_END,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH) ||
            p_work->partialReport != 0) {
            p_work->state = WIFI_BATTLE_MATCH_REPORT_SEQUENCE_DONE;
        }
        break;
    case WIFI_BATTLE_MATCH_REPORT_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

u32 WifiBattleMatchNet_GetPeerCommandCheckError(WifiBattleMatchNet *p_work) {
    return p_work->receivedCommandCheckError;
}

static void WifiBattleMatchNet_OnRequestDone(int error, void *data) {
    WifiBattleMatchNet *p_work = data;

    if (error != 0) {
        p_work->errorCode = error;
    }
    p_work->counter--;
}

static void WifiBattleMatchNet_OnRequestDoneWithData(int error, void *data) {
    WifiBattleMatchNet *p_work = data;
    WifiBattleMatchNetInfo *mine = &p_work->p_data->mine;

    if (error == 0) {
        MI_CpuCopy8(Sc_GetConnectionId(), mine->connectionId, 0x28);
    } else {
        p_work->errorCode = error;
    }
    p_work->counter--;
}

static void WifiBattleMatchNet_OnRequestDone2(int error, void *data) {
    WifiBattleMatchNet *p_work = data;

    if (error != 0) {
        p_work->errorCode = error;
    }
    p_work->counter--;
}

static void WifiBattleMatchNet_EndRequests(WifiBattleMatchNet *p_work) {
    if (p_work->competitionServiceOpen == 1) {
        if (p_work->state > WIFI_BATTLE_MATCH_REPORT_SEQUENCE_BUILD_REPORT) {
            Sc_FreeReport(p_work->p_data->mine.connection);
        }
        if (p_work->state >= WIFI_BATTLE_MATCH_REPORT_SEQUENCE_STARTUP) {
            Sc_Shutdown();
        }
        p_work->competitionServiceOpen = 0;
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
    WifiBattleMatchNet *p_work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        MI_CpuCopy8(data, &p_work->p_data->theirs, 0x68);
        p_work->flagInfoReceived = 1;
    }
}

static void WifiBattleMatchNet_OnPlayerInfoReceived(int netId, int size, const void *data, void *arg,
                                                    NetHandle *handle) {
    WifiBattleMatchNet *p_work = arg;
    PlayerInfo *info = GameData_GetPlayerInfoByNetID(p_work->gameData, netId);

    MI_CpuCopy8(data, info, PlayerInfo_GetSize());
    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        p_work->flagPlayerInfoReceived = 1;
    }
}

static void *WifiBattleMatchNet_GetRecvBuffer(int netId, void *data, int size) {
    WifiBattleMatchNet *p_work = data;

    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        GFL_ASSERT(0);
        return NULL;
    }
    return p_work->recvBuffer;
}

static void WifiBattleMatchNet_OnCancelSearchReceived(int netId, int size, const void *data, void *arg,
                                                      NetHandle *handle) {
    WifiBattleMatchNet *p_work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        p_work->cancelSearchReceived = 1;
    }
}

static void WifiBattleMatchNet_OnPartyReceived(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiBattleMatchNet *p_work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        p_work->flagPartyReceived = 1;
    }
}

static void WifiBattleMatchNet_OnValidationErrorsReceived(int netId, int size, const void *data, void *arg,
                                                          NetHandle *handle) {
    WifiBattleMatchNet *p_work = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        p_work->validationErrorsReceived = 1;
    }
}

static void WifiBattleMatchNet_OnCommandCheckErrorReceived(int netId, int size, const void *data, void *arg,
                                                           NetHandle *handle) {
    WifiBattleMatchNet *p_work = arg;
    u32 value = *(const u32 *)data;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        p_work->receivedCommandCheckError = value;
        p_work->commandCheckErrorReceived = 1;
    }
}

static void WifiBattleMatchNet_OnPersonReceived(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiBattleMatchNet *p_work = arg;
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(p_work->gameData));

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        JoinAvenuePerson *person = (JoinAvenuePerson *)data;

        JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_ARRIVAL_METHOD, JOIN_AVENUE_ARRIVAL_RANDOM_MATCHUP);
        if (p_work->opponentNameRejected != 0) {
            MessageData *messageData =
                GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, p_work->messageHeapId);
            StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, WIFI_BATTLE_MATCH_DEFAULT_NAME);

            GFL_MessageDataFree(messageData);
            JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_NAME, (u32)GFL_StringBufGetStringPtr(name));
            GFL_StringBufFree(name);
        }
        JoinAvenue_Add(joinAvenue, p_work->gameData, person, 1);
        p_work->flagPersonReceived = 1;
    }
}

void WifiBattleMatchNet_StartRead(WifiBattleMatchNet *p_work, int recordId, int kind, void *out) {
    p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP;
    p_work->recordOutput = out;
    p_work->recordIdArg = recordId;
    switch (kind) {
    case WIFI_BATTLE_MATCH_READ_ARENA:
        p_work->tableNames = WifiBattleMatchNet_GetArenaFieldNames();
        p_work->table_name_number = WifiBattleMatchNet_GetArenaFieldCount();
        p_work->recordsFunction = WifiBattleMatchNet_ReadArena;
        break;
    case WIFI_BATTLE_MATCH_READ_WIFICUP:
        p_work->tableNames = WifiBattleMatchNet_GetWifiCupFieldNames();
        p_work->table_name_number = WifiBattleMatchNet_GetWifiCupFieldCount();
        p_work->recordsFunction = WifiBattleMatchNet_ReadWifiCup;
        break;
    case WIFI_BATTLE_MATCH_READ_RECORD_ID:
        p_work->tableNames = &sRecordIdTable;
        p_work->table_name_number = 1;
        p_work->recordsFunction = WifiBattleMatchNet_ReadRecordId;
        break;
    case WIFI_BATTLE_MATCH_READ_WIFICUP_PARTY:
        p_work->tableNames = &sWifiCupPartyTable;
        p_work->table_name_number = 1;
        p_work->recordsFunction = WifiBattleMatchNet_ReadWifiCupParty;
        break;
    case WIFI_BATTLE_MATCH_READ_LAST_LOGIN:
        p_work->tableNames = &sLastLoginTable;
        p_work->table_name_number = 1;
        p_work->recordsFunction = WifiBattleMatchNet_ReadLastLogin;
        break;
    }
}

u32 WifiBattleMatchNet_ReadMain(WifiBattleMatchNet *p_work) {
    int err;

    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP:
        err = Gdb_Startup(WIFI_BATTLE_MATCH_GAMESPY_GAME_ID, p_work->userData, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 3674);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST:
        // GFL_ASSERT written out: the game prints the names this code had before, for table_name_number
        // (table_name_num)
        if (!(p_work->table_name_number < WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX)) {
            GFL_DebugAssertFail("", 0, "p_wk->table_name_num < WBM_GDB_FIELD_TABLE_MAX");
        }
        if (p_work->recordIdArg == -1) {
            err = Gdb_GetMyRecords(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, p_work->tableNames, p_work->table_name_number,
                                   WifiBattleMatchNet_OnRecords, p_work);
        } else {
            err = Gdb_GetSpecificRecords(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, &p_work->recordIdArg, 1, p_work->tableNames,
                                         p_work->table_name_number, WifiBattleMatchNet_OnRecords, p_work);
        }
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 3701);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT;
        p_work->timer = 0;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT:
        if (p_work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 3714);
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else {
            Gdb_Update();
            err = Gdb_GetState();
            if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
                WifiBattleMatchNet_SetGdbSubError1(&p_work->error, err, 3729);
                p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
            } else if (err == GDB_STATE_IDLE) {
                p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT:
        err = Gdb_GetResult();
        if (err == WIFI_BATTLE_MATCH_GDB_RESULT_PENDING) {
            WifiBattleMatchNet_SetGdbSubError2(&p_work->error, err, 3748);
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else if (err != WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS) {
            WifiBattleMatchNet_SetGdbSubError2(&p_work->error, err, 3754);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else {
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_END;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_END:
        WifiBattleMatchNet_EndGdb(p_work);
        p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL:
        err = Gdb_Cancel();
        if (err == 0) {
            p_work->timer = 0;
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL;
        } else {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 3785);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL:
        if (p_work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 3797);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        Gdb_Update();
        err = Gdb_GetState();
        if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else if (err == GDB_STATE_IDLE) {
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED:
        WifiBattleMatchNet_EndGdb(p_work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

static void WifiBattleMatchNet_EndGdb(WifiBattleMatchNet *p_work) {
    Gdb_Shutdown();
}

static void WifiBattleMatchNet_BuildProfileRecord(WifiBattleMatchNet *p_work) {
    PlayerInfo *info = GetGameDataPlayerInfo(p_work->gameData);

    p_work->record[0].name = "MYSTATUS";
    p_work->record[0].type = GDB_FIELD_BINARY;
    p_work->record[0].value.binaryData.data = info;
    p_work->record[0].value.binaryData.size = 0x20;
    WifiBattleMatchNet_GetLoginDate(p_work->loginDate);
    p_work->record[1].name = "LAST_LOGIN_DATETIME";
    p_work->record[1].type = GDB_FIELD_BINARY;
    p_work->record[1].value.binaryData.data = p_work->loginDate;
    p_work->record[1].value.binaryData.size = 6;
    p_work->record[2].name = "INITIAL_PROFILE_ID";
    p_work->record[2].type = GDB_FIELD_INT;
    p_work->record[2].value.intValue = p_work->profileId;
    p_work->record[3].name = "NOW_PROFILE_ID";
    p_work->record[3].type = GDB_FIELD_INT;
    p_work->record[3].value.intValue = WifiBattleMatchNet_GetGSID(p_work);
    p_work->table_name_number = 4;
}

static void WifiBattleMatchNet_OnRecords(int recordNum, GdbField **records, void *data, int fieldNum) {
    WifiBattleMatchNet *p_work = data;
    int i;
    int j;

    p_work->recordsFunction(recordNum, records, p_work->recordOutput, p_work->table_name_number);
    if (p_work->recordIdArg == -1) {
        for (i = 0; i < recordNum; i++) {
            for (j = 0; j < p_work->table_name_number; j++) {
                GdbField *field = &records[i][j];

                if (_STD_CompareNString(field->name, "recordid") == 0) {
                    p_work->p_data->sake_recordID = field->value.intValue;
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

void WifiBattleMatchNet_StartWrite(WifiBattleMatchNet *p_work, int kind, void *data) {
    p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP;
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_data->sake_recordID != 0)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_data->sake_recordID != 0");
    }
    switch (kind) {
    case WIFI_BATTLE_MATCH_WRITE_WIFICUP:
        p_work->record[0].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_ELO_RATING_1V1_WIFICUP);
        p_work->record[0].type = GDB_FIELD_INT;
        p_work->record[0].value.intValue = 1500;
        p_work->record[1].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_CHEATS_WIFICUP_COUNTER);
        p_work->record[1].type = GDB_FIELD_INT;
        p_work->record[1].value.intValue = 0;
        p_work->record[2].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_DISCONNECTS_WIFICUP_COUNTER);
        p_work->record[2].type = GDB_FIELD_INT;
        p_work->record[2].value.intValue = 0;
        p_work->record[3].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_WIFICUP_LOSE);
        p_work->record[3].type = GDB_FIELD_INT;
        p_work->record[3].value.intValue = 0;
        p_work->record[4].name = WifiBattleMatchNet_GetArenaFieldName(ARENA_NUMBER_WIFICUP_WIN);
        p_work->record[4].type = GDB_FIELD_INT;
        p_work->record[4].value.intValue = 0;
        p_work->record[5].name = "WIFICUP_POKEMON_PARTY";
        p_work->record[5].type = GDB_FIELD_BINARY;
        p_work->record[5].value.binaryData.data = data;
        p_work->record[5].value.binaryData.size = 1332;
        p_work->table_name_number = 6;
        break;
    case WIFI_BATTLE_MATCH_WRITE_LAST_LOGIN:
        WifiBattleMatchNet_GetLoginDate(p_work->loginDate);
        p_work->table_name_number = 1;
        p_work->record[0].name = "LAST_LOGIN_DATETIME";
        p_work->record[0].type = GDB_FIELD_BINARY;
        p_work->record[0].value.binaryData.data = p_work->loginDate;
        p_work->record[0].value.binaryData.size = 6;
        break;
    case WIFI_BATTLE_MATCH_WRITE_PROFILE:
        WifiBattleMatchNet_BuildProfileRecord(p_work);
        break;
    case WIFI_BATTLE_MATCH_WRITE_RECORD_DATA:
        p_work->recordData = *(WifiBattleMatchNetRecordData *)data;
        p_work->table_name_number = 2;
        p_work->record[0].name = sRecordDataTables[p_work->recordData.slot];
        p_work->record[0].type = GDB_FIELD_BINARY;
        p_work->record[0].value.binaryData.data = p_work->recordData.data;
        p_work->record[0].value.binaryData.size = 0x50;
        p_work->record[1].name = "RECORD_SAVE_IDX";
        p_work->record[1].type = GDB_FIELD_BYTE;
        p_work->record[1].value.byteValue = (p_work->recordData.slot + 1) % 6;
        break;
    }
}

u32 WifiBattleMatchNet_WriteMain(WifiBattleMatchNet *p_work) {
    int err;

    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_STARTUP:
        err = Gdb_Startup(WIFI_BATTLE_MATCH_GAMESPY_GAME_ID, p_work->userData, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 4556);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_REQUEST:
        // GFL_ASSERT written out: the game prints the names this code had before, for table_name_number
        // (table_name_num)
        if (!(p_work->table_name_number < WIFI_BATTLE_MATCH_GDB_FIELD_TABLE_MAX)) {
            GFL_DebugAssertFail("", 0, "p_wk->table_name_num < WBM_GDB_FIELD_TABLE_MAX");
        }
        err = Gdb_UpdateRecord(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, p_work->p_data->sake_recordID, p_work->record,
                               p_work->table_name_number);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 4569);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->timer = 0;
        p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT;
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT:
        if (p_work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 4582);
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else {
            Gdb_Update();
            err = Gdb_GetState();
            if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
                WifiBattleMatchNet_SetGdbSubError1(&p_work->error, err, 4593);
                p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
            } else if (err == GDB_STATE_IDLE) {
                p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_RESULT:
        err = Gdb_GetResult();
        if (err == WIFI_BATTLE_MATCH_GDB_RESULT_PENDING) {
            WifiBattleMatchNet_SetGdbSubError2(&p_work->error, err, 4612);
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL;
        } else if (err != WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS) {
            WifiBattleMatchNet_EndGdb(p_work);
            WifiBattleMatchNet_SetGdbSubError2(&p_work->error, err, 4619);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else {
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_END;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_END:
        WifiBattleMatchNet_EndGdb(p_work);
        p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE;
        // fall through
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_DONE:
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_CANCEL:
        err = Gdb_Cancel();
        if (err == 0) {
            p_work->timer = 0;
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL;
        } else {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 4649);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_WAIT_CANCEL:
        if (p_work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 4661);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        Gdb_Update();
        err = Gdb_GetState();
        if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else if (err == GDB_STATE_IDLE) {
            p_work->state = WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_GDB_SEQUENCE_FAILED:
        WifiBattleMatchNet_EndGdb(p_work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_StartCreateRecord(WifiBattleMatchNet *p_work) {
    p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_STARTUP;
    WifiBattleMatchNet_BuildProfileRecord(p_work);
}

u32 WifiBattleMatchNet_CreateRecordMain(WifiBattleMatchNet *p_work) {
    int err;

    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_STARTUP:
        err = Gdb_Startup(WIFI_BATTLE_MATCH_GAMESPY_GAME_ID, p_work->userData, 0);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 4736);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_REQUEST;
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_REQUEST:
        err = Gdb_CreateRecord(WIFI_BATTLE_MATCH_GDB_TABLE_NAME, p_work->record, p_work->table_name_number,
                               &p_work->p_data->sake_recordID);
        if (err != 0) {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 4750);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        p_work->timer = 0;
        p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT;
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT:
        if (p_work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 4762);
            p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL;
        } else {
            Gdb_Update();
            err = Gdb_GetState();
            if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
                WifiBattleMatchNet_SetGdbSubError1(&p_work->error, err, 4774);
                p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL;
            } else if (err == GDB_STATE_IDLE) {
                p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_RESULT;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_RESULT:
        err = Gdb_GetResult();
        if (err == WIFI_BATTLE_MATCH_GDB_RESULT_PENDING) {
            WifiBattleMatchNet_SetGdbSubError2(&p_work->error, err, 4794);
            p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL;
        } else if (err != WIFI_BATTLE_MATCH_GDB_RESULT_SUCCESS) {
            WifiBattleMatchNet_EndGdb(p_work);
            WifiBattleMatchNet_SetGdbSubError2(&p_work->error, err, 4801);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else {
            if (p_work->p_data->sake_recordID == 0) {
                WifiBattleMatchNet_SetTimeoutError(&p_work->error, 2, 4807);
            }
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_SUCCESS;
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_CANCEL:
        err = Gdb_Cancel();
        if (err == 0) {
            p_work->timer = 0;
            p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT_CANCEL;
        } else {
            WifiBattleMatchNet_SetGdbError(&p_work->error, err, 4826);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_WAIT_CANCEL:
        if (p_work->timer++ > 3600) {
            WifiBattleMatchNet_SetTimeoutError(&p_work->error, 1, 4838);
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        Gdb_Update();
        err = Gdb_GetState();
        if (err == GDB_STATE_OFF || err == WIFI_BATTLE_MATCH_GDB_STATE_ERROR) {
            WifiBattleMatchNet_EndGdb(p_work);
            return WIFI_BATTLE_MATCH_NET_FAILED;
        } else if (err == GDB_STATE_IDLE) {
            p_work->state = WIFI_BATTLE_MATCH_CREATE_SEQUENCE_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_CREATE_SEQUENCE_FAILED:
        WifiBattleMatchNet_EndGdb(p_work);
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

u32 WifiBattleMatchNet_GetRecordId(WifiBattleMatchNet *p_work) {
    return p_work->p_data->sake_recordID;
}

BOOL WifiBattleMatchNet_SendPlayerInfo(WifiBattleMatchNet *p_work, const WifiBattleMatchPlayer *data) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToMachine(handle, toServer, WIFI_BATTLE_MATCH_NET_COMMAND_PLAYER_INFO,
                                       PokemonParty_GetSaveDataSize() + 0xd4, data, TRUE, TRUE, TRUE);
}

BOOL WifiBattleMatchNet_TakePlayerInfo(WifiBattleMatchNet *p_work, void **out) {
    u32 flag = p_work->flagPlayerInfoReceived;

    if (flag != 0) {
        p_work->flagPlayerInfoReceived = 0;
        *out = p_work->recvBuffer;
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendParty(WifiBattleMatchNet *p_work, PokemonParty *party) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToMachine(handle, toServer, WIFI_BATTLE_MATCH_NET_COMMAND_PARTY,
                                       PokemonParty_GetSaveDataSize(), party, TRUE, TRUE, TRUE);
}

BOOL WifiBattleMatchNet_TakeParty(WifiBattleMatchNet *p_work, PokemonParty *party) {
    u32 flag = p_work->flagPartyReceived;

    if (flag != 0) {
        p_work->flagPartyReceived = 0;
        MI_CpuCopy8(p_work->recvBuffer, party, PokemonParty_GetSaveDataSize());
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendValidationErrors(WifiBattleMatchNet *p_work, const u32 *data) {
    BOOL toServer = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;

    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), toServer, WIFI_BATTLE_MATCH_NET_COMMAND_VALIDATION_ERRORS, 4,
                                       data, TRUE, TRUE, TRUE);
}

BOOL WifiBattleMatchNet_TakeValidationErrors(WifiBattleMatchNet *p_work, u32 *out) {
    u32 flag = p_work->validationErrorsReceived;

    if (flag != 0) {
        p_work->validationErrorsReceived = 0;
        MI_CpuCopy8(p_work->recvBuffer, out, 4);
    }
    return flag;
}

BOOL WifiBattleMatchNet_SendCommandCheckError(WifiBattleMatchNet *p_work, const void *data) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_NET_COMMAND_COMMAND_CHECK_ERROR, 4, data);
}

BOOL WifiBattleMatchNet_TakeCommandCheckError(WifiBattleMatchNet *p_work, u32 *out) {
    u32 flag = p_work->commandCheckErrorReceived;

    if (flag != 0) {
        p_work->commandCheckErrorReceived = 0;
        *out = p_work->receivedCommandCheckError;
    }
    return flag;
}

void WifiBattleMatchNet_InitDownload(WifiBattleMatchNet *p_work, s32 profileId) {
    p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_INIT;
    p_work->downloading = 0;
    MI_CpuFill8(p_work->downloadAttribute, 0, 10);
    MI_CpuFill8(&p_work->downloadFile, 0, sizeof(DWCNdFileInfo));
    STD_TSPrintf(p_work->downloadAttribute, "%d", profileId);
}

u32 WifiBattleMatchNet_DownloadMain(WifiBattleMatchNet *p_work) {
    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_INIT:
        if (!DWC_NdInitAsync(WifiBattleMatchNet_OnDownload, "IRAO", "WX9x7Zh6J3aBC4zQ")) {
            return WIFI_BATTLE_MATCH_DOWNLOAD_ERROR;
        }
        p_work->downloading = TRUE;
        WifiBattleMatchNet_StartDownloadWait(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_SET_ATTRIBUTE);
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_SET_ATTRIBUTE:
        if (!DWC_NdSetAttr("REGCARD_E", p_work->downloadAttribute, "")) {
            WifiBattleMatchNet_StartDownloadEnd(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        } else {
            p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE_LIST;
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE_LIST:
        if (!DWC_NdGetFileListAsync(&p_work->downloadFile, 0, 1)) {
            WifiBattleMatchNet_StartDownloadEnd(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        } else {
            WifiBattleMatchNet_StartDownloadWait(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE);
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_GET_FILE:
        if (!WifiBattleMatchNet_IsAllZero((const u32 *)&p_work->downloadFile, sizeof(DWCNdFileInfo))) {
            if (!DWC_NdGetFileAsync(&p_work->downloadFile, (char *)&p_work->downloadBuffer,
                                    sizeof(p_work->downloadBuffer))) {
                WifiBattleMatchNet_StartDownloadEnd(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
            } else {
                sDownload.done = 0;
                sDownload.code = 0;
                p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVE;
            }
        } else if (!DWC_NdCleanupAsync()) {
            p_work->downloading = FALSE;
            return WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE;
        } else {
            WifiBattleMatchNet_StartDownloadWait(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_NO_FILE);
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVE:
        NdReportResults();
        if (p_work->timer++ > 7200) {
            NetState_RecordError(0, 0, 0, 0x3f7);
            WifiBattleMatchNet_StartDownloadCancel(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        }
        if (sDownload.done == 0) {
            if (DWC_NdGetProgress(&p_work->downloadReceived, &p_work->downloadSize) == 1) {
                u32 percent = p_work->downloadReceived * 100 / p_work->downloadSize;

                if (p_work->downloadPercent != percent) {
                    p_work->downloadPercent = percent;
                }
            }
        } else if (sDownload.code != 0) {
            if (sDownload.code == DWC_ND_ERROR_FATAL) {
                GFL_NetErrorAbort();
            } else {
                WifiBattleMatchNet_StartDownloadEnd(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
            }
        } else {
            if (!DWC_NdCleanupAsync()) {
                p_work->downloading = FALSE;
                return WIFI_BATTLE_MATCH_DOWNLOAD_ERROR;
            }
            WifiBattleMatchNet_StartDownloadWait(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVED);
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_RECEIVED:
        p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_CHECK;
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_CHECK:
        if (TournamentEntry_CheckCRC(&p_work->downloadBuffer)) {
            p_work->downloading = FALSE;
            return WIFI_BATTLE_MATCH_DOWNLOAD_SUCCESS;
        }
        p_work->downloading = FALSE;
        return WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_NO_FILE:
        p_work->downloading = FALSE;
        return WIFI_BATTLE_MATCH_DOWNLOAD_NO_FILE;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR:
        p_work->downloading = FALSE;
        return WIFI_BATTLE_MATCH_DOWNLOAD_ERROR;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT:
        NdReportResults();
        if (p_work->timer++ > 7200) {
            NetState_RecordError(0, 0, 0, 0x3f7);
            WifiBattleMatchNet_StartDownloadCancel(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
        }
        if (sDownload.code != 0) {
            if (sDownload.code == DWC_ND_ERROR_FATAL) {
                GFL_NetErrorAbort();
            } else {
                WifiBattleMatchNet_StartDownloadEnd(p_work, WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_ERROR);
            }
        }
        if (sDownload.done != 0) {
            sDownload.done = 0;
            if (sDownload.code == 0) {
                p_work->state = p_work->resumeState;
            }
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CLEANUP:
        NdReportResults();
        if (sDownload.done2 != 0) {
            sDownload.done2 = 0;
            p_work->state = p_work->resumeState;
        }
        break;
    case WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CANCEL:
        NdReportResults();
        if (sDownload.done != 0) {
            sDownload.done = 0;
            WifiBattleMatchNet_StartDownloadEnd(p_work, p_work->resumeState);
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
    WifiBattleMatchNet *p_work = data;

    if (type == DWC_ETYPE_SHUTDOWN_FM || type == DWC_ETYPE_DISCONNECT) {
        if (p_work->p_nhttp != NULL) {
            NHttpRap_EndRequest(p_work->p_nhttp);
            NHttpRap_Destroy(p_work->p_nhttp);
            p_work->p_nhttp = NULL;
        }
        WifiBattleMatchNet_EndRequests(p_work);
    }
}

static u32 WifiBattleMatchNet_OnDwcEvent(void *data, int code, int type, int error) {
    WifiBattleMatchNet *p_work = data;

    if (type == DWC_ETYPE_SHUTDOWN_FM || type == DWC_ETYPE_DISCONNECT) {
        return p_work->downloading;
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

void WifiBattleMatchNet_GetDownload(WifiBattleMatchNet *p_work, TournamentEntry *dest) {
    MI_CpuCopy8(&p_work->downloadBuffer, dest, sizeof(p_work->downloadBuffer));
}

static void WifiBattleMatchNet_StartDownloadWait(WifiBattleMatchNet *p_work, u32 nextState) {
    sDownload.done = 0;
    sDownload.code = 0;
    p_work->resumeState = nextState;
    p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT;
    p_work->timer = 0;
}

static void WifiBattleMatchNet_StartDownloadEnd(WifiBattleMatchNet *p_work, u32 nextState) {
    sDownload.done = 0;
    sDownload.code = 0;
    p_work->resumeState = nextState;
    p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CLEANUP;
    if (!DWC_NdCleanupAsync()) {
        p_work->resumeState = nextState;
    }
}

static void WifiBattleMatchNet_StartDownloadCancel(WifiBattleMatchNet *p_work, u32 nextState) {
    sDownload.done = 0;
    sDownload.code = 0;
    p_work->resumeState = nextState;
    p_work->state = WIFI_BATTLE_MATCH_DOWNLOAD_SEQUENCE_WAIT_CANCEL;
    if (!DWC_NdCancelAsync()) {
        p_work->resumeState = nextState;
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

void WifiBattleMatchNet_StartAccountRequest(WifiBattleMatchNet *p_work, HeapID heapId) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_nhttp == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_nhttp == NULL");
    }
    p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SEND;
    p_work->p_nhttp =
        NHttpRap_Create(heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(p_work->gameData)), p_work->loginBuffer);
}

u32 WifiBattleMatchNet_AccountRequestMain(WifiBattleMatchNet *p_work) {
    NHttpRap *p_nhttp = p_work->p_nhttp;

    if (p_nhttp == NULL) {
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SEND:
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_WORLDBATTLE_DOWNLOAD, p_nhttp)) {
            p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_START;
        }
        break;
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_START:
        if (NHttpRap_StartRequest(p_nhttp) == 0) {
            p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_POLL;
        } else {
            if (p_work->p_nhttp != NULL) {
                NHttpRap_Destroy(p_work->p_nhttp);
                p_work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_POLL: {
        int status = NHttpRap_GetStatus(p_nhttp);
        int result = NHttpRap_Poll(p_work->p_nhttp);

        if (result == 0) {
            WifiBattleMatchNetAnswer *answer = NHttpRap_GetAnswer(p_work->p_nhttp);

            switch (status) {
            case HTTP_STATUS_SERVICE_UNAVAILABLE:
                p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerExperiencingHighTraffic);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            case HTTP_STATUS_BAD_GATEWAY:
                p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerUndergoingMaintenanceCan);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            }
            p_work->httpValues = answer->values;
            if (answer->result == WIFI_BATTLE_MATCH_HTTP_RESULT_OK) {
                p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SUCCESS;
            } else {
                GFL_NetErrorRecordWifi(WifiBattleMatchNet_GetHttpResultMessage(answer->result));
                p_work->state = WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR;
            }
        } else if (result != NHTTP_STATUS_RUNNING) {
            if (p_work->p_nhttp != NULL) {
                NHttpRap_Destroy(p_work->p_nhttp);
                p_work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SERVER_ERROR:
        MI_CpuFill8(&p_work->httpValues, 0, sizeof(p_work->httpValues));
        if (p_work->p_nhttp != NULL) {
            NHttpRap_EndRequest(p_work->p_nhttp);
            NHttpRap_Destroy(p_work->p_nhttp);
            p_work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
    case WIFI_BATTLE_MATCH_ACCOUNT_SEQUENCE_SUCCESS:
        if (p_nhttp != NULL) {
            NHttpRap_Destroy(p_nhttp);
            p_work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_GetAccountValues(WifiBattleMatchNet *p_work, void *out) {
    WifiBattleMatchNetValues *values = out;

    *values = p_work->httpValues;
}

void WifiBattleMatchNet_StartPostRequest(WifiBattleMatchNet *p_work, const void *in, HeapID heapId) {
    const WifiBattleMatchNetValues *values = in;

    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_nhttp == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_nhttp == NULL");
    }
    p_work->p_nhttp =
        NHttpRap_Create(heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(p_work->gameData)), p_work->loginBuffer);
    p_work->postData = *values;
    p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SEND;
}

u32 WifiBattleMatchNet_PostRequestMain(WifiBattleMatchNet *p_work) {
    NHttpRap *p_nhttp = p_work->p_nhttp;

    if (p_nhttp == NULL) {
        return WIFI_BATTLE_MATCH_NET_FAILED;
    }
    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_SEND:
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_WORLDBATTLE_UPLOAD, p_nhttp)) {
            NHTTPSetPostDataRaw(NHttpRap_GetConnection(p_work->p_nhttp), &p_work->postData, sizeof(p_work->postData));
            p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_START;
        }
        break;
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_START:
        if (NHttpRap_StartRequest(p_nhttp) == 0) {
            p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_POLL;
        } else {
            if (p_work->p_nhttp != NULL) {
                NHttpRap_Destroy(p_work->p_nhttp);
                p_work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_POLL: {
        int status = NHttpRap_GetStatus(p_nhttp);
        int result = NHttpRap_Poll(p_work->p_nhttp);

        if (result == 0) {
            WifiBattleMatchNetAnswer *answer = NHttpRap_GetAnswer(p_work->p_nhttp);

            switch (status) {
            case HTTP_STATUS_SERVICE_UNAVAILABLE:
                p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerExperiencingHighTraffic);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            case HTTP_STATUS_BAD_GATEWAY:
                p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR;
                GFL_NetErrorRecordWifi(WifiError_Text_ServerUndergoingMaintenanceCan);
                return WIFI_BATTLE_MATCH_NET_RUNNING;
            }
            if (answer->result == WIFI_BATTLE_MATCH_HTTP_RESULT_OK) {
                p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SUCCESS;
            } else {
                GFL_NetErrorRecordWifi(WifiBattleMatchNet_GetHttpResultMessage(answer->result));
                p_work->state = WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR;
            }
        } else if (result != NHTTP_STATUS_RUNNING) {
            WifiBattleMatchNet_SetHttpError(&p_work->error, result, 5899);
            if (p_work->p_nhttp != NULL) {
                NHttpRap_Destroy(p_work->p_nhttp);
                p_work->p_nhttp = NULL;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_SERVER_ERROR:
        if (p_nhttp != NULL) {
            NHttpRap_EndRequest(p_nhttp);
            NHttpRap_Destroy(p_work->p_nhttp);
            p_work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
    case WIFI_BATTLE_MATCH_POST_SEQUENCE_SUCCESS:
        if (p_nhttp != NULL) {
            NHttpRap_Destroy(p_nhttp);
            p_work->p_nhttp = NULL;
        }
        return WIFI_BATTLE_MATCH_NET_SUCCESS;
    }
    return WIFI_BATTLE_MATCH_NET_RUNNING;
}

void WifiBattleMatchNet_StartNameCheck(WifiBattleMatchNet *p_work, PlayerInfo *info, u16 heapId) {
    StringBuf *name;
    const u16 *chars;
    u32 i;

    p_work->namePlayerInfo = info;
    name = copyTrainerNameToNewStringBuffer(info->name, p_work->messageHeapId);
    MI_CpuFill8(&p_work->nameCheck, 0, sizeof(p_work->nameCheck));
    p_work->nameCheck.heapId = heapId;
    chars = GFL_StringBufGetStringPtr(name);
    for (i = 0; i < GFL_StringBufGetCharCount(name) + 1; i++) {
        if (chars[i] == GFL_StringBufGetTerminator()) {
            p_work->nameCheck.name[i] = 0;
        } else {
            p_work->nameCheck.name[i] = chars[i];
        }
    }
    p_work->nameCheck.words = p_work->nameCheck.name;
    p_work->nameCheck.badWordCount = 0;
    DWC_CheckProfanityExAsync(&p_work->nameCheck.words, 1, NULL, 0, &p_work->nameCheck.result,
                              &p_work->nameCheck.badWordCount, 0x80);
    GFL_StringBufFree(name);
}

BOOL WifiBattleMatchNet_NameCheckMain(WifiBattleMatchNet *p_work, u32 *out) {
    BOOL done = DWC_CheckProfanityProcess() == DWC_PROF_STATE_SUCCESS;

    if (done) {
        *out = p_work->nameCheck.badWordCount > 0;
    }
    if (done == 1 && *out == 1) {
        MessageData *messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, p_work->messageHeapId);
        StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, WIFI_BATTLE_MATCH_DEFAULT_NAME);

        GFL_MessageDataFree(messageData);
        copyTrainerNameFromStringBuffer(p_work->namePlayerInfo, name);
        GFL_StringBufFree(name);
    }
    return done;
}

void WifiBattleMatchNet_StartPokemonCheck(WifiBattleMatchNet *p_work, void *data, int kind) {
    p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
    p_work->p_nhttp = NHttpRap_Create(
        p_work->messageHeapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(p_work->gameData)), p_work->loginBuffer);
    switch (kind) {
    case WIFI_BATTLE_MATCH_POKEMON_CHECK_ONE:
        NHttpRap_BeginPost(p_work->p_nhttp, p_work->messageHeapId, PokemonParty_GetPkmRawSize(), 0);
        NHttpRap_AddPostData(p_work->p_nhttp, data, PokemonParty_GetPkmRawSize());
        p_work->checkPokemonCount = 1;
        break;
    case WIFI_BATTLE_MATCH_POKEMON_CHECK_PARTY: {
        PokemonParty *party = data;
        u32 size = PokemonParty_GetPkmRawSize();
        int i;

        NHttpRap_BeginPost(p_work->p_nhttp, p_work->messageHeapId, PokemonParty_GetPkmCount(party) * size, 0);
        for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
            PartyPkm *pkm = PokemonParty_GetPkm(party, i);

            NHttpRap_AddPostData(p_work->p_nhttp, pkm, PokemonParty_GetPkmRawSize());
        }
        p_work->checkPokemonCount = PokemonParty_GetPkmCount(party);
        break;
    }
    }
}

u32 WifiBattleMatchNet_PokemonCheckMain(WifiBattleMatchNet *p_work, WifiBattleMatchNetCheck *out) {
    switch (p_work->state) {
    case WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND:
        if (NHttpRap_SendValidate(p_work->p_nhttp)) {
            if (NHttpRap_StartRequest(p_work->p_nhttp) == 0) {
                p_work->state++;
            } else {
                if (p_work->p_nhttp != NULL) {
                    NHttpRap_Destroy(p_work->p_nhttp);
                    p_work->p_nhttp = NULL;
                    p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_FAILED;
            }
        } else {
            if (p_work->p_nhttp != NULL) {
                NHttpRap_Destroy(p_work->p_nhttp);
                p_work->p_nhttp = NULL;
                p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    case WIFI_BATTLE_MATCH_CHECK_SEQUENCE_POLL: {
        int status = NHttpRap_GetStatus(p_work->p_nhttp);
        int result = NHttpRap_Poll(p_work->p_nhttp);

        if (result == 0) {
            switch (status) {
            case HTTP_STATUS_BAD_REQUEST:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_2);
                if (p_work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(p_work->p_nhttp);
                    NHttpRap_Destroy(p_work->p_nhttp);
                    NHttpRap_EndRequest(p_work->p_nhttp);
                    p_work->p_nhttp = NULL;
                    p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            case HTTP_STATUS_UNAUTHORIZED:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_3);
                if (p_work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(p_work->p_nhttp);
                    NHttpRap_Destroy(p_work->p_nhttp);
                    NHttpRap_EndRequest(p_work->p_nhttp);
                    p_work->p_nhttp = NULL;
                    p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            case HTTP_STATUS_REQUEST_TIMEOUT:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_5);
                if (p_work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(p_work->p_nhttp);
                    NHttpRap_Destroy(p_work->p_nhttp);
                    NHttpRap_EndRequest(p_work->p_nhttp);
                    p_work->p_nhttp = NULL;
                    p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            default:
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHelpVisit_4);
                if (p_work->p_nhttp != NULL) {
                    NHttpRap_FreePostData(p_work->p_nhttp);
                    NHttpRap_Destroy(p_work->p_nhttp);
                    NHttpRap_EndRequest(p_work->p_nhttp);
                    p_work->p_nhttp = NULL;
                    p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
                }
                return WIFI_BATTLE_MATCH_NET_SERVER_ERROR;
            case HTTP_STATUS_OK:
                p_work->state++;
                break;
            }
        } else if (result != NHTTP_STATUS_RUNNING) {
            WifiBattleMatchNet_SetHttpError(&p_work->error, result, 6159);
            NHttpRap_FreePostData(p_work->p_nhttp);
            if (p_work->p_nhttp != NULL) {
                NHttpRap_Destroy(p_work->p_nhttp);
                p_work->p_nhttp = NULL;
                p_work->state = WIFI_BATTLE_MATCH_CHECK_SEQUENCE_SEND;
            }
            return WIFI_BATTLE_MATCH_NET_FAILED;
        }
        break;
    }
    case WIFI_BATTLE_MATCH_CHECK_SEQUENCE_ANSWER: {
        void *answer = NHttpRap_GetAnswer(p_work->p_nhttp);
        u32 i;

        out->status = NHttpRap_GetCheckStatus(answer);
        for (i = 0; i < p_work->checkPokemonCount; i++) {
            out->result[i] = NHttpRap_GetCheckResult(answer, i);
        }
        if (out->status == 0) {
            MI_CpuCopy8(NHttpRap_GetCheckSignature(answer, p_work->checkPokemonCount), out->signature, 0x80);
        }
        NHttpRap_FreePostData(p_work->p_nhttp);
        if (p_work->p_nhttp != NULL) {
            NHttpRap_Destroy(p_work->p_nhttp);
            p_work->p_nhttp = NULL;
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

void WifiBattleMatchNet_ShowIcon(WifiBattleMatchNet *p_work, int show) {
    if (show != 0) {
        GFL_NetSetIconScreen(TRUE, p_work->messageHeapId);
    }
}

s32 WifiBattleMatchNet_GetGSID(WifiBattleMatchNet *p_work) {
    return WifiList_GetMyGSID(p_work->wifiList);
}
