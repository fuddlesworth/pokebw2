// The ROM names this file ctvt_talk.c.
#include "communication/xtransceiver/comm/comm_talk.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "communication/xtransceiver/comm/comm_camera.h"
#include "communication/xtransceiver/comm/comm_game.h"
#include "communication/xtransceiver/comm/comm_microphone.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "communication/xtransceiver/xtransceiver_ima_adpcm.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The Xtransceiver's talk mode: the video chat itself. The member who holds the talk button records their voice,
// which is sent in chunks and played on every machine, with its waveform drawn on the bottom screen. The parent can
// also invite the others to a minigame, or end the call

#define XTRANSCEIVER_COMM_TALK_SPEEDS 9
#define XTRANSCEIVER_COMM_TALK_SPEED_DEFAULT 4
#define XTRANSCEIVER_COMM_TALK_COOLDOWN 8

// The keys that hold the talk button
#define XTRANSCEIVER_COMM_TALK_KEYS (PAD_BUTTON_A | PAD_BUTTON_R)

// The sizes of a voice in bytes: it is sent in chunks, and its first chunk, the click of the microphone starting, is
// left out of the wave drawn, which leaves at most VOICE_MAX_SIZE of a recording. A type of its own, so that MWCC
// keeps the skipped size as a variable at the wave's two DrawWave calls
typedef enum {
    VOICE_CHUNK_SIZE = 0x800,
    VOICE_MAX_SIZE = 0xc000,
} XtransceiverCommTalkVoiceSize;

// The steps of the talk mode
typedef enum {
    TALK_STATE_FADE_IN,
    TALK_STATE_WAIT_FADE_IN,
    TALK_STATE_FADE_OUT_TO_GAME,
    TALK_STATE_FADE_OUT,
    TALK_STATE_WAIT_FADE_OUT,
    TALK_STATE_MAIN,
    TALK_STATE_REQUEST_TALK,
    TALK_STATE_WAIT_TALKER,
    TALK_STATE_RECORD,
    TALK_STATE_ASK_EXIT,
    TALK_STATE_EXIT_MENU,
    TALK_STATE_INVITE,
    TALK_STATE_SEND_INVITE,
    TALK_STATE_WAIT_ANSWERS,
    TALK_STATE_SEND_START,
    TALK_STATE_START_GAME,
    TALK_STATE_CANCEL_GAME,
    TALK_STATE_INVITED,
    TALK_STATE_INVITED_MENU,
    TALK_STATE_INVITED_WAIT,
    TALK_STATE_JOIN_GAME,
    TALK_STATE_REFUSED,
    TALK_STATE_GAME_CANCELLED,
    TALK_STATE_GAME_CANCELLED_SYNC,
    TALK_STATE_SEND_EXIT,
    TALK_STATE_WAIT_EXIT,
    TALK_STATE_DISCONNECTED,
    TALK_STATE_WAIT_DISCONNECTED,
    TALK_STATE_SEND_PARENT_EXIT,
    TALK_STATE_PARENT_LEFT,
    TALK_STATE_WAIT_PARENT_LEFT,
    TALK_STATE_SYNC_EXIT,
    TALK_STATE_WAIT_SYNC_EXIT,
    TALK_STATE_ALONE,
    TALK_STATE_WAIT_ALONE,
} XtransceiverCommTalkState;

// What the talk mode goes on to, in next
enum {
    TALK_NEXT_DRAW = 6,
    TALK_NEXT_GAME,
    TALK_NEXT_EXIT,
};

// The steps of recording, in next while recording
enum {
    RECORD_START,
    RECORD_RECORDING,
    RECORD_SENDING,
    RECORD_SEND_DONE,
    RECORD_WAIT_PLAY,
    RECORD_WAIT_PLAY_END,
};

// What the voice icon shows: the talk button free, the member's own voice recording, or the button not usable (another
// member talking, no microphone, nobody to talk to); VOICE_ICON_COUNT is none of them, so that the first is drawn
typedef enum {
    VOICE_ICON_READY,
    VOICE_ICON_TALKING,
    VOICE_ICON_BUSY,
    VOICE_ICON_COUNT,
} XtransceiverCommTalkVoiceIcon;

// Which of the speed buttons is touched: the ones that speed the voice up, or the ones that slow it down
enum {
    SPEED_TOUCH_UP,
    SPEED_TOUCH_DOWN,
};

// speedTouch when no speed button is held
#define SPEED_TOUCH_NONE 0xff

struct XtransceiverCommTalk {
    XtransceiverCommTalkState state;
    int next;
    BOOL waitSound;
    u8 requestCooldown;
    u8 speed;
    u8 speedTouch;
    u8 speedRepeat;
    XtransceiverCommMicrophone *mic;
    BOOL chunkPending;
    u8 chunk;
    void *voiceAlloc;
    XtransceiverCommVoicePacket *voicePacket;
    u8 *voiceData;
    BOOL messagePending;
    BmpWindow *waveWindow;
    u8 waveX;
    u8 waveY;
    BOOL flashing;
    u8 flashFrame;
    u16 flashPalette[16];
    u16 normalPalette[16];
    BmpWindow *messageWindow;
    AppTaskMenu *exitMenu;
    BOOL notifyExit;
    u16 waitFrames;
    BOOL waveShown;
    CellActor *speedCursor;
    CellActor *zoomButton;
    CellActor *talkButton;
    CellActor *exitButton;
    CellActor *voiceIcon;
    CellActor *gameButtons[2];
    XtransceiverCommTalkVoiceIcon voiceIconState;
    XtransceiverCommTalkVoiceIcon shownVoiceIconState;
    BmpWindow *gameWindow;
    BmpWindow *gameWindowSub;
    BOOL gameWindowPending;
    BOOL gameWindowSubPending;
    StringBuf *message;
    StringBuf *expanded;
    u16 messageFrames;
    AppTaskMenu *gameMenu;
    u16 countdown;
    u8 countdownFrames;
    u32 lastVBlank;
    // What the other members sent about a minigame
    BOOL gameInvited;
    BOOL gameCancelRequested;
    BOOL gameCancelled;
    BOOL gameStarting;
    BOOL gameStart;
    u8 joinedMask;
    u8 readyMask;
    BOOL notAlone;
    BOOL notAloneChanged;
    s8 newMembers;
};

static void XtransceiverCommTalk_UpdateMain(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_UpdateRecord(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_UpdateVoiceIcon(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_UpdateSpeed(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_DrawWaveLine(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u8 *pixels, u8 x0,
                                              u8 y0, u8 x1, u8 y1, u8 color);
static void XtransceiverCommTalk_PutWavePixel(u8 *pixels, u8 x, u8 y, u8 color);
static void XtransceiverCommTalk_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u32 messageId);
static void XtransceiverCommTalk_PrintCountdown(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u32 messageId,
                                                int count);
static void XtransceiverCommTalk_PrintGameMessage(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u32 messageId,
                                                  StringBuf *name, u16 frames);
static void XtransceiverCommTalk_AskExit(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_UpdateExitMenu(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static BOOL XtransceiverCommTalk_CheckDisconnect(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_ResetWave(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_DrawWave(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, const s16 *samples,
                                          u8 color, s32 pos, u16 size);
static BOOL XtransceiverCommTalk_IsTalkButtonTouched(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, BOOL held);
static void XtransceiverCommTalk_OpenGameWindow(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static void XtransceiverCommTalk_CloseGameWindow(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
static BOOL XtransceiverCommTalk_CheckGameCancel(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);

// The buttons of the bottom screen, declared in the order XtransceiverCommTalk_UpdateMain and
// XtransceiverCommTalk_UpdateSpeed test them, which is the order MWCC's size sort needs to lay them out as the ROM does
static const TouchRect sExitButtons[] = {
    { 0x08, 0x18, 0xb8, 0xe8 },
    { 0x18, 0x28, 0xb8, 0xf0 },
    { TOUCH_RECT_END },
};

static const TouchRect sGameButtons1[] = {
    { 0x28, 0x40, 0xc0, 0xff },
    { 0x40, 0x48, 0xc8, 0xff },
    { TOUCH_RECT_END },
};

static const TouchRect sGameButtons2[] = {
    { 0x48, 0x58, 0xc8, 0xff },
    { 0x58, 0x68, 0xd0, 0xff },
    { TOUCH_RECT_END },
};

static const TouchRect sZoomButtons[] = {
    { 0xa8, 0xc0, 0xe8, 0x00 },
    { 0x68, 0xa0, 0xd8, 0xff },
    { TOUCH_RECT_END },
};

static const TouchRect sSpeedButtons[] = {
    { 0x08, 0x28, 0x10, 0x48 },
    { 0x20, 0x4d, 0x00, 0x40 },
    { 0x4d, 0xa0, 0x00, 0x30 },
    { TOUCH_RECT_END },
};

// The masks that keep the other pixels of a byte of the waveform's 4bpp bitmap, and the pixel of each position
static const u16 sPixelMasks[] = { 0xfff0, 0xff0f, 0xf0ff, 0x0fff };

// How far the waveform may swing at the window's ends, so that it fits the rounded corners
static const u8 sWaveEdges[] = { 3, 7, 11, 14, 17, 21, 24, 32, 32 };

XtransceiverCommTalk *XtransceiverCommTalk_Create(CommXtransceiverWork *sys, HeapID heapId) {
    u8 i;
    XtransceiverCommTalk *talk = GFL_HeapAllocate(heapId, sizeof(XtransceiverCommTalk), TRUE, "ctvt_talk.c", 294);

    talk->mic = XtransceiverCommMicrophone_Create(heapId);
    talk->voiceAlloc = GFL_HeapAllocate(heapId, 0x808, TRUE, "ctvt_talk.c", 297);
    talk->voicePacket = talk->voiceAlloc;
    talk->voiceData = (u8 *)talk->voiceAlloc + 8;
    talk->speed = XTRANSCEIVER_COMM_TALK_SPEED_DEFAULT;
    MIi_CpuCopy16((void *)(HW_DB_BG_PLTT + 0x20), talk->normalPalette, sizeof(talk->normalPalette));
    for (i = 0; i < 16; i++) {
        talk->flashPalette[i] = 0x7fff;
    }
    return talk;
}

void XtransceiverCommTalk_Delete(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    GFL_HeapFree(talk->voicePacket);
    XtransceiverCommMicrophone_Delete(talk->mic);
    GFL_HeapFree(talk);
}

// The resources of the actors are the system's: characters, palette and cells
static inline void XtransceiverCommTalk_CreateActor(CommXtransceiverWork *sys, CellActor **actor, int chars,
                                                    int palette, int cells, const CellActorSetup *setup,
                                                    HeapID heapId) {
    *actor = CellActor_Create(CommXtransceiver_GetCellActorUnit(sys), CommXtransceiver_GetObjResource(sys, chars),
                              CommXtransceiver_GetObjResource(sys, palette),
                              CommXtransceiver_GetObjResource(sys, cells), setup, 1, heapId);
}

void XtransceiverCommTalk_Enter(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    ArcTool *arc = CommXtransceiver_GetArc(sys);
    CellActorSetup setup;
    u8 talker;

    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 17, 6, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 5, 0, 0x5000, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 15, 5, 0, 0, FALSE, heapId);
    G2x_SetBlendAlpha_((u32)&reg_G2S_DB_BLDCNT, 2, 0x14, 5, 15);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemLoadScript(5);

    setup.x = 128;
    setup.y = 96;
    setup.sequence = talk->speed + 25;
    setup.priority = 0;
    setup.bgPriority = 2;
    XtransceiverCommTalk_CreateActor(sys, &talk->speedCursor, 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(talk->speedCursor, TRUE);
    if (CommXtransceiver_GetViewSwapped(sys) == TRUE) {
        setup.sequence = 21;
    } else {
        setup.sequence = 22;
    }
    XtransceiverCommTalk_CreateActor(sys, &talk->zoomButton, 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(talk->zoomButton, TRUE);
    setup.sequence = 20;
    XtransceiverCommTalk_CreateActor(sys, &talk->exitButton, 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(talk->exitButton, TRUE);
    setup.sequence = 36;
    XtransceiverCommTalk_CreateActor(sys, &talk->gameButtons[0], 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(talk->gameButtons[0], TRUE);
    setup.sequence = 37;
    XtransceiverCommTalk_CreateActor(sys, &talk->gameButtons[1], 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(talk->gameButtons[1], TRUE);
    setup.sequence = 24;
    XtransceiverCommTalk_CreateActor(sys, &talk->voiceIcon, 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(talk->voiceIcon, TRUE);
    setup.x = 232;
    setup.y = 168;
    setup.sequence = 1;
    setup.priority = 0;
    setup.bgPriority = 0;
    XtransceiverCommTalk_CreateActor(sys, &talk->talkButton, 6, 2, 10, &setup, heapId);
    CellActor_SetVisible(talk->talkButton, TRUE);
    CellActor_SetAutoAnim(talk->talkButton, TRUE);

    talk->state = TALK_STATE_FADE_IN;
    talk->waitSound = FALSE;
    talk->voiceIconState = VOICE_ICON_READY;
    talk->shownVoiceIconState = VOICE_ICON_COUNT;
    talk->waveWindow = BmpWindow_CreateDynamic(4, 8, 3, 16, 8, 10, TRUE);
    talk->messageWindow = BmpWindow_CreateDynamic(4, 1, 1, 30, 4, 10, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->waveWindow), 0);
    BmpWindow_FlushMap(talk->waveWindow);
    BmpWindow_FlushChar(talk->waveWindow);
    talk->exitMenu = NULL;
    talk->notifyExit = FALSE;
    talk->messagePending = FALSE;
    GFL_BGSystemLoadScript(4);
    talk->flashFrame = 0;
    talk->waveShown = FALSE;
    talk->flashing = FALSE;
    talk->requestCooldown = 0;
    talk->gameWindow = BmpWindow_CreateDynamic(0, 1, 15, 30, 6, 10, TRUE);
    talk->gameWindowSub = BmpWindow_CreateDynamic(4, 1, 8, 30, 6, 10, TRUE);
    talk->message = GFL_StringBufCreate(109, heapId);
    talk->expanded = GFL_StringBufCreate(109, heapId);
    talker = XtransceiverCommComm_GetTalker(sys, CommXtransceiver_GetComm(sys));
    if (talker != XTRANSCEIVER_COMM_COMM_NONE) {
        CommXtransceiver_PlaceSlotMarker(sys, talker);
        talk->voiceIconState = VOICE_ICON_BUSY;
    }
    if (!XtransceiverCommMicrophone_IsReady(talk->mic)) {
        talk->voiceIconState = VOICE_ICON_BUSY;
    }
    if (CommXtransceiver_GetSelfIndex(sys) != 0 || CommXtransceiver_IsLaunchModeCall(sys) == TRUE ||
        talk->notAlone == TRUE) {
        CellActor_SetAnimFrame(talk->gameButtons[0], 1);
        CellActor_SetAnimFrame(talk->gameButtons[1], 1);
    }
}

static inline void XtransceiverCommTalk_ClearWindow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

void XtransceiverCommTalk_Leave(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    PrintQueue_Clear(CommXtransceiver_GetPrintQueue(sys));
    if (talk->exitMenu != NULL) {
        AppTaskMenu_Free(talk->exitMenu);
    }
    if (talk->gameMenu != NULL) {
        AppTaskMenu_Free(talk->gameMenu);
        talk->gameMenu = NULL;
    }
    XtransceiverCommTalk_ClearWindow(talk->waveWindow);
    XtransceiverCommTalk_ClearWindow(talk->messageWindow);
    BmpWindow_Free(talk->waveWindow);
    BmpWindow_Free(talk->messageWindow);
    GFL_StringBufFree(talk->expanded);
    GFL_StringBufFree(talk->message);
    XtransceiverCommTalk_ClearWindow(talk->gameWindow);
    XtransceiverCommTalk_ClearWindow(talk->gameWindowSub);
    BmpWindow_Free(talk->gameWindow);
    BmpWindow_Free(talk->gameWindowSub);
    CellActor_Delete(talk->talkButton);
    CellActor_Delete(talk->voiceIcon);
    CellActor_Delete(talk->exitButton);
    CellActor_Delete(talk->gameButtons[0]);
    CellActor_Delete(talk->gameButtons[1]);
    CellActor_Delete(talk->zoomButton);
    CellActor_Delete(talk->speedCursor);
    GFL_BGSystemClearScript(6);
    GFL_BGSystemLoadScript(6);
    reg_G2S_DB_BLDCNT = 0;
}

int XtransceiverCommTalk_Main(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    // The fades' steps and frames per step, read as immediates. A function-local static const is emitted even when
    // its reads fold: these two are the bytes 06 01 at the head of the file's .rodata, which nothing points to. That
    // they are these calls' is inferred from their arguments
    static const u8 wipeDivision = 6;
    static const u8 wipeSync = 1;
    HeapID heapId = CommXtransceiver_GetHeapId(sys);

    switch (talk->state) {
    case TALK_STATE_FADE_IN:
        if (CommXtransceiver_GetFadeInBoth(sys) == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, wipeDivision, wipeSync, heapId);
        } else {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, wipeDivision, wipeSync, heapId);
        }
        talk->state = TALK_STATE_WAIT_FADE_IN;
        break;
    case TALK_STATE_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            talk->state = TALK_STATE_MAIN;
        }
        break;
    case TALK_STATE_FADE_OUT_TO_GAME:
        GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, wipeDivision, wipeSync, heapId);
        CommXtransceiver_SetFadeInBoth(sys, FALSE);
        talk->state = TALK_STATE_WAIT_FADE_OUT;
        break;
    case TALK_STATE_FADE_OUT: {
        XtransceiverCommCamera *camera;

        if (talk->next == TALK_NEXT_DRAW && CellActor_IsAnimActive(talk->exitButton) == TRUE) {
            break;
        }
        camera = CommXtransceiver_GetCamera(sys);
        if (talk->waitSound && XtransceiverCommCamera_IsSoundDone(sys, camera) != TRUE) {
            break;
        }
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, wipeDivision, wipeSync, heapId);
        CommXtransceiver_SetFadeInBoth(sys, TRUE);
        talk->state = TALK_STATE_WAIT_FADE_OUT;
        break;
    }
    case TALK_STATE_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            if (talk->next == TALK_NEXT_DRAW) {
                return COMM_XTRANSCEIVER_MODE_DRAW;
            }
            if (talk->next == TALK_NEXT_GAME) {
                return COMM_XTRANSCEIVER_MODE_GAME;
            }
            return COMM_XTRANSCEIVER_MODE_EXIT;
        }
        break;
    case TALK_STATE_MAIN:
        XtransceiverCommTalk_UpdateMain(sys, talk);
        break;
    case TALK_STATE_REQUEST_TALK:
        if (XtransceiverCommTalk_CheckDisconnect(sys, talk)) {
            break;
        }
        if (XtransceiverCommTalk_IsTalkButtonTouched(sys, talk, TRUE) == TRUE ||
            (GCTX_HIDGetHeldKeys() & XTRANSCEIVER_COMM_TALK_KEYS)) {
            if (XtransceiverCommComm_SendPacket(sys, CommXtransceiver_GetComm(sys),
                                                XTRANSCEIVER_COMM_PACKET_REQUEST_TALK, 0) == TRUE) {
                talk->state = TALK_STATE_WAIT_TALKER;
            }
        } else {
            talk->state = TALK_STATE_MAIN;
        }
        break;
    case TALK_STATE_WAIT_TALKER: {
        XtransceiverCommComm *comm;
        u8 talker, self;

        if (XtransceiverCommTalk_CheckDisconnect(sys, talk)) {
            break;
        }
        comm = CommXtransceiver_GetComm(sys);
        talker = XtransceiverCommComm_GetTalker(sys, comm);
        self = XtransceiverCommComm_GetSelfNetId(sys, comm);
        if (XtransceiverCommTalk_IsTalkButtonTouched(sys, talk, TRUE) == TRUE ||
            (GCTX_HIDGetHeldKeys() & XTRANSCEIVER_COMM_TALK_KEYS)) {
            if (talker == XTRANSCEIVER_COMM_COMM_NONE) {
                break;
            }
            if (talker == self) {
                talk->state = TALK_STATE_RECORD;
                talk->next = RECORD_START;
            } else {
                talk->state = TALK_STATE_MAIN;
            }
        } else {
            talk->state = TALK_STATE_MAIN;
        }
        break;
    }
    case TALK_STATE_RECORD:
        XtransceiverCommTalk_UpdateRecord(sys, talk);
        break;
    case TALK_STATE_ASK_EXIT:
        XtransceiverCommTalk_AskExit(sys, talk);
        break;
    case TALK_STATE_EXIT_MENU:
        XtransceiverCommTalk_UpdateExitMenu(sys, talk);
        break;
    case TALK_STATE_INVITE:
        XtransceiverCommComm_ScanInvited(sys, CommXtransceiver_GetComm(sys));
        talk->state = TALK_STATE_SEND_INVITE;
        break;
    case TALK_STATE_SEND_INVITE:
        if (!XtransceiverCommTalk_CheckGameCancel(sys, talk) &&
            XtransceiverCommComm_SendPacket(sys, CommXtransceiver_GetComm(sys), XTRANSCEIVER_COMM_PACKET_GAME_INVITE,
                                            XtransceiverCommGame_GetType(CommXtransceiver_GetGame(sys))) == TRUE) {
            talk->state = TALK_STATE_WAIT_ANSWERS;
            XtransceiverCommTalk_PrintGameMessage(sys, talk, 45, NULL, 0);
            talk->gameMenu = CommXtransceiver_OpenCancelMenu(sys, 24, 15);
        }
        break;
    case TALK_STATE_WAIT_ANSWERS: {
        XtransceiverCommComm *comm;

        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        comm = CommXtransceiver_GetComm(sys);
        XtransceiverCommComm_SendPacketAll(sys, comm, XTRANSCEIVER_COMM_PACKET_GAME_INVITE,
                                           XtransceiverCommGame_GetType(CommXtransceiver_GetGame(sys)));
        AppTaskMenu_Update(talk->gameMenu);
        if (AppTaskMenu_IsFlashFinished(talk->gameMenu) == TRUE) {
            if (AppTaskMenu_GetCursorPosition(talk->gameMenu) == 0) {
                talk->state = TALK_STATE_CANCEL_GAME;
            }
            AppTaskMenu_Free(talk->gameMenu);
            talk->gameMenu = NULL;
        } else if (AppTaskMenu_IsDecided(talk->gameMenu) == TRUE) {
            break;
        }
        if (XtransceiverCommTalk_AreAllJoined(sys, talk)) {
            u8 sent[4];
            u8 order[4];
            u8 i;

            for (i = 0; i < 4; i++) {
                order[i] = i;
            }
            for (i = 0; i < 10; i++) {
                u8 a = GFL_RandomMTRange(4);
                u8 b = GFL_RandomMTRange(4);
                u8 swap = order[a];

                order[a] = order[b];
                order[b] = swap;
            }
            for (i = 0; i < 4; i++) {
                sent[i] = order[i];
            }
            XtransceiverCommComm_ScanNone(sys, comm);
            if (XtransceiverCommComm_SendPacketData(sys, comm, XTRANSCEIVER_COMM_PACKET_GAME_STARTING, sent) == TRUE) {
                talk->state = TALK_STATE_SEND_START;
            }
        }
        if (talk->countdown != 0) {
            u32 now = OS_GetVBlankCount();

            talk->countdownFrames += (u8)(now - talk->lastVBlank);
            talk->lastVBlank = now;
            if (talk->countdownFrames > 60) {
                talk->countdownFrames = 0;
                if (talk->gameWindowPending == FALSE && talk->gameWindowSubPending == FALSE) {
                    talk->countdown--;
                    XtransceiverCommTalk_PrintCountdown(sys, talk, 43, talk->countdown);
                }
                if (talk->countdown == 0) {
                    talk->state = TALK_STATE_CANCEL_GAME;
                }
            }
        }
        break;
    }
    case TALK_STATE_SEND_START: {
        XtransceiverCommComm *comm;

        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        comm = CommXtransceiver_GetComm(sys);
        if (XtransceiverCommTalk_AreAllReady(sys, talk) &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_GAME_START, 0) == TRUE) {
            talk->state = TALK_STATE_START_GAME;
        }
        break;
    }
    case TALK_STATE_START_GAME: {
        XtransceiverCommCommBeacon *beacon;
        u8 i, j;

        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        beacon = XtransceiverCommComm_GetBeacon(sys, CommXtransceiver_GetComm(sys));
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 6; j++) {
                beacon->inviteMacs[i][j] = 0xff;
            }
        }
        beacon->inviteOnly = FALSE;
        talk->state = TALK_STATE_FADE_OUT;
        talk->next = TALK_NEXT_GAME;
        break;
    }
    case TALK_STATE_CANCEL_GAME:
        if (XtransceiverCommComm_SendPacket(sys, CommXtransceiver_GetComm(sys), XTRANSCEIVER_COMM_PACKET_GAME_CANCEL,
                                            0) == TRUE) {
            talk->state = TALK_STATE_GAME_CANCELLED;
            XtransceiverCommTalk_PrintGameMessage(sys, talk, 46, NULL, 120);
        }
        BmpWindow_ClearFrame(talk->gameWindow, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(talk->gameWindow), 15);
        BmpWindow_ClearScreen(talk->gameWindow);
        GFL_BGSystemLoadScript(0);
        talk->gameWindowPending = FALSE;
        if (talk->gameMenu != NULL) {
            AppTaskMenu_Free(talk->gameMenu);
            talk->gameMenu = NULL;
        }
        break;
    case TALK_STATE_INVITED: {
        StringBuf *name;

        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        name = copyTrainerNameToNewStringBuffer(
            (const u16 *)XtransceiverCommComm_GetMemberInfo(sys, CommXtransceiver_GetComm(sys), 0)->playerInfo, heapId);
        XtransceiverCommTalk_PrintGameMessage(sys, talk, 47, name, 0);
        GFL_StringBufFree(name);
        talk->exitMenu = CommXtransceiver_OpenConfirmMenuAt(sys, 24, 15);
        talk->state = TALK_STATE_INVITED_MENU;
        break;
    }
    case TALK_STATE_INVITED_MENU:
        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        AppTaskMenu_Update(talk->exitMenu);
        if (AppTaskMenu_IsFlashFinished(talk->exitMenu) != TRUE) {
            break;
        }
        if (AppTaskMenu_GetCursorPosition(talk->exitMenu) == 0) {
            talk->state = TALK_STATE_INVITED_WAIT;
            XtransceiverCommTalk_PrintGameMessage(sys, talk, 45, NULL, 0);
            talk->gameMenu = CommXtransceiver_OpenCancelMenu(sys, 24, 15);
        } else {
            talk->state = TALK_STATE_REFUSED;
            XtransceiverCommTalk_PrintGameMessage(sys, talk, 48, NULL, 120);
        }
        AppTaskMenu_Free(talk->exitMenu);
        talk->exitMenu = NULL;
        break;
    case TALK_STATE_INVITED_WAIT: {
        XtransceiverCommComm *comm;

        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        comm = CommXtransceiver_GetComm(sys);
        AppTaskMenu_Update(talk->gameMenu);
        if (AppTaskMenu_IsFlashFinished(talk->gameMenu) == TRUE) {
            if (AppTaskMenu_GetCursorPosition(talk->gameMenu) == 0) {
                talk->state = TALK_STATE_REFUSED;
                XtransceiverCommTalk_PrintGameMessage(sys, talk, 46, NULL, 120);
            }
            AppTaskMenu_Free(talk->gameMenu);
            talk->gameMenu = NULL;
        } else if (AppTaskMenu_IsDecided(talk->gameMenu) == FALSE) {
            XtransceiverCommComm_SendPacketAll(sys, comm, XTRANSCEIVER_COMM_PACKET_GAME_JOIN, 0);
            if (talk->gameStarting == TRUE) {
                talk->gameStarting = FALSE;
                talk->state = TALK_STATE_JOIN_GAME;
            }
        }
        break;
    }
    case TALK_STATE_JOIN_GAME:
        if (XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            break;
        }
        XtransceiverCommComm_SendPacketAll(sys, CommXtransceiver_GetComm(sys), XTRANSCEIVER_COMM_PACKET_GAME_READY, 0);
        if (talk->gameStart == TRUE) {
            talk->gameStart = FALSE;
            talk->state = TALK_STATE_FADE_OUT;
            talk->next = TALK_NEXT_GAME;
        }
        break;
    case TALK_STATE_REFUSED:
        if (talk->messageFrames != 0) {
            talk->messageFrames--;
        }
        if (talk->messageFrames == 0 && !XtransceiverCommTalk_CheckGameCancel(sys, talk)) {
            XtransceiverCommComm_SendPacketAll(sys, CommXtransceiver_GetComm(sys),
                                               XTRANSCEIVER_COMM_PACKET_GAME_CANCEL_REQUEST, 0);
        }
        break;
    case TALK_STATE_GAME_CANCELLED:
        if (talk->messageFrames != 0) {
            talk->messageFrames--;
        }
        if (talk->messageFrames == 0) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 10, 32);
            talk->state = TALK_STATE_GAME_CANCELLED_SYNC;
        }
        break;
    case TALK_STATE_GAME_CANCELLED_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 10, 32) == TRUE) {
            XtransceiverCommTalk_CloseGameWindow(sys, talk);
        }
        break;
    case TALK_STATE_SEND_EXIT:
        if (XtransceiverCommComm_SendPacket(sys, CommXtransceiver_GetComm(sys), XTRANSCEIVER_COMM_PACKET_EXIT, 0) ==
            TRUE) {
            talk->state = TALK_STATE_WAIT_EXIT;
        }
        // fallthrough
    case TALK_STATE_WAIT_EXIT:
        if (CommXtransceiver_GetMemberCount(sys) <= 1) {
            XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

            talk->next = TALK_NEXT_EXIT;
            talk->state = TALK_STATE_FADE_OUT;
            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_StopCamera(sys, camera);
            XtransceiverCommCamera_EndRecording(sys, camera);
            talk->waitSound = TRUE;
        }
        break;
    case TALK_STATE_DISCONNECTED:
        XtransceiverCommComm_Disconnect(sys, CommXtransceiver_GetComm(sys));
        CommXtransceiver_SetEnding(sys, TRUE);
        XtransceiverCommTalk_PrintMessage(sys, talk, 36);
        talk->state = TALK_STATE_WAIT_DISCONNECTED;
        XtransceiverCommCamera_EndRecording(sys, CommXtransceiver_GetCamera(sys));
        talk->waitSound = TRUE;
        break;
    case TALK_STATE_WAIT_DISCONNECTED:
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            talk->next = TALK_NEXT_EXIT;
            talk->state = TALK_STATE_FADE_OUT;
            XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
            talk->waitSound = TRUE;
        }
        break;
    case TALK_STATE_SEND_PARENT_EXIT:
        if (XtransceiverCommComm_SendPacket(sys, CommXtransceiver_GetComm(sys), XTRANSCEIVER_COMM_PACKET_EXIT, 0) ==
            TRUE) {
            XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_EndRecording(sys, camera);
            talk->state = TALK_STATE_SYNC_EXIT;
        }
        break;
    case TALK_STATE_PARENT_LEFT:
        XtransceiverCommComm_Disconnect(sys, CommXtransceiver_GetComm(sys));
        XtransceiverCommTalk_PrintMessage(sys, talk, 37);
        talk->state = TALK_STATE_WAIT_PARENT_LEFT;
        talk->waitFrames = 0;
        CommXtransceiver_SetEnding(sys, TRUE);
        XtransceiverCommCamera_EndRecording(sys, CommXtransceiver_GetCamera(sys));
        talk->waitSound = TRUE;
        break;
    case TALK_STATE_WAIT_PARENT_LEFT:
        talk->waitFrames++;
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) ||
            talk->waitFrames >= 300) {
            talk->state = TALK_STATE_SYNC_EXIT;
        }
        break;
    case TALK_STATE_SYNC_EXIT:
        XtransceiverCommComm_StartSync(sys, CommXtransceiver_GetComm(sys), 47);
        talk->state = TALK_STATE_WAIT_SYNC_EXIT;
        break;
    case TALK_STATE_WAIT_SYNC_EXIT:
        if (XtransceiverCommComm_IsSynced(sys, CommXtransceiver_GetComm(sys), 47) == TRUE) {
            talk->next = TALK_NEXT_EXIT;
            talk->state = TALK_STATE_FADE_OUT;
            CommXtransceiver_DeleteTimeIcon(sys);
            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
            talk->waitSound = TRUE;
        }
        break;
    case TALK_STATE_ALONE:
        XtransceiverCommComm_Disconnect(sys, CommXtransceiver_GetComm(sys));
        XtransceiverCommTalk_PrintMessage(sys, talk, 38);
        talk->state = TALK_STATE_WAIT_ALONE;
        CommXtransceiver_SetEnding(sys, TRUE);
        XtransceiverCommCamera_EndRecording(sys, CommXtransceiver_GetCamera(sys));
        talk->waitSound = TRUE;
        break;
    case TALK_STATE_WAIT_ALONE:
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            talk->next = TALK_NEXT_EXIT;
            talk->state = TALK_STATE_FADE_OUT;
            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
            talk->waitSound = TRUE;
        }
        break;
    }

    XtransceiverCommTalk_UpdateVoiceIcon(sys, talk);
    XtransceiverCommMicrophone_Update(talk->mic);
    if (talk->messagePending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(talk->messageWindow))) {
            BmpWindow_FlushChar(talk->messageWindow);
            BmpWindow_FlushMap(talk->messageWindow);
            GFL_BGSystemLoadScript(4);
            talk->messagePending = FALSE;
            if (talk->notifyExit == TRUE) {
                talk->notifyExit = FALSE;
                CommXtransceiver_CreateTimeIcon(sys, talk->messageWindow);
            }
        }
    }
    if (talk->gameWindowPending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(talk->gameWindow))) {
            BmpWindow_DrawFrame(talk->gameWindow, 1, 0x200, 9);
            BmpWindow_FlushChar(talk->gameWindow);
            BmpWindow_FlushMap(talk->gameWindow);
            GFL_BGSystemLoadScript(0);
            talk->gameWindowPending = FALSE;
        }
    }
    if (talk->gameWindowSubPending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(talk->gameWindowSub))) {
            BmpWindow_FlushChar(talk->gameWindowSub);
            BmpWindow_FlushMap(talk->gameWindowSub);
            GFL_BGSystemLoadScript(4);
            talk->gameWindowSubPending = FALSE;
        }
    }
    if (talk->flashing == TRUE) {
        talk->flashFrame++;
        if (talk->flashFrame > 6) {
            talk->flashing = FALSE;
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 32, talk->normalPalette, 32);
        } else if (talk->flashFrame % 12 < 6) {
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 32, talk->flashPalette, 32);
        } else {
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 32, talk->normalPalette, 32);
        }
    }
    if (talk->waveShown == FALSE && talk->state != TALK_STATE_RECORD && talk->state < TALK_STATE_SEND_EXIT &&
        XtransceiverCommMicrophone_IsPlaying(talk->mic) == TRUE) {
        XtransceiverCommTalk_ResetWave(sys, talk);
        talk->waveShown = TRUE;
    }
    if (talk->waveShown == TRUE) {
        if (XtransceiverCommMicrophone_IsPlaying(talk->mic) == FALSE) {
            talk->waveShown = FALSE;
            GFL_BitmapFill(BmpWindow_GetBitmap(talk->waveWindow), 0);
            BmpWindow_FlushChar(talk->waveWindow);
        } else {
            XtransceiverCommVoicePacket *packet =
                XtransceiverCommComm_GetVoicePacket(sys, CommXtransceiver_GetComm(sys));
            int frames = XtransceiverCommMicrophone_GetPlayFrames(talk->mic);
            u16 length = XtransceiverCommMicrophone_GetPlayLength(talk->mic);
            u32 size = XtransceiverCommMicrophone_GetPlaySize(talk->mic);
            XtransceiverCommTalkVoiceSize skipped = VOICE_CHUNK_SIZE;

            if (frames > length) {
                frames = length;
            }
            XtransceiverCommTalk_DrawWave(sys, talk, (const s16 *)((u8 *)packet + skipped), 3, size * frames / length,
                                          size);
        }
    }
    if (CellActor_IsAnimActive(talk->talkButton) == FALSE) {
        if (talk->state == TALK_STATE_EXIT_MENU) {
            CellActor_SetSequence(talk->talkButton, 15);
        } else {
            CellActor_SetSequence(talk->talkButton, 1);
        }
    }
    return COMM_XTRANSCEIVER_MODE_TALK;
}

void XtransceiverCommTalk_Draw(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    XtransceiverCommMicrophone_Draw(talk->mic);
}

static void XtransceiverCommTalk_UpdateMain(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
    u8 memberCount = CommXtransceiver_GetMemberCount(sys);
    s32 hit;

    if (XtransceiverCommTalk_CheckDisconnect(sys, talk) == TRUE) {
        return;
    }
    if (talk->state <= TALK_STATE_RECORD && CommXtransceiver_GetViewSwapped(sys) == FALSE) {
        XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

        if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_NONE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_SEPIA01);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_MONO);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_NEGATIVE);
        }
    }

    if (memberCount == 1 || !XtransceiverCommMicrophone_IsReady(talk->mic)) {
        talk->voiceIconState = VOICE_ICON_BUSY;
    } else {
        u8 self = XtransceiverCommComm_GetSelfNetId(sys, comm);
        u8 talker = XtransceiverCommComm_GetTalker(sys, comm);

        if (talker != XTRANSCEIVER_COMM_COMM_NONE) {
            if (talker == self) {
                if (talk->requestCooldown != 0) {
                    talk->requestCooldown--;
                } else if (XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_TALK_DONE, 0) == TRUE) {
                    talk->requestCooldown = XTRANSCEIVER_COMM_TALK_COOLDOWN;
                }
            }
            talk->voiceIconState = VOICE_ICON_BUSY;
        } else {
            BOOL touched = XtransceiverCommTalk_IsTalkButtonTouched(sys, talk, FALSE);

            if ((GCTX_HIDGetPressedKeys() & XTRANSCEIVER_COMM_TALK_KEYS) || touched == TRUE) {
                talk->state = TALK_STATE_REQUEST_TALK;
                GFL_SoundSEPlay(SEQ_SE_SYS_45);
                talk->flashing = TRUE;
                talk->flashFrame = 0;
            }
            talk->voiceIconState = VOICE_ICON_READY;
        }
    }

    if (talk->state == TALK_STATE_MAIN) {
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) ||
            GFL_HIDGetTouchPressedRect(sExitButtons) != TOUCH_RECT_NONE) {
            talk->state = TALK_STATE_FADE_OUT;
            talk->next = TALK_NEXT_DRAW;
            CellActor_SetSequence(talk->exitButton, 20);
            CellActor_SetAutoAnim(talk->exitButton, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
        }
    }
    if (talk->state == TALK_STATE_MAIN) {
        if (CommXtransceiver_GetSelfIndex(sys) == 0 && CommXtransceiver_IsLaunchModeCall(sys) == FALSE &&
            GFL_HIDGetTouchPressedRect(sGameButtons1) != TOUCH_RECT_NONE && talk->notAlone == FALSE) {
            XtransceiverCommGame_SetType(CommXtransceiver_GetGame(sys), 0);
            XtransceiverCommTalk_OpenGameWindow(sys, talk);
            talk->state = TALK_STATE_INVITE;
            CellActor_SetSequence(talk->gameButtons[0], 36);
            CellActor_SetAutoAnim(talk->gameButtons[0], TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
        }
        if (CommXtransceiver_GetSelfIndex(sys) == 0 && CommXtransceiver_IsLaunchModeCall(sys) == FALSE &&
            GFL_HIDGetTouchPressedRect(sGameButtons2) != TOUCH_RECT_NONE && talk->notAlone == FALSE) {
            XtransceiverCommGame_SetType(CommXtransceiver_GetGame(sys), 1);
            XtransceiverCommTalk_OpenGameWindow(sys, talk);
            talk->state = TALK_STATE_INVITE;
            CellActor_SetSequence(talk->gameButtons[1], 37);
            CellActor_SetAutoAnim(talk->gameButtons[1], TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
        }
        if (talk->gameInvited == TRUE) {
            XtransceiverCommTalk_OpenGameWindow(sys, talk);
            talk->state = TALK_STATE_INVITED;
        }
        if (talk->notAloneChanged == TRUE) {
            u16 frame = CellActor_GetAnimFrame(talk->gameButtons[0]);

            if ((frame == 0 || frame == 2) && talk->notAlone == TRUE) {
                CellActor_SetAnimFrame(talk->gameButtons[0], 1);
                CellActor_SetAnimFrame(talk->gameButtons[1], 1);
                CellActor_StopAnim(talk->gameButtons[0]);
                CellActor_StopAnim(talk->gameButtons[1]);
            } else if (frame == 1 && talk->notAlone == FALSE) {
                CellActor_SetAnimFrame(talk->gameButtons[0], 0);
                CellActor_SetAnimFrame(talk->gameButtons[1], 0);
                CellActor_StopAnim(talk->gameButtons[0]);
                CellActor_StopAnim(talk->gameButtons[1]);
            }
            talk->notAloneChanged = FALSE;
        }
    }
    if (talk->state == TALK_STATE_MAIN) {
        hit = GFL_HIDGetTouchPressedRect(sZoomButtons);
        if (hit == 0 || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
            if (hit == 0) {
                GCTX_HIDSetUsingTouch(TRUE);
            } else {
                GCTX_HIDSetUsingTouch(FALSE);
            }
            talk->state = TALK_STATE_ASK_EXIT;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            CellActor_SetSequence(talk->talkButton, 9);
        } else if (hit == 1 || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_SELECT | PAD_BUTTON_START))) {
            CommXtransceiver_ToggleViewSwapped(sys);
            GFL_SoundSEPlay(SEQ_SE_SYS_48);
            if (CommXtransceiver_GetViewSwapped(sys) == TRUE) {
                CellActor_SetSequence(talk->zoomButton, 21);
            } else {
                CellActor_SetSequence(talk->zoomButton, 22);
            }
        }
    }
    if (CommXtransceiver_GetSelfIndex(sys) == 0 && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_L) &&
        XtransceiverCommCamera_IsRedrawing(sys, CommXtransceiver_GetCamera(sys)) == FALSE) {
        CommXtransceiver_ToggleZoom(sys);
        GFL_SoundSEPlay(SEQ_SE_SYS_45);
    }
    XtransceiverCommTalk_UpdateSpeed(sys, talk);
}

static void XtransceiverCommTalk_UpdateRecord(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    BOOL touched = XtransceiverCommTalk_IsTalkButtonTouched(sys, talk, TRUE);
    XtransceiverCommComm *comm;

    if (XtransceiverCommTalk_CheckDisconnect(sys, talk) == TRUE) {
        return;
    }
    switch (talk->next) {
    case RECORD_START:
        if (XtransceiverCommMicrophone_StartRecording(talk->mic) == TRUE) {
            talk->voiceIconState = VOICE_ICON_TALKING;
            talk->next = RECORD_RECORDING;
            talk->chunk = 0;
            talk->chunkPending = FALSE;
            Adpcm_ResetEncoder();
            XtransceiverCommTalk_ResetWave(sys, talk);
        }
        break;
    case RECORD_RECORDING:
        if (touched != TRUE && !(GCTX_HIDGetHeldKeys() & XTRANSCEIVER_COMM_TALK_KEYS)) {
            XtransceiverCommMicrophone_StopRecording(talk->mic);
        }
        if (XtransceiverCommMicrophone_IsRecording(talk->mic) == FALSE) {
            talk->next = RECORD_SENDING;
            talk->voiceIconState = VOICE_ICON_BUSY;
        }
        {
            u8 *buffer = XtransceiverCommMicrophone_GetBuffer(talk->mic);
            u32 size = XtransceiverCommMicrophone_GetRecordedSize(talk->mic);
            XtransceiverCommTalkVoiceSize skipped = VOICE_CHUNK_SIZE;

            XtransceiverCommTalk_DrawWave(sys, talk, (const s16 *)(buffer + skipped), 9, size, VOICE_MAX_SIZE);
        }
        // fallthrough
    case RECORD_SENDING: {
        BOOL busy;
        u32 size;

        comm = CommXtransceiver_GetComm(sys);
        if (XtransceiverCommComm_CanSendVoice(sys, comm) != TRUE) {
            break;
        }
        busy = XtransceiverCommComm_IsVoiceBusy(sys, comm);
        size = XtransceiverCommMicrophone_GetRecordedSize(talk->mic);
        if (talk->chunkPending == FALSE && busy == FALSE &&
            (size >= (talk->chunk + 1) * VOICE_CHUNK_SIZE || talk->next == RECORD_SENDING)) {
            u8 *buffer = XtransceiverCommMicrophone_GetBuffer(talk->mic);

            u32 encoded = XtransceiverCommMicrophone_Encode(
                talk->mic, (const s16 *)(buffer + talk->chunk * VOICE_CHUNK_SIZE), talk->voiceData, VOICE_CHUNK_SIZE);

            talk->voicePacket->chunk = talk->chunk;
            talk->voicePacket->size = encoded;
            talk->voicePacket->playSize = size;
            talk->voicePacket->speed = talk->speed;
            if (talk->next == RECORD_SENDING && size <= (talk->chunk + 1) * VOICE_CHUNK_SIZE) {
                talk->voicePacket->isLast = TRUE;
            } else {
                talk->voicePacket->isLast = FALSE;
            }
            talk->chunkPending = TRUE;
        }
        if (talk->chunkPending == TRUE && XtransceiverCommComm_SendVoice(sys, comm, talk->voicePacket) == TRUE) {
            talk->chunk++;
            talk->chunkPending = FALSE;
            if (talk->voicePacket->isLast == TRUE) {
                talk->next = RECORD_SEND_DONE;
            }
        }
        break;
    }
    case RECORD_SEND_DONE:
        comm = CommXtransceiver_GetComm(sys);
        if (XtransceiverCommComm_IsVoiceBusy(sys, comm) == FALSE &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_PLAY_VOICE, 0) == TRUE) {
            talk->next = RECORD_WAIT_PLAY;
            GFL_BitmapFill(BmpWindow_GetBitmap(talk->waveWindow), 0);
            BmpWindow_FlushChar(talk->waveWindow);
        }
        break;
    case RECORD_WAIT_PLAY:
        if (talk->voicePacket->playSize > 32) {
            if (XtransceiverCommMicrophone_IsPlaying(CommXtransceiver_GetMicrophone(sys)) == TRUE) {
                talk->next = RECORD_WAIT_PLAY_END;
            }
        } else {
            talk->state = TALK_STATE_MAIN;
        }
        break;
    case RECORD_WAIT_PLAY_END:
        comm = CommXtransceiver_GetComm(sys);
        if (XtransceiverCommMicrophone_IsPlaying(CommXtransceiver_GetMicrophone(sys)) == FALSE &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_CANCEL_TALK, 0) == TRUE) {
            talk->state = TALK_STATE_MAIN;
        }
        break;
    }
}

static void XtransceiverCommTalk_UpdateVoiceIcon(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    if (talk->voiceIconState != talk->shownVoiceIconState) {
        if (talk->voiceIconState == VOICE_ICON_TALKING) {
            CellActor_SetSequence(talk->voiceIcon, 23);
        } else if (talk->voiceIconState == VOICE_ICON_BUSY) {
            CellActor_SetSequence(talk->voiceIcon, 35);
        } else {
            CellActor_SetSequence(talk->voiceIcon, 24);
        }
    }
}

static void XtransceiverCommTalk_UpdateSpeed(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    u32 trig = GFL_HIDGetTouchPressedRect(sSpeedButtons);
    u32 cont = GFL_HIDGetTouchHeldRect(sSpeedButtons);
    u32 dir = TOUCH_RECT_NONE;
    BOOL changed = FALSE;

    if (trig != TOUCH_RECT_NONE) {
        talk->speedRepeat = 0;
        if (trig <= 1) {
            talk->speedTouch = SPEED_TOUCH_UP;
            dir = SPEED_TOUCH_UP;
        } else {
            talk->speedTouch = SPEED_TOUCH_DOWN;
            dir = SPEED_TOUCH_DOWN;
        }
    } else if (cont != TOUCH_RECT_NONE) {
        BOOL same = FALSE;

        if (cont <= 1) {
            if (talk->speedTouch == SPEED_TOUCH_UP) {
                same = TRUE;
            }
        } else if (talk->speedTouch == SPEED_TOUCH_DOWN) {
            same = TRUE;
        }
        if (same == TRUE) {
            talk->speedRepeat++;
            if (talk->speedRepeat >= 25) {
                dir = talk->speedTouch;
                talk->speedRepeat = 10;
            }
        } else {
            talk->speedTouch = SPEED_TOUCH_NONE;
        }
    } else {
        talk->speedTouch = SPEED_TOUCH_NONE;
    }

    if (dir == SPEED_TOUCH_UP) {
        if (talk->speed < XTRANSCEIVER_COMM_TALK_SPEEDS - 1) {
            changed = TRUE;
            talk->speed++;
            CellActor_SetSequence(talk->speedCursor, talk->speed + 25);
        }
    } else if (dir == SPEED_TOUCH_DOWN && talk->speed != 0) {
        changed = TRUE;
        talk->speed--;
        CellActor_SetSequence(talk->speedCursor, talk->speed + 25);
    }
    if (changed == TRUE) {
        int pitch = (talk->speed - 4) * 64;

        GFL_SEPlayKeepVol(SEQ_SE_SYS_45, 1);
        GFL_SoundPlayerSetParams(1, -1, pitch, -1);
    }
}

static void XtransceiverCommTalk_DrawWaveLine(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u8 *pixels, u8 x0,
                                              u8 y0, u8 x1, u8 y1, u8 color) {
    int dx = MATH_ABS(x0 - x1);
    int dy = MATH_ABS(y0 - y1);
    int steps;
    fx32 stepX, stepY;
    fx32 offsetX, offsetY;
    s32 i;

    steps = (dx > dy ? dx : dy) + 1;
    stepX = FX32_CONST(x1 - x0) / steps;
    stepY = FX32_CONST(y1 - y0) / steps;
    offsetX = 0;
    offsetY = 0;
    for (i = 0; i < steps; i++) {
        XtransceiverCommTalk_PutWavePixel(pixels, x0 + (offsetX >> FX32_SHIFT), y0 + (offsetY >> FX32_SHIFT), color);
        offsetX += stepX;
        offsetY += stepY;
    }
}

// The waveform's window is 16 x 8 tiles of 4bpp, two pixels to a byte
static void XtransceiverCommTalk_PutWavePixel(u8 *pixels, u8 x, u8 y, u8 color) {
    u8 px = x % 8;
    u8 pos = px % 4;
    u16 *tile = (u16 *)(pixels + (u16)(x / 8 + (y / 8) * 16) * 32);
    u8 py = y % 8;
    u16 *pixel = tile + (px / 4 + py * 2);
    u16 colorMasks[4] = { 0x0001, 0x0010, 0x0100, 0x1000 };

    if (pixel < (u16 *)(pixels + 0x1000) && pixel >= (u16 *)pixels) {
        *pixel = (*pixel & sPixelMasks[pos]) + colorMasks[pos] * color;
    }
}

static void XtransceiverCommTalk_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u32 messageId) {
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    StringBuf *str;

    PrintQueue_Clear(queue);
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->messageWindow), 15);
    str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(talk->messageWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_FlushChar(talk->messageWindow);
    BmpWindow_FlushMap(talk->messageWindow);
    BmpWindow_DrawFrame(talk->messageWindow, 1, 0x140, 9);
    talk->messagePending = TRUE;
}

static void XtransceiverCommTalk_PrintCountdown(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u32 messageId,
                                                int count) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    XtransceiverCommGame *game = CommXtransceiver_GetGame(sys);
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);
    StringBuf *gameName;
    u32 nameId;

    GFL_BitmapFill(BmpWindow_GetBitmap(talk->gameWindow), 15);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, talk->message);
    nameId = XtransceiverCommGame_GetType(game) + 62;
    gameName = GFL_MessageDataLoadStringBufferNew(messageData, nameId);
    GFL_WordSetSetStringBuffer(wordSet, 0, gameName, 0, 1, 2);
    WordSetNumber(wordSet, 1, count, 2, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, talk->expanded, talk->message);
    GFL_StringBufFree(gameName);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(talk->gameWindow), 0, 0, talk->expanded, font, 0x440);
    GFL_WordSetSystemFree(wordSet);
    talk->gameWindowPending = TRUE;
}

static void XtransceiverCommTalk_PrintGameMessage(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, u32 messageId,
                                                  StringBuf *name, u16 frames) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    XtransceiverCommGame *game = CommXtransceiver_GetGame(sys);
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);
    u32 index = 0;
    StringBuf *message;
    StringBuf *gameName;

    PrintQueue_Clear(queue);
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->gameWindowSub), 15);
    message = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    if (name != NULL) {
        GFL_WordSetSetStringBuffer(wordSet, index, name, index, 1, 2);
        index++;
    }
    gameName = GFL_MessageDataLoadStringBufferNew(messageData, XtransceiverCommGame_GetType(game) + 62);
    GFL_WordSetSetStringBuffer(wordSet, index, gameName, 0, 1, 2);
    GFL_StringBufFree(gameName);
    GFL_WordSetFormatStringBuffer(wordSet, talk->expanded, message);
    GFL_StringBufFree(message);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(talk->gameWindowSub), 0, 0, talk->expanded, font, 0x440);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(talk->gameWindowSub);
    BmpWindow_FlushMap(talk->gameWindowSub);
    BmpWindow_DrawFrame(talk->gameWindowSub, 1, 0x140, 9);
    talk->messageFrames = frames;
    talk->gameWindowSubPending = TRUE;
}

static void XtransceiverCommTalk_AskExit(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    if (XtransceiverCommComm_GetConnectType(sys, CommXtransceiver_GetComm(sys)) == XTRANSCEIVER_COMM_CONNECT_EXISTING) {
        XtransceiverCommTalk_PrintMessage(sys, talk, 32);
    } else if (CommXtransceiver_GetSelfIndex(sys) == 0 && CommXtransceiver_GetMemberCount(sys) > 1) {
        XtransceiverCommTalk_PrintMessage(sys, talk, 33);
    } else {
        XtransceiverCommTalk_PrintMessage(sys, talk, 32);
    }
    talk->exitMenu = CommXtransceiver_OpenConfirmMenu(sys);
    talk->state = TALK_STATE_EXIT_MENU;
    if (CellActor_IsAnimActive(talk->talkButton) == FALSE) {
        CellActor_SetSequence(talk->talkButton, 15);
    }
}

static void XtransceiverCommTalk_UpdateExitMenu(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    if (XtransceiverCommTalk_CheckDisconnect(sys, talk) == TRUE) {
        AppTaskMenu_Free(talk->exitMenu);
        talk->exitMenu = NULL;
        return;
    }
    AppTaskMenu_Update(talk->exitMenu);
    if (AppTaskMenu_IsFlashFinished(talk->exitMenu) != TRUE) {
        return;
    }
    if (AppTaskMenu_GetCursorPosition(talk->exitMenu) == 0) {
        if (XtransceiverCommComm_GetConnectType(sys, CommXtransceiver_GetComm(sys)) ==
            XTRANSCEIVER_COMM_CONNECT_EXISTING) {
            talk->state = TALK_STATE_SEND_PARENT_EXIT;
            talk->notifyExit = TRUE;
            XtransceiverCommTalk_PrintMessage(sys, talk, 42);
        } else if (CommXtransceiver_GetSelfIndex(sys) == 0 && CommXtransceiver_GetMemberCount(sys) > 1) {
            talk->state = TALK_STATE_SEND_EXIT;
        } else {
            XtransceiverCommCamera *camera;

            talk->next = TALK_NEXT_EXIT;
            talk->state = TALK_STATE_FADE_OUT;
            CommXtransceiver_SetEnding(sys, TRUE);
            camera = CommXtransceiver_GetCamera(sys);
            XtransceiverCommCamera_StopCamera(sys, camera);
            XtransceiverCommCamera_EndRecording(sys, camera);
            talk->waitSound = TRUE;
        }
    } else {
        talk->state = TALK_STATE_MAIN;
        BmpWindow_ClearFrame(talk->messageWindow, 1);
        BmpWindow_ClearScreen(talk->messageWindow);
        BmpWindow_FlushMap(talk->waveWindow);
        GFL_BGSystemLoadScript(4);
        CellActor_SetSequence(talk->talkButton, 1);
    }
    AppTaskMenu_Free(talk->exitMenu);
    talk->exitMenu = NULL;
}

static BOOL XtransceiverCommTalk_CheckDisconnect(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    if (CommXtransceiver_GetEndRequested(sys) == TRUE) {
        if (XtransceiverCommComm_GetConnectType(sys, CommXtransceiver_GetComm(sys)) ==
            XTRANSCEIVER_COMM_CONNECT_EXISTING) {
            talk->state = TALK_STATE_PARENT_LEFT;
        } else {
            talk->state = TALK_STATE_DISCONNECTED;
        }
        return TRUE;
    }
    if (CommXtransceiver_GetMemberCount(sys) <= 1) {
        talk->state = TALK_STATE_ALONE;
        return TRUE;
    }
    if (talk->gameCancelled == TRUE && CommXtransceiver_GetSelfIndex(sys) != 0) {
        switch (talk->state) {
        case TALK_STATE_REQUEST_TALK:
        case TALK_STATE_WAIT_TALKER:
        case TALK_STATE_RECORD:
            GFL_BitmapFill(BmpWindow_GetBitmap(talk->waveWindow), 0);
            BmpWindow_FlushChar(talk->waveWindow);
            break;
        default:
            XtransceiverCommTalk_PrintGameMessage(sys, talk, 46, NULL, 120);
            break;
        }
        talk->gameCancelled = FALSE;
        talk->state = TALK_STATE_GAME_CANCELLED;
        return TRUE;
    }
    return FALSE;
}

static void XtransceiverCommTalk_ResetWave(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    talk->waveX = 3;
    talk->waveY = 32;
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->waveWindow), 0);
}

// `pos` is a long, the SDK's s32, which leaves `size` in its stack slot and `color` in a saved register
static void XtransceiverCommTalk_DrawWave(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, const s16 *samples,
                                          u8 color, s32 pos, u16 size) {
    u32 end;
    u8 *pixels;
    BOOL drawn;
    u32 y;

    if (pos < 0) {
        return;
    }
    end = 123 * pos / size;
    pixels = GFL_BitmapGetPixelData(BmpWindow_GetBitmap(talk->waveWindow));
    drawn = FALSE;
    while (talk->waveX < end) {
        y = (samples[((talk->waveX + 1) * size / 128) / 2] + 0x8000) * 64 / 0x10000;
        if (talk->waveX < 11 && y < 32 - sWaveEdges[talk->waveX - 3]) {
            y = 32 - sWaveEdges[talk->waveX - 3];
        }
        if (talk->waveX > 114 && y < 32 - sWaveEdges[(u8)(122 - talk->waveX)]) {
            y = 32 - sWaveEdges[(u8)(122 - talk->waveX)];
        }
        XtransceiverCommTalk_DrawWaveLine(sys, talk, pixels, talk->waveX, talk->waveY, talk->waveX + 1, y, color);
        talk->waveX++;
        talk->waveY = y;
        drawn = TRUE;
        // Only one segment a call, though the loop reads as if it caught up to end
        break;
    }
    if (drawn == TRUE) {
        BmpWindow_FlushChar(talk->waveWindow);
    }
}

static BOOL XtransceiverCommTalk_IsTalkButtonTouched(CommXtransceiverWork *sys, XtransceiverCommTalk *talk, BOOL held) {
    u32 x, y;

    if (held == FALSE) {
        GFL_HIDGetTouchPressedPoint(&x, &y);
    } else {
        GFL_HIDGetTouchHeldPoint(&x, &y);
    }
    if (y >= 104) {
        int dx = 128 - x;
        int dy = 104 - y;
        int distance = dx * dx + dy * dy;

        if (distance > 0x100 && distance < 0x1440) {
            return TRUE;
        }
    }
    return FALSE;
}

static void XtransceiverCommTalk_OpenGameWindow(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    talk->gameWindowPending = FALSE;
    talk->gameWindowSubPending = FALSE;
    talk->messageFrames = 0;
    talk->gameMenu = NULL;
    talk->countdown = 31;
    talk->countdownFrames = 0;
    talk->lastVBlank = 0;
    talk->gameInvited = FALSE;
    talk->gameCancelRequested = FALSE;
    talk->gameCancelled = FALSE;
    talk->gameStarting = FALSE;
    talk->gameStart = FALSE;
    talk->joinedMask = 0;
    talk->readyMask = 0;
    talk->newMembers = 0;
    GFL_BGSystemSetBGEnabled(5, FALSE);
    G2x_SetBlendBrightness_((u32)&reg_G2S_DB_BLDCNT, 0x1c, -8);
    G2S_SetWnd0Position(240, 0, 0, 16);
    G2S_SetWnd0InsidePlane(0x10, FALSE);
    G2S_SetWndOutsidePlane(0x1d, TRUE);
    GXS_SetVisibleWnd(1);
}

static void XtransceiverCommTalk_CloseGameWindow(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    talk->state = TALK_STATE_MAIN;
    BmpWindow_ClearFrame(talk->gameWindow, 1);
    BmpWindow_ClearFrame(talk->gameWindowSub, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->gameWindow), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->gameWindowSub), 0);
    BmpWindow_ClearScreen(talk->gameWindow);
    BmpWindow_ClearScreen(talk->gameWindowSub);
    GFL_BGSystemLoadScript(0);
    GFL_BGSystemLoadScript(4);
    GFL_BitmapFill(BmpWindow_GetBitmap(talk->waveWindow), 0);
    BmpWindow_FlushMap(talk->waveWindow);
    if (talk->exitMenu != NULL) {
        AppTaskMenu_Free(talk->exitMenu);
        talk->exitMenu = NULL;
    }
    if (talk->gameMenu != NULL) {
        AppTaskMenu_Free(talk->gameMenu);
        talk->gameMenu = NULL;
    }
    GFL_BGSystemSetBGEnabled(5, TRUE);
    G2x_SetBlendAlpha_((u32)&reg_G2S_DB_BLDCNT, 2, 0x14, 5, 15);
    GXS_SetVisibleWnd(0);
    XtransceiverCommComm_ScanAll(sys, CommXtransceiver_GetComm(sys));
}

static BOOL XtransceiverCommTalk_CheckGameCancel(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    BOOL cancelled = FALSE;

    if (talk->gameCancelRequested == TRUE && CommXtransceiver_GetSelfIndex(sys) == 0) {
        talk->gameInvited = FALSE;
        talk->gameCancelRequested = FALSE;
        talk->state = TALK_STATE_CANCEL_GAME;
        cancelled = TRUE;
    }
    if (talk->gameCancelled == TRUE && CommXtransceiver_GetSelfIndex(sys) != 0) {
        talk->gameCancelled = FALSE;
        talk->state = TALK_STATE_GAME_CANCELLED;
        XtransceiverCommTalk_PrintGameMessage(sys, talk, 46, NULL, 120);
        cancelled = TRUE;
    }
    if (cancelled == TRUE) {
        if (talk->exitMenu != NULL) {
            AppTaskMenu_Free(talk->exitMenu);
            talk->exitMenu = NULL;
        }
        if (talk->gameMenu != NULL) {
            AppTaskMenu_Free(talk->gameMenu);
            talk->gameMenu = NULL;
        }
    }
    if (XtransceiverCommTalk_CheckDisconnect(sys, talk) == TRUE) {
        XtransceiverCommTalk_CloseGameWindow(sys, talk);
        return TRUE;
    }
    return cancelled;
}

XtransceiverCommMicrophone *XtransceiverCommTalk_GetMicrophone(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    return talk->mic;
}

void XtransceiverCommTalk_SetGameInvited(XtransceiverCommTalk *talk, BOOL invited) {
    if (talk->state == TALK_STATE_MAIN) {
        talk->gameInvited = invited;
    }
}

void XtransceiverCommTalk_SetGameCancelRequested(XtransceiverCommTalk *talk, BOOL value) {
    talk->gameCancelRequested = value;
}

void XtransceiverCommTalk_SetGameCancelled(XtransceiverCommTalk *talk, BOOL value) {
    talk->gameCancelled = value;
}

BOOL XtransceiverCommTalk_IsGameCancelled(XtransceiverCommTalk *talk) {
    return talk->gameCancelled;
}

void XtransceiverCommTalk_SetGameStarting(XtransceiverCommTalk *talk, BOOL value) {
    talk->gameStarting = value;
}

void XtransceiverCommTalk_SetGameStart(XtransceiverCommTalk *talk, BOOL value) {
    talk->gameStart = value;
}

void XtransceiverCommTalk_SetJoined(XtransceiverCommTalk *talk, u8 member) {
    talk->joinedMask |= 1 << member;
}

BOOL XtransceiverCommTalk_AreAllJoined(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    u8 total = CommXtransceiver_GetMemberCount(sys);
    u8 mask;
    u8 i;
    u8 count = 0;

    total += talk->newMembers;
    mask = talk->joinedMask;
    for (i = 1; i < 4; i++) {
        if ((1 << i) & mask) {
            count++;
        }
    }
    if (total == (u8)(count + 1)) {
        return TRUE;
    }
    return FALSE;
}

void XtransceiverCommTalk_SetReady(XtransceiverCommTalk *talk, u8 member) {
    talk->readyMask |= 1 << member;
}

BOOL XtransceiverCommTalk_AreAllReady(CommXtransceiverWork *sys, XtransceiverCommTalk *talk) {
    u8 total = CommXtransceiver_GetMemberCount(sys);
    u8 mask = talk->readyMask;
    u8 i;
    u8 count = 0;

    for (i = 1; i < 4; i++) {
        if ((1 << i) & mask) {
            count++;
        }
    }
    if (total == (u8)(count + 1)) {
        return TRUE;
    }
    return FALSE;
}

void XtransceiverCommTalk_SetNotAlone(XtransceiverCommTalk *talk, BOOL value) {
    talk->notAlone = value;
}

BOOL XtransceiverCommTalk_IsNotAlone(XtransceiverCommTalk *talk) {
    return talk->notAlone;
}

void XtransceiverCommTalk_SetNotAloneChanged(XtransceiverCommTalk *talk, BOOL value) {
    talk->notAloneChanged = value;
}

void XtransceiverCommTalk_AddNewMember(XtransceiverCommTalk *talk) {
    talk->newMembers++;
}

void XtransceiverCommTalk_ClearNewMembers(XtransceiverCommTalk *talk) {
    talk->newMembers = 0;
}
