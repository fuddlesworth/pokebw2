#include "types.h"
#include "app/code_input/code_input.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "dpw/dpw_bt.h"
#include "dwc/dwc.h"
#include "dwc/dwc_encsession.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "nnsys/g2d.h"
#include "pml/pml_country_region.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_version.h"
#include "system/net/net_union_view.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_code_input_param.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/system_easy_chat.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/system/name_input.h"
#include "text/system/wifi_battle_subway.h"
#include "tournament/battle_subway/battle_subway_script.h"
#include "tournament/battle_subway/battle_subway_wifi_battle_subway.h"
#include "tournament/battle_subway/battle_subway_wifi_battle_subway_graphic.h"
#include "wifi/device/device_dpw_profile.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_nhttp_wrapper.h"
#include "wifi/login/login.h"

// The Wi-Fi Battle Subway's screen: its proc, the three things it does with the Battle Subway's server (sending the
// player's record, downloading a train's trainers and downloading a train's leaders), the requests behind them and the
// message window. The ROM names only wifi_bsubway_graphic.c, so the name of this file is a guess after it and after
// the callers' event_wifi_bsubway.c. All the names are ours

// Frames a request may take before it is given up, a minute
#define REQUEST_TIMEOUT (60 * 60)

// The ranks a Wi-Fi train has
#define RANK_MAX 10

// The name the player gets when the server finds a bad word in theirs
#ifdef BLACK2
#define DEFAULT_NAME_MESSAGE NameInput_Text_Kuro
#else
#define DEFAULT_NAME_MESSAGE NameInput_Text_Shiro
#endif

#define TEAM_POKEMON_COUNT 3
#define PLAYER_MESSAGE_COUNT 3
#define ROOM_PLAYER_COUNT 7
#define ROOM_LEADER_COUNT 30

#define PALETTE_COUNT 15
#define BLEND_STEPS 4

// The message window's BG, the yes/no menu's, and the frame's palette
#define MESSAGE_BG 1
#define YES_NO_BG 2
#define FRAME_PALETTE 13

// The proc's steps
enum {
    STATE_BGM_FADE_OUT,
    STATE_BGM_START,
    STATE_LOGIN,
    STATE_LOGIN_WAIT,
    STATE_VIEW_INIT,
    STATE_FADE_IN_WAIT,
    STATE_CONNECT,
    STATE_CONNECT_WAIT,
    STATE_CONNECT_PRINT_WAIT,
    STATE_CHECK_NAME,
    STATE_CHECK_NAME_WAIT,
    STATE_SET_PROFILE,
    STATE_SET_PROFILE_WAIT,
    STATE_MODE_MAIN,
    STATE_DISCONNECT,
    STATE_DISCONNECT_WAIT,
    STATE_LOGOUT,
    STATE_BGM_END,
    STATE_BGM_END_WAIT,
    STATE_END,
    STATE_ERROR,
    STATE_ERROR_WAIT,
};

// What a mode's function returns
enum {
    MODE_RESULT_CONTINUE,
    MODE_RESULT_END,
    MODE_RESULT_CANCEL,
};

// What the check of the team's Pokémon returns
enum {
    CHECK_RESULT_WAIT,
    CHECK_RESULT_OK,
    CHECK_RESULT_NG,
};

// What went wrong with the check of the team's Pokémon
enum {
    CHECK_ERROR_NONE,
    // A Pokémon failed the check a second time
    CHECK_ERROR_POKEMON,
    // The server refused the check
    CHECK_ERROR_STATUS,
    // The request failed, with an HTTP status
    CHECK_ERROR_HTTP,
};

// Sending the record, including the optional second team check.
enum {
    UPLOAD_PRINT_SENDING = 0,
    UPLOAD_CHECK_TEAM = 1,
    UPLOAD_WAIT_CHECK_TEAM = 2,
    UPLOAD_RECHECK_TEAM = 3,
    UPLOAD_WAIT_RECHECK_TEAM = 4,
    UPLOAD_SEND_RECORD = 5,
    UPLOAD_WAIT_SEND_RECORD = 6,
    UPLOAD_SAVE_SENT_RECORD = 7,
    UPLOAD_WAIT_SAVE = 8,
    UPLOAD_WAIT_SENT_MESSAGE = 9,
    UPLOAD_END = 10,
};

// Downloading a train to challenge; an already-taken train returns to the room prompt.
enum {
    TRAIN_REQUEST_COUNT = 0,
    TRAIN_WAIT_COUNT = 1,
    TRAIN_PRINT_ROOM_PROMPT = 2,
    TRAIN_WAIT_ROOM_PROMPT = 3,
    TRAIN_FADE_OUT = 4,
    TRAIN_WAIT_FADE_OUT = 5,
    TRAIN_CALL_ROOM_INPUT = 6,
    TRAIN_RESTORE_VIEW = 7,
    TRAIN_CHECK_ROOM_INPUT = 8,
    TRAIN_WAIT_DOWNLOAD = 9,
    TRAIN_SAVE_TRAIN = 10,
    TRAIN_WAIT_SAVE = 11,
    TRAIN_WAIT_RECEIVED_MESSAGE = 12,
    TRAIN_END = 13,
    TRAIN_PRINT_ALREADY_TAKEN = 14,
    TRAIN_WAIT_ALREADY_TAKEN = 15,
    TRAIN_PRINT_CANCEL_PROMPT = 16,
    TRAIN_WAIT_CANCEL_PROMPT = 17,
    TRAIN_START_CANCEL_MENU = 18,
    TRAIN_WAIT_CANCEL_MENU = 19,
};

// Downloading leaders; declining cancellation restarts at the rank prompt.
enum {
    LEADERS_PRINT_RANK_PROMPT = 0,
    LEADERS_WAIT_RANK_PROMPT = 1,
    LEADERS_FADE_OUT_RANK = 2,
    LEADERS_WAIT_FADE_OUT_RANK = 3,
    LEADERS_CALL_RANK_INPUT = 4,
    LEADERS_RESTORE_RANK_VIEW = 5,
    LEADERS_CHECK_RANK_INPUT = 6,
    LEADERS_WAIT_COUNT = 7,
    LEADERS_WAIT_ROOM_PROMPT = 8,
    LEADERS_FADE_OUT_ROOM = 9,
    LEADERS_WAIT_FADE_OUT_ROOM = 10,
    LEADERS_CALL_ROOM_INPUT = 11,
    LEADERS_RESTORE_ROOM_VIEW = 12,
    LEADERS_CHECK_ROOM_INPUT = 13,
    LEADERS_WAIT_DOWNLOAD = 14,
    LEADERS_SAVE_LEADERS = 15,
    LEADERS_WAIT_SAVE = 16,
    LEADERS_WAIT_RECEIVED_MESSAGE = 17,
    LEADERS_END = 18,
    LEADERS_PRINT_CANCEL_PROMPT = 19,
    LEADERS_WAIT_CANCEL_PROMPT = 20,
    LEADERS_START_CANCEL_MENU = 21,
    LEADERS_WAIT_CANCEL_MENU = 22,
};

// HTTP response statuses returned by NHttpRap_GetStatus.
enum {
    HTTP_STATUS_OK = 200,
    HTTP_STATUS_BAD_REQUEST = 400,
    HTTP_STATUS_UNAUTHORIZED = 401,
    HTTP_STATUS_REQUEST_TIMEOUT = 408,
};

// Results of WaitCheckName, separate from DWCProfState.
enum {
    NAME_CHECK_WAIT = 0,
    NAME_CHECK_DONE = 1,
    NAME_CHECK_REPLACED = 2,
};

// The server library's types, which are the DS Wi-Fi library's Dpw_Bt_Player, Dpw_Bt_Leader and Dpw_Bt_Room. The
// library's functions take them as untyped pointers. The Pokémon are BSubwayPokemon and the messages PMSData, kept as
// bytes: the types are aligned to 2 bytes
typedef struct {
    u8 pokemon[TEAM_POKEMON_COUNT][sizeof(BSubwayPokemon)];
    u16 name[8];
    u8 versionCode;
    u8 langCode;
    u8 countryCode;
    u8 localCode;
    u8 playerId[4];
    u8 leaderMessage[sizeof(EasyChatData)];
    u8 ngName : 1;
    u8 gender : 1;
    u8 : 6;
    u8 trainerType;
    u8 messages[PLAYER_MESSAGE_COUNT][sizeof(EasyChatData)];
    u16 result;
} Dpw_Bt_Player;

typedef struct {
    u16 name[8];
    u8 versionCode;
    u8 langCode;
    u8 countryCode;
    u8 localCode;
    u8 playerId[4];
    u8 leaderMessage[8];
    u8 flags;
    u8 padding;
} Dpw_Bt_Leader;

typedef struct {
    Dpw_Bt_Player players[ROOM_PLAYER_COUNT];
    Dpw_Bt_Leader leaders[ROOM_LEADER_COUNT];
} Dpw_Bt_Room;

// Palette 1's colors 4 to 10 cycle through blends of the file's palettes, a step every other frame, as on the Wi-Fi
// login's screen (wifilogin_disp.c)
typedef struct {
    TCB *task;
    BOOL active;
    u16 palettes[PALETTE_COUNT][16];
    u16 blended[PALETTE_COUNT * BLEND_STEPS][16];
    s16 frame;
    u8 unk96A;
    u8 skip;
    // The BG that scrolls with the cycle
    u8 scrollBg;
    u8 unk96D[3];
} WifiBSubwayPaletteCycle;

// The screen's display: the BGs and the message window
typedef struct {
    BOOL initialized;
    HeapID heapId;
    WifiBSubwayGraphic *graphic;
    WifiBSubwayPaletteCycle cycle;
    BmpWindow *window;
    BmpMenu *yesNumber;
    // The frames' characters, of the message window's BG and of the yes/no menu's
    u32 messageFrameChars;
    u32 yesNoFrameChars;
    WaitIcon *waitIcon;
    MessageData *messageData;
    WordSet *wordSet;
    Font *font;
    StringBuf *message;
    StringBuf *expanded;
    PrintStream *stream;
    TCBExManager *tcbManager;
} WifiBSubwayView;

// A train's download: the number of trains a rank has, then the trainers and leaders of one
typedef struct {
    BOOL hasCount;
    BOOL downloaded;
    u16 rank;
    u16 number;
    u16 count;
    Dpw_Bt_Room data;
} WifiBSubwayRoom;

// The check of the player's name for bad words
typedef struct {
    u16 name[12];
    const u16 *words;
    char result;
    int badWordCount;
    HeapID heapId;
} WifiBSubwayNameCheck;

// The player's profile and record, as the server takes them
typedef struct {
    BOOL profileSet;
    Dpw_Common_Profile profile;
    Dpw_Common_ProfileResult profileResult;
    Dpw_Bt_Player player;
    BSubwayWifiData *wifiData;
    BSubwayScoreData *score;
    // The check of the team's Pokémon, whose signature goes with the record
    NHttpRap *nhttp;
    u16 pokemonCount;
    u8 sign[0x80];
    WifiBSubwayNameCheck nameCheck;
    // A copy of the player's, whose name the check may replace
    PlayerInfo *playerInfo;
} WifiBSubwayUpload;

// What went wrong with a request
typedef struct {
    // The server library's error, when negative
    s32 dpwResult;
    // The server's state, a DPW_BT_SERVER_STATE_*, which nothing sets
    u32 serverState;
    // Whether the request ran out of time
    u16 timeout;
    s16 timer;
    // A CHECK_ERROR_*, and the HTTP status of CHECK_ERROR_HTTP
    u32 checkError;
    s32 httpStatus;
} WifiBSubwayError;

typedef struct {
    WifiBSubwayParam *param;
    WifiBSubwayView view;
    WifiLoginParam login;
    WifiLogoutParam logout;
    u8 loginBuffer[0x174];
    // Whether the server library runs
    u16 dpwActive;
    u16 saving;
    // The mode's step
    u32 seq;
    // The number the player typed
    u32 inputNumber;
    WifiBSubwayRoom room;
    WifiBSubwayUpload upload;
    WifiBSubwayError error;
    CodeInputParam *codeInput;
    GameData *gameData;
    AdventureSave *adventure;
    WifiList *wifiList;
    PlayerInfo *playerInfo;
    BSubwayWifiData *wifiData;
    BSubwayScoreData *score;
} WifiBSubwayWork;

typedef u32 (*WifiBSubwayModeFunction)(WifiBSubwayWork *work, HeapID heapId);

static BOOL WifiBSubway_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBSubway_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBSubway_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBSubway_CanCheckError(WifiBSubwayWork *work, int state);
static void WifiBSubwayRoom_Init(WifiBSubwayRoom *room);
static void WifiBSubwayRoom_RequestCount(WifiBSubwayRoom *room, WifiBSubwayError *error, u16 rank);
static BOOL WifiBSubwayRoom_WaitCount(WifiBSubwayRoom *room, WifiBSubwayError *error);
static void WifiBSubwayRoom_Download(WifiBSubwayRoom *room, WifiBSubwayError *error, u16 number);
static BOOL WifiBSubwayRoom_WaitDownload(WifiBSubwayRoom *room, WifiBSubwayError *error);
static u32 WifiBSubwayRoom_GetRank(const WifiBSubwayRoom *room);
static u32 WifiBSubwayRoom_GetNumber(const WifiBSubwayRoom *room);
static u32 WifiBSubwayRoom_GetCount(const WifiBSubwayRoom *room);
static u32 WifiBSubwayRoom_GetCountDigits(const WifiBSubwayRoom *room);
static void WifiBSubwayRoom_FixData(WifiBSubwayRoom *room);
static void WifiBSubwayRoom_SavePlayers(WifiBSubwayRoom *room, BSubwayWifiData *wifiData);
static void WifiBSubwayRoom_SaveLeaders(WifiBSubwayRoom *room, BSubwayWifiData *wifiData);
static void WifiBSubwayUpload_Init(WifiBSubwayUpload *upload, HeapID heapId);
static void WifiBSubwayUpload_Free(WifiBSubwayUpload *upload);
static void WifiBSubwayUpload_CheckName(WifiBSubwayUpload *upload, GameData *gameData, HeapID heapId);
static u32 WifiBSubwayUpload_WaitCheckName(WifiBSubwayUpload *upload, HeapID heapId);
static void WifiBSubwayUpload_SetProfile(WifiBSubwayUpload *upload, GameData *gameData, WifiBSubwayError *error);
static BOOL WifiBSubwayUpload_WaitProfile(WifiBSubwayUpload *upload, WifiBSubwayError *error);
static void WifiBSubwayUpload_FillPlayer(Dpw_Bt_Player *player, GameData *gameData, PlayerInfo *playerInfo);
static void WifiBSubwayUpload_OnError(void *work, int code, int type, int error);
static void WifiBSubwayUpload_CheckPokemon(WifiBSubwayUpload *upload, WifiBSubwayError *error, void *loginBuffer,
                                           HeapID heapId);
static u32 WifiBSubwayUpload_WaitCheckPokemon(WifiBSubwayUpload *upload, WifiBSubwayError *error, BOOL last);
static void WifiBSubwayUpload_ResetNickname(WifiBSubwayUpload *upload, int index);
static void WifiBSubwayUpload_CancelCheck(WifiBSubwayUpload *upload);
static void WifiBSubwayUpload_Send(WifiBSubwayUpload *upload, WifiBSubwayError *error);
static BOOL WifiBSubwayUpload_WaitSend(WifiBSubwayUpload *upload, WifiBSubwayError *error);
static void WifiBSubwayError_Init(WifiBSubwayError *error);
static void WifiBSubwayError_StartDpw(WifiBSubwayError *error);
static BOOL WifiBSubwayError_WaitDpw(WifiBSubwayError *error, s32 *result);
static BOOL WifiBSubwayError_Check(const WifiBSubwayError *error);
static u32 WifiBSubwayError_GetMessage(const WifiBSubwayError *error);
static BOOL WifiBSubwayError_ShowHttpError(const WifiBSubwayError *error);
static void WifiBSubwayError_SetCheckError(WifiBSubwayError *error, u32 checkError);
static void WifiBSubwayError_SetHttpError(WifiBSubwayError *error, s32 status);
static void WifiBSubwayError_StartHttp(WifiBSubwayError *error);
static void WifiBSubwayError_CountHttp(WifiBSubwayError *error);
static void WifiBSubway_CallRoomInput(WifiBSubwayWork *work, HeapID heapId);
static void WifiBSubway_CallRankInput(WifiBSubwayWork *work, HeapID heapId);
static void WifiBSubway_FreeCodeInput(WifiBSubwayWork *work);
static u32 WifiBSubway_GetCodeInputNumber(WifiBSubwayWork *work);
static void WifiBSubway_CallLogin(WifiBSubwayWork *work);
static void WifiBSubway_FreeLogin(WifiBSubwayWork *work);
static u32 WifiBSubway_GetLoginResult(const WifiBSubwayWork *work);
static void WifiBSubway_CallLogout(WifiBSubwayWork *work);
static void WifiBSubway_FreeLogout(WifiBSubwayWork *work);
static u32 WifiBSubway_RunMode(WifiBSubwayWork *work, HeapID heapId);
static u32 WifiBSubway_UploadMain(WifiBSubwayWork *work, HeapID heapId);
static u32 WifiBSubway_DownloadTrainMain(WifiBSubwayWork *work, HeapID heapId);
static u32 WifiBSubway_DownloadLeadersMain(WifiBSubwayWork *work, HeapID heapId);
static void WifiBSubway_Connect(WifiBSubwayWork *work);
static BOOL WifiBSubway_WaitConnect(WifiBSubwayWork *work);
static void WifiBSubway_Disconnect(WifiBSubwayWork *work);
static BOOL WifiBSubway_WaitDisconnect(WifiBSubwayWork *work);
static BOOL WifiBSubway_PrintError(WifiBSubwayWork *work);
static BOOL WifiBSubway_WaitError(WifiBSubwayWork *work);
static void WifiBSubwayView_Init(WifiBSubwayView *view, HeapID heapId);
static void WifiBSubwayView_Free(WifiBSubwayView *view);
static void WifiBSubwayView_Update(WifiBSubwayView *view);
static void WifiBSubwayView_LoadGraphics(WifiBSubwayView *view, HeapID heapId);
static void WifiBSubwayView_CyclePalette(TCB *task, void *work);
static void WifiBSubwayView_FreeGraphics(WifiBSubwayView *view);
static void WifiBSubwayView_Print(WifiBSubwayView *view, u32 message);
static BOOL WifiBSubwayView_WaitPrint(WifiBSubwayView *view);
static void WifiBSubwayView_SetNumber(WifiBSubwayView *view, u32 index, u32 number, u32 digits);
static void WifiBSubwayView_StartYesNumber(WifiBSubwayView *view);
static u32 WifiBSubwayView_UpdateYesNumber(WifiBSubwayView *view);
static void WifiBSubwayView_StartWaitIcon(WifiBSubwayView *view);
static void WifiBSubwayView_StopWaitIcon(WifiBSubwayView *view);
static void WifiBSubway_StartSave(WifiBSubwayWork *work);
static BOOL WifiBSubway_WaitSave(WifiBSubwayWork *work);

const GameProcFunctions WIFI_BATTLE_SUBWAY_PROC_FUNCTIONS = {
    WifiBSubway_ProcInit,
    WifiBSubway_ProcMain,
    WifiBSubway_ProcExit,
};

static ConfirmDialogSetup sWifiBSubwayYesNoSetup = { YES_NO_BG, 24, 13, 12, 0 };
// The groups of digits of a train's number, whose length depends on how many trains there are, and of a rank
static int sWifiBSubwayRoomBlocks[CODE_INPUT_BLOCK_COUNT] = { 3, 0, 0 };
static int sWifiBSubwayRankBlocks[CODE_INPUT_BLOCK_COUNT] = { 2, 0, 0 };

static BOOL WifiBSubway_ProcInit(GameProc *proc, u32 *state, void *paramPtr, void *data) {
    WifiBSubwayParam *param = paramPtr;
    WifiBSubwayWork *work;
    GameData *gameData;
    SaveControl *save;

    GFL_OvlLoad(OVERLAY_ID(189));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_BATTLE_SUBWAY, 0x18000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiBSubwayWork), HEAPID_WIFI_BATTLE_SUBWAY);
    MI_CpuFill8(work, 0, sizeof(WifiBSubwayWork));
    work->param = param;
    param->result = WIFI_BATTLE_SUBWAY_RESULT_ERROR;
    gameData = GSYS_GetGameData(work->param->gsys);
    save = GameData_GetSaveControl(gameData);
    work->gameData = gameData;
    work->adventure = getSaveAdventureDataBlk(save);
    work->wifiList = GameData_GetWifiList(gameData);
    work->playerInfo = GetGameDataPlayerInfo(gameData);
    work->wifiData = GameData_GetBSubwayWifiData(gameData);
    work->score = GameData_GetBSubwayScoreData(gameData);
    WifiBSubwayRoom_Init(&work->room);
    WifiBSubwayUpload_Init(&work->upload, HEAPID_WIFI_BATTLE_SUBWAY);
    WifiBSubwayError_Init(&work->error);
    return TRUE;
}

static BOOL WifiBSubway_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBSubwayWork *work = data;

    if (WifiBSubway_CanCheckError(work, *state)) {
        if (WifiBSubwayError_Check(&work->error) || GFL_NetErrorCheck()) {
            *state = STATE_ERROR;
        }
    }
    switch (*state) {
    case STATE_BGM_FADE_OUT:
        GFL_SoundBGMFadeOut(6);
        (*state)++;
        break;
    case STATE_BGM_START:
        if (!GFL_SoundBGMIsFading()) {
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            GFL_SoundBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
            GFL_SoundBGMFadeIn(6);
            (*state)++;
        }
        break;
    case STATE_LOGIN:
        WifiBSubway_CallLogin(work);
        (*state)++;
        break;
    case STATE_LOGIN_WAIT:
        if (WifiBSubway_GetLoginResult(work) == WIFILOGIN_RESULT_OK) {
            (*state)++;
        } else {
            work->param->result = WIFI_BATTLE_SUBWAY_RESULT_CANCEL;
            *state = STATE_BGM_END;
        }
        break;
    case STATE_VIEW_INIT:
        WifiBSubwayView_Init(&work->view, HEAPID_WIFI_BATTLE_SUBWAY);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
        (*state)++;
        break;
    case STATE_FADE_IN_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case STATE_CONNECT:
        WifiBSubway_Connect(work);
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_CommunicatingPleaseStandBy);
        WifiBSubwayView_StartWaitIcon(&work->view);
        (*state)++;
        break;
    case STATE_CONNECT_WAIT:
        if (WifiBSubway_WaitConnect(work)) {
            (*state)++;
        }
        break;
    case STATE_CONNECT_PRINT_WAIT:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            (*state)++;
        }
        break;
    case STATE_CHECK_NAME:
        WifiBSubwayUpload_CheckName(&work->upload, work->gameData, HEAPID_WIFI_BATTLE_SUBWAY);
        (*state)++;
        break;
    case STATE_CHECK_NAME_WAIT:
        if (WifiBSubwayUpload_WaitCheckName(&work->upload, HEAPID_WIFI_BATTLE_SUBWAY)) {
            (*state)++;
        }
        break;
    case STATE_SET_PROFILE:
        WifiBSubwayUpload_SetProfile(&work->upload, work->gameData, &work->error);
        (*state)++;
        break;
    case STATE_SET_PROFILE_WAIT:
        if (WifiBSubwayUpload_WaitProfile(&work->upload, &work->error)) {
            (*state)++;
        }
        break;
    case STATE_MODE_MAIN: {
        u32 result = WifiBSubway_RunMode(work, HEAPID_WIFI_BATTLE_SUBWAY);

        if (result == MODE_RESULT_END) {
            work->param->result = WIFI_BATTLE_SUBWAY_RESULT_OK;
            (*state)++;
        } else if (result == MODE_RESULT_CANCEL) {
            work->param->result = WIFI_BATTLE_SUBWAY_RESULT_CANCEL;
            (*state)++;
        }
        break;
    }
    case STATE_DISCONNECT:
        WifiBSubway_Disconnect(work);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        (*state)++;
        break;
    case STATE_DISCONNECT_WAIT:
        if (WifiBSubway_WaitDisconnect(work) && !GFL_FadeIsRunning()) {
            WifiBSubwayView_Free(&work->view);
            (*state)++;
        }
        break;
    case STATE_LOGOUT:
        if (!GFL_NetErrorShow(FALSE)) {
            WifiBSubway_CallLogout(work);
        }
        (*state)++;
        break;
    case STATE_BGM_END:
        GFL_SoundBGMFadeOut(6);
        (*state)++;
        break;
    case STATE_BGM_END_WAIT:
        if (!GFL_SoundBGMIsFading()) {
            (*state)++;
        }
        break;
    case STATE_END:
        return TRUE;
    case STATE_ERROR:
        if (WifiBSubway_PrintError(work)) {
            *state = STATE_ERROR_WAIT;
        } else {
            *state = STATE_DISCONNECT;
        }
        WifiBSubwayUpload_CancelCheck(&work->upload);
        break;
    case STATE_ERROR_WAIT:
        if (WifiBSubway_WaitError(work)) {
            *state = STATE_DISCONNECT;
        }
        break;
    }
    if (work->dpwActive) {
        DpwBt_Process();
    }
    WifiBSubwayView_Update(&work->view);
    return FALSE;
}

static BOOL WifiBSubway_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBSubwayWork *work = data;

    WifiBSubway_FreeCodeInput(work);
    WifiBSubway_FreeLogin(work);
    WifiBSubway_FreeLogout(work);
    WifiBSubwayUpload_Free(&work->upload);
    WifiBSubwayView_Free(&work->view);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_BATTLE_SUBWAY);
    GFL_OvlUnload(OVERLAY_ID(189));
    GFL_SoundBGMPop();
    GFL_SoundBGMSetPaused(FALSE);
    GFL_SoundBGMFadeIn(60);
    return TRUE;
}

// Whether an error is acted on: up to the mode's steps, while the server library runs and nothing is being saved
static BOOL WifiBSubway_CanCheckError(WifiBSubwayWork *work, int state) {
    if (state <= STATE_MODE_MAIN && !GFL_FadeIsRunning() && work->dpwActive && !work->saving) {
        return TRUE;
    }
    return FALSE;
}

static void WifiBSubwayRoom_Init(WifiBSubwayRoom *room) {
    MI_CpuFill8(room, 0, sizeof(WifiBSubwayRoom));
}

// Asks the server how many trains a rank has
static void WifiBSubwayRoom_RequestCount(WifiBSubwayRoom *room, WifiBSubwayError *error, u16 rank) {
    room->rank = rank;
    DpwBt_GetRoomNumber((u8)rank);
    WifiBSubwayError_StartDpw(error);
}

static BOOL WifiBSubwayRoom_WaitCount(WifiBSubwayRoom *room, WifiBSubwayError *error) {
    s32 result;

    if (WifiBSubwayError_WaitDpw(error, &result) && !WifiBSubwayError_Check(error)) {
        room->count = result;
        room->hasCount = TRUE;
        return TRUE;
    }
    return FALSE;
}

// Asks the server for a train of the rank
static void WifiBSubwayRoom_Download(WifiBSubwayRoom *room, WifiBSubwayError *error, u16 number) {
    room->number = number;
    DpwBt_Download((u8)room->rank, (u8)room->number, &room->data);
    WifiBSubwayError_StartDpw(error);
}

static BOOL WifiBSubwayRoom_WaitDownload(WifiBSubwayRoom *room, WifiBSubwayError *error) {
    s32 result;

    if (room->downloaded) {
        return TRUE;
    }
    if (WifiBSubwayError_WaitDpw(error, &result) && !WifiBSubwayError_Check(error)) {
        room->downloaded = TRUE;
        return TRUE;
    }
    return FALSE;
}

static u32 WifiBSubwayRoom_GetRank(const WifiBSubwayRoom *room) {
    return room->rank;
}

static u32 WifiBSubwayRoom_GetNumber(const WifiBSubwayRoom *room) {
    return room->number;
}

static u32 WifiBSubwayRoom_GetCount(const WifiBSubwayRoom *room) {
    return room->count;
}

// How many digits a train's number has
static u32 WifiBSubwayRoom_GetCountDigits(const WifiBSubwayRoom *room) {
    if (room->count < 100) {
        return 2;
    }
    return 3;
}

// Replaces the countries, regions and trainer types that this game doesn't know
static void WifiBSubwayRoom_FixData(WifiBSubwayRoom *room) {
    Dpw_Bt_Player *players = room->data.players;
    Dpw_Bt_Leader *leaders = room->data.leaders;
    int i;

    for (i = 0; i < ROOM_PLAYER_COUNT; i++) {
        players[i].countryCode =
            Country_GetValidCountry(players[i].countryCode, players[i].localCode, players[i].langCode);
        players[i].localCode =
            Country_GetValidRegion(players[i].countryCode, players[i].localCode, players[i].langCode);
        players[i].trainerType = UnionView_GetTrainerClass(UnionView_FindTrainerClass(players[i].trainerType));
    }
    for (i = 0; i < ROOM_LEADER_COUNT; i++) {
        leaders[i].countryCode =
            Country_GetValidCountry(leaders[i].countryCode, leaders[i].localCode, leaders[i].langCode);
        leaders[i].localCode =
            Country_GetValidRegion(leaders[i].countryCode, leaders[i].localCode, leaders[i].langCode);
    }
}

// Saves the train's trainers, and that the train was taken on the server's date
static void WifiBSubwayRoom_SavePlayers(WifiBSubwayRoom *room, BSubwayWifiData *wifiData) {
    RTCTime time;
    RTCDate date;

    DWC_GetDateTime(&date, &time);
    BSubwayWifiData_SetPlayers(wifiData, room->data.players, room->rank, room->number);
    BSubwayWifiData_SetRoomFlag(wifiData, room->rank, room->number, &date);
}

static void WifiBSubwayRoom_SaveLeaders(WifiBSubwayRoom *room, BSubwayWifiData *wifiData) {
    BSubwayWifiData_SetLeaders(wifiData, room->data.leaders, room->rank, room->number);
}

static void WifiBSubwayUpload_Init(WifiBSubwayUpload *upload, HeapID heapId) {
    MI_CpuFill8(upload, 0, sizeof(WifiBSubwayUpload));
    upload->playerInfo = PlayerInfo_Create(heapId);
}

static void WifiBSubwayUpload_Free(WifiBSubwayUpload *upload) {
    if (upload->playerInfo != NULL) {
        GFL_HeapFree(upload->playerInfo);
        upload->playerInfo = NULL;
    }
}

// Copies the player's profile and asks the server whether the name is a bad word
static void WifiBSubwayUpload_CheckName(WifiBSubwayUpload *upload, GameData *gameData, HeapID heapId) {
    StringBuf *name;
    const u16 *chars;
    u32 i;

    PlayerInfo_Copy(GetGameDataPlayerInfo(gameData), upload->playerInfo);
    name = copyTrainerNameToNewStringBuffer(upload->playerInfo->name, heapId);
    MI_CpuFill8(&upload->nameCheck, 0, sizeof(WifiBSubwayNameCheck));
    upload->nameCheck.heapId = heapId;
    chars = GFL_StringBufGetStringPtr(name);
    for (i = 0; i < GFL_StringBufGetCharCount(name) + 1; i++) {
        if (chars[i] == GFL_StringBufGetTerminator()) {
            upload->nameCheck.name[i] = 0;
        } else {
            upload->nameCheck.name[i] = chars[i];
        }
    }
    upload->nameCheck.words = upload->nameCheck.name;
    upload->nameCheck.badWordCount = 0;
    DWC_CheckProfanityExAsync(&upload->nameCheck.words, 1, NULL, 0, &upload->nameCheck.result,
                              &upload->nameCheck.badWordCount, sizeof(upload->sign));
    GFL_StringBufFree(name);
}

// Returns 0 until the check ends, 1 once it does, and 2 when the name was replaced
static u32 WifiBSubwayUpload_WaitCheckName(WifiBSubwayUpload *upload, HeapID heapId) {
    BOOL done = DWC_CheckProfanityProcess() == DWC_PROF_STATE_SUCCESS;
    BOOL bad;

    if (done) {
        bad = upload->nameCheck.badWordCount > 0;
    }
    if (!done) {
        return NAME_CHECK_WAIT;
    }
    if (done == TRUE && bad == TRUE) {
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, heapId);
        StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, DEFAULT_NAME_MESSAGE);

        GFL_MessageDataFree(messageData);
        copyTrainerNameFromStringBuffer(upload->playerInfo, name);
        GFL_StringBufFree(name);
        return NAME_CHECK_REPLACED;
    }
    return NAME_CHECK_DONE;
}

// Sends the player's profile and fills the record
static void WifiBSubwayUpload_SetProfile(WifiBSubwayUpload *upload, GameData *gameData, WifiBSubwayError *error) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    BSubwayWifiData *wifiData = GameData_GetBSubwayWifiData(gameData);
    BSubwayScoreData *score = GameData_GetBSubwayScoreData(gameData);
    PlayerInfo *playerInfo = upload->playerInfo;

    DpwProfile_Fill(&upload->profile, playerInfo);
    DpwBt_SetProfile(&upload->profile, &upload->profileResult);
    WifiBSubwayError_StartDpw(error);
    WifiBSubwayUpload_FillPlayer(&upload->player, gameData, playerInfo);
    upload->wifiData = wifiData;
    upload->score = score;
}

static BOOL WifiBSubwayUpload_WaitProfile(WifiBSubwayUpload *upload, WifiBSubwayError *error) {
    s32 result;

    if (WifiBSubwayError_WaitDpw(error, &result) && !WifiBSubwayError_Check(error)) {
        upload->profileSet = TRUE;
        return TRUE;
    }
    return FALSE;
}

static void WifiBSubwayUpload_FillPlayer(Dpw_Bt_Player *player, GameData *gameData, PlayerInfo *playerInfo) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    UnityTowerSurveySave *survey = getUnityTower_SurveySaveBlkAddrress(save);
    WifiList *wifiList = GameData_GetWifiList(gameData);
    BSubwayScoreData *score = GameData_GetBSubwayScoreData(gameData);
    CGearSave *cgear = getCGearDataBlkAddress(save);
    int i;

    MI_CpuFill8(player, 0, sizeof(Dpw_Bt_Player));
    MI_CpuCopy8(GetPlayerName(playerInfo), player->name, sizeof(player->name));
    *(u32 *)player->playerId = getIDAsUInt(playerInfo);
    player->versionCode = game_version;
    player->langCode = region;
    player->countryCode = UnityTowerVisitor_GetCountry(playerInfo);
    player->localCode = UnityTowerVisitor_GetProvince(playerInfo);
    player->gender = getTrainerGender(playerInfo);
    player->trainerType = PlayerInfo_GetUnionView(playerInfo);
    player->trainerType = UnionView_GetTrainerClass(player->trainerType);
    for (i = 0; i < PLAYER_MESSAGE_COUNT; i++) {
        CGearPhrases_Get(cgear, i + 1, (EasyChatData *)player->messages[i]);
    }
    CGearPhrases_Get(cgear, 4, (EasyChatData *)player->leaderMessage);
    player->result = BSubwayScoreData_GetWifiScore(score);
    BSubwayScoreData_GetTeam(score, 1, player->pokemon);
}

// Ends the check's request when the Wi-Fi library reports an error
static void WifiBSubwayUpload_OnError(void *data, int code, int type, int error) {
    WifiBSubwayUpload *upload = data;

    if (upload->nhttp != NULL) {
        NHttpRap_EndRequest(upload->nhttp);
    }
}

// Asks the server to check the team's Pokémon
static void WifiBSubwayUpload_CheckPokemon(WifiBSubwayUpload *upload, WifiBSubwayError *error, void *loginBuffer,
                                           HeapID heapId) {
    upload->nhttp = NHttpRap_Create(heapId, PlayerInfo_GetProfileId(upload->playerInfo), loginBuffer);
    DWCRap_SetErrorFunc(WifiBSubwayUpload_OnError, upload);
    NHttpRap_BeginPost(upload->nhttp, heapId, sizeof(upload->player.pokemon), 4);
    NHttpRap_AddPostData(upload->nhttp, upload->player.pokemon, sizeof(upload->player.pokemon));
    upload->pokemonCount = TEAM_POKEMON_COUNT;
    NHttpRap_SendValidate(upload->nhttp);
    NHttpRap_StartRequest(upload->nhttp);
    WifiBSubwayError_StartHttp(error);
}

// Returns a CHECK_RESULT_*. A Pokémon that fails the check gets its species' name for a nickname, to be checked
// again; on the last check, the failure is an error instead
static u32 WifiBSubwayUpload_WaitCheckPokemon(WifiBSubwayUpload *upload, WifiBSubwayError *error, BOOL last) {
    u32 result = CHECK_RESULT_WAIT;
    int status = NHttpRap_GetStatus(upload->nhttp);
    int poll = NHttpRap_Poll(upload->nhttp);
    void *answer;
    int i;

    if (status != HTTP_STATUS_OK && poll == 0) {
        WifiBSubwayError_SetHttpError(error, status);
        NHttpRap_EndRequest(upload->nhttp);
        NHttpRap_FreePostData(upload->nhttp);
        NHttpRap_Destroy(upload->nhttp);
        upload->nhttp = NULL;
        DWCRap_SetErrorFunc(NULL, NULL);
        return CHECK_RESULT_NG;
    }
    if (poll != 0) {
        WifiBSubwayError_CountHttp(error);
    } else {
        answer = NHttpRap_GetAnswer(upload->nhttp);
        if (NHttpRap_GetCheckStatus(answer) == 0) {
            BOOL ok = TRUE;

            MI_CpuCopy8(NHttpRap_GetCheckSignature(answer, upload->pokemonCount), upload->sign, sizeof(upload->sign));
            for (i = 0; i < upload->pokemonCount; i++) {
                if (NHttpRap_GetCheckResult(answer, i)) {
                    ok = FALSE;
                    if (last) {
                        WifiBSubwayError_SetCheckError(error, CHECK_ERROR_POKEMON);
                    } else {
                        WifiBSubwayUpload_ResetNickname(upload, i);
                    }
                }
            }
            if (ok) {
                result = CHECK_RESULT_OK;
            } else {
                result = CHECK_RESULT_NG;
            }
        } else {
            if (last) {
                WifiBSubwayError_SetCheckError(error, CHECK_ERROR_STATUS);
            }
            result = CHECK_RESULT_NG;
            for (i = 0; i < upload->pokemonCount; i++) {
                if (NHttpRap_GetCheckResult(answer, i)) {
                    WifiBSubwayUpload_ResetNickname(upload, i);
                }
            }
        }
        NHttpRap_FreePostData(upload->nhttp);
        NHttpRap_Destroy(upload->nhttp);
        upload->nhttp = NULL;
        DWCRap_SetErrorFunc(NULL, NULL);
    }
    return result;
}

static void WifiBSubwayUpload_ResetNickname(WifiBSubwayUpload *upload, int index) {
    BSubwayPokemon *pokemon = (BSubwayPokemon *)upload->player.pokemon;

    GFL_MessageDataLoadRawString(g_PMLSpeciesNamesResident, pokemon[index].species, pokemon[index].nickname,
                                 NELEMS(pokemon[index].nickname));
}

static void WifiBSubwayUpload_CancelCheck(WifiBSubwayUpload *upload) {
    if (upload->nhttp != NULL) {
        DWCRap_SetErrorFunc(NULL, NULL);
        NHttpRap_FreePostData(upload->nhttp);
        NHttpRap_Destroy(upload->nhttp);
        upload->nhttp = NULL;
    }
}

// Sends the record, for the train the player's saved trainers are of
static void WifiBSubwayUpload_Send(WifiBSubwayUpload *upload, WifiBSubwayError *error) {
    u32 rank = BSubwayWifiData_GetPlayerRank(upload->wifiData);
    u32 number = BSubwayWifiData_GetPlayerRoom(upload->wifiData);
    u32 rounds = BSubwayScoreData_GetWifiScoreRounds(upload->score);

    DpwBt_Upload((u8)rank, (u8)number, (u8)rounds, &upload->player, upload->sign, sizeof(upload->sign));
    WifiBSubwayError_StartDpw(error);
}

static BOOL WifiBSubwayUpload_WaitSend(WifiBSubwayUpload *upload, WifiBSubwayError *error) {
    s32 result;

    if (WifiBSubwayError_WaitDpw(error, &result) && !WifiBSubwayError_Check(error)) {
        return TRUE;
    }
    return FALSE;
}

static void WifiBSubwayError_Init(WifiBSubwayError *error) {
    MI_CpuFill8(error, 0, sizeof(WifiBSubwayError));
}

// Starts the wait for a request of the server library
static void WifiBSubwayError_StartDpw(WifiBSubwayError *error) {
    error->timeout = FALSE;
    error->timer = 0;
}

// Returns whether the request ended, giving its result if it went well; one that takes too long is canceled
static BOOL WifiBSubwayError_WaitDpw(WifiBSubwayError *error, s32 *result) {
    BOOL done = FALSE;

    if (!DpwBt_IsFinished()) {
        error->timer++;
        if (error->timer == REQUEST_TIMEOUT) {
            DpwBt_Cancel();
            error->timeout = TRUE;
        }
    } else {
        s32 dpwResult = DpwBt_GetResult();

        done = TRUE;
        switch (dpwResult) {
        case -7:
        case -6:
        case DPW_BT_RESULT_CANCELED:
        case DPW_BT_RESULT_INVALID_NUMBER:
        case -2:
        case DPW_BT_RESULT_CROWDED:
            error->dpwResult = dpwResult;
            break;
        case DPW_BT_RESULT_ERROR:
            GFL_NetErrorShow(TRUE);
            break;
        default:
            if (dpwResult >= 0) {
                *result = dpwResult;
            } else {
                GFL_NetErrorShow(TRUE);
            }
            break;
        }
    }
    return done;
}

static BOOL WifiBSubwayError_Check(const WifiBSubwayError *error) {
    if (error->dpwResult < 0) {
        return TRUE;
    }
    if (error->serverState != 0) {
        return TRUE;
    }
    if (error->checkError != CHECK_ERROR_NONE) {
        return TRUE;
    }
    if (error->timeout) {
        return TRUE;
    }
    return FALSE;
}

// The message of the error
static u32 WifiBSubwayError_GetMessage(const WifiBSubwayError *error) {
    u32 message = 0;

    if (error->dpwResult < 0) {
        switch (error->dpwResult) {
        case -2:
            message = WifiBattleSubway_Text_UnableConnectWiFi;
            break;
        case -6:
            message = WifiBattleSubway_Text_UnableConnectWiFi_2;
            break;
        case DPW_BT_RESULT_CROWDED:
            message = WifiBattleSubway_Text_WiFiTrainVery_2;
            break;
        case -7:
            message = WifiBattleSubway_Text_WereDisconnectedFromWi_2;
            break;
        case DPW_BT_RESULT_CANCELED:
            message = WifiBattleSubway_Text_WereDisconnectedFromWi;
            break;
        case DPW_BT_RESULT_INVALID_NUMBER:
            message = WifiBattleSubway_Text_NumberCannotSpecifiedWi;
            break;
        default:
            message = WifiBattleSubway_Text_CommunicationErrorErrorCode;
            break;
        }
    } else if (error->serverState != 0) {
        switch (error->serverState) {
        case DPW_BT_SERVER_STATE_MAINTENANCE:
            message = WifiBattleSubway_Text_WiFiTrainCurrently;
            break;
        case DPW_BT_SERVER_STATE_CROWDED:
            message = WifiBattleSubway_Text_WiFiTrainVery;
            break;
        }
    } else if (error->checkError != CHECK_ERROR_NONE) {
        switch (error->checkError) {
        case CHECK_ERROR_POKEMON:
            message = WifiBattleSubway_Text_ThereAppearsProblemPokemon;
            break;
        case CHECK_ERROR_STATUS:
            message = WifiBattleSubway_Text_ThereAppearsProblemPokemon;
            break;
        }
    } else if (error->timeout) {
        message = WifiBattleSubway_Text_UnableConnectWiFi;
    }
    return message;
}

// Records the Wi-Fi error of a failed check, for the error screen; returns whether there was one
static BOOL WifiBSubwayError_ShowHttpError(const WifiBSubwayError *error) {
    if (error->checkError == CHECK_ERROR_HTTP) {
        u32 message;

        switch (error->httpStatus) {
        case HTTP_STATUS_OK:
        case HTTP_STATUS_BAD_REQUEST:
            message = 0x41;
            break;
        case HTTP_STATUS_UNAUTHORIZED:
            message = 0x42;
            break;
        case HTTP_STATUS_REQUEST_TIMEOUT:
            message = 0x44;
            break;
        default:
            message = 0x43;
            break;
        }
        GFL_NetErrorRecordWifi(message);
        return TRUE;
    }
    return FALSE;
}

static void WifiBSubwayError_SetCheckError(WifiBSubwayError *error, u32 checkError) {
    error->checkError = checkError;
}

static void WifiBSubwayError_SetHttpError(WifiBSubwayError *error, s32 status) {
    error->checkError = CHECK_ERROR_HTTP;
    error->httpStatus = status;
}

// Starts the wait for the check's request
static void WifiBSubwayError_StartHttp(WifiBSubwayError *error) {
    error->timeout = FALSE;
    error->timer = 0;
}

static void WifiBSubwayError_CountHttp(WifiBSubwayError *error) {
    error->timer++;
    if (error->timer == REQUEST_TIMEOUT) {
        error->timeout = TRUE;
    }
}

// Opens the code input screen for a train's number
static void WifiBSubway_CallRoomInput(WifiBSubwayWork *work, HeapID heapId) {
    sWifiBSubwayRoomBlocks[0] = WifiBSubwayRoom_GetCountDigits(&work->room);
    work->codeInput = CodeInputParam_Create(heapId, CODE_INPUT_MODE_TRAIN, WifiBSubwayRoom_GetCount(&work->room), 3,
                                            sWifiBSubwayRoomBlocks);
    GSYS_QueueProc(work->param->gsys, OVERLAY_CODE_INPUT, &CODE_INPUT_PROC_FUNCTIONS, work->codeInput);
}

// Opens the code input screen for a rank
static void WifiBSubway_CallRankInput(WifiBSubwayWork *work, HeapID heapId) {
    work->codeInput = CodeInputParam_Create(heapId, CODE_INPUT_MODE_RANK, RANK_MAX, 2, sWifiBSubwayRankBlocks);
    GSYS_QueueProc(work->param->gsys, OVERLAY_CODE_INPUT, &CODE_INPUT_PROC_FUNCTIONS, work->codeInput);
}

static void WifiBSubway_FreeCodeInput(WifiBSubwayWork *work) {
    if (work->codeInput != NULL) {
        CodeInputParam_Free(work->codeInput);
        work->codeInput = NULL;
    }
}

// The number typed, from ASCII or full-width digits
static u32 WifiBSubway_GetCodeInputNumber(WifiBSubwayWork *work) {
    u16 terminator = GFL_StringBufGetTerminator();
    const u16 *chars = GFL_StringBufGetStringPtr(work->codeInput->str);
    u32 number = 0;
    u16 i;

    for (i = 0; chars[i] != terminator; i++) {
        u16 digit = chars[i] - L'0';

        if (digit >= 10) {
            digit = chars[i] - 0xff10;
        }
        number *= 10;
        number += digit;
    }
    return number;
}

static void WifiBSubway_CallLogin(WifiBSubwayWork *work) {
    work->login.gameData = work->gameData;
    work->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    work->login.keepBgm = TRUE;
    work->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    work->login.serviceId = WIFILOGIN_SERVICE_BATTLE_SUBWAY;
    work->login.buffer = work->loginBuffer;
    GSYS_QueueProc(work->param->gsys, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &work->login);
}

static void WifiBSubway_FreeLogin(WifiBSubwayWork *work) {
}

static u32 WifiBSubway_GetLoginResult(const WifiBSubwayWork *work) {
    return work->login.result;
}

static void WifiBSubway_CallLogout(WifiBSubwayWork *work) {
    work->logout.gameData = work->gameData;
    work->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    work->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    work->logout.keepBgm = TRUE;
    GSYS_QueueProc(work->param->gsys, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &work->logout);
}

static void WifiBSubway_FreeLogout(WifiBSubwayWork *work) {
}

// Runs the mode's step, and returns a MODE_RESULT_*
static u32 WifiBSubway_RunMode(WifiBSubwayWork *work, HeapID heapId) {
    WifiBSubwayModeFunction funcs[] = {
        WifiBSubway_UploadMain,
        WifiBSubway_DownloadTrainMain,
        WifiBSubway_DownloadLeadersMain,
    };

    return funcs[work->param->mode](work, heapId);
}

// Sends the record: the team's Pokémon are checked, a second time if one failed, and the record sent and marked sent
static u32 WifiBSubway_UploadMain(WifiBSubwayWork *work, HeapID heapId) {
    switch (work->seq) {
    case UPLOAD_PRINT_SENDING:
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_SendingRecordDataDont);
        work->seq++;
        break;
    case UPLOAD_CHECK_TEAM:
        WifiBSubwayUpload_CheckPokemon(&work->upload, &work->error, work->loginBuffer, heapId);
        work->seq++;
        break;
    case UPLOAD_WAIT_CHECK_TEAM: {
        u32 result = WifiBSubwayUpload_WaitCheckPokemon(&work->upload, &work->error, FALSE);

        if (result == CHECK_RESULT_OK) {
            work->seq = UPLOAD_SEND_RECORD;
        } else if (result == CHECK_RESULT_NG) {
            work->seq = UPLOAD_RECHECK_TEAM;
        }
        break;
    }
    case UPLOAD_RECHECK_TEAM:
        WifiBSubwayUpload_CheckPokemon(&work->upload, &work->error, work->loginBuffer, heapId);
        work->seq++;
        break;
    case UPLOAD_WAIT_RECHECK_TEAM:
        if (WifiBSubwayUpload_WaitCheckPokemon(&work->upload, &work->error, TRUE) == CHECK_RESULT_OK) {
            work->seq = UPLOAD_SEND_RECORD;
        }
        break;
    case UPLOAD_SEND_RECORD:
        WifiBSubwayUpload_Send(&work->upload, &work->error);
        work->seq++;
        break;
    case UPLOAD_WAIT_SEND_RECORD:
        if (WifiBSubwayUpload_WaitSend(&work->upload, &work->error) && WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case UPLOAD_SAVE_SENT_RECORD:
        BSubwayScoreData_SetFlag(work->score, 1, BATTLE_SUBWAY_FLAG_RESET);
        WifiBSubway_StartSave(work);
        work->seq++;
        break;
    case UPLOAD_WAIT_SAVE:
        if (WifiBSubway_WaitSave(work)) {
            WifiBSubwayView_StopWaitIcon(&work->view);
            WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_DataHasBeenSent);
            work->seq++;
        }
        break;
    case UPLOAD_WAIT_SENT_MESSAGE:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case UPLOAD_END:
        return MODE_RESULT_END;
    }
    return MODE_RESULT_CONTINUE;
}

// Downloads a train of the player's rank: the player types its number, and a train already taken today is refused
static u32 WifiBSubway_DownloadTrainMain(WifiBSubwayWork *work, HeapID heapId) {
    RTCTime time;
    RTCDate date;

    switch (work->seq) {
    case TRAIN_REQUEST_COUNT:
        WifiBSubwayRoom_RequestCount(&work->room, &work->error, BSubwayScoreData_GetWifiRank(work->score));
        work->seq++;
        break;
    case TRAIN_WAIT_COUNT:
        if (WifiBSubwayRoom_WaitCount(&work->room, &work->error)) {
            work->seq++;
        }
        break;
    case TRAIN_PRINT_ROOM_PROMPT:
        WifiBSubwayView_StopWaitIcon(&work->view);
        WifiBSubwayView_SetNumber(&work->view, 0, WifiBSubwayRoom_GetCount(&work->room),
                                  WifiBSubwayRoom_GetCountDigits(&work->room));
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_EnterTrainNumber01);
        work->seq++;
        break;
    case TRAIN_WAIT_ROOM_PROMPT:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case TRAIN_FADE_OUT:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        work->seq++;
        break;
    case TRAIN_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            WifiBSubwayView_Free(&work->view);
            work->seq++;
        }
        break;
    case TRAIN_CALL_ROOM_INPUT:
        WifiBSubway_CallRoomInput(work, heapId);
        work->seq++;
        break;
    case TRAIN_RESTORE_VIEW:
        work->inputNumber = WifiBSubway_GetCodeInputNumber(work);
        WifiBSubway_FreeCodeInput(work);
        WifiBSubwayView_Init(&work->view, heapId);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
        work->seq++;
        break;
    case TRAIN_CHECK_ROOM_INPUT:
        if (!GFL_FadeIsRunning()) {
            u32 rank = WifiBSubwayRoom_GetRank(&work->room);
            u32 number = work->inputNumber;
            u32 count = WifiBSubwayRoom_GetCount(&work->room);

            DWC_GetDateTime(&date, &time);
            if (number < 1 || number > count) {
                work->seq = TRAIN_PRINT_CANCEL_PROMPT;
            } else if (BSubwayWifiData_GetRoomFlag(work->wifiData, rank, number, &date)) {
                work->seq = TRAIN_PRINT_ALREADY_TAKEN;
            } else {
                WifiBSubwayRoom_Download(&work->room, &work->error, work->inputNumber);
                WifiBSubwayView_SetNumber(&work->view, 0, WifiBSubwayRoom_GetNumber(&work->room),
                                          WifiBSubwayRoom_GetCountDigits(&work->room));
                WifiBSubwayView_SetNumber(&work->view, 1, WifiBSubwayRoom_GetRank(&work->room), 2);
                WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_ReceivingDataRankTrain);
                WifiBSubwayView_StartWaitIcon(&work->view);
                work->seq++;
            }
        }
        break;
    case TRAIN_WAIT_DOWNLOAD:
        if (WifiBSubwayRoom_WaitDownload(&work->room, &work->error) && WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case TRAIN_SAVE_TRAIN:
        WifiBSubwayRoom_FixData(&work->room);
        WifiBSubwayRoom_SavePlayers(&work->room, work->wifiData);
        WifiBSubwayRoom_SaveLeaders(&work->room, work->wifiData);
        WifiBSubway_StartSave(work);
        work->seq++;
        break;
    case TRAIN_WAIT_SAVE:
        if (WifiBSubway_WaitSave(work)) {
            WifiBSubwayView_StopWaitIcon(&work->view);
            WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_DataHasBeenReceived);
            work->seq++;
        }
        break;
    case TRAIN_WAIT_RECEIVED_MESSAGE:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case TRAIN_END:
        return MODE_RESULT_END;
    case TRAIN_PRINT_ALREADY_TAKEN:
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_MayNotChallengeTrain);
        work->seq++;
        break;
    case TRAIN_WAIT_ALREADY_TAKEN:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq = TRAIN_PRINT_ROOM_PROMPT;
        }
        break;
    case TRAIN_PRINT_CANCEL_PROMPT:
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_CancelChallenge);
        work->seq++;
        break;
    case TRAIN_WAIT_CANCEL_PROMPT:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case TRAIN_START_CANCEL_MENU:
        WifiBSubwayView_StartYesNumber(&work->view);
        work->seq++;
        break;
    case TRAIN_WAIT_CANCEL_MENU: {
        u32 result = WifiBSubwayView_UpdateYesNumber(&work->view);

        if (result == CONFIRM_DIALOG_RESULT_YES) {
            return MODE_RESULT_CANCEL;
        } else if (result == BMPMENU_CANCEL) {
            work->seq = TRAIN_PRINT_ROOM_PROMPT;
        }
        break;
    }
    }
    return MODE_RESULT_CONTINUE;
}

// Downloads the leaders of a train: the player types its rank and its number
static u32 WifiBSubway_DownloadLeadersMain(WifiBSubwayWork *work, HeapID heapId) {
    switch (work->seq) {
    case LEADERS_PRINT_RANK_PROMPT:
        WifiBSubwayView_StopWaitIcon(&work->view);
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_EnterRankTrain01);
        work->seq++;
        break;
    case LEADERS_WAIT_RANK_PROMPT:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case LEADERS_FADE_OUT_RANK:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        work->seq++;
        break;
    case LEADERS_WAIT_FADE_OUT_RANK:
        if (!GFL_FadeIsRunning()) {
            WifiBSubwayView_Free(&work->view);
            work->seq++;
        }
        break;
    case LEADERS_CALL_RANK_INPUT:
        WifiBSubway_CallRankInput(work, heapId);
        work->seq++;
        break;
    case LEADERS_RESTORE_RANK_VIEW:
        work->inputNumber = WifiBSubway_GetCodeInputNumber(work);
        WifiBSubway_FreeCodeInput(work);
        WifiBSubwayView_Init(&work->view, heapId);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
        work->seq++;
        break;
    case LEADERS_CHECK_RANK_INPUT:
        if (!GFL_FadeIsRunning()) {
            if (work->inputNumber >= 1 && work->inputNumber <= RANK_MAX) {
                WifiBSubwayRoom_RequestCount(&work->room, &work->error, work->inputNumber);
                WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_CommunicatingPleaseStandBy);
                WifiBSubwayView_StartWaitIcon(&work->view);
                work->seq++;
            } else {
                work->seq = LEADERS_PRINT_CANCEL_PROMPT;
            }
        }
        break;
    case LEADERS_WAIT_COUNT:
        if (WifiBSubwayRoom_WaitCount(&work->room, &work->error)) {
            WifiBSubwayView_StopWaitIcon(&work->view);
            WifiBSubwayView_SetNumber(&work->view, 0, WifiBSubwayRoom_GetCount(&work->room),
                                      WifiBSubwayRoom_GetCountDigits(&work->room));
            WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_EnterTrainNumber01_2);
            work->seq++;
        }
        break;
    case LEADERS_WAIT_ROOM_PROMPT:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case LEADERS_FADE_OUT_ROOM:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        work->seq++;
        break;
    case LEADERS_WAIT_FADE_OUT_ROOM:
        if (!GFL_FadeIsRunning()) {
            WifiBSubwayView_Free(&work->view);
            work->seq++;
        }
        break;
    case LEADERS_CALL_ROOM_INPUT:
        WifiBSubway_CallRoomInput(work, heapId);
        work->seq++;
        break;
    case LEADERS_RESTORE_ROOM_VIEW:
        work->inputNumber = WifiBSubway_GetCodeInputNumber(work);
        WifiBSubway_FreeCodeInput(work);
        WifiBSubwayView_Init(&work->view, heapId);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
        work->seq++;
        break;
    case LEADERS_CHECK_ROOM_INPUT:
        if (!GFL_FadeIsRunning()) {
            u32 count = WifiBSubwayRoom_GetCount(&work->room);

            if (work->inputNumber < 1 || work->inputNumber > count) {
                work->seq = LEADERS_PRINT_CANCEL_PROMPT;
            } else {
                WifiBSubwayRoom_Download(&work->room, &work->error, work->inputNumber);
                WifiBSubwayView_SetNumber(&work->view, 0, WifiBSubwayRoom_GetNumber(&work->room),
                                          WifiBSubwayRoom_GetCountDigits(&work->room));
                WifiBSubwayView_SetNumber(&work->view, 1, WifiBSubwayRoom_GetRank(&work->room), 2);
                WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_ReceivingDataRankTrain);
                WifiBSubwayView_StartWaitIcon(&work->view);
                work->seq++;
            }
        }
        break;
    case LEADERS_WAIT_DOWNLOAD:
        if (WifiBSubwayRoom_WaitDownload(&work->room, &work->error) && WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case LEADERS_SAVE_LEADERS:
        WifiBSubwayRoom_FixData(&work->room);
        WifiBSubwayRoom_SaveLeaders(&work->room, work->wifiData);
        WifiBSubway_StartSave(work);
        work->seq++;
        break;
    case LEADERS_WAIT_SAVE:
        if (WifiBSubway_WaitSave(work)) {
            WifiBSubwayView_StopWaitIcon(&work->view);
            WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_DataHasBeenReceived);
            work->seq++;
        }
        break;
    case LEADERS_WAIT_RECEIVED_MESSAGE:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case LEADERS_END:
        return MODE_RESULT_END;
    case LEADERS_PRINT_CANCEL_PROMPT:
        WifiBSubwayView_Print(&work->view, WifiBattleSubway_Text_WouldLikeCancelData);
        work->seq++;
        break;
    case LEADERS_WAIT_CANCEL_PROMPT:
        if (WifiBSubwayView_WaitPrint(&work->view)) {
            work->seq++;
        }
        break;
    case LEADERS_START_CANCEL_MENU:
        WifiBSubwayView_StartYesNumber(&work->view);
        work->seq++;
        break;
    case LEADERS_WAIT_CANCEL_MENU: {
        u32 result = WifiBSubwayView_UpdateYesNumber(&work->view);

        if (result == CONFIRM_DIALOG_RESULT_YES) {
            return MODE_RESULT_CANCEL;
        } else if (result == BMPMENU_CANCEL) {
            WifiBSubwayRoom_Init(&work->room);
            work->seq = LEADERS_PRINT_RANK_PROMPT;
        }
        break;
    }
    }
    return MODE_RESULT_CONTINUE;
}

// Starts the server library and asks for the server's state
static void WifiBSubway_Connect(WifiBSubwayWork *work) {
    DWCUserData *userData = WifiList_GetMyUserData(work->wifiList);
    s32 profileId;

    PlayerInfo_InitProfileId(work->playerInfo, WifiList_GetMyGSID(work->wifiList));
    profileId = PlayerInfo_GetProfileId(work->playerInfo);
    DpwBt_Init(profileId, DWC_CreateFriendKey(userData), GAMESTATS_SERVER_LIVE);
    DpwBt_GetServerState();
    WifiBSubwayError_StartDpw(&work->error);
    work->dpwActive = TRUE;
}

static BOOL WifiBSubway_WaitConnect(WifiBSubwayWork *work) {
    s32 result;

    return WifiBSubwayError_WaitDpw(&work->error, &result);
}

// Cancels the request that runs, if any
static void WifiBSubway_Disconnect(WifiBSubwayWork *work) {
    if (!DpwBt_IsFinished()) {
        DpwBt_Cancel();
        WifiBSubwayError_StartDpw(&work->error);
    }
}

static BOOL WifiBSubway_WaitDisconnect(WifiBSubwayWork *work) {
    s32 result;

    if (!work->dpwActive) {
        return TRUE;
    }
    if (WifiBSubwayError_WaitDpw(&work->error, &result)) {
        DpwBt_End();
        work->dpwActive = FALSE;
        return TRUE;
    }
    return FALSE;
}

// Prints the message of the screen's own error and returns TRUE; an error of the Wi-Fi library or the network is left
// to the error screen
static BOOL WifiBSubway_PrintError(WifiBSubwayWork *work) {
    if (DWCRapCommon_CheckError(TRUE, FALSE)) {
        return FALSE;
    }
    if (GFL_NetErrorCheck()) {
        NetState_GetErrorInfo();
        return FALSE;
    }
    if (WifiBSubwayError_Check(&work->error)) {
        u32 message;

        if (WifiBSubwayError_ShowHttpError(&work->error)) {
            return FALSE;
        }
        message = WifiBSubwayError_GetMessage(&work->error);
        WifiBSubwayView_StopWaitIcon(&work->view);
        WifiBSubwayView_Print(&work->view, message);
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiBSubway_WaitError(WifiBSubwayWork *work) {
    return WifiBSubwayView_WaitPrint(&work->view);
}

static void WifiBSubwayView_Init(WifiBSubwayView *view, HeapID heapId) {
    view->graphic = WifiBSubwayGraphic_Create(1, heapId);
    view->heapId = heapId;
    WifiBSubwayView_LoadGraphics(view, heapId);
    view->window = BmpWindow_CreateDynamic(MESSAGE_BG, 1, 19, 30, 4, 12, TRUE);
    BmpWindow_DrawFrame(view->window, 1, view->messageFrameChars, FRAME_PALETTE);
    GFL_BitmapFill(BmpWindow_GetBitmap(view->window), 15);
    BmpWindow_FlushMap(view->window);
    BmpWindow_FlushChar(view->window);
    GFL_BGSystemQueueScriptLoad(MESSAGE_BG);
    view->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_BATTLE_SUBWAY, heapId);
    view->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    view->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    view->message = GFL_StringBufCreate(0x80, heapId);
    view->expanded = GFL_StringBufCreate(0x80, heapId);
    view->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 0);
    view->initialized = TRUE;
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_NetSetIconScreen(TRUE, heapId);
}

static void WifiBSubwayView_Free(WifiBSubwayView *view) {
    if (view->initialized) {
        if (view->stream != NULL) {
            PrintStream_Delete(view->stream);
        }
        GFL_TCBExManagerFree(view->tcbManager);
        GFL_MessageDataFree(view->messageData);
        GFL_WordSetSystemFree(view->wordSet);
        GFL_FontFree(view->font);
        GFL_StringBufFree(view->message);
        GFL_StringBufFree(view->expanded);
        WifiBSubwayView_FreeGraphics(view);
        WifiBSubwayView_StopWaitIcon(view);
        if (view->yesNumber != NULL) {
            ConfirmDialog_Free(view->yesNumber);
            view->yesNumber = NULL;
        }
        BmpWindow_Free(view->window);
        WifiBSubwayGraphic_Free(view->graphic);
        GFL_TextRndResetColorIndexLUT();
        MI_CpuFill8(view, 0, sizeof(WifiBSubwayView));
    }
}

static void WifiBSubwayView_Update(WifiBSubwayView *view) {
    if (view->initialized) {
        GFL_TCBExManagerUpdate(view->tcbManager);
    }
}

// Loads the palettes the cycle blends between, makes the blends and starts the cycle
static inline void WifiBSubwayView_InitCycle(WifiBSubwayView *view, ArcTool *arc, u32 heapId) {
    int i;
    int count = 0;
    NNSG2dPaletteData *palette;
    void *file;

    MI_CpuFill8(&view->cycle, 0, sizeof(view->cycle));
    file = GFL_G2DIOReadNCLRArc(arc, 2, &palette, heapId);
    MI_CpuCopy8(palette->pRawData, view->cycle.palettes, sizeof(view->cycle.palettes));
    MI_CpuCopy8(palette->pRawData, view->cycle.blended, sizeof(view->cycle.palettes));
    GFL_HeapFree(file);

    // Colors 4 to 10 of each palette, blended into the next in 4 steps
    for (i = 0; i < PALETTE_COUNT; i++) {
        int next = i + 1;
        fx32 fraction;
        BOOL done;

        if (next >= PALETTE_COUNT) {
            next -= PALETTE_COUNT;
        }
        fraction = 0;
        done = FALSE;
        while (TRUE) {
            int j;

            for (j = 4; j < 11; j++) {
                BlendColors(&view->cycle.palettes[i][j], &view->cycle.blended[count][j], 1, fraction >> 8,
                            view->cycle.palettes[next][j]);
            }
            count++;
            if (done == TRUE) {
                break;
            }
            fraction += FX32_ONE * 6 / 16;
            if (fraction >= FX32_ONE) {
                fraction = FX32_ONE;
                done = TRUE;
            }
        }
    }
    DC_FlushRange(view->cycle.blended, sizeof(view->cycle.blended));
    view->cycle.active = TRUE;
    view->cycle.task = GFL_VBlankTCBAdd(WifiBSubwayView_CyclePalette, &view->cycle, 20);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, GX_BLEND_PLANEMASK_BG3, 8, 16);
    view->cycle.scrollBg = 0;
}

// Loads the Wi-Fi login screen's BGs and the frames of the message window and the yes/no menu
static void WifiBSubwayView_LoadGraphics(WifiBSubwayView *view, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PDWACC, heapId);
    u32 chars;

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 6, 4, 0, (u16)chars, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_MAIN_BG, 0, 0, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 0, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 5, 0, 0, (u16)chars, 0, FALSE, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 3, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 7, 3, 0, (u16)chars, 0, FALSE, heapId);
    WifiBSubwayView_InitCycle(view, arc, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemAllocChar(MESSAGE_BG, BGSYS_TILE_SIZE_16, FALSE);
    GFL_BGSystemAllocChar(YES_NO_BG, BGSYS_TILE_SIZE_16, FALSE);
    view->messageFrameChars = LoadCursorImageEndOfHeap(MESSAGE_BG, FRAME_PALETTE, 0, heapId);
    view->yesNoFrameChars = LoadCursorImageEndOfHeap(YES_NO_BG, FRAME_PALETTE, 0, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 12 * 0x20, 0x20, heapId);
}

static void WifiBSubwayView_CyclePalette(TCB *task, void *data) {
    WifiBSubwayPaletteCycle *cycle = data;

    if (cycle->active) {
        cycle->skip ^= 1;
        if (!(cycle->skip & 1)) {
            GX_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            GXS_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            cycle->frame++;
            if (cycle->frame >= PALETTE_COUNT * BLEND_STEPS) {
                cycle->frame = 0;
            }
            GFL_BGSystemMoveBG(cycle->scrollBg, BG_MOVE_LEFT, 7);
        }
    }
}

static void WifiBSubwayView_FreeGraphics(WifiBSubwayView *view) {
    GFL_BGSystemFreeCharMemory(MESSAGE_BG, CHAR_POSITION(view->messageFrameChars), CHAR_SIZE(view->messageFrameChars));
    GFL_BGSystemFreeCharMemory(YES_NO_BG, CHAR_POSITION(view->yesNoFrameChars), CHAR_SIZE(view->yesNoFrameChars));
    if (view->cycle.task != NULL) {
        GFL_TCBRemove(view->cycle.task);
        view->cycle.task = NULL;
        view->cycle.active = FALSE;
    }
    G2_BlendNone();
}

// Prints a message into the window, with the numbers that were set
static void WifiBSubwayView_Print(WifiBSubwayView *view, u32 message) {
    if (view->stream != NULL) {
        PrintStream_Delete(view->stream);
        view->stream = NULL;
    }
    GFL_MessageDataLoadStringBuffer(view->messageData, message, view->message);
    GFL_WordSetFormatStringBuffer(view->wordSet, view->expanded, view->message);
    GFL_BitmapFill(BmpWindow_GetBitmap(view->window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    view->stream = PrintStream_Create(view->window, 0, 0, view->expanded, view->font, TextSpeed_GetCurrentWait(),
                                      view->tcbManager, 2, view->heapId, 15);
    BmpWindow_DrawFrame(view->window, 1, view->messageFrameChars, FRAME_PALETTE);
    BmpWindow_FlushChar(view->window);
}

// Returns whether the message is printed, going on at the A Button or a touch where it waits
static BOOL WifiBSubwayView_WaitPrint(WifiBSubwayView *view) {
    u32 state;

    if (view->stream == NULL) {
        return TRUE;
    }
    state = PrintStream_GetState(view->stream);
    if (state == PRINT_STREAM_DONE) {
        PrintStream_Delete(view->stream);
        view->stream = NULL;
        return TRUE;
    }
    if (state == PRINT_STREAM_PAUSED) {
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A || GFL_HIDIsTouchPressed()) {
            PrintStream_Continue(view->stream);
        }
    }
    return FALSE;
}

static void WifiBSubwayView_SetNumber(WifiBSubwayView *view, u32 index, u32 number, u32 digits) {
    WordSetNumber(view->wordSet, index, number, digits, 2, TRUE);
}

static void WifiBSubwayView_StartYesNumber(WifiBSubwayView *view) {
    sWifiBSubwayYesNoSetup.frameChar = view->yesNoFrameChars;
    view->yesNumber =
        ShopUI_CreateConfirmDialog(&sWifiBSubwayYesNoSetup, view->yesNoFrameChars, FRAME_PALETTE, 0, view->heapId);
}

// Returns 0 for yes, BMPMENU_CANCEL for no, also when there is no menu, and BMPMENU_NULL until the player answers
static u32 WifiBSubwayView_UpdateYesNumber(WifiBSubwayView *view) {
    u32 result = BMPMENU_CANCEL;

    if (view->yesNumber != NULL) {
        result = ConfirmDialog_Update(view->yesNumber);
        if (result != BMPMENU_NULL) {
            view->yesNumber = NULL;
        }
    }
    return result;
}

static void WifiBSubwayView_StartWaitIcon(WifiBSubwayView *view) {
    view->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), view->window, 15, 16, view->heapId);
}

static void WifiBSubwayView_StopWaitIcon(WifiBSubwayView *view) {
    if (view->waitIcon != NULL) {
        WaitIcon_Free(view->waitIcon);
        view->waitIcon = NULL;
    }
}

static void WifiBSubway_StartSave(WifiBSubwayWork *work) {
    GameData_StartSave(work->gameData);
    work->saving = TRUE;
}

static BOOL WifiBSubway_WaitSave(WifiBSubwayWork *work) {
    if (!work->saving) {
        return TRUE;
    }
    if (GameData_UpdateSave(work->gameData) == SAVE_RESULT_OK) {
        work->saving = FALSE;
        return TRUE;
    }
    return FALSE;
}
