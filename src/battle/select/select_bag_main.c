// The ROM names this file b_bag_main.c.
#include "battle/select/select_bag_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_bag_anim.h"
#include "battle/select/select_bag_bmp.h"
#include "battle/select/select_bag_item.h"
#include "battle/select/select_bag_obj.h"
#include "battle/select/select_bag_ui.h"
#include "battle/view/view_finger_cursor.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_item.h"
#include "system/save_data/save_data_bag.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_bag.h"

// The battle bag's entry, task and states (b_bag_main.c, named by the ROM's embedded string): the bag runs one state
// function a frame, each returning the next state, until state 20 frees everything and sets the parameter's done.
// The pages are 0 the pockets, 1 a pocket's items and 2 one item.

static void BattleBagMain_Task(TCB *tcb, void *data);
static int BattleBagMain_StateInit(BattleBagWork *work);
static int BattleBagMain_StateInitLauncher(BattleBagWork *work);
static int BattleBagMain_StateStartWipe(BattleBagWork *work);
static int BattleBagMain_StateWaitWipe(BattleBagWork *work);
static int BattleBagMain_StatePocketPage(BattleBagWork *work);
static int BattleBagMain_StateItemPage(BattleBagWork *work);
static int BattleBagMain_StateStepPage(BattleBagWork *work);
static int BattleBagMain_StateWaitStepPage(BattleBagWork *work);
static int BattleBagMain_StateUsePage(BattleBagWork *work);
static int BattleBagMain_CheckUse(BattleBagWork *work);
static int BattleBagMain_StateToPocketPage(BattleBagWork *work);
static int BattleBagMain_StateToItemPage(BattleBagWork *work);
static int BattleBagMain_StateToUsePage(BattleBagWork *work);
static int BattleBagMain_StateWaitPagePrint(BattleBagWork *work);
static int BattleBagMain_StateCloseMessage(BattleBagWork *work);
static int BattleBagMain_StatePrintMessage(BattleBagWork *work);
static int BattleBagMain_StateWaitMessageKey(BattleBagWork *work);
static int BattleBagMain_StateWaitButtonAnim(BattleBagWork *work);
static int BattleBagMain_StateStartExit(BattleBagWork *work);
static int BattleBagMain_StateWaitFadeOut(BattleBagWork *work);
static BOOL BattleBagMain_Exit(TCB *tcb, BattleBagWork *work);
static int BattleBagMain_StateDemo(BattleBagWork *work);
static void BattleBagMain_InitBG(BattleBagWork *work);
static void BattleBagMain_ExitBG(void);
static void BattleBagMain_LoadGraphics(BattleBagWork *work);
static void BattleBagMain_InitText(BattleBagWork *work);
static void BattleBagMain_ExitText(BattleBagWork *work);
static void BattleBagMain_ScrollPage(BattleBagWork *work, u8 page);
static void BattleBagMain_ChangePage(BattleBagWork *work, u8 page);
static BOOL BattleBagMain_CheckQuit(BattleBagWork *work);
static void BattleBagMain_PlaySE(BattleBagWork *work, u32 se);
static void BattleBagMain_PlayMessageSE(BattleBagWork *work, u32 se);

static int (*const sBattleBagStateFuncs[])(BattleBagWork *work) = {
    BattleBagMain_StateInit,           BattleBagMain_StateInitLauncher,   BattleBagMain_StateStartWipe,
    BattleBagMain_StateWaitWipe,       BattleBagMain_StatePocketPage,     BattleBagMain_StateItemPage,
    BattleBagMain_StateUsePage,        BattleBagMain_StateToPocketPage,   BattleBagMain_StateToItemPage,
    BattleBagMain_StateToUsePage,      BattleBagMain_StateWaitPagePrint,  BattleBagMain_StateStepPage,
    BattleBagMain_StateWaitStepPage,   BattleBagMain_StateCloseMessage,   BattleBagMain_StatePrintMessage,
    BattleBagMain_StateWaitMessageKey, BattleBagMain_StateWaitButtonAnim, BattleBagMain_StateDemo,
    BattleBagMain_StateStartExit,      BattleBagMain_StateWaitFadeOut,
};

void BattleBagMain_Start(BattleBagParam *param) {
    BattleBagWork *work = GFL_HeapAllocate(param->heapId, sizeof(BattleBagWork), TRUE, "b_bag_main.c", 177);
    u32 i;

    GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleBagMain_Task, work, 100);
    work->param = param;
    work->paletteFade = BattleViewEffect_GetPaletteFade();
    work->initialized = FALSE;
    if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        work->page = BATTLE_BAG_PAGE_ITEMS;
        work->seq = BATTLE_BAG_STATE_INIT_LAUNCHER;
        work->pocket = BATTLE_BAG_POCKET_SHOOTER;
    } else if (work->param->mode == BATTLE_BAG_MODE_BALLS) {
        work->page = BATTLE_BAG_PAGE_ITEMS;
        work->seq = BATTLE_BAG_STATE_INIT;
        work->pocket = BATTLE_BAG_POCKET_BALLS;
    } else {
        work->page = BATTLE_BAG_PAGE_POCKETS;
        work->seq = BATTLE_BAG_STATE_INIT;
        work->pocket = BATTLE_BAG_POCKET_HP_PP;
    }
    if (work->param->mode != BATTLE_BAG_MODE_SHOOTER) {
        for (i = 0; i < 4; i++) {
            BagCursor_GetBattlePocketPosition(work->param->bagCursor, i, &work->param->rows[i], &work->param->pages[i]);
        }
        work->lastItem = BagCursor_GetBattleLastItem(work->param->bagCursor);
        work->lastPocket = BagCursor_GetBattleLastPocket(work->param->bagCursor);
        BattleBagItem_CheckLastItem(work);
    } else {
        for (i = 0; i < 4; i++) {
            work->param->rows[i] = 0;
            work->param->pages[i] = 0;
        }
    }
}

static void BattleBagMain_Task(TCB *tcb, void *data) {
    BattleBagWork *work = data;

    if (work->param->abort == 1) {
        work->param->item = ITEM_NONE;
        work->param->cost = 0;
        work->seq = BATTLE_BAG_STATE_EXIT;
    }
    if (work->seq != BATTLE_BAG_STATE_EXIT) {
        work->seq = sBattleBagStateFuncs[work->seq](work);
    }
    if (work->seq == BATTLE_BAG_STATE_EXIT && BattleBagMain_Exit(tcb, work) == TRUE) {
        return;
    }
    GFL_TCBExManagerUpdate(work->tcbExManager);
    BattleBagAnim_MainButtonAnim(work);
    BGWindowFrame_UpdateMoves(work->buttons);
    BattleBagBmp_FlushWindows(work);
}

static int BattleBagMain_StateInit(BattleBagWork *work) {
    G2S_BlendNone();
    GXS_SetMasterBrightness(-16);
    work->tcbExManager = GFL_TCBExManagerCreate(work->param->heapId, work->param->heapId, 1, 4);
    work->cursor = BattleAppCursor_Create(work->param->heapId);
    BattleBagMain_InitBG(work);
    BattleBagMain_LoadGraphics(work);
    BattleBagMain_InitText(work);
    if (work->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagItem_MakeDemoList(work);
    } else {
        BattleBagItem_MakePocketLists(work);
    }
    BattleBagBmp_Init(work);
    BattleBagBmp_DrawPage(work, work->page);
    BattleBagBmp_TransferPage(work);
    BattleBagAnim_CreateButtons(work);
    BattleBagAnim_PutPageButtons(work, work->page);
    BattleBagObj_Init(work);
    BattleBagObj_SetPage(work, work->page);
    if (*work->param->usingKeys == 1) {
        work->cursorVisible = TRUE;
    } else {
        work->cursorVisible = FALSE;
    }
    BattleAppCursor_SetVisible(work->cursor, work->cursorVisible);
    if (work->page == BATTLE_BAG_PAGE_POCKETS) {
        BattleBagUi_CreateCursor(work, work->page, work->lastPocket);
    } else {
        BattleBagUi_CreateCursor(work, work->page, 0);
    }
    GFL_NetSetIconScreen(FALSE, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ, 0xe0, 0x20);
    PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 0, 16, 0, 0, BattleViewEffect_GetTCBManager());
    if (work->param->mode == BATTLE_BAG_MODE_BALLS) {
        BattleBagMain_ScrollPage(work, work->page);
    }
    work->initialized = TRUE;
    return BATTLE_BAG_STATE_START_WIPE;
}

static int BattleBagMain_StateInitLauncher(BattleBagWork *work) {
    G2S_BlendNone();
    GXS_SetMasterBrightness(-16);
    work->tcbExManager = GFL_TCBExManagerCreate(work->param->heapId, work->param->heapId, 1, 4);
    work->cursor = BattleAppCursor_Create(work->param->heapId);
    BattleBagMain_InitBG(work);
    BattleBagMain_LoadGraphics(work);
    BattleBagMain_InitText(work);
    BattleBagItem_MakeShooterList(work);
    BattleBagMain_ScrollPage(work, work->page);
    BattleBagBmp_Init(work);
    BattleBagBmp_DrawPage(work, work->page);
    BattleBagBmp_TransferPage(work);
    BattleBagAnim_CreateButtons(work);
    BattleBagAnim_PutPageButtons(work, work->page);
    BattleBagObj_Init(work);
    BattleBagObj_SetPage(work, work->page);
    if (*work->param->usingKeys == 1) {
        work->cursorVisible = TRUE;
    } else {
        work->cursorVisible = FALSE;
    }
    BattleAppCursor_SetVisible(work->cursor, work->cursorVisible);
    BattleBagUi_CreateCursor(work, work->page, 0);
    GFL_NetSetIconScreen(FALSE, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ, 0xe0, 0x20);
    PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 0, 16, 0, 0, BattleViewEffect_GetTCBManager());
    work->initialized = TRUE;
    return BATTLE_BAG_STATE_START_WIPE;
}

static int BattleBagMain_StateStartWipe(BattleBagWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->param->heapId);
        return BATTLE_BAG_STATE_WAIT_WIPE;
    }
    return BATTLE_BAG_STATE_START_WIPE;
}

static int BattleBagMain_StateWaitWipe(BattleBagWork *work) {
    if (GFL_WipeIsFinished() == TRUE) {
        if (work->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
            return BATTLE_BAG_STATE_DEMO;
        }
        if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
            return BATTLE_BAG_STATE_ITEM_PAGE;
        }
        if (work->param->mode == BATTLE_BAG_MODE_BALLS) {
            return BATTLE_BAG_STATE_ITEM_PAGE;
        }
        return BATTLE_BAG_STATE_POCKET_PAGE;
    }
    return BATTLE_BAG_STATE_WAIT_WIPE;
}

static int BattleBagMain_StatePocketPage(BattleBagWork *work) {
    u32 ret;

    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        if (BattleBagMain_CheckQuit(work) == TRUE) {
            return BATTLE_BAG_STATE_START_EXIT;
        }
        ret = CursorMove_Update(work->cursorMove);
        switch (ret) {
        case BATTLE_BAG_POCKET_HP_PP:
        case BATTLE_BAG_POCKET_STATUS:
        case BATTLE_BAG_POCKET_BALLS:
        case BATTLE_BAG_POCKET_BATTLE_ITEMS:
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->pocket = ret;
            work->nextSequence = BATTLE_BAG_STATE_TO_ITEM_PAGE;
            BattleBagAnim_StartButtonAnim(work, ret);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case BATTLE_BAG_UI_POCKET_LAST_ITEM:
            if (work->lastItem == ITEM_NONE) {
                break;
            }
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->pocket = work->lastPocket;
            work->nextSequence = BATTLE_BAG_STATE_TO_USE_PAGE;
            BattleBagItem_SetCursorToLastItem(work);
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_ACTION);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case BATTLE_BAG_UI_POCKET_CANCEL:
            BattleBagMain_PlaySE(work, SEQ_SE_CANCEL2);
            work->param->item = ITEM_NONE;
            work->param->pocket = BATTLE_BAG_POCKET_NONE;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_BACK);
            return BATTLE_BAG_STATE_START_EXIT;
        case CURSOR_MOVE_CANCEL:
            BattleBagMain_PlaySE(work, SEQ_SE_CANCEL2);
            work->param->item = ITEM_NONE;
            work->param->pocket = BATTLE_BAG_POCKET_NONE;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_BACK);
            return BATTLE_BAG_STATE_START_EXIT;
        case CURSOR_MOVE_MOVED:
        case CURSOR_MOVE_CURSOR_ON:
            BattleBagMain_PlaySE(work, SEQ_SE_SELECT1);
            break;
        case CURSOR_MOVE_NONE:
        case CURSOR_MOVE_EDGE_RIGHT:
        case CURSOR_MOVE_EDGE_LEFT:
        case CURSOR_MOVE_EDGE_DOWN:
        case CURSOR_MOVE_EDGE_UP:
            break;
        }
    }
    return BATTLE_BAG_STATE_POCKET_PAGE;
}

static int BattleBagMain_StateItemPage(BattleBagWork *work) {
    u32 ret;

    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        if (BattleBagMain_CheckQuit(work) == TRUE) {
            return BATTLE_BAG_STATE_START_EXIT;
        }
        ret = CursorMove_Update(work->cursorMove);
        switch (ret) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            if (BattleBagItem_GetSlotItem(work, ret) == ITEM_NONE) {
                break;
            }
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->param->rows[work->pocket] = (u8)ret;
            work->nextSequence = BATTLE_BAG_STATE_TO_USE_PAGE;
            BattleBagAnim_StartButtonAnim(work, ret + BATTLE_BAG_BUTTON_ITEM);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case BATTLE_BAG_UI_ITEM_CANCEL:
            BattleBagMain_PlaySE(work, SEQ_SE_CANCEL2);
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_BACK);
            if (work->param->mode == BATTLE_BAG_MODE_SHOOTER || work->param->mode == BATTLE_BAG_MODE_BALLS) {
                work->param->item = ITEM_NONE;
                work->param->pocket = BATTLE_BAG_POCKET_NONE;
                return BATTLE_BAG_STATE_START_EXIT;
            }
            work->nextSequence = BATTLE_BAG_STATE_TO_POCKET_PAGE;
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case CURSOR_MOVE_CANCEL:
            BattleBagMain_PlaySE(work, SEQ_SE_CANCEL2);
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_BACK);
            if (work->param->mode == BATTLE_BAG_MODE_SHOOTER || work->param->mode == BATTLE_BAG_MODE_BALLS) {
                work->param->item = ITEM_NONE;
                work->param->pocket = BATTLE_BAG_POCKET_NONE;
                return BATTLE_BAG_STATE_START_EXIT;
            }
            work->nextSequence = BATTLE_BAG_STATE_TO_POCKET_PAGE;
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE:
            if (work->lastPage[work->pocket] == 0) {
                break;
            }
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->param->rows[work->pocket] = 0;
            work->nextSequence = BATTLE_BAG_STATE_STEP_PAGE;
            work->pageStep = -1;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_PREVIOUS_PAGE);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case BATTLE_BAG_UI_ITEM_NEXT_PAGE:
            if (work->lastPage[work->pocket] == 0) {
                break;
            }
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->param->rows[work->pocket] = 0;
            work->nextSequence = BATTLE_BAG_STATE_STEP_PAGE;
            work->pageStep = 1;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_NEXT_PAGE);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case CURSOR_MOVE_MOVED:
        case CURSOR_MOVE_CURSOR_ON:
            BattleBagMain_PlaySE(work, SEQ_SE_SELECT1);
            break;
        case CURSOR_MOVE_EDGE_LEFT:
            CursorMove_GetPosition(work->cursorMove); // unused
            if (work->lastPage[work->pocket] == 0) {
                break;
            }
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->nextSequence = BATTLE_BAG_STATE_STEP_PAGE;
            work->pageStep = -1;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_PREVIOUS_PAGE);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case CURSOR_MOVE_EDGE_RIGHT:
            CursorMove_GetPosition(work->cursorMove); // unused
            if (work->lastPage[work->pocket] == 0) {
                break;
            }
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->nextSequence = BATTLE_BAG_STATE_STEP_PAGE;
            work->pageStep = 1;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_NEXT_PAGE);
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        case CURSOR_MOVE_NONE:
        case CURSOR_MOVE_EDGE_DOWN:
        case CURSOR_MOVE_EDGE_UP:
            break;
        }
    }
    return BATTLE_BAG_STATE_ITEM_PAGE;
}

static int BattleBagMain_StateStepPage(BattleBagWork *work) {
    s8 page = work->param->pages[work->pocket];

    page += work->pageStep;
    if (page > work->lastPage[work->pocket]) {
        work->param->pages[work->pocket] = 0;
    } else if (page < 0) {
        work->param->pages[work->pocket] = work->lastPage[work->pocket];
    } else {
        work->param->pages[work->pocket] = page;
    }
    BattleBagBmp_DrawSlots(work);
    BattleBagBmp_PrintPageNumber(work);
    return BATTLE_BAG_STATE_WAIT_STEP_PAGE;
}

static int BattleBagMain_StateWaitStepPage(BattleBagWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        BattleBagBmp_TransferPage(work);
        BattleBagObj_SetPage(work, work->page);
        BattleBagAnim_PutPageButtons(work, work->page);
        return BATTLE_BAG_STATE_ITEM_PAGE;
    }
    return BATTLE_BAG_STATE_WAIT_STEP_PAGE;
}

static int BattleBagMain_StateUsePage(BattleBagWork *work) {
    if (BattleBagMain_CheckQuit(work) == TRUE) {
        return BATTLE_BAG_STATE_START_EXIT;
    }
    switch (CursorMove_Update(work->cursorMove)) {
    case BATTLE_BAG_UI_USE_ITEM:
        BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
        work->param->item = BattleBagItem_GetSlotItem(work, work->param->rows[work->pocket]);
        work->param->pocket = work->pocket;
        if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
            work->param->cost = BattleBagItem_GetShooterCost(work->param->item);
        } else {
            work->param->cost = 0;
        }
        BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_ACTION);
        return BattleBagMain_CheckUse(work);
    case BATTLE_BAG_UI_USE_CANCEL:
        BattleBagMain_PlaySE(work, SEQ_SE_CANCEL2);
        work->nextSequence = BATTLE_BAG_STATE_TO_ITEM_PAGE;
        BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_BACK);
        return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_CANCEL:
        BattleBagMain_PlaySE(work, SEQ_SE_CANCEL2);
        work->nextSequence = BATTLE_BAG_STATE_TO_ITEM_PAGE;
        BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_BACK);
        return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        BattleBagMain_PlaySE(work, SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_UP:
        break;
    }
    return BATTLE_BAG_STATE_USE_PAGE;
}

// The refusals of USE: the Launcher's energy, why a Poké Ball can't be thrown, and an escape item outside a wild
// battle. Each prints its message and returns to the item page
static int BattleBagMain_CheckUse(BattleBagWork *work) {
    BattleBagParam *param = work->param;

    if (param->mode == BATTLE_BAG_MODE_SHOOTER && param->shooterEnergy < BattleBagItem_GetShooterCost(param->item)) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_ItsNotChargedEnough, work->stringBuf);
        BattleBagBmp_OpenMessage(work);
        work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
        return BATTLE_BAG_STATE_PRINT_MESSAGE;
    }
    if (work->pocket == BATTLE_BAG_POCKET_BALLS) {
        if (param->ballError == BATTLE_BAG_BALL_BOXES_FULL) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_ThereNoRoomLeft, work->stringBuf);
            BattleBagBmp_OpenMessage(work);
            work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
            return BATTLE_BAG_STATE_PRINT_MESSAGE;
        }
        if (param->ballError == BATTLE_BAG_BALL_TWO_TARGETS) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_ItsNoGoodIts, work->stringBuf);
            BattleBagBmp_OpenMessage(work);
            work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
            return BATTLE_BAG_STATE_PRINT_MESSAGE;
        }
        if (param->ballError == BATTLE_BAG_BALL_NOT_FOCUSED) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_ItsImpossibleAimWithout, work->stringBuf);
            BattleBagBmp_OpenMessage(work);
            work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
            return BATTLE_BAG_STATE_PRINT_MESSAGE;
        }
        if (param->ballError == BATTLE_BAG_BALL_HIDDEN) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_ItsNoGoodIts_2, work->stringBuf);
            BattleBagBmp_OpenMessage(work);
            work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
            return BATTLE_BAG_STATE_PRINT_MESSAGE;
        }
        if (param->ballError == BATTLE_BAG_BALL_BLOCKED) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_ItsImpossibleUsePoke, work->stringBuf);
            BattleBagBmp_OpenMessage(work);
            work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
            return BATTLE_BAG_STATE_PRINT_MESSAGE;
        }
    }
    if (param->isWild == FALSE &&
        GetItemParam(param->item, ITEM_PARAM_BATTLE_FUNCTION, param->heapId) == ITEM_BATTLE_FUNCTION_ESCAPE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BattleBag_Text_JunipersWordsEchoedTheres, work->stringBuf);
        BattleBagBmp_OpenMessage(work);
        work->nextSequence = BATTLE_BAG_STATE_CLOSE_MESSAGE;
        return BATTLE_BAG_STATE_PRINT_MESSAGE;
    }
    return BATTLE_BAG_STATE_START_EXIT;
}

static int BattleBagMain_StateToPocketPage(BattleBagWork *work) {
    BattleBagBmp_DrawPage(work, BATTLE_BAG_PAGE_POCKETS);
    work->page = BATTLE_BAG_PAGE_POCKETS;
    work->nextSequence = BATTLE_BAG_STATE_POCKET_PAGE;
    return BATTLE_BAG_STATE_WAIT_PAGE_PRINT;
}

static int BattleBagMain_StateToItemPage(BattleBagWork *work) {
    BattleBagBmp_DrawPage(work, BATTLE_BAG_PAGE_ITEMS);
    work->page = BATTLE_BAG_PAGE_ITEMS;
    work->nextSequence = BATTLE_BAG_STATE_ITEM_PAGE;
    return BATTLE_BAG_STATE_WAIT_PAGE_PRINT;
}

static int BattleBagMain_StateToUsePage(BattleBagWork *work) {
    BattleBagBmp_DrawPage(work, BATTLE_BAG_PAGE_USE);
    work->page = BATTLE_BAG_PAGE_USE;
    work->nextSequence = BATTLE_BAG_STATE_USE_PAGE;
    return BATTLE_BAG_STATE_WAIT_PAGE_PRINT;
}

static int BattleBagMain_StateWaitPagePrint(BattleBagWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        BattleBagMain_ChangePage(work, work->page);
        return work->nextSequence;
    }
    return BATTLE_BAG_STATE_WAIT_PAGE_PRINT;
}

static int BattleBagMain_StateCloseMessage(BattleBagWork *work) {
    BmpWindow_ClearFrame(work->messageWindow, 0);
    return BATTLE_BAG_STATE_USE_PAGE;
}

static int BattleBagMain_StatePrintMessage(BattleBagWork *work) {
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
            BattleBagMain_PlayMessageSE(work, SEQ_SE_MESSAGE);
            PrintStream_Continue(work->printStream);
            work->streamAdvanced = TRUE;
        }
        break;
    case PRINT_STREAM_DONE:
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
        work->streamAdvanced = FALSE;
        return BATTLE_BAG_STATE_WAIT_MESSAGE_KEY;
    }
    return BATTLE_BAG_STATE_PRINT_MESSAGE;
}

static int BattleBagMain_StateWaitMessageKey(BattleBagWork *work) {
    if (BattleBagMain_CheckQuit(work) == TRUE) {
        return BATTLE_BAG_STATE_START_EXIT;
    }
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() == TRUE) {
        return work->nextSequence;
    }
    return BATTLE_BAG_STATE_WAIT_MESSAGE_KEY;
}

static int BattleBagMain_StateWaitButtonAnim(BattleBagWork *work) {
    if (work->animActive == FALSE) {
        return work->nextSequence;
    }
    return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
}

static int BattleBagMain_StateStartExit(BattleBagWork *work) {
    PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 0, 0, 16, 0, BattleViewEffect_GetTCBManager());
    return BATTLE_BAG_STATE_WAIT_FADE_OUT;
}

static int BattleBagMain_StateWaitFadeOut(BattleBagWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        return BATTLE_BAG_STATE_EXIT;
    }
    return BATTLE_BAG_STATE_WAIT_FADE_OUT;
}

static BOOL BattleBagMain_Exit(TCB *tcb, BattleBagWork *work) {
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
        BattleBagAnim_DeleteButtons(work);
        BattleBagObj_Exit(work);
        BattleBagBmp_Exit(work);
        BattleBagMain_ExitText(work);
        BattleBagMain_ExitBG();
        GFL_TCBExManagerFree(work->tcbExManager);
        BattleBagUi_DeleteCursor(work);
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

static int BattleBagMain_StateDemo(BattleBagWork *work) {
    switch (work->demoSequence) {
    case BATTLE_BAG_DEMO_WAIT_POCKET_TOUCH:
        if (BattleViewFingerCursor_IsTouched(work->fingerCursor) == TRUE) {
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->pocket = BATTLE_BAG_POCKET_BALLS;
            work->nextSequence = BATTLE_BAG_STATE_DEMO;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_POCKET_BALLS);
            work->demoSequence++;
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        }
        break;
    case BATTLE_BAG_DEMO_WAIT_POCKET_RELEASE:
        if (BattleViewFingerCursor_IsTouched(work->fingerCursor) == FALSE) {
            BattleBagMain_StateToItemPage(work);
            work->demoSequence++;
            work->nextSequence = BATTLE_BAG_STATE_DEMO;
            return BATTLE_BAG_STATE_WAIT_PAGE_PRINT;
        }
        break;
    case BATTLE_BAG_DEMO_WAIT_ITEM_TOUCH:
        if (BattleViewFingerCursor_IsTouched(work->fingerCursor) == TRUE) {
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->param->rows[work->pocket] = 0;
            work->nextSequence = BATTLE_BAG_STATE_DEMO;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_ITEM);
            work->demoSequence++;
            return BATTLE_BAG_STATE_WAIT_BUTTON_ANIM;
        }
        break;
    case BATTLE_BAG_DEMO_WAIT_ITEM_RELEASE:
        if (BattleViewFingerCursor_IsTouched(work->fingerCursor) == FALSE) {
            BattleBagMain_StateToUsePage(work);
            work->demoSequence++;
            work->nextSequence = BATTLE_BAG_STATE_DEMO;
            return BATTLE_BAG_STATE_WAIT_PAGE_PRINT;
        }
        break;
    case BATTLE_BAG_DEMO_WAIT_USE_TOUCH:
        if (BattleViewFingerCursor_IsTouched(work->fingerCursor) == TRUE) {
            BattleBagMain_PlaySE(work, SEQ_SE_DECIDE2);
            work->param->item = BattleBagItem_GetSlotItem(work, work->param->rows[work->pocket]);
            work->param->pocket = work->pocket;
            work->param->cost = 0;
            BattleBagAnim_StartButtonAnim(work, BATTLE_BAG_BUTTON_ACTION);
            work->demoSequence++;
        }
        break;
    case BATTLE_BAG_DEMO_WAIT_USE_RELEASE:
        if (BattleViewFingerCursor_IsTouched(work->fingerCursor) == FALSE) {
            return BattleBagMain_CheckUse(work);
        }
        break;
    }
    return BATTLE_BAG_STATE_DEMO;
}

static void BattleBagMain_InitBG(BattleBagWork *work) {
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
            GX_BG_SCRBASE(0xc800),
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
            0x2000,
            0,
            BGRES_512x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd000),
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
            GX_BG_SCRBASE(0xf800),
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
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x4000,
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

static void BattleBagMain_ExitBG(void) {
    GFL_BGSystemSetBGEnabledB(
        GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
}

static void BattleBagMain_LoadGraphics(BattleBagWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_B_BAG, HEAPID_TAIL(work->param->heapId));

    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 6, 0, 0, TRUE, work->param->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 6, 0, 0, TRUE, work->param->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, 7, 0, 0, TRUE, work->param->heapId);
#ifdef BLACK2
    PaletteFade_LoadArcNCLR(work->paletteFade, arc, 2, work->param->heapId, PALFADE_BUFFER_SUB_BG, 0xe0, 0);
#else
    PaletteFade_LoadArcNCLR(work->paletteFade, arc, 1, work->param->heapId, PALFADE_BUFFER_SUB_BG, 0xe0, 0);
#endif
    GFL_ArcToolFree(arc);
    LoadSystemMessageBox(4, 1, 11, 0, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_BG, 0xb0, 0x20);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_FONT, 5, work->param->heapId, PALFADE_BUFFER_SUB_BG, 0x20, 0xc0);
}

static void BattleBagMain_InitText(BattleBagWork *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_BAG, work->param->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->param->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->param->heapId);
    work->stringBuf = GFL_StringBufCreate(0x200, work->param->heapId);
}

static void BattleBagMain_ExitText(BattleBagWork *work) {
    GFL_MessageDataFree(work->messageData);
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Free(work->printQueue);
    GFL_StringBufFree(work->stringBuf);
}

static void BattleBagMain_ScrollPage(BattleBagWork *work, u8 page) {
    switch (page) {
    case BATTLE_BAG_PAGE_POCKETS:
        GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_X, 0);
        GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, 0);
        break;
    case BATTLE_BAG_PAGE_ITEMS:
        GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_X, 0x100);
        GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, 0);
        break;
    case BATTLE_BAG_PAGE_USE:
        GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_X, 0);
        GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_Y, 0x100);
        break;
    }
}

static void BattleBagMain_ChangePage(BattleBagWork *work, u8 page) {
    BattleBagMain_ScrollPage(work, page);
    GFL_BGSystemFillScriptAsync(4, 0);
    GFL_BGSystemFillScriptAsync(5, 0);
    BattleBagBmp_TransferPage(work);
    BattleBagAnim_PutPageButtons(work, page);
    BattleBagUi_ChangeCursorPage(work, page, 0);
    BattleBagObj_SetPage(work, page);
}

static BOOL BattleBagMain_CheckQuit(BattleBagWork *work) {
    if (work->param->quit == 1) {
        work->param->item = ITEM_NONE;
        work->param->cost = 0;
        return TRUE;
    }
    return FALSE;
}

static void BattleBagMain_PlaySE(BattleBagWork *work, u32 se) {
    if (work->param->playSound == 1) {
        GFL_SoundSEPlay(se);
    }
}

static void BattleBagMain_PlayMessageSE(BattleBagWork *work, u32 se) {
    if (work->param->playSound == 1) {
        GFL_SoundSEPlay(se);
    }
}
