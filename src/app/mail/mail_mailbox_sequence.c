// The ROM names this file mb_seq.c.
#include "types.h"
#include "app/mail/mail_mailbox_local.h"
#include "app/mail/mail_system.h"
#include "app/mail/mail_tool.h"
#include "app/party_list/party_list.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_data.h"
#include "system/player/player_mail.h"
#include "system/save_data/save_data_bag.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"

// Which Yes/No callback pair to run.
enum {
    MAILBOX_QUESTION_ERASE = 0,
    MAILBOX_QUESTION_GIVE = 1,
};

// Menu actions after the cursor position is increased by 2. The u8 getter cannot produce case 0.
enum {
    MAILBOX_MENU_ACTION_READ = 2,
    MAILBOX_MENU_ACTION_ERASE = 3,
    MAILBOX_MENU_ACTION_GIVE = 4,
    MAILBOX_MENU_ACTION_CANCEL = 5,
};

// The mailbox screen's state machine, one function per state, with the party list and the mail writing screen run as
// child processes

// What a yes/no question does for each answer
typedef struct {
    MailBoxStateFunction yes;
    MailBoxStateFunction no;
} MailBoxYesNumber;

typedef struct {
    MailBoxStateFunction start;
    MailBoxStateFunction end;
    u32 nextState;
} MailBoxChildProc;

static u32 MailBox_StateInit(MailBoxWork *work);
static u32 MailBox_StateExit(MailBoxWork *work);
static u32 MailBox_StateWaitWipe(MailBoxWork *work);
static u32 MailBox_StateWaitMessage(MailBoxWork *work);
static u32 MailBox_StateWaitYesNumber(MailBoxWork *work);
static u32 MailBox_StateWaitPaletteFx(MailBoxWork *work);
static u32 MailBox_StateStartChild(MailBoxWork *work);
static u32 MailBox_StateWaitChild(MailBoxWork *work);
static u32 MailBox_StateWipeIn(MailBoxWork *work);
static u32 MailBox_StateSelectMail(MailBoxWork *work);
static u32 MailBox_StateWipeOut(MailBoxWork *work);
static u32 MailBox_StateChangePage(MailBoxWork *work);
static u32 MailBox_StateOpenMenu(MailBoxWork *work);
static u32 MailBox_StateCreateMenu(MailBoxWork *work);
static u32 MailBox_StateWaitMenu(MailBoxWork *work);
static u32 MailBox_StateReadMail(MailBoxWork *work);
static u32 MailBox_StateCloseMail(MailBoxWork *work);
static u32 MailBox_StateAskErase(MailBoxWork *work);
static u32 MailBox_StateEraseNotice(MailBoxWork *work);
static u32 MailBox_StateAskGive(MailBoxWork *work);
static u32 MailBox_StatePartyReturn(MailBoxWork *work);
static u32 MailBox_StateGiveFadeIn(MailBoxWork *work);
static u32 MailBox_StateGiveResult(MailBoxWork *work);
static u32 MailBox_StateMailWritten(MailBoxWork *work);
static u32 MailBox_StatePressReturn(MailBoxWork *work);
static u32 MailBox_StatePressClose(MailBoxWork *work);
static u32 MailBox_StateBackToList(MailBoxWork *work);
static u32 MailBox_StartWipeIn(MailBoxWork *work, u32 nextState);
static u32 MailBox_StartWipeOut(MailBoxWork *work, u32 nextState);
static u32 MailBox_StartMessage(MailBoxWork *work, u8 waitForInput, u32 nextState);
static u32 MailBox_StartYesNumber(MailBoxWork *work, u32 index);
static u32 MailBox_StartFrameFx(MailBoxWork *work, u32 frame, u32 nextState);
static u32 MailBox_StartPageFx(MailBoxWork *work, u32 actorIndex, u32 nextState);
static void MailBox_SetDimmed(MailBoxView *view, BOOL dimmed);
static void MailBox_SetDimmedForReading(MailBoxView *view);
static void MailBox_ShowMail(MailBoxWork *work);
static void MailBox_ClearMail(MailBoxWork *work);
static void MailBox_TakeMailItem(MailBoxWork *work);
static void MailBox_EraseMail(MailBoxWork *work);
static void MailBox_CreatePartyParam(MailBoxWork *work, u32 mode, u16 item, u16 mailIndex);
static u32 MailBox_StartPartyList(MailBoxWork *work);
static u32 MailBox_EndPartyListCancel(MailBoxWork *work);
static u32 MailBox_EndPartyListPick(MailBoxWork *work);
static u32 MailBox_EndPartyListCancelAsk(MailBoxWork *work);
static u32 MailBox_StartMailSystem(MailBoxWork *work);
static u32 MailBox_EndMailSystem(MailBoxWork *work);
static u32 MailBox_EraseYes(MailBoxWork *work);
static u32 MailBox_GiveYes(MailBoxWork *work);
static u32 MailBox_GiveNumber(MailBoxWork *work);

static const GameProcFunctions sMailSystemProc = { MailSystem_ProcInit, MailSystem_ProcMain, MailSystem_ProcExit };

static const MailBoxYesNumber sYesNoFuncs[2] = {
    { MailBox_EraseYes, MailBox_StateBackToList },
    { MailBox_GiveYes, MailBox_GiveNumber },
};

static const MailBoxChildProc sChildProcs[MAILBOX_CHILD_COUNT] = {
    { MailBox_StartPartyList, MailBox_EndPartyListCancel, MAILBOX_STATE_INIT },
    { MailBox_StartPartyList, MailBox_EndPartyListPick, MAILBOX_STATE_PARTY_RETURN },
    { MailBox_StartMailSystem, MailBox_EndMailSystem, MAILBOX_STATE_MAIL_WRITTEN },
    { MailBox_StartPartyList, MailBox_EndPartyListCancelAsk, MAILBOX_STATE_INIT },
};

// clang-format off
static const MailBoxStateFunction sStateFuncs[] = {
    MailBox_StateInit,       MailBox_StateExit,         MailBox_StateWaitWipe,    MailBox_StateWaitMessage,
    MailBox_StateWaitYesNumber,  MailBox_StateWaitPaletteFx, MailBox_StateStartChild, MailBox_StateWaitChild,
    MailBox_StateWipeIn,     MailBox_StateSelectMail,   MailBox_StateWipeOut,     MailBox_StateChangePage,
    MailBox_StateOpenMenu,   MailBox_StateCreateMenu,   MailBox_StateWaitMenu,    MailBox_StateReadMail,
    MailBox_StateCloseMail,  MailBox_StateAskErase,     MailBox_StateEraseNotice, MailBox_StateAskGive,
    MailBox_StatePartyReturn, MailBox_StateGiveFadeIn,  MailBox_StateGiveResult,  MailBox_StateMailWritten,
    MailBox_StatePressReturn, MailBox_StatePressClose,  MailBox_StateBackToList,
};

// clang-format on

BOOL MailBox_Update(MailBoxWork *work, u32 *state) {
    *state = sStateFuncs[*state](work);
    if (*state == MAILBOX_STATE_DONE) {
        return FALSE;
    }
    if (work->view != NULL) {
        BGWindowFrame_UpdateMoves(work->view->frames);
        MailBox_UpdateCellActorUnit(work->view);
        if (work->view->printQueue != NULL) {
            int i;

            PrintQueue_Main(work->view->printQueue);
            for (i = 0; i < MAILBOX_WINDOW_SENTENCE_1; i++) {
                PrintQueue *queue = work->view->printQueue;
                MailBoxPrintState *printState = &work->view->printStates[i];

                if (printState->printing) {
                    if (PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(printState->window)) == FALSE) {
                        BmpWindow_FlushChar(printState->window);
                        printState->printing = FALSE;
                    }
                }
            }
        }
        if (work->view->tcbManager != NULL) {
            GFL_TCBExManagerUpdate(work->view->tcbManager);
        }
        if (work->view->easyChatPrintQueue != NULL) {
            int i;

            EasyChatDraw_Main(work->view->easyChatDraw);
            PrintQueue_Main(work->view->easyChatPrintQueue);
            for (i = MAILBOX_WINDOW_SENTENCE_1; i < MAILBOX_WINDOW_COUNT; i++) {
                PrintQueue *queue = work->view->printQueue;
                MailBoxPrintState *printState = &work->view->printStates[i];

                if (printState->printing) {
                    if (PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(printState->window)) == FALSE) {
                        BmpWindow_FlushChar(printState->window);
                        printState->printing = FALSE;
                    }
                }
            }
        }
    }
    return TRUE;
}

static u32 MailBox_StateInit(MailBoxWork *work) {
    if (work->vblankTask != NULL) {
        GFL_TCBRemove(work->vblankTask);
        work->vblankTask = NULL;
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetDisplayLayout(0);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MAILBOX_VIEW, 0x60000);
    work->view = GFL_HeapAllocate(HEAPID_MAILBOX_VIEW, sizeof(MailBoxView), FALSE, "mb_seq.c", 268);
    MIi_CpuClearFast(0, work->view, sizeof(MailBoxView));
    MailBox_LoadMails(work);
    MailBox_SetVRAMBanks();
    MailBox_InitBGs(work);
    MailBox_LoadBGGraphics(work);
    MailBox_LoadSystemPalettes(work);
    MailBox_CreateWindows(work);
    MailBox_CreateFrames(work);
    MailBox_CreateOBJs(work);
    MailBox_CreateEasyChatDraw(work);
    MailBox_CreateCursor(work);
    MailBox_LoadMessages(work->view);
    MailBox_PrintTitle(work);
    MailBox_UpdateMailList(work);
    MailBox_CreateMenuResources(work);
    work->vblankTask = GFL_VBlankTCBAdd(MailBox_VBlank, work, 1);
    GFL_NetSetIconScreen(FALSE, HEAPID_MAILBOX_VIEW);
    return work->nextState;
}

static u32 MailBox_StateExit(MailBoxWork *work) {
    if (work->vblankTask != NULL) {
        GFL_TCBRemove(work->vblankTask);
        work->vblankTask = NULL;
    }
    MailBox_FreeMenuResources(work);
    MailBox_FreeMessages(work->view);
    MailBox_FreeCursor(work);
    MailBox_FreeEasyChatDraw(work);
    MailBox_FreeOBJs(work);
    MailBox_FreeFrames(work);
    MailBox_FreeWindows(work);
    MailBox_FreeBGs(work);
    MailBox_FreeMails(work);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_HeapFree(work->view);
    work->view = NULL;
    GFL_HeapDelete(HEAPID_MAILBOX_VIEW);
    return work->nextState;
}

static u32 MailBox_StateWaitWipe(MailBoxWork *work) {
    if (GFL_WipeIsFinished() == TRUE) {
        return work->view->wipeNextState;
    }
    return MAILBOX_STATE_WAIT_WIPE;
}

static u32 MailBox_StateWaitMessage(MailBoxWork *work) {
    if (PrintStream_GetState(work->view->stream) == PRINT_STREAM_DONE) {
        if (!work->view->waitForInput) {
            PrintStream_Delete(work->view->stream);
            return work->nextState;
        }
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            PrintStream_Delete(work->view->stream);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return work->nextState;
        }
    }
    return MAILBOX_STATE_WAIT_MESSAGE;
}

static u32 MailBox_StateWaitYesNumber(MailBoxWork *work) {
    AppTaskMenu_Update(work->view->menu);
    if (!AppTaskMenu_IsFlashFinished(work->view->menu)) {
        return MAILBOX_STATE_WAIT_YES_NUMBER;
    }
    switch (AppTaskMenu_GetCursorPosition(work->view->menu)) {
    case MAIL_ANSWER_YES:
        AppTaskMenu_Free(work->view->menu);
        return sYesNoFuncs[work->view->yesNoIndex].yes(work);
    case MAIL_ANSWER_NUMBER:
        AppTaskMenu_Free(work->view->menu);
        return sYesNoFuncs[work->view->yesNoIndex].no(work);
    default:
        return MAILBOX_STATE_WAIT_YES_NUMBER;
    }
}

static u32 MailBox_StateWaitPaletteFx(MailBoxWork *work) {
    if (MailBox_UpdatePaletteFx(work) == FALSE) {
        return work->nextState;
    }
    return MAILBOX_STATE_WAIT_PALETTE_FX;
}

static u32 MailBox_StateStartChild(MailBoxWork *work) {
    sChildProcs[work->childProc].start(work);
    return MAILBOX_STATE_WAIT_CHILD;
}

static u32 MailBox_StateWaitChild(MailBoxWork *work) {
    if (GFL_ProcManagerUpdate(work->procManager) == TRUE) {
        return MAILBOX_STATE_WAIT_CHILD;
    }
    work->nextState = sChildProcs[work->childProc].end(work);
    return sChildProcs[work->childProc].nextState;
}

static u32 MailBox_StateWipeIn(MailBoxWork *work) {
    return MailBox_StartWipeIn(work, MAILBOX_STATE_SELECT_MAIL);
}

static u32 MailBox_StateSelectMail(MailBoxWork *work) {
    u32 result;

    if (PrintQueue_IsEmpty(work->view->printQueue) == FALSE) {
        return MAILBOX_STATE_SELECT_MAIL;
    }
    switch (MailBox_GetTouch(work)) {
    case MAILBOX_TOUCH_PREVIOUS_PAGE:
        if (work->page != 0) {
            work->page--;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return MailBox_StartPageFx(work, MAILBOX_ACTOR_PREVIOUS_PAGE, MAILBOX_STATE_CHANGE_PAGE);
        }
        return MAILBOX_STATE_SELECT_MAIL;
    case MAILBOX_TOUCH_NEXT_PAGE:
        if (work->page != work->view->maxPage) {
            work->page++;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return MailBox_StartPageFx(work, MAILBOX_ACTOR_NEXT_PAGE, MAILBOX_STATE_CHANGE_PAGE);
        }
        return MAILBOX_STATE_SELECT_MAIL;
    case MAILBOX_TOUCH_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_RETURN_BUTTON, 9);
        work->nextState = MAILBOX_STATE_WIPE_OUT;
        return MAILBOX_STATE_PRESS_RETURN;
    case MAILBOX_TOUCH_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_CLOSE_BUTTON, 8);
        work->nextState = MAILBOX_STATE_WIPE_OUT;
        return MAILBOX_STATE_PRESS_CLOSE;
    }
    result = CursorMove_Update(work->view->cursor);
    switch (result) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        if (*(work->view->pageMails + result + MAILBOX_PAGE_SIZE * work->page) == MAILBOX_NO_MAIL) {
            break;
        }
        work->cursor = result;
        work->mailIndex = *(work->view->pageMails + result + MAILBOX_PAGE_SIZE * work->page);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return MailBox_StartFrameFx(work, result, MAILBOX_STATE_OPEN_MENU);
    case CURSOR_MOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_RETURN_BUTTON, 9);
        work->nextState = MAILBOX_STATE_WIPE_OUT;
        return MAILBOX_STATE_PRESS_RETURN;
    case CURSOR_MOVE_EDGE_RIGHT:
        CursorMove_GetPosition(work->view->cursor);
        if (work->page != work->view->maxPage) {
            work->page++;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return MailBox_StartPageFx(work, MAILBOX_ACTOR_NEXT_PAGE, MAILBOX_STATE_CHANGE_PAGE);
        }
        break;
    case CURSOR_MOVE_EDGE_LEFT:
        CursorMove_GetPosition(work->view->cursor);
        if (work->page != 0) {
            work->page--;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return MailBox_StartPageFx(work, MAILBOX_ACTOR_PREVIOUS_PAGE, MAILBOX_STATE_CHANGE_PAGE);
        }
        break;
    case CURSOR_MOVE_MOVED:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_CURSOR_ON:
        break;
    default:
        if (MailBox_IsCloseKeyPressed()) {
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_CLOSE_BUTTON, 8);
            work->nextState = MAILBOX_STATE_WIPE_OUT;
            return MAILBOX_STATE_PRESS_CLOSE;
        }
        break;
    }
    return MAILBOX_STATE_SELECT_MAIL;
}

static u32 MailBox_StateWipeOut(MailBoxWork *work) {
    work->nextState = MAILBOX_STATE_DONE;
    return MailBox_StartWipeOut(work, MAILBOX_STATE_EXIT);
}

static u32 MailBox_StateChangePage(MailBoxWork *work) {
    if (work->page == 0) {
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_PREVIOUS_PAGE, FALSE);
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_NEXT_PAGE, TRUE);
    } else {
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_PREVIOUS_PAGE, TRUE);
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_NEXT_PAGE, FALSE);
    }
    MailBox_UpdateMailList(work);
    return MAILBOX_STATE_SELECT_MAIL;
}

static u32 MailBox_StateOpenMenu(MailBoxWork *work) {
    MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_CURSOR, FALSE);
    MailBox_SetDimmed(work->view, TRUE);
    MailBox_ShowSelectedFrame(work);
    MailBox_ShowMessageWindow(work);
    MailBox_PrintWhatWouldYouLike(work);
    return MailBox_StartMessage(work, FALSE, MAILBOX_STATE_CREATE_MENU);
}

static u32 MailBox_StateCreateMenu(MailBoxWork *work) {
    MailBox_CreateMainMenu(work);
    return MAILBOX_STATE_WAIT_MENU;
}

static u32 MailBox_StateWaitMenu(MailBoxWork *work) {
    AppTaskMenu_Update(work->view->menu);
    if (!AppTaskMenu_IsFlashFinished(work->view->menu)) {
        return MAILBOX_STATE_WAIT_MENU;
    }
    switch (AppTaskMenu_GetCursorPosition(work->view->menu) + 2) {
    case MAILBOX_MENU_ACTION_READ:
        MailBox_FreeMenu(work);
        MailBox_HideMessageWindow(work);
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_CURSOR, FALSE);
        MailBox_Nop1(work->view);
        MailBox_ShowReadCursor(work->view);
        MailBox_ShowMail(work);
        MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_CLOSE_BUTTON, 14);
        MailBox_SetDimmedForReading(work->view);
        return MAILBOX_STATE_READ_MAIL;
    case MAILBOX_MENU_ACTION_ERASE:
        MailBox_FreeMenu(work);
        MailBox_SetMessage(work, MAILBOX_MESSAGE_ERASE);
        return MailBox_StartMessage(work, FALSE, MAILBOX_STATE_ASK_ERASE);
    case MAILBOX_MENU_ACTION_GIVE:
        MailBox_FreeMenu(work);
        MailBox_CreatePartyParam(work, PARTY_LIST_MODE_GIVE_MAIL,
                                 PML_ItemGetMailItemID(MailData_GetDesign(work->view->mails[work->mailIndex])),
                                 work->mailIndex);
        work->childProc = MAILBOX_CHILD_PARTY_GIVE;
        work->nextState = MAILBOX_STATE_START_CHILD;
        return MailBox_StartWipeOut(work, MAILBOX_STATE_EXIT);
    case 0:
    case MAILBOX_MENU_ACTION_CANCEL:
        MailBox_FreeMenu(work);
        MailBox_HideMessageWindow(work);
        BGWindowFrame_Hide(work->view->frames, MAILBOX_FRAME_SELECTED);
        MailBox_SetDimmed(work->view, FALSE);
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_CURSOR, TRUE);
        return MAILBOX_STATE_SELECT_MAIL;
    default:
        return MAILBOX_STATE_WAIT_MENU;
    }
}

static u32 MailBox_StateReadMail(MailBoxWork *work) {
    if (MailBox_IsReturnPressed() == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_RETURN_BUTTON, 9);
        work->nextState = MAILBOX_STATE_CLOSE_MAIL;
        return MAILBOX_STATE_PRESS_RETURN;
    }
    return MAILBOX_STATE_READ_MAIL;
}

static u32 MailBox_StateCloseMail(MailBoxWork *work) {
    MailBox_ClearMail(work);
    MailBox_UpdateCursor(work, CursorMove_GetPosition(work->view->cursor));
    MailBox_Nop2(work->view);
    BGWindowFrame_Hide(work->view->frames, MAILBOX_FRAME_SELECTED);
    MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_CURSOR, TRUE);
    MailBox_SetDimmed(work->view, FALSE);
    return MAILBOX_STATE_SELECT_MAIL;
}

static u32 MailBox_StateAskErase(MailBoxWork *work) {
    return MailBox_StartYesNumber(work, MAILBOX_QUESTION_ERASE);
}

static u32 MailBox_StateEraseNotice(MailBoxWork *work) {
    MailBox_SetMessage(work, MAILBOX_MESSAGE_ASK_HOLD);
    return MailBox_StartMessage(work, FALSE, MAILBOX_STATE_ASK_GIVE);
}

static u32 MailBox_StateAskGive(MailBoxWork *work) {
    return MailBox_StartYesNumber(work, MAILBOX_QUESTION_GIVE);
}

static u32 MailBox_StatePartyReturn(MailBoxWork *work) {
    if (work->partyResult != PARTY_LIST_RESULT_WRITE_MAIL) {
        work->nextState = MAILBOX_STATE_GIVE_FADE_IN;
        return MAILBOX_STATE_INIT;
    }
    work->childProc = MAILBOX_CHILD_MAIL_SYSTEM;
    return MAILBOX_STATE_START_CHILD;
}

static u32 MailBox_StateGiveFadeIn(MailBoxWork *work) {
    MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_CURSOR, FALSE);
    MailBox_SetDimmed(work->view, TRUE);
    return MailBox_StartWipeIn(work, MAILBOX_STATE_GIVE_RESULT);
}

static u32 MailBox_StateGiveResult(MailBoxWork *work) {
    MailBox_ShowMessageWindow(work);
    return MailBox_GiveNumber(work);
}

static u32 MailBox_StateMailWritten(MailBoxWork *work) {
    if (!work->mailGiven) {
        work->nextState = MAILBOX_STATE_GIVE_FADE_IN;
        return MAILBOX_STATE_INIT;
    }
    MailBox_CreatePartyParam(work, PARTY_LIST_MODE_GIVE_ITEM_EXIT, work->item, work->partyPosition);
    work->childProc = MAILBOX_CHILD_PARTY_PICK;
    return MAILBOX_STATE_START_CHILD;
}

static u32 MailBox_StatePressReturn(MailBoxWork *work) {
    if (!CellActor_IsAnimActive(work->view->actors[MAILBOX_ACTOR_RETURN_BUTTON])) {
        work->param->result = MAILBOX_RESULT_RETURN;
        MailBox_SetActorAnim(work->view, MAILBOX_ACTOR_CLOSE_BUTTON, 0);
        return work->nextState;
    }
    return MAILBOX_STATE_PRESS_RETURN;
}

static u32 MailBox_StatePressClose(MailBoxWork *work) {
    if (!CellActor_IsAnimActive(work->view->actors[MAILBOX_ACTOR_CLOSE_BUTTON])) {
        work->param->result = MAILBOX_RESULT_CLOSE;
        return work->nextState;
    }
    return MAILBOX_STATE_PRESS_CLOSE;
}

static u32 MailBox_StateBackToList(MailBoxWork *work) {
    MailBox_HideMessageWindow(work);
    BGWindowFrame_Hide(work->view->frames, MAILBOX_FRAME_SELECTED);
    MailBox_UpdateCursor(work, CursorMove_GetPosition(work->view->cursor));
    MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_CURSOR, TRUE);
    MailBox_SetDimmed(work->view, FALSE);
    return MAILBOX_STATE_SELECT_MAIL;
}

static u32 MailBox_StartWipeIn(MailBoxWork *work, u32 nextState) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_MAILBOX_VIEW);
    work->view->wipeNextState = nextState;
    return MAILBOX_STATE_WAIT_WIPE;
}

static u32 MailBox_StartWipeOut(MailBoxWork *work, u32 nextState) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_MAILBOX_VIEW);
    work->view->wipeNextState = nextState;
    return MAILBOX_STATE_WAIT_WIPE;
}

static u32 MailBox_StartMessage(MailBoxWork *work, u8 waitForInput, u32 nextState) {
    work->view->waitForInput = waitForInput;
    work->nextState = nextState;
    return MAILBOX_STATE_WAIT_MESSAGE;
}

static u32 MailBox_StartYesNumber(MailBoxWork *work, u32 index) {
    work->view->yesNoIndex = index;
    MailBox_CreateYesNoMenu(work);
    return MAILBOX_STATE_WAIT_YES_NUMBER;
}

static u32 MailBox_StartFrameFx(MailBoxWork *work, u32 frame, u32 nextState) {
    MailBoxPaletteFx *fx;
    s8 x;
    s8 y;
    u16 width;
    u16 height;

    BGWindowFrame_GetPosition(work->view->frames, frame, &x, &y);
    BGWindowFrame_GetSize(work->view->frames, frame, &width, &height);
    fx = &work->view->paletteFx;
    fx->onScreen = TRUE;
    fx->target = 2;
    fx->firstPalette = 2;
    fx->secondPalette = 1;
    fx->phase = MAILBOX_PALETTE_FX_APPLY_FIRST;
    fx->timer = 0;
    fx->x = x;
    fx->y = y;
    fx->width = width;
    fx->height = height;
    work->nextState = nextState;
    return MAILBOX_STATE_WAIT_PALETTE_FX;
}

static u32 MailBox_StartPageFx(MailBoxWork *work, u32 actorIndex, u32 nextState) {
    MailBoxPaletteFx *fx = &work->view->paletteFx;

    fx->onScreen = FALSE;
    fx->target = actorIndex;
    fx->firstPalette = 1;
    fx->secondPalette = 0;
    fx->phase = MAILBOX_PALETTE_FX_APPLY_FIRST;
    fx->timer = 0;
    work->nextState = nextState;
    return MAILBOX_STATE_WAIT_PALETTE_FX;
}

static void MailBox_SetDimmed(MailBoxView *view, BOOL dimmed) {
    if (dimmed == TRUE) {
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_PREVIOUS_PAGE, TRUE);
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_NEXT_PAGE, TRUE);
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_RETURN_BUTTON, TRUE);
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_CLOSE_BUTTON, TRUE);
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 8, 4, 12);
    } else {
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_PREVIOUS_PAGE, FALSE);
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_NEXT_PAGE, FALSE);
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_RETURN_BUTTON, FALSE);
        MailBox_SetActorBlend(view, MAILBOX_ACTOR_CLOSE_BUTTON, FALSE);
        G2_BlendNone();
    }
}

static void MailBox_SetDimmedForReading(MailBoxView *view) {
    MailBox_SetActorBlend(view, MAILBOX_ACTOR_PREVIOUS_PAGE, TRUE);
    MailBox_SetActorBlend(view, MAILBOX_ACTOR_NEXT_PAGE, TRUE);
    MailBox_SetActorBlend(view, MAILBOX_ACTOR_RETURN_BUTTON, FALSE);
    MailBox_SetActorBlend(view, MAILBOX_ACTOR_CLOSE_BUTTON, FALSE);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 8, 4, 12);
}

static void MailBox_ShowMail(MailBoxWork *work) {
    MailBox_LoadMailGraphics(work);
    MailBox_PrintMail(work);
}

static void MailBox_ClearMail(MailBoxWork *work) {
    int i;

    for (i = 0; i < 3; i++) {
        if (EasyChatData_IsNotEmpty(MailData_GetMessage(work->view->mails[work->mailIndex], i))) {
            EasyChatDraw_Clear(work->view->easyChatDraw, i, FALSE);
        }
    }
    if (work->view->stampSentence.words[0] != 0) {
        EasyChatDraw_Clear(work->view->easyChatDraw, i, FALSE);
    }
    GFL_BGSystemClearScript(4);
    GFL_BGSystemClearScript(5);
}

static void MailBox_TakeMailItem(MailBoxWork *work) {
    BagSave *bag = GameData_GetBag(work->param->gameData);

    work->item = PML_ItemGetMailItemID(MailData_GetDesign(work->view->mails[work->mailIndex]));
    if (BagSave_AddItem(bag, work->item, 1, HEAPID_MAILBOX_VIEW) == TRUE) {
        work->bagFull = FALSE;
    } else {
        work->bagFull = TRUE;
    }
}

static void MailBox_EraseMail(MailBoxWork *work) {
    MailBox_ResetMail(work->mails, 0, work->mailIndex);
}

static void MailBox_CreatePartyParam(MailBoxWork *work, u32 mode, u16 item, u16 mailIndex) {
    PokemonListParam *param = PokemonListParam_Create(work->param->gameData, mode,
                                                      GameData_GetParty(work->param->gameData), HEAPID_MAILBOX_PROC);

    param->item = item;
    param->mailboxSlot = mailIndex;
    work->childParam = param;
}

static u32 MailBox_StartPartyList(MailBoxWork *work) {
    PokemonListParam *param = work->childParam;

    param->index = work->partyPosition;
    QueueGameProc(work->procManager, OVERLAY_ID(165), &PARTY_LIST_PROC_FUNCTIONS, work->childParam);
    return 0;
}

static u32 MailBox_EndPartyListCancel(MailBoxWork *work) {
    GFL_HeapFree(work->childParam);
    return MAILBOX_STATE_WIPE_IN;
}

static u32 MailBox_EndPartyListPick(MailBoxWork *work) {
    PokemonListParam *param = work->childParam;

    work->partyPosition = param->index;
    work->partyResult = param->result;
    GFL_HeapFree(param);
    return 0;
}

static u32 MailBox_EndPartyListCancelAsk(MailBoxWork *work) {
    GFL_HeapFree(work->childParam);
    return MAILBOX_STATE_WIPE_IN;
}

static u32 MailBox_StartMailSystem(MailBoxWork *work) {
    work->childParam = MailTool_CreateWriteParam(work->param->gameData, 2, work->partyPosition,
                                                 PML_ItemGetMailID(work->item), HEAPID_MAILBOX_PROC);
    QueueGameProc(work->procManager, OVERLAY_NONE, &sMailSystemProc, work->childParam);
    return 0;
}

static u32 MailBox_EndMailSystem(MailBoxWork *work) {
    work->mailGiven = MailTool_IsWritten(work->childParam);
    if (work->mailGiven == TRUE) {
        MailTool_GiveMail(work->childParam,
                          PokemonParty_GetPkm(GameData_GetParty(work->param->gameData), work->partyPosition));
        BagSave_SubItem(GameData_GetBag(work->param->gameData), work->item, 1, HEAPID_MAILBOX_PROC);
    }
    MailTool_FreeParam(work->childParam);
    return 0;
}

static u32 MailBox_EraseYes(MailBoxWork *work) {
    MailBox_TakeMailItem(work);
    MailBox_EraseMail(work);
    MailBox_FreeMails(work);
    MailBox_LoadMails(work);
    if (work->view->mailCount <= MAILBOX_PAGE_SIZE) {
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_PREVIOUS_PAGE, FALSE);
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_NEXT_PAGE, FALSE);
    }
    if (work->page > work->view->maxPage) {
        work->page = work->view->maxPage;
        work->cursor = 0;
    }
    MailBox_UpdateMailList(work);
    BGWindowFrame_Hide(work->view->frames, MAILBOX_FRAME_SELECTED);
    MailBox_SetMessage(work, MAILBOX_MESSAGE_ERASED);
    return MailBox_StartMessage(work, TRUE, MAILBOX_STATE_ERASE_NOTICE);
}

static u32 MailBox_GiveYes(MailBoxWork *work) {
    MailBox_CreatePartyParam(work, PARTY_LIST_MODE_GIVE_ITEM, work->item, 0);
    work->childProc = MAILBOX_CHILD_PARTY_ASK;
    work->nextState = MAILBOX_STATE_START_CHILD;
    return MailBox_StartWipeOut(work, MAILBOX_STATE_EXIT);
}

static u32 MailBox_GiveNumber(MailBoxWork *work) {
    if (!work->bagFull) {
        MailBox_SetMessage(work, MAILBOX_MESSAGE_HOLD_DONE);
    } else {
        MailBox_SetMessage(work, MAILBOX_MESSAGE_BAG_FULL);
    }
    return MailBox_StartMessage(work, TRUE, MAILBOX_STATE_BACK_TO_LIST);
}
