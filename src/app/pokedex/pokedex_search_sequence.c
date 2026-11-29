#include "types.h"
#include "app/pokedex/pokedex_common.h"
#include "app/pokedex/pokedex_search_bmp.h"
#include "app/pokedex/pokedex_search_engine.h"
#include "app/pokedex/pokedex_search_list.h"
#include "app/pokedex/pokedex_search_main.h"
#include "app/pokedex/pokedex_search_obj.h"
#include "app/pokedex/pokedex_search_sequence.h"
#include "app/pokedex/pokedex_search_ui.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_scene.h"
#include "constants/sound.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_palette_anim.h"

// The sequences of the Pokédex's search screen: the main page with the criteria, a page with a list for each
// criterion, and the search. The ROM doesn't name this file; pokedex_search_seq.c is a guess after
// pokedex_search_main.c

enum {
    SEQUENCE_INIT,
    SEQUENCE_EXIT,
    SEQUENCE_WAIT_FADE,
    SEQUENCE_MAIN_INIT,
    SEQUENCE_MAIN,
    SEQUENCE_PAGE_END,
    SEQUENCE_RESET,
    SEQUENCE_SEARCH,
    SEQUENCE_SEARCH_RESULT,
    SEQUENCE_ORDER_INIT,
    SEQUENCE_ORDER,
    SEQUENCE_ORDER_EXIT,
    SEQUENCE_INITIAL_INIT,
    SEQUENCE_INITIAL,
    SEQUENCE_INITIAL_EXIT,
    SEQUENCE_TYPE_INIT,
    SEQUENCE_TYPE,
    SEQUENCE_TYPE_EXIT,
    SEQUENCE_COLOR_INIT,
    SEQUENCE_COLOR,
    SEQUENCE_COLOR_EXIT,
    SEQUENCE_SHAPE_INIT,
    SEQUENCE_SHAPE,
    SEQUENCE_SHAPE_EXIT,
    SEQUENCE_LIST_SCROLL,
    SEQUENCE_BUTTON_ANIM,
    SEQUENCE_FINISH,
    SEQUENCE_END,
};

// How long the search takes at least, and when its sound stops
#define SEARCH_FRAMES 121
#define SEARCH_SOUND_FRAMES 100

// No button to wait for while the list jumps
#define BUTTON_NONE POKEDEX_SEARCH_OBJ_COUNT

typedef int (*PokedexSearchSequenceFunction)(PokedexSearchWork *work);

static int PokedexSearchSequence_Init(PokedexSearchWork *work);
static int PokedexSearchSequence_Exit(PokedexSearchWork *work);
static int PokedexSearchSequence_WaitFade(PokedexSearchWork *work);
static int PokedexSearchSequence_MainInit(PokedexSearchWork *work);
static int PokedexSearchSequence_MainPage(PokedexSearchWork *work);
static int PokedexSearchSequence_PageEnd(PokedexSearchWork *work);
static int PokedexSearchSequence_Reset(PokedexSearchWork *work);
static int PokedexSearchSequence_Search(PokedexSearchWork *work);
static int PokedexSearchSequence_SearchResult(PokedexSearchWork *work);
static int PokedexSearchSequence_OrderInit(PokedexSearchWork *work);
static int PokedexSearchSequence_Order(PokedexSearchWork *work);
static int PokedexSearchSequence_OrderExit(PokedexSearchWork *work);
static int PokedexSearchSequence_InitialInit(PokedexSearchWork *work);
static int PokedexSearchSequence_Initial(PokedexSearchWork *work);
static int PokedexSearchSequence_InitialExit(PokedexSearchWork *work);
static int PokedexSearchSequence_TypeInit(PokedexSearchWork *work);
static int PokedexSearchSequence_Type(PokedexSearchWork *work);
static int PokedexSearchSequence_TypeExit(PokedexSearchWork *work);
static int PokedexSearchSequence_ColorInit(PokedexSearchWork *work);
static int PokedexSearchSequence_Color(PokedexSearchWork *work);
static int PokedexSearchSequence_ColorExit(PokedexSearchWork *work);
static int PokedexSearchSequence_ShapeInit(PokedexSearchWork *work);
static int PokedexSearchSequence_Shape(PokedexSearchWork *work);
static int PokedexSearchSequence_ShapeExit(PokedexSearchWork *work);
static int PokedexSearchSequence_ListScroll(PokedexSearchWork *work);
static int PokedexSearchSequence_ButtonAnim(PokedexSearchWork *work);
static int PokedexSearchSequence_Finish(PokedexSearchWork *work);
static void PokedexSearchSequence_SetOrder(PokedexSearchWork *work, u32 row);
static void PokedexSearchSequence_ResetOrder(PokedexSearchWork *work);
static void PokedexSearchSequence_SetInitial(PokedexSearchWork *work, u32 row);
static void PokedexSearchSequence_ResetInitial(PokedexSearchWork *work);
static void PokedexSearchSequence_SetType(PokedexSearchWork *work, u32 row);
static void PokedexSearchSequence_ResetType(PokedexSearchWork *work);
static void PokedexSearchSequence_SetColor(PokedexSearchWork *work, u32 row);
static void PokedexSearchSequence_ResetColor(PokedexSearchWork *work);
static void PokedexSearchSequence_SetShape(PokedexSearchWork *work, u32 row);
static void PokedexSearchSequence_ResetShape(PokedexSearchWork *work);
static int PokedexSearchSequence_SetButtonAnim(PokedexSearchWork *work, u32 isActor, u32 id, int next);
static int PokedexSearchSequence_SetPageEnd(PokedexSearchWork *work, int next);
static void PokedexSearchSequence_ToggleShortcut(PokedexSearchWork *work);

static const PokedexSearchSequenceFunction sPokedexSearchSequenceFuncs[] = {
    PokedexSearchSequence_Init,        PokedexSearchSequence_Exit,       PokedexSearchSequence_WaitFade,
    PokedexSearchSequence_MainInit,    PokedexSearchSequence_MainPage,   PokedexSearchSequence_PageEnd,
    PokedexSearchSequence_Reset,       PokedexSearchSequence_Search,     PokedexSearchSequence_SearchResult,
    PokedexSearchSequence_OrderInit,   PokedexSearchSequence_Order,      PokedexSearchSequence_OrderExit,
    PokedexSearchSequence_InitialInit, PokedexSearchSequence_Initial,    PokedexSearchSequence_InitialExit,
    PokedexSearchSequence_TypeInit,    PokedexSearchSequence_Type,       PokedexSearchSequence_TypeExit,
    PokedexSearchSequence_ColorInit,   PokedexSearchSequence_Color,      PokedexSearchSequence_ColorExit,
    PokedexSearchSequence_ShapeInit,   PokedexSearchSequence_Shape,      PokedexSearchSequence_ShapeExit,
    PokedexSearchSequence_ListScroll,  PokedexSearchSequence_ButtonAnim, PokedexSearchSequence_Finish,
};

BOOL PokedexSearchSequence_Main(PokedexSearchWork *work) {
    work->seq = sPokedexSearchSequenceFuncs[work->seq](work);
    if (work->seq == SEQUENCE_END) {
        return FALSE;
    }
    PokedexSearchObj_Update(work);
    PokedexSearchBmp_Update(work);
    PokedexCommon_ScrollBGs(2, 6, &work->scrollTimer);
    return TRUE;
}

static int PokedexSearchSequence_Init(PokedexSearchWork *work) {
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetDisplayLayout(0);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    if (PokemonDex_GetMode(work->param->pokedex) == DEX_NATIONAL) {
        work->param->criteria->regional = 0;
    } else {
        work->param->criteria->regional = 1;
    }
    PokedexSearchMain_InitVRAM();
    PokedexSearchMain_InitBG();
    PokedexSearchMain_LoadGraphics();
    PokedexSearchMain_InitMessage(work);
    PokedexSearchBmp_Init(work);
    PokedexSearchObj_Init(work);
    PokedexSearchMain_InitBlinkAnim(work);
    GFL_NetSetIconScreen(TRUE, HEAPID_POKEDEX_SEARCH);
    PokedexSearchMain_InitBGWindowFrame(work);
    PokedexSearchMain_InitFramePosition(work);
    PokedexSearchMain_InitPaletteFade(work);
    PokedexSearchMain_StartFade(work, 16, 16);
    PokedexSearchMain_LoadLoadingScreen(work);
    PokedexSearchMain_InitWindow();
    PokedexSearchMain_InitVBlank(work);
    PokedexSearchMain_InitHBlank(work);
    work->page = POKEDEX_SEARCH_NONE;
    PokedexSearchMain_ShapeToListPosition(work);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_Exit(PokedexSearchWork *work) {
    if (PokedexSearchMain_UpdateFrameMove(work) == TRUE || PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return SEQUENCE_EXIT;
    }
    PokedexSearchMain_ExitHBlank(work);
    PokedexSearchMain_ExitVBlank(work);
    PokedexSearchMain_ExitWindow();
    PokedexSearchMain_FreeLoadingScreen(work);
    PokedexSearchMain_ExitBGWindowFrame(work);
    PokedexSearchMain_ExitPaletteFade(work);
    PokedexSearchMain_ExitBlinkAnim(work);
    PokedexSearchObj_Exit(work);
    PokedexSearchBmp_Exit(work);
    PokedexSearchMain_ExitMessage(work);
    PokedexSearchMain_ExitBG();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return SEQUENCE_END;
}

static int PokedexSearchSequence_WaitFade(PokedexSearchWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        return work->buttonNextSequence;
    }
    return SEQUENCE_WAIT_FADE;
}

static int PokedexSearchSequence_MainInit(PokedexSearchWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return SEQUENCE_MAIN_INIT;
    }
    PokedexSearchMain_SetBlend(TRUE);
    PokedexSearchMain_LoadMainScreen(work);
    PokedexSearchBmp_PutMain(work);
    PokedexSearchObj_SetMain(work);
    PokedexSearchMain_SetMainBGPriority();
    PokedexSearchMain_RequestBGOn(work);
    if (work->page == POKEDEX_SEARCH_NONE) {
        PokedexSearchUI_InitCursor(work, POKEDEX_SEARCH_UI_ORDER);
        GX_SetMasterBrightness(0);
        GXS_SetMasterBrightness(0);
        PokedexSearchMain_StartFrameMove(work, -8);
        PokedexSearchMain_StartFade(work, 16, 0);
        return SEQUENCE_MAIN;
    }
    PokedexSearchUI_InitCursor(work, work->page);
    return SEQUENCE_MAIN;
}

static int PokedexSearchSequence_MainPage(PokedexSearchWork *work) {
    if (PokedexSearchMain_UpdateFrameMove(work) == TRUE || PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return SEQUENCE_MAIN;
    }
    switch (PokedexSearchUI_Main(work)) {
    case POKEDEX_SEARCH_UI_ORDER:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_ORDER,
                                                   PokedexSearchSequence_SetPageEnd(work, SEQUENCE_ORDER_INIT));
    case POKEDEX_SEARCH_UI_INITIAL:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_INITIAL,
                                                   PokedexSearchSequence_SetPageEnd(work, SEQUENCE_INITIAL_INIT));
    case POKEDEX_SEARCH_UI_TYPE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_TYPE,
                                                   PokedexSearchSequence_SetPageEnd(work, SEQUENCE_TYPE_INIT));
    case POKEDEX_SEARCH_UI_COLOR:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_COLOR,
                                                   PokedexSearchSequence_SetPageEnd(work, SEQUENCE_COLOR_INIT));
    case POKEDEX_SEARCH_UI_SHAPE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_SHAPE,
                                                   PokedexSearchSequence_SetPageEnd(work, SEQUENCE_SHAPE_INIT));
    case POKEDEX_SEARCH_UI_START:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_START, SEQUENCE_SEARCH);
    case POKEDEX_SEARCH_UI_RESET:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(work, FALSE, POKEDEX_SEARCH_UI_RESET, SEQUENCE_RESET);
    case POKEDEX_SEARCH_UI_SHORTCUT:
        GFL_SoundSEPlay(SEQ_SE_SYS_07);
        PokedexSearchSequence_ToggleShortcut(work);
        break;
    case POKEDEX_SEARCH_UI_EXIT:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        work->param->result = POKEDEX_SEARCH_RESULT_CLOSE;
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_EXIT, POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_EXIT, SEQUENCE_FINISH);
    case POKEDEX_SEARCH_UI_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        PokedexSearchMain_ListPositionToShape(work);
        work->param->result = POKEDEX_SEARCH_RESULT_CANCEL;
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_FINISH);
    case CURSOR_MOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_MOVED:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        PokedexSearchMain_ListPositionToShape(work);
        work->param->result = POKEDEX_SEARCH_RESULT_CANCEL;
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_FINISH);
    }
    BlinkPaletteAnim_Main(work->blinkAnim);
    return SEQUENCE_MAIN;
}

static int PokedexSearchSequence_PageEnd(PokedexSearchWork *work) {
    PokedexSearchMain_ClearPage(work);
    PokedexSearchObj_SetVisible(work, POKEDEX_SEARCH_OBJ_SHAPE, FALSE);
    PokedexSearchUI_ExitCursor(work);
    return work->nextSequence;
}

static int PokedexSearchSequence_Reset(PokedexSearchWork *work) {
    PokedexCommon_InitCriteria(work->param->pokedex, work->param->criteria);
    PokedexSearchBmp_PutMain(work);
    PokedexSearchObj_SetVisible(work, POKEDEX_SEARCH_OBJ_SHAPE, FALSE);
    return SEQUENCE_MAIN;
}

// Searches a step a frame while the progress bar fills, which takes longer
static int PokedexSearchSequence_Search(PokedexSearchWork *work) {
    u16 count;
    u16 *list;

    if (work->timer == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_78);
        PokedexSearchMain_ShowLoading(work);
        PokedexSearchBmp_PutSearching(work);
        PokedexSearchBmp_ClearInfo(work);
    }
    if (work->timer == SEARCH_SOUND_FRAMES) {
        GFL_SoundStop();
    }
    if (work->timer == 1) {
        PokedexSearchMain_ListPositionToShape(work);
        work->engine = PokedexSearchEngine_Create(work->param->pokedex, work->param->criteria,
                                                  HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);
        work->searchDone = FALSE;
    }
    if (work->timer >= 2 && work->searchDone == FALSE) {
        work->searchDone = PokedexSearchEngine_Step(work->engine, HEAPID_POKEDEX, &count, &list);
        if (work->searchDone == TRUE) {
            work->param->count = count;
            work->param->list = list;
            PokedexSearchEngine_Free(work->engine);
        }
    }
    if (work->timer == SEARCH_FRAMES) {
        if (work->searchDone == TRUE) {
            if (work->param->count != 0) {
                GFL_SoundSEPlay(SEQ_SE_SYS_84);
                PokedexSearchBmp_PutFound(work);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                PokedexSearchBmp_PutNotFound(work);
            }
            work->timer = 0;
            return SEQUENCE_SEARCH_RESULT;
        }
    } else {
        PokedexSearchObj_MoveLoadingBar(work, work->timer);
        work->timer++;
    }
    return SEQUENCE_SEARCH;
}

static int PokedexSearchSequence_SearchResult(PokedexSearchWork *work) {
    if (PokedexSearchUI_WaitResult(work) == TRUE) {
        if (work->param->count != 0) {
            work->param->result = POKEDEX_SEARCH_RESULT_FOUND;
            return SEQUENCE_FINISH;
        }
        PokedexSearchMain_HideLoading(work);
        PokedexSearchBmp_PutInfo(work);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CursorMove_SetCursorVisible(work->cursorMove, FALSE);
        } else {
            CursorMove_SetCursorVisible(work->cursorMove, TRUE);
        }
        PokedexSearchMain_ShapeToListPosition(work);
        return SEQUENCE_MAIN;
    }
    return SEQUENCE_SEARCH_RESULT;
}

static int PokedexSearchSequence_OrderInit(PokedexSearchWork *work) {
    switch (work->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        work->page = POKEDEX_SEARCH_PAGE_ORDER;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutOrder(work);
        PokedexSearchList_InitOrder(work);
        work->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(work->frameList) == FALSE) {
            PokedexSearchObj_SetOrder(work);
            PokedexSearchMain_LoadOrderScreen(work);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(work);
            work->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_ORDER;
        }
        break;
    }
    return SEQUENCE_ORDER_INIT;
}

static int PokedexSearchSequence_Order(PokedexSearchWork *work) {
    u32 ret = FrameList_Main(work->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetOrder(work, ret);
        }
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(work);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_ORDER_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_ORDER_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetOrder(work);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetOrder(work, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    return SEQUENCE_ORDER;
}

static int PokedexSearchSequence_OrderExit(PokedexSearchWork *work) {
    PokedexSearchMain_ClearPage(work);
    PokedexSearchObj_HideList(work);
    PokedexSearchList_Exit(work);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_InitialInit(PokedexSearchWork *work) {
    switch (work->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        work->page = POKEDEX_SEARCH_PAGE_INITIAL;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutInitial(work);
        PokedexSearchList_InitInitial(work);
        work->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(work->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchObj_SetInitial(work);
            PokedexSearchMain_LoadInitialScreen(work);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(work);
            work->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_INITIAL;
        }
        break;
    }
    return SEQUENCE_INITIAL_INIT;
}

static int PokedexSearchSequence_Initial(PokedexSearchWork *work) {
    int seq = SEQUENCE_INITIAL;
    u32 ret = FrameList_Main(work->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetInitial(work, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(work, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_HideMarks(work);
        PokedexSearchObj_PutItemMark(work, 0, work->param->criteria->initial);
        work->buttonId = BUTTON_NONE;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(work);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_INITIAL_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_INITIAL_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetInitial(work);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchSequence_SetInitial(work, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(work);
    return seq;
}

static int PokedexSearchSequence_InitialExit(PokedexSearchWork *work) {
    PokedexSearchMain_ClearPage(work);
    PokedexSearchObj_HideList(work);
    PokedexSearchList_Exit(work);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_TypeInit(PokedexSearchWork *work) {
    switch (work->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        work->page = POKEDEX_SEARCH_PAGE_TYPE;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutType(work);
        PokedexSearchList_InitType(work);
        work->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(work->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchObj_SetType(work);
            PokedexSearchMain_LoadTypeScreen(work);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(work);
            work->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_TYPE;
        }
        break;
    }
    return SEQUENCE_TYPE_INIT;
}

static int PokedexSearchSequence_Type(PokedexSearchWork *work) {
    int seq = SEQUENCE_TYPE;
    u32 ret = FrameList_Main(work->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetType(work, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(work, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_HideMarks(work);
        PokedexSearchObj_PutItemMark(work, 0, PokedexSearchMain_TypeToListPosition(work, work->param->criteria->type1));
        PokedexSearchObj_PutItemMark(work, 1, PokedexSearchMain_TypeToListPosition(work, work->param->criteria->type2));
        work->buttonId = BUTTON_NONE;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(work);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_TYPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_TYPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetType(work);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchSequence_SetType(work, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(work);
    return seq;
}

static int PokedexSearchSequence_TypeExit(PokedexSearchWork *work) {
    PokedexSearchMain_ClearPage(work);
    PokedexSearchObj_HideList(work);
    PokedexSearchList_Exit(work);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_ColorInit(PokedexSearchWork *work) {
    switch (work->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        work->page = POKEDEX_SEARCH_PAGE_COLOR;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutColor(work);
        PokedexSearchList_InitColor(work);
        work->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(work->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchObj_SetColor(work);
            PokedexSearchMain_LoadColorScreen(work);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(work);
            work->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_COLOR;
        }
        break;
    }
    return SEQUENCE_COLOR_INIT;
}

static int PokedexSearchSequence_Color(PokedexSearchWork *work) {
    int seq = SEQUENCE_COLOR;
    u32 ret = FrameList_Main(work->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetColor(work, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(work, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_HideMarks(work);
        PokedexSearchObj_PutItemMark(work, 0, work->param->criteria->color);
        work->buttonId = BUTTON_NONE;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(work);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_COLOR_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_COLOR_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetColor(work);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchSequence_SetColor(work, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(work);
    return seq;
}

static int PokedexSearchSequence_ColorExit(PokedexSearchWork *work) {
    PokedexSearchMain_ClearPage(work);
    PokedexSearchObj_HideList(work);
    PokedexSearchList_Exit(work);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_ShapeInit(PokedexSearchWork *work) {
    switch (work->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        work->page = POKEDEX_SEARCH_PAGE_SHAPE;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutShape(work);
        PokedexSearchList_InitShape(work);
        work->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(work->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchObj_SetShape(work);
            PokedexSearchMain_LoadShapeScreen(work);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(work);
            work->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_SHAPE;
        }
        break;
    }
    return SEQUENCE_SHAPE_INIT;
}

static int PokedexSearchSequence_Shape(PokedexSearchWork *work) {
    int seq = SEQUENCE_SHAPE;
    u32 ret = FrameList_Main(work->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetShape(work, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(work, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        work->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_PutShapeIcons(work);
        PokedexSearchObj_HideMarks(work);
        PokedexSearchObj_PutShapeItemMark(work);
        work->buttonId = BUTTON_NONE;
        work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        work->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ShapeListMain(work);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_SHAPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(work, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_SHAPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetShape(work);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(work, FALSE);
            PokedexSearchSequence_SetShape(work, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(work);
    return seq;
}

static int PokedexSearchSequence_ShapeExit(PokedexSearchWork *work) {
    PokedexSearchMain_ClearPage(work);
    PokedexSearchObj_HideList(work);
    PokedexSearchList_Exit(work);
    return SEQUENCE_MAIN_INIT;
}

// Waits for the list's jump or page scroll, and for the page button's animation
static int PokedexSearchSequence_ListScroll(PokedexSearchWork *work) {
    switch (work->subSequence) {
    case POKEDEX_SEARCH_SCROLL_WAIT_LIST:
        if (FrameList_Main(work->frameList) == FRAMELIST_NONE) {
            work->subSequence++;
        }
        break;
    case POKEDEX_SEARCH_SCROLL_WAIT_BUTTON:
        if (work->buttonId == BUTTON_NONE || PokedexSearchObj_IsAnimPlaying(work, work->buttonId) == FALSE) {
            work->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
            PokedexSearchObj_SetPageButtons(work, FALSE);
            return work->nextSequence;
        }
        break;
    }
    return SEQUENCE_LIST_SCROLL;
}

// Flashes the cursor's position twice, or waits for a button's animation
static int PokedexSearchSequence_ButtonAnim(PokedexSearchWork *work) {
    if (work->buttonIsActor == FALSE) {
        switch (work->buttonSequence) {
        case POKEDEX_SEARCH_BUTTON_ANIM_OFF_FIRST:
        case POKEDEX_SEARCH_BUTTON_ANIM_OFF_SECOND:
            if (work->buttonTimer == 0) {
                PokedexSearchUI_SetCursorPalette(work, work->buttonId, POKEDEX_SEARCH_UI_PALETTE_OFF);
                work->buttonTimer = 4;
                work->buttonSequence++;
            } else {
                work->buttonTimer--;
            }
            break;
        case POKEDEX_SEARCH_BUTTON_ANIM_PRESSED_FIRST:
        case POKEDEX_SEARCH_BUTTON_ANIM_PRESSED_SECOND:
            if (work->buttonTimer == 0) {
                PokedexSearchUI_SetCursorPalette(work, work->buttonId, POKEDEX_SEARCH_UI_PALETTE_PRESSED);
                work->buttonTimer = 4;
                work->buttonSequence++;
            } else {
                work->buttonTimer--;
            }
            break;
        case POKEDEX_SEARCH_BUTTON_ANIM_RESTORE:
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                PokedexSearchUI_SetCursorPalette(work, work->buttonId, POKEDEX_SEARCH_UI_PALETTE_OFF);
            } else {
                PokedexSearchUI_SetCursorPalette(work, work->buttonId, POKEDEX_SEARCH_UI_PALETTE_ON);
            }
            return work->buttonNextSequence;
        }
    } else {
        if (PokedexSearchObj_IsAnimPlaying(work, work->buttonId) == FALSE) {
            if (work->frameList != NULL) {
                PokedexSearchObj_SetPageButtons(work, FALSE);
            }
            return work->buttonNextSequence;
        }
    }
    return SEQUENCE_BUTTON_ANIM;
}

static int PokedexSearchSequence_Finish(PokedexSearchWork *work) {
    PokedexSearchUI_ExitCursor(work);
    PokedexSearchMain_StartFrameMove(work, 8);
    PokedexSearchMain_StartFade(work, 0, 16);
    return SEQUENCE_EXIT;
}

static void PokedexSearchSequence_SetOrder(PokedexSearchWork *work, u32 row) {
    work->param->criteria->order = row;
    FrameList_SetCursor(work->frameList, row);
    PokedexSearchBmp_PutOrderValue(work);
    PokedexSearchObj_PutRowMark(work, row, TRUE);
}

static void PokedexSearchSequence_ResetOrder(PokedexSearchWork *work) {
    work->param->criteria->order = 0;
    PokedexSearchBmp_PutOrderValue(work);
    PokedexSearchObj_PutRowMark(work, 0, TRUE);
}

// Chooses the row's initial, or none if it was the one chosen
static void PokedexSearchSequence_SetInitial(PokedexSearchWork *work, u32 row) {
    u32 item = row + FrameList_GetScroll(work->frameList);

    if (work->param->criteria->initial == item) {
        work->param->criteria->initial = POKEDEX_SEARCH_NONE;
        PokedexSearchObj_PutRowMark(work, row, FALSE);
    } else {
        work->param->criteria->initial = item;
        PokedexSearchObj_PutRowMark(work, row, TRUE);
    }
    FrameList_SetCursor(work->frameList, row);
    PokedexSearchBmp_PutInitialValue(work);
}

static void PokedexSearchSequence_ResetInitial(PokedexSearchWork *work) {
    work->param->criteria->initial = POKEDEX_SEARCH_NONE;
    PokedexSearchBmp_PutInitialValue(work);
    PokedexSearchObj_HideMarks(work);
}

// Chooses the row's type as the first or the second, dropping the first for a third, or drops it if it was chosen
static void PokedexSearchSequence_SetType(PokedexSearchWork *work, u32 row) {
    u32 type = PokedexSearchMain_ListPositionToType(work, row + FrameList_GetScroll(work->frameList));

    if (work->param->criteria->type1 == POKEDEX_SEARCH_NONE) {
        work->param->criteria->type1 = type;
    } else if (work->param->criteria->type2 == POKEDEX_SEARCH_NONE) {
        if (work->param->criteria->type1 == type) {
            work->param->criteria->type1 = POKEDEX_SEARCH_NONE;
        } else {
            work->param->criteria->type2 = type;
        }
    } else if (work->param->criteria->type1 == type) {
        work->param->criteria->type1 = work->param->criteria->type2;
        work->param->criteria->type2 = POKEDEX_SEARCH_NONE;
    } else if (work->param->criteria->type2 == type) {
        work->param->criteria->type2 = POKEDEX_SEARCH_NONE;
    } else {
        work->param->criteria->type1 = work->param->criteria->type2;
        work->param->criteria->type2 = type;
    }
    FrameList_SetCursor(work->frameList, row);
    PokedexSearchBmp_PutTypeValue(work);
    PokedexSearchObj_PutTypeMarks(work, work->param->criteria->type1, work->param->criteria->type2);
}

static void PokedexSearchSequence_ResetType(PokedexSearchWork *work) {
    work->param->criteria->type1 = POKEDEX_SEARCH_NONE;
    work->param->criteria->type2 = POKEDEX_SEARCH_NONE;
    PokedexSearchBmp_PutTypeValue(work);
    PokedexSearchObj_HideMarks(work);
}

static void PokedexSearchSequence_SetColor(PokedexSearchWork *work, u32 row) {
    u32 item = row + FrameList_GetScroll(work->frameList);

    if (work->param->criteria->color == item) {
        work->param->criteria->color = POKEDEX_SEARCH_NONE;
        PokedexSearchObj_PutRowMark(work, row, FALSE);
    } else {
        work->param->criteria->color = item;
        PokedexSearchObj_PutRowMark(work, row, TRUE);
    }
    FrameList_SetCursor(work->frameList, row);
    PokedexSearchBmp_PutColorValue(work);
}

static void PokedexSearchSequence_ResetColor(PokedexSearchWork *work) {
    work->param->criteria->color = POKEDEX_SEARCH_NONE;
    PokedexSearchBmp_PutColorValue(work);
    PokedexSearchObj_HideMarks(work);
}

static void PokedexSearchSequence_SetShape(PokedexSearchWork *work, u32 row) {
    u32 item = row + FrameList_GetScroll(work->frameList);

    if (work->param->criteria->shape == item) {
        work->param->criteria->shape = POKEDEX_SEARCH_NONE;
        PokedexSearchObj_PutShapeRowMark(work, row, FALSE);
    } else {
        work->param->criteria->shape = item;
        PokedexSearchObj_PutShapeRowMark(work, row, TRUE);
    }
    FrameList_SetCursor(work->frameList, row);
    PokedexSearchObj_PutShape(work);
}

static void PokedexSearchSequence_ResetShape(PokedexSearchWork *work) {
    work->param->criteria->shape = POKEDEX_SEARCH_NONE;
    PokedexSearchObj_PutShape(work);
    PokedexSearchObj_HideMarks(work);
}

static int PokedexSearchSequence_SetButtonAnim(PokedexSearchWork *work, u32 isActor, u32 id, int next) {
    work->buttonIsActor = isActor;
    work->buttonId = id;
    work->buttonSequence = POKEDEX_SEARCH_BUTTON_ANIM_OFF_FIRST;
    work->buttonTimer = 0;
    work->buttonNextSequence = next;
    return SEQUENCE_BUTTON_ANIM;
}

static int PokedexSearchSequence_SetPageEnd(PokedexSearchWork *work, int next) {
    work->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
    work->nextSequence = next;
    return SEQUENCE_PAGE_END;
}

static void PokedexSearchSequence_ToggleShortcut(PokedexSearchWork *work) {
    if (GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_POKEDEX_SEARCH) == TRUE) {
        GameData_SetKeyItemRegistration(work->param->gameData, SHORTCUT_POKEDEX_SEARCH, FALSE);
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_OFF);
    } else {
        GameData_SetKeyItemRegistration(work->param->gameData, SHORTCUT_POKEDEX_SEARCH, TRUE);
        PokedexSearchObj_SetAnim(work, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_ON);
    }
}
