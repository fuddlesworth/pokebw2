#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_log_accessor_view.h"
#include "entralink/funfest_mission/funfest_mission_view.h"
#include "entralink/funfest_mission/funfest_mission_view_local.h"
#include "field/beacon/beacon_view_common.h"
#include "field/effect/effect_vblank_request.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/net/net_beacon_status.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/save_data/save_data_high_link.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_nsbtx_to_cell_actor.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/funfest_mission_view.h"

// The touch screen during a Funfest mission: its sequences, the log's panels and the tasks of its messages. The file's
// name is a guess, after the ROM's "fmission_view_setup.c". The names are ours

enum {
    SEQUENCE_MAIN,
    SEQUENCE_NEW_ENTRY,
    SEQUENCE_WAIT_TASKS,
    SEQUENCE_SCROLL,
    SEQUENCE_QUIT,
    SEQUENCE_5,
    SEQUENCE_6,
    SEQUENCE_7,
    SEQUENCE_8,
};

// The frames between two new entries, and those a message or a mark stays
#define ENTRY_WAIT 90
#define MESSAGE_WAIT 90

#define BUTTON_SIZE 24
// The sequences of a button's states
#define BUTTON_ANIM(button, state) ((u8)(((button) + 1) * FUNFEST_MISSION_VIEW_BUTTON_STATE_COUNT + (state)))
// The arrows' sequences with nothing further to scroll to
#define ANIM_UP_END 17
#define ANIM_DOWN_END 20
// The sequences of a panel's frame, by the kind of its entry, and those of a mark
#define ANIM_FRAME 0
#define ANIM_MARK 20

// Bits required by the arrow buttons, independent of the scroll-direction enum
#define FUNFEST_MISSION_VIEW_SCROLL_NEWER_AVAILABLE (1 << 0)
#define FUNFEST_MISSION_VIEW_SCROLL_OLDER_AVAILABLE (1 << 1)

// Which way the list scrolls: to older entries, or to newer ones. The first is also how a new entry comes in
// 2 is unused
enum {
    SCROLL_OLDER,
    SCROLL_NEWER,
    // Only takes a free panel
    SCROLL_NONE = 3,
};

// Where a panel's parts are, from its corner
#define PANEL_MARK_X 16
#define PANEL_MARK_Y 0
#define PANEL_ICON_X 16
#define PANEL_ICON_Y 16
#define PANEL_NAME_X 48
#define PANEL_NAME_Y 4
#define PANEL_TEXT_X 48
#define PANEL_TEXT_Y 20
#define PANEL_SCORE_X 128
#define PANEL_SCORE_Y 4

// The first palette of the panels' icons
#define PANEL_ICON_PALETTE 9

typedef struct {
    u32 x;
    u32 y;
} FunfestMissionViewTouch;

// Where a button is, and when it can be touched: always, or only while the list can scroll that way
typedef struct {
    u8 x;
    u8 y;
    u8 scroll;
} FunfestMissionViewButton;

typedef struct {
    u8 timer;
    FunfestMissionViewPanel *panel;
    FunfestMissionView *view;
} FunfestMissionViewMarkTask;

typedef struct {
    u8 seq;
    u8 dir;
    u32 unk4;
    FunfestMissionViewPanel *panel;
    FunfestMissionView *view;
    u32 unk10;
    int *pending;
} FunfestMissionViewPanelTask;

typedef struct {
    u8 seq;
    u8 timer;
    int wait;
    FunfestMissionView *view;
    int *pending;
} FunfestMissionViewMessageTask;

typedef struct {
    u8 seq;
    u8 unk1;
    u8 timer;
    u8 unk3;
    u8 unk4;
    u8 button;
    int wait;
    u32 passPower;
    int received;
    FunfestMissionView *view;
    int *pending;
} FunfestMissionViewPassPowerTask;

typedef struct {
    u8 seq;
    u8 unk1;
    u8 timer;
    u8 unk3;
    u8 unk4;
    u8 button;
    int wait;
    u32 unkC[4];
    FunfestMissionView *view;
    int *pending;
} FunfestMissionViewQuitTask;

static int FunfestMissionView_SequenceMain(FunfestMissionView *view);
static int FunfestMissionView_SequenceNewEntry(FunfestMissionView *view);
static int FunfestMissionView_SequenceWaitTasks(FunfestMissionView *view);
static int FunfestMissionView_SequenceScroll(FunfestMissionView *view);
static int FunfestMissionView_SequenceQuit(FunfestMissionView *view);
static int FunfestMissionView_Sequence5(FunfestMissionView *view);
static void FunfestMissionView_SetDimmed(FunfestMissionView *view, BOOL dimmed);
static void FunfestMissionView_DrawAll(FunfestMissionView *view);
static int FunfestMissionView_CheckTouch(FunfestMissionView *view);
static int FunfestMissionView_GetHeldScroll(FunfestMissionView *view);
static BOOL FunfestMissionView_CheckGreeting(FunfestMissionView *view);
static BOOL FunfestMissionView_CheckPassPower(FunfestMissionView *view);
static BOOL FunfestMissionView_CheckNewEntry(FunfestMissionView *view);
static void FunfestMissionView_UpdateMemberCount(FunfestMissionView *view);
static void FunfestMissionView_ScrollOn(FunfestMissionView *view);
static BOOL FunfestMissionView_AddNewEntry(FunfestMissionView *view);
static BOOL FunfestMissionView_Quit(FunfestMissionView *view);
static int FunfestMissionView_GetTouchedButton(FunfestMissionView *view, FunfestMissionViewTouch *touch);
static void FunfestMissionView_LoadMessage(FunfestMissionView *view, u8 messageId);
static void FunfestMissionView_PrintMessage(FunfestMissionView *view, StringBuf *stringBuffer, int *pending);
static void FunfestMissionView_DrawMission(FunfestMissionView *view);
static void FunfestMissionView_DrawMemberCount(FunfestMissionView *view, int *pending);
static void FunfestMissionView_SetButtonsVisible(FunfestMissionView *view, BOOL visible);
static void FunfestMissionView_UpdateArrows(FunfestMissionView *view);
static void FunfestMissionViewPanel_SetVisible(FunfestMissionViewPanel *panel, BOOL visible);
static void FunfestMissionViewPanel_SetMarkVisible(FunfestMissionViewPanel *panel, BOOL visible);
static void FunfestMissionViewPanel_Clear(FunfestMissionViewPanel *panel);
static void FunfestMissionViewPanel_Set(FunfestMissionViewPanel *panel, u8 logIndex, u8 slot);
static FunfestMissionViewPanel *FunfestMissionView_GetFreePanel(FunfestMissionView *view, int dir);
static void FunfestMissionView_LoadPanelIcon(FunfestMissionView *view, FunfestMissionViewPanel *panel);
static int FunfestMissionView_GetEntryFrame(FunfestMissionView *view, u32 kind, u32 value);
static void FunfestMissionView_TransferPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel);
static void FunfestMissionView_PrintPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel,
                                          FunfestMissionLogEntry *entry);
static void FunfestMissionView_ShowPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel);
static BOOL FunfestMissionView_ShowPanelWhenPrinted(FunfestMissionView *view, FunfestMissionViewPanel *panel);
static void FunfestMissionView_DrawPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel,
                                         FunfestMissionLogEntry *entry);
static void FunfestMissionViewPanel_SetPosition(FunfestMissionViewPanel *panel, s16 x, s16 y);
static void FunfestMissionView_StartPanelMark(FunfestMissionView *view, FunfestMissionViewPanel *panel);
static void FunfestMissionView_MarkTask(TCBEx *task, void *data);
static void FunfestMissionView_Scroll(FunfestMissionView *view, int dir);
static void FunfestMissionView_StartScroll(FunfestMissionView *view, int dir, u8 nextSequence);
static void FunfestMissionView_AddPanel(FunfestMissionView *view, FunfestMissionLogEntry *entry, u8 logIndex, int dir,
                                        BOOL mark);
static void FunfestMissionView_PanelTask(TCBEx *task, void *data);
static void FunfestMissionView_ShowMessage(FunfestMissionView *view, u8 messageId);
static void FunfestMissionView_StartMessage(FunfestMissionView *view, StringBuf *stringBuffer, int *pending);
static void FunfestMissionView_MessageTask(TCBEx *task, void *data);
static BOOL FunfestMissionView_OfferEntryPassPower(FunfestMissionView *view, FunfestMissionLogEntry *entry);
static BOOL FunfestMissionView_OfferPassPower(FunfestMissionView *view, u32 passPower, StringBuf *name, int received);
static BOOL FunfestMissionView_StartPassPower(FunfestMissionView *view, u32 passPower, int received, int *pending);
static void FunfestMissionView_PassPowerTask(TCBEx *task, void *data);
static void FunfestMissionView_StartQuit(FunfestMissionView *view);
static void FunfestMissionView_StartQuitTask(FunfestMissionView *view, int *pending);
static void FunfestMissionView_QuitTask(TCBEx *task, void *data);

// The player's own icon: the models of the boy and the girl, whose textures are loaded
static const u32 sFunfestMissionViewPlayerModels[2] = { 209, 218 };
// The sounds of a player's words, by their mark
static const u16 sFunfestMissionViewWordsSE[4] = { SEQ_SE_SW_FES_02, SEQ_SE_SW_FES_08, SEQ_SE_SW_FES_09,
                                                   SEQ_SE_SW_FES_10 };
// The palette of each look's icon
static const u8 sFunfestMissionViewLookPalettes[FUNFEST_MISSION_VIEW_LOOK_COUNT] = { 2, 3, 6, 5, 4, 5, 2, 0,
                                                                                     1, 3, 6, 5, 4, 7, 7, 0 };

static const FunfestMissionViewButton sFunfestMissionViewButtons[FUNFEST_MISSION_VIEW_BUTTON_COUNT] = {
    { 164, 172, 0 },
    { 196, 172, 0 },
    { 228, 172, 0 },
    { 16, 172, 0 },
    { 88, 172, FUNFEST_MISSION_VIEW_SCROLL_NEWER_AVAILABLE },
    { 112, 172, FUNFEST_MISSION_VIEW_SCROLL_OLDER_AVAILABLE },
};

FunfestMissionView *FunfestMissionView_Create(GameSystem *gsys, FieldSubscreen *subscreen) {
    FunfestMissionView *view = FunfestMissionViewSetup_Create(gsys, subscreen);

    view->printNow = TRUE;
    FunfestMissionView_DrawAll(view);
    view->printNow = FALSE;
    view->active = FALSE;
    FunfestMissionView_SetDimmed(view, TRUE);
    return view;
}

void FunfestMissionView_Free(FunfestMissionView *view) {
    FunfestMissionViewSetup_Free(view);
}

void FunfestMissionView_Update(FunfestMissionView *view, BOOL active) {
    if (view->active != active) {
        BOOL locked;

        if (view->eventRunning && !active) {
            locked = TRUE;
        } else {
            locked = FALSE;
        }
        if (!locked) {
            view->active = active;
            FunfestMissionView_SetDimmed(view, active ? FALSE : TRUE);
        }
    }
    if (view->eventRequest != FUNFEST_MISSION_VIEW_EVENT_NONE) {
        if (!active) {
            FunfestMissionViewSetup_ClearEventRequest(view);
        }
        return;
    }
    if (!active) {
        return;
    }
    GFL_TCBExManagerUpdate(view->tcbManager);
    switch (view->seq) {
    case SEQUENCE_MAIN:
        view->seq = FunfestMissionView_SequenceMain(view);
        break;
    case SEQUENCE_NEW_ENTRY:
        view->seq = FunfestMissionView_SequenceNewEntry(view);
        break;
    case SEQUENCE_WAIT_TASKS:
        view->seq = FunfestMissionView_SequenceWaitTasks(view);
        break;
    case SEQUENCE_SCROLL:
        view->seq = FunfestMissionView_SequenceScroll(view);
        break;
    case SEQUENCE_QUIT:
        view->seq = FunfestMissionView_SequenceQuit(view);
        break;
    case SEQUENCE_5:
        view->seq = FunfestMissionView_Sequence5(view);
        break;
    case SEQUENCE_6:
    case SEQUENCE_7:
    case SEQUENCE_8:
        break;
    }
}

BOOL FunfestMissionView_IsPrinting(FunfestMissionView *view) {
    return PrintQueue_Main(view->printQueue);
}

GameEvent *FunfestMissionView_CheckEvent(FunfestMissionView *view, BOOL enabled) {
    return FunfestMissionViewSetup_CheckEvent(view, enabled);
}

static int FunfestMissionView_SequenceMain(FunfestMissionView *view) {
    int next;

    FunfestMissionView_UpdateMemberCount(view);
    if (FunfestMissionView_CheckGreeting(view)) {
        view->wait = ENTRY_WAIT;
        return SEQUENCE_WAIT_TASKS;
    }
    WirelessScanDwc_GetStatus(view->wifiList);
    next = FunfestMissionView_CheckTouch(view);
    if (next != SEQUENCE_MAIN) {
        return next;
    }
    if (view->wait != 0) {
        view->wait--;
        return SEQUENCE_MAIN;
    }
    if (FunfestMissionView_CheckPassPower(view) == TRUE) {
        view->wait = ENTRY_WAIT;
        return SEQUENCE_WAIT_TASKS;
    }
    if (!FunfestMissionView_CheckNewEntry(view)) {
        return SEQUENCE_MAIN;
    }
    view->wait = ENTRY_WAIT;
    return SEQUENCE_NEW_ENTRY;
}

static int FunfestMissionView_SequenceNewEntry(FunfestMissionView *view) {
    if (!FunfestMissionView_AddNewEntry(view)) {
        return SEQUENCE_NEW_ENTRY;
    }
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL, FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL);
    view->subSequence = 0;
    return SEQUENCE_MAIN;
}

static int FunfestMissionView_SequenceWaitTasks(FunfestMissionView *view) {
    if (view->pending != 0) {
        return SEQUENCE_WAIT_TASKS;
    }
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL, FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL);
    return SEQUENCE_MAIN;
}

// Scrolls on for as long as the arrow is held
static int FunfestMissionView_SequenceScroll(FunfestMissionView *view) {
    if (!view->scrollEnd) {
        int dir = FunfestMissionView_GetHeldScroll(view);

        if (dir != view->scrollDirection || dir == -1) {
            view->scrollEnd = TRUE;
        }
        view->scrollFrames++;
    }
    if (view->scrollEnd) {
        if (view->pending > 0) {
            return SEQUENCE_SCROLL;
        }
        view->scrollEnd = FALSE;
        view->scrollFrames = 0;
        view->scrolling = FALSE;
        FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL,
                                          FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL);
        BeaconView_SetPrintTimeLimit(view->printQueue, FALSE);
        return view->scrollNextSequence;
    }
    if (view->pending == 0) {
        FunfestMissionView_ScrollOn(view);
    }
    return SEQUENCE_SCROLL;
}

static int FunfestMissionView_SequenceQuit(FunfestMissionView *view) {
    if (!FunfestMissionView_Quit(view)) {
        return SEQUENCE_QUIT;
    }
    view->subSequence = 0;
    return SEQUENCE_MAIN;
}

static int FunfestMissionView_Sequence5(FunfestMissionView *view) {
    view->subSequence = 0;
    return SEQUENCE_MAIN;
}

// Darkens the screen's palettes and blends the field's screen
static void FunfestMissionView_SetDimmed(FunfestMissionView *view, BOOL dimmed) {
    if (dimmed) {
        PaletteFade_BlendBuffer(view->fade, PALFADE_BUFFER_SUB_BG, 0, 0xe0, 6, 0);
        PaletteFade_BlendBuffer(view->fade, PALFADE_BUFFER_SUB_OBJ, 0, 0xe0, 6, 0);
        FieldDisplayControl_RequestSetAlphaB(view->displayControl, 5, 30, 10, 6);
    } else {
        PaletteFade_BlendBuffer(view->fade, PALFADE_BUFFER_SUB_BG, 0, 0xe0, 0, 0);
        PaletteFade_BlendBuffer(view->fade, PALFADE_BUFFER_SUB_OBJ, 0, 0xe0, 0, 0);
        FieldDisplayControl_RequestSetAlphaB(view->displayControl, 4, 30, 13, 3);
    }
}

static void FunfestMissionView_DrawAll(FunfestMissionView *view) {
    int i;

    view->memberCount = LinkFestival_GetMemberCount(view->festival);
    PaletteFade_SetTransferAll(view->fade, TRUE);
    for (i = 0; i < view->logVisible; i++) {
        u8 top = view->logTop;
        int logIndex;
        FunfestMissionViewPanel *panel;

        FunfestMissionLogFV_GetEntry(view->log, view->entry, top + i);
        logIndex = FunfestMissionLogFV_GetIndex(view->log, top + i);
        panel = FunfestMissionView_GetFreePanel(view, SCROLL_NONE);
        FunfestMissionViewPanel_Set(panel, logIndex, i);
        FunfestMissionView_DrawPanel(view, panel, view->entry);
        FunfestMissionViewPanel_SetVisible(panel, TRUE);
    }
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL, FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL);
    if (view->passPower == PASS_POWER_NONE) {
        BeaconView_SetActorAnim(
            view->buttons[FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER],
            BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER, FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED));
    }
    GFL_NetSetIconScreen(FALSE, view->tmpHeapId);
    FunfestMissionView_DrawMission(view);
    FunfestMissionView_DrawMemberCount(view, &view->memberPending);
}

// Starts what the button touched this frame does, and returns the sequence to go on with
static int FunfestMissionView_CheckTouch(FunfestMissionView *view) {
    FunfestMissionViewTouch touch;
    int button;

    if (!GFL_HIDGetTouchPressedPoint(&touch.x, &touch.y)) {
        return SEQUENCE_MAIN;
    }
    button = FunfestMissionView_GetTouchedButton(view, &touch);
    if (button != -1) {
        switch (button) {
        case FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER:
            FunfestMissionViewSetup_RequestEvent(view, FUNFEST_MISSION_VIEW_EVENT_PASS_POWER);
            break;
        case FUNFEST_MISSION_VIEW_BUTTON_GREETING:
            FunfestMissionViewSetup_RequestEvent(view, FUNFEST_MISSION_VIEW_EVENT_GREETING);
            break;
        case FUNFEST_MISSION_VIEW_BUTTON_QUIT:
            return SEQUENCE_QUIT;
        case FUNFEST_MISSION_VIEW_BUTTON_INFO:
            FunfestMissionViewSetup_RequestEvent(view, FUNFEST_MISSION_VIEW_EVENT_INFO);
            break;
        case FUNFEST_MISSION_VIEW_BUTTON_UP:
        case FUNFEST_MISSION_VIEW_BUTTON_DOWN:
            FunfestMissionView_StartScroll(view, (button - FUNFEST_MISSION_VIEW_BUTTON_UP) ^ 1, SEQUENCE_MAIN);
            return SEQUENCE_SCROLL;
        }
        return SEQUENCE_MAIN;
    }
    return SEQUENCE_MAIN;
}

// The way of the arrow that is held, or -1
static int FunfestMissionView_GetHeldScroll(FunfestMissionView *view) {
    FunfestMissionViewTouch touch;
    u32 arrow;

    if (!GFL_HIDGetTouchHeldPoint(&touch.x, &touch.y)) {
        return -1;
    }
    arrow = FunfestMissionView_GetTouchedButton(view, &touch) - FUNFEST_MISSION_VIEW_BUTTON_UP;
    if (arrow <= FUNFEST_MISSION_VIEW_BUTTON_DOWN - FUNFEST_MISSION_VIEW_BUTTON_UP) {
        return arrow ^ 1;
    }
    return -1;
}

// Shows the player's new greeting, once it was changed
static BOOL FunfestMissionView_CheckGreeting(FunfestMissionView *view) {
    u16 *changed = (u16 *)BeaconStatus_GetGreetingChanged(view->beaconStatus);

    if (*changed == 0) {
        return FALSE;
    }
    *changed = 0;
    GFL_WordSetSetStringBuffer(view->wordSet, 0, BeaconStatus_GetGreeting(view->beaconStatus), view->gender, 1, 2);
    FunfestMissionView_ShowMessage(view, FunfestMissionView_Text_Said);
    return TRUE;
}

static BOOL FunfestMissionView_CheckPassPower(FunfestMissionView *view) {
    int received;
    u32 passPower = FunfestMissionLogFV_GetPassPower(view->passPowers, view->tmpString, &received);

    if (passPower == PASS_POWER_NONE) {
        return FALSE;
    }
    return FunfestMissionView_OfferPassPower(view, passPower, view->tmpString, received);
}

// Moves the next new entry into the view's log
static BOOL FunfestMissionView_CheckNewEntry(FunfestMissionView *view) {
    if (!FunfestMissionLogFV_PopEntry(view->newLog, view->newEntry)) {
        return FALSE;
    }
    view->newOffset = FunfestMissionLogFV_PushEntry(view->log, view->newEntry);
    view->newIndex = FunfestMissionLogFV_GetIndex(view->log, view->newOffset);
    view->unk5C = 0;
    view->previousCount = view->logCount;
    if (view->logCount < FUNFEST_MISSION_LOG_MAX) {
        view->logCount++;
        if (view->logCount <= FUNFEST_MISSION_VIEW_PANEL_COUNT) {
            view->logVisible = view->logCount;
        }
    }
    return TRUE;
}

static void FunfestMissionView_UpdateMemberCount(FunfestMissionView *view) {
    u8 count = LinkFestival_GetMemberCount(view->festival);

    if (count > view->memberCount && view->memberPending == 0) {
        view->memberCount = count;
        FunfestMissionView_DrawMemberCount(view, &view->memberPending);
    }
}

static void FunfestMissionView_ScrollOn(FunfestMissionView *view) {
    FunfestMissionView_Scroll(view, view->scrollDirection);
}

void FunfestMissionView_SetButtonState(FunfestMissionView *view, u32 button, u32 state) {
    u8 mask;

    if (button == FUNFEST_MISSION_VIEW_BUTTON_ALL) {
        mask = 0xff;
    } else {
        mask = 1 << button;
    }
    if ((mask & (1 << FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER)) && view->passPower != PASS_POWER_NONE) {
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER, state));
    }
    if (mask & (1 << FUNFEST_MISSION_VIEW_BUTTON_GREETING)) {
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_GREETING],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_GREETING, state));
    }
    if (mask & (1 << FUNFEST_MISSION_VIEW_BUTTON_QUIT)) {
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_QUIT],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_QUIT, state));
    }
    if (mask & (1 << FUNFEST_MISSION_VIEW_BUTTON_INFO)) {
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_INFO],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_INFO, state));
    }
    if (mask & ((1 << FUNFEST_MISSION_VIEW_BUTTON_UP) | (1 << FUNFEST_MISSION_VIEW_BUTTON_DOWN))) {
        if (state == FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL) {
            FunfestMissionView_UpdateArrows(view);
            return;
        }
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_UP],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_UP, state));
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_DOWN],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_DOWN, state));
    }
}

BOOL FunfestMissionView_IsButtonAnimating(FunfestMissionView *view, int button) {
    return CellActor_IsAnimActive(view->buttons[button]);
}

void FunfestMissionView_TransferPanels(FunfestMissionView *view) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_COUNT; i++) {
        FunfestMissionViewPanel *panel = &view->panels[i];

        if (panel->logIndex != FUNFEST_MISSION_VIEW_PANEL_NONE && panel->dirty) {
            FunfestMissionView_TransferPanel(view, panel);
        }
    }
}

// Brings the new entry in at the top of the list, and offers the Pass Power of one that another player used
enum {
    STEP_ADD_PANEL,
    STEP_OFFER_PASS_POWER,
};

static BOOL FunfestMissionView_AddNewEntry(FunfestMissionView *view) {
    if (view->pending != 0) {
        return FALSE;
    }
    switch (view->subSequence) {
    case STEP_ADD_PANEL: {
        u32 kind;
        u32 se;

        FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL,
                                          FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
        kind = FunfestMissionLogEntryFV_GetKind(view->newEntry);
        switch (kind) {
        case LOG_KIND_TEXT:
            se = sFunfestMissionViewWordsSE[FunfestMissionLogEntryFV_GetValue(view->newEntry) %
                                            NELEMS(sFunfestMissionViewWordsSE)];
            break;
        case LOG_KIND_JOIN:
            if (view->memberCount < 10) {
                se = SEQ_SE_SW_FES_11;
            } else {
                se = SEQ_SE_SW_FES_12;
            }
            break;
        default:
            if (FunfestMissionConfig_IsTarget(view->config, kind, FunfestMissionLogEntryFV_GetValue(view->newEntry))) {
                se = SEQ_SE_SW_FES_03;
            } else {
                se = SEQ_SE_SYS_11;
            }
            break;
        }
        BeaconView_PlaySE(se);
        if (view->logTop != 0) {
            view->newOffset = view->logTop;
            FunfestMissionLogFV_GetEntry(view->log, view->newEntry, view->newOffset);
            view->newIndex = FunfestMissionLogFV_GetIndex(view->log, view->newOffset);
        }
        FunfestMissionView_AddPanel(view, view->newEntry, view->newIndex, SCROLL_NEWER, view->logTop == 0);
        view->logTop = view->newOffset;
        view->subSequence++;
        break;
    }
    case STEP_OFFER_PASS_POWER:
        if (FunfestMissionLogEntryFV_IsOwn(view->newEntry) ||
            FunfestMissionLogEntryFV_GetKind(view->newEntry) != LOG_KIND_PASS_POWER) {
            return TRUE;
        }
        if (!FunfestMissionView_OfferEntryPassPower(view, view->newEntry)) {
            return TRUE;
        }
        view->subSequence++;
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

enum {
    STEP_START_QUIT,
    STEP_WAIT_QUIT,
};

// Asks whether to quit the mission, and waits for the answer's tasks
static BOOL FunfestMissionView_Quit(FunfestMissionView *view) {
    switch (view->subSequence) {
    case STEP_START_QUIT:
        BeaconView_SetPrintTimeLimit(view->printQueue, TRUE);
        FunfestMissionView_StartQuit(view);
        view->subSequence++;
        break;
    case STEP_WAIT_QUIT:
        if (view->pending == 0) {
            BeaconView_SetPrintTimeLimit(view->printQueue, FALSE);
            view->subSequence = 0;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The button at a point that can be touched now, or -1
static int FunfestMissionView_GetTouchedButton(FunfestMissionView *view, FunfestMissionViewTouch *touch) {
    TouchRect rects[2];
    u8 scroll = 0;
    int i;

    rects[1].top = TOUCH_RECT_END;
    if (view->logTop != 0) {
        scroll |= FUNFEST_MISSION_VIEW_SCROLL_NEWER_AVAILABLE;
    }
    if (view->logTop + view->logVisible < view->logCount) {
        scroll |= FUNFEST_MISSION_VIEW_SCROLL_OLDER_AVAILABLE;
    }
    for (i = 0; i < FUNFEST_MISSION_VIEW_BUTTON_COUNT; i++) {
        if ((u8)(CellActor_GetSequence(view->buttons[i]) - (i + 1) * FUNFEST_MISSION_VIEW_BUTTON_STATE_COUNT) %
                FUNFEST_MISSION_VIEW_BUTTON_STATE_COUNT >=
            FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED) {
            continue;
        }
        if (sFunfestMissionViewButtons[i].scroll != 0 && !(sFunfestMissionViewButtons[i].scroll & scroll)) {
            continue;
        }
        rects[0].top = sFunfestMissionViewButtons[i].y;
        rects[0].bottom = rects[0].top + BUTTON_SIZE;
        rects[0].left = sFunfestMissionViewButtons[i].x;
        rects[0].right = rects[0].left + BUTTON_SIZE;
        if (GFL_HIDGetTouchRectAt(rects, touch->x, touch->y) == TOUCH_RECT_NONE) {
            continue;
        }
        if (sFunfestMissionViewButtons[i].scroll == 0) {
            BeaconView_PlaySE(SEQ_SE_SYS_79);
        }
        return i;
    }
    return -1;
}

// Loads a message with the word set's words into view->message
static void FunfestMissionView_LoadMessage(FunfestMissionView *view, u8 messageId) {
    GFL_MessageDataLoadStringBuffer(view->messageData, messageId, view->tmpString);
    GFL_WordSetFormatStringBuffer(view->wordSet, view->message, view->tmpString);
}

static void FunfestMissionView_PrintMessage(FunfestMissionView *view, StringBuf *stringBuffer, int *pending) {
    BeaconViewWindow_Print(&view->wins[FUNFEST_MISSION_VIEW_WINDOW_MESSAGE].win, stringBuffer, 0, 0, 9,
                           PRINT_COLOR(1, 2, 9), pending, view->printNow);
}

// Draws the mission's name, centered, and what it wants
static void FunfestMissionView_DrawMission(FunfestMissionView *view) {
    int x;

    FunfestMission_GetMessage(view->funfestText, view->message, view->config, view->tmpHeapId);
    x = (184 - (int)GFL_FontGetBlockWidth(view->message, view->font, 0)) / 2;
    BeaconViewWindow_Print(&view->wins[FUNFEST_MISSION_VIEW_WINDOW_MISSION].win, view->message, (u8)x, 4, 13,
                           PRINT_COLOR(1, 2, 13), NULL, view->printNow);
    WordSetNumber(view->wordSet, 0, view->config->info.count, 4, 1, TRUE);
    FunfestMissionView_LoadMessage(view, view->config->info.targetKind);
    BeaconViewWindow_Print(&view->wins[FUNFEST_MISSION_VIEW_WINDOW_GOAL].win, view->message, 0, 0, 13,
                           PRINT_COLOR(1, 2, 13), NULL, view->printNow);
}

static void FunfestMissionView_DrawMemberCount(FunfestMissionView *view, int *pending) {
    GFL_BitmapFill(view->wins[FUNFEST_MISSION_VIEW_WINDOW_MEMBERS].win.bitmap, 13);
    WordSetNumber(view->wordSet, 0, view->memberCount, 3, 1, TRUE);
    FunfestMissionView_LoadMessage(view, FunfestMissionView_Text_Participants);
    BeaconViewWindow_PrintEx(&view->wins[FUNFEST_MISSION_VIEW_WINDOW_MEMBERS].win, view->message, 0, 0, 13,
                             PRINT_COLOR(1, 2, 13), pending, view->printNow, FALSE);
}

// Shows or hides the buttons that a menu covers
static void FunfestMissionView_SetButtonsVisible(FunfestMissionView *view, BOOL visible) {
    CellActor_SetVisible(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER], visible);
    CellActor_SetVisible(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_GREETING], visible);
    CellActor_SetVisible(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_QUIT], visible);
    CellActor_SetVisible(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_UP], visible);
    CellActor_SetVisible(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_DOWN], visible);
}

// Shows each arrow as usable or not, by whether the list can scroll its way
static void FunfestMissionView_UpdateArrows(FunfestMissionView *view) {
    if (view->logTop == 0) {
        CellActor_SetSequence(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_UP], ANIM_UP_END);
    } else {
        CellActor_SetSequence(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_UP],
                              BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_UP, FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL));
    }
    if (view->logTop + view->logVisible < view->logCount) {
        CellActor_SetSequence(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_DOWN],
                              BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_DOWN, FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL));
    } else {
        CellActor_SetSequence(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_DOWN], ANIM_DOWN_END);
    }
}

static void FunfestMissionViewPanel_SetVisible(FunfestMissionViewPanel *panel, BOOL visible) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
        BmpOam_ActorSetDrawEnable(panel->lines[i].actor, visible);
    }
    if (!visible) {
        FunfestMissionViewPanel_SetMarkVisible(panel, visible);
    }
    CellActor_SetVisible(panel->icon, visible);
    CellActor_SetVisible(panel->frame, visible);
}

static void FunfestMissionViewPanel_SetMarkVisible(FunfestMissionViewPanel *panel, BOOL visible) {
    CellActor_SetVisible(panel->markActor, visible);
}

static void FunfestMissionViewPanel_Clear(FunfestMissionViewPanel *panel) {
    int i;

    if (panel->markTask != NULL) {
        GFL_TCBExRequestEnd(panel->markTask);
        panel->markTask = NULL;
        panel->mark = 0;
    }
    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
        GFL_BitmapFill(panel->lines[i].bitmap, 0);
        GFL_StringBufClear(panel->strs[i]);
    }
    panel->logIndex = FUNFEST_MISSION_VIEW_PANEL_NONE;
    panel->slot = 0;
    panel->look = 0;
    panel->mark = 0;
    panel->frameKind = FUNFEST_MISSION_VIEW_FRAME_DEFAULT;
}

static void FunfestMissionViewPanel_Set(FunfestMissionViewPanel *panel, u8 logIndex, u8 slot) {
    FunfestMissionViewPanel_Clear(panel);
    panel->logIndex = logIndex;
    panel->slot = slot;
}

// A panel that shows nothing, or else the one that scrolls out: the first when the list scrolls to older entries,
// the last when it scrolls to newer ones
static FunfestMissionViewPanel *FunfestMissionView_GetFreePanel(FunfestMissionView *view, int dir) {
    int i;
    u32 slot;

    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_COUNT; i++) {
        if (view->panels[i].logIndex == FUNFEST_MISSION_VIEW_PANEL_NONE) {
            return &view->panels[i];
        }
    }
    if (dir == SCROLL_NONE) {
        return NULL;
    }
    slot = (dir == SCROLL_OLDER) ? 0 : FUNFEST_MISSION_VIEW_PANEL_COUNT - 1;
    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_COUNT; i++) {
        if (view->panels[i].slot == slot) {
            return &view->panels[i];
        }
    }
    return NULL;
}

// Gives the panel's icon the look of its player: the icon of the look, or the player's own model for an own entry
static void FunfestMissionView_LoadPanelIcon(FunfestMissionView *view, FunfestMissionViewPanel *panel) {
    if (!panel->own) {
        u8 color;

        CellActorSystem_ReplaceCharData(
            view->res[FUNFEST_MISSION_VIEW_RESOURCE_ICON].lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[panel->index],
            view->iconChars[panel->look].data);
        color = sFunfestMissionViewLookPalettes[panel->look] * 16;
        PaletteFade_LoadData(view->fade, &view->iconPalettes[color], PALFADE_BUFFER_SUB_OBJ,
                             (panel->index + PANEL_ICON_PALETTE) * 16, 0x20);
    } else {
        NsbtxToCellActorWork_LoadTextureEx(
            panel->icon, ARCID_MMODEL_GRA, sFunfestMissionViewPlayerModels[panel->gender], 3, 4, 4, 0,
            CELL_ACTOR_VRAM_SUB, view->fade, panel->index + PANEL_ICON_PALETTE, view->tmpHeapId);
    }
}

// Selects a frame for player text, start/join notices or matching targets, and other entries
static int FunfestMissionView_GetEntryFrame(FunfestMissionView *view, u32 kind, u32 value) {
    switch (kind) {
    case LOG_KIND_TEXT:
        return FUNFEST_MISSION_VIEW_FRAME_PLAYER_TEXT;
    case LOG_KIND_START:
    case LOG_KIND_JOIN:
        return FUNFEST_MISSION_VIEW_FRAME_START_JOIN_OR_TARGET;
    }
    if (FunfestMissionConfig_IsTarget(view->config, kind, value)) {
        return FUNFEST_MISSION_VIEW_FRAME_START_JOIN_OR_TARGET;
    }
    return FUNFEST_MISSION_VIEW_FRAME_DEFAULT;
}

static void FunfestMissionView_TransferPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
        BmpOam_ActorBmpTrans(panel->lines[i].actor);
    }
    panel->dirty = FALSE;
}

// Takes what the panel shows from an entry, and prints its lines: the name, what was done and the score
static void FunfestMissionView_PrintPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel,
                                          FunfestMissionLogEntry *entry) {
    u32 kind = FunfestMissionLogEntryFV_GetKind(entry);
    int i;

    panel->gender = FunfestMissionLogEntryFV_GetGender(entry);
    panel->own = FunfestMissionLogEntryFV_IsOwn(entry);
    panel->value = FunfestMissionLogEntryFV_GetValue(entry);
    panel->frameKind = FunfestMissionView_GetEntryFrame(view, kind, panel->value);
    panel->look = FunfestMissionLogEntryFV_GetLook(entry);
    FunfestMissionLogEntry_GetName(entry, panel->strs[FUNFEST_MISSION_VIEW_PANEL_LINE_NAME]);
    WordSetNumber(view->wordSet, 0, FunfestMissionLogEntryFV_GetScore(entry), 4, 1, TRUE);
    GFL_MessageDataLoadStringBuffer(view->messageData, FunfestMissionView_Text_Score, view->tmpString);
    GFL_WordSetFormatStringBuffer(view->wordSet, panel->strs[FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE], view->tmpString);
    FunfestMissionLogEntryFV_SetWords(entry, view->wordSet, view->heapId);
    GFL_MessageDataLoadStringBuffer(view->messageData, kind + FunfestMissionView_Text_Score, view->tmpString);
    GFL_WordSetFormatStringBuffer(view->wordSet, panel->strs[FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE], view->tmpString);
    {
        u16 colors[2] = { PRINT_COLOR(15, 3, 0), PRINT_COLOR(6, 5, 0) };
        int textX = 0;

        if (panel->frameKind == FUNFEST_MISSION_VIEW_FRAME_PLAYER_TEXT) {
            colors[0] = PRINT_COLOR(2, 3, 0);
            colors[1] = PRINT_COLOR(6, 4, 0);
            textX = 6;
        }
        if (view->printNow) {
            for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
                GFL_TextRendererDrawToBitmapEx(
                    panel->lines[i].bitmap, (i == FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE) ? textX : 0, 0,
                    panel->strs[i], view->font, colors[i == FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE]);
            }
        } else {
            for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
                PrintQueue_PrintColor(view->printQueue, panel->lines[i].bitmap,
                                      (i == FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE) ? textX : 0, 0, panel->strs[i],
                                      view->font, colors[i == FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE]);
            }
        }
    }
}

static void FunfestMissionView_ShowPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel) {
    FunfestMissionView_LoadPanelIcon(view, panel);
    BeaconView_SetActorAnim(panel->frame, (u8)(ANIM_FRAME + panel->frameKind));
    FunfestMissionViewPanel_SetVisible(panel, TRUE);
    panel->dirty = TRUE;
}

static BOOL FunfestMissionView_ShowPanelWhenPrinted(FunfestMissionView *view, FunfestMissionViewPanel *panel) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
        if (PrintQueue_IsBitmapPending(view->printQueue, panel->lines[i].bitmap)) {
            return FALSE;
        }
    }
    FunfestMissionView_ShowPanel(view, panel);
    return TRUE;
}

static void FunfestMissionView_DrawPanel(FunfestMissionView *view, FunfestMissionViewPanel *panel,
                                         FunfestMissionLogEntry *entry) {
    FunfestMissionView_PrintPanel(view, panel, entry);
    FunfestMissionView_ShowPanel(view, panel);
    FunfestMissionView_TransferPanel(view, panel);
}

static void FunfestMissionViewPanel_SetPosition(FunfestMissionViewPanel *panel, s16 x, s16 y) {
    panel->x = x;
    panel->y = y;
    BeaconView_SetActorPosition(panel->frame, x, y);
    BeaconView_SetActorPosition(panel->markActor, x + PANEL_MARK_X, y + PANEL_MARK_Y);
    BeaconView_SetActorPosition(panel->icon, x + PANEL_ICON_X, y + PANEL_ICON_Y);
    BmpOam_ActorSetPosition(panel->lines[FUNFEST_MISSION_VIEW_PANEL_LINE_NAME].actor, x + PANEL_NAME_X,
                            y + PANEL_NAME_Y);
    BmpOam_ActorSetPosition(panel->lines[FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE].actor, x + PANEL_TEXT_X,
                            y + PANEL_TEXT_Y);
    BmpOam_ActorSetPosition(panel->lines[FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE].actor, x + PANEL_SCORE_X,
                            y + PANEL_SCORE_Y);
}

// Pops up the mark of a player's words for a while
static void FunfestMissionView_StartPanelMark(FunfestMissionView *view, FunfestMissionViewPanel *panel) {
    TCBEx *task;
    FunfestMissionViewMarkTask *data;

    if (panel->mark == 0) {
        FunfestMissionViewPanel_SetMarkVisible(panel, FALSE);
        return;
    }
    task =
        GFL_TCBExManagerAddTask(view->tcbManager, FunfestMissionView_MarkTask, sizeof(FunfestMissionViewMarkTask), 0);
    data = GFL_TCBExGetData(task);
    MI_CpuFill8(data, 0, sizeof(FunfestMissionViewMarkTask));
    data->view = view;
    data->panel = panel;
    data->timer = MESSAGE_WAIT;
    data->panel->markTask = task;
    BeaconView_SetActorAnim(panel->markActor, (u8)(panel->mark + ANIM_MARK));
    FunfestMissionViewPanel_SetMarkVisible(panel, TRUE);
}

static void FunfestMissionView_MarkTask(TCBEx *task, void *data) {
    FunfestMissionViewMarkTask *mark = data;

    if (mark->timer-- == 0) {
        mark->panel->markTask = NULL;
        mark->panel->mark = 0;
        FunfestMissionViewPanel_SetMarkVisible(mark->panel, FALSE);
        GFL_TCBExRequestEnd(task);
    }
}

// Scrolls the list by one entry, bringing in the next one that way
static void FunfestMissionView_Scroll(FunfestMissionView *view, int dir) {
    u8 offset;
    u8 logIndex;

    BeaconView_PlaySE(SEQ_SE_SELECT4);
    if (dir == SCROLL_OLDER) {
        offset = view->logTop + view->logVisible;
        view->logTop++;
    } else {
        offset = view->logTop - 1;
        view->logTop--;
    }
    FunfestMissionLogFV_SetTop(view->log, view->logTop);
    FunfestMissionLogFV_GetEntry(view->log, view->entry, offset);
    logIndex = FunfestMissionLogFV_GetIndex(view->log, offset);
    FunfestMissionView_AddPanel(view, view->entry, logIndex, dir, FALSE);
}

static void FunfestMissionView_StartScroll(FunfestMissionView *view, int dir, u8 nextSequence) {
    view->scrolling = TRUE;
    view->scrollEnd = FALSE;
    view->scrollDirection = dir;
    view->scrollNextSequence = nextSequence;
    view->scrollFrames = 0;
    BeaconView_SetPrintTimeLimit(view->printQueue, TRUE);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    if (view->scrollDirection == SCROLL_OLDER) {
        BeaconView_SetActorAnim(
            view->buttons[FUNFEST_MISSION_VIEW_BUTTON_DOWN],
            BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_DOWN, FUNFEST_MISSION_VIEW_BUTTON_STATE_PRESSED));
    } else {
        BeaconView_SetActorAnim(view->buttons[FUNFEST_MISSION_VIEW_BUTTON_UP],
                                BUTTON_ANIM(FUNFEST_MISSION_VIEW_BUTTON_UP, FUNFEST_MISSION_VIEW_BUTTON_STATE_PRESSED));
    }
    FunfestMissionView_Scroll(view, dir);
}

// Prints an entry into the panel that scrolls out, and starts the task that moves the panels once it is printed
static void FunfestMissionView_AddPanel(FunfestMissionView *view, FunfestMissionLogEntry *entry, u8 logIndex, int dir,
                                        BOOL mark) {
    FunfestMissionViewPanel *panel = FunfestMissionView_GetFreePanel(view, dir);
    FunfestMissionViewPanelTask *data;

    if (panel == NULL) {
        return;
    }
    data = GFL_TCBExGetData(GFL_TCBExManagerAddTask(view->tcbManager, FunfestMissionView_PanelTask,
                                                    sizeof(FunfestMissionViewPanelTask), 0));
    MI_CpuFill8(data, 0, sizeof(FunfestMissionViewPanelTask));
    data->view = view;
    data->dir = dir;
    data->panel = panel;
    data->pending = &view->pending;
    view->pending++;
    FunfestMissionViewPanel_Set(panel, logIndex, 0);
    FunfestMissionView_PrintPanel(view, panel, entry);
    if (mark && panel->frameKind == FUNFEST_MISSION_VIEW_FRAME_PLAYER_TEXT) {
        panel->mark = (u8)panel->value;
    } else {
        panel->mark = 0;
    }
}

enum {
    STEP_SLIDE_PANELS,
    STEP_FINISH_SLIDE,
};

static void FunfestMissionView_PanelTask(TCBEx *task, void *data) {
    FunfestMissionViewPanelTask *slide = data;
    FunfestMissionView *view = slide->view;
    int i;

    switch (slide->seq) {
    case STEP_SLIDE_PANELS:
        if (!FunfestMissionView_ShowPanelWhenPrinted(view, slide->panel)) {
            return;
        }
        for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_COUNT; i++) {
            FunfestMissionViewPanel *panel = &view->panels[i];

            if (panel->logIndex == FUNFEST_MISSION_VIEW_PANEL_NONE) {
                continue;
            }
            if (panel == slide->panel) {
                if (slide->dir == SCROLL_OLDER) {
                    panel->slot = FUNFEST_MISSION_VIEW_PANEL_COUNT - 1;
                } else {
                    panel->slot = 0;
                }
            } else {
                if (slide->dir == SCROLL_OLDER) {
                    panel->slot--;
                } else {
                    panel->slot++;
                }
            }
            FunfestMissionViewPanel_SetPosition(panel, FUNFEST_MISSION_VIEW_PANEL_X,
                                                panel->slot * FUNFEST_MISSION_VIEW_PANEL_HEIGHT +
                                                    FUNFEST_MISSION_VIEW_PANEL_Y);
            if (panel == slide->panel) {
                FunfestMissionView_StartPanelMark(view, slide->panel);
            }
        }
        slide->seq++;
        break;
    case STEP_FINISH_SLIDE:
    default:
        if (slide->pending != NULL) {
            (*slide->pending)--;
        }
        GFL_TCBExRequestEnd(task);
        break;
    }
}

// Slides a message of the view's bank in over the buttons
static void FunfestMissionView_ShowMessage(FunfestMissionView *view, u8 messageId) {
    FunfestMissionView_LoadMessage(view, messageId);
    FunfestMissionView_StartMessage(view, view->message, &view->pending);
}

static void FunfestMissionView_StartMessage(FunfestMissionView *view, StringBuf *stringBuffer, int *pending) {
    FunfestMissionViewMessageTask *data = GFL_TCBExGetData(GFL_TCBExManagerAddTask(
        view->tcbManager, FunfestMissionView_MessageTask, sizeof(FunfestMissionViewMessageTask), 0));

    MI_CpuFill8(data, 0, sizeof(FunfestMissionViewMessageTask));
    GFL_StringBufCopy(view->messageCopy, stringBuffer);
    data->view = view;
    data->timer = MESSAGE_WAIT;
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    data->pending = pending;
    (*pending)++;
}

enum {
    STEP_PRINT_MESSAGE,
    STEP_SLIDE_IN,
    STEP_WAIT_INPUT,
};

static void FunfestMissionView_MessageTask(TCBEx *task, void *data) {
    FunfestMissionViewMessageTask *message = data;

    if (message->wait != 0) {
        return;
    }
    switch (message->seq) {
    case STEP_PRINT_MESSAGE:
        FunfestMissionView_PrintMessage(message->view, message->view->messageCopy, &message->wait);
        message->seq++;
        break;
    case STEP_SLIDE_IN:
        BeaconView_StartBGSlide(message->view->tcbManager, 6, FALSE, &message->wait);
        message->seq++;
        break;
    case STEP_WAIT_INPUT:
        if (BeaconView_WaitTimerOrTouch(&message->timer, 6)) {
            BeaconView_StartBGSlide(message->view->tcbManager, 6, TRUE, &message->wait);
            message->seq++;
        }
        break;
    default:
        (*message->pending)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}

// Offers the Pass Power that the entry's player used
static BOOL FunfestMissionView_OfferEntryPassPower(FunfestMissionView *view, FunfestMissionLogEntry *entry) {
    u16 passPower = FunfestMissionPassPower_FromLogEntry(&view->passPowers->own, entry);

    FunfestMissionLogEntryFV_SetWords(entry, view->wordSet, view->heapId);
    return FunfestMissionView_StartPassPower(view, passPower, FALSE, &view->pending);
}

static BOOL FunfestMissionView_OfferPassPower(FunfestMissionView *view, u32 passPower, StringBuf *name, int received) {
    GFL_WordSetSetStringBuffer(view->wordSet, 0, name, 2, 1, 2);
    return FunfestMissionView_StartPassPower(view, passPower, received, &view->pending);
}

// Starts the task that asks whether to use a Pass Power, unless its effect already runs
static BOOL FunfestMissionView_StartPassPower(FunfestMissionView *view, u32 passPower, int received, int *pending) {
    FunfestMissionViewPassPowerTask *data;

    if (!PassPower_IsIDValid(passPower)) {
        FunfestMissionLogFV_RemovePassPower(view->passPowers, received);
        return FALSE;
    }
    if (passPower == PassPower_GetUsedIDByPassPower(passPower, view->passPowerData)) {
        return FALSE;
    }
    data = GFL_TCBExGetData(GFL_TCBExManagerAddTask(view->tcbManager, FunfestMissionView_PassPowerTask,
                                                    sizeof(FunfestMissionViewPassPowerTask), 0));
    MI_CpuFill8(data, 0, sizeof(FunfestMissionViewPassPowerTask));
    view->usePassPower = PASS_POWER_NONE;
    view->paidPassPower = 0;
    data->view = view;
    data->timer = MESSAGE_WAIT;
    data->passPower = passPower;
    data->received = received;
    loadPassPowerToStringBuffer(view->wordSet, 1, data->passPower);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_GREETING,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_QUIT,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_COUNT,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    data->pending = pending;
    (*pending)++;
    return TRUE;
}

enum {
    STEP_PRINT_OFFER,
    STEP_SLIDE_OFFER_IN,
    STEP_OPEN_OFFER_MENU,
    STEP_WAIT_OFFER_MENU,
    STEP_CHECK_USE,
    STEP_WAIT_OFFER_FLASH,
    STEP_SLIDE_OFFER_OUT,
};

static void FunfestMissionView_PassPowerTask(TCBEx *task, void *data) {
    FunfestMissionViewPassPowerTask *offer = data;
    FunfestMissionView *view = offer->view;

    if (offer->wait > 0) {
        return;
    }
    switch (offer->seq) {
    case STEP_PRINT_OFFER:
        FunfestMissionView_LoadMessage(view, FunfestMissionView_Text_UseActivated);
        FunfestMissionView_PrintMessage(view, view->message, &offer->wait);
        offer->seq++;
        break;
    case STEP_SLIDE_OFFER_IN:
        BeaconView_StartBGSlide(view->tcbManager, 6, FALSE, &offer->wait);
        offer->seq++;
        break;
    case STEP_OPEN_OFFER_MENU:
        BeaconView_SetPrintTimeLimit(view->printQueue, TRUE);
        BeaconViewMenu_Open(view->menu, BEACON_VIEW_MENU_CHECK_YES_NUMBER);
        FunfestMissionView_SetButtonsVisible(view, FALSE);
        offer->seq++;
        break;
    case STEP_WAIT_OFFER_MENU: {
        int button = BeaconViewMenu_Update(view->menu);

        if (button < 0) {
            break;
        }
        offer->button = button;
        switch (offer->button) {
        case PASS_POWER_MENU_LIST:
            FunfestMissionViewSetup_RequestEvent(view, FUNFEST_MISSION_VIEW_EVENT_PASS_POWER_LIST);
            offer->seq = STEP_WAIT_OFFER_MENU;
            break;
        case PASS_POWER_MENU_USE:
            view->usePassPower = offer->passPower;
            FunfestMissionViewSetup_RequestEvent(view, FUNFEST_MISSION_VIEW_EVENT_USE_PASS_POWER);
            offer->seq = STEP_CHECK_USE;
            break;
        case PASS_POWER_MENU_CANCEL:
            FunfestMissionLogFV_RemovePassPower(view->passPowers, offer->received);
            offer->seq = STEP_WAIT_OFFER_FLASH;
            break;
        }
        break;
    }
    case STEP_CHECK_USE:
        // The event sets usePassPower back when the player didn't use the Pass Power after all
        if (view->usePassPower != PASS_POWER_NONE) {
            view->usePassPower = PASS_POWER_NONE;
            offer->seq = STEP_WAIT_OFFER_MENU;
        } else {
            FunfestMissionLogFV_RemovePassPower(view->passPowers, offer->received);
            BeaconViewMenu_Close(view->menu);
            offer->seq = STEP_SLIDE_OFFER_OUT;
        }
        break;
    case STEP_WAIT_OFFER_FLASH:
        if (BeaconViewMenu_WaitFlash(view->menu, offer->button)) {
            offer->seq++;
        }
        break;
    case STEP_SLIDE_OFFER_OUT:
        FunfestMissionView_SetButtonsVisible(view, TRUE);
        BeaconView_StartBGSlide(view->tcbManager, 6, TRUE, &offer->wait);
        offer->seq++;
        break;
    default:
        FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL,
                                          FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL);
        BeaconView_SetPrintTimeLimit(view->printQueue, FALSE);
        (*offer->pending)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}

static void FunfestMissionView_StartQuit(FunfestMissionView *view) {
    FunfestMissionView_StartQuitTask(view, &view->pending);
}

static void FunfestMissionView_StartQuitTask(FunfestMissionView *view, int *pending) {
    FunfestMissionViewQuitTask *data = GFL_TCBExGetData(
        GFL_TCBExManagerAddTask(view->tcbManager, FunfestMissionView_QuitTask, sizeof(FunfestMissionViewQuitTask), 0));

    MI_CpuFill8(data, 0, sizeof(FunfestMissionViewQuitTask));
    data->view = view;
    data->timer = MESSAGE_WAIT;
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_QUIT,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_PRESSED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_GREETING,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_INFO,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_COUNT,
                                      FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED);
    data->pending = pending;
    (*pending)++;
}

enum {
    STEP_PRINT_QUIT,
    STEP_SLIDE_QUIT_IN,
    STEP_OPEN_QUIT_MENU,
    STEP_WAIT_QUIT_MENU,
    STEP_CHECK_QUIT_EVENT,
    STEP_WAIT_QUIT_FLASH,
    STEP_SLIDE_QUIT_OUT,
};

static void FunfestMissionView_QuitTask(TCBEx *task, void *data) {
    FunfestMissionViewQuitTask *quit = data;
    FunfestMissionView *view = quit->view;

    if (quit->wait > 0) {
        return;
    }
    switch (quit->seq) {
    case STEP_PRINT_QUIT:
        FunfestMissionView_LoadMessage(view, FunfestMissionView_Text_QuitFunfestMission);
        FunfestMissionView_PrintMessage(view, view->message, &quit->wait);
        quit->seq++;
        break;
    case STEP_SLIDE_QUIT_IN:
        BeaconView_StartBGSlide(view->tcbManager, 6, FALSE, &quit->wait);
        quit->seq++;
        break;
    case STEP_OPEN_QUIT_MENU:
        BeaconView_SetPrintTimeLimit(view->printQueue, TRUE);
        BeaconViewMenu_Open(view->menu, BEACON_VIEW_MENU_YES_NUMBER);
        FunfestMissionView_SetButtonsVisible(view, FALSE);
        quit->seq++;
        break;
    case STEP_WAIT_QUIT_MENU: {
        int button = BeaconViewMenu_Update(view->menu);

        if (button < 0) {
            break;
        }
        quit->button = button;
        if (quit->button == 0) {
            FunfestMissionViewSetup_RequestEvent(view, FUNFEST_MISSION_VIEW_EVENT_QUIT);
            quit->seq = STEP_CHECK_QUIT_EVENT;
        } else {
            quit->seq = STEP_WAIT_QUIT_FLASH;
        }
        break;
    }
    case STEP_CHECK_QUIT_EVENT:
        if (!view->eventDone) {
            quit->seq = STEP_WAIT_QUIT_MENU;
        } else {
            BeaconViewMenu_Close(view->menu);
            quit->seq = STEP_SLIDE_QUIT_OUT;
        }
        break;
    case STEP_WAIT_QUIT_FLASH:
        if (BeaconViewMenu_WaitFlash(view->menu, quit->button)) {
            quit->seq++;
        }
        break;
    case STEP_SLIDE_QUIT_OUT:
        FunfestMissionView_SetButtonsVisible(view, TRUE);
        BeaconView_StartBGSlide(view->tcbManager, 6, TRUE, &quit->wait);
        quit->seq++;
        break;
    default:
        FunfestMissionView_SetButtonState(view, FUNFEST_MISSION_VIEW_BUTTON_ALL,
                                          FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL);
        BeaconView_SetPrintTimeLimit(view->printQueue, FALSE);
        (*quit->pending)--;
        GFL_TCBExRequestEnd(task);
        break;
    }
}
