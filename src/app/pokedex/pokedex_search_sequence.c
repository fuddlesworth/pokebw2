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

typedef int (*PokedexSearchSequenceFunction)(PokedexSearchWork *wk);

static int PokedexSearchSequence_Init(PokedexSearchWork *wk);
static int PokedexSearchSequence_Exit(PokedexSearchWork *wk);
static int PokedexSearchSequence_WaitFade(PokedexSearchWork *wk);
static int PokedexSearchSequence_MainInit(PokedexSearchWork *wk);
static int PokedexSearchSequence_MainPage(PokedexSearchWork *wk);
static int PokedexSearchSequence_PageEnd(PokedexSearchWork *wk);
static int PokedexSearchSequence_Reset(PokedexSearchWork *wk);
static int PokedexSearchSequence_Search(PokedexSearchWork *wk);
static int PokedexSearchSequence_SearchResult(PokedexSearchWork *wk);
static int PokedexSearchSequence_OrderInit(PokedexSearchWork *wk);
static int PokedexSearchSequence_Order(PokedexSearchWork *wk);
static int PokedexSearchSequence_OrderExit(PokedexSearchWork *wk);
static int PokedexSearchSequence_InitialInit(PokedexSearchWork *wk);
static int PokedexSearchSequence_Initial(PokedexSearchWork *wk);
static int PokedexSearchSequence_InitialExit(PokedexSearchWork *wk);
static int PokedexSearchSequence_TypeInit(PokedexSearchWork *wk);
static int PokedexSearchSequence_Type(PokedexSearchWork *wk);
static int PokedexSearchSequence_TypeExit(PokedexSearchWork *wk);
static int PokedexSearchSequence_ColorInit(PokedexSearchWork *wk);
static int PokedexSearchSequence_Color(PokedexSearchWork *wk);
static int PokedexSearchSequence_ColorExit(PokedexSearchWork *wk);
static int PokedexSearchSequence_ShapeInit(PokedexSearchWork *wk);
static int PokedexSearchSequence_Shape(PokedexSearchWork *wk);
static int PokedexSearchSequence_ShapeExit(PokedexSearchWork *wk);
static int PokedexSearchSequence_ListScroll(PokedexSearchWork *wk);
static int PokedexSearchSequence_ButtonAnim(PokedexSearchWork *wk);
static int PokedexSearchSequence_Finish(PokedexSearchWork *wk);
static void PokedexSearchSequence_SetOrder(PokedexSearchWork *wk, u32 row);
static void PokedexSearchSequence_ResetOrder(PokedexSearchWork *wk);
static void PokedexSearchSequence_SetInitial(PokedexSearchWork *wk, u32 row);
static void PokedexSearchSequence_ResetInitial(PokedexSearchWork *wk);
static void PokedexSearchSequence_SetType(PokedexSearchWork *wk, u32 row);
static void PokedexSearchSequence_ResetType(PokedexSearchWork *wk);
static void PokedexSearchSequence_SetColor(PokedexSearchWork *wk, u32 row);
static void PokedexSearchSequence_ResetColor(PokedexSearchWork *wk);
static void PokedexSearchSequence_SetShape(PokedexSearchWork *wk, u32 row);
static void PokedexSearchSequence_ResetShape(PokedexSearchWork *wk);
static int PokedexSearchSequence_SetButtonAnim(PokedexSearchWork *wk, u32 isActor, u32 id, int next);
static int PokedexSearchSequence_SetPageEnd(PokedexSearchWork *wk, int next);
static void PokedexSearchSequence_ToggleShortcut(PokedexSearchWork *wk);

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

BOOL PokedexSearchSequence_Main(PokedexSearchWork *wk) {
    wk->seq = sPokedexSearchSequenceFuncs[wk->seq](wk);
    if (wk->seq == SEQUENCE_END) {
        return FALSE;
    }
    PokedexSearchObj_Update(wk);
    PokedexSearchBmp_Update(wk);
    PokedexCommon_ScrollBGs(2, 6, &wk->scrollTimer);
    return TRUE;
}

static int PokedexSearchSequence_Init(PokedexSearchWork *wk) {
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetDisplayLayout(0);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    if (PokemonDex_GetMode(wk->param->pokedex) == DEX_NATIONAL) {
        wk->param->criteria->regional = 0;
    } else {
        wk->param->criteria->regional = 1;
    }
    PokedexSearchMain_InitVRAM();
    PokedexSearchMain_InitBG();
    PokedexSearchMain_LoadGraphics();
    PokedexSearchMain_InitMessage(wk);
    PokedexSearchBmp_Init(wk);
    PokedexSearchObj_Init(wk);
    PokedexSearchMain_InitBlinkAnim(wk);
    GFL_NetSetIconScreen(TRUE, HEAPID_POKEDEX_SEARCH);
    PokedexSearchMain_InitBGWindowFrame(wk);
    PokedexSearchMain_InitFramePosition(wk);
    PokedexSearchMain_InitPaletteFade(wk);
    PokedexSearchMain_StartFade(wk, 16, 16);
    PokedexSearchMain_LoadLoadingScreen(wk);
    PokedexSearchMain_InitWindow();
    PokedexSearchMain_InitVBlank(wk);
    PokedexSearchMain_InitHBlank(wk);
    wk->page = POKEDEX_SEARCH_NONE;
    PokedexSearchMain_ShapeToListPosition(wk);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_Exit(PokedexSearchWork *wk) {
    if (PokedexSearchMain_UpdateFrameMove(wk) == TRUE || PaletteFade_GetActiveMask(wk->paletteFade) != 0) {
        return SEQUENCE_EXIT;
    }
    PokedexSearchMain_ExitHBlank(wk);
    PokedexSearchMain_ExitVBlank(wk);
    PokedexSearchMain_ExitWindow();
    PokedexSearchMain_FreeLoadingScreen(wk);
    PokedexSearchMain_ExitBGWindowFrame(wk);
    PokedexSearchMain_ExitPaletteFade(wk);
    PokedexSearchMain_ExitBlinkAnim(wk);
    PokedexSearchObj_Exit(wk);
    PokedexSearchBmp_Exit(wk);
    PokedexSearchMain_ExitMessage(wk);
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

static int PokedexSearchSequence_WaitFade(PokedexSearchWork *wk) {
    if (PaletteFade_GetActiveMask(wk->paletteFade) == 0) {
        return wk->buttonNextSequence;
    }
    return SEQUENCE_WAIT_FADE;
}

static int PokedexSearchSequence_MainInit(PokedexSearchWork *wk) {
    if (PaletteFade_GetActiveMask(wk->paletteFade) != 0) {
        return SEQUENCE_MAIN_INIT;
    }
    PokedexSearchMain_SetBlend(TRUE);
    PokedexSearchMain_LoadMainScreen(wk);
    PokedexSearchBmp_PutMain(wk);
    PokedexSearchObj_SetMain(wk);
    PokedexSearchMain_SetMainBGPriority();
    PokedexSearchMain_RequestBGOn(wk);
    if (wk->page == POKEDEX_SEARCH_NONE) {
        PokedexSearchUI_InitCursor(wk, POKEDEX_SEARCH_UI_ORDER);
        GX_SetMasterBrightness(0);
        GXS_SetMasterBrightness(0);
        PokedexSearchMain_StartFrameMove(wk, -8);
        PokedexSearchMain_StartFade(wk, 16, 0);
        return SEQUENCE_MAIN;
    }
    PokedexSearchUI_InitCursor(wk, wk->page);
    return SEQUENCE_MAIN;
}

static int PokedexSearchSequence_MainPage(PokedexSearchWork *wk) {
    if (PokedexSearchMain_UpdateFrameMove(wk) == TRUE || PaletteFade_GetActiveMask(wk->paletteFade) != 0) {
        return SEQUENCE_MAIN;
    }
    switch (PokedexSearchUI_Main(wk)) {
    case POKEDEX_SEARCH_UI_ORDER:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_ORDER,
                                                   PokedexSearchSequence_SetPageEnd(wk, SEQUENCE_ORDER_INIT));
    case POKEDEX_SEARCH_UI_INITIAL:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_INITIAL,
                                                   PokedexSearchSequence_SetPageEnd(wk, SEQUENCE_INITIAL_INIT));
    case POKEDEX_SEARCH_UI_TYPE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_TYPE,
                                                   PokedexSearchSequence_SetPageEnd(wk, SEQUENCE_TYPE_INIT));
    case POKEDEX_SEARCH_UI_COLOR:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_COLOR,
                                                   PokedexSearchSequence_SetPageEnd(wk, SEQUENCE_COLOR_INIT));
    case POKEDEX_SEARCH_UI_SHAPE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_SHAPE,
                                                   PokedexSearchSequence_SetPageEnd(wk, SEQUENCE_SHAPE_INIT));
    case POKEDEX_SEARCH_UI_START:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_START, SEQUENCE_SEARCH);
    case POKEDEX_SEARCH_UI_RESET:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return PokedexSearchSequence_SetButtonAnim(wk, FALSE, POKEDEX_SEARCH_UI_RESET, SEQUENCE_RESET);
    case POKEDEX_SEARCH_UI_SHORTCUT:
        GFL_SoundSEPlay(SEQ_SE_SYS_07);
        PokedexSearchSequence_ToggleShortcut(wk);
        break;
    case POKEDEX_SEARCH_UI_EXIT:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        wk->param->result = POKEDEX_SEARCH_RESULT_CLOSE;
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_EXIT, POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_EXIT, SEQUENCE_FINISH);
    case POKEDEX_SEARCH_UI_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        PokedexSearchMain_ListPositionToShape(wk);
        wk->param->result = POKEDEX_SEARCH_RESULT_CANCEL;
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_FINISH);
    case CURSOR_MOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_MOVED:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSOR_MOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        PokedexSearchMain_ListPositionToShape(wk);
        wk->param->result = POKEDEX_SEARCH_RESULT_CANCEL;
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_FINISH);
    }
    BlinkPaletteAnim_Main(wk->blinkAnim);
    return SEQUENCE_MAIN;
}

static int PokedexSearchSequence_PageEnd(PokedexSearchWork *wk) {
    PokedexSearchMain_ClearPage(wk);
    PokedexSearchObj_SetVisible(wk, POKEDEX_SEARCH_OBJ_SHAPE, FALSE);
    PokedexSearchUI_ExitCursor(wk);
    return wk->nextSequence;
}

static int PokedexSearchSequence_Reset(PokedexSearchWork *wk) {
    PokedexCommon_InitCriteria(wk->param->pokedex, wk->param->criteria);
    PokedexSearchBmp_PutMain(wk);
    PokedexSearchObj_SetVisible(wk, POKEDEX_SEARCH_OBJ_SHAPE, FALSE);
    return SEQUENCE_MAIN;
}

// Searches a step a frame while the progress bar fills, which takes longer
static int PokedexSearchSequence_Search(PokedexSearchWork *wk) {
    u16 count;
    u16 *list;

    if (wk->timer == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_78);
        PokedexSearchMain_ShowLoading(wk);
        PokedexSearchBmp_PutSearching(wk);
        PokedexSearchBmp_ClearInfo(wk);
    }
    if (wk->timer == SEARCH_SOUND_FRAMES) {
        GFL_SoundStop();
    }
    if (wk->timer == 1) {
        PokedexSearchMain_ListPositionToShape(wk);
        wk->engine = PokedexSearchEngine_Create(wk->param->pokedex, wk->param->criteria,
                                                HEAPID_POKEDEX_SEARCH | HEAPID_TAIL_BIT);
        wk->searchDone = FALSE;
    }
    if (wk->timer >= 2 && wk->searchDone == FALSE) {
        wk->searchDone = PokedexSearchEngine_Step(wk->engine, HEAPID_POKEDEX, &count, &list);
        if (wk->searchDone == TRUE) {
            wk->param->count = count;
            wk->param->list = list;
            PokedexSearchEngine_Free(wk->engine);
        }
    }
    if (wk->timer == SEARCH_FRAMES) {
        if (wk->searchDone == TRUE) {
            if (wk->param->count != 0) {
                GFL_SoundSEPlay(SEQ_SE_SYS_84);
                PokedexSearchBmp_PutFound(wk);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                PokedexSearchBmp_PutNotFound(wk);
            }
            wk->timer = 0;
            return SEQUENCE_SEARCH_RESULT;
        }
    } else {
        PokedexSearchObj_MoveLoadingBar(wk, wk->timer);
        wk->timer++;
    }
    return SEQUENCE_SEARCH;
}

static int PokedexSearchSequence_SearchResult(PokedexSearchWork *wk) {
    if (PokedexSearchUI_WaitResult(wk) == TRUE) {
        if (wk->param->count != 0) {
            wk->param->result = POKEDEX_SEARCH_RESULT_FOUND;
            return SEQUENCE_FINISH;
        }
        PokedexSearchMain_HideLoading(wk);
        PokedexSearchBmp_PutInfo(wk);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            CursorMove_SetCursorVisible(wk->cursorMove, FALSE);
        } else {
            CursorMove_SetCursorVisible(wk->cursorMove, TRUE);
        }
        PokedexSearchMain_ShapeToListPosition(wk);
        return SEQUENCE_MAIN;
    }
    return SEQUENCE_SEARCH_RESULT;
}

static int PokedexSearchSequence_OrderInit(PokedexSearchWork *wk) {
    switch (wk->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        wk->page = POKEDEX_SEARCH_PAGE_ORDER;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutOrder(wk);
        PokedexSearchList_InitOrder(wk);
        wk->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(wk->frameList) == FALSE) {
            PokedexSearchObj_SetOrder(wk);
            PokedexSearchMain_LoadOrderScreen(wk);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(wk);
            wk->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_ORDER;
        }
        break;
    }
    return SEQUENCE_ORDER_INIT;
}

static int PokedexSearchSequence_Order(PokedexSearchWork *wk) {
    u32 ret = FrameList_Main(wk->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetOrder(wk, ret);
        }
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(wk);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_ORDER_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_ORDER_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetOrder(wk);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetOrder(wk, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    return SEQUENCE_ORDER;
}

static int PokedexSearchSequence_OrderExit(PokedexSearchWork *wk) {
    PokedexSearchMain_ClearPage(wk);
    PokedexSearchObj_HideList(wk);
    PokedexSearchList_Exit(wk);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_InitialInit(PokedexSearchWork *wk) {
    switch (wk->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        wk->page = POKEDEX_SEARCH_PAGE_INITIAL;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutInitial(wk);
        PokedexSearchList_InitInitial(wk);
        wk->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(wk->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchObj_SetInitial(wk);
            PokedexSearchMain_LoadInitialScreen(wk);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(wk);
            wk->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_INITIAL;
        }
        break;
    }
    return SEQUENCE_INITIAL_INIT;
}

static int PokedexSearchSequence_Initial(PokedexSearchWork *wk) {
    int seq = SEQUENCE_INITIAL;
    u32 ret = FrameList_Main(wk->frameList);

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
            PokedexSearchSequence_SetInitial(wk, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(wk, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_HideMarks(wk);
        PokedexSearchObj_PutItemMark(wk, 0, wk->param->criteria->initial);
        wk->buttonId = BUTTON_NONE;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(wk);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_INITIAL_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_INITIAL_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetInitial(wk);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchSequence_SetInitial(wk, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(wk);
    return seq;
}

static int PokedexSearchSequence_InitialExit(PokedexSearchWork *wk) {
    PokedexSearchMain_ClearPage(wk);
    PokedexSearchObj_HideList(wk);
    PokedexSearchList_Exit(wk);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_TypeInit(PokedexSearchWork *wk) {
    switch (wk->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        wk->page = POKEDEX_SEARCH_PAGE_TYPE;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutType(wk);
        PokedexSearchList_InitType(wk);
        wk->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(wk->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchObj_SetType(wk);
            PokedexSearchMain_LoadTypeScreen(wk);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(wk);
            wk->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_TYPE;
        }
        break;
    }
    return SEQUENCE_TYPE_INIT;
}

static int PokedexSearchSequence_Type(PokedexSearchWork *wk) {
    int seq = SEQUENCE_TYPE;
    u32 ret = FrameList_Main(wk->frameList);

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
            PokedexSearchSequence_SetType(wk, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(wk, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_HideMarks(wk);
        PokedexSearchObj_PutItemMark(wk, 0, PokedexSearchMain_TypeToListPosition(wk, wk->param->criteria->type1));
        PokedexSearchObj_PutItemMark(wk, 1, PokedexSearchMain_TypeToListPosition(wk, wk->param->criteria->type2));
        wk->buttonId = BUTTON_NONE;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(wk);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_TYPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_TYPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetType(wk);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchSequence_SetType(wk, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(wk);
    return seq;
}

static int PokedexSearchSequence_TypeExit(PokedexSearchWork *wk) {
    PokedexSearchMain_ClearPage(wk);
    PokedexSearchObj_HideList(wk);
    PokedexSearchList_Exit(wk);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_ColorInit(PokedexSearchWork *wk) {
    switch (wk->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        wk->page = POKEDEX_SEARCH_PAGE_COLOR;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutColor(wk);
        PokedexSearchList_InitColor(wk);
        wk->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(wk->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchObj_SetColor(wk);
            PokedexSearchMain_LoadColorScreen(wk);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(wk);
            wk->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_COLOR;
        }
        break;
    }
    return SEQUENCE_COLOR_INIT;
}

static int PokedexSearchSequence_Color(PokedexSearchWork *wk) {
    int seq = SEQUENCE_COLOR;
    u32 ret = FrameList_Main(wk->frameList);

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
            PokedexSearchSequence_SetColor(wk, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(wk, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_HideMarks(wk);
        PokedexSearchObj_PutItemMark(wk, 0, wk->param->criteria->color);
        wk->buttonId = BUTTON_NONE;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ListMain(wk);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_COLOR_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_COLOR_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetColor(wk);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchSequence_SetColor(wk, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(wk);
    return seq;
}

static int PokedexSearchSequence_ColorExit(PokedexSearchWork *wk) {
    PokedexSearchMain_ClearPage(wk);
    PokedexSearchObj_HideList(wk);
    PokedexSearchList_Exit(wk);
    return SEQUENCE_MAIN_INIT;
}

static int PokedexSearchSequence_ShapeInit(PokedexSearchWork *wk) {
    switch (wk->initSequence) {
    case POKEDEX_SEARCH_PAGE_INIT_SETUP:
        wk->page = POKEDEX_SEARCH_PAGE_SHAPE;
        PokedexSearchMain_SetBlend(TRUE);
        PokedexSearchBmp_PutShape(wk);
        PokedexSearchList_InitShape(wk);
        wk->initSequence++;
    case POKEDEX_SEARCH_PAGE_INIT_DRAW:
        if (FrameList_Draw(wk->frameList) == FALSE) {
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchObj_SetShape(wk);
            PokedexSearchMain_LoadShapeScreen(wk);
            PokedexSearchMain_SetListBGPriority();
            PokedexSearchMain_RequestBGOn(wk);
            wk->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
            return SEQUENCE_SHAPE;
        }
        break;
    }
    return SEQUENCE_SHAPE_INIT;
}

static int PokedexSearchSequence_Shape(PokedexSearchWork *wk) {
    int seq = SEQUENCE_SHAPE;
    u32 ret = FrameList_Main(wk->frameList);

    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_SetShape(wk, ret);
        }
        break;
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexSearchObj_SetPageButtons(wk, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_UP;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        wk->buttonId = POKEDEX_SEARCH_OBJ_PAGE_DOWN;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_UP, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_UP, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_PAGE_DOWN, POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS);
        return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_PAGE_DOWN, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexSearchObj_PutShapeIcons(wk);
        PokedexSearchObj_HideMarks(wk);
        PokedexSearchObj_PutShapeItemMark(wk);
        wk->buttonId = BUTTON_NONE;
        wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_BUTTON;
        wk->nextSequence = seq;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE:
        ret = PokedexSearchUI_ShapeListMain(wk);
        switch (ret) {
        case POKEDEX_SEARCH_UI_LIST_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_SHAPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_RETURN, POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS);
            return PokedexSearchSequence_SetButtonAnim(wk, TRUE, POKEDEX_SEARCH_OBJ_RETURN, SEQUENCE_SHAPE_EXIT);
        case POKEDEX_SEARCH_UI_LIST_RESET:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchSequence_ResetShape(wk);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            PokedexSearchSequence_SetShape(wk, ret - POKEDEX_SEARCH_UI_LIST_ROW);
            break;
        }
        break;
    }
    PokedexSearchObj_UpdateScrollBar(wk);
    return seq;
}

static int PokedexSearchSequence_ShapeExit(PokedexSearchWork *wk) {
    PokedexSearchMain_ClearPage(wk);
    PokedexSearchObj_HideList(wk);
    PokedexSearchList_Exit(wk);
    return SEQUENCE_MAIN_INIT;
}

// Waits for the list's jump or page scroll, and for the page button's animation
static int PokedexSearchSequence_ListScroll(PokedexSearchWork *wk) {
    switch (wk->subSequence) {
    case POKEDEX_SEARCH_SCROLL_WAIT_LIST:
        if (FrameList_Main(wk->frameList) == FRAMELIST_NONE) {
            wk->subSequence++;
        }
        break;
    case POKEDEX_SEARCH_SCROLL_WAIT_BUTTON:
        if (wk->buttonId == BUTTON_NONE || PokedexSearchObj_IsAnimPlaying(wk, wk->buttonId) == FALSE) {
            wk->subSequence = POKEDEX_SEARCH_SCROLL_WAIT_LIST;
            PokedexSearchObj_SetPageButtons(wk, FALSE);
            return wk->nextSequence;
        }
        break;
    }
    return SEQUENCE_LIST_SCROLL;
}

// Flashes the cursor's position twice, or waits for a button's animation
static int PokedexSearchSequence_ButtonAnim(PokedexSearchWork *wk) {
    if (wk->buttonIsActor == FALSE) {
        switch (wk->buttonSequence) {
        case POKEDEX_SEARCH_BUTTON_ANIM_OFF_FIRST:
        case POKEDEX_SEARCH_BUTTON_ANIM_OFF_SECOND:
            if (wk->buttonTimer == 0) {
                PokedexSearchUI_SetCursorPalette(wk, wk->buttonId, POKEDEX_SEARCH_UI_PALETTE_OFF);
                wk->buttonTimer = 4;
                wk->buttonSequence++;
            } else {
                wk->buttonTimer--;
            }
            break;
        case POKEDEX_SEARCH_BUTTON_ANIM_PRESSED_FIRST:
        case POKEDEX_SEARCH_BUTTON_ANIM_PRESSED_SECOND:
            if (wk->buttonTimer == 0) {
                PokedexSearchUI_SetCursorPalette(wk, wk->buttonId, POKEDEX_SEARCH_UI_PALETTE_PRESSED);
                wk->buttonTimer = 4;
                wk->buttonSequence++;
            } else {
                wk->buttonTimer--;
            }
            break;
        case POKEDEX_SEARCH_BUTTON_ANIM_RESTORE:
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                PokedexSearchUI_SetCursorPalette(wk, wk->buttonId, POKEDEX_SEARCH_UI_PALETTE_OFF);
            } else {
                PokedexSearchUI_SetCursorPalette(wk, wk->buttonId, POKEDEX_SEARCH_UI_PALETTE_ON);
            }
            return wk->buttonNextSequence;
        }
    } else {
        if (PokedexSearchObj_IsAnimPlaying(wk, wk->buttonId) == FALSE) {
            if (wk->frameList != NULL) {
                PokedexSearchObj_SetPageButtons(wk, FALSE);
            }
            return wk->buttonNextSequence;
        }
    }
    return SEQUENCE_BUTTON_ANIM;
}

static int PokedexSearchSequence_Finish(PokedexSearchWork *wk) {
    PokedexSearchUI_ExitCursor(wk);
    PokedexSearchMain_StartFrameMove(wk, 8);
    PokedexSearchMain_StartFade(wk, 0, 16);
    return SEQUENCE_EXIT;
}

static void PokedexSearchSequence_SetOrder(PokedexSearchWork *wk, u32 row) {
    wk->param->criteria->order = row;
    FrameList_SetCursor(wk->frameList, row);
    PokedexSearchBmp_PutOrderValue(wk);
    PokedexSearchObj_PutRowMark(wk, row, TRUE);
}

static void PokedexSearchSequence_ResetOrder(PokedexSearchWork *wk) {
    wk->param->criteria->order = 0;
    PokedexSearchBmp_PutOrderValue(wk);
    PokedexSearchObj_PutRowMark(wk, 0, TRUE);
}

// Chooses the row's initial, or none if it was the one chosen
static void PokedexSearchSequence_SetInitial(PokedexSearchWork *wk, u32 row) {
    u32 item = row + FrameList_GetScroll(wk->frameList);

    if (wk->param->criteria->initial == item) {
        wk->param->criteria->initial = POKEDEX_SEARCH_NONE;
        PokedexSearchObj_PutRowMark(wk, row, FALSE);
    } else {
        wk->param->criteria->initial = item;
        PokedexSearchObj_PutRowMark(wk, row, TRUE);
    }
    FrameList_SetCursor(wk->frameList, row);
    PokedexSearchBmp_PutInitialValue(wk);
}

static void PokedexSearchSequence_ResetInitial(PokedexSearchWork *wk) {
    wk->param->criteria->initial = POKEDEX_SEARCH_NONE;
    PokedexSearchBmp_PutInitialValue(wk);
    PokedexSearchObj_HideMarks(wk);
}

// Chooses the row's type as the first or the second, dropping the first for a third, or drops it if it was chosen
static void PokedexSearchSequence_SetType(PokedexSearchWork *wk, u32 row) {
    u32 type = PokedexSearchMain_ListPositionToType(wk, row + FrameList_GetScroll(wk->frameList));

    if (wk->param->criteria->type1 == POKEDEX_SEARCH_NONE) {
        wk->param->criteria->type1 = type;
    } else if (wk->param->criteria->type2 == POKEDEX_SEARCH_NONE) {
        if (wk->param->criteria->type1 == type) {
            wk->param->criteria->type1 = POKEDEX_SEARCH_NONE;
        } else {
            wk->param->criteria->type2 = type;
        }
    } else if (wk->param->criteria->type1 == type) {
        wk->param->criteria->type1 = wk->param->criteria->type2;
        wk->param->criteria->type2 = POKEDEX_SEARCH_NONE;
    } else if (wk->param->criteria->type2 == type) {
        wk->param->criteria->type2 = POKEDEX_SEARCH_NONE;
    } else {
        wk->param->criteria->type1 = wk->param->criteria->type2;
        wk->param->criteria->type2 = type;
    }
    FrameList_SetCursor(wk->frameList, row);
    PokedexSearchBmp_PutTypeValue(wk);
    PokedexSearchObj_PutTypeMarks(wk, wk->param->criteria->type1, wk->param->criteria->type2);
}

static void PokedexSearchSequence_ResetType(PokedexSearchWork *wk) {
    wk->param->criteria->type1 = POKEDEX_SEARCH_NONE;
    wk->param->criteria->type2 = POKEDEX_SEARCH_NONE;
    PokedexSearchBmp_PutTypeValue(wk);
    PokedexSearchObj_HideMarks(wk);
}

static void PokedexSearchSequence_SetColor(PokedexSearchWork *wk, u32 row) {
    u32 item = row + FrameList_GetScroll(wk->frameList);

    if (wk->param->criteria->color == item) {
        wk->param->criteria->color = POKEDEX_SEARCH_NONE;
        PokedexSearchObj_PutRowMark(wk, row, FALSE);
    } else {
        wk->param->criteria->color = item;
        PokedexSearchObj_PutRowMark(wk, row, TRUE);
    }
    FrameList_SetCursor(wk->frameList, row);
    PokedexSearchBmp_PutColorValue(wk);
}

static void PokedexSearchSequence_ResetColor(PokedexSearchWork *wk) {
    wk->param->criteria->color = POKEDEX_SEARCH_NONE;
    PokedexSearchBmp_PutColorValue(wk);
    PokedexSearchObj_HideMarks(wk);
}

static void PokedexSearchSequence_SetShape(PokedexSearchWork *wk, u32 row) {
    u32 item = row + FrameList_GetScroll(wk->frameList);

    if (wk->param->criteria->shape == item) {
        wk->param->criteria->shape = POKEDEX_SEARCH_NONE;
        PokedexSearchObj_PutShapeRowMark(wk, row, FALSE);
    } else {
        wk->param->criteria->shape = item;
        PokedexSearchObj_PutShapeRowMark(wk, row, TRUE);
    }
    FrameList_SetCursor(wk->frameList, row);
    PokedexSearchObj_PutShape(wk);
}

static void PokedexSearchSequence_ResetShape(PokedexSearchWork *wk) {
    wk->param->criteria->shape = POKEDEX_SEARCH_NONE;
    PokedexSearchObj_PutShape(wk);
    PokedexSearchObj_HideMarks(wk);
}

static int PokedexSearchSequence_SetButtonAnim(PokedexSearchWork *wk, u32 isActor, u32 id, int next) {
    wk->buttonIsActor = isActor;
    wk->buttonId = id;
    wk->buttonSequence = POKEDEX_SEARCH_BUTTON_ANIM_OFF_FIRST;
    wk->buttonTimer = 0;
    wk->buttonNextSequence = next;
    return SEQUENCE_BUTTON_ANIM;
}

static int PokedexSearchSequence_SetPageEnd(PokedexSearchWork *wk, int next) {
    wk->initSequence = POKEDEX_SEARCH_PAGE_INIT_SETUP;
    wk->nextSequence = next;
    return SEQUENCE_PAGE_END;
}

static void PokedexSearchSequence_ToggleShortcut(PokedexSearchWork *wk) {
    if (GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_POKEDEX_SEARCH) == TRUE) {
        GameData_SetKeyItemRegistration(wk->param->gameData, SHORTCUT_POKEDEX_SEARCH, FALSE);
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_OFF);
    } else {
        GameData_SetKeyItemRegistration(wk->param->gameData, SHORTCUT_POKEDEX_SEARCH, TRUE);
        PokedexSearchObj_SetAnim(wk, POKEDEX_SEARCH_OBJ_SHORTCUT, POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_ON);
    }
}
