#include "types.h"
#include "constants/sound.h"
#include "entralink/entralink_intrude_work.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/beacon/beacon_view.h"
#include "field/beacon/beacon_view_common.h"
#include "field/effect/effect_vblank_request.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb_list.h"
#include "system/game/game_system.h"
#include "system/net/net_beacon_status.h"
#include "system/net/net_game_beacon.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_trainer_game_info.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/game_beacon.h"

// The beacon view's sequences: what the field's touch screen calls, and what the view does from frame to frame. The
// ROM has no name for this file; "beacon_view.c" is a guess from "beacon_view_setup.c"

// The view's sequences
enum {
    SEQUENCE_MAIN,
    SEQUENCE_NEW_BEACON,
    SEQUENCE_WAIT_TASKS,
    SEQUENCE_SCROLL,
    SEQUENCE_BAR,
    SEQUENCE_THANKS,
};

// What SEQUENCE_THANKS does
enum {
    THANKS_START,
    THANKS_WAIT_BUTTON,
    THANKS_INPUT,
    THANKS_SCROLL_END,
    THANKS_SEND,
    THANKS_SENT,
    THANKS_END,
    THANKS_EXIT,
    // The bar is touched: not a state, but what the input gives
    THANKS_BAR,
};

// How long the view leaves a message alone
#define MESSAGE_WAIT 90

enum {
    STEP_NEW_WAIT_PRINT,
    STEP_NEW_SHOW_MESSAGE,
    STEP_NEW_PRINT_TOTAL,
    STEP_NEW_ADD_LINE,
};

static int BeaconView_SequenceMain(BeaconViewWork *work);
static int BeaconView_SequenceNewBeacon(BeaconViewWork *work);
static int BeaconView_SequenceWaitTasks(BeaconViewWork *work);
static int BeaconView_SequenceScroll(BeaconViewWork *work);
static int BeaconView_SequenceBar(BeaconViewWork *work);
static int BeaconView_SequenceThanks(BeaconViewWork *work);
static void BeaconView_SetDimmed(BeaconViewWork *work, BOOL dimmed);
static void BeaconView_DrawAll(BeaconViewWork *work);
static int BeaconView_CheckTouch(BeaconViewWork *work);
static int BeaconView_GetHeldArrow(BeaconViewWork *work);
static int BeaconView_UpdateBarDrag(BeaconViewWork *work);
static BOOL BeaconView_CheckLeave(BeaconViewWork *work);
static BOOL BeaconView_CheckGreeting(BeaconViewWork *work);
static BOOL BeaconView_CheckPassPower(BeaconViewWork *work);
static BOOL BeaconView_CheckMission(BeaconViewWork *work);
static BOOL BeaconView_TakeNewBeacon(BeaconViewWork *work);
static void BeaconView_ScrollOn(BeaconViewWork *work);
static BOOL BeaconView_ShowNewBeacon(BeaconViewWork *work);
static int BeaconView_UpdateThanks(BeaconViewWork *work);
static int BeaconView_CheckThanksTouch(BeaconViewWork *work);
static void BeaconView_ResetArrows(BeaconViewWork *work);

BeaconViewWork *BeaconView_Init(GameSystem *gsys, FieldSubscreen *parent) {
    BeaconViewWork *work = BeaconView_Create(gsys, parent);

    work->printNow = TRUE;
    BeaconView_DrawAll(work);
    work->printNow = FALSE;
    work->active = FALSE;
    BeaconView_SetDimmed(work, TRUE);
    return work;
}

void BeaconView_Exit(BeaconViewWork *work) {
    BeaconView_Free(work);
}

void BeaconView_Update(BeaconViewWork *work, BOOL active) {
    if (work->active != active) {
        BOOL busy;

        if (work->eventRunning && !active) {
            busy = TRUE;
        } else {
            busy = FALSE;
        }
        if (!busy) {
            work->active = active;
            BeaconView_SetDimmed(work, active ? FALSE : TRUE);
        }
    }
    if (work->eventRequest != BEACON_VIEW_EVENT_NONE) {
        if (!active) {
            BeaconView_ClearEventRequest(work);
        }
        return;
    }
    if (!active) {
        return;
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    switch (work->seq) {
    case SEQUENCE_MAIN:
        work->seq = BeaconView_SequenceMain(work);
        break;
    case SEQUENCE_NEW_BEACON:
        work->seq = BeaconView_SequenceNewBeacon(work);
        break;
    case SEQUENCE_WAIT_TASKS:
        work->seq = BeaconView_SequenceWaitTasks(work);
        break;
    case SEQUENCE_SCROLL:
        work->seq = BeaconView_SequenceScroll(work);
        break;
    case SEQUENCE_BAR:
        work->seq = BeaconView_SequenceBar(work);
        break;
    case SEQUENCE_THANKS:
        work->seq = BeaconView_SequenceThanks(work);
        break;
    case 6:
    case 7:
        break;
    }
    GameBeaconInfoTable_TakeNew(work->newTable);
}

BOOL BeaconView_Draw(BeaconViewWork *work) {
    return PrintQueue_Main(work->printQueue);
}

GameEvent *BeaconView_CheckEvent(BeaconViewWork *work, BOOL enabled) {
    return BeaconView_CreateEvent(work, enabled);
}

static int BeaconView_SequenceMain(BeaconViewWork *work) {
    int seq;

    if (BeaconView_CheckGreeting(work)) {
        work->wait = MESSAGE_WAIT;
        return SEQUENCE_WAIT_TASKS;
    }
    if (BeaconView_CheckLeave(work)) {
        return SEQUENCE_MAIN;
    }
    if (BeaconView_CheckMission(work)) {
        work->wait = MESSAGE_WAIT;
        return SEQUENCE_WAIT_TASKS;
    }
    seq = BeaconView_CheckTouch(work);
    if (seq != SEQUENCE_MAIN) {
        return seq;
    }
    if (work->wait != 0) {
        work->wait--;
        return SEQUENCE_MAIN;
    }
    if (BeaconView_CheckPassPower(work) == TRUE) {
        work->wait = MESSAGE_WAIT;
        return SEQUENCE_WAIT_TASKS;
    }
    if (!BeaconView_TakeNewBeacon(work)) {
        return SEQUENCE_MAIN;
    }
    work->wait = MESSAGE_WAIT;
    return SEQUENCE_NEW_BEACON;
}

static int BeaconView_SequenceNewBeacon(BeaconViewWork *work) {
    if (!BeaconView_ShowNewBeacon(work)) {
        return SEQUENCE_NEW_BEACON;
    }
    work->subSequence = 0;
    return SEQUENCE_WAIT_TASKS;
}

static int BeaconView_SequenceWaitTasks(BeaconViewWork *work) {
    if (work->pending != 0) {
        return SEQUENCE_WAIT_TASKS;
    }
    BeaconView_SetButtonAnim(work, BEACON_VIEW_BUTTON_ALL, BEACON_VIEW_BUTTON_IDLE);
    BeaconView_ResetArrows(work);
    return SEQUENCE_MAIN;
}

// Scrolls on, a line at a time, for as long as the arrow is held
static int BeaconView_SequenceScroll(BeaconViewWork *work) {
    if (!work->scrollEnd) {
        int dir = BeaconView_GetHeldArrow(work);

        if (dir != work->scrollDirection || dir == TOUCH_RECT_NONE) {
            work->scrollEnd = TRUE;
        }
        work->scrollFrames++;
    }
    if (work->scrollEnd) {
        if (work->pending > 0) {
            return SEQUENCE_SCROLL;
        }
        work->scrollEnd = FALSE;
        work->scrollFrames = 0;
        work->scrolling = FALSE;
        if (work->scrollReturnSequence == SEQUENCE_MAIN) {
            BeaconView_SetButtonAnim(work, BEACON_VIEW_BUTTON_ALL, BEACON_VIEW_BUTTON_IDLE);
        }
        BeaconView_ResetArrows(work);
        BeaconView_SetPrintTimeLimit(work->printQueue, FALSE);
        return work->scrollReturnSequence;
    }
    if (work->pending == 0) {
        BeaconView_ScrollOn(work);
    }
    return SEQUENCE_SCROLL;
}

static int BeaconView_SequenceBar(BeaconViewWork *work) {
    return BeaconView_UpdateBarDrag(work);
}

static int BeaconView_SequenceThanks(BeaconViewWork *work) {
    return BeaconView_UpdateThanks(work);
}

// Fades the view when the touch screen shows it without it being in use
static void BeaconView_SetDimmed(BeaconViewWork *work, BOOL dimmed) {
    if (dimmed) {
        PaletteFade_BlendBuffer(work->paletteFade, 1, 0, 0xe0, 6, 0);
        PaletteFade_BlendBuffer(work->paletteFade, 3, 0, 0xe0, 6, 0);
        FieldDisplayControl_RequestSetAlphaB(work->displayControl, 5, 0x1e, 10, 6);
    } else {
        PaletteFade_BlendBuffer(work->paletteFade, 1, 0, 0xe0, 0, 0);
        PaletteFade_BlendBuffer(work->paletteFade, 3, 0, 0xe0, 0, 0);
        FieldDisplayControl_RequestSetAlphaB(work->displayControl, 4, 0x1e, 13, 3);
    }
}

static void BeaconView_DrawAll(BeaconViewWork *work) {
    int i;

    PaletteFade_SetTransferAll(work->paletteFade, TRUE);
    BeaconView_PrintCount(work);
    BeaconView_PrintTotal(work, GameBeacon_Text_Total, NULL);
    for (i = 0; i < work->viewCount; i++) {
        u8 top = work->top;
        int dataIndex;
        BeaconViewPanel *panel;

        GameBeaconInfoTable_RingGet(work->log, work->beacon, &work->time, top + i);
        dataIndex = GameBeaconInfoTable_RingIndex(work->log, top + i);
        panel = BeaconView_FindPanel(work, BEACON_VIEW_PANEL_UNASSIGNED);
        BeaconViewPanel_Assign(panel, dataIndex, i + 1);
        BeaconViewPanel_SetBeacon(work, panel, work->beacon, BEACON_VIEW_PANEL_NAME, FALSE, NULL);
        BeaconViewPanel_SetVisible(panel, TRUE);
    }
    BeaconView_UpdateArrows(work);
    BeaconView_UpdateThanksButton(work);
    BeaconView_UpdateBar(work);
    CellActor_SetVisible(work->actors[BEACON_VIEW_ACTOR_BAR],
                         work->logCount >= BEACON_VIEW_LINE_MAX + 1 ? TRUE : FALSE);
    if (work->passPower == PASS_POWER_NONE) {
        BeaconView_SetActorAnim(work->actors[BEACON_VIEW_ACTOR_PASS_POWER], 3);
    }
    GFL_NetSetIconScreen(FALSE, work->tmpHeapId);
}

// What a touch does, and the sequence it gives
static int BeaconView_CheckTouch(BeaconViewWork *work) {
    BeaconViewTouch touch;
    int hit;

    if (!GFL_HIDGetTouchPressedPoint((u32 *)&touch.x, (u32 *)&touch.y)) {
        return SEQUENCE_MAIN;
    }
    hit = BeaconView_HitTestButton(work, &touch);
    if (hit != TOUCH_RECT_NONE) {
        switch (hit) {
        case BEACON_VIEW_ACTOR_PASS_POWER:
            BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_PASS_POWER);
            break;
        case BEACON_VIEW_ACTOR_GREETING:
            BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_GREETING);
            break;
        case BEACON_VIEW_ACTOR_THANKS:
            return SEQUENCE_THANKS;
        case BEACON_VIEW_ACTOR_RETURN:
            BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_MENU);
            break;
        }
        return SEQUENCE_MAIN;
    }
    hit = BeaconView_HitTestMedal(work, &touch);
    if (hit != TOUCH_RECT_NONE) {
        u8 dataIndex = GameBeaconInfoTable_RingIndex(work->log, work->top + hit);
        BeaconViewPanel *panel;

        GameBeaconInfoTable_RingGet(work->log, work->beacon, &work->time, work->top + hit);
        if (GameBeacon_IsGiftType(work->beacon)) {
            return SEQUENCE_MAIN;
        }
        panel = BeaconView_FindPanel(work, dataIndex);
        if (BeaconViewPanel_HasNoMedals(panel)) {
            return SEQUENCE_MAIN;
        }
        work->selected = hit;
        work->selectedPanel = panel->id;
        BeaconView_PlaySE(SEQ_SE_DECIDE1);
        BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_MEDAL);
        return SEQUENCE_MAIN;
    }
    hit = BeaconView_HitTestPanel(work, &touch);
    if (hit != TOUCH_RECT_NONE) {
        GameBeaconInfoTable_RingGet(work->log, work->beacon, &work->time, work->top + hit);
        if (GameBeacon_IsGiftType(work->beacon)) {
            return SEQUENCE_MAIN;
        }
        work->selected = hit;
        BeaconView_FlashSelected(work, hit);
        BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_DETAIL);
        return SEQUENCE_MAIN;
    }
    hit = BeaconView_HitTestArrow(work, &touch);
    if (hit != TOUCH_RECT_NONE) {
        BeaconView_StartScroll(work, hit, SEQUENCE_MAIN);
        return SEQUENCE_SCROLL;
    }
    if (BeaconView_HitTestBar(work, &touch) != TOUCH_RECT_NONE) {
        work->barReturnSequence = SEQUENCE_MAIN;
        return SEQUENCE_BAR;
    }
    return SEQUENCE_MAIN;
}

static int BeaconView_GetHeldArrow(BeaconViewWork *work) {
    BeaconViewTouch touch;

    if (GFL_HIDGetTouchHeldPoint((u32 *)&touch.x, (u32 *)&touch.y)) {
        return BeaconView_HitTestArrow(work, &touch);
    }
    return TOUCH_RECT_NONE;
}

static int BeaconView_UpdateBarDrag(BeaconViewWork *work) {
    BeaconViewTouch touch;

    if (work->barDragging) {
        if (!GFL_HIDGetTouchHeldPoint((u32 *)&touch.x, (u32 *)&touch.y)) {
            work->barDragging = FALSE;
            return SEQUENCE_BAR;
        }
        if (touch.x >= 232 && touch.x <= 248) {
            BeaconView_DragBar(work, touch.y);
        }
    }
    if (work->pending != 0) {
        return SEQUENCE_BAR;
    }
    if (work->barTarget == work->top) {
        if (!work->barDragging) {
            if (work->barReturnSequence == SEQUENCE_MAIN) {
                BeaconView_SetButtonAnim(work, BEACON_VIEW_BUTTON_ALL, BEACON_VIEW_BUTTON_IDLE);
            } else {
                BeaconView_SetButtonAnim(work, BEACON_VIEW_ACTOR_THANKS, BEACON_VIEW_BUTTON_IDLE);
            }
            return work->barReturnSequence;
        }
    } else {
        BeaconView_StartJump(work, work->barTarget);
    }
    return SEQUENCE_BAR;
}

// Leaves the view for the menu when something else needs the touch screen
static BOOL BeaconView_CheckLeave(BeaconViewWork *work) {
    u32 state = Intrude_GetVisitProgress(work->commSystem);

    if (GSYS_IsLowBatteryCGearOff(work->gsys)) {
        BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_MENU);
        return TRUE;
    }
    if (state == 2) {
        BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_MENU_COMM);
        return TRUE;
    }
    if (WirelessScanDwc_GetStatus(work->wifiList) & WIHDWC_STATUS_FRIEND_INVITE) {
        BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_MENU_WIFI);
        return TRUE;
    }
    return FALSE;
}

// Shows the player's new greeting once it has been entered
static BOOL BeaconView_CheckGreeting(BeaconViewWork *work) {
    u16 *changed = (u16 *)BeaconStatus_GetGreetingChanged(work->status);

    if (*changed == FALSE) {
        return FALSE;
    }
    *changed = FALSE;
    GFL_WordSetSetStringBuffer(work->wordSet, 0, BeaconStatus_GetGreeting(work->status), work->gender, 1, 2);
    BeaconView_ShowMessage(work, GameBeacon_Text_Said);
    return TRUE;
}

// Offers a Pass Power that a beacon gave, or that a record gives
static BOOL BeaconView_CheckPassPower(BeaconViewWork *work) {
    u32 passPower = BeaconStatus_GetGivenPassPower(work->status, work->stringTemplate);

    if (passPower != PASS_POWER_NONE) {
        if (passPower == PassPower_GetUsedIDByPassPower(passPower, work->passPowerData)) {
            BeaconStatus_ClearGivenPassPower(work->status);
            return FALSE;
        }
        GFL_WordSetSetStringBuffer(work->wordSet, 0, work->stringTemplate, 0, 1, 2);
        BeaconView_OfferPassPower(work, passPower, FALSE, &work->pending);
        return TRUE;
    }
    passPower = BeaconView_GetRecordPassPower(work);
    if (passPower == PASS_POWER_NONE) {
        return FALSE;
    }
    if (passPower == PassPower_GetUsedIDByPassPower(passPower, work->passPowerData)) {
        BeaconStatus_PopRecord(work->status);
        return FALSE;
    }
    BeaconView_OfferRecordPassPower(work, passPower);
    return TRUE;
}

// Offers a Funfest mission that another player is running
static BOOL BeaconView_CheckMission(BeaconViewWork *work) {
    FunfestMissionConfig config;

    if (getStatusOfFunfestMission(work->festival)) {
        return FALSE;
    }
    if (!BeaconView_GetMissionOffer(work->festival, &config, work->stringTemplate)) {
        return FALSE;
    }
    GFL_WordSetSetStringBuffer(work->wordSet, 0, work->stringTemplate, 0, 1, 2);
    FunfestMission_GetMessage(work->funfestText, work->stringTemplate, &config, work->tmpHeapId);
    GFL_WordSetSetStringBuffer(work->wordSet, 1, work->stringTemplate, 0, 1, 2);
    BeaconView_OfferMission(work, &config, &work->pending);
    return TRUE;
}

// Takes the next beacon received into the log
static BOOL BeaconView_TakeNewBeacon(BeaconViewWork *work) {
    if (!GameBeaconInfoTable_PopFront(work->newTable, work->newBeacon, &work->newTime)) {
        BeaconView_UpdateNameColors(work);
        return FALSE;
    }
    if (GameBeacon_IsInvalid(work->newBeacon)) {
        return FALSE;
    }
    work->newOffset = GameBeaconInfoTable_RingAdd(work->log, work->newBeacon, work->newTime, &work->isNew);
    work->newIndex = GameBeaconInfoTable_RingIndex(work->log, work->newOffset);
    if (!work->isNew) {
        work->newPanel = BeaconView_FindPanel(work, work->newIndex);
    } else {
        work->newPanel = NULL;
        work->passerbyCount = TrainerGameInfo_IncPasserbyCount((TrainerGameInfoSave *)work->trainerCard);
    }
    if (work->newPanel != NULL && work->newPanel->printTask != NULL) {
        work->subSequence = STEP_NEW_WAIT_PRINT;
    } else {
        work->subSequence = STEP_NEW_SHOW_MESSAGE;
    }
    work->oldCount = work->logCount;
    if (work->logCount < GAME_BEACON_LOG_MAX) {
        work->logCount += (u8)work->isNew;
        if (work->isNew && work->logCount >= BEACON_VIEW_LINE_MAX + 1) {
            CellActor_SetVisible(work->actors[BEACON_VIEW_ACTOR_BAR], TRUE);
        }
        if (work->logCount <= BEACON_VIEW_LINE_MAX) {
            work->viewCount = work->logCount;
        }
    }
    return TRUE;
}

static void BeaconView_ScrollOn(BeaconViewWork *work) {
    BeaconView_ScrollLine(work, work->scrollDirection, 4);
    BeaconView_UpdateBar(work);
}

void BeaconView_SetButtonAnim(BeaconViewWork *work, int button, int state) {
    u8 buttons;

    if (button == BEACON_VIEW_BUTTON_ALL) {
        buttons = 0xf;
    } else {
        buttons = 1 << button;
    }
    if ((buttons & (1 << BEACON_VIEW_ACTOR_PASS_POWER)) && work->passPower != PASS_POWER_NONE) {
        BeaconView_SetActorAnim(work->actors[BEACON_VIEW_ACTOR_PASS_POWER], (u8)(state + 1));
    }
    if (buttons & (1 << BEACON_VIEW_ACTOR_GREETING)) {
        BeaconView_SetActorAnim(work->actors[BEACON_VIEW_ACTOR_GREETING], (u8)(state + 4));
    }
    if ((buttons & (1 << BEACON_VIEW_ACTOR_THANKS)) && work->logCount != 0) {
        BeaconView_SetActorAnim(work->actors[BEACON_VIEW_ACTOR_THANKS], (u8)(state + 7));
    }
    if (buttons & (1 << BEACON_VIEW_ACTOR_RETURN)) {
        BeaconView_SetActorAnim(work->actors[BEACON_VIEW_ACTOR_RETURN], (u8)(state + 10));
    }
}

BOOL BeaconView_IsButtonAnimating(BeaconViewWork *work, int button) {
    return CellActor_IsAnimActive(work->actors[button]);
}

// Shows a beacon just taken: its message, then its line, which pushes the others down when the player is new
static BOOL BeaconView_ShowNewBeacon(BeaconViewWork *work) {
    switch (work->subSequence) {
    case STEP_NEW_WAIT_PRINT:
        if (work->newPanel->printTask != NULL) {
            break;
        }
        work->subSequence++;
        break;
    case STEP_NEW_SHOW_MESSAGE: {
        BOOL message = BeaconView_ShowBeaconMessage(work, work->newBeacon, work->isNew);

        if (!work->isNew) {
            if (message) {
                BeaconView_SetButtonAnim(work, BEACON_VIEW_BUTTON_ALL, BEACON_VIEW_BUTTON_OFF);
                BeaconView_PlaySE(SEQ_SE_SELECT2);
            }
            if (work->newPanel != NULL) {
                BeaconViewPanel_SetBeacon(work, work->newPanel, work->newBeacon, BEACON_VIEW_PANEL_MESSAGE,
                                          message ? FALSE : TRUE, NULL);
                BeaconViewPanel_SetVisible(work->newPanel, TRUE);
            }
            return TRUE;
        }
        BeaconView_SetButtonAnim(work, BEACON_VIEW_BUTTON_ALL, BEACON_VIEW_BUTTON_OFF);
        work->subSequence++;
        break;
    }
    case STEP_NEW_PRINT_TOTAL:
        BeaconView_PrintCount(work);
        BeaconView_PrintTotal(work, GameBeacon_Text_Total, &work->pending);
        BeaconView_CheckRecords(work, work->newBeacon, work->oldCount);
        work->subSequence++;
        break;
    case STEP_NEW_ADD_LINE: {
        BOOL atTop = TRUE;

        if (work->top != 0) {
            work->newOffset = work->top;
            GameBeaconInfoTable_RingGet(work->log, work->newBeacon, &work->newTime, work->newOffset);
            work->newIndex = GameBeaconInfoTable_RingIndex(work->log, work->newOffset);
            atTop = FALSE;
        }
        work->top = work->newOffset;
        BeaconView_AddLine(work, work->newBeacon, work->newIndex, BEACON_VIEW_MOVE_NEWER, 8, (atTop ? 0 : 1) + 1);
        BeaconView_UpdateBar(work);
        BeaconView_PlaySE(SEQ_SE_SYS_11);
        return TRUE;
    }
    }
    return FALSE;
}

// The player thanks one of the players of the log by touching its line
static int BeaconView_UpdateThanks(BeaconViewWork *work) {
    if (work->pending != 0) {
        return SEQUENCE_THANKS;
    }
    switch (work->subSequence) {
    case THANKS_START:
        BeaconView_SetButtonAnim(work, BEACON_VIEW_ACTOR_THANKS, BEACON_VIEW_BUTTON_TOUCHED);
        BeaconView_PrintTotal(work, GameBeacon_Text_WhoWillThank, &work->pending);
        work->subSequence++;
        break;
    case THANKS_WAIT_BUTTON:
        if (BeaconView_IsButtonAnimating(work, BEACON_VIEW_ACTOR_THANKS)) {
            break;
        }
        BeaconView_SetButtonAnim(work, BEACON_VIEW_ACTOR_PASS_POWER, BEACON_VIEW_BUTTON_OFF);
        BeaconView_SetButtonAnim(work, BEACON_VIEW_ACTOR_GREETING, BEACON_VIEW_BUTTON_OFF);
        BeaconView_SetButtonAnim(work, BEACON_VIEW_ACTOR_RETURN, BEACON_VIEW_BUTTON_OFF);
        work->subSequence++;
        break;
    case THANKS_INPUT:
        work->subSequence = BeaconView_CheckThanksTouch(work);
        if (work->subSequence == THANKS_SCROLL_END) {
            return SEQUENCE_SCROLL;
        }
        if (work->subSequence == THANKS_BAR) {
            work->subSequence = THANKS_INPUT;
            return SEQUENCE_BAR;
        }
        break;
    case THANKS_SEND: {
        u8 dataIndex = GameBeaconInfoTable_RingIndex(work->log, work->selected + work->top);
        BeaconViewPanel *panel = BeaconView_FindPanel(work, dataIndex);

        GFL_WordSetSetStringBuffer(work->wordSet, 0, panel->name, panel->gender, 1, 2);
        BeaconView_SetPrintTimeLimit(work->printQueue, TRUE);
        BeaconView_ShowMessage(work, GameBeacon_Text_Thanked);
        GameBeacon_BroadcastThanks(work->gameData, panel->trainerId);
        work->subSequence = THANKS_SENT;
        break;
    }
    case THANKS_SENT:
        BeaconView_SetPrintTimeLimit(work->printQueue, FALSE);
        work->subSequence = THANKS_END;
        break;
    case THANKS_SCROLL_END:
        BeaconView_SetButtonAnim(work, BEACON_VIEW_ACTOR_THANKS, BEACON_VIEW_BUTTON_IDLE);
        work->subSequence = THANKS_INPUT;
        break;
    case THANKS_END:
        BeaconView_SetButtonAnim(work, BEACON_VIEW_BUTTON_ALL, BEACON_VIEW_BUTTON_IDLE);
        BeaconView_PrintTotal(work, GameBeacon_Text_Total, &work->pending);
        work->subSequence = THANKS_EXIT;
        break;
    case THANKS_EXIT:
        work->subSequence = 0;
        return SEQUENCE_MAIN;
    }
    return SEQUENCE_THANKS;
}

static int BeaconView_CheckThanksTouch(BeaconViewWork *work) {
    BeaconViewTouch touch;
    int hit;

    if (GSYS_IsLowBatteryCGearOff(work->gsys)) {
        BeaconView_RequestEvent(work, BEACON_VIEW_EVENT_MENU);
        return THANKS_END;
    }
    if (!GFL_HIDGetTouchPressedPoint((u32 *)&touch.x, (u32 *)&touch.y)) {
        return THANKS_INPUT;
    }
    if (BeaconView_HitTestButton(work, &touch) == BEACON_VIEW_ACTOR_THANKS) {
        return THANKS_END;
    }
    hit = BeaconView_HitTestPanel(work, &touch);
    if (hit != TOUCH_RECT_NONE) {
        work->selected = hit;
        BeaconView_FlashSelected(work, hit);
        return THANKS_SEND;
    }
    hit = BeaconView_HitTestArrow(work, &touch);
    if (hit != TOUCH_RECT_NONE) {
        BeaconView_StartScroll(work, hit, SEQUENCE_THANKS);
        return THANKS_SCROLL_END;
    }
    if (BeaconView_HitTestBar(work, &touch) != TOUCH_RECT_NONE) {
        work->barReturnSequence = SEQUENCE_THANKS;
        return THANKS_BAR;
    }
    return THANKS_INPUT;
}

static void BeaconView_ResetArrows(BeaconViewWork *work) {
    BeaconView_UpdateArrows(work);
}
