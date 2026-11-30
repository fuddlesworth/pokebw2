// The ROM names this file b_plist_main.c.
#include "battle/select/select_party_list_main.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_party_list_anim.h"
#include "battle/select/select_party_list_bmp.h"
#include "battle/select/select_party_list_cursor.h"
#include "battle/select/select_party_list_obj.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_hm_check.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_hp_gauge.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_party_list.h"

// The battle party list's entry, task and states (b_plist_main.c, named by the ROM's embedded string): the list
// copies the party's data once, then runs one state function a frame, each returning the next state, until state
// 0x21 frees everything and sets the parameter's done. The pages are 0 the list, 1 the chosen Pokémon, 2 its
// summary, 3 its moves, 4 one move, 5 the move to restore PP to, 6 the move to forget, 7 the confirmation and 8 the
// position to fill.

static void BattlePartyListMain_Task(TCB *tcb, void *data);
static int BattlePartyListMain_StateInit(BattlePartyListWork *work);
static int BattlePartyListMain_StateStartWipe(BattlePartyListWork *work);
static int BattlePartyListMain_StateWaitWipe(BattlePartyListWork *work);
static int BattlePartyListMain_StatePartyPage(BattlePartyListWork *work);
static int BattlePartyListMain_SelectItemTarget(BattlePartyListWork *work);
static int BattlePartyListMain_StateSelectedPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateSummaryPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateMovesPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateMoveInfoPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateMoveInfoOnly(BattlePartyListWork *work);
static int BattlePartyListMain_StateForgetPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateConfirmPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateHMMessage(BattlePartyListWork *work);
static int BattlePartyListMain_StatePPRestorePage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToPartyPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToSelectedPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToSummaryPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToMovesPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToMoveInfoPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToForgetMovePage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToConfirmForgetPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateToPPRestorePage(BattlePartyListWork *work);
static int BattlePartyListMain_StateRedrawPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateOpenSwitchMessage(BattlePartyListWork *work);
static int BattlePartyListMain_StateCloseMessage(BattlePartyListWork *work);
static int BattlePartyListMain_StatePrintMessage(BattlePartyListWork *work);
static int BattlePartyListMain_StateWaitMessageKey(BattlePartyListWork *work);
static int BattlePartyListMain_StateWaitButtonAnim(BattlePartyListWork *work);
static int BattlePartyListMain_StateStartExit(BattlePartyListWork *work);
static int BattlePartyListMain_StateWaitFadeOut(BattlePartyListWork *work);
static BOOL BattlePartyListMain_Exit(TCB *tcb, BattlePartyListWork *work);
static void BattlePartyListMain_InitBG(BattlePartyListWork *work);
static void BattlePartyListMain_ExitBG(void);
static void BattlePartyListMain_LoadGraphics(BattlePartyListWork *work);
static void BattlePartyListMain_InitText(BattlePartyListWork *work);
static void BattlePartyListMain_ExitText(BattlePartyListWork *work);
static void BattlePartyListMain_SetPokemon(BattlePartyListWork *work, PartyPkm *pkm, BattlePartyListPokemon *row);
static void BattlePartyListMain_InitPokemon(BattlePartyListWork *work);
static BOOL BattlePartyListMain_UpdatePartyCursor(BattlePartyListWork *work);
static u8 BattlePartyListMain_GetNextPosition(BattlePartyListWork *work, int pos, int dir);
static void BattlePartyListMain_DrawExpBar(BattlePartyListWork *work, u8 page);
static BOOL BattlePartyListMain_ChangePage(BattlePartyListWork *work, u8 page);
static void BattlePartyListMain_LoadPageScrn(BattlePartyListWork *work, u8 page);
static BOOL BattlePartyListMain_CanSwitch(BattlePartyListWork *work);
static u8 BattlePartyListMain_IsEgg(BattlePartyListWork *work);
static BOOL BattlePartyListMain_IsMulti(BattlePartyListWork *work);
static BOOL BattlePartyListMain_IsHMMove(BattlePartyListWork *work);
static BOOL BattlePartyListMain_IsInBattle(BattlePartyListWork *work, int pos);
static BOOL BattlePartyListMain_IsBattlePosition(BattlePartyListWork *work, u8 pos);
static BOOL BattlePartyListMain_IsChosen(BattlePartyListWork *work, u8 pos);
static void BattlePartyListMain_InitPageCursor(BattlePartyListWork *work, u8 page);
static void BattlePartyListMain_InitOrder(BattlePartyListWork *work);
static void BattlePartyListMain_SwapOrder(BattlePartyListWork *work, u8 position1, u8 pos2);
static BOOL BattlePartyListMain_IsSlotChosen(BattlePartyListWork *work, u8 slot);
static void BattlePartyListMain_SetChosenSlot(BattlePartyListWork *work, u8 idx, u8 pos);
static void BattlePartyListMain_PushSwap(BattlePartyListWork *work, u8 position1, u8 pos2);
static int BattlePartyListMain_StateToSwitchPositionPage(BattlePartyListWork *work);
static BOOL BattlePartyListMain_CanPlace(BattlePartyListWork *work);
static int BattlePartyListMain_StatePositionPage(BattlePartyListWork *work);
static int BattlePartyListMain_StateCloseSwapMessage(BattlePartyListWork *work);
static void BattlePartyListMain_GetPlatePosition(u8 *x, u8 *y, u8 pos);
static void BattlePartyListMain_CopyPlateScrn(u16 *buf, u8 bg, u8 pos);
static void BattlePartyListMain_MovePlateIcons(BattlePartyListWork *work, u8 pos, BOOL back);
static BOOL BattlePartyListMain_SwapPlatesAnim(BattlePartyListWork *work);
static int BattlePartyListMain_StateSwapAnim(BattlePartyListWork *work);
static BOOL BattlePartyListMain_HasTwoFainted(BattlePartyListWork *work);
static BOOL BattlePartyListMain_HasReserve(BattlePartyListWork *work);
static void BattlePartyListMain_ChooseFaintedPosition(BattlePartyListWork *work);
static void BattlePartyListMain_ClearChosen(BattlePartyListWork *work);
static BOOL BattlePartyListMain_CheckQuit(BattlePartyListWork *work);
static void BattlePartyListMain_PlaySE(BattlePartyListWork *work, u32 se);
static void BattlePartyListMain_PlayMessageSE(BattlePartyListWork *work, u32 se);

// The NSCR files of BGs 6 and 7, by page
static const u32 sBattlePartyListPageScreenFiles[9][2] = {
    { 1, 0 }, { 15, 14 }, { 5, 4 }, { 3, 2 }, { 7, 6 }, { 9, 8 }, { 11, 10 }, { 13, 12 }, { 1, 0 },
};

// The list position of each party slot in a multi battle, by the player's column
static const u8 sBattlePartyListMultiBattlePartyOrder[2][6] = {
    { 0, 3, 1, 4, 2, 5 },
    { 3, 0, 4, 1, 5, 2 },
};

enum {
    BATTLE_PARTY_LIST_STATE_INIT = 0,
    BATTLE_PARTY_LIST_STATE_START_WIPE = 1,
    BATTLE_PARTY_LIST_STATE_WAIT_WIPE = 2,
    BATTLE_PARTY_LIST_STATE_PARTY_PAGE = 3,
    BATTLE_PARTY_LIST_STATE_SELECTED_PAGE = 4,
    BATTLE_PARTY_LIST_STATE_SUMMARY_PAGE = 5,
    BATTLE_PARTY_LIST_STATE_MOVES_PAGE = 6,
    BATTLE_PARTY_LIST_STATE_MOVE_INFO_PAGE = 7,
    BATTLE_PARTY_LIST_STATE_POSITION_PAGE = 8,
    BATTLE_PARTY_LIST_STATE_SWAP_ANIM = 9,
    BATTLE_PARTY_LIST_STATE_CLOSE_SWAP_MESSAGE = 10,
    BATTLE_PARTY_LIST_STATE_TO_PARTY = 11,
    BATTLE_PARTY_LIST_STATE_TO_SELECTED = 12,
    BATTLE_PARTY_LIST_STATE_TO_SUMMARY = 13,
    BATTLE_PARTY_LIST_STATE_TO_MOVES = 14,
    BATTLE_PARTY_LIST_STATE_TO_MOVE_INFO = 15,
    BATTLE_PARTY_LIST_STATE_TO_FORGET = 16,
    BATTLE_PARTY_LIST_STATE_TO_CONFIRM = 17,
    BATTLE_PARTY_LIST_STATE_TO_PP_RESTORE = 18,
    BATTLE_PARTY_LIST_STATE_TO_POSITION = 19,
    BATTLE_PARTY_LIST_STATE_REDRAW_PAGE = 20,
    BATTLE_PARTY_LIST_STATE_OPEN_SWITCH_MESSAGE = 21,
    BATTLE_PARTY_LIST_STATE_CLOSE_MESSAGE = 22,
    BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE = 23,
    BATTLE_PARTY_LIST_STATE_WAIT_MESSAGE_KEY = 24,
    BATTLE_PARTY_LIST_STATE_FORGET_PAGE = 25,
    BATTLE_PARTY_LIST_STATE_CONFIRM_PAGE = 26,
    BATTLE_PARTY_LIST_STATE_HM_MESSAGE = 27,
    BATTLE_PARTY_LIST_STATE_PP_RESTORE_PAGE = 28,
    BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM = 29,
    BATTLE_PARTY_LIST_STATE_MOVE_INFO_ONLY = 30,
    BATTLE_PARTY_LIST_STATE_START_EXIT = 31,
    BATTLE_PARTY_LIST_STATE_WAIT_FADE_OUT = 32,
    BATTLE_PARTY_LIST_STATE_EXIT = 33,
};

static int (*const sBattlePartyListStateFunctions[])(BattlePartyListWork *work) = {
    BattlePartyListMain_StateInit,
    BattlePartyListMain_StateStartWipe,
    BattlePartyListMain_StateWaitWipe,
    BattlePartyListMain_StatePartyPage,
    BattlePartyListMain_StateSelectedPage,
    BattlePartyListMain_StateSummaryPage,
    BattlePartyListMain_StateMovesPage,
    BattlePartyListMain_StateMoveInfoPage,
    BattlePartyListMain_StatePositionPage,
    BattlePartyListMain_StateSwapAnim,
    BattlePartyListMain_StateCloseSwapMessage,
    BattlePartyListMain_StateToPartyPage,
    BattlePartyListMain_StateToSelectedPage,
    BattlePartyListMain_StateToSummaryPage,
    BattlePartyListMain_StateToMovesPage,
    BattlePartyListMain_StateToMoveInfoPage,
    BattlePartyListMain_StateToForgetMovePage,
    BattlePartyListMain_StateToConfirmForgetPage,
    BattlePartyListMain_StateToPPRestorePage,
    BattlePartyListMain_StateToSwitchPositionPage,
    BattlePartyListMain_StateRedrawPage,
    BattlePartyListMain_StateOpenSwitchMessage,
    BattlePartyListMain_StateCloseMessage,
    BattlePartyListMain_StatePrintMessage,
    BattlePartyListMain_StateWaitMessageKey,
    BattlePartyListMain_StateForgetPage,
    BattlePartyListMain_StateConfirmPage,
    BattlePartyListMain_StateHMMessage,
    BattlePartyListMain_StatePPRestorePage,
    BattlePartyListMain_StateWaitButtonAnim,
    BattlePartyListMain_StateMoveInfoOnly,
    BattlePartyListMain_StateStartExit,
    BattlePartyListMain_StateWaitFadeOut,
};

void BattlePartyListMain_Start(BattlePartyListParam *param) {
    BattlePartyListWork *work;

    if (param->partyIndex > 5) {
        param->partyIndex = 0;
    }
    work = GFL_HeapAllocate(param->heapId, sizeof(BattlePartyListWork), TRUE, "b_plist_main.c", 304);
    GFL_TCBManagerAddTask(param->tcbManager, BattlePartyListMain_Task, work, 100);
    work->param = param;
    if (param->mode != BATTLE_PARTY_LIST_MODE_MOVE_INFO) {
        param->slot = 0;
    } else if (BattlePartyListMain_IsMulti(work) == TRUE && param->multiTrainerIndex == 1) {
        param->partyIndex++;
    }
    work->paletteFade = param->paletteFade;
    work->seq = BATTLE_PARTY_LIST_STATE_INIT;
    work->startPosition = param->partyIndex;
    work->initialized = FALSE;
}

static void BattlePartyListMain_Task(TCB *tcb, void *data) {
    BattlePartyListWork *work = data;

    if (work->param->abort == 1) {
        BattlePartyListMain_ClearChosen(work);
        work->seq = BATTLE_PARTY_LIST_STATE_EXIT;
    }
    if (work->seq != BATTLE_PARTY_LIST_STATE_EXIT) {
        work->seq = sBattlePartyListStateFunctions[work->seq](work);
    }
    if (work->seq == BATTLE_PARTY_LIST_STATE_EXIT && BattlePartyListMain_Exit(tcb, work) == TRUE) {
        return;
    }
    GFL_TCBExManagerUpdate(work->tcbExManager);
    BattlePartyListObj_UpdatePokemonIconAnims(work);
    BattlePartyListAnim_MainButtonAnim(work);
    BattlePartyListBmp_FlushWindows(work);
}

static int BattlePartyListMain_StateInit(BattlePartyListWork *work) {
    G2S_BlendNone();
    GXS_SetMasterBrightness(-16);
    work->tcbExManager = GFL_TCBExManagerCreate(work->param->heapId, work->param->heapId, 1, 4);
    if (work->param->mode == BATTLE_PARTY_LIST_MODE_FORGET_MOVE) {
        work->page = BATTLE_PARTY_LIST_PAGE_FORGET_MOVE;
    } else if (work->param->mode == BATTLE_PARTY_LIST_MODE_MOVE_INFO) {
        work->page = BATTLE_PARTY_LIST_PAGE_MOVE_INFO;
    } else {
        work->page = BATTLE_PARTY_LIST_PAGE_PARTY;
    }
    work->cursor = BattleAppCursor_Create(work->param->heapId);
    BattlePartyListMain_InitOrder(work);
    BattlePartyListMain_InitPokemon(work);
    BattlePartyListMain_InitBG(work);
    BattlePartyListMain_LoadGraphics(work);
    BattlePartyListMain_InitText(work);
    BattlePartyListMain_LoadPageScrn(work, work->page);
    BattlePartyListAnim_PutPageButtons(work, work->page);
    BattlePartyListAnim_RestorePalette(work, work->page);
    BattlePartyListObj_Init(work);
    if (work->param->mode == BATTLE_PARTY_LIST_MODE_MOVE_INFO) {
        BattlePartyListObj_ShowMoveTypes(work);
    }
    BattlePartyListObj_SetPage(work, work->page);
    BattlePartyListBmp_Init(work);
    BattlePartyListBmp_DrawPage(work, work->page);
    BattlePartyListBmp_TransferPage(work);
    if (*work->param->usingKeys == 1) {
        work->cursorVisible = TRUE;
    } else {
        work->cursorVisible = FALSE;
    }
    BattleAppCursor_SetVisible(work->cursor, work->cursorVisible);
    if (work->page == BATTLE_PARTY_LIST_PAGE_PARTY) {
        if (BattlePartyListMain_IsPartnerSlot(work, BattlePartyListMain_GetPartySlot(work, 0)) == TRUE) {
            work->param->partyIndex = 1;
        }
        BattlePartyListCursor_Create(work, work->page, work->param->partyIndex);
    } else if (work->param->mode == BATTLE_PARTY_LIST_MODE_MOVE_INFO) {
        BattlePartyListCursor_Create(work, work->page, work->param->slot);
    } else {
        BattlePartyListCursor_Create(work, work->page, 0);
    }
    BattlePartyListMain_DrawExpBar(work, work->page);
    PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 0, 16, 0, 0, work->param->tcbManager);
    work->initialized = TRUE;
    return BATTLE_PARTY_LIST_STATE_START_WIPE;
}

static int BattlePartyListMain_StateStartWipe(BattlePartyListWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->param->heapId);
        return BATTLE_PARTY_LIST_STATE_WAIT_WIPE;
    }
    return BATTLE_PARTY_LIST_STATE_START_WIPE;
}

static int BattlePartyListMain_StateWaitWipe(BattlePartyListWork *work) {
    if (GFL_WipeIsFinished() == TRUE) {
        if (work->param->mode == BATTLE_PARTY_LIST_MODE_FORGET_MOVE) {
            return BATTLE_PARTY_LIST_STATE_FORGET_PAGE;
        }
        if (work->param->mode == BATTLE_PARTY_LIST_MODE_MOVE_INFO) {
            return BATTLE_PARTY_LIST_STATE_MOVE_INFO_ONLY;
        }
        return BATTLE_PARTY_LIST_STATE_PARTY_PAGE;
    }
    return BATTLE_PARTY_LIST_STATE_WAIT_WIPE;
}

static int BattlePartyListMain_StatePartyPage(BattlePartyListWork *work) {
    u8 position1;
    u8 pos2;

    if (PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return BATTLE_PARTY_LIST_STATE_PARTY_PAGE;
    }
    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    if (BattlePartyListMain_UpdatePartyCursor(work) == TRUE) {
        if (work->param->partyIndex == BATTLE_PARTY_LIST_PARTY_CANCEL) {
            if (work->param->mode == BATTLE_PARTY_LIST_MODE_FAINTED) {
                if (BattlePartyListMain_PopSwap(work, &position1, &pos2, TRUE) == TRUE) {
                    if (position1 < pos2) {
                        work->param->chosen[position1] = BATTLE_PARTY_LIST_NONE;
                    } else {
                        work->param->chosen[pos2] = BATTLE_PARTY_LIST_NONE;
                    }
                    work->swapAnimPosition[0] = position1;
                    work->swapAnimPosition[1] = pos2;
                    work->animSequence = 0;
                    BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
                    return BATTLE_PARTY_LIST_STATE_SWAP_ANIM;
                }
            } else if (work->param->mode != BATTLE_PARTY_LIST_MODE_MID_TURN) {
                BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
                BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
                BattlePartyListMain_ClearChosen(work);
                return BATTLE_PARTY_LIST_STATE_START_EXIT;
            }
        } else {
            BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
            BattlePartyListAnim_StartButtonAnim(work, work->param->partyIndex);
            if (work->param->mode == BATTLE_PARTY_LIST_MODE_ITEM) {
                return BattlePartyListMain_SelectItemTarget(work);
            }
            work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SELECTED;
            return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
        }
    }
    return BATTLE_PARTY_LIST_STATE_PARTY_PAGE;
}

static int BattlePartyListMain_SelectItemTarget(BattlePartyListWork *work) {
    BattlePartyListParam *param = work->param;

    if (work->pokemon[BattlePartyListMain_GetPartySlot(work, param->partyIndex)].isEgg) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BattlePartyList_Text_WontHaveAnyEffect, work->stringBuf);
        BattlePartyListBmp_OpenMessage(work);
        work->param->partyIndex = BATTLE_PARTY_LIST_PARTY_CANCEL;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_START_EXIT;
        BattlePartyListMain_ClearChosen(work);
        return BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE;
    }
    if (param->embargo[BattlePartyListMain_GetPartySlot(work, param->partyIndex)] != 0) {
        BattlePartyListBmp_SetEmbargoMessage(work);
        BattlePartyListBmp_OpenMessage(work);
        work->param->partyIndex = BATTLE_PARTY_LIST_PARTY_CANCEL;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_START_EXIT;
        BattlePartyListMain_ClearChosen(work);
        return BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE;
    }
    if (GetItemParam(param->item, ITEM_PARAM_PP_RESTORE, param->heapId) != 0 &&
        GetItemParam(param->item, ITEM_PARAM_PP_RESTORE_ALL, param->heapId) == 0) {
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_PP_RESTORE;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    }
    param->chosen[0] = BattlePartyListMain_GetPartySlot(work, param->partyIndex);
    return BATTLE_PARTY_LIST_STATE_START_EXIT;
}

static int BattlePartyListMain_StateSelectedPage(BattlePartyListWork *work) {
    BattlePartyListParam *param;

    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    switch (CursorMove_Update(work->cursorMove)) {
    case BATTLE_PARTY_LIST_SELECTED_CURSOR_SWITCH:
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_SWITCH);
        if (BattlePartyListMain_CanSwitch(work) == TRUE) {
            param = work->param;
            if (param->mode != BATTLE_PARTY_LIST_MODE_FAINTED) {
                param->chosen[param->switchOutPosition] = BattlePartyListMain_GetPartySlot(work, param->partyIndex);
                return BATTLE_PARTY_LIST_STATE_START_EXIT;
            }
            if (BattlePartyListMain_HasTwoFainted(work) == FALSE) {
                BattlePartyListMain_ChooseFaintedPosition(work);
                return BATTLE_PARTY_LIST_STATE_START_EXIT;
            }
            work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_POSITION;
            return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
        }
        work->nextSequence = BATTLE_PARTY_LIST_STATE_OPEN_SWITCH_MESSAGE;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_SELECTED_CURSOR_SUMMARY:
        if (BattlePartyListMain_IsEgg(work) == TRUE) {
            break;
        }
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_SELECTED_SUMMARY);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SUMMARY;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_SELECTED_CURSOR_MOVES:
        if (BattlePartyListMain_IsEgg(work) == TRUE) {
            break;
        }
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_SELECTED_MOVES);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_MOVES;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_SELECTED_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_PARTY;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_PARTY;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_SELECTED_PAGE;
}

static int BattlePartyListMain_StateSummaryPage(BattlePartyListWork *work) {
    u8 pos;

    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    switch (CursorMove_Update(work->cursorMove)) {
    case BATTLE_PARTY_LIST_SUMMARY_CURSOR_PREVIOUS:
        pos = BattlePartyListMain_GetNextPosition(work, work->param->partyIndex, -1);
        if (pos == BATTLE_PARTY_LIST_NONE) {
            break;
        }
        work->param->partyIndex = pos;
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_REDRAW_PAGE;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_SUMMARY_CURSOR_NEXT:
        pos = BattlePartyListMain_GetNextPosition(work, work->param->partyIndex, 1);
        if (pos == BATTLE_PARTY_LIST_NONE) {
            break;
        }
        work->param->partyIndex = pos;
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_REDRAW_PAGE;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_SUMMARY_CURSOR_MOVES:
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_SUMMARY_MOVES);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_MOVES;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_SUMMARY_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->page1Position = BATTLE_PARTY_LIST_SELECTED_CURSOR_SUMMARY;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SELECTED;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->page1Position = BATTLE_PARTY_LIST_SELECTED_CURSOR_SUMMARY;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SELECTED;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_SUMMARY_PAGE;
}

static int BattlePartyListMain_StateMovesPage(BattlePartyListWork *work) {
    u32 ret;
    u8 pos;

    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    ret = CursorMove_Update(work->cursorMove);
    switch (ret) {
    case BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_0:
    case BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_1:
    case BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_2:
    case BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_3:
        if (work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[ret].move == 0) {
            break;
        }
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, ret + BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_0);
        work->param->slot = ret;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_MOVE_INFO;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_MOVES_CURSOR_PREVIOUS:
        pos = BattlePartyListMain_GetNextPosition(work, work->param->partyIndex, -1);
        if (pos == BATTLE_PARTY_LIST_NONE) {
            break;
        }
        work->param->partyIndex = pos;
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_REDRAW_PAGE;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_MOVES_CURSOR_NEXT:
        pos = BattlePartyListMain_GetNextPosition(work, work->param->partyIndex, 1);
        if (pos == BATTLE_PARTY_LIST_NONE) {
            break;
        }
        work->param->partyIndex = pos;
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_REDRAW_PAGE;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_MOVES_CURSOR_SUMMARY:
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_MOVES_SUMMARY);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SUMMARY;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_MOVES_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->page1Position = BATTLE_PARTY_LIST_SELECTED_CURSOR_MOVES;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SELECTED;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->page1Position = BATTLE_PARTY_LIST_SELECTED_CURSOR_MOVES;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SELECTED;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_MOVES_PAGE;
}

static int BattlePartyListMain_StateMoveInfoPage(BattlePartyListWork *work) {
    u32 ret;

    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    ret = CursorMove_Update(work->cursorMove);
    switch (ret) {
    case BATTLE_PARTY_LIST_MOVE_CURSOR_0:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_1:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_2:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_3:
        if (work->param->slot == ret) {
            break;
        }
        if (work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[ret].move == 0) {
            break;
        }
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        work->param->slot = ret;
        return BATTLE_PARTY_LIST_STATE_TO_MOVE_INFO;
    case BATTLE_PARTY_LIST_MOVE_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_MOVES;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_MOVES;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_MOVE_INFO_PAGE;
}

static int BattlePartyListMain_StateMoveInfoOnly(BattlePartyListWork *work) {
    u32 ret;

    if (PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return BATTLE_PARTY_LIST_STATE_MOVE_INFO_ONLY;
    }
    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    ret = CursorMove_Update(work->cursorMove);
    switch (ret) {
    case BATTLE_PARTY_LIST_MOVE_CURSOR_0:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_1:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_2:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_3:
        if (work->param->slot == ret) {
            break;
        }
        if (work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[ret].move == 0) {
            break;
        }
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        work->param->slot = ret;
        return BATTLE_PARTY_LIST_STATE_TO_MOVE_INFO;
    case BATTLE_PARTY_LIST_MOVE_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_MOVE_INFO_ONLY;
}

static int BattlePartyListMain_StateForgetPage(BattlePartyListWork *work) {
    u32 ret;

    if (PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return BATTLE_PARTY_LIST_STATE_FORGET_PAGE;
    }
    ret = CursorMove_Update(work->cursorMove);
    switch (ret) {
    case BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_0:
    case BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_1:
    case BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_2:
    case BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_3:
    case BATTLE_PARTY_LIST_FORGET_CURSOR_NEW_MOVE:
        work->param->slot = ret;
        work->page6Position = ret;
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, ret + BATTLE_PARTY_LIST_BUTTON_FORGET_0);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_CONFIRM;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_FORGET_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        work->param->slot = BATTLE_PARTY_LIST_MOVE_SLOT_NONE;
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        work->param->slot = BATTLE_PARTY_LIST_MOVE_SLOT_NONE;
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_FORGET_PAGE;
}

static int BattlePartyListMain_StateConfirmPage(BattlePartyListWork *work) {
    switch (CursorMove_Update(work->cursorMove)) {
    case BATTLE_PARTY_LIST_CONFIRM_CURSOR_CONFIRM:
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_CONFIRM_FORGET);
        if (BattlePartyListMain_IsHMMove(work) == FALSE) {
            work->nextSequence = BATTLE_PARTY_LIST_STATE_START_EXIT;
        } else {
            work->nextSequence = BATTLE_PARTY_LIST_STATE_HM_MESSAGE;
        }
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case BATTLE_PARTY_LIST_CONFIRM_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->page7Position = BATTLE_PARTY_LIST_CONFIRM_CURSOR_CONFIRM;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_FORGET;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->page7Position = BATTLE_PARTY_LIST_CONFIRM_CURSOR_CONFIRM;
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_FORGET;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_CONFIRM_PAGE;
}

static int BattlePartyListMain_StateHMMessage(BattlePartyListWork *work) {
    BattlePartyListBmp_PrintMessage(work);
    work->messageWindowOpen = TRUE;
    work->nextSequence = BATTLE_PARTY_LIST_STATE_CONFIRM_PAGE;
    return BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE;
}

static int BattlePartyListMain_StatePPRestorePage(BattlePartyListWork *work) {
    u32 ret;
    u8 slot;

    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    ret = CursorMove_Update(work->cursorMove);
    switch (ret) {
    case BATTLE_PARTY_LIST_MOVE_CURSOR_0:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_1:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_2:
    case BATTLE_PARTY_LIST_MOVE_CURSOR_3:
        slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
        if (work->pokemon[slot].moves[ret].move == 0) {
            break;
        }
        work->param->slot = ret;
        work->param->chosen[0] = slot;
        BattlePartyListMain_PlaySE(work, SEQ_SE_DECIDE2);
        BattlePartyListAnim_StartButtonAnim(work, ret + BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_0);
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    case BATTLE_PARTY_LIST_MOVE_CURSOR_BACK:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_PARTY;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
        BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_PARTY;
        return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_PARTY_LIST_STATE_PP_RESTORE_PAGE;
}

static int BattlePartyListMain_StateToPartyPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_PARTY) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_PARTY;
    }
    return BATTLE_PARTY_LIST_STATE_PARTY_PAGE;
}

static int BattlePartyListMain_StateToSelectedPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_SELECTED) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_SELECTED;
    }
    return BATTLE_PARTY_LIST_STATE_SELECTED_PAGE;
}

static int BattlePartyListMain_StateToSummaryPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_SUMMARY) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_SUMMARY;
    }
    return BATTLE_PARTY_LIST_STATE_SUMMARY_PAGE;
}

static int BattlePartyListMain_StateToMovesPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_MOVES) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_MOVES;
    }
    return BATTLE_PARTY_LIST_STATE_MOVES_PAGE;
}

static int BattlePartyListMain_StateToMoveInfoPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_MOVE_INFO) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_MOVE_INFO;
    }
    if (work->param->mode == BATTLE_PARTY_LIST_MODE_MOVE_INFO) {
        return BATTLE_PARTY_LIST_STATE_MOVE_INFO_ONLY;
    }
    return BATTLE_PARTY_LIST_STATE_MOVE_INFO_PAGE;
}

static int BattlePartyListMain_StateToForgetMovePage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_FORGET_MOVE) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_FORGET;
    }
    return BATTLE_PARTY_LIST_STATE_FORGET_PAGE;
}

static int BattlePartyListMain_StateToConfirmForgetPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_CONFIRM;
    }
    return BATTLE_PARTY_LIST_STATE_CONFIRM_PAGE;
}

static int BattlePartyListMain_StateToPPRestorePage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_PP_RESTORE) == FALSE) {
        return BATTLE_PARTY_LIST_STATE_TO_PP_RESTORE;
    }
    return BATTLE_PARTY_LIST_STATE_PP_RESTORE_PAGE;
}

static int BattlePartyListMain_StateRedrawPage(BattlePartyListWork *work) {
    BattlePartyListObj_SetPage(work, work->page);
    BattlePartyListBmp_DrawPage(work, work->page);
    BattlePartyListAnim_PutPageButtons(work, work->page);
    BattlePartyListMain_DrawExpBar(work, work->page);
    if (work->page == BATTLE_PARTY_LIST_PAGE_SUMMARY) {
        return BATTLE_PARTY_LIST_STATE_SUMMARY_PAGE;
    }
    return BATTLE_PARTY_LIST_STATE_MOVES_PAGE;
}

static int BattlePartyListMain_StateOpenSwitchMessage(BattlePartyListWork *work) {
    BattlePartyListBmp_OpenMessage(work);
    work->nextSequence = BATTLE_PARTY_LIST_STATE_CLOSE_MESSAGE;
    return BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE;
}

static int BattlePartyListMain_StateCloseMessage(BattlePartyListWork *work) {
    BmpWindow_ClearFrame(work->messageWins[1].window, 0);
    return BATTLE_PARTY_LIST_STATE_SELECTED_PAGE;
}

static int BattlePartyListMain_StatePrintMessage(BattlePartyListWork *work) {
    switch (PrintStream_GetState(work->printStream)) {
    case PRINT_STREAM_RUNNING:
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            PrintStream_SkipWait(work->printStream, 0);
        }
        work->streamAdvanced = FALSE;
        break;
    case PRINT_STREAM_PAUSED:
        if (work->streamAdvanced == FALSE &&
            (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)))) {
            BattlePartyListMain_PlayMessageSE(work, SEQ_SE_MESSAGE);
            PrintStream_Continue(work->printStream);
            work->streamAdvanced = TRUE;
        }
        break;
    case PRINT_STREAM_DONE:
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
        work->streamAdvanced = FALSE;
        return BATTLE_PARTY_LIST_STATE_WAIT_MESSAGE_KEY;
    }
    return BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE;
}

static int BattlePartyListMain_StateWaitMessageKey(BattlePartyListWork *work) {
    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() == TRUE) {
        if (work->messageWindowOpen == TRUE) {
            BmpWindow_ClearFrame(work->messageWins[1].window, 0);
            work->messageWindowOpen = FALSE;
        }
        return work->nextSequence;
    }
    return BATTLE_PARTY_LIST_STATE_WAIT_MESSAGE_KEY;
}

static int BattlePartyListMain_StateWaitButtonAnim(BattlePartyListWork *work) {
    if (work->animActive == FALSE) {
        return work->nextSequence;
    }
    return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
}

static int BattlePartyListMain_StateStartExit(BattlePartyListWork *work) {
    if (BattlePartyListMain_IsMulti(work) == TRUE && work->param->partyIndex != BATTLE_PARTY_LIST_PARTY_CANCEL) {
        work->param->partyIndex /= 2;
    }
    PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 0, 0, 16, 0, work->param->tcbManager);
    return BATTLE_PARTY_LIST_STATE_WAIT_FADE_OUT;
}

static int BattlePartyListMain_StateWaitFadeOut(BattlePartyListWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        return BATTLE_PARTY_LIST_STATE_EXIT;
    }
    return BATTLE_PARTY_LIST_STATE_WAIT_FADE_OUT;
}

static BOOL BattlePartyListMain_Exit(TCB *tcb, BattlePartyListWork *work) {
    if (work->initialized == TRUE) {
        if (PrintQueue_IsEmpty(work->printQueue) == FALSE) {
            if (work->param->abort == 1) {
                PrintQueue_Clear(work->printQueue);
            } else {
                return FALSE;
            }
        }
        if (GFL_WipeIsFinished() == FALSE) {
            if (work->param->abort == 1) {
                GFL_WipeForceEnd();
            } else {
                return FALSE;
            }
        }
        if (work->printStream != NULL) {
            PrintStream_Delete(work->printStream);
        }
        if (work->plateFrames != NULL) {
            BGWindowFrame_Delete(work->plateFrames);
        }
        BattlePartyListMain_ExitText(work);
        BattlePartyListObj_Exit(work);
        BattlePartyListBmp_Exit(work);
        BattlePartyListMain_ExitBG();
        GFL_TCBExManagerFree(work->tcbExManager);
        BattlePartyListCursor_Delete(work);
        BattleAppCursor_Delete(work->cursor);
        if (work->cursorVisible == TRUE) {
            *work->param->usingKeys = TRUE;
        } else {
            *work->param->usingKeys = FALSE;
        }
    }
    work->param->done = TRUE;
    GFL_TCBRemove(tcb);
    GFL_HeapFree(work);
    return TRUE;
}

static void BattlePartyListMain_InitBG(BattlePartyListWork *work) {
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

        GFL_BGSystemSetLCDConfigForEngine(&lcdConfig, BGSYS_ENGINE_SUB);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_23,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_23,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
    }
    GFL_BGSystemClearCharCore(5, BGSYS_TILE_SIZE_16, 0, work->param->heapId);
    GFL_BGSystemClearCharCore(4, BGSYS_TILE_SIZE_16, 0, work->param->heapId);
    GFL_BGSystemQueueScriptLoad(5);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
}

static void BattlePartyListMain_ExitBG(void) {
    GFL_BGSystemSetBGEnabledB(
        GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
}

static void BattlePartyListMain_LoadGraphics(BattlePartyListWork *work) {
    ArcTool *arc;
    NNSG2dScreenData *scrn;
    void *buf;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_B_PLIST, HEAPID_TAIL(work->param->heapId));
    GFL_BGSystemLoadArcNCGRStatic(arc, 18, 7, 0, 0, TRUE, work->param->heapId);
    buf = GFL_G2DIOReadNSCRArc(arc, 16, TRUE, &scrn, work->param->heapId);
    BattlePartyListAnim_CutButtonScrn(work, scrn->rawData);
    GFL_HeapFree(buf);
    buf = GFL_G2DIOReadNSCRArc(arc, 17, TRUE, &scrn, work->param->heapId);
    BattlePartyListAnim_CutPageScrn(work, scrn->rawData);
    GFL_HeapFree(buf);
#ifdef BLACK2
    PaletteFade_LoadNCLR(work->paletteFade, 99, 20, work->param->heapId, PALFADE_BUFFER_SUB_BG, 0x1e0, 0);
#else
    PaletteFade_LoadNCLR(work->paletteFade, 99, 19, work->param->heapId, PALFADE_BUFFER_SUB_BG, 0x1e0, 0);
#endif
    GFL_ArcToolFree(arc);
    MI_CpuCopy8(PaletteFade_GetUnfadedBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG) + 0xc0, work->savedPalette,
                sizeof(work->savedPalette));
    LoadSystemMessageBox(4, 1, 14, 0, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_BG, 0xe0, 0x20);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_FONT, 5, work->param->heapId, PALFADE_BUFFER_SUB_BG, 0x20, 0xd0);
}

static void BattlePartyListMain_InitText(BattlePartyListWork *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_PARTY_LIST, work->param->heapId);
    work->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, work->param->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->param->heapId);
    work->printQueue = PrintQueue_Create(0x800, work->param->heapId);
    work->stringBuf = GFL_StringBufCreate(0x200, work->param->heapId);
}

static void BattlePartyListMain_ExitText(BattlePartyListWork *work) {
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->smallFont);
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Free(work->printQueue);
    GFL_StringBufFree(work->stringBuf);
}

static void BattlePartyListMain_SetPokemon(BattlePartyListWork *work, PartyPkm *pkm, BattlePartyListPokemon *row) {
    BattlePartyListMove *move;
    u32 i;

    row->pkm = pkm;
    if (pkm == NULL) {
        row->species = 0;
        return;
    }
    row->species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    if (row->species == 0) {
        return;
    }
    row->attack = PokemonParty_GetParam(row->pkm, PKM_PARAM_ATTACK, NULL);
    row->defense = PokemonParty_GetParam(row->pkm, PKM_PARAM_DEFENSE, NULL);
    row->speed = PokemonParty_GetParam(row->pkm, PKM_PARAM_SPEED, NULL);
    row->specialAttack = PokemonParty_GetParam(row->pkm, PKM_PARAM_SP_ATTACK, NULL);
    row->specialDefense = PokemonParty_GetParam(row->pkm, PKM_PARAM_SP_DEFENSE, NULL);
    row->hp = PokemonParty_GetParam(row->pkm, PKM_PARAM_HP, NULL);
    row->maxHp = PokemonParty_GetParam(row->pkm, PKM_PARAM_MAX_HP, NULL);
    row->type1 = PokemonParty_GetParam(row->pkm, PKM_PARAM_TYPE1, NULL);
    row->type2 = PokemonParty_GetParam(row->pkm, PKM_PARAM_TYPE2, NULL);
    row->level = PokemonParty_GetParam(row->pkm, PKM_PARAM_LEVEL, NULL);
    if (PokemonParty_GetParam(row->pkm, PKM_PARAM_SHOW_SEX, NULL) == TRUE) {
        row->hideSex = FALSE;
    } else {
        row->hideSex = TRUE;
    }
    row->sex = PokemonParty_GetSex(row->pkm);
    row->status = (u8)AppMenuCommon_GetStatusIcon(row->pkm);
    row->isEgg = (u8)PokemonParty_GetParam(row->pkm, PKM_PARAM_IS_EGG, NULL);
    row->ability = PokemonParty_GetParam(row->pkm, PKM_PARAM_ABILITY, NULL);
    row->item = PokemonParty_GetParam(row->pkm, PKM_PARAM_ITEM, NULL);
    row->form = PokemonParty_GetParam(row->pkm, PKM_PARAM_FORM, NULL);
    row->exp = PokemonParty_GetParam(row->pkm, PKM_PARAM_EXP, NULL);
    row->levelExp = getExpForPkm_Wrapper(row->pkm);
    if (row->level == 100) {
        row->nextLevelExp = row->levelExp;
    } else {
        row->nextLevelExp = PML_UtilGetPkmLvExp(row->species, row->form, row->level + 1);
    }
    for (i = 0; i < 4; i++) {
        move = &row->moves[i];
        move->move = PokemonParty_GetParam(row->pkm, PKM_PARAM_MOVE1 + i, NULL);
        if (move->move == 0) {
            continue;
        }
        move->pp = PokemonParty_GetParam(row->pkm, PKM_PARAM_MOVE1_PP + i, NULL);
        move->maxPp = PokemonParty_GetParam(row->pkm, PKM_PARAM_MOVE1_PP_UP + i, NULL);
        move->maxPp = PML_MoveGetMaxPP(move->move, move->maxPp);
        move->type = PML_MoveGetParam(move->move, MOVE_PARAM_TYPE);
        move->category = PML_MoveGetParam(move->move, MOVE_PARAM_CATEGORY);
        if (PML_MoveIsAlwaysHit(move->move) == TRUE) {
            move->accuracy = 0;
        } else {
            move->accuracy = PML_MoveGetParam(move->move, MOVE_PARAM_ACCURACY);
        }
        move->power = PML_MoveGetParam(move->move, MOVE_PARAM_POWER);
    }
}

static void BattlePartyListMain_InitPokemon(BattlePartyListWork *work) {
    u32 i;

    if (work->param->isMulti == FALSE) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (i < PokemonParty_GetPkmCount(work->param->party)) {
                BattlePartyListMain_SetPokemon(work, PokemonParty_GetPkm(work->param->party, i), &work->pokemon[i]);
            } else {
                BattlePartyListMain_SetPokemon(work, NULL, &work->pokemon[i]);
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (i < PokemonParty_GetPkmCount(work->param->party)) {
                BattlePartyListMain_SetPokemon(work, PokemonParty_GetPkm(work->param->party, i), &work->pokemon[i]);
            } else {
                BattlePartyListMain_SetPokemon(work, NULL, &work->pokemon[i]);
            }
            if (i < PokemonParty_GetPkmCount(work->param->allyParty)) {
                BattlePartyListMain_SetPokemon(work, PokemonParty_GetPkm(work->param->allyParty, i),
                                               &work->pokemon[i + 3]);
            } else {
                BattlePartyListMain_SetPokemon(work, NULL, &work->pokemon[i + 3]);
            }
        }
    }
}

static BOOL BattlePartyListMain_UpdatePartyCursor(BattlePartyListWork *work) {
    u32 ret = CursorMove_Update(work->cursorMove);

    switch (ret) {
    case BATTLE_PARTY_LIST_PARTY_CURSOR_0:
    case BATTLE_PARTY_LIST_PARTY_CURSOR_1:
    case BATTLE_PARTY_LIST_PARTY_CURSOR_2:
    case BATTLE_PARTY_LIST_PARTY_CURSOR_3:
    case BATTLE_PARTY_LIST_PARTY_CURSOR_4:
    case BATTLE_PARTY_LIST_PARTY_CURSOR_5:
        if (BattlePartyListMain_CheckPosition(work, ret) == BATTLE_PARTY_LIST_POSITION_EMPTY) {
            break;
        }
        work->param->partyIndex = ret;
        return TRUE;
    case BATTLE_PARTY_LIST_PARTY_CURSOR_BACK:
        work->param->partyIndex = BATTLE_PARTY_LIST_PARTY_CANCEL;
        return TRUE;
    case CURSOR_MOVE_CANCEL:
        work->param->partyIndex = BATTLE_PARTY_LIST_PARTY_CANCEL;
        return TRUE;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattlePartyListMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return FALSE;
}

int BattlePartyListMain_CheckPosition(BattlePartyListWork *work, int pos) {
    if (work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)].species == 0) {
        return BATTLE_PARTY_LIST_POSITION_EMPTY;
    }
    if (BattlePartyListMain_IsInBattle(work, pos) == TRUE) {
        return BATTLE_PARTY_LIST_POSITION_IN_BATTLE;
    }
    return BATTLE_PARTY_LIST_POSITION_RESERVE;
}

static u8 BattlePartyListMain_GetNextPosition(BattlePartyListWork *work, int pos, int dir) {
    int start = pos;
    u8 next;

    if (BattlePartyListMain_IsMulti(work) == TRUE) {
        u8 order[6] = { 0, 2, 4, 1, 3, 5 };

        for (pos = 0; pos < 6; pos++) {
            if (start == order[pos]) {
                break;
            }
        }
        while (TRUE) {
            pos += dir;
            if (pos < 0) {
                pos = 5;
            } else if (pos >= 6) {
                pos = 0;
            }
            next = order[pos];
            if (start == next) {
                break;
            }
            if (BattlePartyListMain_CheckPosition(work, next) != BATTLE_PARTY_LIST_POSITION_EMPTY &&
                !work->pokemon[BattlePartyListMain_GetPartySlot(work, next)].isEgg) {
                return next;
            }
        }
    } else {
        while (TRUE) {
            pos += dir;
            if (pos < 0) {
                pos = 5;
            } else if (pos >= 6) {
                pos = 0;
            }
            if (start == pos) {
                break;
            }
            if (BattlePartyListMain_CheckPosition(work, pos) != BATTLE_PARTY_LIST_POSITION_EMPTY &&
                !work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)].isEgg) {
                return pos;
            }
        }
    }
    return BATTLE_PARTY_LIST_NONE;
}

static void BattlePartyListMain_DrawExpBar(BattlePartyListWork *work, u8 page) {
    BattlePartyListPokemon *row;
    u32 exp;
    u32 levelSpan;
    u8 fill;
    u16 tile;
    u8 i;

    if (page != BATTLE_PARTY_LIST_PAGE_SUMMARY) {
        return;
    }
    row = &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)];
    if (row->level < 100) {
        levelSpan = row->nextLevelExp - row->levelExp;
        exp = row->exp - row->levelExp;
    } else {
        levelSpan = 0;
        exp = 0;
    }
    fill = HPGauge_GetFill(exp, levelSpan, 64);
    for (i = 0; i < 8; i++) {
        if (fill >= 8) {
            tile = 0x1e;
        } else {
            tile = fill + 0x16;
        }
        GFL_BGSystemFillScriptArea(7, tile, i + 10, 8, 1, 1, 16);
        if (fill < 8) {
            fill = 0;
        } else {
            fill -= 8;
        }
    }
    GFL_BGSystemQueueScriptLoad(7);
}

enum {
    STEP_PAGE_DRAW,
    STEP_PAGE_SHOW,
};

static BOOL BattlePartyListMain_ChangePage(BattlePartyListWork *work, u8 page) {
    switch (work->pageChangeSequence) {
    case STEP_PAGE_DRAW:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            BattlePartyListBmp_FreePageWindows(work);
            BattlePartyListBmp_CreatePageWindows(work, page);
            BattlePartyListBmp_DrawPage(work, page);
            work->pageChangeSequence++;
        }
        break;
    case STEP_PAGE_SHOW:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            BattlePartyListMain_LoadPageScrn(work, page);
            GFL_BGSystemFillScriptAsync(4, 0);
            GFL_BGSystemFillScriptAsync(5, 0);
            BattlePartyListBmp_TransferPage(work);
            BattlePartyListMain_DrawExpBar(work, page);
            BattlePartyListObj_SetPage(work, page);
            BattlePartyListMain_InitPageCursor(work, page);
            BattlePartyListAnim_PutPageButtons(work, page);
            BattlePartyListAnim_RestorePalette(work, page);
            work->page = page;
            work->pageChangeSequence = STEP_PAGE_DRAW;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void BattlePartyListMain_LoadPageScrn(BattlePartyListWork *work, u8 page) {
    NNSG2dScreenData *scrn;
    void *buf;
    u32 i;

    for (i = 0; i < 2; i++) {
        buf = GFL_G2DIOReadNSCR(ARCID_B_PLIST, sBattlePartyListPageScreenFiles[page][i], TRUE, &scrn,
                                work->param->heapId);
        GFL_BGSystemLoadScriptAreaAll(i + 6, scrn->rawData, 0, 0, 32, 24);
        GFL_BGSystemQueueScriptLoad(i + 6);
        GFL_HeapFree(buf);
    }
}

int BattlePartyListMain_GetSwitchError(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *row = &work->pokemon[slot];

    if (BattlePartyListMain_IsPartnerSlot(work, slot) == TRUE) {
        return BATTLE_PARTY_LIST_SWITCH_PARTNER;
    }
    if (row->hp == 0) {
        return BATTLE_PARTY_LIST_SWITCH_FAINTED;
    }
    if (BattlePartyListMain_IsInBattle(work, work->param->partyIndex) == TRUE) {
        return BATTLE_PARTY_LIST_SWITCH_IN_BATTLE;
    }
    if (BattlePartyListMain_IsEgg(work) == TRUE) {
        return BATTLE_PARTY_LIST_SWITCH_EGG;
    }
    if (BattlePartyListMain_IsChosen(work, work->param->partyIndex) == TRUE) {
        return BATTLE_PARTY_LIST_SWITCH_CHOSEN;
    }
    if (work->param->move != 0) {
        return BATTLE_PARTY_LIST_SWITCH_TRAPPED;
    }
    return BATTLE_PARTY_LIST_SWITCH_OK;
}

static BOOL BattlePartyListMain_CanSwitch(BattlePartyListWork *work) {
    StringBuf *str;
    BattlePartyListPokemon *row = &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)];

    switch (BattlePartyListMain_GetSwitchError(work)) {
    case BATTLE_PARTY_LIST_SWITCH_PARTNER:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_CannotDecidePartner);
        break;
    case BATTLE_PARTY_LIST_SWITCH_FAINTED:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_HasNoEnergyLeft);
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        break;
    case BATTLE_PARTY_LIST_SWITCH_IN_BATTLE:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_AlreadyBattle);
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        break;
    case BATTLE_PARTY_LIST_SWITCH_CHOSEN:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_HasAlreadyBeenSelected);
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        break;
    case BATTLE_PARTY_LIST_SWITCH_EGG:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_EggCantBattle);
        break;
    case BATTLE_PARTY_LIST_SWITCH_TRAPPED:
        row = &work->pokemon[work->param->switchOutPosition];
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_CantSwitchedOut);
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        break;
    case BATTLE_PARTY_LIST_SWITCH_OK:
        return TRUE;
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    GFL_StringBufFree(str);
    return FALSE;
}

static u8 BattlePartyListMain_IsEgg(BattlePartyListWork *work) {
    return work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].isEgg ? TRUE : FALSE;
}

static BOOL BattlePartyListMain_IsMulti(BattlePartyListWork *work) {
    return work->param->isMulti;
}

BOOL BattlePartyListMain_IsPartnerSlot(BattlePartyListWork *work, u32 idx) {
    if (BattlePartyListMain_IsMulti(work) == TRUE && idx >= 3) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattlePartyListMain_IsHMMove(BattlePartyListWork *work) {
    BattlePartyListParam *param = work->param;

    if (param->slot == BATTLE_PARTY_LIST_MOVE_SLOT_NONE) {
        return FALSE;
    }
    return isPkmMoveHmMove(param->gameData, work->pokemon[param->partyIndex].moves[param->slot].move, param->heapId);
}

static BOOL BattlePartyListMain_IsInBattle(BattlePartyListWork *work, int pos) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, pos);

    if (BattlePartyListMain_IsMulti(work) == TRUE) {
        if (slot == 0 || slot == 3) {
            return TRUE;
        }
        return FALSE;
    }
    if (slot < work->param->battlePositionCount) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattlePartyListMain_IsBattlePosition(BattlePartyListWork *work, u8 pos) {
    if (pos < work->param->battlePositionCount) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattlePartyListMain_IsChosen(BattlePartyListWork *work, u8 pos) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, pos);
    BattlePartyListParam *param = work->param;

    if (param->battlePositionCount != 1) {
        if (slot == param->alreadyChosen[0] || slot == param->alreadyChosen[1]) {
            return TRUE;
        }
        return BattlePartyListMain_IsSlotChosen(work, slot);
    }
    return FALSE;
}

static void BattlePartyListMain_InitPageCursor(BattlePartyListWork *work, u8 page) {
    u8 pos;

    switch (page) {
    case BATTLE_PARTY_LIST_PAGE_PARTY:
    case BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION:
        work->page1Position = BATTLE_PARTY_LIST_SELECTED_CURSOR_SWITCH;
        work->param->slot = 0;
        pos = work->param->partyIndex;
        break;
    case BATTLE_PARTY_LIST_PAGE_SELECTED:
        work->param->slot = 0;
        pos = work->page1Position;
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVES:
    case BATTLE_PARTY_LIST_PAGE_MOVE_INFO:
        pos = work->param->slot;
        break;
    case BATTLE_PARTY_LIST_PAGE_FORGET_MOVE:
        pos = work->page6Position;
        break;
    case BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET:
        pos = work->page7Position;
        break;
    case BATTLE_PARTY_LIST_PAGE_SUMMARY:
    case BATTLE_PARTY_LIST_PAGE_PP_RESTORE:
        pos = 0;
        break;
    }
    BattlePartyListCursor_ChangePage(work, page, pos);
}

static void BattlePartyListMain_InitOrder(BattlePartyListWork *work) {
    u32 i;

    if (work->param->isMulti == TRUE) {
        for (i = 0; i < PARTY_SIZE; i++) {
            work->partyOrder[i] = sBattlePartyListMultiBattlePartyOrder[work->param->multiTrainerIndex][i];
        }
    } else {
        for (i = 0; i < PARTY_SIZE; i++) {
            work->partyOrder[i] = i;
        }
    }
    for (i = 0; i < 3; i++) {
        work->param->chosen[i] = BATTLE_PARTY_LIST_NONE;
    }
    for (i = 0; i < 2; i++) {
        work->swaps[i][0] = BATTLE_PARTY_LIST_NONE;
        work->swaps[i][1] = BATTLE_PARTY_LIST_NONE;
    }
}

static void BattlePartyListMain_SwapOrder(BattlePartyListWork *work, u8 position1, u8 pos2) {
    u8 tmp = work->partyOrder[position1];

    work->partyOrder[position1] = work->partyOrder[pos2];
    work->partyOrder[pos2] = tmp;
}

static BOOL BattlePartyListMain_IsSlotChosen(BattlePartyListWork *work, u8 slot) {
    u32 i;

    for (i = 0; i < 3; i++) {
        if (slot == work->param->chosen[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

u8 BattlePartyListMain_GetPartySlot(BattlePartyListWork *work, int pos) {
    return work->partyOrder[pos];
}

static void BattlePartyListMain_SetChosenSlot(BattlePartyListWork *work, u8 idx, u8 pos) {
    work->param->chosen[idx] = BattlePartyListMain_GetPartySlot(work, pos);
}

static void BattlePartyListMain_PushSwap(BattlePartyListWork *work, u8 position1, u8 pos2) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->swaps[i][0] == BATTLE_PARTY_LIST_NONE) {
            work->swaps[i][0] = position1;
            work->swaps[i][1] = pos2;
            return;
        }
    }
}

BOOL BattlePartyListMain_PopSwap(BattlePartyListWork *work, u8 *position1, u8 *pos2, BOOL clear) {
    int i;

    for (i = 1; i >= 0; i--) {
        if (work->swaps[i][0] != BATTLE_PARTY_LIST_NONE) {
            *position1 = work->swaps[i][0];
            *pos2 = work->swaps[i][1];
            if (clear == TRUE) {
                work->swaps[i][0] = BATTLE_PARTY_LIST_NONE;
                work->swaps[i][1] = BATTLE_PARTY_LIST_NONE;
            }
            return TRUE;
        }
    }
    return FALSE;
}

static int BattlePartyListMain_StateToSwitchPositionPage(BattlePartyListWork *work) {
    if (BattlePartyListMain_ChangePage(work, BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION) == FALSE) {
        work->swapPosition = work->param->partyIndex;
        return BATTLE_PARTY_LIST_STATE_TO_POSITION;
    }
    return BATTLE_PARTY_LIST_STATE_POSITION_PAGE;
}

static BOOL BattlePartyListMain_CanPlace(BattlePartyListWork *work) {
    StringBuf *str;
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *row = &work->pokemon[slot];

    if (BattlePartyListMain_IsPartnerSlot(work, slot) == TRUE) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_CannotDecidePartner);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
        GFL_StringBufFree(str);
        return FALSE;
    }
    if (BattlePartyListMain_IsBattlePosition(work, work->param->partyIndex) == FALSE) {
        if (BattlePartyListMain_IsBattlePosition(work, slot) == TRUE) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_AlreadySwitchedOut);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_CantSwitchedOut_2);
        }
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
        GFL_StringBufFree(str);
        return FALSE;
    }
    if (BattlePartyListMain_IsChosen(work, work->param->partyIndex) == TRUE) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_AlreadyBattle);
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
        GFL_StringBufFree(str);
        return FALSE;
    }
    if (row->hp != 0) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, BattlePartyList_Text_AlreadyBattle);
        loadPokemonNicknameToStringBuffer(work->wordSet, 0, row->pkm);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
        GFL_StringBufFree(str);
        return FALSE;
    }
    return TRUE;
}

static int BattlePartyListMain_StatePositionPage(BattlePartyListWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return BATTLE_PARTY_LIST_STATE_POSITION_PAGE;
    }
    if (BattlePartyListMain_CheckQuit(work) == TRUE) {
        return BATTLE_PARTY_LIST_STATE_START_EXIT;
    }
    if (BattlePartyListMain_UpdatePartyCursor(work) == TRUE) {
        if (work->param->partyIndex == BATTLE_PARTY_LIST_PARTY_CANCEL) {
            BattlePartyListMain_PlaySE(work, SEQ_SE_CANCEL2);
            BattlePartyListAnim_StartButtonAnim(work, BATTLE_PARTY_LIST_BUTTON_BACK);
            work->param->partyIndex = work->swapPosition;
            work->nextSequence = BATTLE_PARTY_LIST_STATE_TO_SELECTED;
            return BATTLE_PARTY_LIST_STATE_WAIT_BUTTON_ANIM;
        }
        if (work->param->partyIndex == work->swapPosition) {
            return BATTLE_PARTY_LIST_STATE_TO_SELECTED;
        }
        if (BattlePartyListMain_CanPlace(work) == TRUE) {
            BattlePartyListMain_PushSwap(work, work->param->partyIndex, work->swapPosition);
            BattlePartyListMain_SetChosenSlot(work, work->param->partyIndex, work->swapPosition);
            work->swapAnimPosition[0] = work->param->partyIndex;
            work->swapAnimPosition[1] = work->swapPosition;
            work->animSequence = 0;
            return BATTLE_PARTY_LIST_STATE_SWAP_ANIM;
        }
        BattlePartyListBmp_OpenMessage(work);
        work->nextSequence = BATTLE_PARTY_LIST_STATE_CLOSE_SWAP_MESSAGE;
        return BATTLE_PARTY_LIST_STATE_PRINT_MESSAGE;
    }
    return BATTLE_PARTY_LIST_STATE_POSITION_PAGE;
}

static int BattlePartyListMain_StateCloseSwapMessage(BattlePartyListWork *work) {
    BmpWindow_ClearFrame(work->messageWins[1].window, 0);
    BattlePartyListBmp_PrintChooseSwitchPositionPrompt(work);
    BattlePartyListBmp_DrawInfoFrame(work);
    return BATTLE_PARTY_LIST_STATE_POSITION_PAGE;
}

static void BattlePartyListMain_GetPlatePosition(u8 *x, u8 *y, u8 pos) {
    *x = (pos & 1) * 16;
    *y = (pos & 1) + pos / 2 * 6;
}

static void BattlePartyListMain_CopyPlateScrn(u16 *buf, u8 bg, u8 pos) {
    u16 *scrn = GFL_BGSystemIsScriptHeapExists(bg);
    u8 x;
    u8 y;
    u8 i;

    BattlePartyListMain_GetPlatePosition(&x, &y, pos);
    for (i = 0; i < 6; i++) {
        MIi_CpuCopy16(&scrn[(y + i) * 32 + x], &buf[i * 16], 16 * sizeof(u16));
    }
}

static void BattlePartyListMain_MovePlateIcons(BattlePartyListWork *work, u8 pos, BOOL back) {
    s16 dx;

    if (pos & 1) {
        if (back == FALSE) {
            dx = 8;
        } else {
            dx = -8;
        }
    } else {
        if (back == FALSE) {
            dx = -8;
        } else {
            dx = 8;
        }
    }
    BattlePartyListObj_MovePlate(work, pos, dx);
}

enum {
    STEP_SWAP_CREATE,
    STEP_SWAP_START_MOVE,
    STEP_SWAP_WAIT_MOVE,
    STEP_SWAP_START_RETURN,
    STEP_SWAP_WAIT_RETURN,
    STEP_SWAP_DELETE,
};

static BOOL BattlePartyListMain_SwapPlatesAnim(BattlePartyListWork *work) {
    u16 *buf;
    u8 x;
    u8 y;
    s8 x1;
    s8 y1;
    s8 x2;
    s8 y2;
    s8 x3;
    s8 y3;
    s8 x4;
    s8 y4;

    switch (work->animSequence) {
    case STEP_SWAP_CREATE:
        work->plateFrames = BGWindowFrame_Create(BGWINFRAME_TRANSFER_VBLANK, 4, work->param->heapId);
        BGWindowFrame_InitFrame(work->plateFrames, 0, 5, 16, 6);
        BGWindowFrame_InitFrame(work->plateFrames, 1, 6, 16, 6);
        BGWindowFrame_InitFrame(work->plateFrames, 2, 5, 16, 6);
        BGWindowFrame_InitFrame(work->plateFrames, 3, 6, 16, 6);
        buf = GFL_HeapAllocate(HEAPID_TAIL(work->param->heapId), 16 * 6 * sizeof(u16), FALSE, "b_plist_main.c", 2971);
        BattlePartyListMain_CopyPlateScrn(buf, 5, work->swapAnimPosition[0]);
        BGWindowFrame_SetScreen(work->plateFrames, 0, buf);
        BattlePartyListMain_CopyPlateScrn(buf, 6, work->swapAnimPosition[0]);
        BGWindowFrame_SetScreen(work->plateFrames, 1, buf);
        BattlePartyListMain_CopyPlateScrn(buf, 5, work->swapAnimPosition[1]);
        BGWindowFrame_SetScreen(work->plateFrames, 2, buf);
        BattlePartyListMain_CopyPlateScrn(buf, 6, work->swapAnimPosition[1]);
        BGWindowFrame_SetScreen(work->plateFrames, 3, buf);
        GFL_HeapFree(buf);
        BattlePartyListMain_GetPlatePosition(&x, &y, work->swapAnimPosition[0]);
        BGWindowFrame_Put(work->plateFrames, 0, x, y);
        BGWindowFrame_Put(work->plateFrames, 1, x, y);
        BattlePartyListMain_GetPlatePosition(&x, &y, work->swapAnimPosition[1]);
        BGWindowFrame_Put(work->plateFrames, 2, x, y);
        BGWindowFrame_Put(work->plateFrames, 3, x, y);
        BGWindowFrame_UpdateMoves(work->plateFrames);
        work->animSequence++;
        break;
    case STEP_SWAP_START_MOVE:
        if (work->swapAnimPosition[0] & 1) {
            BGWindowFrame_StartMove(work->plateFrames, 0, 1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 1, 1, 0, 16);
        } else {
            BGWindowFrame_StartMove(work->plateFrames, 0, -1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 1, -1, 0, 16);
        }
        if (work->swapAnimPosition[1] & 1) {
            BGWindowFrame_StartMove(work->plateFrames, 2, 1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 3, 1, 0, 16);
        } else {
            BGWindowFrame_StartMove(work->plateFrames, 2, -1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 3, -1, 0, 16);
        }
        work->animSequence++;
        break;
    case STEP_SWAP_WAIT_MOVE:
        BGWindowFrame_UpdateMoves(work->plateFrames);
        BattlePartyListMain_MovePlateIcons(work, work->swapAnimPosition[0], FALSE);
        BattlePartyListMain_MovePlateIcons(work, work->swapAnimPosition[1], FALSE);
        BGWindowFrame_GetPosition(work->plateFrames, 0, &x1, &y1);
        BGWindowFrame_GetPosition(work->plateFrames, 2, &x2, &y2);
        if (BGWindowFrame_IsMoving(work->plateFrames, 0)) {
            break;
        }
        BattlePartyListMain_SwapOrder(work, work->swapAnimPosition[0], work->swapAnimPosition[1]);
        BGWindowFrame_Put(work->plateFrames, 0, x2, y2);
        BGWindowFrame_Put(work->plateFrames, 1, x2, y2);
        BGWindowFrame_Put(work->plateFrames, 2, x1, y1);
        BGWindowFrame_Put(work->plateFrames, 3, x1, y1);
        BattlePartyListObj_SwapPlates(work, work->swapAnimPosition[0], work->swapAnimPosition[1]);
        work->animSequence++;
        break;
    case STEP_SWAP_START_RETURN:
        BGWindowFrame_UpdateMoves(work->plateFrames);
        if (work->swapAnimPosition[1] & 1) {
            BGWindowFrame_StartMove(work->plateFrames, 0, -1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 1, -1, 0, 16);
        } else {
            BGWindowFrame_StartMove(work->plateFrames, 0, 1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 1, 1, 0, 16);
        }
        if (work->swapAnimPosition[0] & 1) {
            BGWindowFrame_StartMove(work->plateFrames, 2, -1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 3, -1, 0, 16);
        } else {
            BGWindowFrame_StartMove(work->plateFrames, 2, 1, 0, 16);
            BGWindowFrame_StartMove(work->plateFrames, 3, 1, 0, 16);
        }
        work->animSequence++;
        break;
    case STEP_SWAP_WAIT_RETURN:
        BGWindowFrame_UpdateMoves(work->plateFrames);
        BattlePartyListMain_MovePlateIcons(work, work->swapAnimPosition[0], TRUE);
        BattlePartyListMain_MovePlateIcons(work, work->swapAnimPosition[1], TRUE);
        BGWindowFrame_GetPosition(work->plateFrames, 0, &x3, &y3);
        BGWindowFrame_GetPosition(work->plateFrames, 2, &x4, &y4);
        if (BGWindowFrame_IsMoving(work->plateFrames, 0)) {
            break;
        }
        work->animSequence++;
        break;
    case STEP_SWAP_DELETE:
        BGWindowFrame_Delete(work->plateFrames);
        work->plateFrames = NULL;
        work->animSequence = STEP_SWAP_CREATE;
        return FALSE;
    }
    return TRUE;
}

static int BattlePartyListMain_StateSwapAnim(BattlePartyListWork *work) {
    if (BattlePartyListMain_SwapPlatesAnim(work) == FALSE) {
        if (BattlePartyListMain_HasReserve(work) == FALSE) {
            return BATTLE_PARTY_LIST_STATE_START_EXIT;
        }
        BattlePartyListAnim_PutReturnButton(work);
        BattlePartyListBmp_PrintChoosePokemonPrompt(work);
        BattlePartyListBmp_DrawInfoFrame(work);
        return BATTLE_PARTY_LIST_STATE_PARTY_PAGE;
    }
    return BATTLE_PARTY_LIST_STATE_SWAP_ANIM;
}

static BOOL BattlePartyListMain_HasTwoFainted(BattlePartyListWork *work) {
    u8 count;
    u8 fainted;
    u8 i;

    if (BattlePartyListMain_IsMulti(work) == TRUE) {
        return FALSE;
    }
    count = work->param->battlePositionCount;
    if (count == 1) {
        return FALSE;
    }
    fainted = 0;
    for (i = 0; i < count; i++) {
        if (work->pokemon[BattlePartyListMain_GetPartySlot(work, i)].hp == 0) {
            fainted++;
            if (fainted == 2) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOL BattlePartyListMain_HasReserve(BattlePartyListWork *work) {
    u8 slot;
    u8 i;

    if (BattlePartyListMain_IsMulti(work) == TRUE) {
        return FALSE;
    }
    i = work->param->battlePositionCount;
    if (i == 1) {
        return FALSE;
    }
    for (; i < 6; i++) {
        slot = BattlePartyListMain_GetPartySlot(work, i);
        if (work->pokemon[slot].species != 0 && !work->pokemon[slot].isEgg && work->pokemon[slot].hp != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static void BattlePartyListMain_ChooseFaintedPosition(BattlePartyListWork *work) {
    u32 i;

    if (BattlePartyListMain_IsMulti(work) == TRUE) {
        work->param->chosen[0] = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
        return;
    }
    for (i = 0; i < 3; i++) {
        if (work->pokemon[BattlePartyListMain_GetPartySlot(work, i)].hp == 0) {
            work->param->chosen[i] = work->param->partyIndex;
            return;
        }
    }
}

static void BattlePartyListMain_ClearChosen(BattlePartyListWork *work) {
    u32 i;

    for (i = 0; i < 3; i++) {
        work->param->chosen[i] = BATTLE_PARTY_LIST_NONE;
    }
}

static BOOL BattlePartyListMain_CheckQuit(BattlePartyListWork *work) {
    if (work->param->quit == 1) {
        BattlePartyListMain_ClearChosen(work);
        return TRUE;
    }
    return FALSE;
}

static void BattlePartyListMain_PlaySE(BattlePartyListWork *work, u32 se) {
    if (work->param->playSound == 1) {
        GFL_SoundSEPlay(se);
    }
}

static void BattlePartyListMain_PlayMessageSE(BattlePartyListWork *work, u32 se) {
    if (work->param->playSound == 1) {
        GFL_SoundSEPlay(se);
    }
}
