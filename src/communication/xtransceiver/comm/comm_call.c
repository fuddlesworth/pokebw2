// The ROM names this file ctvt_call.c.
#include "communication/xtransceiver/comm/comm_call.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "communication/xtransceiver/comm/comm_camera.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "communication/xtransceiver/xtransceiver_comm_xtransceiver.h"
#include "constants/sound.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_wifi_list.h"
#include "system/net/net_xtransceiver_comm_beacon.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "wifi/device/device_net_wh_pipe.h"

// The Xtransceiver's calls. The bottom screen lists the machines nearby whose players are friends: Xtransceivers in a
// call, which can be joined while it has room, and games in the field, up to three of which can be called. Then it
// waits for the call to connect, ringing while it calls

#define XTRANSCEIVER_COMM_CALL_ROWS 15
#define XTRANSCEIVER_COMM_CALL_ENTRIES 15
#define XTRANSCEIVER_COMM_CALL_INVITES 3
#define XTRANSCEIVER_COMM_CALL_NONE 0xff

// The rows the list shows at once, and their height in pixels
#define XTRANSCEIVER_COMM_CALL_VISIBLE_ROWS 5
#define XTRANSCEIVER_COMM_CALL_ROW_HEIGHT 32
// How far the scroll bar moves, in pixels
#define XTRANSCEIVER_COMM_CALL_SCROLL_BAR_RANGE 120

// The members a call can have
#define XTRANSCEIVER_COMM_CALL_MEMBERS_MAX 4

// The GFL game service IDs of the beacons listed: a game in the field, and an Xtransceiver
#define XTRANSCEIVER_COMM_CALL_SERVICE_FIELD 3
#define XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM 0x20

// How long to wait for a call to connect, and how often it rings, in frames
#define XTRANSCEIVER_COMM_CALL_WAIT_FRAMES 1200
#define XTRANSCEIVER_COMM_CALL_RING_FRAMES 80
// How long the notice about the photos stays up
#define XTRANSCEIVER_COMM_CALL_PHOTO_NOTICE_FRAMES 300

enum {
    CALL_STATE_FADE_IN,
    CALL_STATE_WAIT_FADE_IN,
    // The call connected: on to the talk
    CALL_STATE_FADE_OUT,
    // Leaving, once the camera's sound is done
    CALL_STATE_LEAVE,
    CALL_STATE_WAIT_FADE_OUT,
    CALL_STATE_LIST,
    // A button was pressed, which flashes before it does anything
    CALL_STATE_DECIDED,
    CALL_STATE_JOINING,
    CALL_STATE_WAITING,
    CALL_STATE_CALLING,
    // The call failed: a message, until the screen is tapped
    CALL_STATE_FAILED,
    CALL_STATE_PHOTO_NOTICE,
    CALL_STATE_WAIT_PHOTO_NOTICE,
};

// What the button of the bottom screen does
enum {
    CALL_MENU_NONE,
    CALL_MENU_CALL,
    CALL_MENU_JOIN,
    // Waiting to be called, with no button
    CALL_MENU_WAIT,
    // Back to the list, whose button isn't made yet
    CALL_MENU_RESET,
    // The return button was pressed
    CALL_MENU_BACK,
};

// What the list's check box shows
enum {
    CALL_CHECK_OFF = 9,
    CALL_CHECK_ON,
    CALL_CHECK_DISABLED,
};

// The beacon of a game in the field: a header, then the game's beacon. Its owner isn't decompiled; the header's fields
// are from their use here
typedef struct {
    u8 unk00[2];
    u8 unk02_0 : 1;
    // The list shows the game only when this is 2
    u8 kind : 5;
    u8 cameraBlocked : 1;
    u8 cameraEnabled : 1;
    u8 unk03;
    u32 trainerId;
    GameBeacon beacon;
} XtransceiverCommCallFieldBeacon;

// A machine found by scanning
typedef struct {
    BOOL active;
    // Set before each scan and cleared when the machine is found again, so that the machines gone can be dropped
    BOOL stale;
    // To be joined or called
    BOOL selected;
    BOOL cameraEnabled;
    // Makes its row flash
    BOOL changed;
    // A XtransceiverCommCommBeacon or a XtransceiverCommCallFieldBeacon, by gameServiceId
    void *beacon;
    u8 gameServiceId;
    u8 mac[6];
    u8 memberCount;
    u8 row;
    u8 romVersion;
} XtransceiverCommCallEntry;

// A row of the list, on BG 6
typedef struct {
    BOOL needsDraw;
    BOOL printPending;
    CellActor *frame;
    CellActor *check;
    CellActor *camera;
    BmpWindow *window;
    // An index into the entries, or XTRANSCEIVER_COMM_CALL_NONE when the row is empty
    u8 entry;
} XtransceiverCommCallRow;

struct XtransceiverCommCall {
    // The entries to call, XTRANSCEIVER_COMM_CALL_NONE where free
    u8 invites[XTRANSCEIVER_COMM_CALL_INVITES];
    // The entry to join, or XTRANSCEIVER_COMM_CALL_NONE
    u8 joinTarget;
    u16 scrollY;
    u16 scrollBarY;
    int state;
    BOOL listDirty;
    BOOL scrollBarHeld;
    u8 rowCount;
    u8 previousRowCount;
    u32 menuMode;
    AppTaskMenuWindow *menu;
    BOOL messageWindowPending;
    BOOL infoWindowPending;
    BOOL recordingStarted;
    // The bottom screen's message and the top screen's
    BmpWindow *messageWindow;
    BmpWindow *infoWindow;
    u16 waitTimer;
    u16 ringTimer;
    // Whether to show the top screen's message once it is printed
    BOOL showInfo;
    u32 padding3C;
    XtransceiverCommCallRow rows[XTRANSCEIVER_COMM_CALL_ROWS];
    XtransceiverCommCallEntry entries[XTRANSCEIVER_COMM_CALL_ENTRIES];
    CellActor *returnButton;
    CellActor *scrollBar;
    s32 photoTimer;
};

static void XtransceiverCommCall_UpdateTouch(CommXtransceiverWork *sys, XtransceiverCommCall *call);
static void XtransceiverCommCall_Scan(CommXtransceiverWork *sys, XtransceiverCommCall *call);
static void XtransceiverCommCall_DrawRows(CommXtransceiverWork *sys, XtransceiverCommCall *call);
static void XtransceiverCommCall_DrawRow(CommXtransceiverWork *sys, XtransceiverCommCall *call,
                                         XtransceiverCommCallRow *row, u8 index);
static void XtransceiverCommCall_UpdateRowActors(CommXtransceiverWork *sys, XtransceiverCommCall *call,
                                                 XtransceiverCommCallRow *row, u8 index);
static void XtransceiverCommCall_UpdateMenu(CommXtransceiverWork *sys, XtransceiverCommCall *call);
static void XtransceiverCommCall_UpdateFoundMessage(CommXtransceiverWork *sys, XtransceiverCommCall *call);
static BOOL XtransceiverCommCall_IsFriend(CommXtransceiverWork *sys, XtransceiverCommCall *call, const u16 *name,
                                          u32 id, u32 gender);
static void XtransceiverCommCall_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommCall *call, u32 messageId);
static void XtransceiverCommCall_PrintInfo(CommXtransceiverWork *sys, XtransceiverCommCall *call, u32 messageId);

static const TouchRect sReturnButton[] = {
    { 0xa8, 0xc0, 0xe0, 0xf8 },
    { TOUCH_RECT_END },
};

XtransceiverCommCall *XtransceiverCommCall_Create(CommXtransceiverWork *sys, HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(XtransceiverCommCall), TRUE, "ctvt_call.c", 220);
}

void XtransceiverCommCall_Delete(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    GFL_HeapFree(call);
}

// The resources of the actors are the system's: characters, palette and cells
static inline void XtransceiverCommCall_CreateActor(CommXtransceiverWork *sys, CellActor **actor, int chars,
                                                    int palette, int cells, const CellActorSetup *setup,
                                                    HeapID heapId) {
    *actor = CellActor_Create(CommXtransceiver_GetCellActorUnit(sys), CommXtransceiver_GetObjResource(sys, chars),
                              CommXtransceiver_GetObjResource(sys, palette),
                              CommXtransceiver_GetObjResource(sys, cells), setup, 1, heapId);
}

void XtransceiverCommCall_Enter(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    ArcTool *arc = CommXtransceiver_GetArc(sys);
    CommXtransceiverParam *param = CommXtransceiver_GetParam(sys);
    CellActorSetup setup;
    u8 i;
    u8 j;

    if (param->startMode != COMM_XTRANSCEIVER_START_ANSWER && param->startMode != COMM_XTRANSCEIVER_START_EXISTING &&
        CommXtransceiver_CanExchangePhotos(sys) == FALSE) {
        GFL_BGSystemLoadArcNCGRStatic(arc, 12, 4, 0, 0x2800, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 18, 4, 0, 0, FALSE, heapId);
        GFL_BGSystemLoadScript(4);
    }

    setup.bgPriority = 3;
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
        setup.x = 128;
        setup.y = i * XTRANSCEIVER_COMM_CALL_ROW_HEIGHT + 16;
        setup.sequence = 8;
        setup.priority = 32;
        XtransceiverCommCall_CreateActor(sys, &call->rows[i].frame, 5, 1, 9, &setup, heapId);
        CellActor_SetVisible(call->rows[i].frame, FALSE);
        CellActor_SetAutoAnim(call->rows[i].frame, TRUE);

        setup.x = 18;
        setup.sequence = CALL_CHECK_OFF;
        setup.priority = 16;
        XtransceiverCommCall_CreateActor(sys, &call->rows[i].check, 5, 1, 9, &setup, heapId);
        CellActor_SetVisible(call->rows[i].check, FALSE);

        setup.x = 200;
        setup.sequence = 18;
        setup.priority = 16;
        XtransceiverCommCall_CreateActor(sys, &call->rows[i].camera, 5, 1, 9, &setup, heapId);
        CellActor_SetVisible(call->rows[i].camera, FALSE);
    }

    setup.x = 224;
    setup.y = 168;
    if (CommXtransceiver_CanExchangePhotos(sys) == FALSE) {
        setup.sequence = 1;
    } else {
        setup.sequence = 15;
    }
    setup.priority = 0;
    setup.bgPriority = 0;
    XtransceiverCommCall_CreateActor(sys, &call->returnButton, 6, 2, 10, &setup, heapId);
    CellActor_SetVisible(call->returnButton, TRUE);
    CellActor_SetAutoAnim(call->returnButton, TRUE);

    setup.x = 248;
    setup.y = 24;
    setup.sequence = 12;
    XtransceiverCommCall_CreateActor(sys, &call->scrollBar, 5, 1, 9, &setup, heapId);
    CellActor_SetVisible(call->scrollBar, FALSE);

    for (j = 0; j < XTRANSCEIVER_COMM_CALL_ENTRIES; j++) {
        call->entries[j].active = FALSE;
        call->entries[j].stale = FALSE;
        call->entries[j].selected = FALSE;
        call->entries[j].changed = FALSE;
        call->entries[j].row = XTRANSCEIVER_COMM_CALL_NONE;
        call->entries[j].beacon =
            GFL_HeapAllocate(heapId, sizeof(XtransceiverCommCallFieldBeacon), TRUE, "ctvt_call.c", 334);
        call->entries[j].memberCount = 0;
    }
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
        call->rows[i].needsDraw = FALSE;
        call->rows[i].printPending = FALSE;
        call->rows[i].entry = XTRANSCEIVER_COMM_CALL_NONE;
        call->rows[i].window = BmpWindow_CreateDynamic(6, 3, i * 4 + 1, 25, 2, 10, TRUE);
    }
    call->messageWindow = BmpWindow_CreateDynamic(4, 1, 21, 21, 2, 10, TRUE);
    call->infoWindow = BmpWindow_CreateDynamic(4, 2, 9, 28, 2, 10, TRUE);

    call->showInfo = FALSE;
    call->ringTimer = 0;
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_INVITES; i++) {
        call->invites[i] = XTRANSCEIVER_COMM_CALL_NONE;
    }
    call->joinTarget = XTRANSCEIVER_COMM_CALL_NONE;
    call->scrollY = 0;
    call->scrollBarY = 0;
    call->rowCount = 0;
    call->previousRowCount = XTRANSCEIVER_COMM_CALL_NONE;
    // Not one of the menu modes, so that the first update makes the menu
    call->menuMode = 0xff;
    call->listDirty = FALSE;
    call->scrollBarHeld = FALSE;
    call->messageWindowPending = FALSE;
    call->infoWindowPending = FALSE;
    call->recordingStarted = FALSE;
    call->menu = NULL;
    call->state = CALL_STATE_FADE_IN;
    call->waitTimer = 0;
    call->photoTimer = 0;
    GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, 0);

    if ((param->startMode == COMM_XTRANSCEIVER_START_ANSWER || param->startMode == COMM_XTRANSCEIVER_START_EXISTING) &&
        CommXtransceiver_CanExchangePhotos(sys) == FALSE) {
        CellActor_SetSequence(call->returnButton, 15);
        XtransceiverCommCall_PrintInfo(sys, call, 24);
        call->showInfo = TRUE;
        call->menuMode = CALL_MENU_WAIT;
    }
}

static inline void XtransceiverCommCall_ClearWindow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

static inline void XtransceiverCommCall_ClearWindowQueued(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

void XtransceiverCommCall_Leave(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    u8 i;

    if (call->menu != NULL) {
        AppTaskMenuWindow_Free(call->menu);
        call->menu = NULL;
    }
    XtransceiverCommCall_ClearWindow(call->messageWindow);
    BmpWindow_Free(call->messageWindow);
    XtransceiverCommCall_ClearWindow(call->infoWindow);
    BmpWindow_Free(call->infoWindow);
    CellActor_Delete(call->scrollBar);
    CellActor_Delete(call->returnButton);
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
        BmpWindow_Free(call->rows[i].window);
        CellActor_Delete(call->rows[i].camera);
        CellActor_Delete(call->rows[i].check);
        CellActor_Delete(call->rows[i].frame);
    }
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ENTRIES; i++) {
        GFL_HeapFree(call->entries[i].beacon);
    }
    GFL_BGSystemClearScript(6);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, 0);
    GFL_BGSystemClearScript(4);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemMoveBGRequest(4, BG_MOVE_SET_Y, 0);
}

int XtransceiverCommCall_Main(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    CommXtransceiverParam *param = CommXtransceiver_GetParam(sys);

    switch (call->state) {
    case CALL_STATE_FADE_IN:
        if (CommXtransceiver_GetFadeInBoth(sys) == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, heapId);
        } else {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, heapId);
        }
        call->state = CALL_STATE_WAIT_FADE_IN;
        break;
    case CALL_STATE_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            CommXtransceiverParam *param = CommXtransceiver_GetParam(sys);

            if (CommXtransceiver_CanExchangePhotos(sys) == TRUE) {
                call->state = CALL_STATE_PHOTO_NOTICE;
            } else if (param->startMode == COMM_XTRANSCEIVER_START_ANSWER ||
                       param->startMode == COMM_XTRANSCEIVER_START_EXISTING) {
                call->state = CALL_STATE_WAITING;
            } else {
                call->state = CALL_STATE_LIST;
            }
        }
        break;
    case CALL_STATE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, heapId);
        CommXtransceiver_SetFadeInBoth(sys, FALSE);
        call->state = CALL_STATE_WAIT_FADE_OUT;
        break;
    case CALL_STATE_LEAVE:
        if (XtransceiverCommCamera_IsSoundDone(sys, CommXtransceiver_GetCamera(sys)) == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, heapId);
            CommXtransceiver_SetFadeInBoth(sys, FALSE);
            call->state = CALL_STATE_WAIT_FADE_OUT;
        }
        break;
    case CALL_STATE_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            if (call->menuMode == CALL_MENU_NONE || call->menuMode == CALL_MENU_BACK) {
                return COMM_XTRANSCEIVER_MODE_EXIT;
            }
            return COMM_XTRANSCEIVER_MODE_TALK;
        }
        break;
    case CALL_STATE_LIST:
        XtransceiverCommCall_UpdateTouch(sys, call);
        XtransceiverCommCall_UpdateFoundMessage(sys, call);
        break;
    case CALL_STATE_DECIDED:
        if (call->menuMode == CALL_MENU_NONE || call->menuMode == CALL_MENU_BACK) {
            if (CellActor_IsAnimActive(call->returnButton) == FALSE) {
                XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
                call->menuMode = CALL_MENU_NONE;
                call->state = CALL_STATE_LEAVE;
            }
        } else if (AppTaskMenuWindow_IsFlashFinished(call->menu) == TRUE) {
            if (call->menuMode == CALL_MENU_JOIN) {
                XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);

                XtransceiverCommComm_SetNextConnectType(sys, comm, XTRANSCEIVER_COMM_CONNECT_MAC);
                XtransceiverCommComm_SetParentMac(sys, comm, call->entries[call->joinTarget].mac);
                XtransceiverCommCall_PrintInfo(sys, call, 24);
                call->showInfo = TRUE;
                call->state = CALL_STATE_JOINING;
                call->waitTimer = 0;
                call->ringTimer = 0;
                AppTaskMenuWindow_Free(call->menu);
                call->menu = NULL;
            } else {
                XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
                XtransceiverCommCommBeacon *beacon;
                u8 i, j;

                call->state = CALL_STATE_CALLING;
                XtransceiverCommCall_PrintInfo(sys, call, 20);
                call->showInfo = TRUE;
                call->ringTimer = 0;
                XtransceiverCommComm_SetNextConnectType(sys, comm, XTRANSCEIVER_COMM_CONNECT_SCAN);
                AppTaskMenuWindow_Free(call->menu);
                call->menu = NULL;
                beacon = XtransceiverCommComm_GetBeacon(sys, comm);
                for (i = 0; i < XTRANSCEIVER_COMM_CALL_INVITES; i++) {
                    if (call->invites[i] == XTRANSCEIVER_COMM_CALL_NONE) {
                        for (j = 0; j < 6; j++) {
                            beacon->inviteMacs[i][j] = 0xff;
                        }
                    } else {
                        for (j = 0; j < 6; j++) {
                            beacon->inviteMacs[i][j] = call->entries[call->invites[i]].mac[j];
                        }
                    }
                }
                beacon->inviteOnly = TRUE;
                XtransceiverCommComm_StartInviteTimer(sys, comm);
            }
            CellActor_SetSequence(call->returnButton, 15);
        }
        break;
    case CALL_STATE_JOINING:
    case CALL_STATE_WAITING:
    case CALL_STATE_CALLING: {
        XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);

        if (CommXtransceiver_GetMemberCount(sys) >= 2) {
            if (call->recordingStarted == FALSE) {
                XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

                GFL_SoundStop();
                GFL_SoundSEPlay(SEQ_SE_SYS_72);
                XtransceiverCommCamera_StartRecording(sys, camera);
            }
            call->state = CALL_STATE_FADE_OUT;
        }
        if (call->state == CALL_STATE_CALLING) {
            call->ringTimer++;
            if (call->ringTimer >= XTRANSCEIVER_COMM_CALL_RING_FRAMES) {
                call->ringTimer = 0;
                GFL_SEPlayKeepVol(SEQ_SE_SYS_71, 2);
            }
        }
        if (call->state == CALL_STATE_CALLING) {
            if (XtransceiverCommComm_IsInviteTimerDone(sys, CommXtransceiver_GetComm(sys)) == TRUE) {
                XtransceiverCommComm_SetNextConnectType(sys, CommXtransceiver_GetComm(sys),
                                                        XTRANSCEIVER_COMM_CONNECT_PARENT);
                XtransceiverCommCall_PrintInfo(sys, call, 39);
                call->state = CALL_STATE_FAILED;
            }
        } else if (call->state == CALL_STATE_JOINING || call->state == CALL_STATE_WAITING) {
            call->waitTimer++;
            if (call->waitTimer >= XTRANSCEIVER_COMM_CALL_WAIT_FRAMES) {
                XtransceiverCommComm_SetNextConnectType(sys, CommXtransceiver_GetComm(sys),
                                                        XTRANSCEIVER_COMM_CONNECT_PARENT);
                XtransceiverCommCall_PrintInfo(sys, call, 40);
                call->state = CALL_STATE_FAILED;
            }
        }
        break;
    }
    case CALL_STATE_FAILED:
        if (GFL_HIDIsTouchPressed() == TRUE) {
            if (CommXtransceiver_GetParam(sys)->startMode == COMM_XTRANSCEIVER_START_ANSWER) {
                XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
                call->menuMode = CALL_MENU_NONE;
                call->state = CALL_STATE_LEAVE;
            } else {
                u8 i;

                for (i = 0; i < XTRANSCEIVER_COMM_CALL_INVITES; i++) {
                    call->invites[i] = XTRANSCEIVER_COMM_CALL_NONE;
                }
                call->state = CALL_STATE_LIST;
                call->joinTarget = XTRANSCEIVER_COMM_CALL_NONE;
                BmpWindow_ClearFrame(call->infoWindow, 1);
                XtransceiverCommCall_ClearWindow(call->infoWindow);
                CommXtransceiver_DeleteTimeIcon(sys);
                CellActor_SetSequence(call->returnButton, 1);
                call->menuMode = CALL_MENU_RESET;
            }
        }
        break;
    case CALL_STATE_PHOTO_NOTICE:
        BmpWindow_Free(call->messageWindow);
        call->messageWindow = BmpWindow_CreateDynamic(4, 2, 5, 28, 14, 10, TRUE);
        XtransceiverCommCall_PrintMessage(sys, call, 41);
        call->state = CALL_STATE_WAIT_PHOTO_NOTICE;
        call->photoTimer = XTRANSCEIVER_COMM_CALL_PHOTO_NOTICE_FRAMES;
        break;
    case CALL_STATE_WAIT_PHOTO_NOTICE:
        if (CommXtransceiver_GetMemberCount(sys) >= 2 && call->recordingStarted == FALSE) {
            GFL_SoundStop();
            call->recordingStarted = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SYS_72);
        }
        if (call->photoTimer > 0) {
            call->photoTimer--;
        }
        if (GFL_HIDIsTouchPressed() == TRUE || CommXtransceiver_GetEndRequested(sys) == TRUE || call->photoTimer <= 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            BmpWindow_ClearFrame(call->messageWindow, 1);
            XtransceiverCommCall_ClearWindow(call->messageWindow);
            BmpWindow_Free(call->messageWindow);
            call->messageWindow = BmpWindow_CreateDynamic(4, 1, 21, 21, 2, 10, TRUE);
            CommXtransceiver_ClearCanExchangePhotos(sys);
            if (param->startMode == COMM_XTRANSCEIVER_START_ANSWER ||
                param->startMode == COMM_XTRANSCEIVER_START_EXISTING) {
                CellActor_SetSequence(call->returnButton, 15);
                if (CommXtransceiver_GetMemberCount(sys) < 2) {
                    XtransceiverCommCall_PrintInfo(sys, call, 24);
                }
                call->showInfo = TRUE;
                call->menuMode = CALL_MENU_WAIT;
                call->state = CALL_STATE_WAITING;
            } else {
                HeapID heapId;
                ArcTool *arc;

                call->state = CALL_STATE_LIST;
                call->menuMode = CALL_MENU_RESET;
                CellActor_SetSequence(call->returnButton, 1);
                heapId = CommXtransceiver_GetHeapId(sys);
                arc = CommXtransceiver_GetArc(sys);
                GFL_BGSystemLoadArcNCGRStatic(arc, 12, 4, 0, 0x2800, FALSE, heapId);
                loadBGScreenToVramByFileNoReserveNegAlign(arc, 18, 4, 0, 0, FALSE, heapId);
                GFL_BGSystemLoadScript(4);
            }
        }
        break;
    }

    if (param->startMode != COMM_XTRANSCEIVER_START_EXISTING && CommXtransceiver_CanExchangePhotos(sys) == FALSE) {
        u8 i;

        XtransceiverCommCall_Scan(sys, call);
        for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
            if (call->rows[i].printPending == TRUE &&
                !PrintQueue_IsBitmapPending(CommXtransceiver_GetPrintQueue(sys),
                                            BmpWindow_GetBitmap(call->rows[i].window))) {
                BmpWindow_Transfer(call->rows[i].window);
                call->rows[i].printPending = FALSE;
            }
        }
        if (call->listDirty == TRUE) {
            u8 inviteCount = 0;

            for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
                XtransceiverCommCall_UpdateRowActors(sys, call, &call->rows[i], i);
            }
            GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, call->scrollY);
            for (i = 0; i < XTRANSCEIVER_COMM_CALL_INVITES; i++) {
                if (call->invites[i] != XTRANSCEIVER_COMM_CALL_NONE) {
                    inviteCount++;
                }
            }
            for (i = 0; i < XTRANSCEIVER_COMM_CALL_ENTRIES; i++) {
                if (call->entries[i].active == TRUE) {
                    XtransceiverCommCallRow *row = &call->rows[call->entries[i].row];

                    if (call->entries[i].selected == TRUE &&
                        call->entries[i].memberCount < XTRANSCEIVER_COMM_CALL_MEMBERS_MAX &&
                        (call->joinTarget == XTRANSCEIVER_COMM_CALL_NONE || call->joinTarget == i)) {
                        CellActor_SetSequence(row->check, CALL_CHECK_ON);
                    } else if (inviteCount == XTRANSCEIVER_COMM_CALL_INVITES ||
                               call->joinTarget != XTRANSCEIVER_COMM_CALL_NONE ||
                               call->entries[i].memberCount == XTRANSCEIVER_COMM_CALL_MEMBERS_MAX) {
                        CellActor_SetSequence(row->check, CALL_CHECK_DISABLED);
                    } else {
                        CellActor_SetSequence(row->check, CALL_CHECK_OFF);
                    }
                    if (call->entries[i].changed == TRUE) {
                        call->entries[i].changed = FALSE;
                        CellActor_SetSequence(row->frame, 34);
                    }
                }
            }
            call->listDirty = FALSE;
        }
    }

    if (call->messageWindowPending == TRUE &&
        !PrintQueue_IsBitmapPending(CommXtransceiver_GetPrintQueue(sys), BmpWindow_GetBitmap(call->messageWindow))) {
        BmpWindow_FlushChar(call->messageWindow);
        BmpWindow_FlushMap(call->messageWindow);
        GFL_BGSystemLoadScript(4);
        call->messageWindowPending = FALSE;
    }
    if (call->infoWindowPending == TRUE &&
        !PrintQueue_IsBitmapPending(CommXtransceiver_GetPrintQueue(sys), BmpWindow_GetBitmap(call->infoWindow))) {
        BmpWindow_FlushChar(call->infoWindow);
        BmpWindow_FlushMap(call->infoWindow);
        GFL_BGSystemLoadScript(4);
        call->infoWindowPending = FALSE;
        if (call->showInfo == TRUE) {
            call->showInfo = FALSE;
            CommXtransceiver_CreateTimeIcon(sys, call->infoWindow);
        }
    }
    if (call->menu != NULL) {
        AppTaskMenuWindow_Update(call->menu);
    }
    return COMM_XTRANSCEIVER_MODE_CALL;
}

BOOL XtransceiverCommCall_IsBlackWhite(CommXtransceiverWork *sys, XtransceiverCommCall *call, const u8 *mac) {
    BOOL found = FALSE;
    int i;

    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ENTRIES; i++) {
        BOOL same = TRUE;
        u8 j;

        for (j = 0; j < 6; j++) {
            if (call->entries[i].mac[j] != mac[j]) {
                same = FALSE;
                break;
            }
        }
        if (same == TRUE) {
            found = TRUE;
            break;
        }
    }
    if (found == TRUE &&
        (call->entries[i].romVersion == VERSION_WHITE || call->entries[i].romVersion == VERSION_BLACK)) {
        return TRUE;
    }
    return FALSE;
}

static void XtransceiverCommCall_UpdateTouch(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    u32 tapX, tapY;
    u32 touchX, touchY;
    BOOL tapped = GFL_HIDGetTouchPressedPoint(&tapX, &tapY);
    BOOL touching = GFL_HIDGetTouchHeldPoint(&touchX, &touchY);
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);

    if (tapped == TRUE) {
        if (tapX > 8 && tapX < 224) {
            s16 rowIndex = (tapY + call->scrollY) / XTRANSCEIVER_COMM_CALL_ROW_HEIGHT;

            if (rowIndex >= 0 && rowIndex < XTRANSCEIVER_COMM_CALL_ROWS) {
                u8 index = call->rows[rowIndex].entry;
                XtransceiverCommCallEntry *entry = &call->entries[index];
                BOOL changed = FALSE;

                if (entry->active == TRUE && entry->memberCount < XTRANSCEIVER_COMM_CALL_MEMBERS_MAX) {
                    if (entry->gameServiceId == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
                        if (entry->selected == FALSE) {
                            call->joinTarget = index;
                            changed = TRUE;
                            entry->selected = TRUE;
                            entry->changed = TRUE;
                            call->listDirty = TRUE;
                            GFL_SoundSEPlay(SEQ_SE_SYS_69);
                        } else {
                            call->joinTarget = XTRANSCEIVER_COMM_CALL_NONE;
                            entry->selected = FALSE;
                            changed = TRUE;
                            entry->changed = TRUE;
                            call->listDirty = TRUE;
                            GFL_SoundSEPlay(SEQ_SE_SYS_70);
                        }
                    } else if (call->joinTarget == XTRANSCEIVER_COMM_CALL_NONE) {
                        u8 j;

                        if (entry->selected == FALSE) {
                            for (j = 0; j < XTRANSCEIVER_COMM_CALL_INVITES; j++) {
                                if (call->invites[j] == XTRANSCEIVER_COMM_CALL_NONE) {
                                    call->invites[j] = index;
                                    break;
                                }
                            }
                            if (j < XTRANSCEIVER_COMM_CALL_INVITES) {
                                changed = TRUE;
                                entry->selected = TRUE;
                                entry->changed = TRUE;
                                call->listDirty = TRUE;
                                GFL_SoundSEPlay(SEQ_SE_SYS_69);
                            }
                        } else {
                            for (j = 0; j < XTRANSCEIVER_COMM_CALL_INVITES; j++) {
                                if (index == call->invites[j]) {
                                    call->invites[j] = XTRANSCEIVER_COMM_CALL_NONE;
                                    break;
                                }
                            }
                            entry->selected = FALSE;
                            changed = TRUE;
                            entry->changed = TRUE;
                            call->listDirty = TRUE;
                            GFL_SoundSEPlay(SEQ_SE_SYS_70);
                        }
                    }
                }
                if (changed == TRUE) {
                    XtransceiverCommCall_UpdateMenu(sys, call);
                }
            }
        } else if (tapX >= 236 && tapX <= 260 && tapY >= call->scrollBarY + 12 && tapY <= call->scrollBarY + 36 &&
                   call->rowCount > XTRANSCEIVER_COMM_CALL_VISIBLE_ROWS) {
            call->scrollBarHeld = TRUE;
            CellActor_SetSequence(call->scrollBar, 13);
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
        }
    }

    if (touching == TRUE && call->scrollBarHeld == TRUE && call->rowCount > XTRANSCEIVER_COMM_CALL_VISIBLE_ROWS) {
        if (touchX >= 236 && touchX <= 260 && touchY >= 12 && touchY <= 156) {
            u32 range = (call->rowCount - XTRANSCEIVER_COMM_CALL_VISIBLE_ROWS) * XTRANSCEIVER_COMM_CALL_ROW_HEIGHT;
            int y = touchY - 24;
            CellActorPosition pos;

            if (y < 0) {
                y = 0;
            } else if (y > XTRANSCEIVER_COMM_CALL_SCROLL_BAR_RANGE) {
                y = XTRANSCEIVER_COMM_CALL_SCROLL_BAR_RANGE;
            }
            call->scrollBarY = y;
            pos.x = 248;
            pos.y = call->scrollBarY + 24;
            CellActor_SetSurfacePosition(call->scrollBar, &pos, 1);
            call->scrollY = call->scrollBarY * range / XTRANSCEIVER_COMM_CALL_SCROLL_BAR_RANGE;
            call->listDirty = TRUE;
        }
    } else {
        call->scrollBarHeld = FALSE;
        CellActor_SetSequence(call->scrollBar, 12);
    }

    if (call->menu != NULL && AppTaskMenuWindow_IsTouched(call->menu) == TRUE) {
        AppTaskMenuWindow_SetFlashing(call->menu, TRUE);
        call->state = CALL_STATE_DECIDED;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (call->menuMode == CALL_MENU_CALL) {
            GFL_SEPlayKeepVol(SEQ_SE_SYS_71, 2);
        }
    }
    if (GFL_HIDGetTouchPressedRect(sReturnButton) == 0 || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
        call->state = CALL_STATE_DECIDED;
        call->menuMode = CALL_MENU_BACK;
        CellActor_SetSequence(call->returnButton, 9);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
}

static void XtransceiverCommCall_Scan(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    BOOL listChanged = FALSE;
    BOOL menuChanged = FALSE;
    int i;

    if (XtransceiverCommComm_IsConnected(sys, CommXtransceiver_GetComm(sys)) == FALSE) {
        return;
    }

    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ENTRIES; i++) {
        if (call->entries[i].active == TRUE) {
            call->entries[i].stale = TRUE;
        }
    }

    if (call->state != CALL_STATE_JOINING && call->state != CALL_STATE_CALLING && call->state != CALL_STATE_FAILED &&
        call->state >= CALL_STATE_LIST) {
        for (i = 0; i < 16; i++) {
            BOOL found = FALSE;
            BOOL replace = FALSE;
            void *beacon = GFL_NetGetBeaconData(i);

            if (beacon != NULL) {
                int slot = XTRANSCEIVER_COMM_CALL_NONE;
                u8 *mac = GFL_NetGetBeaconMac(i);
                u8 service = NetWhpipe_GetBeaconService(i);
                BOOL friend;
                u8 j, k;

                if (service == XTRANSCEIVER_COMM_CALL_SERVICE_FIELD &&
                    ((XtransceiverCommCallFieldBeacon *)beacon)->kind != 2) {
                    continue;
                }
                friend = FALSE;
                if (service == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
                    const u16 *name = GetPlayerName(beacon);
                    u32 gender = getTrainerGender(beacon);
                    u32 id = getIDAsUInt(beacon);
                    u8 selfMac[6];

                    OS_GetMacAddress(selfMac);
                    if (((XtransceiverCommCommBeacon *)beacon)->inviteOnly == FALSE ||
                        XtransceiverCommComm_IsInvited(beacon, selfMac) == TRUE) {
                        friend = XtransceiverCommCall_IsFriend(sys, call, name, id, gender);
                    }
                } else {
                    XtransceiverCommCallFieldBeacon *fieldBeacon = beacon;

                    if (IsZoneEntralinkHub(fieldBeacon->beacon.zoneId) == FALSE &&
                        GetZoneIsEntreeForest(fieldBeacon->beacon.zoneId) == FALSE) {
                        friend = XtransceiverCommCall_IsFriend(sys, call, fieldBeacon->beacon.name,
                                                               fieldBeacon->trainerId, fieldBeacon->beacon.gender);
                    }
                }
                if (friend == FALSE) {
                    continue;
                }

                for (j = 0; j < XTRANSCEIVER_COMM_CALL_ENTRIES; j++) {
                    if (call->entries[j].active == TRUE) {
                        BOOL same = TRUE;

                        for (k = 0; k < 6; k++) {
                            if (mac[k] != call->entries[j].mac[k]) {
                                same = FALSE;
                                break;
                            }
                        }
                        if (same == TRUE) {
                            call->entries[j].stale = FALSE;
                            found = TRUE;
                            // A machine that started or stopped a call: its entry is made again
                            if (service != call->entries[j].gameServiceId) {
                                found = FALSE;
                                replace = TRUE;
                                slot = j;
                                for (k = 0; k < XTRANSCEIVER_COMM_CALL_INVITES; k++) {
                                    if (j == call->invites[k]) {
                                        call->invites[k] = XTRANSCEIVER_COMM_CALL_NONE;
                                        menuChanged = TRUE;
                                    }
                                }
                                if (call->joinTarget == j) {
                                    call->joinTarget = XTRANSCEIVER_COMM_CALL_NONE;
                                    menuChanged = TRUE;
                                }
                            }
                            if (service == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
                                XtransceiverCommCommBeacon *entryBeacon = call->entries[j].beacon;

                                if (entryBeacon->memberCount != ((XtransceiverCommCommBeacon *)beacon)->memberCount) {
                                    found = FALSE;
                                    replace = TRUE;
                                    slot = j;
                                }
                            }
                            break;
                        }
                    } else if (slot == XTRANSCEIVER_COMM_CALL_NONE) {
                        slot = j;
                    }
                }

                if (found == FALSE && slot != XTRANSCEIVER_COMM_CALL_NONE) {
                    call->entries[slot].active = TRUE;
                    call->entries[slot].stale = FALSE;
                    call->entries[slot].selected = FALSE;
                    for (k = 0; k < 6; k++) {
                        call->entries[slot].mac[k] = mac[k];
                    }
                    if (service == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
                        call->entries[slot].gameServiceId = XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM;
                        MI_CpuCopy8(beacon, call->entries[slot].beacon, sizeof(XtransceiverCommCommBeacon));
                        call->entries[slot].romVersion = PlayerInfo_GetVersion(call->entries[slot].beacon);
                    } else {
                        call->entries[slot].gameServiceId = XTRANSCEIVER_COMM_CALL_SERVICE_FIELD;
                        MI_CpuCopy8(beacon, call->entries[slot].beacon, sizeof(XtransceiverCommCallFieldBeacon));
                        call->entries[slot].romVersion =
                            ((XtransceiverCommCallFieldBeacon *)call->entries[slot].beacon)->beacon.version;
                    }
                    if (replace == FALSE) {
                        for (k = 0; k < XTRANSCEIVER_COMM_CALL_ROWS; k++) {
                            if (call->rows[k].entry == XTRANSCEIVER_COMM_CALL_NONE) {
                                call->rows[k].entry = slot;
                                call->entries[slot].row = k;
                                call->rows[k].needsDraw = TRUE;
                                break;
                            }
                        }
                    } else {
                        call->rows[call->entries[slot].row].needsDraw = TRUE;
                    }
                    listChanged = TRUE;
                }
            }
        }
    }

    // Drops the machines no longer found, moving the rows below theirs up
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ENTRIES; i++) {
        if (call->entries[i].active == TRUE && call->entries[i].stale == TRUE) {
            u8 row;
            u8 k;

            for (row = call->entries[i].row; row < XTRANSCEIVER_COMM_CALL_ROWS - 1; row++) {
                if (call->rows[row + 1].entry == XTRANSCEIVER_COMM_CALL_NONE) {
                    break;
                }
                call->rows[row].entry = call->rows[row + 1].entry;
                call->entries[call->rows[row].entry].row = row;
                call->rows[row].needsDraw = TRUE;
            }
            call->rows[row].entry = XTRANSCEIVER_COMM_CALL_NONE;
            call->rows[row].needsDraw = TRUE;
            call->entries[i].row = XTRANSCEIVER_COMM_CALL_NONE;
            call->entries[i].active = FALSE;
            for (k = 0; k < XTRANSCEIVER_COMM_CALL_INVITES; k++) {
                if (i == call->invites[k]) {
                    call->invites[k] = XTRANSCEIVER_COMM_CALL_NONE;
                    menuChanged = TRUE;
                }
            }
            if (call->joinTarget == i) {
                call->joinTarget = XTRANSCEIVER_COMM_CALL_NONE;
                menuChanged = TRUE;
            }
            // Looks at the entry again, though it is no longer active
            i--;
            listChanged = TRUE;
        }
    }

    if (listChanged == TRUE) {
        XtransceiverCommCall_DrawRows(sys, call);
        menuChanged = TRUE;
        call->listDirty = TRUE;
    }
    if (menuChanged == TRUE && call->state == CALL_STATE_LIST) {
        XtransceiverCommCall_UpdateMenu(sys, call);
    }
}

static void XtransceiverCommCall_DrawRows(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    u8 count = 0;
    u8 i;

    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
        XtransceiverCommCall_DrawRow(sys, call, &call->rows[i], i);
    }
    for (i = 0; i < XTRANSCEIVER_COMM_CALL_ROWS; i++) {
        if (call->rows[i].entry != XTRANSCEIVER_COMM_CALL_NONE) {
            count++;
        }
    }
    if (call->rowCount != count) {
        if (count > XTRANSCEIVER_COMM_CALL_VISIBLE_ROWS) {
            u32 range = (count - XTRANSCEIVER_COMM_CALL_VISIBLE_ROWS) * XTRANSCEIVER_COMM_CALL_ROW_HEIGHT;

            CellActor_SetVisible(call->scrollBar, TRUE);
            if (call->scrollY > range) {
                call->scrollY = range;
            }
            call->scrollBarY = call->scrollY * XTRANSCEIVER_COMM_CALL_SCROLL_BAR_RANGE / range;
            if (call->scrollBarHeld == FALSE) {
                CellActorPosition pos;

                pos.x = 248;
                pos.y = call->scrollBarY + 24;
                CellActor_SetSurfacePosition(call->scrollBar, &pos, 1);
            }
        } else {
            CellActor_SetVisible(call->scrollBar, FALSE);
            call->scrollY = 0;
            call->listDirty = TRUE;
        }
        call->rowCount = count;
    }
}

static void XtransceiverCommCall_DrawRow(CommXtransceiverWork *sys, XtransceiverCommCall *call,
                                         XtransceiverCommCallRow *row, u8 index) {
    if (row->needsDraw != TRUE) {
        return;
    }
    if (row->entry != XTRANSCEIVER_COMM_CALL_NONE) {
        MessageData *messageData;
        PrintQueue *queue;
        StringBuf *name;
        StringBuf *str;
        XtransceiverCommCommBeacon *beacon;
        HeapID heapId;
        StringBuf *format;
        Font *font;
        XtransceiverCommCallEntry *entry;
        WordSet *wordSet;

        heapId = CommXtransceiver_GetHeapId(sys);
        font = CommXtransceiver_GetFont(sys);
        messageData = CommXtransceiver_GetMessageData(sys);
        queue = CommXtransceiver_GetPrintQueue(sys);
        entry = &call->entries[row->entry];
        wordSet = GFL_WordSetSystemCreateDefault(heapId);

        GFL_BitmapFill(BmpWindow_GetBitmap(row->window), 0);
        name = GFL_StringBufCreate(32, heapId);
        if (entry->gameServiceId == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
            GFL_StringBufLoadFixedString(name, XtransceiverCommBeacon_GetPlayerName(entry->beacon), 8);
        } else {
            GFL_StringBufLoadFixedString(name, ((XtransceiverCommCallFieldBeacon *)entry->beacon)->beacon.name, 8);
        }
        PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(row->window), 6, 0, name, font, 0x3c40);
        GFL_StringBufFree(name);

        format = GFL_MessageDataLoadStringBufferNew(messageData, 14);
        str = GFL_StringBufCreate(32, heapId);
        if (entry->gameServiceId == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
            WordSetNumber(wordSet, 0, XtransceiverCommBeacon_GetTrainerID(entry->beacon), 5, 2, TRUE);
        } else {
            WordSetNumber(wordSet, 0, ((XtransceiverCommCallFieldBeacon *)entry->beacon)->beacon.trainerId, 5, 2, TRUE);
        }
        GFL_WordSetFormatStringBuffer(wordSet, str, format);
        GFL_StringBufFree(format);
        PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(row->window), 80, 0, str, font, 0x3c40);
        GFL_StringBufFree(str);

        if (entry->gameServiceId == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
            StringBuf *memberFormat;
            StringBuf *members;

            beacon = entry->beacon;
            entry->memberCount = beacon->memberCount;
            memberFormat = GFL_MessageDataLoadStringBufferNew(messageData, 16);
            members = GFL_StringBufCreate(32, heapId);
            WordSetNumber(wordSet, 0, beacon->memberCount, 1, 0, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, members, memberFormat);
            GFL_StringBufFree(memberFormat);
            PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(row->window), 144, 0, members, font, 0x3c40);
            GFL_StringBufFree(members);
        } else {
            entry->memberCount = 0;
        }

        if (entry->gameServiceId == XTRANSCEIVER_COMM_CALL_SERVICE_XTRANSCEIVER_COMM) {
            if (((XtransceiverCommCommBeacon *)entry->beacon)->cameraEnabled == TRUE) {
                entry->cameraEnabled = TRUE;
            } else {
                entry->cameraEnabled = FALSE;
            }
        } else {
            XtransceiverCommCallFieldBeacon *fieldBeacon = entry->beacon;

            if (fieldBeacon->cameraEnabled == TRUE && fieldBeacon->cameraBlocked == FALSE) {
                entry->cameraEnabled = TRUE;
            } else {
                entry->cameraEnabled = FALSE;
            }
        }
        GFL_WordSetSystemFree(wordSet);
        row->printPending = TRUE;
    } else {
        XtransceiverCommCall_ClearWindowQueued(row->window);
    }
    row->needsDraw = FALSE;
}

static inline void XtransceiverCommCall_HideRow(XtransceiverCommCallRow *row) {
    CellActor_SetVisible(row->frame, FALSE);
    CellActor_SetVisible(row->check, FALSE);
    CellActor_SetVisible(row->camera, FALSE);
}

static void XtransceiverCommCall_UpdateRowActors(CommXtransceiverWork *sys, XtransceiverCommCall *call,
                                                 XtransceiverCommCallRow *row, u8 index) {
    s16 y;

    if (row->entry == XTRANSCEIVER_COMM_CALL_NONE) {
        XtransceiverCommCall_HideRow(row);
        return;
    }
    y = index * XTRANSCEIVER_COMM_CALL_ROW_HEIGHT - call->scrollY;
    if (y >= -XTRANSCEIVER_COMM_CALL_ROW_HEIGHT && y <= 160) {
        CellActorPosition pos;

        pos.x = 128;
        pos.y = y + 16;
        CellActor_SetSurfacePosition(row->frame, &pos, 1);
        CellActor_SetVisible(row->frame, TRUE);
        pos.x = 18;
        CellActor_SetSurfacePosition(row->check, &pos, 1);
        CellActor_SetVisible(row->check, TRUE);
        pos.x = 200;
        CellActor_SetSurfacePosition(row->camera, &pos, 1);
        if (call->entries[row->entry].cameraEnabled == TRUE) {
            CellActor_SetSequence(call->rows[index].camera, 18);
            CellActor_SetVisible(row->camera, TRUE);
        } else {
            CellActor_SetVisible(row->camera, FALSE);
        }
    } else {
        XtransceiverCommCall_HideRow(row);
    }
}

static void XtransceiverCommCall_UpdateMenu(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    u8 inviteCount = 0;
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    AppTaskMenuResource *res = CommXtransceiver_GetTaskMenuResource(sys);
    u8 i;

    for (i = 0; i < XTRANSCEIVER_COMM_CALL_INVITES; i++) {
        if (call->invites[i] != XTRANSCEIVER_COMM_CALL_NONE) {
            inviteCount++;
        }
    }
    if (call->joinTarget != XTRANSCEIVER_COMM_CALL_NONE) {
        if (call->menuMode != CALL_MENU_JOIN) {
            AppTaskMenuItem item = { 0 };

            XtransceiverCommCall_ClearWindowQueued(call->messageWindow);
            BmpWindow_ClearFrame(call->messageWindow, 1);
            if (call->menu != NULL) {
                AppTaskMenuWindow_Free(call->menu);
                call->menu = NULL;
            }
            item.str = GFL_MessageDataLoadStringBufferNew(messageData, 19);
            item.color = 0x39e3;
            item.type = 0;
            call->menu = AppTaskMenuWindow_Create(res, &item, 0, 21, 21, heapId);
            GFL_StringBufFree(item.str);
            call->menuMode = CALL_MENU_JOIN;
        }
    } else if (inviteCount != 0) {
        if (call->menuMode != CALL_MENU_CALL) {
            AppTaskMenuItem item = { 0 };

            XtransceiverCommCall_ClearWindowQueued(call->messageWindow);
            BmpWindow_ClearFrame(call->messageWindow, 1);
            if (call->menu != NULL) {
                AppTaskMenuWindow_Free(call->menu);
                call->menu = NULL;
            }
            item.str = GFL_MessageDataLoadStringBufferNew(messageData, 18);
            item.color = 0x39e3;
            item.type = 0;
            call->menu = AppTaskMenuWindow_Create(res, &item, 0, 21, 21, heapId);
            GFL_StringBufFree(item.str);
            call->menuMode = CALL_MENU_CALL;
        }
    } else if (call->menuMode != CALL_MENU_NONE) {
        if (call->menu != NULL) {
            AppTaskMenuWindow_Free(call->menu);
            call->menu = NULL;
        }
        if (call->rowCount != 0) {
            XtransceiverCommCall_PrintMessage(sys, call, 17);
        }
        call->menuMode = CALL_MENU_NONE;
    }
}

// Shows "nobody was found" on the top screen when the list empties, and the list's message when it fills again
static void XtransceiverCommCall_UpdateFoundMessage(CommXtransceiverWork *sys, XtransceiverCommCall *call) {
    if (call->rowCount != call->previousRowCount) {
        if (call->rowCount == 0) {
            XtransceiverCommCall_PrintInfo(sys, call, 28);
            call->showInfo = TRUE;
            XtransceiverCommCall_ClearWindowQueued(call->messageWindow);
            BmpWindow_ClearFrame(call->messageWindow, 1);
        } else if (call->previousRowCount == 0 && call->rowCount != 0) {
            XtransceiverCommCall_PrintMessage(sys, call, 17);
            CommXtransceiver_DeleteTimeIcon(sys);
            BmpWindow_ClearFrame(call->infoWindow, 1);
            XtransceiverCommCall_ClearWindow(call->infoWindow);
        }
        call->previousRowCount = call->rowCount;
    }
}

static BOOL XtransceiverCommCall_IsFriend(CommXtransceiverWork *sys, XtransceiverCommCall *call, const u16 *name,
                                          u32 id, u32 gender) {
    return WifiList_FindFriend(GameData_GetWifiList(CommXtransceiver_GetParam(sys)->gameData), name, id, gender, NULL);
}

static void XtransceiverCommCall_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommCall *call, u32 messageId) {
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(call->messageWindow), 15);
    str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(call->messageWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_DrawFrame(call->messageWindow, 2, 0x140, 9);
    call->messageWindowPending = TRUE;
}

static void XtransceiverCommCall_PrintInfo(CommXtransceiverWork *sys, XtransceiverCommCall *call, u32 messageId) {
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(call->infoWindow), 15);
    str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(call->infoWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_DrawFrame(call->infoWindow, 2, 0x140, 9);
    call->infoWindowPending = TRUE;
    call->showInfo = FALSE;
    CommXtransceiver_DeleteTimeIcon(sys);
}
