// gtsnego_proc.c, in overlay 195: the process of GTS Negotiations. The player picks a trade with anyone, with the
// search's settings, or a rendezvous with someone of the Pal Pad; it searches for a partner with matching keys, and
// the two machines exchange their settings, player info, greeting and Join Avenue person before the trade's process
// takes over. The ROM has no file name for it, so it is named after its process, as pokemontrade_proc.c is (a guess).
// It draws with gtsnego_disp.c and prints with gtsnego_message.c. Our names

#include "types.h"
#include "communication/gts/gts_negotiation_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "dwc/dwc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/game/game_data.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/system_easy_chat.h"
#include "system/ui/ui_wipe.h"
#include "text/system/gts_negotiation.h"
#include "text/system/name_input.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"

// The network commands, and the timings the machines synchronize on
#define GTS_NEGOTIATION_NET_COMMAND_BASE 0x2200
enum {
    GTS_NEGOTIATION_NET_COMMAND_REQUEST = GTS_NEGOTIATION_NET_COMMAND_BASE,
    GTS_NEGOTIATION_NET_COMMAND_PLAYER_INFO,
    GTS_NEGOTIATION_NET_COMMAND_PHRASE,
    GTS_NEGOTIATION_NET_COMMAND_PERSON,
};
#define GTS_NEGOTIATION_TIMING_NUMBER 0x22

// The name that replaces a partner's name with bad words
#ifdef BLACK2
#define GTS_NEGOTIATION_DEFAULT_NAME_MESSAGE NameInput_Text_Kuro
#else
#define GTS_NEGOTIATION_DEFAULT_NAME_MESSAGE NameInput_Text_Shiro
#endif

// The search's kinds
enum {
    GTS_NEGOTIATION_MODE_ANYONE,
    GTS_NEGOTIATION_MODE_RENDEZVOUS,
};

// The level range a rendezvous with anyone of the Pal Pad searches with
#define GTS_NEGOTIATION_LEVEL_RENDEZVOUS 4

// The search's matching keys
enum {
    GTS_NEGOTIATION_KEY_MY_ID,
    GTS_NEGOTIATION_KEY_MODE,
    GTS_NEGOTIATION_KEY_LEVEL,
    GTS_NEGOTIATION_KEY_MY_KIND,
    GTS_NEGOTIATION_KEY_WANT_KIND,
    GTS_NEGOTIATION_KEY_ROM,
    GTS_NEGOTIATION_KEY_DEBUG,
    GTS_NEGOTIATION_KEY_FRIEND_ID,
    GTS_NEGOTIATION_KEY_COUNT,
};

// What DWC_CheckProfanityProcess returns once the server has answered
#define PROFANITY_PROCESS_DONE 2

// The six arrows of the search's settings, left then right of each
enum {
    ARROW_LEVEL_LEFT,
    ARROW_LEVEL_RIGHT,
    ARROW_MY_KIND_LEFT,
    ARROW_MY_KIND_RIGHT,
    ARROW_WANT_KIND_LEFT,
    ARROW_WANT_KIND_RIGHT,
};

// The touch areas of the friend list: its three rows, and the button below
enum {
    FRIEND_RECT_ROW_1,
    FRIEND_RECT_ROW_2,
    FRIEND_RECT_ROW_3,
    FRIEND_RECT_BUTTON,
};

// The items of a yes/no menu
enum {
    MENU_YES,
    MENU_COUNT,
};

typedef struct GtsNegotiationWork GtsNegotiationWork;
typedef void (*GtsNegotiationStateFunction)(GtsNegotiationWork *work);

typedef struct {
    int value;
    u8 keyId;
    u8 padding5; // Never read or written; before the key's name
    char key[6];
} GtsNegotiationMatchKey;

// What the machines show of each other: the greeting and how many trades the player has made
typedef struct {
    EasyChatData phrase;
    u32 tradeCount;
} GtsNegotiationGreeting;

// The partner's name, for the server's check for bad words
typedef struct {
    u16 name[12];
    const u16 *words;
    char result;
    int badCount;
    u16 heapId;
} GtsNegotiationNameCheck;

struct GtsNegotiationWork {
    GtsNegotiationStateFunction state;
    // What a touched button of the lower screen does
    BOOL (*buttonCallback)(int button, GtsNegotiationWork *work);
    u32 padding8; // Never read or written
    HeapID heapId;
    u32 padding10; // Never read or written
    int timer;
    // The person to meet
    u32 friendId;
    u8 padding1C[0x10]; // Never read or written
    GameData *gameData;
    SaveControl *save;
    AppTaskMenuWindow *button;
    AppTaskMenu *menu;
    GtsNegotiationDisplay *disp;
    GtsNegotiationMessage *msg;
    WifiList *wifiList;
    GtsNegotiationParam *param;
    u8 padding4C[0xc]; // Never read or written
    GtsNegotiationMatchKey keys[GTS_NEGOTIATION_KEY_COUNT];
    char query[0x80];
    int mode;
    // The search's settings: 5 kinds of Pokémon each, and 4 level ranges
    int myKind;
    int wantKind;
    int level;
    // The person of the Pal Pad to meet, or -1 for any of them
    int friendIndex;
    u32 myId;
    GtsNegotiationScroll scroll;
    // The GTSNEGO_CURSOR_* of each menu
    int mainCursor;
    int searchCursor;
    int friendCursor;
    GtsNegotiationGreeting send;
    GtsNegotiationGreeting recv;
    u32 padding180; // Never read or written
    // With fewer than two Pokémon there is no trading
    BOOL notEnoughPokemon;
    GtsNegotiationNameCheck nameCheck;
    // The error screen was shown, and the frames since
    BOOL errorShown;
    u32 errorFrames;
    JoinAvenuePerson myPerson;
    JoinAvenuePerson recvPerson;
};

static void GtsNegotiation_SetState(GtsNegotiationWork *work, GtsNegotiationStateFunction state);
static void GtsNegotiation_ChangeState(GtsNegotiationWork *work, GtsNegotiationStateFunction state, int line);
static void GtsNegotiation_OnRecvRequest(int netId, int size, const void *data, void *work, NetHandle *handle);
static void GtsNegotiation_OnRecvPlayerInfo(int netId, int size, const void *data, void *work, NetHandle *handle);
static void GtsNegotiation_OnRecvPhrase(int netId, int size, const void *data, void *work, NetHandle *handle);
static void GtsNegotiation_OnRecvPerson(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *GtsNegotiation_GetPersonBuffer(int netId, void *work, int size);
static BOOL GtsNegotiation_OnMainButton(int button, GtsNegotiationWork *work);
static void GtsNegotiation_AddMyKind(int delta, GtsNegotiationWork *work);
static void GtsNegotiation_AddWantKind(int delta, GtsNegotiationWork *work);
static void GtsNegotiation_AddLevel(int delta, GtsNegotiationWork *work);
static int GtsNegotiation_PressArrow(int arrow, GtsNegotiationWork *work);
static BOOL GtsNegotiation_OnSearchButton(int button, GtsNegotiationWork *work);
static void GtsNegotiation_PressArrowOfCursor(int dir, GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitFadeOut(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitThenFadeOut(GtsNegotiationWork *work);
static void GtsNegotiation_StateShowPhrase(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitPartnerShown(GtsNegotiationWork *work);
static void GtsNegotiation_StateShowPartner(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitPersonSync(GtsNegotiationWork *work);
static void GtsNegotiation_StateSendPerson(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitNameCheck(GtsNegotiationWork *work);
static void GtsNegotiation_StateStartNameCheck(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitInfoSync(GtsNegotiationWork *work);
static void GtsNegotiation_StateStartInfoSync(GtsNegotiationWork *work);
static void GtsNegotiation_StateSendPlayerInfo(GtsNegotiationWork *work);
static void GtsNegotiation_StateSendPhrase(GtsNegotiationWork *work);
static void GtsNegotiation_StateSendRequest(GtsNegotiationWork *work);
static void GtsNegotiation_StateStartExchange(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitConnect(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitMatched(GtsNegotiationWork *work);
static void GtsNegotiation_StateSearching(GtsNegotiationWork *work);
static int GtsNegotiation_EvalMatch(int index, void *work);
static void GtsNegotiation_StateStartSearch(GtsNegotiationWork *work);
static void GtsNegotiation_OnButton(u32 button, u32 event, void *work);
static void GtsNegotiation_StateWaitSearchPressed(GtsNegotiationWork *work);
static void GtsNegotiation_StateSearchMenu(GtsNegotiationWork *work);
static void GtsNegotiation_StateOpenSearchMenu(GtsNegotiationWork *work);
static PlayerInfo *GtsNegotiation_GetFriendClamped(GameData *gameData, int index);
static void GtsNegotiation_StateReturnToMainMenu(GtsNegotiationWork *work);
static void GtsNegotiation_StateResetScreens(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitCancelPressed(GtsNegotiationWork *work);
static void GtsNegotiation_OnCancelButton(u32 button, u32 event, void *work);
static void GtsNegotiation_StateRecreateFriendButton(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitFriendConfirm(GtsNegotiationWork *work);
static void GtsNegotiation_StateOpenFriendConfirm(GtsNegotiationWork *work);
static void GtsNegotiation_StatePrintFriendChosen(GtsNegotiationWork *work);
static void GtsNegotiation_StateLeaveFriendList(GtsNegotiationWork *work);
static int GtsNegotiation_FriendListUp(GtsNegotiationWork *work);
static int GtsNegotiation_FriendListDown(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitAnyFriendPressed(GtsNegotiationWork *work);
static void GtsNegotiation_FreeButton(GtsNegotiationWork *work);
static void GtsNegotiation_StateFriendList(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitNoFriends(GtsNegotiationWork *work);
static void GtsNegotiation_StateOpenFriendList(GtsNegotiationWork *work);
static void GtsNegotiation_StateOpenMainMenu(GtsNegotiationWork *work);
static int GtsNegotiation_PressCursor(GtsNegotiationWork *work, int cursor);
static int GtsNegotiation_GetPressedCursor(GtsNegotiationWork *work, int cursor);
static void GtsNegotiation_StateWaitMainPressed(GtsNegotiationWork *work);
static void GtsNegotiation_StateWaitExitConfirm(GtsNegotiationWork *work);
static void GtsNegotiation_StateOpenExitConfirm(GtsNegotiationWork *work);
static void GtsNegotiation_StateMainMenu(GtsNegotiationWork *work);
static void GtsNegotiation_HandleDisconnect(GtsNegotiationWork *work);
static BOOL GtsNegotiationProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GtsNegotiationProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GtsNegotiationProc_Exit(GameProc *proc, u32 *state, void *param, void *work);

// The names of the matching keys, two letters each
static char sGtsNegotiationKeyNames[GTS_NEGOTIATION_KEY_COUNT][2] = {
    { 'p', '1' }, { 't', 'y' }, { 'l', 'v' }, { 'm', 'y' }, { 'f', 'r' }, { 'r', 'm' }, { 'd', 'b' }, { 'p', '2' },
};

// The search button
static const TouchRect sGtsNegotiationSearchRect[] = {
    { 160, 192, 80, 176 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The scroll bar of the list of people
static const TouchRect sGtsNegotiationScrollBarRect[] = {
    { 26, 158, 236, 0 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The rows of the list of people, and the button under them
// clang-format off
static const TouchRect sGtsNegotiationFriendRects[] = {
    { 24, 72, 0, 236 },
    { 72, 120, 0, 236 },
    { 120, 168, 0, 236 },
    { 168, 192, 64, 192 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// clang-format on

static const NetCommand sGtsNegotiationCommands[] = {
    { GtsNegotiation_OnRecvRequest, NULL },
    { GtsNegotiation_OnRecvPlayerInfo, NULL },
    { GtsNegotiation_OnRecvPhrase, NULL },
    { GtsNegotiation_OnRecvPerson, GtsNegotiation_GetPersonBuffer },
};

static void GtsNegotiation_SetState(GtsNegotiationWork *work, GtsNegotiationStateFunction state) {
    work->state = state;
}

// Every state change gives the line it is on
static void GtsNegotiation_ChangeState(GtsNegotiationWork *work, GtsNegotiationStateFunction state, int line) {
    GtsNegotiation_SetState(work, state);
}

// The partner's settings
static void GtsNegotiation_OnRecvRequest(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    GtsNegotiationWork *work = arg;
    GtsNegotiationParam *param = work->param;

    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        return;
    }
    MI_CpuCopy8(data, &param->requests[1], sizeof(GtsNegotiationRequest));
}

static void GtsNegotiation_OnRecvPlayerInfo(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    GtsNegotiationWork *work = arg;
    GtsNegotiationParam *param = work->param;

    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        return;
    }
    MI_CpuCopy8(data, param->playerInfo2, PlayerInfo_GetSize());
}

static void GtsNegotiation_OnRecvPhrase(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    GtsNegotiationWork *work = arg;

    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        return;
    }
    MI_CpuCopy8(data, &work->recv, sizeof(GtsNegotiationGreeting));
}

// The partner's Join Avenue person, who becomes a visitor of the avenue
static void GtsNegotiation_OnRecvPerson(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    GtsNegotiationWork *work = arg;
    GtsNegotiationParam *param = work->param;
    JoinAvenuePerson *person = (JoinAvenuePerson *)data;
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(param->gameData));

    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        return;
    }
    JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_ARRIVAL_METHOD, JOIN_AVENUE_ARRIVAL_GTS_NEGOTIATIONS);
    JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_NAME, (u32)GetPlayerName(param->playerInfo2));
    JoinAvenue_Add(joinAvenue, param->gameData, person, 1);
}

static void *GtsNegotiation_GetPersonBuffer(int netId, void *data, int size) {
    GtsNegotiationWork *work = data;

    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        GFL_DebugAssertFail("", 0, "0");
        return NULL;
    }
    return &work->recvPerson;
}

// A button of the main menu was touched
static BOOL GtsNegotiation_OnMainButton(int button, GtsNegotiationWork *work) {
    work->mode = button;
    GCTX_HIDSetUsingTouch(TRUE);
    if (work->notEnoughPokemon == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return TRUE;
    }
    if (button == GTS_NEGOTIATION_MODE_ANYONE) {
        work->mainCursor = GTS_NEGOTIATION_CURSOR_ANYONE;
        GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_ANYONE);
        GtsNegotiation_PressCursor(work, work->mainCursor);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitMainPressed, 437);
    } else {
        work->mainCursor = GTS_NEGOTIATION_CURSOR_RENDEZVOUS;
        GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_RENDEZVOUS);
        GtsNegotiation_PressCursor(work, work->mainCursor);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitMainPressed, 444);
    }
    return TRUE;
}

static void GtsNegotiation_AddMyKind(int delta, GtsNegotiationWork *work) {
    work->myKind += delta;
    if (work->myKind >= 5) {
        work->myKind = 0;
    } else if (work->myKind < 0) {
        work->myKind = 4;
    }
}

static void GtsNegotiation_AddWantKind(int delta, GtsNegotiationWork *work) {
    work->wantKind += delta;
    if (work->wantKind >= 5) {
        work->wantKind = 0;
    } else if (work->wantKind < 0) {
        work->wantKind = 4;
    }
}

static void GtsNegotiation_AddLevel(int delta, GtsNegotiationWork *work) {
    work->level += delta;
    if (work->level >= 4) {
        work->level = 0;
    } else if (work->level < 0) {
        work->level = 3;
    }
}

// Changes the setting of one of the six arrows, left then right of each, and returns the setting's cursor
static int GtsNegotiation_PressArrow(int arrow, GtsNegotiationWork *work) {
    int cursor = 0;

    switch (arrow) {
    case ARROW_LEVEL_LEFT:
        GtsNegotiation_AddLevel(-1, work);
        cursor = GTS_NEGOTIATION_CURSOR_LEVEL;
        GtsNegotiationMessage_SetLevel(work->msg, work->level);
        break;
    case ARROW_LEVEL_RIGHT:
        GtsNegotiation_AddLevel(1, work);
        cursor = GTS_NEGOTIATION_CURSOR_LEVEL;
        GtsNegotiationMessage_SetLevel(work->msg, work->level);
        break;
    case ARROW_MY_KIND_LEFT:
        GtsNegotiation_AddMyKind(-1, work);
        cursor = GTS_NEGOTIATION_CURSOR_MY_KIND;
        GtsNegotiationMessage_SetMyKind(work->msg, work->myKind);
        break;
    case ARROW_MY_KIND_RIGHT:
        GtsNegotiation_AddMyKind(1, work);
        cursor = GTS_NEGOTIATION_CURSOR_MY_KIND;
        GtsNegotiationMessage_SetMyKind(work->msg, work->myKind);
        break;
    case ARROW_WANT_KIND_LEFT:
        GtsNegotiation_AddWantKind(-1, work);
        cursor = GTS_NEGOTIATION_CURSOR_WANT_KIND;
        GtsNegotiationMessage_SetWantKind(work->msg, work->wantKind);
        break;
    case ARROW_WANT_KIND_RIGHT:
        GtsNegotiation_AddWantKind(1, work);
        cursor = GTS_NEGOTIATION_CURSOR_WANT_KIND;
        GtsNegotiationMessage_SetWantKind(work->msg, work->wantKind);
        break;
    }
    if (arrow >= 0 && arrow <= 5) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        GtsNegotiationDisplay_PressArrow(work->disp, arrow);
    }
    return cursor;
}

// An arrow of the search's settings was touched
static BOOL GtsNegotiation_OnSearchButton(int button, GtsNegotiationWork *work) {
    int cursor;

    if (work->button != NULL) {
        AppTaskMenuWindow_SetActive(work->button, FALSE);
    }
    cursor = GtsNegotiation_PressArrow(button, work);
    if (cursor != 0) {
        work->searchCursor = cursor;
    }
    return TRUE;
}

// Left or right on the setting the cursor is on
static void GtsNegotiation_PressArrowOfCursor(int dir, GtsNegotiationWork *work) {
    int cursor = work->searchCursor;
    int setting = cursor - GTS_NEGOTIATION_CURSOR_LEVEL;

    // BUG: the check is always true, so the search button's cursor gives an arrow past the last, which does nothing
#ifdef BUGFIX
    if (cursor >= GTS_NEGOTIATION_CURSOR_LEVEL && cursor <= GTS_NEGOTIATION_CURSOR_WANT_KIND) {
#else
    if (cursor >= GTS_NEGOTIATION_CURSOR_LEVEL || cursor <= GTS_NEGOTIATION_CURSOR_WANT_KIND) {
#endif
        GtsNegotiation_PressArrow(dir + setting * 2, work);
    }
}

static void GtsNegotiation_StateWaitFadeOut(GtsNegotiationWork *work) {
    if (GFL_WipeIsFinished()) {
        GtsNegotiation_ChangeState(work, NULL, 593);
    }
}

static void GtsNegotiation_StateWaitThenFadeOut(GtsNegotiationWork *work) {
    work->timer--;
    if (work->timer <= 0) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitFadeOut, 604);
    }
}

// Shows the partner's greeting
static void GtsNegotiation_StateShowPhrase(GtsNegotiationWork *work) {
    EasyChatData empty = { 1, 1, { 1, 1 } };
    EasyChatData *phrase = &empty;

    if (GFL_NetIsInitialized()) {
        phrase = &work->recv.phrase;
    }
    work->timer = 180;
    GtsNegotiationMessage_CreateEasyChatDraw(work->msg, work->disp);
    GtsNegotiationMessage_PrintPhrase(work->msg, phrase);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitThenFadeOut, 624);
}

static void GtsNegotiation_StateWaitPartnerShown(GtsNegotiationWork *work) {
    work->timer--;
    if (work->timer == 20) {
        GtsNegotiationMessage_PrintShort(work->msg, GtsNegotiation_Text_TradeWillStarted);
    }
    if (work->timer == 0) {
        GtsNegotiationMessage_PrintHeading(work->msg, GtsNegotiation_Text_Greetings);
        GtsNegotiationMessage_ClearLocation(work->msg);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateShowPhrase, 639);
    }
}

// Shows the partner found, who is not to be matched again
static void GtsNegotiation_StateShowPartner(GtsNegotiationWork *work) {
    GtsNegotiationParam *param = work->param;
    int count = 2;
    PlayerInfo *partner;

    if (!GFL_NetIsInitialized()) {
        partner = GetGameDataPlayerInfo(param->gameData);
    } else {
        partner = param->playerInfo2;
        count = work->recv.tradeCount;
        param->metIds[param->metIndex] = getIDAsUInt(partner);
        param->metIndex++;
        if (param->metIndex >= GTS_NEGOTIATION_MET_COUNT) {
            param->metIndex = 0;
        }
    }
    GtsNegotiationMessage_ShowPartner(work->msg, partner, count);
    GtsNegotiationDisplay_ShowPartner(work->disp, PlayerInfo_GetUnionView(partner));
    work->timer = 180;
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitPartnerShown, 675);
}

static void GtsNegotiation_StateWaitPersonSync(GtsNegotiationWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 4, GTS_NEGOTIATION_TIMING_NUMBER)) {
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateShowPartner, 690);
    }
}

// Sends the player's Join Avenue person to the partner
static void GtsNegotiation_StateSendPerson(GtsNegotiationWork *work) {
    GtsNegotiationParam *param = work->param;
    // The other machine of the two
    int target = GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0;

    JoinAvenuePerson_InitPlayer(&work->myPerson, param->gameData);
    if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), target, GTS_NEGOTIATION_NET_COMMAND_PERSON,
                                    sizeof(JoinAvenuePerson), &work->myPerson, TRUE, FALSE, TRUE)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 4, GTS_NEGOTIATION_TIMING_NUMBER);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitPersonSync, 705);
    }
}

// Once the server has checked the partner's name, replaces a bad one, and keeps the partner
static void GtsNegotiation_StateWaitNameCheck(GtsNegotiationWork *work) {
    PlayerInfo *partner = work->param->playerInfo2;
    BOOL bad = FALSE;
    BOOL done = DWC_CheckProfanityProcess() == PROFANITY_PROCESS_DONE;
    u32 id;

    if (done) {
        bad = work->nameCheck.badCount > 0;
    }
    if (done) {
        if (bad) {
            MessageData *messageData =
                GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, HEAPID_GTS_NEGOTIATION);
            StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, GTS_NEGOTIATION_DEFAULT_NAME_MESSAGE);

            GFL_MessageDataFree(messageData);
            copyTrainerNameFromStringBuffer(partner, name);
            GFL_StringBufFree(name);
        }
        PlayerInfo_Copy(partner, GameData_GetPlayerInfoByNetID(work->gameData, 1 - NetSystem_GetNetId()));
        id = getIDAsUInt(partner);
        Misc_AddMetTrainer(getHollow_RivalData(work->save), id);
        if (PlayerInfo_GetVersion(partner) == VERSION_WHITE2 || PlayerInfo_GetVersion(partner) == VERSION_BLACK2) {
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateSendPerson, 740);
        } else {
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateShowPartner, 745);
        }
    }
}

// Asks the server whether the partner's name has bad words
static void GtsNegotiation_StateStartNameCheck(GtsNegotiationWork *work) {
    StringBuf *name = copyTrainerNameToNewStringBuffer(work->param->playerInfo2->name, HEAPID_GTS_NEGOTIATION);
    const u16 *chars;
    u32 i = 0;

    MI_CpuFill8(&work->nameCheck, 0, sizeof(GtsNegotiationNameCheck));
    work->nameCheck.heapId = HEAPID_GTS_NEGOTIATION;
    chars = GFL_StringBufGetStringPtr(name);
    for (; i < GFL_StringBufGetCharCount(name) + 1; i++) {
        u16 c = chars[i];

        if (c == GFL_StringBufGetTerminator()) {
            work->nameCheck.name[i] = 0;
        } else {
            work->nameCheck.name[i] = c;
        }
    }
    work->nameCheck.words = work->nameCheck.name;
    work->nameCheck.badCount = 0;
    DWC_CheckProfanityExAsync(&work->nameCheck.words, 1, NULL, 0, &work->nameCheck.result, &work->nameCheck.badCount,
                              0x80);
    GFL_StringBufFree(name);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitNameCheck, 768);
}

static void GtsNegotiation_StateWaitInfoSync(GtsNegotiationWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 3, GTS_NEGOTIATION_TIMING_NUMBER)) {
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartNameCheck, 778);
    }
}

static void GtsNegotiation_StateStartInfoSync(GtsNegotiationWork *work) {
    NetHandle_SendTimingPair(NetHandle_GetOwn(), 3, GTS_NEGOTIATION_TIMING_NUMBER);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitInfoSync, 794);
}

static void GtsNegotiation_StateSendPlayerInfo(GtsNegotiationWork *work) {
    if (GFL_NetSendCommand(NetHandle_GetOwn(), GTS_NEGOTIATION_NET_COMMAND_PLAYER_INFO, PlayerInfo_GetSize(),
                           work->param->playerInfo)) {
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartInfoSync, 811);
    }
}

static void GtsNegotiation_StateSendPhrase(GtsNegotiationWork *work) {
    if (GFL_NetSendCommand(NetHandle_GetOwn(), GTS_NEGOTIATION_NET_COMMAND_PHRASE, sizeof(GtsNegotiationGreeting),
                           &work->send)) {
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateSendPlayerInfo, 829);
    }
}

static void GtsNegotiation_StateSendRequest(GtsNegotiationWork *work) {
    if (!GFL_NetIsInitialized()) {
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateShowPartner, 845);
        return;
    }
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 2, GTS_NEGOTIATION_TIMING_NUMBER)) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), GTS_NEGOTIATION_NET_COMMAND_REQUEST, sizeof(GtsNegotiationRequest),
                               &work->param->requests[0])) {
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateSendPhrase, 853);
        }
    }
}

// With both machines connected, starts exchanging what they show of each other
static void GtsNegotiation_StateStartExchange(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsDone(work->msg)) {
        if (!GFL_NetIsInitialized()) {
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateSendRequest, 876);
            return;
        }
        if (work->timer > 0) {
            work->timer--;
            return;
        }
        if (NetHandle_CountNegotiated() == 2) {
            GtsNegotiationParam *param = work->param;
            CGearSave *cgear = CGearPhrases_GetBlock(work->save);

            param->requests[0].level = work->level;
            param->requests[0].kind = work->myKind;
            CGearPhrases_Get(cgear, 0, &work->send.phrase);
            work->send.tradeCount =
                PalettePadFriendList_GetTradeCount(GameData_GetPalettePadFriendList(work->gameData));
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 2, GTS_NEGOTIATION_TIMING_NUMBER);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateSendRequest, 898);
        }
    }
}

static void GtsNegotiation_StateWaitConnect(GtsNegotiationWork *work) {
    if (!GFL_NetIsInitialized()) {
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartExchange, 907);
        return;
    }
    if (NetHandle_CountNegotiated() != 0) {
        if (NetHandle_SendNegotiation()) {
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartExchange, 912);
        }
    }
}

static void GtsNegotiation_StateWaitMatched(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsDone(work->msg)) {
        if (work->timer > 0) {
            work->timer--;
            return;
        }
        if (NetSystem_GetNetId() != 0) {
            if (NetHandle_SendNegotiation()) {
                work->timer = 180;
                GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartExchange, 941);
            }
        } else {
            work->timer = 180;
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitConnect, 946);
        }
    }
}

// Waits for a partner, or for the search to be cancelled. Without a connection, A finds one
static void GtsNegotiation_StateSearching(GtsNegotiationWork *work) {
    GtsNegotiationMessage_UpdateButtons(work->msg);
    if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B) {
        GtsNegotiationMessage_PressCancelButton(work->msg);
        if (GFL_NetIsInitialized()) {
            NetState_WifiDisconnect(TRUE);
        }
        GCTX_HIDSetUsingTouch(FALSE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitCancelPressed, 974);
    }
    if (!GFL_NetIsInitialized()) {
        if (GCTX_HIDGetPressedKeys() != PAD_BUTTON_A) {
            return;
        }
    } else {
        if (NetState_GetWifiStatus() != 1) {
            return;
        }
        GflNet_SetAutoExit(1);
        GFL_NetSetDisconnectError(TRUE);
    }
    GtsNegotiationMessage_ClearWindow(work->msg);
    GtsNegotiationMessage_PrintShort(work->msg, GtsNegotiation_Text_GettingInformationFromOther);
    work->timer = 180;
    GtsNegotiationMessage_FreeCancelButton(work->msg);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitMatched, 997);
}

// How well the machine at index fits the search: a person to meet or not, or by how the settings agree; someone
// found before does not fit
static int GtsNegotiation_EvalMatch(int index, void *data) {
    GtsNegotiationWork *work = data;
    GtsNegotiationParam *param = work->param;
    int score = -1;
    int level = DWC_GetMatchIntValue(index, work->keys[GTS_NEGOTIATION_KEY_LEVEL].key, -1);
    int wantKind = DWC_GetMatchIntValue(index, work->keys[GTS_NEGOTIATION_KEY_WANT_KIND].key, -1);
    int myKind = DWC_GetMatchIntValue(index, work->keys[GTS_NEGOTIATION_KEY_MY_KIND].key, -1);
    u32 id = DWC_GetMatchIntValue(index, work->keys[GTS_NEGOTIATION_KEY_MY_ID].key, 0);
    u32 friendId = DWC_GetMatchIntValue(index, work->keys[GTS_NEGOTIATION_KEY_FRIEND_ID].key, 0);
    int i;

    if (work->mode == GTS_NEGOTIATION_MODE_RENDEZVOUS) {
        if (level == GTS_NEGOTIATION_LEVEL_RENDEZVOUS) {
            if (work->friendIndex == -1) {
                if (PalettePadFriendList_HasPlayer(getPalettePadFriendListAddress(work->save), id)) {
                    score = 100;
                }
            } else if (work->friendId == id) {
                score = 100;
            }
        } else if (friendId == getIDAsUInt(GetGameDataPlayerInfo(param->gameData))) {
            if (work->friendIndex == -1) {
                if (PalettePadFriendList_HasPlayer(getPalettePadFriendListAddress(work->save), id)) {
                    score = 100;
                }
            } else if (work->friendId == id) {
                score = 100;
            }
        }
    } else if (work->level == level) {
        if (work->myKind == wantKind) {
            score += 20;
        } else if (work->myKind == 0 || wantKind == 0) {
            score += 10;
        } else {
            score -= 40;
        }
        if (work->wantKind == myKind) {
            score += 20;
        } else if (myKind == 0 || work->wantKind == 0) {
            score += 10;
        } else {
            score -= 40;
        }
        for (i = 0; i < GTS_NEGOTIATION_MET_COUNT; i++) {
            if (id == param->metIds[i] && id != 0) {
                score = 0;
                break;
            }
        }
    }
    return score;
}

// Sets the matching keys and starts the search
static void GtsNegotiation_StateStartSearch(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsDone(work->msg)) {
        int values[GTS_NEGOTIATION_KEY_COUNT];
        PlayerInfo *friend;
        int i;

        if (!GFL_NetIsInitialized()) {
            GtsNegotiationMessage_CreateCancelButton(work->msg, GtsNegotiation_OnCancelButton, work);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateSearching, 1112);
            return;
        }
        friend = NULL;
        GFL_NetSetMPSendEnabled(FALSE);
        // The token is made in the values' buffer, which they then overwrite
        WifiList_CreateExchangeTokenFromUserData(&work->wifiList->myUserData, (DWCFriendData *)values);
        values[GTS_NEGOTIATION_KEY_MY_ID] = work->myId;
        values[GTS_NEGOTIATION_KEY_MODE] = work->mode;
        values[GTS_NEGOTIATION_KEY_LEVEL] = work->level;
        values[GTS_NEGOTIATION_KEY_MY_KIND] = work->myKind;
        values[GTS_NEGOTIATION_KEY_WANT_KIND] = work->wantKind;
        values[GTS_NEGOTIATION_KEY_ROM] = 0x20000 | GAME_VERSION;
        values[GTS_NEGOTIATION_KEY_DEBUG] = 1;
        values[GTS_NEGOTIATION_KEY_FRIEND_ID] = 0;
        if (work->mode == GTS_NEGOTIATION_MODE_RENDEZVOUS) {
            if (work->friendIndex == -1) {
                values[GTS_NEGOTIATION_KEY_LEVEL] = GTS_NEGOTIATION_LEVEL_RENDEZVOUS;
            } else {
                friend = GtsNegotiation_GetFriend(work->gameData, work->friendIndex);
                values[GTS_NEGOTIATION_KEY_FRIEND_ID] = getIDAsUInt(friend);
                work->friendId = getIDAsUInt(friend);
            }
        }
        for (i = 0; i < GTS_NEGOTIATION_KEY_COUNT; i++) {
            GtsNegotiationMatchKey *key = &work->keys[i];

            MI_CpuCopy8(sGtsNegotiationKeyNames[i], key->key, 2);
            key->value = values[i];
            key->keyId = DWC_AddMatchKeyInt(key->keyId, key->key, &key->value);
        }
        STD_TSPrintf(work->query, "ty=%d And db=%d", work->mode, 1);
        if (DWCWrapper_StartMatchQuery(work->query, 2, GtsNegotiation_EvalMatch, work)) {
            NetState_WaitGtsMatch();
            DWCWrapper_SetVoiceChatEnabled(0);
            GtsNegotiationMessage_CreateCancelButton(work->msg, GtsNegotiation_OnCancelButton, work);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateSearching, 1163);
        } else {
            NetState_RecordError(0, 0, 0, 1009);
        }
    }
}

// A button of the lower screen's menu was touched
static void GtsNegotiation_OnButton(u32 button, u32 event, void *data) {
    GtsNegotiationWork *work = data;

    if (event == 0) {
        if (work->buttonCallback != NULL) {
            GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_NONE);
            GCTX_HIDSetUsingTouch(TRUE);
            if (work->buttonCallback(button, work)) {
                return;
            }
        }
    }
}

// Once the search button has flashed, shows the search
static void GtsNegotiation_StateWaitSearchPressed(GtsNegotiationWork *work) {
    if (AppTaskMenuWindow_IsFlashFinished(work->button)) {
        AppTaskMenuWindow_Free(work->button);
        work->button = NULL;
        GFL_BGSystemQueueScriptLoad(5);
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_SearchingRightPersonTrade);
        GtsNegotiationDisplay_ShowSearching(work->disp);
        GtsNegotiationMessage_PrintTitle(work->msg, GtsNegotiation_Text_TradeSearch);
        GtsNegotiationDisplay_SetDim(work->disp, TRUE, GTS_NEGOTIATION_DIM_SEARCH);
        work->param->result = GTS_NEGOTIATION_RESULT_ANYONE;
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartSearch, 1230);
    }
}

// The search's settings: the keys move the cursor and change a setting, and the button starts the search
static void GtsNegotiation_StateSearchMenu(GtsNegotiationWork *work) {
    BOOL moved = FALSE;
    BOOL back = FALSE;
    TouchBar *bar = GtsNegotiationDisplay_GetTouchBar(work->disp);

    if (!GtsNegotiationMessage_IsDone(work->msg)) {
        return;
    }
    if (!TouchBar_IsTouching(bar)) {
        GtsNegotiationMessage_UpdateButtons(work->msg);
        if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
            GtsNegotiationDisplay_SetCursor(work->disp, work->button, work->searchCursor);
            GCTX_HIDSetUsingTouch(FALSE);
            return;
        }
        if (GCTX_HIDGetPressedKeys() == PAD_KEY_LEFT) {
            GtsNegotiation_PressArrowOfCursor(0, work);
        }
        if (GCTX_HIDGetPressedKeys() == PAD_KEY_RIGHT) {
            GtsNegotiation_PressArrowOfCursor(1, work);
        }
        if (GCTX_HIDGetPressedKeys() == PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            moved = TRUE;
            if (work->searchCursor != GTS_NEGOTIATION_CURSOR_LEVEL) {
                work->searchCursor--;
            }
        }
        if (GCTX_HIDGetPressedKeys() == PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            moved = TRUE;
            if (work->searchCursor != GTS_NEGOTIATION_CURSOR_SEARCH) {
                work->searchCursor++;
            }
        }
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A && work->searchCursor == GTS_NEGOTIATION_CURSOR_SEARCH) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GtsNegotiationDisplay_PressCursor(work->disp, work->searchCursor);
            AppTaskMenuWindow_SetFlashing(work->button, TRUE);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitSearchPressed, 1336);
            return;
        }
        if (moved) {
            GtsNegotiationDisplay_SetCursor(work->disp, work->button, work->searchCursor);
        }
        if (GFL_HIDGetTouchPressedRect(sGtsNegotiationSearchRect) == 0) {
            GCTX_HIDSetUsingTouch(TRUE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            AppTaskMenuWindow_SetFlashing(work->button, TRUE);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitSearchPressed, 1376);
            return;
        }
    }
    TouchBar_Main(GtsNegotiationDisplay_GetTouchBar(work->disp));
    if (TouchBar_GetDecided(GtsNegotiationDisplay_GetTouchBar(work->disp)) == TOUCHBAR_ICON_RETURN) {
        back = TRUE;
    }
    if (back) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_NONE);
        GtsNegotiationMessage_HideMenu(work->msg);
        GtsNegotiationDisplay_HideSearchMenu(work->disp);
        AppTaskMenuWindow_Free(work->button);
        work->button = NULL;
        GFL_BGSystemQueueScriptLoad(5);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenMainMenu, 1401);
    }
}

static void GtsNegotiation_StateOpenSearchMenu(GtsNegotiationWork *work) {
    work->mode = GTS_NEGOTIATION_MODE_ANYONE;
    TouchBar_SetVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), TRUE);
    GtsNegotiationMessage_ClearLabels(work->msg);
    GtsNegotiationDisplay_ShowSearchMenu(work->disp);
    work->buttonCallback = GtsNegotiation_OnSearchButton;
    GtsNegotiationMessage_ShowSearchMenu(work->msg, GtsNegotiation_OnButton, work, work->level, work->myKind,
                                         work->wantKind);
    GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_PleasePressSearchWhen);
    work->button = GtsNegotiationMessage_CreateButton(work->msg, GtsNegotiation_Text_Search);
    if (!GCTX_HIDIsUsingTouch()) {
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->searchCursor);
        if (work->searchCursor == GTS_NEGOTIATION_CURSOR_SEARCH) {
            AppTaskMenuWindow_SetActive(work->button, TRUE);
        }
    } else {
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
    }
    GFL_BGSystemQueueScriptLoad(6);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateSearchMenu, 1445);
}

PlayerInfo *GtsNegotiation_GetFriend(GameData *gameData, int index) {
    int count = PalettePadFriendList_CountPlayers(GameData_GetPalettePadFriendList(gameData));

    if (index >= count || index < 0) {
        return NULL;
    }
    return PalettePadFriendList_GetPlayer(GameData_GetPalettePadFriendList(gameData), index);
}

// The person at index, or the first or last when it is past the list's ends
static PlayerInfo *GtsNegotiation_GetFriendClamped(GameData *gameData, int index) {
    int count = PalettePadFriendList_CountPlayers(GameData_GetPalettePadFriendList(gameData));

    if (index < 0) {
        index = 0;
    }
    if (index >= count) {
        index = count - 1;
    }
    return PalettePadFriendList_GetPlayer(GameData_GetPalettePadFriendList(gameData), index);
}

static void GtsNegotiation_StateReturnToMainMenu(GtsNegotiationWork *work) {
    GtsNegotiation_StateOpenMainMenu(work);
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
}

static void GtsNegotiation_StateResetScreens(GtsNegotiationWork *work) {
    GtsNegotiationDisplay_Reset(work->disp);
    GtsNegotiationMessage_Reset(work->msg);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateReturnToMainMenu, 1587);
}

// Once the cancel button has flashed, leaves the search
static void GtsNegotiation_StateWaitCancelPressed(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsCancelPressDone(work->msg)) {
        GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_BG3);
        GtsNegotiationMessage_HideMenu(work->msg);
        GtsNegotiationDisplay_HideSearchMenu(work->disp);
        GtsNegotiationDisplay_SetDim(work->disp, FALSE, GTS_NEGOTIATION_DIM_ALL);
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
        GFL_BGSystemQueueScriptLoad(5);
        if (work->mode == GTS_NEGOTIATION_MODE_RENDEZVOUS) {
            GFL_BGSystemSetBGEnabled(4, FALSE);
            GtsNegotiationDisplay_HideFriendList(work->disp);
        }
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateResetScreens, 1611);
    }
}

// The cancel button was touched
static void GtsNegotiation_OnCancelButton(u32 button, u32 event, void *data) {
    GtsNegotiationWork *work = data;

    if (event == 0) {
        if (work->state == GtsNegotiation_StateSearching) {
            GtsNegotiationMessage_PressCancelButton(work->msg);
            NetState_WifiDisconnect(TRUE);
            GCTX_HIDSetUsingTouch(TRUE);
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitCancelPressed, 1635);
        }
    }
}

static void GtsNegotiation_StateRecreateFriendButton(GtsNegotiationWork *work) {
    work->button = GtsNegotiationMessage_CreateButton(work->msg, GtsNegotiation_Text_RendezvousAny);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateFriendList, 1645);
}

// The answer to meeting the person picked: search, or back to the list
static void GtsNegotiation_StateWaitFriendConfirm(GtsNegotiationWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        int pos = AppTaskMenu_GetCursorPosition(work->menu);

        GtsNegotiationMessage_FreeMenu(work->menu);
        work->menu = NULL;
        TouchBar_SetIconVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), TOUCHBAR_ICON_RETURN, TRUE);
        switch (pos) {
        case MENU_YES:
            GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_SearchingRightPersonTrade);
            GtsNegotiationDisplay_ShowSearching(work->disp);
            GtsNegotiationMessage_PrintTitle(work->msg, GtsNegotiation_Text_TradeSearch);
            work->level = 0;
            work->myKind = 0;
            work->wantKind = 0;
            work->param->result = GTS_NEGOTIATION_RESULT_RENDEZVOUS;
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateStartSearch, 1666);
            break;
        case MENU_COUNT:
            GtsNegotiationDisplay_SetDim(work->disp, FALSE, GTS_NEGOTIATION_DIM_ALL);
            GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_PleaseSelectWhoWish);
            if (!GCTX_HIDIsUsingTouch()) {
                GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
            } else {
                GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
            }
            GtsNegotiationDisplay_SetKnobAnimating(work->disp, TRUE);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateRecreateFriendButton, 1678);
            break;
        }
    }
}

static void GtsNegotiation_StateOpenFriendConfirm(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsDone(work->msg)) {
        TouchBar_SetIconVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), TOUCHBAR_ICON_RETURN, FALSE);
        work->menu = GtsNegotiationMessage_CreateConfirm(work->msg, GTS_NEGOTIATION_MENU_LOW);
        GtsNegotiationDisplay_SetDim(work->disp, TRUE, GTS_NEGOTIATION_DIM_LIST_MENU);
        GtsNegotiationDisplay_SetKnobAnimating(work->disp, FALSE);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitFriendConfirm, 1698);
    }
}

static void GtsNegotiation_StatePrintFriendChosen(GtsNegotiationWork *work) {
    if (work->friendIndex == -1) {
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_WillTradeSomeoneHave);
    } else {
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_WillRendezvousPerson);
    }
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenFriendConfirm, 1716);
}

static void GtsNegotiation_StateLeaveFriendList(GtsNegotiationWork *work) {
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GtsNegotiationDisplay_HideFriendList(work->disp);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenMainMenu, 1724);
}

// Up in the list of people: moves the cursor, or scrolls the list, the person above coming in
static int GtsNegotiation_FriendListUp(GtsNegotiationWork *work) {
    int moved = GtsNegotiationDisplay_ScrollUp(work->disp, &work->scroll);

    switch (moved) {
    case GTS_NEGOTIATION_SCROLL_NONE:
        break;
    case GTS_NEGOTIATION_SCROLL_CURSOR:
        if (work->friendCursor != GTS_NEGOTIATION_CURSOR_FRIEND_1) {
            work->friendCursor--;
        }
        break;
    case GTS_NEGOTIATION_SCROLL_LIST:
        GtsNegotiationDisplay_StartListScroll(work->disp, GTS_NEGOTIATION_LIST_DOWN);
        if (work->scroll.top - 1 >= 0) {
            GtsNegotiationMessage_PrintFirstFriend(work->msg, work->gameData, work->scroll.top - 1);
        }
        break;
    }
    return moved;
}

static int GtsNegotiation_FriendListDown(GtsNegotiationWork *work) {
    int moved = GtsNegotiationDisplay_ScrollDown(work->disp, &work->scroll);

    switch (moved) {
    case GTS_NEGOTIATION_SCROLL_NONE:
        break;
    case GTS_NEGOTIATION_SCROLL_CURSOR:
        if (work->friendCursor != GTS_NEGOTIATION_CURSOR_FRIEND_3) {
            work->friendCursor++;
        }
        break;
    case GTS_NEGOTIATION_SCROLL_LIST:
        GtsNegotiationDisplay_StartListScroll(work->disp, GTS_NEGOTIATION_LIST_UP);
        GtsNegotiationMessage_PrintLastFriend(work->msg, work->gameData, work->scroll.top + 2);
        break;
    }
    return moved;
}

// Once the button for anyone of the list has flashed, asks to confirm
static void GtsNegotiation_StateWaitAnyFriendPressed(GtsNegotiationWork *work) {
    if (AppTaskMenuWindow_IsFlashFinished(work->button)) {
        AppTaskMenuWindow_Free(work->button);
        work->button = NULL;
        work->friendIndex = -1;
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
        GFL_BGSystemQueueScriptLoad(5);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StatePrintFriendChosen, 1832);
    }
}

static void GtsNegotiation_FreeButton(GtsNegotiationWork *work) {
    if (work->button != NULL) {
        AppTaskMenuWindow_Free(work->button);
        GFL_BGSystemQueueScriptLoad(5);
        work->button = NULL;
    }
}

// The list of people to meet: the keys and the touch screen move in it and pick a person, L and R move by a page,
// and the scroll bar is dragged
static void GtsNegotiation_StateFriendList(GtsNegotiationWork *work) {
    int moved = 0;
    int ended = 0;
    TouchBar *bar = GtsNegotiationDisplay_GetTouchBar(work->disp);
    u32 x;
    u32 y;
    int i;

    if (!GtsNegotiationMessage_IsDone(work->msg)) {
        return;
    }
    if (!TouchBar_IsTouching(bar)) {
        int scrolling = GtsNegotiationDisplay_UpdateListScroll(work->disp, &ended);
        int touched;

        if (ended == GTS_NEGOTIATION_LIST_DOWN) {
            GtsNegotiationDisplay_DrawListRows(work->disp, work->gameData, work->scroll.top - 2);
            GtsNegotiationMessage_ShiftFriendsDown(work->msg);
            GtsNegotiationDisplay_ShiftFriendIconsDown(
                work->disp, GtsNegotiation_GetFriendClamped(work->gameData, work->scroll.top - 2));
        } else if (ended == GTS_NEGOTIATION_LIST_UP) {
            GtsNegotiationDisplay_DrawListRows(work->disp, work->gameData, work->scroll.top - 2);
            GtsNegotiationMessage_ShiftFriendsUp(work->msg);
            GtsNegotiationDisplay_ShiftFriendIconsUp(
                work->disp, GtsNegotiation_GetFriendClamped(work->gameData, work->scroll.top + 3));
        }
        if (scrolling != GTS_NEGOTIATION_LIST_STILL) {
            return;
        }
        if (GCTX_HIDIsUsingTouch() == TRUE && GCTX_HIDGetPressedKeys() != 0) {
            GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
            GCTX_HIDSetUsingTouch(FALSE);
            return;
        }
        if (GCTX_HIDGetTypedKeys() == PAD_BUTTON_R) {
            moved = 0;
            for (i = 0; i < GTS_NEGOTIATION_LIST_SHOWN; i++) {
                int result = GtsNegotiation_FriendListDown(work);

                moved |= result;
                GtsNegotiationDisplay_StopListScroll(work->disp);
                if (result == GTS_NEGOTIATION_SCROLL_NONE) {
                    break;
                }
                if (result == GTS_NEGOTIATION_SCROLL_CURSOR) {
                    i--;
                } else {
                    GtsNegotiationDisplay_MoveFriendIcons(work->disp, TRUE);
                    GtsNegotiationDisplay_DrawListRows(work->disp, work->gameData, work->scroll.top - 2);
                    GtsNegotiationMessage_ShiftFriendsUp(work->msg);
                    GtsNegotiationDisplay_ShiftFriendIconsUp(
                        work->disp, GtsNegotiation_GetFriendClamped(work->gameData, work->scroll.top + 3));
                    GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
                }
            }
        }
        if (GCTX_HIDGetTypedKeys() == PAD_BUTTON_L) {
            moved = 0;
            for (i = 0; i < GTS_NEGOTIATION_LIST_SHOWN; i++) {
                int result = GtsNegotiation_FriendListUp(work);

                moved |= result;
                GtsNegotiationDisplay_StopListScroll(work->disp);
                if (result == GTS_NEGOTIATION_SCROLL_NONE) {
                    break;
                }
                if (result == GTS_NEGOTIATION_SCROLL_CURSOR) {
                    i--;
                } else {
                    GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
                    GtsNegotiationDisplay_MoveFriendIcons(work->disp, FALSE);
                    GtsNegotiationDisplay_DrawListRows(work->disp, work->gameData, work->scroll.top - 2);
                    GtsNegotiationMessage_ShiftFriendsDown(work->msg);
                    GtsNegotiationDisplay_ShiftFriendIconsDown(
                        work->disp, GtsNegotiation_GetFriendClamped(work->gameData, work->scroll.top - 2));
                }
            }
        }
        if (GCTX_HIDGetTypedKeys() == PAD_KEY_UP) {
            moved = GtsNegotiation_FriendListUp(work);
        }
        if (GCTX_HIDGetTypedKeys() == PAD_KEY_DOWN) {
            moved = GtsNegotiation_FriendListDown(work);
        }
        if (moved) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            GtsNegotiationDisplay_SetKnob(work->disp,
                                          work->scroll.top + work->friendCursor - GTS_NEGOTIATION_CURSOR_FRIEND_1,
                                          work->scroll.count);
            GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
            return;
        }
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GtsNegotiationDisplay_PressCursor(work->disp, work->friendCursor);
            work->friendIndex = work->scroll.top + work->friendCursor - GTS_NEGOTIATION_CURSOR_FRIEND_1;
            GtsNegotiation_FreeButton(work);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StatePrintFriendChosen, 1998);
            return;
        }
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            AppTaskMenuWindow_SetFlashing(work->button, TRUE);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitAnyFriendPressed, 2004);
            return;
        }
        touched = GFL_HIDGetTouchPressedRect(sGtsNegotiationFriendRects);
        switch (touched) {
        case FRIEND_RECT_BUTTON:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            AppTaskMenuWindow_SetFlashing(work->button, TRUE);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitAnyFriendPressed, 2014);
            return;
        case FRIEND_RECT_ROW_3:
            if (work->scroll.count < 3) {
                break;
            }
            // fallthrough
        case FRIEND_RECT_ROW_2:
            if (work->scroll.count < 2) {
                break;
            }
            // fallthrough
        case FRIEND_RECT_ROW_1:
            GCTX_HIDSetUsingTouch(TRUE);
            work->friendCursor = touched + GTS_NEGOTIATION_CURSOR_FRIEND_1;
            GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
            GtsNegotiationDisplay_PressCursor(work->disp, work->friendCursor);
            work->friendIndex = work->scroll.top + work->friendCursor - GTS_NEGOTIATION_CURSOR_FRIEND_1;
            GtsNegotiationDisplay_SetScrollCursor(work->disp, &work->scroll, touched);
            GtsNegotiationDisplay_SetKnob(work->disp,
                                          work->scroll.top + work->friendCursor - GTS_NEGOTIATION_CURSOR_FRIEND_1,
                                          work->scroll.count);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GtsNegotiation_FreeButton(work);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StatePrintFriendChosen, 2041);
            return;
        }
        if (GFL_HIDGetTouchHeldRect(sGtsNegotiationScrollBarRect) == 0) {
            if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
                int top = GtsNegotiationDisplay_DragKnob(work->disp, y, work->scroll.count);

                if (work->scroll.top != top) {
                    work->scroll.top = top;
                    GtsNegotiationMessage_PrintFriends(work->msg, work->gameData, top - 2);
                    GtsNegotiationDisplay_SetFriendIcons(work->disp, work->gameData, work->scroll.top - 2);
                    GtsNegotiationDisplay_DrawListRows(work->disp, work->gameData, work->scroll.top - 2);
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                }
            }
            return;
        }
    }
    TouchBar_Main(GtsNegotiationDisplay_GetTouchBar(work->disp));
    if (TouchBar_GetDecided(GtsNegotiationDisplay_GetTouchBar(work->disp)) == TOUCHBAR_ICON_RETURN) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        GtsNegotiation_FreeButton(work);
        GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_NONE);
        GtsNegotiationDisplay_LeaveFriendList(work->disp);
        GtsNegotiationMessage_ClearLabels(work->msg);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateLeaveFriendList, 2075);
    }
}

// With nobody in the Pal Pad, goes back to the main menu after the message
static void GtsNegotiation_StateWaitNoFriends(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsDone(work->msg)) {
        work->timer--;
        if (work->timer <= 0) {
            GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_PleaseSelectHowTrade);
            TouchBar_SetVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), TRUE);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateMainMenu, 2101);
            if (!GCTX_HIDIsUsingTouch()) {
                GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->mainCursor);
            }
        }
    }
}

static void GtsNegotiation_StateOpenFriendList(GtsNegotiationWork *work) {
    BOOL scrollable = TRUE;
    int count = PalettePadFriendList_CountPlayers(GameData_GetPalettePadFriendList(work->gameData));

    work->mode = GTS_NEGOTIATION_MODE_RENDEZVOUS;
    if (count == 0) {
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_HaveNoOneRendezvous);
        work->timer = 120;
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitNoFriends, 2133);
        return;
    }
    work->scroll.count = count;
    GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_PleaseSelectWhoWish);
    if (!GCTX_HIDIsUsingTouch()) {
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->friendCursor);
    } else {
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
    }
    GtsNegotiationMessage_ClearLabels(work->msg);
    if (count <= GTS_NEGOTIATION_LIST_SHOWN) {
        scrollable = FALSE;
    }
    GtsNegotiationDisplay_ShowFriendList(work->disp, scrollable);
    GtsNegotiationMessage_ShowFriendList(work->msg, work->gameData);
    GtsNegotiationMessage_PrintFriends(work->msg, work->gameData, work->scroll.top - 2);
    GtsNegotiationDisplay_SetFriendIcons(work->disp, work->gameData, work->scroll.top - 2);
    GtsNegotiationDisplay_DrawListRows(work->disp, work->gameData, work->scroll.top - 2);
    work->button = GtsNegotiationMessage_CreateButton(work->msg, GtsNegotiation_Text_RendezvousAny);
    GtsNegotiationDisplay_SetKnob(work->disp, work->scroll.top + work->friendCursor - GTS_NEGOTIATION_CURSOR_FRIEND_1,
                                  work->scroll.count);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateFriendList, 2179);
}

// Shows the main menu, a few frames after the error screen when it was shown
static void GtsNegotiation_StateOpenMainMenu(GtsNegotiationWork *work) {
    GtsNegotiationDisplay_ResetList(work->disp);
    if (work->errorShown) {
        if (work->errorFrames++ < 3) {
            return;
        }
        GFL_NetErrorApplyBrightness();
        work->errorShown = FALSE;
    }
    if (!GCTX_HIDIsUsingTouch()) {
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->mainCursor);
    } else {
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
    }
    GtsNegotiationMessage_ShowMainMenu(work->msg, GtsNegotiation_OnButton, work);
    work->buttonCallback = GtsNegotiation_OnMainButton;
    if (howManyPartyPokesAreNotEggs(GameData_GetParty(work->gameData)) < 2) {
        work->notEnoughPokemon = TRUE;
    }
    if (!work->notEnoughPokemon) {
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_PleaseSelectHowTrade);
    } else {
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_NeedLeastTwoPokemon);
    }
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateMainMenu, 2266);
}

// Plays the cursor's press, returning the cursor, or none when there is no cursor
static int GtsNegotiation_PressCursor(GtsNegotiationWork *work, int cursor) {
    if (GtsNegotiationDisplay_PressCursor(work->disp, cursor)) {
        TouchBar_SetVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), FALSE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return cursor;
    }
    return GTS_NEGOTIATION_CURSOR_NONE;
}

// The cursor once its press has played, none until then
static int GtsNegotiation_GetPressedCursor(GtsNegotiationWork *work, int cursor) {
    if (!GtsNegotiationDisplay_IsCursorPressDone(work->disp)) {
        cursor = GTS_NEGOTIATION_CURSOR_NONE;
    }
    return cursor;
}

static void GtsNegotiation_StateWaitMainPressed(GtsNegotiationWork *work) {
    int cursor = GtsNegotiation_GetPressedCursor(work, work->mainCursor);

    if (cursor == GTS_NEGOTIATION_CURSOR_ANYONE) {
        GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_NONE);
        GtsNegotiationMessage_ClearLabels(work->msg);
        GFL_BGSystemQueueScriptLoad(6);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenSearchMenu, 2321);
    } else if (cursor == GTS_NEGOTIATION_CURSOR_RENDEZVOUS) {
        GtsNegotiationDisplay_SetCursor(work->disp, work->button, GTS_NEGOTIATION_CURSOR_NONE);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenFriendList, 2325);
    }
}

// The answer to leaving: fade out, or back to the main menu
static void GtsNegotiation_StateWaitExitConfirm(GtsNegotiationWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        int pos = AppTaskMenu_GetCursorPosition(work->menu);

        GtsNegotiationMessage_FreeMenu(work->menu);
        work->menu = NULL;
        switch (pos) {
        case MENU_YES:
            work->param->result = GTS_NEGOTIATION_RESULT_EXIT;
            work->timer = 0;
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitThenFadeOut, 2339);
            break;
        case MENU_COUNT:
            if (!work->notEnoughPokemon) {
                GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_PleaseSelectHowTrade);
            } else {
                GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_NeedLeastTwoPokemon);
            }
            if (!GCTX_HIDIsUsingTouch()) {
                GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->mainCursor);
            }
            TouchBar_SetIconVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), TOUCHBAR_ICON_RETURN, TRUE);
            GtsNegotiationDisplay_SetDim(work->disp, FALSE, GTS_NEGOTIATION_DIM_ALL);
            GtsNegotiation_ChangeState(work, GtsNegotiation_StateMainMenu, 2353);
            break;
        }
    }
}

static void GtsNegotiation_StateOpenExitConfirm(GtsNegotiationWork *work) {
    if (GtsNegotiationMessage_IsDone(work->msg)) {
        TouchBar_SetIconVisible(GtsNegotiationDisplay_GetTouchBar(work->disp), TOUCHBAR_ICON_RETURN, FALSE);
        work->menu = GtsNegotiationMessage_CreateYesNumber(work->msg, GTS_NEGOTIATION_MENU_LOW);
        GtsNegotiationDisplay_SetDim(work->disp, TRUE, GTS_NEGOTIATION_DIM_MAIN_MENU);
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitExitConfirm, 2370);
    }
}

// The main menu: a trade with anyone or a rendezvous, and the touch bar's button to leave
static void GtsNegotiation_StateMainMenu(GtsNegotiationWork *work) {
    BOOL moved = FALSE;
    TouchBar *bar = GtsNegotiationDisplay_GetTouchBar(work->disp);

    if (!GtsNegotiationMessage_IsDone(work->msg)) {
        return;
    }
    if (!TouchBar_IsTouching(bar)) {
        if (GCTX_HIDGetPressedKeys() != 0 && GCTX_HIDIsUsingTouch() == TRUE) {
            GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->mainCursor);
            GCTX_HIDSetUsingTouch(FALSE);
            return;
        }
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
            if (!work->notEnoughPokemon) {
                GtsNegotiation_PressCursor(work, work->mainCursor);
                GtsNegotiation_ChangeState(work, GtsNegotiation_StateWaitMainPressed, 2402);
                return;
            }
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        }
        if (GCTX_HIDGetPressedKeys() == PAD_KEY_UP) {
            moved = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->mainCursor = GTS_NEGOTIATION_CURSOR_ANYONE;
        }
        if (GCTX_HIDGetPressedKeys() == PAD_KEY_DOWN) {
            moved = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->mainCursor = GTS_NEGOTIATION_CURSOR_RENDEZVOUS;
        }
        if (moved) {
            GtsNegotiationDisplay_SetCursor(work->disp, NULL, work->mainCursor);
        }
        GtsNegotiationMessage_UpdateButtons(work->msg);
    }
    TouchBar_Main(GtsNegotiationDisplay_GetTouchBar(work->disp));
    if (TouchBar_GetDecided(GtsNegotiationDisplay_GetTouchBar(work->disp)) == TOUCHBAR_ICON_RETURN) {
        work->timer = 1;
        GtsNegotiationMessage_Print(work->msg, GtsNegotiation_Text_OkDisconnectFromNintendo);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
        }
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenExitConfirm, 2436);
    }
}

// The partner was lost: back to the main menu, behind the error screen
static void GtsNegotiation_HandleDisconnect(GtsNegotiationWork *work) {
    if (work->param->result != GTS_NEGOTIATION_RESULT_EXIT) {
        GflNet_SetAutoExit(0);
        GFL_NetSetDisconnectError(FALSE);
        GtsNegotiationMessage_FreeEasyChatDraw(work->msg);
        GtsNegotiationDisplay_SetDim(work->disp, FALSE, GTS_NEGOTIATION_DIM_ALL);
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GtsNegotiationDisplay_Reset(work->disp);
        GtsNegotiationMessage_ClearWindow(work->msg);
        GtsNegotiationMessage_Reset(work->msg);
        GtsNegotiationDisplay_SetCursor(work->disp, NULL, GTS_NEGOTIATION_CURSOR_NONE);
        work->errorShown = TRUE;
        work->errorFrames = 0;
        work->param->result = GTS_NEGOTIATION_RESULT_EXIT;
        GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenMainMenu, 2469);
    }
}

static BOOL GtsNegotiationProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    GtsNegotiationParam *negotiationParam = param;
    GtsNegotiationWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GTS_NEGOTIATION, 0x38000);
    G2_BlendNone();
    G2S_BlendNone();
    Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
    Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
    work = GFL_ProcInitSubsystem(proc, sizeof(GtsNegotiationWork), HEAPID_GTS_NEGOTIATION);
    MI_CpuFill8(work, 0, sizeof(GtsNegotiationWork));
    work->heapId = HEAPID_GTS_NEGOTIATION;
    work->param = negotiationParam;
    work->disp = GtsNegotiationDisplay_Create(work->heapId, negotiationParam->gameData);
    work->msg = GtsNegotiationMessage_Create(work->heapId, TEXT_BANK_GTS_NEGOTIATION);
    work->gameData = negotiationParam->gameData;
    work->save = GameData_GetSaveControl(negotiationParam->gameData);
    work->wifiList = GameData_GetWifiList(negotiationParam->gameData);
    work->param->result = GTS_NEGOTIATION_RESULT_EXIT;
    work->mainCursor = GTS_NEGOTIATION_CURSOR_ANYONE;
    work->searchCursor = GTS_NEGOTIATION_CURSOR_LEVEL;
    work->friendCursor = GTS_NEGOTIATION_CURSOR_FRIEND_1;
    work->myId = getIDAsUInt(GetGameDataPlayerInfo(negotiationParam->gameData));
    if (GFL_NetIsInitialized()) {
        NetCommand_AddTable(GTS_NEGOTIATION_NET_COMMAND_BASE, sGtsNegotiationCommands, NELEMS(sGtsNegotiationCommands),
                            work);
    }
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    GFL_SoundBGMPlay(SEQ_BGM_GTS, 0xffff);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    GFL_NetErrorSetKeepDark(TRUE);
    GtsNegotiation_ChangeState(work, GtsNegotiation_StateOpenMainMenu, 2520);
    return TRUE;
}

static BOOL GtsNegotiationProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    GtsNegotiationWork *work = data;
    GtsNegotiationStateFunction func = work->state;
    BOOL done = TRUE;

    if (func != NULL) {
        if (!GFL_NetErrorCheck()) {
            func(work);
        }
        done = FALSE;
    }
    if (work->button != NULL) {
        TouchBar *bar = GtsNegotiationDisplay_GetTouchBar(work->disp);

        if (bar == NULL || !TouchBar_IsTouching(bar)) {
            AppTaskMenuWindow_Update(work->button);
        }
    }
    if (work->menu != NULL) {
        AppTaskMenu_Update(work->menu);
    }
    GtsNegotiationDisplay_Main(work->disp);
    GtsNegotiationMessage_Update(work->msg);
    if (GFL_NetIsInitialized()) {
        if (GFL_NetErrorCheck()) {
            switch (DWCWrapperCommon_CheckError(TRUE, TRUE)) {
            case DWC_WRAPPER_RESULT_DISCONNECTED:
            case DWC_WRAPPER_RESULT_TIMEOUT:
                GtsNegotiation_HandleDisconnect(work);
                break;
            case DWC_WRAPPER_RESULT_FAILED:
                work->param->result = GTS_NEGOTIATION_RESULT_RETRY_LOGIN;
                done = TRUE;
                Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
                Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
                break;
            case DWC_WRAPPER_RESULT_NET_ERROR:
                GFL_NetErrorShowFatal();
                break;
            }
        }
    } else if (GFL_NetErrorCheck()) {
        done = TRUE;
    }
    return done;
}

static BOOL GtsNegotiationProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GtsNegotiationWork *work = data;

    GFL_NetErrorClearKeepDark();
    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        NetCommand_RemoveTable(GTS_NEGOTIATION_NET_COMMAND_BASE);
    }
    if (work->button != NULL) {
        AppTaskMenuWindow_Free(work->button);
    }
    if (work->menu != NULL) {
        AppTaskMenu_Free(work->menu);
    }
    GtsNegotiationMessage_Free(work->msg);
    GtsNegotiationDisplay_Free(work->disp);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GTS_NEGOTIATION);
    return TRUE;
}

const GameProcFunctions GTS_NEGOTIATION_PROC_FUNCTIONS = {
    GtsNegotiationProc_Init,
    GtsNegotiationProc_Main,
    GtsNegotiationProc_Exit,
};
