#include "types.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "battle/battle_result.h"
#include "communication/communication_comm_entry_menu.h"
#include "constants/pokemon.h"
#include "constants/regulations.h"
#include "constants/version.h"
#include "constants/zones.h"
#include "field/actor/actor.h"
#include "field/gimmick/gimmick_battle_subway.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_message.h"
#include "field/script_facility/script_facility_script_command_battle_subway.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_system.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/battle/battle_record.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/interactive_sound/interactive_sound_switch_system.h"
#include "system/sound/interactive_sound/interactive_sound_system.h"
#include "system/zone/zone_data.h"
#include "tournament/battle_subway/battle_subway_event_wifi_battle_subway.h"
#include "tournament/battle_subway/battle_subway_script.h"
#include "tournament/battle_subway/battle_subway_wifi_battle_subway.h"

// The script plugin of the Battle Subway (plugin 1), commands from 1000. Command 1003 does most of the work, with its
// own command IDs: from 300 they need the subway's work

enum {
    BATTLE_SUBWAY_TOOL_GET_ZONE_MODE = 0,
    BATTLE_SUBWAY_TOOL_RESET_SYSTEM = 1,
    BATTLE_SUBWAY_TOOL_CLEAR_SAVED_PLAY = 2,
    BATTLE_SUBWAY_TOOL_GET_PLAY_SAVED = 3,
    BATTLE_SUBWAY_TOOL_SET_RETURN_WARP = 4,
    BATTLE_SUBWAY_TOOL_CLEAR_ON_TRAIN = 5,
    BATTLE_SUBWAY_TOOL_GET_MODE_STREAK = 6,
    BATTLE_SUBWAY_TOOL_RESET_SAVED_PLAY = 7,
    BATTLE_SUBWAY_TOOL_GET_SAVED_CAR_NUMBER = 8,
    BATTLE_SUBWAY_TOOL_GET_CURRENT_CAR_NUMBER = 11,
    BATTLE_SUBWAY_TOOL_GET_PLAYER_OBJ_CODE = 12,
    BATTLE_SUBWAY_TOOL_SET_ACTOR_HIDDEN = 13,
    BATTLE_SUBWAY_TOOL_GET_MODE_CLEARED = 14,
    BATTLE_SUBWAY_TOOL_SET_MODE_CLEARED = 15,
    BATTLE_SUBWAY_TOOL_GET_PARTNER_INTRO_SEEN = 16,
    BATTLE_SUBWAY_TOOL_SET_PARTNER_INTRO_SEEN = 17,
    BATTLE_SUBWAY_TOOL_START_TRAIN_EFFECT = 18,
    BATTLE_SUBWAY_TOOL_SET_TRAIN_ANIMATION = 19,
    BATTLE_SUBWAY_TOOL_SET_TRAIN_HIDDEN = 20,
    BATTLE_SUBWAY_TOOL_GET_SAVED_MODE = 21,
    BATTLE_SUBWAY_TOOL_IS_MULTI_MODE = 22,
    BATTLE_SUBWAY_TOOL_SET_ACTOR_HEIGHT = 23,
    BATTLE_SUBWAY_TOOL_ENABLE_ACTOR_HEIGHT_CALCULATION = 24,
    BATTLE_SUBWAY_TOOL_HAS_ACTOR = 25,
    BATTLE_SUBWAY_TOOL_GET_PASSENGER_MESSAGE = 26,
    BATTLE_SUBWAY_TOOL_GET_WIFI_RANK = 27,
    BATTLE_SUBWAY_TOOL_PROMOTE_WIFI_RANK = 28,
    BATTLE_SUBWAY_TOOL_CHECK_WIFI_DEMOTION = 29,
    BATTLE_SUBWAY_TOOL_GET_MODE_STAGE = 30,
    BATTLE_SUBWAY_TOOL_GET_PARTNER_OBJ_CODE = 31,
    BATTLE_SUBWAY_TOOL_HAS_BATTLE_BOX = 32,
    BATTLE_SUBWAY_TOOL_START_FIXED_TRAIN_EFFECT = 34,
    BATTLE_SUBWAY_TOOL_SET_ACTOR_FACING = 35,
    BATTLE_SUBWAY_TOOL_DISABLE_ACTOR_MOVEMENT = 36,
    BATTLE_SUBWAY_TOOL_SHOW_WIFI_LEADER_MESSAGE = 37,
    BATTLE_SUBWAY_TOOL_HAS_MODE_STAGE = 38,
    BATTLE_SUBWAY_TOOL_HAS_PASSENGER_GIFT = 39,
    BATTLE_SUBWAY_TOOL_GET_PASSENGER_GIFT_PROMPT = 40,
    BATTLE_SUBWAY_TOOL_GET_PASSENGER_GIFT_MESSAGE = 41,
    BATTLE_SUBWAY_TOOL_GET_PASSENGER_GIFT_ITEM = 42,
    BATTLE_SUBWAY_TOOL_GET_WIFI_LEADER_COUNT = 43,
    BATTLE_SUBWAY_TOOL_OPEN_YES_NO_MENU = 44,
    BATTLE_SUBWAY_TOOL_WARP_TO_ZONE_MODE = 45,
    BATTLE_SUBWAY_TOOL_SET_WIFI_RESULTS_PENDING = 100,
    BATTLE_SUBWAY_TOOL_GET_WIFI_RESULTS_PENDING = 101,
    BATTLE_SUBWAY_TOOL_UPLOAD_WIFI_RESULTS = 103,
    BATTLE_SUBWAY_TOOL_DOWNLOAD_WIFI_TRAIN = 104,
    BATTLE_SUBWAY_TOOL_DOWNLOAD_WIFI_LEADERS = 105,
    BATTLE_SUBWAY_TOOL_GET_DOWNLOADED_TRAIN_RANK = 106,
    BATTLE_SUBWAY_TOOL_HAS_WIFI_TRAIN = 107,
    BATTLE_SUBWAY_TOOL_SET_WIFI_RANKED_CHALLENGE = 108,
    BATTLE_SUBWAY_TOOL_GET_WIFI_RANKED_CHALLENGE = 109,
    BATTLE_SUBWAY_TOOL_HAS_WIFI_LEADERS = 110,
    BATTLE_SUBWAY_TOOL_SHOW_RECORDS = 111,
    BATTLE_SUBWAY_TOOL_GET_WIFI_LEADER_RANK = 112,
    BATTLE_SUBWAY_TOOL_GET_WIFI_LEADER_ROOM = 113,
    BATTLE_SUBWAY_TOOL_SELECT_MEMBERS = 300,
    BATTLE_SUBWAY_TOOL_SET_SELECTED_MEMBERS = 301,
    BATTLE_SUBWAY_TOOL_IS_WIN_MAX = 303,
    BATTLE_SUBWAY_TOOL_SET_LOSS_SCORE = 304,
    BATTLE_SUBWAY_TOOL_SET_CLEAR_SCORE = 305,
    BATTLE_SUBWAY_TOOL_SAVE_REST_PLAY = 306,
    BATTLE_SUBWAY_TOOL_CREATE_ROUND_TRAINERS = 307,
    BATTLE_SUBWAY_TOOL_GET_TRAINER_OBJ_CODE = 308,
    BATTLE_SUBWAY_TOOL_START_BATTLE = 309,
    BATTLE_SUBWAY_TOOL_GET_CURRENT_MODE = 310,
    BATTLE_SUBWAY_TOOL_SET_FIXED_REWARD = 311,
    BATTLE_SUBWAY_TOOL_GET_FIXED_REWARD = 312,
    BATTLE_SUBWAY_TOOL_ADD_BATTLE_POINTS = 313,
    BATTLE_SUBWAY_TOOL_SET_PARTNER_INDEX = 314,
    BATTLE_SUBWAY_TOOL_GET_PARTNER_INDEX = 315,
    BATTLE_SUBWAY_TOOL_DRAW_TRAINERS = 316,
    BATTLE_SUBWAY_TOOL_GET_MEMBER_SLOT = 317,
    BATTLE_SUBWAY_TOOL_CLEAR_RECEIVE_BUFFER = 319,
    BATTLE_SUBWAY_TOOL_SHOW_TRAINER_MESSAGE_TOP_RIGHT = 320,
    BATTLE_SUBWAY_TOOL_SAVE_MEMBERS = 321,
    BATTLE_SUBWAY_TOOL_WARP_TO_SAVED_MODE = 322,
    BATTLE_SUBWAY_TOOL_LOAD_MEMBERS = 323,
    BATTLE_SUBWAY_TOOL_SET_USE_BATTLE_BOX = 324,
    BATTLE_SUBWAY_TOOL_CHANGE_COMM_MULTI_MODE = 325,
    BATTLE_SUBWAY_TOOL_IS_SUPER_MODE = 326,
    BATTLE_SUBWAY_TOOL_PLACE_PASSENGERS = 329,
    BATTLE_SUBWAY_TOOL_SET_RETURN_SYNC_REQUIRED = 330,
    BATTLE_SUBWAY_TOOL_GET_RETURN_SYNC_REQUIRED = 331,
    BATTLE_SUBWAY_TOOL_IS_BATTLE_WON = 332,
    BATTLE_SUBWAY_TOOL_CLEAR_BATTLE_STATE = 333,
    BATTLE_SUBWAY_TOOL_SHOW_CAR_SWITCHES = 334,
    BATTLE_SUBWAY_TOOL_CREATE_PARTNERS = 335,
    BATTLE_SUBWAY_TOOL_GET_MEMBER_SPECIES = 336,
    BATTLE_SUBWAY_TOOL_SET_USE_EXISTING_NET = 337,
    BATTLE_SUBWAY_TOOL_GET_USE_EXISTING_NET = 338,
    BATTLE_SUBWAY_TOOL_CAN_PARTY_ENTER = 339,
    BATTLE_SUBWAY_TOOL_LOAD_BATTLE_BOX_COPY = 340,
    BATTLE_SUBWAY_TOOL_GET_REGULATION = 341,
    BATTLE_SUBWAY_TOOL_GET_MEMBER_COUNT = 342,
    BATTLE_SUBWAY_TOOL_CHECK_VIDEO_SLOT = 343,
    BATTLE_SUBWAY_TOOL_HAS_VIDEO_SLOT = 344,
    BATTLE_SUBWAY_TOOL_STORE_BATTLE_VIDEO = 345,
    BATTLE_SUBWAY_TOOL_SAVE_BATTLE_VIDEO = 346,
    BATTLE_SUBWAY_TOOL_FREE_BATTLE_SETUP = 347,
    BATTLE_SUBWAY_TOOL_SHOW_VIDEO_SAVE_SCREEN = 348,
    BATTLE_SUBWAY_TOOL_RESET_MODE_STAGE = 349,
    BATTLE_SUBWAY_TOOL_STOP_TRAIN_SHAKE = 350,
    BATTLE_SUBWAY_TOOL_GET_CURRENT_TRAINER = 351,
    BATTLE_SUBWAY_TOOL_SHOW_TRAINER_MESSAGE_BOTTOM_RIGHT = 352,
    BATTLE_SUBWAY_TOOL_ADD_WIFI_BATTLE_RECORD = 353,
    BATTLE_SUBWAY_TOOL_SET_VIDEO_SAVE_DISABLED = 354,
    BATTLE_SUBWAY_TOOL_GET_VIDEO_SAVE_DISABLED = 355,
    BATTLE_SUBWAY_TOOL_GET_USE_BATTLE_BOX = 356,
    BATTLE_SUBWAY_TOOL_ADVANCE_ROUND = 357,
    BATTLE_SUBWAY_TOOL_GET_WIN_COUNT = 358,
    BATTLE_SUBWAY_TOOL_START_MODE_STAGE = 359,
    BATTLE_SUBWAY_TOOL_START_COMM = 400,
    BATTLE_SUBWAY_TOOL_END_COMM = 401,
    BATTLE_SUBWAY_TOOL_WAIT_COMM_TIMING = 402,
    BATTLE_SUBWAY_TOOL_OPEN_PARENT_ENTRY_MENU = 403,
    BATTLE_SUBWAY_TOOL_OPEN_CHILD_ENTRY_MENU = 404,
    BATTLE_SUBWAY_TOOL_SEND_COMM_DATA = 405,
    BATTLE_SUBWAY_TOOL_WAIT_COMM_DATA = 406,
    BATTLE_SUBWAY_TOOL_GET_NET_ID = 407,
    BATTLE_SUBWAY_TOOL_START_IRC_MATCH = 408,
    BATTLE_SUBWAY_TOOL_GET_IRC_MATCH_RESULT = 409,
    BATTLE_SUBWAY_TOOL_ADD_MET_PARTNER = 410,
    BATTLE_SUBWAY_TOOL_GET_NET_PLAYER_0_OBJ_CODE = 411,
    BATTLE_SUBWAY_TOOL_GET_NET_PLAYER_1_OBJ_CODE = 412,
    BATTLE_SUBWAY_TOOL_MARK_NET_ERROR_SHOWN = 413,
    BATTLE_SUBWAY_TOOL_SET_NET_ERROR_PENDING = 414,
    BATTLE_SUBWAY_TOOL_HAS_NET_ERROR = 415,
    BATTLE_SUBWAY_TOOL_CAN_RECORD_BATTLE_VERSION = 416,
};

enum {
    BATTLE_SUBWAY_RULE_SINGLE = REGULATION_BATTLE_SUBWAY_SINGLE,
    BATTLE_SUBWAY_RULE_DOUBLE = REGULATION_BATTLE_SUBWAY_DOUBLE,
    BATTLE_SUBWAY_RULE_MULTI = REGULATION_BATTLE_SUBWAY_MULTI,
};

enum {
    BATTLE_SUBWAY_VIDEO_UNCHECKED = 0,
    BATTLE_SUBWAY_VIDEO_EMPTY = 1,
    BATTLE_SUBWAY_VIDEO_PRESENT = 2,
};

enum {
    BATTLE_SUBWAY_ENTRY_DONE = 0,
    BATTLE_SUBWAY_ENTRY_CANCELLED = 1,
    BATTLE_SUBWAY_ENTRY_ERROR = 2,
};

enum {
    BATTLE_SUBWAY_IRC_MATCH_READY = 0,
    BATTLE_SUBWAY_IRC_MATCH_QUIT = 1,
    BATTLE_SUBWAY_IRC_MATCH_BACK = 2,
};

#define BATTLE_SUBWAY_WORK_COMMAND_MIN 300
#define BATTLE_SUBWAY_NO_MODE_CLEAR_FLAG 11
#define BATTLE_SUBWAY_PASSENGER_END 0xffff

// Set while the player is on the subway
#define FLAG_BATTLE_SUBWAY_ON_TRAIN 0x965
#define BATTLE_SUBWAY_COUNT_MAX 9999

#define OVERLAY_EVENT_WIFI_BATTLE_SUBWAY OVERLAY_ID(9)

typedef struct {
    s16 x;
    s16 unk2;
    s16 z;
    s16 unk6;
} BSubwayActorPosition;

typedef struct {
    u16 objCode;
    u16 stage;
    s16 x;
    u16 unk6;
    s16 z;
    u16 messageId;
    u16 afterGiftMessageId;
    u16 itemId;
} BSubwayActor;

// The message window event of command 44
typedef struct {
    FieldScriptEnv *env;
    u16 *var;
    ListMenuUI *window;
    u32 cursorRow;
} BSubwayMessageEvent;

static const u16 sVideoModesByPlayMode[] = {
    BATTLE_RECORD_MODE_BATTLE_SUBWAY_SINGLE, BATTLE_RECORD_MODE_BATTLE_SUBWAY_DOUBLE,
    BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI,  BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI,
    BATTLE_RECORD_MODE_BATTLE_SUBWAY_SINGLE, BATTLE_RECORD_MODE_BATTLE_SUBWAY_SINGLE,
    BATTLE_RECORD_MODE_BATTLE_SUBWAY_DOUBLE, BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI,
    BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI
};
static const u16 sModeClearFlags[] = { BATTLE_SUBWAY_SCORE_FLAG_SINGLE_CLEARED,
                                       BATTLE_SUBWAY_SCORE_FLAG_DOUBLE_CLEARED,
                                       BATTLE_SUBWAY_SCORE_FLAG_MULTI_CLEARED,
                                       BATTLE_SUBWAY_SCORE_FLAG_MULTI_CLEARED,
                                       BATTLE_SUBWAY_NO_MODE_CLEAR_FLAG,
                                       BATTLE_SUBWAY_SCORE_FLAG_SUPER_SINGLE_CLEARED,
                                       BATTLE_SUBWAY_SCORE_FLAG_SUPER_DOUBLE_CLEARED,
                                       BATTLE_SUBWAY_SCORE_FLAG_SUPER_MULTI_CLEARED,
                                       BATTLE_SUBWAY_SCORE_FLAG_SUPER_MULTI_CLEARED };
static const u16 sMaleLeaderObjCodes[] = { 44, 11, 12, 48, 72, 28, 13, 71, 30, 32 };
static const u16 sFemaleLeaderObjCodes[] = { 33, 15, 16, 49, 53, 17, 31, 33, 45, 31 };
static const VecFx32 sTrainEffectPositions[] = {
    { 0x2d0000, -0x20000, 0xb6000 },
    { 0x2f0000, -0x30000, 0x97000 },
};
static const u32 sTrainModelsByPlayMode[] = { 0, 2, 4, 4, 6, 1, 3, 5, 5 };
static const BSubwayActorPosition sActorPositions[] = {
    { 70, 0, 16, 0 }, { 61, 0, 14, 0 }, { 47, 0, 16, 0 }, { 37, 0, 14, 0 }, { 26, 0, 16, 0 },
};
// The zones to warp to for each play mode
static const u32 sWarpZones[] = { ZONE_GEAR_STATION_2, ZONE_GEAR_STATION_4, ZONE_GEAR_STATION_6,
                                  ZONE_GEAR_STATION_6, ZONE_GEAR_STATION_8, ZONE_GEAR_STATION_3,
                                  ZONE_GEAR_STATION_5, ZONE_GEAR_STATION_7, ZONE_GEAR_STATION_7 };
static const u32 sStages[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 24, 32, 46, 146 };
static const VecFx32 sWarpPositions[] = {
    { 0xb8000, 0, 0xf8000 }, { 0xb8000, 0, 0xf8000 }, { 0xb8000, 0, 0xf8000 },
    { 0xb8000, 0, 0xf8000 }, { 0xb8000, 0, 0xf8000 }, { 0xb8000, 0, 0xf8000 },
    { 0xb8000, 0, 0xf8000 }, { 0xb8000, 0, 0xf8000 }, { 0xb8000, 0, 0xf8000 },
};
// The actors on each stage of the subway, until objCode 0xffff
static const BSubwayActor sActors[] = {
    { 11, 1, 71, 0, 17, 32, 0, 0 },     { 11, 4, 62, 0, 14, 33, 0, 0 },       { 15, 1, 66, 0, 14, 34, 0, 0 },
    { 15, 4, 50, 0, 16, 35, 0, 0 },     { 12, 1, 23, 0, 16, 36, 0, 0 },       { 12, 4, 41, 0, 14, 37, 0, 0 },
    { 16, 1, 35, 0, 16, 38, 0, 0 },     { 16, 4, 40, 0, 14, 39, 0, 0 },       { 48, 1, 61, 0, 13, 40, 0, 0 },
    { 48, 2, 31, 0, 14, 41, 0, 0 },     { 48, 4, 58, 0, 15, 42, 0, 0 },       { 48, 9, 22, 0, 13, 43, 0, 0 },
    { 48, 15, 42, 0, 17, 44, 0, 0 },    { 49, 2, 67, 0, 17, 45, 0, 0 },       { 49, 4, 12, 0, 16, 46, 0, 0 },
    { 49, 8, 38, 0, 14, 47, 0, 0 },     { 49, 12, 28, 0, 16, 48, 0, 0 },      { 72, 2, 44, 0, 15, 49, 0, 0 },
    { 72, 3, 19, 0, 16, 50, 0, 0 },     { 72, 5, 50, 0, 16, 51, 0, 0 },       { 72, 11, 68, 0, 14, 52, 0, 0 },
    { 28, 1, 43, 0, 14, 53, 0, 0 },     { 28, 2, 22, 0, 14, 54, 0, 0 },       { 28, 3, 58, 0, 15, 55, 0, 0 },
    { 28, 5, 61, 0, 16, 56, 0, 0 },     { 28, 6, 21, 0, 14, 57, 58, 51 },     { 28, 8, 20, 0, 16, 59, 0, 0 },
    { 28, 12, 67, 0, 14, 60, 0, 0 },    { 53, 3, 67, 0, 15, 61, 0, 0 },       { 53, 4, 82, 0, 17, 62, 0, 0 },
    { 53, 6, 60, 0, 16, 63, 0, 0 },     { 53, 11, 34, 0, 15, 64, 0, 0 },      { 68, 3, 45, 0, 14, 65, 0, 0 },
    { 68, 5, 12, 0, 15, 66, 0, 0 },     { 68, 6, 78, 0, 15, 67, 0, 0 },       { 68, 7, 19, 0, 16, 68, 0, 0 },
    { 68, 8, 62, 0, 14, 69, 0, 0 },     { 68, 15, 61, 0, 17, 70, 0, 0 },      { 68, 18, 67, 0, 15, 71, 0, 0 },
    { 13, 4, 32, 0, 15, 72, 0, 0 },     { 17, 1, 55, 0, 17, 73, 0, 0 },       { 71, 17, 59, 0, 15, 74, 0, 0 },
    { 30, 9, 69, 0, 17, 75, 0, 0 },     { 30, 10, 81, 0, 14, 76, 0, 0 },      { 30, 12, 49, 0, 14, 77, 0, 0 },
    { 30, 14, 63, 0, 16, 78, 0, 0 },    { 30, 21, 70, 0, 17, 79, 0, 0 },      { 31, 7, 67, 0, 17, 80, 81, 50 },
    { 31, 9, 45, 0, 15, 82, 0, 0 },     { 31, 11, 23, 0, 16, 83, 0, 0 },      { 31, 16, 17, 0, 16, 84, 0, 0 },
    { 31, 20, 45, 0, 15, 85, 86, 207 }, { 61, 1, 83, 0, 17, 87, 0, 0 },       { 61, 2, 50, 0, 16, 88, 0, 0 },
    { 61, 5, 43, 0, 13, 89, 0, 0 },     { 69, 3, 39, 0, 16, 90, 91, 51 },     { 69, 5, 35, 0, 16, 92, 0, 0 },
    { 69, 7, 58, 0, 15, 93, 0, 0 },     { 69, 22, 50, 0, 14, 94, 0, 0 },      { 32, 7, 39, 0, 14, 95, 0, 0 },
    { 32, 9, 62, 0, 16, 96, 0, 0 },     { 32, 11, 53, 0, 14, 97, 0, 0 },      { 32, 13, 59, 0, 15, 98, 0, 0 },
    { 32, 15, 55, 0, 14, 99, 0, 0 },    { 33, 8, 57, 0, 16, 100, 0, 0 },      { 33, 10, 39, 0, 13, 101, 0, 0 },
    { 33, 13, 60, 0, 15, 102, 0, 0 },   { 33, 16, 68, 0, 15, 103, 0, 0 },     { 33, 19, 64, 0, 14, 104, 0, 0 },
    { 45, 3, 25, 0, 14, 105, 0, 0 },    { 45, 5, 82, 0, 15, 106, 0, 0 },      { 45, 8, 50, 0, 15, 107, 0, 0 },
    { 44, 3, 26, 0, 14, 108, 0, 0 },    { 44, 6, 44, 0, 14, 109, 0, 0 },      { 44, 7, 48, 0, 16, 110, 0, 0 },
    { 44, 10, 58, 0, 16, 111, 0, 0 },   { 52, 6, 66, 0, 14, 112, 0, 0 },      { 52, 7, 55, 0, 13, 113, 0, 0 },
    { 52, 10, 20, 0, 16, 114, 0, 0 },   { 52, 18, 28, 0, 14, 115, 116, 206 }, { BATTLE_SUBWAY_PASSENGER_END },
};

static BOOL ScriptNative_BSubwaySendWait(VM *vm, void *env);
static BOOL ScriptNative_BSubwayTimingWait(VM *vm, void *env);
static BOOL ScriptNative_BSubwayParentEntryMenuWait(VM *vm, void *env);
static BOOL ScriptNative_BSubwayChildEntryMenuWait(VM *vm, void *env);
static BOOL ScriptNative_BSubwayRecvWait(VM *vm, void *env);
static GameEvent *EventBSubwayCommEnd_Create(GameSystem *gsys, BSubwayScriptWork *bsw);
static GameEvent *EventBSubwayMessageWindow_Create(GameSystem *gsys, FieldScriptEnv *env, u16 *var, u32 cursorRow);
static void BSubway_PlacePassengers(BSubwayScriptWork *bsw, GameData *gameData, MMSystem *mmSystem, Field *field);
static u16 BSubway_GetPassengerMessageId(FieldActor *actor);
static BOOL BSubwayCommand_HasPassengerGift(BSubwayScriptWork *bsw, u16 index);
static void BSubwayCommand_GetPassengerGiftInfo(BSubwayScriptWork *bsw, u16 index, u16 *beforeMessage,
                                                u16 *afterMessage, u16 *giftItem);
static BOOL ScriptNative_BSubwayBattleRecordSaveWait(VM *vm, void *env);
static u32 BSubway_GetModeRegulation(u32 mode);
static u32 BSubway_GetZonePlayMode(Field *field);
static u16 BSubway_GetPlayerObjCode(PlayerInfo *info);

BOOL ScriptCommand_BattleSubway_CreateWork(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(data);
    GameSystem *gsys = ScriptWork_GetGameSystem(data);
    u16 resume = VM_Read16(vm);

    BattleSubwayScript_CreateWork(gsys, resume, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_BattleSubway_ClearWork(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(data);

    BattleSubwayScript_ClearWorkPtr(ScriptWork_GetGameSystem(data));
    return FALSE;
}

BOOL ScriptCommand_BattleSubway_FreeWork(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(data);
    GameSystem *gsys = ScriptWork_GetGameSystem(data);

    BattleSubwayScript_DeleteWork(gsys, GameData_GetBSubwayScriptWork(GSYS_GetGameData(gsys)));
    return FALSE;
}

BOOL ScriptCommand_BattleSubway_Tool(VM *vm, FieldScriptEnv *env) {
    PartyPkm *pkm;
    BOOL result = FALSE;
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(data);
    GameSystem *gsys = ScriptWork_GetGameSystem(data);
    GameData *gameData = GSYS_GetGameData(gsys);
    SaveControl *save = GameData_GetSaveControl(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    BSubwayScriptWork *bsw = GameData_GetBSubwayScriptWork(gameData);
    BSubwayPlayData *playData = SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_PLAY);
    u32 mode = BSubwayPlayData_GetData(playData, BATTLE_SUBWAY_PLAY_MODE, NULL);
    BSubwayScoreData *score = SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_SCORE);
    void *data3A = SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_WIFI);
    Field *field = GSYS_GetField(gsys);
    u16 cmd = VM_Read16(vm);
    u16 operand0 = ScriptReadAny(vm, env);
    u16 operand1 = ScriptReadAny(vm, env);
    u16 retWorkId = VM_Read16(vm);
    u16 *retWork = ScriptWork_GetWorkAddr(data, gameData, retWorkId);
    FieldActor *actor;
    EventWifiBSubwayArgs args;

    if (bsw == NULL && cmd >= BATTLE_SUBWAY_WORK_COMMAND_MIN) {
        return result;
    }
    switch (cmd) {
    case BATTLE_SUBWAY_TOOL_GET_ZONE_MODE:
        *retWork = BSubway_GetZonePlayMode(field);
        break;
    case BATTLE_SUBWAY_TOOL_RESET_SYSTEM:
        OS_ResetSystem(0);
        break;
    case BATTLE_SUBWAY_TOOL_CLEAR_SAVED_PLAY:
        BSubwayPlayData_Init(playData);
        break;
    case BATTLE_SUBWAY_TOOL_GET_PLAY_SAVED:
        *retWork = BSubwayPlayData_GetSaveFlag(playData);
        break;
    case BATTLE_SUBWAY_TOOL_SET_RETURN_WARP: {
        VecFx32 pos;
        ZoneSpawnInfo spawn;
        FieldPlayer *player = Field_GetPlayer(field);
        u32 dir = FieldPlayer_GetFaceDirection(player);
        int warpDirection;

        FieldPlayer_GetWPosition(player, &pos);
        switch (dir) {
        case DIR_UP:
            warpDirection = WARP_DIRECTION_UP;
            break;
        case DIR_DOWN:
            warpDirection = WARP_DIRECTION_DOWN;
            break;
        case DIR_LEFT:
            warpDirection = WARP_DIRECTION_LEFT;
            break;
        case DIR_RIGHT:
            warpDirection = WARP_DIRECTION_RIGHT;
            break;
        default:
            warpDirection = 0;
            break;
        }
        CreateZoneChangeData(&spawn, Field_GetPlayerStateZoneID(field), warpDirection, pos.x, pos.y, pos.z);
        GameData_SetNextZone(gameData, &spawn);
        EventWork_FlagSet(eventWork, FLAG_BATTLE_SUBWAY_ON_TRAIN);
        break;
    }
    case BATTLE_SUBWAY_TOOL_CLEAR_ON_TRAIN:
        EventWork_FlagReset(eventWork, FLAG_BATTLE_SUBWAY_ON_TRAIN);
        break;
    case BATTLE_SUBWAY_TOOL_GET_MODE_STREAK:
        *retWork = BSubwayScoreData_GetStreak(score, operand0);
        if (*retWork > BATTLE_SUBWAY_COUNT_MAX) {
            *retWork = BATTLE_SUBWAY_COUNT_MAX;
        }
        break;
    case BATTLE_SUBWAY_TOOL_RESET_SAVED_PLAY:
        *retWork = BattleSubwayScript_ResetSavedPlay(gsys);
        break;
    case BATTLE_SUBWAY_TOOL_GET_PLAYER_OBJ_CODE:
        *retWork = FieldPlayer_GetObjCodeByForme(FieldPlayer_GetSex(Field_GetPlayer(field)), 0);
        break;
    case BATTLE_SUBWAY_TOOL_SET_ACTOR_HIDDEN:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        if (actor != NULL) {
            SetActorHidden(actor, operand1);
        }
        break;
    case BATTLE_SUBWAY_TOOL_GET_SAVED_CAR_NUMBER:
        *retWork = BSubwayPlayData_GetRound(playData) + 1;
        break;
    case BATTLE_SUBWAY_TOOL_GET_CURRENT_CAR_NUMBER:
        *retWork = BSubwayPlayData_GetRound(bsw->playData);
        *retWork = *retWork + 1;
        break;
    case BATTLE_SUBWAY_TOOL_GET_MODE_CLEARED:
        if (sModeClearFlags[operand0] == BATTLE_SUBWAY_NO_MODE_CLEAR_FLAG) {
            *retWork = TRUE;
        } else {
            *retWork = BSubwayScoreData_SetFlag(score, sModeClearFlags[operand0], BATTLE_SUBWAY_FLAG_GET);
        }
        break;
    case BATTLE_SUBWAY_TOOL_SET_MODE_CLEARED:
        if (sModeClearFlags[operand0] != BATTLE_SUBWAY_NO_MODE_CLEAR_FLAG) {
            BSubwayScoreData_SetFlag(score, sModeClearFlags[operand0], BATTLE_SUBWAY_FLAG_SET);
        }
        break;
    case BATTLE_SUBWAY_TOOL_GET_PARTNER_INTRO_SEEN:
        *retWork = BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_PARTNER_INTRO_SEEN, BATTLE_SUBWAY_FLAG_GET);
        break;
    case BATTLE_SUBWAY_TOOL_SET_PARTNER_INTRO_SEEN:
        BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_PARTNER_INTRO_SEEN, BATTLE_SUBWAY_FLAG_SET);
        break;
    case BATTLE_SUBWAY_TOOL_START_TRAIN_EFFECT:
        FieldGimmickBSubway_StartTrainEffect(field, sTrainModelsByPlayMode[operand0], &sTrainEffectPositions[operand1]);
        break;
    case BATTLE_SUBWAY_TOOL_SET_TRAIN_ANIMATION:
        FieldEffectBtrain_SetAnim(FieldGimmickBSubway_GetTrainEffect(field), operand0);
        break;
    case BATTLE_SUBWAY_TOOL_SET_TRAIN_HIDDEN:
        FieldEffectBtrain_SetHidden(FieldGimmickBSubway_GetTrainEffect(field), operand0);
        break;
    case BATTLE_SUBWAY_TOOL_GET_SAVED_MODE:
        *retWork = BSubwayPlayData_GetData(playData, BATTLE_SUBWAY_PLAY_MODE, NULL);
        break;
    case BATTLE_SUBWAY_TOOL_IS_MULTI_MODE:
        *retWork = FALSE;
        switch (operand0) {
        case BATTLE_SUBWAY_MODE_MULTI:
        case BATTLE_SUBWAY_MODE_COMM_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
            *retWork = TRUE;
            break;
        }
        break;
    case BATTLE_SUBWAY_TOOL_SET_ACTOR_HEIGHT: {
        fx32 y = operand1 << 16;
        VecFx32 pos;

        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        if (actor != NULL) {
            CopyActorWPosition(actor, &pos);
            pos.y = y;
            SetActorWPositionAll(actor, &pos, GetActorFaceDirection(actor));
            FieldActor_SetHeightCalculationDisabled(actor, TRUE);
        }
        break;
    }
    case BATTLE_SUBWAY_TOOL_ENABLE_ACTOR_HEIGHT_CALCULATION:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        if (actor != NULL) {
            FieldActor_SetHeightCalculationDisabled(actor, FALSE);
        }
        break;
    case BATTLE_SUBWAY_TOOL_HAS_ACTOR:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        *retWork = FALSE;
        if (actor != NULL) {
            *retWork = TRUE;
        }
        break;
    case BATTLE_SUBWAY_TOOL_GET_PASSENGER_MESSAGE:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        *retWork = 0;
        if (actor != NULL) {
            *retWork = BSubway_GetPassengerMessageId(actor);
        }
        break;
    case BATTLE_SUBWAY_TOOL_GET_WIFI_RANK:
        *retWork = BattleSubwayScript_UpdateStageRank(score, gsys, BATTLE_SUBWAY_RANK_GET);
        if ((s16)*retWork <= 0) {
            *retWork = 1;
        }
        break;
    case BATTLE_SUBWAY_TOOL_PROMOTE_WIFI_RANK:
        *retWork = BattleSubwayScript_UpdateStageRank(score, gsys, BATTLE_SUBWAY_RANK_PROMOTE);
        break;
    case BATTLE_SUBWAY_TOOL_CHECK_WIFI_DEMOTION:
        *retWork = BattleSubwayScript_UpdateStageRank(score, gsys, BATTLE_SUBWAY_RANK_CHECK_DEMOTION);
        break;
    case BATTLE_SUBWAY_TOOL_GET_MODE_STAGE:
        *retWork = BSubwayScoreData_GetStage(score, operand0);
        break;
    case BATTLE_SUBWAY_TOOL_GET_PARTNER_OBJ_CODE:
        *retWork = FieldPlayer_GetObjCodeByExState(
            getTrainerGender(&GameData_GetPlayerState(gameData)->playerInfo) == GENDER_MALE ? 1 : 0, 0);
        break;
    case BATTLE_SUBWAY_TOOL_HAS_BATTLE_BOX: {
        BattleBoxSave *battleBox = getBattleBox(save);

        *retWork = FALSE;
        if (BattleBoxSave_HasPkm(battleBox) == TRUE) {
            *retWork = TRUE;
        }
        break;
    }
    case 33:
        *retWork = 0;
        break;
    case BATTLE_SUBWAY_TOOL_START_FIXED_TRAIN_EFFECT:
        FieldGimmickBSubway_StartTrainEffect(field, 7, sTrainEffectPositions);
        break;
    case BATTLE_SUBWAY_TOOL_SET_ACTOR_FACING:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        if (actor != NULL) {
            CheckSetActorFaceDirection(actor, operand1);
        }
        break;
    case BATTLE_SUBWAY_TOOL_DISABLE_ACTOR_MOVEMENT:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        if (actor != NULL) {
            DisableActorMovement(actor);
        }
        break;
    case BATTLE_SUBWAY_TOOL_SHOW_WIFI_LEADER_MESSAGE:
        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        ScriptWork_CallEvent(data, EventBSubwayLeaderMessage_Create(gsys, GetActorUserParam(actor, 0), operand0));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_HAS_MODE_STAGE:
        *retWork = BSubwayScoreData_HasStage(score, operand0);
        break;
    case BATTLE_SUBWAY_TOOL_HAS_PASSENGER_GIFT: {
        u16 index;

        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        index = GetActorUserParam(actor, 0);
        *retWork = FALSE;
        if (BSubwayCommand_HasPassengerGift(bsw, index) == TRUE) {
            *retWork = TRUE;
        }
        break;
    }
    case BATTLE_SUBWAY_TOOL_GET_PASSENGER_GIFT_PROMPT: {
        u16 beforeMessage, afterMessage, giftItem;

        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        BSubwayCommand_GetPassengerGiftInfo(bsw, GetActorUserParam(actor, 0), &beforeMessage, &afterMessage, &giftItem);
        *retWork = beforeMessage;
        break;
    }
    case BATTLE_SUBWAY_TOOL_GET_PASSENGER_GIFT_MESSAGE: {
        u16 beforeMessage, afterMessage, giftItem;

        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        BSubwayCommand_GetPassengerGiftInfo(bsw, GetActorUserParam(actor, 0), &beforeMessage, &afterMessage, &giftItem);
        *retWork = afterMessage;
        break;
    }
    case BATTLE_SUBWAY_TOOL_GET_PASSENGER_GIFT_ITEM: {
        u16 beforeMessage, afterMessage, giftItem;

        actor = FindFieldActor(Field_GetActorSystem(field), operand0);
        BSubwayCommand_GetPassengerGiftInfo(bsw, GetActorUserParam(actor, 0), &beforeMessage, &afterMessage, &giftItem);
        *retWork = giftItem;
        break;
    }
    case BATTLE_SUBWAY_TOOL_GET_WIFI_LEADER_COUNT: {
        BSubwayWifiLeader *list = BSubwayWifiData_AllocLeaders(data3A, HEAPID_GAME_EVENT);

        *retWork = BSubwayWifiLeader_CountList(list);
        GFL_HeapFree(list);
        break;
    }
    case BATTLE_SUBWAY_TOOL_OPEN_YES_NO_MENU: {
        BOOL cursorRow = FALSE;

        if (operand0 == TRUE) {
            cursorRow = TRUE;
        }
        ScriptWork_CallEvent(data, EventBSubwayMessageWindow_Create(gsys, env, retWork, cursorRow));
        result = TRUE;
        break;
    }
    case BATTLE_SUBWAY_TOOL_WARP_TO_ZONE_MODE: {
        ZoneSpawnInfo spawn;
        u16 index = BSubway_GetZonePlayMode(field);
        const VecFx32 *pos = &sWarpPositions[index];

        CreateZoneChangeData(&spawn, sWarpZones[index], WARP_DIRECTION_RIGHT, pos->x, pos->y, pos->z);
        GameData_SetNextZone(gameData, &spawn);
        EventWork_FlagSet(eventWork, FLAG_BATTLE_SUBWAY_ON_TRAIN);
        break;
    }
    case BATTLE_SUBWAY_TOOL_SET_WIFI_RESULTS_PENDING:
        if (operand0 == 0) {
            BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_WIFI_RESULTS_PENDING, BATTLE_SUBWAY_FLAG_RESET);
        } else {
            BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_WIFI_RESULTS_PENDING, BATTLE_SUBWAY_FLAG_SET);
        }
        break;
    case BATTLE_SUBWAY_TOOL_GET_WIFI_RESULTS_PENDING:
        *retWork =
            BSubwayScoreData_SetFlag(score, BATTLE_SUBWAY_SCORE_FLAG_WIFI_RESULTS_PENDING, BATTLE_SUBWAY_FLAG_GET);
        break;
    case BATTLE_SUBWAY_TOOL_UPLOAD_WIFI_RESULTS:
        args.mode = WIFI_BATTLE_SUBWAY_MODE_UPLOAD;
        args.result = retWork;
        ScriptWork_CallEvent(data, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_WIFI_BATTLE_SUBWAY,
                                                                   EventWifiBSubway_CreateFromArgs, &args));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_DOWNLOAD_WIFI_TRAIN:
        result = TRUE;
        args.mode = WIFI_BATTLE_SUBWAY_MODE_DOWNLOAD_TRAIN;
        args.result = retWork;
        ScriptWork_CallEvent(data, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_WIFI_BATTLE_SUBWAY,
                                                                   EventWifiBSubway_CreateFromArgs, &args));
        break;
    case BATTLE_SUBWAY_TOOL_DOWNLOAD_WIFI_LEADERS:
        args.mode = WIFI_BATTLE_SUBWAY_MODE_DOWNLOAD_LEADERS;
        args.result = retWork;
        ScriptWork_CallEvent(data, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_WIFI_BATTLE_SUBWAY,
                                                                   EventWifiBSubway_CreateFromArgs, &args));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_GET_DOWNLOADED_TRAIN_RANK:
        *retWork = BSubwayWifiData_GetPlayerRank(data3A);
        break;
    case BATTLE_SUBWAY_TOOL_HAS_WIFI_TRAIN:
        *retWork = BSubwayWifiData_HasPlayers(data3A);
        break;
    case BATTLE_SUBWAY_TOOL_SET_WIFI_RANKED_CHALLENGE: {
        u8 value = operand0;

        BSubwayPlayData_SetData(playData, BATTLE_SUBWAY_PLAY_WIFI_RANKED_CHALLENGE, &value);
        break;
    }
    case BATTLE_SUBWAY_TOOL_GET_WIFI_RANKED_CHALLENGE:
        *retWork = BSubwayPlayData_GetData(playData, BATTLE_SUBWAY_PLAY_WIFI_RANKED_CHALLENGE, NULL);
        break;
    case BATTLE_SUBWAY_TOOL_HAS_WIFI_LEADERS:
        *retWork = BSubwayWifiData_HasLeaders(data3A);
        break;
    case BATTLE_SUBWAY_TOOL_SHOW_RECORDS:
        ScriptWork_CallEvent(data, EventBSubwayRecords_Create(gsys));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_GET_WIFI_LEADER_RANK:
        *retWork = BSubwayWifiData_GetLeaderRank(data3A);
        break;
    case BATTLE_SUBWAY_TOOL_GET_WIFI_LEADER_ROOM:
        *retWork = BSubwayWifiData_GetLeaderRoom(data3A);
        break;
    case 200:
        *retWork = 0;
        break;
    case 203:
        *retWork = 0;
        break;
    case BATTLE_SUBWAY_TOOL_WARP_TO_SAVED_MODE:
        if (mode < BATTLE_SUBWAY_SCORE_MODE_MAX) {
            ZoneSpawnInfo spawn;
            const VecFx32 *pos = &sWarpPositions[mode];

            CreateZoneChangeData(&spawn, sWarpZones[mode], WARP_DIRECTION_RIGHT, pos->x, pos->y, pos->z);
            GameData_SetNextZone(gameData, &spawn);
            EventWork_FlagSet(eventWork, FLAG_BATTLE_SUBWAY_ON_TRAIN);
        }
        break;
    case BATTLE_SUBWAY_TOOL_SELECT_MEMBERS: {
        u8 value = BSubwayPlayData_GetData(playData, BATTLE_SUBWAY_PLAY_USE_BATTLE_BOX, NULL);

        ScriptWork_CallEvent(data, EventBSubwayPokemonSelect_Create(bsw, gsys, value));
        result = TRUE;
        break;
    }
    case BATTLE_SUBWAY_TOOL_SET_SELECTED_MEMBERS:
        *retWork = BattleSubwayScript_SetSelectedMembers(bsw, gsys);
        break;
    case 302:
        *retWork = 0;
        break;
    case BATTLE_SUBWAY_TOOL_IS_WIN_MAX:
        if (BattleSubwayScript_IsWinMax(bsw) == TRUE) {
            *retWork = 1;
        } else {
            *retWork = 0;
        }
        break;
    case BATTLE_SUBWAY_TOOL_SET_LOSS_SCORE:
        BattleSubwayScript_SetLoseScore(gsys, bsw);
        break;
    case BATTLE_SUBWAY_TOOL_SET_CLEAR_SCORE:
        BattleSubwayScript_SetClearScore(bsw, gsys);
        break;
    case BATTLE_SUBWAY_TOOL_SAVE_REST_PLAY:
        BattleSubwayScript_SaveRestPlayData(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_CREATE_ROUND_TRAINERS:
        BattleSubwayScript_CreateRoundTrainers(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_GET_TRAINER_OBJ_CODE:
        *retWork = BattleSubwayScript_GetTrainerObjCode(bsw, operand0);
        break;
    case BATTLE_SUBWAY_TOOL_START_BATTLE:
        ScriptWork_CallEvent(data, EventBSubwayBattle_Create(bsw, gsys, field));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_GET_CURRENT_MODE:
        *retWork = bsw->playMode;
        break;
    case BATTLE_SUBWAY_TOOL_SET_FIXED_REWARD:
        bsw->fixedReward = operand0;
        break;
    case BATTLE_SUBWAY_TOOL_GET_FIXED_REWARD:
        *retWork = bsw->fixedReward;
        break;
    case BATTLE_SUBWAY_TOOL_ADD_BATTLE_POINTS:
        *retWork = BattleSubwayScript_AddBattlePoints(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_SET_PARTNER_INDEX:
        bsw->partnerIndex = operand0;
        break;
    case BATTLE_SUBWAY_TOOL_GET_PARTNER_INDEX:
        *retWork = bsw->partnerIndex;
        break;
    case BATTLE_SUBWAY_TOOL_DRAW_TRAINERS:
        BattleSubwayScreen_DrawTrainerNos(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_GET_MEMBER_SLOT:
        *retWork = bsw->memberSlots[operand0];
        break;
    case BATTLE_SUBWAY_TOOL_CLEAR_RECEIVE_BUFFER:
        bsw->recvCount = 0;
        MI_CpuFill8(bsw->recvBuf, 0, sizeof(bsw->recvBuf));
        break;
    case BATTLE_SUBWAY_TOOL_SHOW_TRAINER_MESSAGE_TOP_RIGHT:
        ScriptWork_CallEvent(
            data, EventBSubwayTrainerMessage_Create(bsw, gsys, operand0, operand1, MESSAGE_WINDOW_POSITION_TOP_RIGHT));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_SAVE_MEMBERS:
        BattleSubwayScript_SavePlayDataMembers(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_LOAD_MEMBERS:
        BattleSubwayScript_LoadMembers(bsw, gsys);
        break;
    case BATTLE_SUBWAY_TOOL_SET_USE_BATTLE_BOX: {
        u8 value = operand0;

        BSubwayPlayData_SetData(playData, BATTLE_SUBWAY_PLAY_USE_BATTLE_BOX, &value);
        break;
    }
    case BATTLE_SUBWAY_TOOL_CHANGE_COMM_MULTI_MODE:
        BattleSubwayScript_ChangeCommMultiMode(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_IS_SUPER_MODE:
        if (mode == BATTLE_SUBWAY_MODE_SUPER_SINGLE || mode == BATTLE_SUBWAY_MODE_SUPER_DOUBLE ||
            mode == BATTLE_SUBWAY_MODE_SUPER_MULTI || mode == BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI) {
            *retWork = 1;
        } else {
            *retWork = 0;
        }
        break;
    case BATTLE_SUBWAY_TOOL_PLACE_PASSENGERS:
        BSubway_PlacePassengers(bsw, gameData, Field_GetActorSystem(field), field);
        break;
    case BATTLE_SUBWAY_TOOL_SET_RETURN_SYNC_REQUIRED:
        bsw->returnSyncRequired = operand0;
        break;
    case BATTLE_SUBWAY_TOOL_GET_RETURN_SYNC_REQUIRED:
        *retWork = bsw->returnSyncRequired;
        break;
    case BATTLE_SUBWAY_TOOL_IS_BATTLE_WON:
        if (bsw->battleSetup == NULL) {
            *retWork = 0;
        } else if (bsw->battleSetup->result == BATTLE_RESULT_VICTORY) {
            *retWork = 1;
        } else {
            *retWork = 0;
        }
        break;
    case BATTLE_SUBWAY_TOOL_CLEAR_BATTLE_STATE:
        BattleSubwayScript_ClearStateBits(bsw, gsys);
        break;
    // Fades in the switches for the train's cars
    case BATTLE_SUBWAY_TOOL_SHOW_CAR_SWITCHES: {
        InteractiveSoundSwitchIndex i = 0;
        u16 count = BSubwayPlayData_GetRound(playData);
        InteractiveSoundSwitchSystem *switchSystem;

        if (count != 0) {
            switchSystem = InteractiveSound_GetSwitchSystem(GameSystem_GetInteractiveSound(gsys));
            count = i + count + 1;
            for (; i < count; i++) {
                if (i < INTERACTIVE_SOUND_SWITCH_COUNT && i != 0) {
                    InteractiveSoundSwitchSystem_RequestSwitchFadeIn(switchSystem, i);
                }
            }
        }
        break;
    }
    case BATTLE_SUBWAY_TOOL_CREATE_PARTNERS:
        BattleSubwayScript_CreatePartners(
            bsw, getTrainerGender(&GameData_GetPlayerState(gameData)->playerInfo) == GENDER_MALE ? 1 : 0);
        break;
    case BATTLE_SUBWAY_TOOL_GET_MEMBER_SPECIES:
        *retWork = bsw->memberSpecies[operand0];
        break;
    case BATTLE_SUBWAY_TOOL_SET_USE_EXISTING_NET:
        bsw->useExistingNet = operand0;
        break;
    case BATTLE_SUBWAY_TOOL_GET_USE_EXISTING_NET:
        *retWork = bsw->useExistingNet;
        break;
    case BATTLE_SUBWAY_TOOL_CAN_PARTY_ENTER: {
        PokemonParty *party = NULL;
        u32 useBattleBox;
        Regulation *regulation;
        PokemonParty *checked;
        u32 check;

        *retWork = 0;
        useBattleBox = BSubwayPlayData_GetData(playData, BATTLE_SUBWAY_PLAY_USE_BATTLE_BOX, NULL);
        regulation = PokemonRegulation_LoadNew(BSubway_GetModeRegulation(mode), HEAPID_GAME_EVENT);
        if (useBattleBox == TRUE) {
            party = convertBoxedPokemonSetToParty(getBattleBox(save), HEAPID_GAME_EVENT);
            checked = party;
        } else {
            checked = GameData_GetParty(gameData);
        }
        check = PokemonRegulation_CheckPartyCanEnter(regulation, checked);
        GFL_HeapFree(regulation);
        if (party != NULL) {
            GFL_HeapFree(party);
        }
        if (check <= REGULATION_RESULT_LEVEL_TOTAL) {
            *retWork = 1;
        }
        break;
    }
    case BATTLE_SUBWAY_TOOL_LOAD_BATTLE_BOX_COPY:
        BattleSubwayScript_LoadPartyCopy(bsw);
        break;
    case BATTLE_SUBWAY_TOOL_GET_REGULATION:
        *retWork = BSubway_GetModeRegulation(mode);
        break;
    case BATTLE_SUBWAY_TOOL_GET_MEMBER_COUNT:
        *retWork = BattleSubwayScript_GetMemberNumber(mode);
        break;
    case BATTLE_SUBWAY_TOOL_CHECK_VIDEO_SLOT: {
        u32 buffer;

        if (bsw->videoState == BATTLE_SUBWAY_VIDEO_UNCHECKED) {
            bsw->videoState = BATTLE_SUBWAY_VIDEO_EMPTY;
            if (BattleRecord_IsSlotValid(save, 4, &buffer, 0) == 1) {
                bsw->videoState = BATTLE_SUBWAY_VIDEO_PRESENT;
            }
        }
        break;
    }
    case BATTLE_SUBWAY_TOOL_HAS_VIDEO_SLOT:
        if (bsw->videoState == BATTLE_SUBWAY_VIDEO_EMPTY) {
            *retWork = 0;
        } else {
            *retWork = 1;
        }
        break;
    case BATTLE_SUBWAY_TOOL_STORE_BATTLE_VIDEO:
        BattleRecord_LoadToolOverlay();
        BattleRecordTool_StoreSetup(bsw->battleSetup);
        BattleRecord_UnloadToolOverlay();
        break;
    case BATTLE_SUBWAY_TOOL_SAVE_BATTLE_VIDEO:
        bsw->videoSequence = 0;
        bsw->videoSaveSequence = 0;
        bsw->videoCounter = operand0;
        VM_SetNativeCallback(vm, ScriptNative_BSubwayBattleRecordSaveWait);
        bsw->videoState = BATTLE_SUBWAY_VIDEO_PRESENT;
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_FREE_BATTLE_SETUP:
        if (bsw->battleSetup != NULL) {
            freeVSPlayerBlkClearPtr();
            BattleSetup_Free(bsw->battleSetup);
            bsw->battleSetup = NULL;
        }
        break;
    case BATTLE_SUBWAY_TOOL_SHOW_VIDEO_SAVE_SCREEN:
        MI_CpuFill8(&bsw->ov306Param, 0, sizeof(bsw->ov306Param));
        bsw->ov306Param.gameData = gameData;
        bsw->ov306Param.compatible = 1;
        bsw->ov306Param.comm = 0;
        bsw->ov306Param.recorded = 1;
        bsw->ov306Param.mode = sVideoModesByPlayMode[mode];
        bsw->ov306Param.counter = BattleSubwayScript_GetWinCount(bsw);
        if (bsw->ov306Param.counter > BATTLE_SUBWAY_COUNT_MAX) {
            bsw->ov306Param.counter = BATTLE_SUBWAY_COUNT_MAX;
        }
        ScriptWork_CallEvent(data, EventFieldSubprocessTransition_CreateWithCallback(gsys, field, OVERLAY_ID(306),
                                                                                     &BattleRecordSelectProcFunctions,
                                                                                     &bsw->ov306Param, NULL, NULL));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_RESET_MODE_STAGE:
        BSubwayPlayData_ResetRound(playData);
        BSubwayScoreData_ResetStage(score, mode);
        break;
    case BATTLE_SUBWAY_TOOL_STOP_TRAIN_SHAKE:
        FieldGimmickBSubway_StopShake(field);
        break;
    case BATTLE_SUBWAY_TOOL_GET_CURRENT_TRAINER: {
        u16 index = BSubwayPlayData_GetRound(playData);

        switch (mode) {
        case BATTLE_SUBWAY_MODE_MULTI:
        case BATTLE_SUBWAY_MODE_COMM_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
            *retWork = bsw->trainerNos[operand0 + index * 2];
            break;
        default:
            *retWork = bsw->trainerNos[index];
            break;
        }
        break;
    }
    case BATTLE_SUBWAY_TOOL_SHOW_TRAINER_MESSAGE_BOTTOM_RIGHT:
        ScriptWork_CallEvent(data, EventBSubwayTrainerMessage_Create(bsw, gsys, operand0, operand1,
                                                                     MESSAGE_WINDOW_POSITION_BOTTOM_RIGHT));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_ADD_WIFI_BATTLE_RECORD:
        if (bsw->battleSetup != NULL) {
            u8 a = bsw->battleSetup->turnCount;
            u8 b = bsw->battleSetup->playerFaintedCount;
            int count;
            PokemonParty *party = bsw->battleSetup->party[0];
            int i;
            u32 hp;
            u32 hpSum;
            u32 maxHpSum;

            count = PokemonParty_GetPkmCount(party);
            hpSum = 0;
            maxHpSum = 0;
            for (i = 0; i < count; i++) {
                pkm = PokemonParty_GetPkm(party, i);
                hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
                maxHpSum += PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
                hpSum += hp;
            }
            BSubwayPlayData_AddWifiRecord(playData, b, a, maxHpSum - hpSum);
        }
        break;
    case BATTLE_SUBWAY_TOOL_SET_VIDEO_SAVE_DISABLED:
        bsw->videoSaveDisabled = operand0;
        break;
    case BATTLE_SUBWAY_TOOL_GET_VIDEO_SAVE_DISABLED:
        *retWork = bsw->videoSaveDisabled;
        break;
    case BATTLE_SUBWAY_TOOL_GET_USE_BATTLE_BOX:
        *retWork = BSubwayPlayData_GetData(playData, BATTLE_SUBWAY_PLAY_USE_BATTLE_BOX, NULL);
        break;
    case BATTLE_SUBWAY_TOOL_ADVANCE_ROUND:
        BSubwayPlayData_IncRound(playData);
        BattleSubwayScript_IncWinCount(bsw);
        *retWork = BattleSubwayScript_GetWinCount(bsw);
        if (*retWork > BATTLE_SUBWAY_COUNT_MAX) {
            *retWork = BATTLE_SUBWAY_COUNT_MAX;
        }
        break;
    case BATTLE_SUBWAY_TOOL_GET_WIN_COUNT:
        *retWork = BattleSubwayScript_GetWinCount(bsw);
        if (*retWork > BATTLE_SUBWAY_COUNT_MAX) {
            *retWork = BATTLE_SUBWAY_COUNT_MAX;
        }
        break;
    case BATTLE_SUBWAY_TOOL_START_MODE_STAGE:
        if (BSubwayScoreData_HasStage(score, mode) == 0) {
            BSubwayScoreData_StartStage(score, mode);
            BSubwayPlayData_ResetRound(playData);
            BattleSubwayScript_ClearWinCount(bsw);
        }
        break;
    case BATTLE_SUBWAY_TOOL_START_COMM:
        if (bsw->useExistingNet == TRUE) {
            BSubwayComm_AddCommands(bsw);
        } else {
            BSubwayComm_InitNet(bsw);
        }
        break;
    case BATTLE_SUBWAY_TOOL_END_COMM:
        ScriptWork_CallEvent(data, EventBSubwayCommEnd_Create(gsys, bsw));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_WAIT_COMM_TIMING:
        bsw->timing = operand0;
        bsw->resultVarId = retWorkId;
        BSubwayComm_SendTiming(bsw->timing);
        VM_SetNativeCallback(vm, ScriptNative_BSubwayTimingWait);
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_OPEN_PARENT_ENTRY_MENU:
        bsw->resultVar = retWork;
        bsw->entryMenu = CommEntryMenu_Create(GetGameDataPlayerInfo(gameData), field, 2, 2, HEAPID_GAME_EVENT,
                                              COMM_ENTRY_MENU_LEADER, COMM_ENTRY_MENU_BATTLE_SUBWAY, NULL);
        VM_SetNativeCallback(vm, ScriptNative_BSubwayParentEntryMenuWait);
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_OPEN_CHILD_ENTRY_MENU:
        bsw->resultVar = retWork;
        bsw->entryMenu = CommEntryMenu_Create(GetGameDataPlayerInfo(gameData), field, 2, 2, HEAPID_GAME_EVENT,
                                              COMM_ENTRY_MENU_SELECT_LEADER, COMM_ENTRY_MENU_BATTLE_SUBWAY, NULL);
        result = TRUE;
        VM_SetNativeCallback(vm, ScriptNative_BSubwayChildEntryMenuWait);
        break;
    case BATTLE_SUBWAY_TOOL_SEND_COMM_DATA:
        BSubwayComm_SetSendData(bsw, operand0, operand1);
        VM_SetNativeCallback(vm, ScriptNative_BSubwaySendWait);
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_WAIT_COMM_DATA:
        BSubwayComm_SetRecvMode(bsw, operand0);
        bsw->resultVarId = retWorkId;
        VM_SetNativeCallback(vm, ScriptNative_BSubwayRecvWait);
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_GET_NET_ID:
        *retWork = NetSystem_GetNetId();
        break;
    case BATTLE_SUBWAY_TOOL_START_IRC_MATCH:
        MI_CpuFill8(&bsw->ircMatchParam, 0, sizeof(bsw->ircMatchParam));
        bsw->ircMatchParam.gameData = gameData;
        bsw->ircMatchParam.result = IRCBATTLEMATCH_MODE_BATTLE_SUBWAY;
        ScriptWork_CallEvent(data, EventFieldSubprocessTransition_CreateWithCallback(
                                       gsys, field, OVERLAY_IRCBATTLEMATCH, &IRCBATTLEMATCH_PROC_FUNCTIONS,
                                       &bsw->ircMatchParam, NULL, NULL));
        result = TRUE;
        break;
    case BATTLE_SUBWAY_TOOL_GET_IRC_MATCH_RESULT:
        switch (bsw->ircMatchParam.result) {
        case IRCBATTLEMATCH_MODE_BATTLE_SUBWAY:
            *retWork = BATTLE_SUBWAY_IRC_MATCH_READY;
            break;
        case IRCBATTLEMATCH_RESULT_QUIT:
            *retWork = BATTLE_SUBWAY_IRC_MATCH_QUIT;
            break;
        case IRCBATTLEMATCH_RESULT_BACK:
            *retWork = BATTLE_SUBWAY_IRC_MATCH_BACK;
            break;
        default:
            *retWork = BATTLE_SUBWAY_IRC_MATCH_QUIT;
            break;
        }
        break;
    case BATTLE_SUBWAY_TOOL_ADD_MET_PARTNER:
        Misc_AddMetTrainer(getHollow_RivalData(save), bsw->partner.id);
        break;
    case BATTLE_SUBWAY_TOOL_GET_NET_PLAYER_0_OBJ_CODE:
        *retWork = NetSystem_GetNetId() == FALSE
                       ? FieldPlayer_GetObjCodeByForme(FieldPlayer_GetSex(Field_GetPlayer(field)), 0)
                       : BSubway_GetPlayerObjCode(&bsw->partner);
        break;
    case BATTLE_SUBWAY_TOOL_GET_NET_PLAYER_1_OBJ_CODE:
        *retWork = NetSystem_GetNetId() == FALSE
                       ? BSubway_GetPlayerObjCode(&bsw->partner)
                       : FieldPlayer_GetObjCodeByForme(FieldPlayer_GetSex(Field_GetPlayer(field)), 0);
        break;
    case BATTLE_SUBWAY_TOOL_MARK_NET_ERROR_SHOWN:
        GFL_NetErrorMarkShown();
        break;
    case BATTLE_SUBWAY_TOOL_SET_NET_ERROR_PENDING:
        GSYS_SetNetErrorPending(gsys, 1);
        break;
    case BATTLE_SUBWAY_TOOL_HAS_NET_ERROR:
        *retWork = FALSE;
        if (GFL_NetErrorCheck()) {
            *retWork = TRUE;
        }
        break;
    case BATTLE_SUBWAY_TOOL_CAN_RECORD_BATTLE_VERSION:
        *retWork = FALSE;
        if (bsw->battleSetup != NULL && BattleRecord_IsVersionSupported(bsw->battleSetup->commonVersion) == TRUE) {
            *retWork = TRUE;
        }
        break;
    case 102:
    case 201:
    case 202:
    case 501:
        break;
    }
    return result;
}

static BOOL ScriptNative_BSubwaySendWait(VM *vm, void *env) {
    BSubwayScriptWork *bsw =
        GameData_GetBSubwayScriptWork(GSYS_GetGameData(ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env))));

    if (BSubwayComm_Send(bsw) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL ScriptNative_BSubwayTimingWait(VM *vm, void *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = GSYS_GetGameData(ScriptWork_GetGameSystem(data));
    BSubwayScriptWork *bsw = GameData_GetBSubwayScriptWork(gameData);
    u16 *var = ScriptWork_GetWorkAddr(data, gameData, bsw->resultVarId);

    if (GFL_NetErrorCheck()) {
        *var = 0;
        return TRUE;
    }
    if (BSubwayComm_IsTimingRecv(bsw->timing) == TRUE) {
        *var = 1;
        return TRUE;
    }
    return FALSE;
}

static BOOL ScriptNative_BSubwayParentEntryMenuWait(VM *vm, void *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(data);
    GameData *gameData = GSYS_GetGameData(ScriptWork_GetGameSystem(data));
    SaveControl *save = GameData_GetSaveControl(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    BSubwayScriptWork *bsw = GameData_GetBSubwayScriptWork(gameData);
    u32 mode = BSubwayPlayData_GetData(SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_PLAY),
                                       BATTLE_SUBWAY_PLAY_MODE, NULL);
    BSubwayScoreData *score = SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_SCORE);
    u32 answer = CommEntryMenu_Update(bsw->entryMenu);

    if (answer != COMM_ENTRY_MENU_RUNNING) {
        CommEntryMenu_Free(bsw->entryMenu);
        bsw->entryMenu = NULL;
        switch (answer) {
        case COMM_ENTRY_MENU_DONE:
            *bsw->resultVar = BATTLE_SUBWAY_ENTRY_DONE;
            return TRUE;
        case COMM_ENTRY_MENU_CANCELLED:
            *bsw->resultVar = BATTLE_SUBWAY_ENTRY_CANCELLED;
            return TRUE;
        case COMM_ENTRY_MENU_ERROR:
        default:
            *bsw->resultVar = BATTLE_SUBWAY_ENTRY_ERROR;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL ScriptNative_BSubwayChildEntryMenuWait(VM *vm, void *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(data);
    GameData *gameData = GSYS_GetGameData(ScriptWork_GetGameSystem(data));
    SaveControl *save = GameData_GetSaveControl(gameData);
    EventWork *eventWork = GameData_GetEventWork(gameData);
    BSubwayScriptWork *bsw = GameData_GetBSubwayScriptWork(gameData);
    u32 mode = BSubwayPlayData_GetData(SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_PLAY),
                                       BATTLE_SUBWAY_PLAY_MODE, NULL);
    BSubwayScoreData *score = SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_SUBWAY_SCORE);
    u32 answer = CommEntryMenu_Update(bsw->entryMenu);

    if (answer != COMM_ENTRY_MENU_RUNNING) {
        CommEntryMenu_Free(bsw->entryMenu);
        bsw->entryMenu = NULL;
        switch (answer) {
        case COMM_ENTRY_MENU_DONE:
            *bsw->resultVar = BATTLE_SUBWAY_ENTRY_DONE;
            return TRUE;
        case COMM_ENTRY_MENU_CANCELLED:
        default:
            *bsw->resultVar = BATTLE_SUBWAY_ENTRY_CANCELLED;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL ScriptNative_BSubwayRecvWait(VM *vm, void *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = GSYS_GetGameData(ScriptWork_GetGameSystem(data));
    BSubwayScriptWork *bsw = GameData_GetBSubwayScriptWork(gameData);

    if (BSubwayComm_CheckRecv(bsw, ScriptWork_GetWorkAddr(data, gameData, bsw->resultVarId)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

enum {
    STEP_REMOVE_COMMANDS,
    STEP_EXIT_NET,
    STEP_WAIT_NET_END,
};

static GameEventReturnCode EventBSubwayCommEnd_Callback(GameEvent *event, u32 *state, void *data) {
    BSubwayScriptWork **bsw = data;

    switch (*state) {
    case STEP_REMOVE_COMMANDS:
        if (GFL_NetIsParent() == TRUE) {
            GFL_NetSetDisconnectError(FALSE);
        }
        if ((*bsw)->useExistingNet == TRUE) {
            BSubwayComm_RemoveCommands(*bsw);
        }
        (*state)++;
        break;
    case STEP_EXIT_NET:
        if (GFL_NetIsParent() == TRUE) {
            if (GFL_NetGetNegotiatedCount() <= 1) {
                GFL_NetExit(0);
                (*state)++;
            }
        } else {
            GFL_NetExit(0);
            (*state)++;
        }
        break;
    case STEP_WAIT_NET_END:
        if (GFL_NetIsEnded() == TRUE) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *EventBSubwayCommEnd_Create(GameSystem *gsys, BSubwayScriptWork *bsw) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBSubwayCommEnd_Callback, sizeof(BSubwayScriptWork *));
    BSubwayScriptWork **data = GameEvent_GetData(event);

    *data = bsw;
    return event;
}

enum {
    STEP_SET_WAIT,
    STEP_OPEN_YES_NUMBER,
    STEP_WAIT_YES_NUMBER,
    STEP_CLOSE_MENU,
};

static GameEventReturnCode EventBSubwayMessageWindow_Callback(GameEvent *event, u32 *state, void *data) {
    BSubwayMessageEvent *work = data;
    ScriptWork *arg = FieldScriptEnv_GetScriptWork(work->env);

    switch (*state) {
    case STEP_SET_WAIT:
        FieldScriptEnv_SetWaitCounter(work->env, 1);
        (*state)++;
    case STEP_OPEN_YES_NUMBER:
        if (FieldScriptEnv_UpdateWaitCounter(work->env) == TRUE) {
            work->window = MessageBGPrinter_CreateYesNoMenu(
                Field_GetMessageBGSystem(GSYS_GetField(FieldScriptEnv_GetGameSystem(work->env))), work->cursorRow);
            (*state)++;
        }
        break;
    case STEP_WAIT_YES_NUMBER:
        switch (MessageBGPrinter_YesNoMenuMain(work->window)) {
        case MESSAGE_BG_YES_NO_YES:
            *work->var = MESSAGE_BG_YES_NO_YES;
            (*state)++;
            break;
        case MESSAGE_BG_YES_NO_WAITING:
            break;
        default:
            *work->var = MESSAGE_BG_YES_NO_NUMBER;
            (*state)++;
            break;
        }
        break;
    case STEP_CLOSE_MENU:
        MessageBGPrinter_DeleteMenuFunction(work->window);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *EventBSubwayMessageWindow_Create(GameSystem *gsys, FieldScriptEnv *env, u16 *var, u32 cursorRow) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBSubwayMessageWindow_Callback, sizeof(BSubwayMessageEvent));
    BSubwayMessageEvent *work = GameEvent_GetData(event);

    work->env = env;
    work->var = var;
    work->cursorRow = cursorRow;
    return event;
}

// Places the subway's passengers: in mode 4 the players of the records in block 0x3a, and otherwise the actors of the
// stage the player has reached
static void BSubway_PlacePassengers(BSubwayScriptWork *bsw, GameData *gameData, MMSystem *mmSystem, Field *field) {
    int i = 0;
    u32 zoneId = Field_GetPlayerStateZoneID(field);
    u16 id = 0x80;
    u8 mode = bsw->playMode;

    if (mode == BATTLE_SUBWAY_MODE_WIFI) {
        const BSubwayActorPosition *pos = sActorPositions;
        BSubwayWifiLeader *list = BSubwayWifiData_AllocLeaders(
            SaveControl_GetBlockPtr(GameData_GetSaveControl(gameData), SAVE_BLOCK_BATTLE_SUBWAY_WIFI),
            HEAPID_GAME_EVENT);
        int count = BSubwayWifiLeader_CountList(list);
        BSubwayWifiLeader *record;
        FieldActor *actor;
        u32 index;
        u16 objCode;

        if (count != 0) {
            record = &list[count - 1];
            while (count != 0 && i < 5) {
                index = BSubwayWifiLeader_GetID(record) % 10;
                if (record->female == FALSE) {
                    objCode = sMaleLeaderObjCodes[index];
                } else {
                    objCode = sFemaleLeaderObjCodes[index];
                }
                actor =
                    CreateNewActorByParam(mmSystem, pos->x, pos->z, i % 4, id, objCode, MOVE_CODE_TURN_RANDOM, zoneId);
                SetActorUserParam(actor, count - 1, 0);
                SetActorSCRID(actor, 5);
                i++;
                record--;
                id++;
                count--;
                pos++;
            }
        }
        GFL_HeapFree(list);
        return;
    }
    {
        const BSubwayActor *entry = sActors;
        u16 stage = BSubwayScoreData_GetStage(bsw->scoreData, mode);
        FieldActor *actor;

        switch (mode) {
        case BATTLE_SUBWAY_MODE_SUPER_SINGLE:
        case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
        case BATTLE_SUBWAY_MODE_SUPER_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
            stage += 3;
            break;
        }
        while (entry->objCode != BATTLE_SUBWAY_PASSENGER_END) {
            if (sStages[entry->stage - 1] == stage) {
                actor = CreateNewActorByParam(mmSystem, entry->x, entry->z, i % 4, id, entry->objCode,
                                              MOVE_CODE_TURN_RANDOM, zoneId);
                SetActorUserParam(actor, i, 0);
                SetActorUserParam(actor, entry->messageId, 1);
                SetActorSCRID(actor, 5);
                if (id < 0xff) {
                    id++;
                }
            }
            entry++;
            i++;
        }
    }
}

static u16 BSubway_GetPassengerMessageId(FieldActor *actor) {
    return GetActorUserParam(actor, 1);
}

static BOOL BSubwayCommand_HasPassengerGift(BSubwayScriptWork *bsw, u16 index) {
    const BSubwayActor *entry = &sActors[index];

    if (bsw->playMode == BATTLE_SUBWAY_MODE_WIFI) {
        return FALSE;
    }
    if (entry->itemId != 0) {
        return TRUE;
    }
    return FALSE;
}

static void BSubwayCommand_GetPassengerGiftInfo(BSubwayScriptWork *bsw, u16 index, u16 *beforeMessage,
                                                u16 *afterMessage, u16 *giftItem) {
    const BSubwayActor *entry = &sActors[index];

    if (bsw->playMode == BATTLE_SUBWAY_MODE_WIFI) {
        *beforeMessage = 0;
        *afterMessage = 0;
        *giftItem = 4;
        return;
    }
    if (entry->itemId == 0) {
        *beforeMessage = 0;
        *afterMessage = 0;
        *giftItem = 4;
        return;
    }
    *beforeMessage = entry->messageId;
    *afterMessage = entry->afterGiftMessageId;
    *giftItem = entry->itemId;
}

static BOOL ScriptNative_BSubwayBattleRecordSaveWait(VM *vm, void *env) {
    GameData *gameData = GSYS_GetGameData(ScriptWork_GetGameSystem(FieldScriptEnv_GetScriptWork(env)));
    BSubwayScriptWork *bsw = GameData_GetBSubwayScriptWork(gameData);
    u32 modeIndex = BATTLE_RECORD_MODE_BATTLE_SUBWAY_SINGLE;
    int count = bsw->videoCounter;
    u32 result;

    switch (bsw->playMode) {
    case BATTLE_SUBWAY_MODE_DOUBLE:
    case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
        modeIndex = BATTLE_RECORD_MODE_BATTLE_SUBWAY_DOUBLE;
        break;
    case BATTLE_SUBWAY_MODE_MULTI:
    case BATTLE_SUBWAY_MODE_COMM_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
        modeIndex = BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI;
        break;
    }
    if (count > BATTLE_SUBWAY_COUNT_MAX) {
        count = BATTLE_SUBWAY_COUNT_MAX;
    }
    result =
        BattleRecord_FinishAndSaveSlot(gameData, 4, modeIndex, count, 0, &bsw->videoSequence, &bsw->videoSaveSequence);
    if (result == SAVE_RESULT_OK || result == SAVE_RESULT_NG) {
        return TRUE;
    }
    return FALSE;
}

// The regulation of a play mode, in arc 106
static u32 BSubway_GetModeRegulation(u32 mode) {
    u32 regulation = BATTLE_SUBWAY_RULE_SINGLE;

    switch (mode) {
    case BATTLE_SUBWAY_MODE_DOUBLE:
    case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
        regulation = BATTLE_SUBWAY_RULE_DOUBLE;
        break;
    case BATTLE_SUBWAY_MODE_MULTI:
    case BATTLE_SUBWAY_MODE_COMM_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
        regulation = BATTLE_SUBWAY_RULE_MULTI;
        break;
    }
    return regulation;
}

static u32 BSubway_GetZonePlayMode(Field *field) {
    u16 zoneId = Field_GetPlayerStateZoneID(field);
    u32 index = BATTLE_SUBWAY_MODE_SINGLE;

    switch (zoneId) {
    case ZONE_GEAR_STATION_2:
        index = BATTLE_SUBWAY_MODE_SINGLE;
        break;
    case ZONE_GEAR_STATION_3:
        index = BATTLE_SUBWAY_MODE_SUPER_SINGLE;
        break;
    case ZONE_GEAR_STATION_4:
        index = BATTLE_SUBWAY_MODE_DOUBLE;
        break;
    case ZONE_GEAR_STATION_5:
        index = BATTLE_SUBWAY_MODE_SUPER_DOUBLE;
        break;
    case ZONE_GEAR_STATION_6:
        index = BATTLE_SUBWAY_MODE_MULTI;
        break;
    case ZONE_GEAR_STATION_7:
        index = BATTLE_SUBWAY_MODE_SUPER_MULTI;
        break;
    case ZONE_GEAR_STATION_8:
        index = BATTLE_SUBWAY_MODE_WIFI;
        break;
    }
    return index;
}

static u16 BSubway_GetPlayerObjCode(PlayerInfo *info) {
    u8 version = PlayerInfo_GetVersion(info);
    u32 gender = getTrainerGender(info);

    if (version == VERSION_WHITE2 || version == VERSION_BLACK2) {
        if (gender == GENDER_MALE) {
            return 0xe7;
        }
        return 0xf0;
    }
    if (gender == GENDER_MALE) {
        return 1;
    }
    return 4;
}
