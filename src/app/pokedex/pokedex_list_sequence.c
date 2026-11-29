#include "types.h"
#include "app/pokedex/pokedex_common.h"
#include "app/pokedex/pokedex_list_bmp.h"
#include "app/pokedex/pokedex_list_main.h"
#include "app/pokedex/pokedex_list_obj.h"
#include "app/pokedex/pokedex_list_sequence.h"
#include "app/pokedex/pokedex_list_ui.h"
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
#include "system/ui/ui_palette_anim.h"

// The sequences of the Pokédex's list. The ROM doesn't name this file; pokedex_list_seq.c is a guess after the search
// screen's pokedex_search_seq.c

enum {
    SEQUENCE_INIT,
    SEQUENCE_EXIT,
    SEQUENCE_WAIT_FADE,
    SEQUENCE_START,
    SEQUENCE_LIST,
    SEQUENCE_LIST_SCROLL,
    SEQUENCE_BUTTON_ANIM,
    SEQUENCE_DECIDE,
    SEQUENCE_FINISH,
    SEQUENCE_END,
};

// No button to wait for while the list jumps
#define BUTTON_NONE POKEDEX_LIST_OBJ_COUNT

// The steps of the start: drawing the list, the fade in and the slide of the touch bar
enum {
    START_STEP_DRAW,
    START_STEP_FADE,
    START_STEP_SLIDE,
};

// The steps of the wait after a scroll: for the list to stop and for the button's animation
enum {
    LIST_SCROLL_STEP_WAIT_LIST,
    LIST_SCROLL_STEP_WAIT_BUTTON,
};

// The steps of the flashes of the row that was chosen
enum {
    DECIDE_STEP_FLASH_1_ON,
    DECIDE_STEP_FLASH_1_OFF,
    DECIDE_STEP_FLASH_2_ON,
    DECIDE_STEP_FLASH_2_OFF,
    DECIDE_STEP_END,
};

typedef int (*PokedexListSequenceFunction)(PokedexListWork *wk);

static int PokedexListSequence_Init(PokedexListWork *wk);
static int PokedexListSequence_Exit(PokedexListWork *wk);
static int PokedexListSequence_WaitFade(PokedexListWork *wk);
static int PokedexListSequence_Start(PokedexListWork *wk);
static int PokedexListSequence_List(PokedexListWork *wk);
static int PokedexListSequence_ListScroll(PokedexListWork *wk);
static int PokedexListSequence_ButtonAnim(PokedexListWork *wk);
static int PokedexListSequence_Decide(PokedexListWork *wk);
static int PokedexListSequence_Finish(PokedexListWork *wk);
static void PokedexListSequence_InitFade(PokedexListWork *wk);
static int PokedexListSequence_SetButtonAnim(PokedexListWork *wk, u32 id, u32 anm, int next);
static BOOL PokedexListSequence_IsItemKnown(PokedexListWork *wk, u32 index);
static void PokedexListSequence_SaveLastSpecies(PokedexListWork *wk, u32 index);
static int PokedexListSequence_SetDecide(PokedexListWork *wk, u32 index);
static void PokedexListSequence_ToggleShortcut(PokedexListWork *wk);

static const PokedexListSequenceFunction sPokedexListSequenceFuncs[] = {
    PokedexListSequence_Init,       PokedexListSequence_Exit,   PokedexListSequence_WaitFade,
    PokedexListSequence_Start,      PokedexListSequence_List,   PokedexListSequence_ListScroll,
    PokedexListSequence_ButtonAnim, PokedexListSequence_Decide, PokedexListSequence_Finish,
};

BOOL PokedexListSequence_Main(PokedexListWork *wk) {
    wk->seq = sPokedexListSequenceFuncs[wk->seq](wk);
    if (wk->seq == SEQUENCE_END) {
        return FALSE;
    }
    PokedexListObj_Update(wk);
    PokedexListBmp_Update(wk);
    PokedexCommon_ScrollBGs(3, 7, &wk->scrollTimer);
    return TRUE;
}

static int PokedexListSequence_Init(PokedexListWork *wk) {
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetDisplayLayout(0);
    PokedexListMain_InitPaletteFade(wk);
    PokedexListMain_InitVRAM();
    PokedexListMain_InitBG();
    PokedexListMain_LoadGraphics();
    PokedexListMain_InitMessage(wk);
    PokedexListBmp_Init(wk);
    PokedexListObj_Init(wk);
    PokedexListMain_LoadRegionalNumbers(wk);
    PokedexListMain_InitList(wk);
    if (wk->param->searched == FALSE) {
        PokedexListBmp_PutCounts(wk);
    } else {
        PokedexListBmp_PutSearchCount(wk);
    }
    GFL_NetSetIconScreen(TRUE, HEAPID_POKEDEX_LIST);
    PokedexListMain_SetBlend();
    PokedexListMain_InitWindow();
    PokedexListMain_InitFramePosition(wk);
    PokedexListMain_InitVBlank(wk);
    PokedexListMain_InitHBlank(wk);
    return SEQUENCE_START;
}

static int PokedexListSequence_Exit(PokedexListWork *wk) {
    if (PokedexListMain_UpdateFrameMove(wk) == TRUE || PaletteFade_GetActiveMask(wk->paletteFade) != 0) {
        return SEQUENCE_EXIT;
    }
    PokedexListMain_ExitHBlank(wk);
    PokedexListMain_ExitVBlank(wk);
    PokedexListMain_ExitWindow();
    PokedexListMain_ExitList(wk);
    PokedexListMain_FreeRegionalNumbers(wk);
    PokedexListObj_Exit(wk);
    PokedexListBmp_Exit(wk);
    PokedexListMain_ExitMessage(wk);
    PokedexListMain_ExitBG();
    PokedexListMain_ExitPaletteFade(wk);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return SEQUENCE_END;
}

static int PokedexListSequence_WaitFade(PokedexListWork *wk) {
    if (PaletteFade_GetActiveMask(wk->paletteFade) == 0) {
        return wk->fadeNextSequence;
    }
    return SEQUENCE_WAIT_FADE;
}

// Draws the list, then fades in while the touch bar slides in
static int PokedexListSequence_Start(PokedexListWork *wk) {
    switch (wk->initSequence) {
    case START_STEP_DRAW:
        if (FrameList_Draw(wk->frameList) == FALSE) {
            PokedexListObj_SetPageButtons(wk, FALSE);
            PokedexListObj_UpdateScrollBar(wk);
            PokedexListObj_SaveIcons(wk);
            PokedexListSequence_InitFade(wk);
            wk->initSequence++;
        }
        break;
    case START_STEP_FADE:
        if (PaletteFade_GetActiveMask(wk->paletteFade) == 0) {
            GX_SetMasterBrightness(0);
            GXS_SetMasterBrightness(0);
            PokedexListMain_StartFade(wk, 16, 0);
            PokedexListMain_StartFrameMove(wk, -8);
            wk->initSequence++;
        }
        break;
    case START_STEP_SLIDE:
        if (PokedexListMain_UpdateFrameMove(wk) == FALSE && PaletteFade_GetActiveMask(wk->paletteFade) == 0) {
            wk->initSequence = START_STEP_DRAW;
            return SEQUENCE_LIST;
        }
        break;
    }
    return SEQUENCE_START;
}

static int PokedexListSequence_List(PokedexListWork *wk) {
    int seq = SEQUENCE_LIST;
    u32 ret = FrameList_Main(wk->frameList);

    switch (ret) {
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexListObj_SetPageButtons(wk, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexListObj_SetAnim(wk, POKEDEX_LIST_OBJ_PAGE_UP, POKEDEX_LIST_PAGE_UP_ANIM_PRESSED);
        wk->buttonId = POKEDEX_LIST_OBJ_PAGE_UP;
        wk->subSequence = 0;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexListObj_SetAnim(wk, POKEDEX_LIST_OBJ_PAGE_DOWN, POKEDEX_LIST_PAGE_DOWN_ANIM_PRESSED);
        wk->buttonId = POKEDEX_LIST_OBJ_PAGE_DOWN;
        wk->subSequence = 0;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_PAGE_UP, 12, seq);
    case FRAMELIST_CURSOR_BOTTOM:
        return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_PAGE_DOWN, 13, seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexListObj_HideSavedIcons(wk);
        wk->buttonId = BUTTON_NONE;
        wk->subSequence = 1;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE: {
        BOOL touch = GCTX_HIDIsUsingTouch();
        int ui = PokedexListUI_Main(wk);

        switch (ui) {
        case POKEDEX_LIST_UI_MON: {
            u32 index = FrameList_GetSelected(wk->frameList);

            if (PokedexListSequence_IsItemKnown(wk, index) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                return PokedexListSequence_SetDecide(wk, index);
            }
            GCTX_HIDSetUsingTouch(touch);
            break;
        }
        case POKEDEX_LIST_UI_ROW:
        case POKEDEX_LIST_UI_ROW + 1:
        case POKEDEX_LIST_UI_ROW + 2:
        case POKEDEX_LIST_UI_ROW + 3:
        case POKEDEX_LIST_UI_ROW + 4:
        case POKEDEX_LIST_UI_ROW + 5:
        case POKEDEX_LIST_UI_ROW + 6: {
            u32 index = FrameList_GetScroll(wk->frameList) + ui - POKEDEX_LIST_UI_ROW;

            if (PokedexListSequence_IsItemKnown(wk, index) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                FrameList_SetCursor(wk->frameList, ui - POKEDEX_LIST_UI_ROW);
                return PokedexListSequence_SetDecide(wk, index);
            }
            break;
        }
        case POKEDEX_LIST_UI_START:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            wk->param->result = POKEDEX_LIST_RESULT_SEARCH;
            PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_START, 4, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_SELECT:
            // The next of the Pokédexes that the player has
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            if (PokemonDex_GetMode(wk->param->pokedex) != DEX_NATIONAL) {
                if (PokemonDex_IsNationalObtained(wk->param->pokedex) == TRUE) {
                    PokemonDex_SetMode(wk->param->pokedex, DEX_NATIONAL);
                    wk->param->result = POKEDEX_LIST_RESULT_RELOAD;
                    PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
                    PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_NATIONAL, 14, SEQUENCE_FINISH);
                } else {
                    wk->param->result = POKEDEX_LIST_RESULT_HABITAT;
                    PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
                    PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 14, SEQUENCE_FINISH);
                    PokemonDex_SetMode(wk->param->pokedex, DEX_HABITAT);
                }
            } else {
                wk->param->result = POKEDEX_LIST_RESULT_HABITAT;
                PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
                PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 14, SEQUENCE_FINISH);
                PokemonDex_SetMode(wk->param->pokedex, DEX_HABITAT);
            }
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_SELECT, 5, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_UNOVA:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            PokemonDex_SetMode(wk->param->pokedex, DEX_REGIONAL);
            wk->param->result = POKEDEX_LIST_RESULT_RELOAD;
            PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_UNOVA, 42, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_NATIONAL:
            // Without the National Pokédex its button is Unova's, and the next is the habitat list's
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            if (PokemonDex_IsNationalObtained(wk->param->pokedex) == TRUE) {
                PokemonDex_SetMode(wk->param->pokedex, DEX_NATIONAL);
                wk->param->result = POKEDEX_LIST_RESULT_RELOAD;
                PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            } else {
                wk->param->result = POKEDEX_LIST_RESULT_HABITAT;
                PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
                PokemonDex_SetMode(wk->param->pokedex, DEX_HABITAT);
            }
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_NATIONAL, 42, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_HABITAT:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            wk->param->result = POKEDEX_LIST_RESULT_HABITAT;
            PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            PokemonDex_SetMode(wk->param->pokedex, DEX_HABITAT);
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_HABITAT, 42, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_SHORTCUT:
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            PokedexListSequence_ToggleShortcut(wk);
            break;
        case POKEDEX_LIST_UI_EXIT:
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            wk->param->result = POKEDEX_LIST_RESULT_CLOSE;
            PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_EXIT, 8, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            wk->param->result = POKEDEX_LIST_RESULT_BACK;
            PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_RETURN, 9, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            wk->param->result = POKEDEX_LIST_RESULT_BACK;
            PokedexListSequence_SaveLastSpecies(wk, FrameList_GetSelected(wk->frameList));
            return PokedexListSequence_SetButtonAnim(wk, POKEDEX_LIST_OBJ_RETURN, 9, SEQUENCE_FINISH);
        }
        break;
    }
    default: {
        u32 index = FrameList_GetSelected(wk->frameList);

        PokedexListObj_SetPageButtons(wk, FALSE);
        if (PokedexListSequence_IsItemKnown(wk, index) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return PokedexListSequence_SetDecide(wk, index);
        }
        break;
    }
    }
    PokedexListObj_UpdateScrollBar(wk);
    PokedexListObj_SaveIcons(wk);
    return seq;
}

// Waits for the list to stop, then for the page button's animation
static int PokedexListSequence_ListScroll(PokedexListWork *wk) {
    switch (wk->subSequence) {
    case LIST_SCROLL_STEP_WAIT_LIST:
        if (FrameList_Main(wk->frameList) == FRAMELIST_NONE) {
            wk->subSequence++;
        }
        break;
    case LIST_SCROLL_STEP_WAIT_BUTTON:
        if (wk->buttonId == BUTTON_NONE || PokedexListObj_IsAnimPlaying(wk, wk->buttonId) == FALSE) {
            wk->subSequence = 0;
            PokedexListObj_SetPageButtons(wk, FALSE);
            return SEQUENCE_LIST;
        }
        break;
    }
    return SEQUENCE_LIST_SCROLL;
}

static int PokedexListSequence_ButtonAnim(PokedexListWork *wk) {
    if (PokedexListObj_IsAnimPlaying(wk, wk->buttonId) == FALSE) {
        PokedexListObj_SetPageButtons(wk, FALSE);
        return wk->buttonNextSequence;
    }
    return SEQUENCE_BUTTON_ANIM;
}

// Flashes the cursor's row twice
static int PokedexListSequence_Decide(PokedexListWork *wk) {
    switch (wk->decideSequence) {
    case DECIDE_STEP_FLASH_1_ON:
    case DECIDE_STEP_FLASH_2_ON:
        if (wk->decideTimer == 0) {
            FrameList_SetRowPalette(wk->frameList, (u16)FrameList_GetCursor(wk->frameList), 1);
            wk->decideTimer = 4;
            wk->decideSequence++;
        } else {
            wk->decideTimer--;
        }
        break;
    case DECIDE_STEP_FLASH_1_OFF:
    case DECIDE_STEP_FLASH_2_OFF:
        if (wk->decideTimer == 0) {
            FrameList_SetRowPalette(wk->frameList, (u16)FrameList_GetCursor(wk->frameList), 2);
            GFL_BGSystemQueueScriptLoad(2);
            wk->decideTimer = 4;
            wk->decideSequence++;
        } else {
            wk->decideTimer--;
        }
        break;
    case DECIDE_STEP_END:
        if (wk->decideTimer == 0) {
            wk->decideSequence = DECIDE_STEP_FLASH_1_ON;
            return SEQUENCE_FINISH;
        } else {
            wk->decideTimer--;
        }
        break;
    }
    return SEQUENCE_DECIDE;
}

static int PokedexListSequence_Finish(PokedexListWork *wk) {
    PokedexListObj_StopBlink(wk, TRUE);
    PokedexListMain_StartFade(wk, 0, 16);
    PokedexListMain_StartFrameMove(wk, 8);
    return SEQUENCE_EXIT;
}

// Takes the colors that the fades start from, and blacks them out
static void PokedexListSequence_InitFade(PokedexListWork *wk) {
    PaletteFade_LoadFromVRAM(wk->paletteFade, PALFADE_BUFFER_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(wk->paletteFade, PALFADE_BUFFER_SUB_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(wk->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0, 0x200);
    PaletteFade_LoadFromVRAM(wk->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0, 0x200);
    PokedexListMain_StartFade(wk, 16, 16);
}

static int PokedexListSequence_SetButtonAnim(PokedexListWork *wk, u32 id, u32 anm, int next) {
    PokedexListObj_SetAnim(wk, id, anm);
    wk->buttonId = id;
    wk->buttonNextSequence = next;
    return SEQUENCE_BUTTON_ANIM;
}

// Whether a list item's species is seen
static BOOL PokedexListSequence_IsItemKnown(PokedexListWork *wk, u32 index) {
    if ((FrameList_GetValue(wk->frameList, index) & POKEDEX_LIST_ITEM_STATE_MASK) >> POKEDEX_LIST_ITEM_STATE_SHIFT !=
        0) {
        return TRUE;
    }
    return FALSE;
}

// The species that the list is on when the Pokédex opens again
static void PokedexListSequence_SaveLastSpecies(PokedexListWork *wk, u32 index) {
    if (PokedexListSequence_IsItemKnown(wk, index) == TRUE) {
        PokemonDex_SetLastSpecies(wk->param->pokedex, FrameList_GetValue(wk->frameList, index));
    }
}

static int PokedexListSequence_SetDecide(PokedexListWork *wk, u32 index) {
    PokedexListSequence_SaveLastSpecies(wk, index);
    wk->param->result = POKEDEX_LIST_RESULT_DETAIL;
    return SEQUENCE_DECIDE;
}

static void PokedexListSequence_ToggleShortcut(PokedexListWork *wk) {
    if (GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_POKEDEX_LIST) == TRUE) {
        GameData_SetKeyItemRegistration(wk->param->gameData, SHORTCUT_POKEDEX_LIST, FALSE);
        PokedexListObj_SetAnim(wk, POKEDEX_LIST_OBJ_SHORTCUT, 6);
    } else {
        GameData_SetKeyItemRegistration(wk->param->gameData, SHORTCUT_POKEDEX_LIST, TRUE);
        PokedexListObj_SetAnim(wk, POKEDEX_LIST_OBJ_SHORTCUT, 7);
    }
}
