// The ROM names this file ircbattlematch.c.
#include "types.h"
#include "communication/delivery/delivery_irc.h"
#include "communication/irc/irc_battle_match.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "wifi/device/device_net_device_irc.h"

// Overlay 174's ircbattlematch.c, named after its string: the infrared match screen of the infrared menu's battles,
// trades and friend codes, the musical and the Battle Subway. The players make an infrared connection, which shows
// the mode they chose; the screen then trades their modes, trainer data and parties, checks that they chose the same
// thing, and ends with the agreed mode in the parameter's result.

// The game's commands, from the high byte 0xc
enum {
    IRCMATCH_COMMAND_MODE = 0xc00,
    IRCMATCH_COMMAND_PLAYER_INFO,
    IRCMATCH_COMMAND_PARTY,
    IRCMATCH_COMMAND_FRIEND_DATA,
    IRCMATCH_COMMAND_MAC,
    IRCMATCH_COMMAND_ORDER,
    IRCMATCH_COMMAND_JOIN_AVENUE,
    IRCMATCH_COMMAND_COUNT = 7,
};

// The numbers the machines synchronize on, in the order they come
enum {
    IRCMATCH_TIMING_COMMANDS = 0x78,
    IRCMATCH_TIMING_FRIEND_DATA,
    IRCMATCH_TIMING_PARTY,
    IRCMATCH_TIMING_PLAYER_INFO,
    IRCMATCH_TIMING_MODE,
    IRCMATCH_TIMING_MAC,
    IRCMATCH_TIMING_ORDER,
    IRCMATCH_TIMING_RESULT,
    IRCMATCH_TIMING_JOIN_AVENUE,
};
#define IRCMATCH_TIMING_GROUP 12

// The messages of TEXT_BANK_IR_BATTLE_MENU (the infrared menu's, bank 62 of the system messages) that the screen shows
enum {
    IRCMATCH_MESSAGE_BACK = 2,
    IRCMATCH_MESSAGE_CONNECT_OPPONENTS = 8,
    IRCMATCH_MESSAGE_CONNECT_PARTNER = 9,
    IRCMATCH_MESSAGE_CONNECT_LEADER = 11,
    IRCMATCH_MESSAGE_WAIT = 12,
    IRCMATCH_MESSAGE_QUIT_CONFIRM = 15,
    IRCMATCH_MESSAGE_CONNECT_TRADE_PARTNER = 16,
    IRCMATCH_MESSAGE_WAIT_MOMENT = 23,
    IRCMATCH_MESSAGE_MISMATCH = 24,
    IRCMATCH_MESSAGE_YES = 26,
    IRCMATCH_MESSAGE_NUMBER = 27,
    IRCMATCH_MESSAGE_TRADE_STARTING = 29,
    IRCMATCH_MESSAGE_BATTLE_STARTING = 30,
    IRCMATCH_MESSAGE_CONNECT_FRIEND_CODE = 32,
    IRCMATCH_MESSAGE_FRIEND_ROSTER_FULL = 33,
    IRCMATCH_MESSAGE_FRIEND_COUNT = 34,
    IRCMATCH_MESSAGE_CONFIRM = 35,
    IRCMATCH_MESSAGE_MEMBERS_OK = 36,
    IRCMATCH_MESSAGE_CONNECT_ALL = 37,
    IRCMATCH_MESSAGE_CONNECT_SHOW_LEADER = 38,
    IRCMATCH_MESSAGE_MEMBER_COUNT = 39,
    IRCMATCH_MESSAGE_FRIEND_REGISTERED = 42,
    IRCMATCH_MESSAGE_FRIEND_UPDATED = 43,
    IRCMATCH_MESSAGE_CONNECT_PLAY_FRIEND = 46,
};

// The sprites' slots
enum {
    IRCMATCH_ACTOR_0,
    IRCMATCH_ACTOR_1,
    IRCMATCH_ACTOR_2,
    IRCMATCH_ACTOR_3,
    IRCMATCH_ACTOR_4,
    IRCMATCH_ACTOR_5,
    IRCMATCH_ACTOR_6,
    IRCMATCH_ACTOR_7,
    IRCMATCH_ACTOR_COUNT,
};

typedef struct IrcBattleMatch IrcBattleMatch;
typedef void (*IrcBattleMatchState)(IrcBattleMatch *work);

// A message of the bank, which is passed by address
typedef struct {
    u32 messageId;
} IrcBattleMatchMessage;

struct IrcBattleMatch {
    // The colors of BG 0's palette, then the same colors backwards, which the screen cycles through
    u16 palettes[18][16];
    u16 paletteFrame;
    HeapID paletteHeapId;
    IrcBattleMatchParam *param;
    IrcBattleMatchState state;
    s32 mode;
    // The mode each player sent, by net ID
    s32 modes[4];
    // The MAC addresses of the infrared players, by net ID
    u8 macs[4][6];
    HeapID heapId;
    BmpWindow *messageWindow;
    BmpWindow *countWindow;
    u32 padding284;
    MessageData *messageData;
    WordSet *wordSet;
    Font *font;
    StringBuf *stringBuffer;
    StringBuf *stringBufferFormatted;
    u32 padding29C[5];
    TCB *vblankTcb;
    CellActorUnit *actorUnit;
    u32 actorPalette;
    u32 actorChars;
    u32 actorCells;
    u32 padding2C4;
    CellActor *actors[IRCMATCH_ACTOR_COUNT];
    // The players that the network accepted
    u32 acceptedPlayers;
    BOOL enoughPlayers;
    u32 padding2F0[3];
    u32 bgChars;
    u32 padding300;
    u32 windowFrameChars;
    u32 menuBgChars;
    TCB *extraTask;
    u32 extraTaskArg;
    u8 padding314[0xc7c - 0x314];
    // Whether the link is up, as the network's callback says
    BOOL linked;
    BOOL messagePending;
    BOOL bannerActive;
    s32 bannerFrames;
    BOOL linkChanged;
    u32 friendResult;
    BOOL linkChangePending;
    s32 linkChangeFrames;
    s32 scrollY;
    BOOL connectDone;
    ButtonManager *buttonManager;
    u32 paddingCA8;
    s32 counter;
    u32 currentMessageId;
    void *paletteBackup;
    PrintQueue *printQueue;
    // Whether the menu has only the Back button
    BOOL backOnly;
    AppTaskMenu *menu;
    AppTaskMenuResource *menuResource;
    AppTaskMenuItem menuItems[2];
    AppTaskMenuWindow *taskWindow0;
    AppTaskMenuWindow *taskWindow1;
    // The member count that the window shows
    s32 shownCount;
    BOOL palettePulse;
    u8 personBuffers[4][0x100];
    JoinAvenuePerson person;
};

static BOOL IrcBattleMatch_IsSameGame(int a, int b);
static void *IrcBattleMatch_GetBeaconData(void *work);
static int IrcBattleMatch_GetBeaconDataSize(void *work);
static void IrcBattleMatch_SetState(IrcBattleMatch *work, IrcBattleMatchState state);
static void IrcBattleMatch_Abort(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitWipe(IrcBattleMatch *work);
static void IrcBattleMatch_FadeSubPalettes(IrcBattleMatch *work, u16 buffer, u32 count);
static void IrcBattleMatch_DimBackground(IrcBattleMatch *work, BOOL dim);
static void IrcBattleMatch_StartWipeOut(IrcBattleMatch *work);
static void IrcBattleMatch_LoadActorResources(IrcBattleMatch *work);
static void IrcBattleMatch_CreateActor(IrcBattleMatch *work, s16 x, s16 y, int slot, int sequence);
static void IrcBattleMatch_MoveActor(IrcBattleMatch *work, int dx, int dy, int slot);
static void IrcBattleMatch_SetActorPosition(IrcBattleMatch *work, s16 x, s16 y, int slot);
static void IrcBattleMatch_OnNegotiated(void *work_, int netId);
static void IrcBattleMatch_OnConnectDone(void *work_);
static void IrcBattleMatch_RecvMode(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void IrcBattleMatch_RecvPlayerInfo(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void IrcBattleMatch_RecvParty(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void *IrcBattleMatch_GetPartyBuffer(int netId, void *work_, int size);
static void *IrcBattleMatch_GetPersonBuffer(int netId, void *work_, int size);
static void IrcBattleMatch_RecvFriendData(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void IrcBattleMatch_RecvMac(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void IrcBattleMatch_RecvOrder(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void IrcBattleMatch_RecvJoinAvenuePerson(int netId, int size, const void *data, void *work_, NetHandle *handle);
static void IrcBattleMatch_StateWaitBack(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitJingle(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitResultSync(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowFriendResult(IrcBattleMatch *work);
static int IrcBattleMatch_GetUsablePartySize(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitPartySync(IrcBattleMatch *work);
static void IrcBattleMatch_StateSendParty(IrcBattleMatch *work);
static void IrcBattleMatch_StateSendOrder(IrcBattleMatch *work);
static void IrcBattleMatch_StateSendMac(IrcBattleMatch *work);
static void IrcBattleMatch_StateSendFriendData(IrcBattleMatch *work);
static void IrcBattleMatch_StateCheckVersions(IrcBattleMatch *work);
static void IrcBattleMatch_StateSendPlayerInfo(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitModeSync(IrcBattleMatch *work);
static void IrcBattleMatch_StateReshowMessage(IrcBattleMatch *work);
static void IrcBattleMatch_StateQuitPromptAnswer(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowQuitPrompt(IrcBattleMatch *work);
static void IrcBattleMatch_StateSendJoinAvenue(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitJoinAvenueSync(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitStart(IrcBattleMatch *work);
static void IrcBattleMatch_StateRegisterCommands(IrcBattleMatch *work);
static void IrcBattleMatch_OnMacsKnown(void *work_);
static void IrcBattleMatch_OnLinkChanged(void *work_, BOOL linked);
static void IrcBattleMatch_SetupBGs(IrcBattleMatch *work);
static void IrcBattleMatch_VBlank(TCB *tcb, void *data);
static void IrcBattleMatch_CreateYesNoMenu(IrcBattleMatch *work);
static void IrcBattleMatch_CreateBackMenu(IrcBattleMatch *work, BOOL withConfirm);
static void IrcBattleMatch_ShowMessage(IrcBattleMatchMessage *msg, IrcBattleMatch *work);
static void IrcBattleMatch_ShowFriendCount(u32 messageId, IrcBattleMatch *work);
static void IrcBattleMatch_ShowMemberCount(u32 messageId, IrcBattleMatch *work);
static void IrcBattleMatch_FreeWindows(IrcBattleMatch *work);
static void IrcBattleMatch_InitGraphics(IrcBattleMatch *work);
static void IrcBattleMatch_FreeGraphics(IrcBattleMatch *work);
static void IrcBattleMatch_FreeActor(IrcBattleMatch *work, int slot);
static void IrcBattleMatch_ShowConnectMessage(IrcBattleMatch *work);
static void IrcBattleMatch_InitScreen(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitFade(IrcBattleMatch *work);
static BOOL IrcBattleMatch_IsSameMusicalGame(int a, int b);
static void IrcBattleMatch_StateStartNet(IrcBattleMatch *work);
static void IrcBattleMatch_FreeScreen(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitNet(IrcBattleMatch *work);
static void IrcBattleMatch_StateRestoreConnect(IrcBattleMatch *work);
static void IrcBattleMatch_StateQuitAnswerConnect(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitBackWaiting(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitMembers(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowWaitMenu(IrcBattleMatch *work);
static void IrcBattleMatch_StateRestoreAfterConfirm(IrcBattleMatch *work);
static void IrcBattleMatch_StateConfirmAnswer(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitMismatchTouch(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowQuitPromptConnect(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowConfirmPrompt(IrcBattleMatch *work);
static void IrcBattleMatch_StateWaitFriendFull(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowWaitMessage(IrcBattleMatch *work);
static void IrcBattleMatch_StateQuitAnswerWaiting(IrcBattleMatch *work);
static void IrcBattleMatch_StateShowQuitPromptWaiting(IrcBattleMatch *work);
static void IrcBattleMatch_OnLeaderAnimEnd(u32 param, fx32 frame);
static void IrcBattleMatch_OnPartnerAnimEnd(u32 param, fx32 frame);
static void IrcBattleMatch_StateShowMismatch(IrcBattleMatch *work);
static void IrcBattleMatch_UpdateLinkChange(IrcBattleMatch *work);
static void IrcBattleMatch_StateConnectLoop(IrcBattleMatch *work);
static BOOL IrcBattleMatch_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcBattleMatch_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcBattleMatch_Exit(GameProc *proc, u32 *state, void *param, void *work);

// What the players' beacons say, which is the same for every mode
static u32 sIrcBattleMatchBeaconData = 11;

static const NetCommand sIrcBattleMatchCommands[IRCMATCH_COMMAND_COUNT] = {
    { IrcBattleMatch_RecvMode, NULL },
    { IrcBattleMatch_RecvPlayerInfo, NULL },
    { IrcBattleMatch_RecvParty, IrcBattleMatch_GetPartyBuffer },
    { IrcBattleMatch_RecvFriendData, NULL },
    { IrcBattleMatch_RecvMac, NULL },
    { IrcBattleMatch_RecvOrder, NULL },
    { IrcBattleMatch_RecvJoinAvenuePerson, IrcBattleMatch_GetPersonBuffer },
};

static GFLNetInitData sIrcBattleMatchNetInit = {
    NULL,
    0,
    NULL,
    IrcBattleMatch_OnNegotiated,
    NULL,
    NULL,
    IrcBattleMatch_GetBeaconData,
    IrcBattleMatch_GetBeaconDataSize,
    IrcBattleMatch_IsSameGame,
    NULL,
    NULL,
    NULL,
    NULL,
    { 0 },
    NULL,
    NULL,
    0,
    { 1, 0, 0, 0, 0x80, 0x13, 0, 0 },
    HEAPID_USER,
    0xd,
    0xf,
    0x10,
    0xf0,
    0,
    2,
    0x64,
    0x10,
    1,
    0,
    GFL_NET_TYPE_IRC,
    1,
    0xb,
    { 0xfe, 0xff, 0, 0 },
    0,
    0,
};

static void *IrcBattleMatch_GetBeaconData(void *work) {
    return &sIrcBattleMatchBeaconData;
}

static int IrcBattleMatch_GetBeaconDataSize(void *work) {
    return sizeof(sIrcBattleMatchBeaconData);
}

static BOOL IrcBattleMatch_IsSameGame(int a, int b) {
    return a == b;
}

static void IrcBattleMatch_SetState(IrcBattleMatch *work, IrcBattleMatchState state) {
    work->state = state;
}

// Ends the screen as quit, and the network with it
static void IrcBattleMatch_Abort(IrcBattleMatch *work) {
    work->param->result = IRCBATTLEMATCH_RESULT_QUIT;
    GFL_NetIwFree();
    GFL_NetExit(NULL);
}

static void IrcBattleMatch_StateWaitWipe(IrcBattleMatch *work) {
    if (GFL_WipeIsFinished()) {
        IrcBattleMatch_SetState(work, NULL);
    }
}

// Dims count palettes of a palette memory of the sub screen
static void IrcBattleMatch_FadeSubPalettes(IrcBattleMatch *work, u16 buffer, u32 count) {
    PaletteFade *fade = PaletteFade_Create(work->heapId);
    u32 size;
    u16 *faded;

    PaletteFade_AllocBuffer(fade, buffer, 0x200, work->heapId);
    size = count * 32;
    PaletteFade_LoadFromVRAM(fade, buffer, 0, size);
    PaletteFade_BlendBuffer(fade, buffer, 0, count * 16, 6, 0);
    faded = PaletteFade_GetFadedBuffer(fade, buffer);
    DC_FlushRange(faded, size);
    switch (buffer) {
    case PALFADE_BUFFER_SUB_OBJ:
        GXS_LoadOBJPltt(faded, 0, size);
        break;
    case PALFADE_BUFFER_SUB_BG:
        GXS_LoadBGPltt(faded, 0, size);
        break;
    }
    PaletteFade_FreeBuffer(fade, buffer);
    PaletteFade_Free(fade);
}

// Dims the sub screen's BG palette behind a menu, or brings it back
static void IrcBattleMatch_DimBackground(IrcBattleMatch *work, BOOL dim) {
    if (dim) {
        MI_CpuCopy8((void *)HW_DB_BG_PLTT, work->paletteBackup, 0x200);
        IrcBattleMatch_FadeSubPalettes(work, PALFADE_BUFFER_SUB_BG, 9);
    } else {
        GXS_LoadBGPltt(work->paletteBackup, 0, 0x120);
    }
}

static void IrcBattleMatch_StartWipeOut(IrcBattleMatch *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitWipe);
}

static void IrcBattleMatch_LoadActorResources(IrcBattleMatch *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_IRCBATTLE, work->heapId);

    work->actorChars = CellActorSystem_LoadChars(arc, 7, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->actorPalette = CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0, 0, 3, work->heapId);
    work->actorCells = CellActorSystem_LoadCellAnims(arc, 9, 15, work->heapId);
    GFL_ArcToolFree(arc);
}

static void IrcBattleMatch_CreateActor(IrcBattleMatch *work, s16 x, s16 y, int slot, int sequence) {
    CellActorSetup setup;

    if (work->actors[slot] == NULL) {
        setup.x = x;
        setup.y = y;
        setup.sequence = sequence;
        setup.priority = slot;
        setup.bgPriority = 2;
        work->actors[slot] = CellActor_Create(work->actorUnit, work->actorChars, work->actorPalette, work->actorCells,
                                              &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
        CellActor_SetAutoAnim(work->actors[slot], TRUE);
        CellActor_SetVisible(work->actors[slot], TRUE);
        CellActor_SetAffineMode(work->actors[slot], 2);
    }
}

static void IrcBattleMatch_MoveActor(IrcBattleMatch *work, int dx, int dy, int slot) {
    CellActorPosition pos;

    if (work->actors[slot] != NULL) {
        CellActor_GetSurfacePosition(work->actors[slot], &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x += (s16)dx;
        pos.y += (s16)dy;
        CellActor_SetSurfacePosition(work->actors[slot], &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

static void IrcBattleMatch_SetActorPosition(IrcBattleMatch *work, s16 x, s16 y, int slot) {
    CellActorPosition pos;

    if (work->actors[slot] != NULL) {
        pos.x = x;
        pos.y = y;
        CellActor_SetSurfacePosition(work->actors[slot], &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

// Called when the network accepts a player
static void IrcBattleMatch_OnNegotiated(void *work_, int netId) {
    IrcBattleMatch *work = work_;

    work->acceptedPlayers |= 1 << netId;
    if (MATH_CountPopulation(work->acceptedPlayers) >= 2) {
        work->enoughPlayers = TRUE;
    }
}

// Called when the connection is complete, which starts the banner of the starting message
static void IrcBattleMatch_OnConnectDone(void *work_) {
    IrcBattleMatch *work = work_;

    if (work->mode != IRCBATTLEMATCH_MODE_MULTI) {
        work->messagePending = TRUE;
        work->bannerActive = TRUE;
        work->connectDone = TRUE;
    } else if (work->linked != 0 && work->linkChangeFrames != 0) {
        work->messagePending = TRUE;
        work->bannerActive = TRUE;
    }
}

static void IrcBattleMatch_RecvMode(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    IrcBattleMatch *work = work_;

    if (handle == NetHandle_GetOwn()) {
        work->modes[netId] = *(const u32 *)data;
    }
}

static void IrcBattleMatch_RecvPlayerInfo(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    IrcBattleMatch *work = work_;
    PlayerInfo *info;
    RivalDataSave *rival;

    if (handle == NetHandle_GetOwn()) {
        info = GameData_GetPlayerInfoByNetID(work->param->gameData, netId);
        PlayerInfo_Copy(data, info);
        rival = getHollow_RivalData(GameData_GetSaveControl(work->param->gameData));
        Misc_AddMetTrainer(rival, getIDAsUInt(info));
    }
}

// The party goes to the buffer that IrcBattleMatch_GetPartyBuffer gave
static void IrcBattleMatch_RecvParty(int netId, int size, const void *data, void *work_, NetHandle *handle) {
}

static void *IrcBattleMatch_GetPartyBuffer(int netId, void *work_, int size) {
    IrcBattleMatch *work = work_;

    if (netId >= 0 && netId < 4) {
        return work->param->parties[netId];
    }
    return NULL;
}

static void *IrcBattleMatch_GetPersonBuffer(int netId, void *work_, int size) {
    IrcBattleMatch *work = work_;

    if (netId >= 0 && netId < 4) {
        return work->personBuffers[netId];
    }
    return NULL;
}

static void IrcBattleMatch_RecvFriendData(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    IrcBattleMatch *work = work_;
    GameData *gameData = work->param->gameData;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            PlayerInfo *info = GameData_GetPlayerInfoByNetID(gameData, netId);

            work->friendResult = WifiList_AddFriend(gameData, info, data, work->heapId);
        }
    }
}

// Finds which machine the MAC address is, to put its player in order
static void IrcBattleMatch_RecvMac(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    IrcBattleMatch *work = work_;
    int i;

    if (handle == NetHandle_GetOwn()) {
        if (GFL_NetIsParent()) {
            for (i = 0; i < 4; i++) {
                if (GFL_STD_MemCmp(work->macs[i], data, 6) == 0) {
                    work->param->order[netId] = i;
                    return;
                }
            }
        }
    }
}

static void IrcBattleMatch_RecvOrder(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    IrcBattleMatch *work = work_;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            MI_CpuCopy8(data, work->param->order, sizeof(work->param->order));
        }
    }
}

static void IrcBattleMatch_RecvJoinAvenuePerson(int netId, int size, const void *data, void *work_, NetHandle *handle) {
    IrcBattleMatch *work = work_;
    GameData *gameData = work->param->gameData;
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            JoinAvenuePerson_SetParam((JoinAvenuePerson *)data, JOIN_AVENUE_PARAM_ARRIVAL_METHOD,
                                      JOIN_AVENUE_ARRIVAL_INFRARED);
            JoinAvenue_Add(joinAvenue, gameData, (void *)data, 1);
        }
    }
}

static void IrcBattleMatch_StateWaitBack(IrcBattleMatch *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        IrcBattleMatch_Abort(work);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
    }
}

static void IrcBattleMatch_StateWaitJingle(IrcBattleMatch *work) {
    work->counter++;
    if (!GFL_SoundPlayerIsActiveAny() && work->counter > 60) {
        IrcBattleMatch_CreateBackMenu(work, FALSE);
        GFL_NetExit(NULL);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitBack);
    }
}

static void IrcBattleMatch_StateWaitResultSync(IrcBattleMatch *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_RESULT, IRCMATCH_TIMING_GROUP)) {
        GflNet_SetAutoExit(0);
        GFL_NetSetDisconnectError(0);
        work->counter = 0;
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitJingle);
    }
}

// Shows whether the friend was registered or updated
static void IrcBattleMatch_StateShowFriendResult(IrcBattleMatch *work) {
    IrcBattleMatchMessage *msg;

    if (work->friendResult != 0) {
        IrcBattleMatchMessage registered = { IRCMATCH_MESSAGE_FRIEND_REGISTERED };

        msg = &registered;
    } else {
        IrcBattleMatchMessage updated = { IRCMATCH_MESSAGE_FRIEND_UPDATED };

        msg = &updated;
    }
    IrcBattleMatch_ShowMessage(msg, work);
    IrcBattleMatch_ShowFriendCount(IRCMATCH_MESSAGE_FRIEND_COUNT, work);
    GFL_SoundSEPlay(SEQ_SE_FLD_124);
    NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_RESULT, IRCMATCH_TIMING_GROUP);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitResultSync);
}

// How many Pokémon the smaller of the first two parties can battle with
static int IrcBattleMatch_GetUsablePartySize(IrcBattleMatch *work) {
    int a = howManyPokesAreAbleToFight(work->param->parties[0]);
    int b = howManyPokesAreAbleToFight(work->param->parties[1]);

    if (a > b) {
        return b;
    }
    return a;
}

static void IrcBattleMatch_StateWaitPartySync(IrcBattleMatch *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_PARTY, IRCMATCH_TIMING_GROUP)) {
        switch (work->mode) {
        case IRCBATTLEMATCH_MODE_FRIEND:
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowFriendResult);
            return;
        case IRCBATTLEMATCH_MODE_SINGLE:
        case IRCBATTLEMATCH_MODE_DOUBLE:
        case IRCBATTLEMATCH_MODE_TRIPLE:
        case IRCBATTLEMATCH_MODE_ROTATION:
            PokemonParty_RecoverAll(work->param->parties[0]);
            PokemonParty_RecoverAll(work->param->parties[1]);
            switch (IrcBattleMatch_GetUsablePartySize(work)) {
            case 0:
                break;
            case 1:
                work->param->result = IRCBATTLEMATCH_MODE_SINGLE;
                break;
            case 2:
                if (work->param->result > IRCBATTLEMATCH_MODE_DOUBLE) {
                    work->param->result = IRCBATTLEMATCH_MODE_DOUBLE;
                }
                break;
            }
            IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
            break;
        }
        IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
    }
}

static void IrcBattleMatch_StateSendParty(IrcBattleMatch *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_ORDER, IRCMATCH_TIMING_GROUP)) {
        NetHandle *handle = NetHandle_GetOwn();

        if (GFL_NetSendCommandToMachine(handle, 0xff, IRCMATCH_COMMAND_PARTY, PokemonParty_GetSaveDataSize(),
                                        work->param->party, 0, FALSE, TRUE)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_PARTY, IRCMATCH_TIMING_GROUP);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitPartySync);
        }
    }
}

static void IrcBattleMatch_StateSendOrder(IrcBattleMatch *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_MAC, IRCMATCH_TIMING_GROUP)) {
        if (GFL_NetIsParent()) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), IRCMATCH_COMMAND_ORDER, sizeof(work->param->order),
                                   work->param->order)) {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_ORDER, IRCMATCH_TIMING_GROUP);
                IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendParty);
            }
        } else {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_ORDER, IRCMATCH_TIMING_GROUP);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendParty);
        }
    }
}

static void IrcBattleMatch_StateSendMac(IrcBattleMatch *work) {
    u8 mac[6];

    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_FRIEND_DATA, IRCMATCH_TIMING_GROUP)) {
        switch (work->mode) {
        case IRCBATTLEMATCH_MODE_MUSICAL_ARG0:
        case IRCBATTLEMATCH_MODE_MUSICAL_ARG1:
        case IRCBATTLEMATCH_MODE_BATTLE_SUBWAY:
            IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
            return;
        }
        OS_GetMacAddress(mac);
        if (GFL_NetSendCommand(NetHandle_GetOwn(), IRCMATCH_COMMAND_MAC, sizeof(mac), mac)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_MAC, IRCMATCH_TIMING_GROUP);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendOrder);
        }
    }
}

static void IrcBattleMatch_StateSendFriendData(IrcBattleMatch *work) {
    DWCFriendData data;

    if (work->mode == IRCBATTLEMATCH_MODE_FRIEND) {
        WifiList_CreateExchangeTokenFromUserData(&GameData_GetWifiList(work->param->gameData)->myUserData, &data);
        if (GFL_NetSendCommand(NetHandle_GetOwn(), IRCMATCH_COMMAND_FRIEND_DATA, sizeof(data), &data)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_FRIEND_DATA, IRCMATCH_TIMING_GROUP);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendMac);
            if (work->menu != NULL) {
                AppTaskMenu_Free(work->menu);
                work->menu = NULL;
            }
        }
    } else {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_FRIEND_DATA, IRCMATCH_TIMING_GROUP);
        if (work->menu != NULL) {
            AppTaskMenu_Free(work->menu);
            work->menu = NULL;
        }
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendMac);
    }
}

// Goes on to the Join Avenue exchange when everyone plays this game
static void IrcBattleMatch_StateCheckVersions(IrcBattleMatch *work) {
    int count;
    int i;
    BOOL allSameGame;

    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_PLAYER_INFO, IRCMATCH_TIMING_GROUP)) {
        count = GFL_NetGetNegotiatedCount();
        allSameGame = TRUE;
        if (work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG0 || work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG1) {
            allSameGame = FALSE;
        }
        for (i = 0; i < count; i++) {
            PlayerInfo *info = GameData_GetPlayerInfoByNetID(work->param->gameData, i);

            if (PlayerInfo_GetVersion(info) != VERSION_WHITE2 && PlayerInfo_GetVersion(info) != VERSION_BLACK2) {
                allSameGame = FALSE;
            }
        }
        if (allSameGame) {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendJoinAvenue);
            return;
        }
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendFriendData);
    }
}

static void IrcBattleMatch_StateSendPlayerInfo(IrcBattleMatch *work) {
    NetHandle *handle = NetHandle_GetOwn();
    u32 size = PlayerInfo_GetSize();

    if (GFL_NetSendCommand(handle, IRCMATCH_COMMAND_PLAYER_INFO, size, GetGameDataPlayerInfo(work->param->gameData))) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_PLAYER_INFO, IRCMATCH_TIMING_GROUP);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateCheckVersions);
    }
}

// The battles go on with the lowest mode of the two players
static void IrcBattleMatch_StateWaitModeSync(IrcBattleMatch *work) {
    u16 netId;

    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_MODE, IRCMATCH_TIMING_GROUP)) {
        netId = NetSystem_GetNetId();
        switch (work->mode) {
        case IRCBATTLEMATCH_MODE_SINGLE:
        case IRCBATTLEMATCH_MODE_DOUBLE:
        case IRCBATTLEMATCH_MODE_TRIPLE:
        case IRCBATTLEMATCH_MODE_ROTATION:
            if (work->mode > work->modes[1 - netId]) {
                work->param->result = work->modes[1 - netId];
            }
            break;
        }
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendPlayerInfo);
    }
}

// Shows the message that was on the screen again, with a Back button
static void IrcBattleMatch_StateReshowMessage(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg;

    IrcBattleMatch_FreeWindows(work);
    msg.messageId = work->currentMessageId;
    IrcBattleMatch_ShowMessage(&msg, work);
    IrcBattleMatch_CreateBackMenu(work, FALSE);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitStart);
}

static void IrcBattleMatch_StateQuitPromptAnswer(IrcBattleMatch *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 pos = AppTaskMenu_GetCursorPosition(work->menu);

        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        GFL_BGSystemQueueScriptLoad(6);
        if (pos == 0) {
            IrcBattleMatch_FreeWindows(work);
            IrcBattleMatch_Abort(work);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
        } else {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateReshowMessage);
        }
        IrcBattleMatch_DimBackground(work, FALSE);
    }
}

static void IrcBattleMatch_StateShowQuitPrompt(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_QUIT_CONFIRM };
    u32 currentMessageId = work->currentMessageId;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x180, 0x20, work->heapId);
    IrcBattleMatch_ShowMessage(&msg, work);
    work->currentMessageId = currentMessageId;
    IrcBattleMatch_CreateYesNoMenu(work);
    GFL_TextRndResetColorIndexLUT();
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateQuitPromptAnswer);
}

static void IrcBattleMatch_StateSendJoinAvenue(IrcBattleMatch *work) {
    JoinAvenuePerson_InitPlayer(&work->person, work->param->gameData);
    if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, IRCMATCH_COMMAND_JOIN_AVENUE, sizeof(work->person),
                                    &work->person, 1, FALSE, TRUE)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_JOIN_AVENUE, IRCMATCH_TIMING_GROUP);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitJoinAvenueSync);
    }
}

static void IrcBattleMatch_StateWaitJoinAvenueSync(IrcBattleMatch *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_JOIN_AVENUE, IRCMATCH_TIMING_GROUP)) {
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateSendFriendData);
    }
}

static void IrcBattleMatch_StateWaitStart(IrcBattleMatch *work) {
    if (work->menu != NULL) {
        if (AppTaskMenu_IsFlashFinished(work->menu)) {
            AppTaskMenu_GetCursorPosition(work->menu);
            AppTaskMenu_Free(work->menu);
            work->menu = NULL;
            GFL_BGSystemQueueScriptLoad(6);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowQuitPrompt);
            return;
        }
    } else {
        IrcBattleMatch_CreateBackMenu(work, FALSE);
        return;
    }
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), IRCMATCH_TIMING_COMMANDS, IRCMATCH_TIMING_GROUP)) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), IRCMATCH_COMMAND_MODE, sizeof(work->mode), &work->mode)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_MODE, IRCMATCH_TIMING_GROUP);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitModeSync);
        }
    }
}

static void IrcBattleMatch_StateRegisterCommands(IrcBattleMatch *work) {
    NetCommand_AddTable(IRCMATCH_COMMAND_MODE, sIrcBattleMatchCommands, IRCMATCH_COMMAND_COUNT, work);
    NetHandle_SendTimingPair(NetHandle_GetOwn(), IRCMATCH_TIMING_COMMANDS, IRCMATCH_TIMING_GROUP);
    GflNet_SetAutoExit(1);
    GFL_NetSetDisconnectError(1);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitStart);
}

// Called when the link is up: collects the MAC addresses of the players
static void IrcBattleMatch_OnMacsKnown(void *work_) {
    IrcBattleMatch *work = work_;
    int i;

    if (GFL_NetIsParent()) {
        for (i = 0; i < 4; i++) {
            GFL_NetIwGetCollectedMac(work->macs[i], i);
        }
    }
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateRegisterCommands);
}

// Called when the link goes up or down
static void IrcBattleMatch_OnLinkChanged(void *work_, BOOL linked) {
    IrcBattleMatch *work = work_;

    work->linked = linked;
    work->linkChanged = TRUE;
    work->linkChangePending = TRUE;
    if (work->mode == IRCBATTLEMATCH_MODE_MULTI && linked == FALSE) {
        work->messagePending = TRUE;
        work->bannerActive = TRUE;
    }
}

static const BGSystemVRAMConfig sIrcBattleMatchVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const BGSystemLCDConfig sIrcBattleMatchLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                            GX_BG0_AS_2D };

// clang-format off
static void IrcBattleMatch_SetupBGs(IrcBattleMatch *work) {
    GFL_BGSystemSetVRAMBanks(&sIrcBattleMatchVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sIrcBattleMatchLCDConfig);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    {
        BGSetup setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xd000),
                          GX_BG_CHARBASE(0x10000), 0x8000, GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemFillScriptArea(0, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(0);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xd800),
                          GX_BG_CHARBASE(0x10000), 0x8000, GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemFillScriptArea(1, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(1);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xe000),
                          GX_BG_CHARBASE(0x0), 0x8000, GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemFillScriptArea(4, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xe800),
                          GX_BG_CHARBASE(0x8000), 0x8000, GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(5);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf000),
                          GX_BG_CHARBASE(0x8000), 0x8000, GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemFillChar(6, 0, 1, 0);
        GFL_BGSystemFillScriptArea(6, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(6);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x10000), 0x8000, GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemFillScriptArea(7, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(7);
    }
}
// clang-format on

static void IrcBattleMatch_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

// A Yes and No menu
static void IrcBattleMatch_CreateYesNoMenu(IrcBattleMatch *work) {
    AppTaskMenuInit init;

    init.heapId = work->heapId;
    init.itemCount = 2;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 13;
    init.width = 13;
    init.height = 3;
    work->menuItems[0].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, IRCMATCH_MESSAGE_YES, work->menuItems[0].str);
    work->menuItems[0].color = 0x39e3;
    work->menuItems[1].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, IRCMATCH_MESSAGE_NUMBER, work->menuItems[1].str);
    work->menuItems[1].color = 0x39e3;
    work->menuItems[0].type = 0;
    work->menuItems[1].type = 0;
    work->menu = AppTaskMenu_Create(&init, work->menuResource);
    if (work->mode != IRCBATTLEMATCH_MODE_MUSICAL_ARG0 && work->mode != IRCBATTLEMATCH_MODE_MUSICAL_ARG1 &&
        work->mode != IRCBATTLEMATCH_MODE_BATTLE_SUBWAY) {
        AppTaskMenu_SetLocked(work->menu, TRUE);
    }
    GFL_StringBufFree(work->menuItems[0].str);
    GFL_StringBufFree(work->menuItems[1].str);
    IrcBattleMatch_DimBackground(work, TRUE);
}

// A Back button, with a Confirm button above it
static void IrcBattleMatch_CreateBackMenu(IrcBattleMatch *work, BOOL withConfirm) {
    AppTaskMenuInit init;

    init.heapId = work->heapId;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 13;
    init.height = 3;
    if (withConfirm) {
        init.itemCount = 2;
        init.items = work->menuItems;
        work->menuItems[0].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData, IRCMATCH_MESSAGE_CONFIRM, work->menuItems[0].str);
        work->menuItems[0].color = 0x39e3;
        work->menuItems[0].type = 0;
        work->menuItems[1].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData, IRCMATCH_MESSAGE_BACK, work->menuItems[1].str);
        work->menuItems[1].color = 0x39e3;
        work->menuItems[1].type = APP_TASKMENU_ITEM_RETURN;
        work->menu = AppTaskMenu_Create(&init, work->menuResource);
        GFL_StringBufFree(work->menuItems[0].str);
        GFL_StringBufFree(work->menuItems[1].str);
        work->backOnly = FALSE;
    } else {
        init.itemCount = 1;
        init.items = work->menuItems;
        work->menuItems[0].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData, IRCMATCH_MESSAGE_BACK, work->menuItems[0].str);
        work->menuItems[0].color = 0x39e3;
        work->menuItems[0].type = APP_TASKMENU_ITEM_RETURN;
        work->menu = AppTaskMenu_Create(&init, work->menuResource);
        GFL_StringBufFree(work->menuItems[0].str);
        work->backOnly = TRUE;
    }
    if (work->mode != IRCBATTLEMATCH_MODE_MUSICAL_ARG0 && work->mode != IRCBATTLEMATCH_MODE_MUSICAL_ARG1 &&
        work->mode != IRCBATTLEMATCH_MODE_BATTLE_SUBWAY) {
        AppTaskMenu_SetLocked(work->menu, TRUE);
    }
}

// Shows a message in the window at the top, which it makes if it has none
static void IrcBattleMatch_ShowMessage(IrcBattleMatchMessage *msg, IrcBattleMatch *work) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1a0, 0x20, work->heapId);
    if (work->messageWindow == NULL) {
        work->messageWindow = BmpWindow_CreateDynamic(5, 1, 1, 30, 5, 13, 0);
        BmpWindow_FlushMap(work->messageWindow);
        BmpWindow_DrawFrame(work->messageWindow, 0, CHAR_POSITION(work->windowFrameChars), 14);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0xff);
    work->currentMessageId = msg->messageId;
    GFL_MessageDataLoadStringBuffer(work->messageData, msg->messageId, work->stringBufferFormatted);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->messageWindow), 4, 4, work->stringBufferFormatted,
                                 work->font);
    BmpWindow_FlushChar(work->messageWindow);
}

// Shows how many friends the Friend Roster holds in the window below the message
static void IrcBattleMatch_ShowFriendCount(u32 messageId, IrcBattleMatch *work) {
    int count;

    if (work->countWindow == NULL) {
        work->countWindow = BmpWindow_CreateDynamic(5, 1, 8, 18, 4, 13, 0);
        BmpWindow_FlushMap(work->countWindow);
        BmpWindow_DrawFrame(work->countWindow, 0, CHAR_POSITION(work->windowFrameChars), 14);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(work->countWindow), 0xff);
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->stringBuffer);
    count = WifiList_CountFriends(GameData_GetWifiList(work->param->gameData));
    WordSetNumber(work->wordSet, 0, count, 2, 1, TRUE);
    WordSetNumber(work->wordSet, 1, 32, 2, 1, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBufferFormatted, work->stringBuffer);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->countWindow), 0, 2, work->stringBufferFormatted, work->font);
    BmpWindow_FlushChar(work->countWindow);
}

// Shows how many players have joined
static void IrcBattleMatch_ShowMemberCount(u32 messageId, IrcBattleMatch *work) {
    if (work->countWindow == NULL) {
        work->countWindow = BmpWindow_CreateDynamic(5, 1, 8, 23, 4, 13, 0);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(work->countWindow), 0xff);
    BmpWindow_FlushMap(work->countWindow);
    BmpWindow_FlushChar(work->countWindow);
    BmpWindow_DrawFrame(work->countWindow, 0, CHAR_POSITION(work->windowFrameChars), 14);
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->stringBuffer);
    WordSetNumber(work->wordSet, 0, GFL_NetIwGetLinkedCount(), 1, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBufferFormatted, work->stringBuffer);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->countWindow), 0, 2, work->stringBufferFormatted, work->font);
    BmpWindow_FlushChar(work->countWindow);
}

static void IrcBattleMatch_FreeWindows(IrcBattleMatch *work) {
    if (work->messageWindow != NULL) {
        BmpWindow_Free(work->messageWindow);
    }
    if (work->countWindow != NULL) {
        BmpWindow_Free(work->countWindow);
    }
    work->messageWindow = NULL;
    work->countWindow = NULL;
}

static void IrcBattleMatch_InitGraphics(IrcBattleMatch *work) {
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_TextRndInitColorIndexLUT();
}

static void IrcBattleMatch_FreeGraphics(IrcBattleMatch *work) {
    GFL_BGSystemFree();
    BmpWindow_FreeAllocator();
}

static void IrcBattleMatch_FreeActor(IrcBattleMatch *work, int slot) {
    if (work->actors[slot] != NULL) {
        CellActor_Delete(work->actors[slot]);
        work->actors[slot] = NULL;
    }
}

// Shows what to do for the mode
static void IrcBattleMatch_ShowConnectMessage(IrcBattleMatch *work) {
    if (work->connectDone == TRUE) {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_LEADER };

        IrcBattleMatch_ShowMessage(&msg, work);
    } else if (work->mode == IRCBATTLEMATCH_MODE_FRIEND) {
        if (WifiList_CountFriends(GameData_GetWifiList(work->param->gameData)) == WIFI_LIST_FRIEND_MAX) {
            IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_FRIEND_ROSTER_FULL };

            IrcBattleMatch_ShowMessage(&msg, work);
        } else {
            IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_FRIEND_CODE };

            IrcBattleMatch_ShowMessage(&msg, work);
            IrcBattleMatch_ShowFriendCount(IRCMATCH_MESSAGE_FRIEND_COUNT, work);
        }
    } else if (work->mode == IRCBATTLEMATCH_MODE_TRADE) {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_TRADE_PARTNER };

        IrcBattleMatch_ShowMessage(&msg, work);
    } else if (work->mode == IRCBATTLEMATCH_MODE_MULTI) {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_PARTNER };

        IrcBattleMatch_ShowMessage(&msg, work);
    } else if (work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG0) {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_ALL };

        IrcBattleMatch_ShowMessage(&msg, work);
        IrcBattleMatch_ShowMemberCount(IRCMATCH_MESSAGE_MEMBER_COUNT, work);
    } else if (work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG1) {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_SHOW_LEADER };

        IrcBattleMatch_ShowMessage(&msg, work);
    } else if (work->mode == IRCBATTLEMATCH_MODE_BATTLE_SUBWAY) {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_PLAY_FRIEND };

        IrcBattleMatch_ShowMessage(&msg, work);
    } else {
        IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_OPPONENTS };

        IrcBattleMatch_ShowMessage(&msg, work);
    }
}

static void IrcBattleMatch_InitScreen(IrcBattleMatch *work) {
    ArcTool *arc;
    int i;
    void *paletteFile;
    NNSG2dPaletteData *palette;

    GFL_TextRndResetColorIndexLUT();
    work->wordSet = GFL_WordSetSystemCreate(11, 200, work->heapId);
    IrcBattleMatch_InitGraphics(work);
    IrcBattleMatch_SetupBGs(work);
    work->stringBufferFormatted = GFL_StringBufCreate(200, work->heapId);
    work->stringBuffer = GFL_StringBufCreate(200, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_BATTLE_MENU, work->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRCBATTLE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 0, 0, work->heapId);
    work->bgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 6, 0, 0, FALSE, work->heapId);
    if (work->mode != IRCBATTLEMATCH_MODE_MULTI) {
        GFL_G2DIOLoadNSCRSync(arc, 13, 1, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    } else {
        GFL_G2DIOLoadNSCRSync(arc, 13, 0, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
        GFL_G2DIOLoadNSCRSync(arc, 14, 1, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    }
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 0, work->heapId);
    work->menuBgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 9, 4, 0, CHAR_POSITION(work->menuBgChars), 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    work->windowFrameChars = LoadCursorImageEndOfHeap(5, 14, 0, work->heapId);
    GFL_FadeSet(3, 16, 0, 2);
    IrcBattleMatch_ShowConnectMessage(work);
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sIrcBattleMatchVRAMConfig, work->heapId);
    work->actorUnit = CellActorUnit_Create(40, 0, work->heapId);
    work->vblankTcb = GFL_VBlankTCBAdd(IrcBattleMatch_VBlank, work, 0);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->menuResource = AppTaskMenuResource_Create(6, 9, work->font, work->printQueue, work->heapId);
    IrcBattleMatch_LoadActorResources(work);
    if (work->mode != IRCBATTLEMATCH_MODE_MULTI) {
        IrcBattleMatch_CreateActor(work, 57, 154, 2, 10);
        IrcBattleMatch_CreateActor(work, 128, 113, 4, 2);
        IrcBattleMatch_CreateActor(work, 200, 38, 0, 11);
        IrcBattleMatch_CreateActor(work, 128, 77, 5, 3);
    } else {
        IrcBattleMatch_CreateActor(work, 57, 154, 0, 4);
        IrcBattleMatch_CreateActor(work, 198, 154, 1, 5);
        IrcBattleMatch_CreateActor(work, 200, 38, 2, 6);
        IrcBattleMatch_CreateActor(work, 55, 38, 3, 7);
        IrcBattleMatch_CreateActor(work, 152, 146, 6, 0);
        IrcBattleMatch_CreateActor(work, 103, 146, 7, 1);
        IrcBattleMatch_CreateActor(work, 152, 46, 4, 0);
        IrcBattleMatch_CreateActor(work, 103, 46, 5, 1);
    }
    GFL_BGSystemSetEnabledBGsA(0x13);
    GFL_BGSystemSetEnabledBGsB(0x17);
    work->paletteHeapId = work->heapId;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRCBATTLE, work->paletteHeapId);
    paletteFile = GFL_G2DIOReadNCLRArc(arc, 2, &palette, work->paletteHeapId);
    MI_CpuCopy8(palette->pRawData, work->palettes, 0x120);
    for (i = 0; i < 9; i++) {
        MI_CpuCopy8(work->palettes[8 - i], work->palettes[9 + i], 0x20);
    }
    GFL_HeapFree(paletteFile);
    GFL_ArcToolFree(arc);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitFade);
}

static void IrcBattleMatch_StateWaitFade(IrcBattleMatch *work) {
    if (GFL_FadeIsRunning()) {
        if (work->mode == IRCBATTLEMATCH_MODE_FRIEND &&
            WifiList_CountFriends(GameData_GetWifiList(work->param->gameData)) == WIFI_LIST_FRIEND_MAX) {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitFriendFull);
            work->counter = 180;
            return;
        }
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateStartNet);
    }
}

// The commands' bases of the two modes of the musical
#define COMMAND_BASE_MUSICAL_ARG0 0x13
#define COMMAND_BASE_MUSICAL_ARG1 0x12

// Whether the commands' base is that of the musical, as a player of the other musical mode has
static BOOL IrcBattleMatch_IsSameMusicalGame(int a, int b) {
    if (a == COMMAND_BASE_MUSICAL_ARG0 && b == COMMAND_BASE_MUSICAL_ARG1) {
        return TRUE;
    }
    if (b == COMMAND_BASE_MUSICAL_ARG0 && a == COMMAND_BASE_MUSICAL_ARG1) {
        return TRUE;
    }
    return FALSE;
}

static void IrcBattleMatch_StateStartNet(IrcBattleMatch *work) {
    GFLNetInitData init = sIrcBattleMatchNetInit;

    init.bNetType = GFL_NET_TYPE_IRC_WIRELESS;
    switch (work->mode) {
    case IRCBATTLEMATCH_MODE_SINGLE:
    case IRCBATTLEMATCH_MODE_DOUBLE:
    case IRCBATTLEMATCH_MODE_TRIPLE:
    case IRCBATTLEMATCH_MODE_ROTATION:
        init.gameCommandBase = GFL_NET_GAME_COMMAND_IR_BATTLE;
        break;
    case IRCBATTLEMATCH_MODE_MULTI:
        init.gameCommandBase = 0x26;
        init.maxConnectNumber = 4;
        break;
    case IRCBATTLEMATCH_MODE_FRIEND:
        init.gameCommandBase = 0x1d;
        break;
    case IRCBATTLEMATCH_MODE_TRADE:
        init.gameCommandBase = 0x1c;
        break;
    case IRCBATTLEMATCH_MODE_BATTLE_SUBWAY:
        init.gameCommandBase = 0x2c;
        break;
    case IRCBATTLEMATCH_MODE_MUSICAL_ARG0:
        init.negotiationCommandBase = 0x11;
        init.gameCommandBase = COMMAND_BASE_MUSICAL_ARG0;
        init.bMPMode = TRUE;
        init.maxConnectNumber = work->param->musicalNetInit->maxConnectNumber;
        init.maxSendSize = work->param->musicalNetInit->maxSendSize;
        init.parentPacketSize = work->param->musicalNetInit->parentPacketSize;
        work->shownCount = -1;
        break;
    case IRCBATTLEMATCH_MODE_MUSICAL_ARG1:
        init.negotiationCommandBase = 0x11;
        init.gameCommandBase = COMMAND_BASE_MUSICAL_ARG1;
        init.bMPMode = TRUE;
        init.maxConnectNumber = work->param->musicalNetInit->maxConnectNumber;
        init.maxSendSize = work->param->musicalNetInit->maxSendSize;
        init.parentPacketSize = work->param->musicalNetInit->parentPacketSize;
        work->shownCount = -1;
        break;
    }
    GFL_NetInit(&init, NULL, work);
    switch (work->mode) {
    case IRCBATTLEMATCH_MODE_MUSICAL_ARG1:
        GFL_NetIwSetPeerFilter(IrcBattleMatch_IsSameMusicalGame);
        GFL_NetIwOverrideNetId(1);
        GFL_NetIwSetGameCommandBase(0x11);
        break;
    case IRCBATTLEMATCH_MODE_MUSICAL_ARG0:
        GFL_NetIwSetPeerFilter(IrcBattleMatch_IsSameMusicalGame);
        GFL_NetIwOverrideNetId(0);
        GFL_NetIwSetGameCommandBase(0x11);
        break;
    case IRCBATTLEMATCH_MODE_MULTI:
        GFL_NetIwSetGameCommandBase(GFL_NET_GAME_COMMAND_IR_MULTI_BATTLE);
        break;
    }
    IrcBattleMatch_CreateBackMenu(work, FALSE);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitNet);
}

static void IrcBattleMatch_FreeScreen(IrcBattleMatch *work) {
    GFL_TextRndResetColorIndexLUT();
    IrcBattleMatch_FreeWindows(work);
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeCharMemory(5, CHAR_POSITION(work->windowFrameChars), CHAR_SIZE(work->windowFrameChars));
    GFL_BGSystemReleaseBG(5);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
    GFL_StringBufFree(work->stringBuffer);
    GFL_StringBufFree(work->stringBufferFormatted);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    AppTaskMenuResource_Free(work->menuResource);
    IrcBattleMatch_FreeGraphics(work);
}

static void IrcBattleMatch_StateWaitNet(IrcBattleMatch *work) {
    if (GFL_NetIsInitialized() == TRUE) {
        switch (work->mode) {
        case IRCBATTLEMATCH_MODE_MUSICAL_ARG0:
        case IRCBATTLEMATCH_MODE_MUSICAL_ARG1:
            NetDevIrc_SetPeerFilter(IrcBattleMatch_IsSameMusicalGame);
            break;
        }
        GFL_NetIwChangeoverConnect(IrcBattleMatch_OnMacsKnown, IrcBattleMatch_OnLinkChanged,
                                   IrcBattleMatch_OnConnectDone);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateConnectLoop);
    }
}

// Shows the message that was on the screen again, after the quit prompt in the connecting screen
static void IrcBattleMatch_StateRestoreConnect(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg;

    IrcBattleMatch_FreeWindows(work);
    msg.messageId = work->currentMessageId;
    IrcBattleMatch_ShowMessage(&msg, work);
    if (work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG0 && work->shownCount > 0) {
        IrcBattleMatch_CreateBackMenu(work, TRUE);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateConnectLoop);
        return;
    }
    IrcBattleMatch_CreateBackMenu(work, FALSE);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateConnectLoop);
}

static void IrcBattleMatch_StateQuitAnswerConnect(IrcBattleMatch *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 pos = AppTaskMenu_GetCursorPosition(work->menu);

        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        GFL_BGSystemQueueScriptLoad(6);
        if (pos == 0) {
            IrcBattleMatch_FreeWindows(work);
            IrcBattleMatch_Abort(work);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
        } else {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateRestoreConnect);
        }
        IrcBattleMatch_DimBackground(work, FALSE);
    }
}

static void IrcBattleMatch_StateWaitBackWaiting(IrcBattleMatch *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        AppTaskMenu_GetCursorPosition(work->menu);
        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        GFL_BGSystemQueueScriptLoad(6);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowQuitPromptWaiting);
    }
}

static void IrcBattleMatch_StateWaitMembers(IrcBattleMatch *work) {
    if (GFL_NetIwFinishCollecting()) {
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitBackWaiting);
        return;
    }
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        AppTaskMenu_GetCursorPosition(work->menu);
        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        GFL_BGSystemQueueScriptLoad(6);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowQuitPromptWaiting);
    }
}

static void IrcBattleMatch_StateShowWaitMenu(IrcBattleMatch *work) {
    IrcBattleMatch_CreateBackMenu(work, FALSE);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitMembers);
}

static void IrcBattleMatch_StateRestoreAfterConfirm(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg = { work->currentMessageId };

    IrcBattleMatch_ShowMessage(&msg, work);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateConnectLoop);
    if (work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG0 && work->shownCount > 0) {
        IrcBattleMatch_CreateBackMenu(work, TRUE);
    } else {
        IrcBattleMatch_CreateBackMenu(work, FALSE);
    }
}

static void IrcBattleMatch_StateConfirmAnswer(IrcBattleMatch *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 pos = AppTaskMenu_GetCursorPosition(work->menu);

        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        if (pos == 0) {
            IrcBattleMatch_FreeWindows(work);
            GFL_BGSystemQueueScriptLoad(6);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowWaitMenu);
        } else {
            IrcBattleMatch_FreeWindows(work);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateRestoreAfterConfirm);
        }
    }
}

// Waits for a touch, then goes back to the infrared menu
static void IrcBattleMatch_StateWaitMismatchTouch(IrcBattleMatch *work) {
    if (GFL_HIDIsTouchPressed()) {
        IrcBattleMatch_Abort(work);
        work->param->result = IRCBATTLEMATCH_RESULT_BACK;
        IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
    }
}

static void IrcBattleMatch_StateShowQuitPromptConnect(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_QUIT_CONFIRM };
    u32 currentMessageId = work->currentMessageId;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x180, 0x20, work->heapId);
    IrcBattleMatch_ShowMessage(&msg, work);
    work->currentMessageId = currentMessageId;
    IrcBattleMatch_CreateYesNoMenu(work);
    GFL_TextRndResetColorIndexLUT();
    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateQuitAnswerConnect);
}

static void IrcBattleMatch_StateShowConfirmPrompt(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_MEMBERS_OK };
    u32 currentMessageId = work->currentMessageId;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x180, 0x20, work->heapId);
    IrcBattleMatch_ShowMessage(&msg, work);
    work->currentMessageId = currentMessageId;
    IrcBattleMatch_CreateYesNoMenu(work);
    GFL_TextRndResetColorIndexLUT();
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateConfirmAnswer);
}

static void IrcBattleMatch_StateWaitFriendFull(IrcBattleMatch *work) {
    work->counter--;
    if (work->counter == 0) {
        IrcBattleMatch_FreeWindows(work);
        IrcBattleMatch_Abort(work);
        IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
    }
}

static void IrcBattleMatch_StateShowWaitMessage(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg;

    IrcBattleMatch_FreeWindows(work);
    msg.messageId = IRCMATCH_MESSAGE_WAIT;
    IrcBattleMatch_ShowMessage(&msg, work);
    IrcBattleMatch_CreateBackMenu(work, FALSE);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitBackWaiting);
}

static void IrcBattleMatch_StateQuitAnswerWaiting(IrcBattleMatch *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 pos = AppTaskMenu_GetCursorPosition(work->menu);

        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        GFL_BGSystemQueueScriptLoad(6);
        if (pos == 0) {
            IrcBattleMatch_FreeWindows(work);
            IrcBattleMatch_Abort(work);
            IrcBattleMatch_SetState(work, IrcBattleMatch_StartWipeOut);
        } else {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowWaitMessage);
        }
        IrcBattleMatch_DimBackground(work, FALSE);
    }
}

static void IrcBattleMatch_StateShowQuitPromptWaiting(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_QUIT_CONFIRM };
    u32 currentMessageId = work->currentMessageId;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x180, 0x20, work->heapId);
    IrcBattleMatch_ShowMessage(&msg, work);
    work->currentMessageId = currentMessageId;
    IrcBattleMatch_CreateYesNoMenu(work);
    GFL_TextRndResetColorIndexLUT();
    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateQuitAnswerWaiting);
}

static void IrcBattleMatch_OnLeaderAnimEnd(u32 param, fx32 frame) {
    IrcBattleMatch *work = (IrcBattleMatch *)param;
    u16 sequence = CellActor_GetSequence(work->actors[0]);

    switch (sequence) {
    case 8:
        CellActor_SetSequence(work->actors[0], 11);
        IrcBattleMatch_SetActorPosition(work, 200, 38, 0);
        IrcBattleMatch_CreateActor(work, 128, 113, 4, 2);
        break;
    case 11:
        break;
    default:
        CellActor_SetSequence(work->actors[0], 8);
        break;
    }
}

static void IrcBattleMatch_OnPartnerAnimEnd(u32 param, fx32 frame) {
    IrcBattleMatch *work = (IrcBattleMatch *)param;
    u16 sequence = CellActor_GetSequence(work->actors[2]);

    switch (sequence) {
    case 9:
        CellActor_SetSequence(work->actors[2], 10);
        IrcBattleMatch_SetActorPosition(work, 57, 154, 2);
        IrcBattleMatch_CreateActor(work, 128, 77, 5, 3);
        break;
    case 10:
        break;
    default:
        CellActor_SetSequence(work->actors[2], 9);
        break;
    }
}

static void IrcBattleMatch_StateShowMismatch(IrcBattleMatch *work) {
    IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_MISMATCH };

    IrcBattleMatch_FreeWindows(work);
    IrcBattleMatch_ShowMessage(&msg, work);
    IrcBattleMatch_SetState(work, IrcBattleMatch_StateWaitMismatchTouch);
}

// Updates the infrared multi battle's screen when the link goes up or down
static void IrcBattleMatch_UpdateLinkChange(IrcBattleMatch *work) {
    CellActorCallback callback;

    IrcBattleMatch_FreeWindows(work);
    if (work->linkChanged == TRUE) {
        if (work->linked != 0) {
            IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_CONNECT_LEADER };

            IrcBattleMatch_ShowMessage(&msg, work);
        } else {
            IrcBattleMatchMessage msg = { IRCMATCH_MESSAGE_WAIT };

            IrcBattleMatch_ShowMessage(&msg, work);
            IrcBattleMatch_FreeActor(work, 0);
            IrcBattleMatch_FreeActor(work, 2);
        }
        IrcBattleMatch_FreeActor(work, 6);
        IrcBattleMatch_FreeActor(work, 7);
        IrcBattleMatch_FreeActor(work, 4);
        IrcBattleMatch_FreeActor(work, 5);
        IrcBattleMatch_FreeActor(work, 1);
        IrcBattleMatch_FreeActor(work, 3);
        if (work->linked != 0) {
            callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
            callback.param = (u32)work;
            callback.func = IrcBattleMatch_OnLeaderAnimEnd;
            CellActor_SetAnimCallback(work->actors[0], &callback);
            callback.func = IrcBattleMatch_OnPartnerAnimEnd;
            CellActor_SetAnimCallback(work->actors[2], &callback);
        }
        work->linkChanged = FALSE;
    }
    work->linkChangeFrames++;
    if (work->linkChangeFrames > 8 && work->palettePulse != 0) {
        work->linkChangePending = FALSE;
        GFL_BGSystemSetBGEnabled(1, FALSE);
    }
}

// The message the multi battle and the others show once the link is lost, by mode
// clang-format off
static IrcBattleMatchMessage sIrcBattleMatchWaitMessages[] = {
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_TRADE_STARTING },
    { IRCMATCH_MESSAGE_TRADE_STARTING },
    { IRCMATCH_MESSAGE_WAIT_MOMENT },
    { IRCMATCH_MESSAGE_WAIT_MOMENT },
    { IRCMATCH_MESSAGE_WAIT_MOMENT },
    { IRCMATCH_MESSAGE_BATTLE_STARTING },
    { IRCMATCH_MESSAGE_WAIT_MOMENT },
    { IRCMATCH_MESSAGE_WAIT_MOMENT },
};

// clang-format on

static void IrcBattleMatch_StateConnectLoop(IrcBattleMatch *work) {
    if (work->linkChangePending && work->mode == IRCBATTLEMATCH_MODE_MULTI) {
        IrcBattleMatch_UpdateLinkChange(work);
    } else if (work->bannerActive == TRUE && work->mode != IRCBATTLEMATCH_MODE_MUSICAL_ARG0) {
        if (work->messagePending == TRUE) {
            IrcBattleMatch_FreeWindows(work);
            IrcBattleMatch_ShowMessage(&sIrcBattleMatchWaitMessages[work->mode], work);
            IrcBattleMatch_FreeActor(work, 4);
            IrcBattleMatch_FreeActor(work, 5);
            work->messagePending = FALSE;
            if (work->actors[0] != NULL) {
                CellActor_SetAutoAnim(work->actors[0], FALSE);
                CellActor_SetAutoAnim(work->actors[2], FALSE);
            }
        }
        IrcBattleMatch_MoveActor(work, 0, -2, 0);
        IrcBattleMatch_MoveActor(work, 0, 2, 2);
        work->bannerFrames++;
        if (work->bannerFrames > 30) {
            if (work->actors[0] != NULL) {
                CellActor_SetVisible(work->actors[0], FALSE);
                CellActor_SetVisible(work->actors[2], FALSE);
            }
            work->bannerActive = FALSE;
        }
    }
    if (GFL_NetIsInitialized() && NetHandle_GetState(NetHandle_GetOwn()) == NET_HANDLE_STATE_REJECTED) {
        IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowMismatch);
        return;
    }
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 pos = AppTaskMenu_GetCursorPosition(work->menu);

        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
        GFL_BGSystemQueueScriptLoad(6);
        if (work->backOnly) {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowQuitPromptConnect);
        } else if (pos == 0) {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowConfirmPrompt);
        } else {
            IrcBattleMatch_SetState(work, IrcBattleMatch_StateShowQuitPromptConnect);
        }
    } else if (work->mode == IRCBATTLEMATCH_MODE_MUSICAL_ARG0) {
        if (work->shownCount != GFL_NetIwGetLinkedCount()) {
            IrcBattleMatch_ShowMemberCount(IRCMATCH_MESSAGE_MEMBER_COUNT, work);
            work->shownCount = GFL_NetIwGetLinkedCount();
        }
        if (work->shownCount > 0 && work->backOnly == TRUE) {
            AppTaskMenu_Free(work->menu);
            work->menu = NULL;
            IrcBattleMatch_CreateBackMenu(work, TRUE);
        }
    }
}

static BOOL IrcBattleMatch_Init(GameProc *proc, u32 *state, void *param, void *work_) {
    IrcBattleMatch *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_BATTLE_MENU, 0x20000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcBattleMatch), HEAPID_IRC_BATTLE_MENU);
    MI_CpuFill8(work, 0, sizeof(IrcBattleMatch));
    work->param = param;
    work->param->netError = FALSE;
    work->heapId = HEAPID_IRC_BATTLE_MENU;
    work->mode = work->param->result;
    work->paletteBackup = GFL_HeapAllocate(work->heapId, 0x200, FALSE, "ircbattlematch.c", 2946);
    IrcBattleMatch_InitScreen(work);
    GFL_NetIwFree();
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0x10, 3, 9, 14);
    return TRUE;
}

// Cycles the palette of BG 0 every eighth frame, and says when it is halfway
static inline BOOL IrcBattleMatch_CyclePalette(IrcBattleMatch *work) {
    if ((OS_GetVBlankCount() & 7) == 1) {
        GX_LoadBGPltt(work->palettes[work->paletteFrame], 0, 0x20);
        work->paletteFrame++;
        if (work->paletteFrame == 9) {
            return TRUE;
        }
        if (work->paletteFrame >= 18) {
            work->paletteFrame = 0;
        }
    }
    return FALSE;
}

static BOOL IrcBattleMatch_Main(GameProc *proc, u32 *state, void *param, void *work_) {
    IrcBattleMatch *work = work_;
    BOOL done = TRUE;
    IrcBattleMatchState stateFunction = work->state;
    work->palettePulse = IrcBattleMatch_CyclePalette(work);
    if (stateFunction != NULL) {
        stateFunction(work);
        if (work->state != NULL) {
            done = FALSE;
        }
    }
    if (work->menu != NULL) {
        AppTaskMenu_Update(work->menu);
    }
    if (work->taskWindow0 != NULL) {
        AppTaskMenuWindow_Update(work->taskWindow0);
    }
    if (work->taskWindow1 != NULL) {
        AppTaskMenuWindow_Update(work->taskWindow1);
    }
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->scrollY);
    work->scrollY--;
    CellActorSystem_Draw();
    PrintQueue_Main(work->printQueue);
    if (GFL_NetErrorCheck()) {
        GFL_NetErrorMarkShown();
        work->param->result = IRCBATTLEMATCH_RESULT_QUIT;
        done = TRUE;
        work->param->netError = TRUE;
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
    }
    return done;
}

static BOOL IrcBattleMatch_Exit(GameProc *proc, u32 *state, void *param, void *work_) {
    IrcBattleMatch *work = work_;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        NetCommand_RemoveTable(IRCMATCH_COMMAND_MODE);
    }
    if (work->menu != NULL) {
        AppTaskMenu_Free(work->menu);
    }
    if (work->taskWindow0 != NULL) {
        AppTaskMenuWindow_Free(work->taskWindow0);
    }
    if (work->taskWindow1 != NULL) {
        AppTaskMenuWindow_Free(work->taskWindow1);
    }
    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    GFL_HeapFree(work->paletteBackup);
    work->buttonManager = NULL;
    GFL_WordSetSystemFree(work->wordSet);
    IrcBattleMatch_FreeScreen(work);
    GFL_TCBRemove(work->vblankTcb);
    CellActorUnit_Delete(work->actorUnit);
    CellActorSystem_Delete();
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    if (work->extraTask != NULL) {
        GFL_TCBRemove(work->extraTask);
        work->extraTask = NULL;
        work->extraTaskArg = 0;
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_BATTLE_MENU);
    return TRUE;
}

const GameProcFunctions IRCBATTLEMATCH_PROC_FUNCTIONS = {
    IrcBattleMatch_Init,
    IrcBattleMatch_Main,
    IrcBattleMatch_Exit,
};
