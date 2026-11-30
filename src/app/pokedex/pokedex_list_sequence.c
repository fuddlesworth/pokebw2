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

typedef int (*PokedexListSequenceFunction)(PokedexListWork *work);

static int PokedexListSequence_Init(PokedexListWork *work);
static int PokedexListSequence_Exit(PokedexListWork *work);
static int PokedexListSequence_WaitFade(PokedexListWork *work);
static int PokedexListSequence_Start(PokedexListWork *work);
static int PokedexListSequence_List(PokedexListWork *work);
static int PokedexListSequence_ListScroll(PokedexListWork *work);
static int PokedexListSequence_ButtonAnim(PokedexListWork *work);
static int PokedexListSequence_Decide(PokedexListWork *work);
static int PokedexListSequence_Finish(PokedexListWork *work);
static void PokedexListSequence_InitFade(PokedexListWork *work);
static int PokedexListSequence_SetButtonAnim(PokedexListWork *work, u32 id, u32 anm, int next);
static BOOL PokedexListSequence_IsItemKnown(PokedexListWork *work, u32 index);
static void PokedexListSequence_SaveLastSpecies(PokedexListWork *work, u32 index);
static int PokedexListSequence_SetDecide(PokedexListWork *work, u32 index);
static void PokedexListSequence_ToggleShortcut(PokedexListWork *work);

static const PokedexListSequenceFunction sPokedexListSequenceFuncs[] = {
    PokedexListSequence_Init,       PokedexListSequence_Exit,   PokedexListSequence_WaitFade,
    PokedexListSequence_Start,      PokedexListSequence_List,   PokedexListSequence_ListScroll,
    PokedexListSequence_ButtonAnim, PokedexListSequence_Decide, PokedexListSequence_Finish,
};

BOOL PokedexListSequence_Main(PokedexListWork *work) {
    work->seq = sPokedexListSequenceFuncs[work->seq](work);
    if (work->seq == SEQUENCE_END) {
        return FALSE;
    }
    PokedexListObj_Update(work);
    PokedexListBmp_Update(work);
    PokedexCommon_ScrollBGs(3, 7, &work->scrollTimer);
    return TRUE;
}

static int PokedexListSequence_Init(PokedexListWork *work) {
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetDisplayLayout(0);
    PokedexListMain_InitPaletteFade(work);
    PokedexListMain_InitVRAM();
    PokedexListMain_InitBG();
    PokedexListMain_LoadGraphics();
    PokedexListMain_InitMessage(work);
    PokedexListBmp_Init(work);
    PokedexListObj_Init(work);
    PokedexListMain_LoadRegionalNumbers(work);
    PokedexListMain_InitList(work);
    if (work->param->searched == FALSE) {
        PokedexListBmp_PutCounts(work);
    } else {
        PokedexListBmp_PutSearchCount(work);
    }
    GFL_NetSetIconScreen(TRUE, HEAPID_POKEDEX_LIST);
    PokedexListMain_SetBlend();
    PokedexListMain_InitWindow();
    PokedexListMain_InitFramePosition(work);
    PokedexListMain_InitVBlank(work);
    PokedexListMain_InitHBlank(work);
    return SEQUENCE_START;
}

static int PokedexListSequence_Exit(PokedexListWork *work) {
    if (PokedexListMain_UpdateFrameMove(work) == TRUE || PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return SEQUENCE_EXIT;
    }
    PokedexListMain_ExitHBlank(work);
    PokedexListMain_ExitVBlank(work);
    PokedexListMain_ExitWindow();
    PokedexListMain_ExitList(work);
    PokedexListMain_FreeRegionalNumbers(work);
    PokedexListObj_Exit(work);
    PokedexListBmp_Exit(work);
    PokedexListMain_ExitMessage(work);
    PokedexListMain_ExitBG();
    PokedexListMain_ExitPaletteFade(work);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return SEQUENCE_END;
}

static int PokedexListSequence_WaitFade(PokedexListWork *work) {
    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        return work->fadeNextSequence;
    }
    return SEQUENCE_WAIT_FADE;
}

// Draws the list, then fades in while the touch bar slides in
static int PokedexListSequence_Start(PokedexListWork *work) {
    switch (work->initSequence) {
    case START_STEP_DRAW:
        if (FrameList_Draw(work->frameList) == FALSE) {
            PokedexListObj_SetPageButtons(work, FALSE);
            PokedexListObj_UpdateScrollBar(work);
            PokedexListObj_SaveIcons(work);
            PokedexListSequence_InitFade(work);
            work->initSequence++;
        }
        break;
    case START_STEP_FADE:
        if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
            GX_SetMasterBrightness(0);
            GXS_SetMasterBrightness(0);
            PokedexListMain_StartFade(work, 16, 0);
            PokedexListMain_StartFrameMove(work, -8);
            work->initSequence++;
        }
        break;
    case START_STEP_SLIDE:
        if (PokedexListMain_UpdateFrameMove(work) == FALSE && PaletteFade_GetActiveMask(work->paletteFade) == 0) {
            work->initSequence = START_STEP_DRAW;
            return SEQUENCE_LIST;
        }
        break;
    }
    return SEQUENCE_START;
}

static int PokedexListSequence_List(PokedexListWork *work) {
    int seq = SEQUENCE_LIST;
    u32 ret = FrameList_Main(work->frameList);

    switch (ret) {
    case FRAMELIST_CURSOR_SHOWN:
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        PokedexListObj_SetPageButtons(work, FALSE);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexListObj_SetAnim(work, POKEDEX_LIST_OBJ_PAGE_UP, POKEDEX_LIST_PAGE_UP_ANIM_PRESSED);
        work->buttonId = POKEDEX_LIST_OBJ_PAGE_UP;
        work->subSequence = 0;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexListObj_SetAnim(work, POKEDEX_LIST_OBJ_PAGE_DOWN, POKEDEX_LIST_PAGE_DOWN_ANIM_PRESSED);
        work->buttonId = POKEDEX_LIST_OBJ_PAGE_DOWN;
        work->subSequence = 0;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_CURSOR_TOP:
        return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_PAGE_UP, POKEDEX_LIST_PAGE_UP_ANIM_PRESSED,
                                                 seq);
    case FRAMELIST_CURSOR_BOTTOM:
        return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_PAGE_DOWN, POKEDEX_LIST_PAGE_DOWN_ANIM_PRESSED,
                                                 seq);
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexListObj_HideSavedIcons(work);
        work->buttonId = BUTTON_NONE;
        work->subSequence = 1;
        seq = SEQUENCE_LIST_SCROLL;
        break;
    case FRAMELIST_NONE: {
        BOOL touch = GCTX_HIDIsUsingTouch();
        int ui = PokedexListUI_Main(work);

        switch (ui) {
        case POKEDEX_LIST_UI_MON: {
            u32 index = FrameList_GetSelected(work->frameList);

            if (PokedexListSequence_IsItemKnown(work, index) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                return PokedexListSequence_SetDecide(work, index);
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
            u32 index = FrameList_GetScroll(work->frameList) + ui - POKEDEX_LIST_UI_ROW;

            if (PokedexListSequence_IsItemKnown(work, index) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                FrameList_SetCursor(work->frameList, ui - POKEDEX_LIST_UI_ROW);
                return PokedexListSequence_SetDecide(work, index);
            }
            break;
        }
        case POKEDEX_LIST_UI_START:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->param->result = POKEDEX_LIST_RESULT_SEARCH;
            PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_START, 4, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_SELECT:
            // The next of the Pokédexes that the player has
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            if (PokemonDex_GetMode(work->param->pokedex) != DEX_NATIONAL) {
                if (PokemonDex_IsNationalObtained(work->param->pokedex) == TRUE) {
                    PokemonDex_SetMode(work->param->pokedex, DEX_NATIONAL);
                    work->param->result = POKEDEX_LIST_RESULT_RELOAD;
                    PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
                    PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_NATIONAL, 14, SEQUENCE_FINISH);
                } else {
                    work->param->result = POKEDEX_LIST_RESULT_HABITAT;
                    PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
                    PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 14, SEQUENCE_FINISH);
                    PokemonDex_SetMode(work->param->pokedex, DEX_HABITAT);
                }
            } else {
                work->param->result = POKEDEX_LIST_RESULT_HABITAT;
                PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
                PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 14, SEQUENCE_FINISH);
                PokemonDex_SetMode(work->param->pokedex, DEX_HABITAT);
            }
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_SELECT, 5, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_UNOVA:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            PokemonDex_SetMode(work->param->pokedex, DEX_REGIONAL);
            work->param->result = POKEDEX_LIST_RESULT_RELOAD;
            PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_UNOVA, 42, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_NATIONAL:
            // Without the National Pokédex its button is Unova's, and the next is the habitat list's
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            if (PokemonDex_IsNationalObtained(work->param->pokedex) == TRUE) {
                PokemonDex_SetMode(work->param->pokedex, DEX_NATIONAL);
                work->param->result = POKEDEX_LIST_RESULT_RELOAD;
                PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            } else {
                work->param->result = POKEDEX_LIST_RESULT_HABITAT;
                PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
                PokemonDex_SetMode(work->param->pokedex, DEX_HABITAT);
            }
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_NATIONAL, 42, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_HABITAT:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_UNOVA, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_NATIONAL, 13, SEQUENCE_FINISH);
            PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 13, SEQUENCE_FINISH);
            work->param->result = POKEDEX_LIST_RESULT_HABITAT;
            PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            PokemonDex_SetMode(work->param->pokedex, DEX_HABITAT);
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_HABITAT, 42, SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_SHORTCUT:
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            PokedexListSequence_ToggleShortcut(work);
            break;
        case POKEDEX_LIST_UI_EXIT:
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            work->param->result = POKEDEX_LIST_RESULT_CLOSE;
            PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_EXIT, TOUCHBAR_SEQUENCE_CLOSE_PRESSED,
                                                     SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_RETURN:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            work->param->result = POKEDEX_LIST_RESULT_BACK;
            PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_RETURN, TOUCHBAR_SEQUENCE_RETURN_PRESSED,
                                                     SEQUENCE_FINISH);
        case POKEDEX_LIST_UI_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            work->param->result = POKEDEX_LIST_RESULT_BACK;
            PokedexListSequence_SaveLastSpecies(work, FrameList_GetSelected(work->frameList));
            return PokedexListSequence_SetButtonAnim(work, POKEDEX_LIST_OBJ_RETURN, TOUCHBAR_SEQUENCE_RETURN_PRESSED,
                                                     SEQUENCE_FINISH);
        }
        break;
    }
    default: {
        u32 index = FrameList_GetSelected(work->frameList);

        PokedexListObj_SetPageButtons(work, FALSE);
        if (PokedexListSequence_IsItemKnown(work, index) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return PokedexListSequence_SetDecide(work, index);
        }
        break;
    }
    }
    PokedexListObj_UpdateScrollBar(work);
    PokedexListObj_SaveIcons(work);
    return seq;
}

// Waits for the list to stop, then for the page button's animation
static int PokedexListSequence_ListScroll(PokedexListWork *work) {
    switch (work->subSequence) {
    case LIST_SCROLL_STEP_WAIT_LIST:
        if (FrameList_Main(work->frameList) == FRAMELIST_NONE) {
            work->subSequence++;
        }
        break;
    case LIST_SCROLL_STEP_WAIT_BUTTON:
        if (work->buttonId == BUTTON_NONE || PokedexListObj_IsAnimPlaying(work, work->buttonId) == FALSE) {
            work->subSequence = 0;
            PokedexListObj_SetPageButtons(work, FALSE);
            return SEQUENCE_LIST;
        }
        break;
    }
    return SEQUENCE_LIST_SCROLL;
}

static int PokedexListSequence_ButtonAnim(PokedexListWork *work) {
    if (PokedexListObj_IsAnimPlaying(work, work->buttonId) == FALSE) {
        PokedexListObj_SetPageButtons(work, FALSE);
        return work->buttonNextSequence;
    }
    return SEQUENCE_BUTTON_ANIM;
}

// Flashes the cursor's row twice
static int PokedexListSequence_Decide(PokedexListWork *work) {
    switch (work->decideSequence) {
    case DECIDE_STEP_FLASH_1_ON:
    case DECIDE_STEP_FLASH_2_ON:
        if (work->decideTimer == 0) {
            FrameList_SetRowPalette(work->frameList, (u16)FrameList_GetCursor(work->frameList), 1);
            work->decideTimer = 4;
            work->decideSequence++;
        } else {
            work->decideTimer--;
        }
        break;
    case DECIDE_STEP_FLASH_1_OFF:
    case DECIDE_STEP_FLASH_2_OFF:
        if (work->decideTimer == 0) {
            FrameList_SetRowPalette(work->frameList, (u16)FrameList_GetCursor(work->frameList), 2);
            GFL_BGSystemQueueScriptLoad(2);
            work->decideTimer = 4;
            work->decideSequence++;
        } else {
            work->decideTimer--;
        }
        break;
    case DECIDE_STEP_END:
        if (work->decideTimer == 0) {
            work->decideSequence = DECIDE_STEP_FLASH_1_ON;
            return SEQUENCE_FINISH;
        } else {
            work->decideTimer--;
        }
        break;
    }
    return SEQUENCE_DECIDE;
}

static int PokedexListSequence_Finish(PokedexListWork *work) {
    PokedexListObj_StopBlink(work, TRUE);
    PokedexListMain_StartFade(work, 0, 16);
    PokedexListMain_StartFrameMove(work, 8);
    return SEQUENCE_EXIT;
}

// Takes the colors that the fades start from, and blacks them out
static void PokedexListSequence_InitFade(PokedexListWork *work) {
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_SUB_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0, 0x200);
    PokedexListMain_StartFade(work, 16, 16);
}

static int PokedexListSequence_SetButtonAnim(PokedexListWork *work, u32 id, u32 anm, int next) {
    PokedexListObj_SetAnim(work, id, anm);
    work->buttonId = id;
    work->buttonNextSequence = next;
    return SEQUENCE_BUTTON_ANIM;
}

// Whether a list item's species is seen
static BOOL PokedexListSequence_IsItemKnown(PokedexListWork *work, u32 index) {
    if ((FrameList_GetValue(work->frameList, index) & POKEDEX_LIST_ITEM_STATE_MASK) >> POKEDEX_LIST_ITEM_STATE_SHIFT !=
        0) {
        return TRUE;
    }
    return FALSE;
}

// The species that the list is on when the Pokédex opens again
static void PokedexListSequence_SaveLastSpecies(PokedexListWork *work, u32 index) {
    if (PokedexListSequence_IsItemKnown(work, index) == TRUE) {
        PokemonDex_SetLastSpecies(work->param->pokedex, FrameList_GetValue(work->frameList, index));
    }
}

static int PokedexListSequence_SetDecide(PokedexListWork *work, u32 index) {
    PokedexListSequence_SaveLastSpecies(work, index);
    work->param->result = POKEDEX_LIST_RESULT_DETAIL;
    return SEQUENCE_DECIDE;
}

static void PokedexListSequence_ToggleShortcut(PokedexListWork *work) {
    if (GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_POKEDEX_LIST) == TRUE) {
        GameData_SetKeyItemRegistration(work->param->gameData, SHORTCUT_POKEDEX_LIST, FALSE);
        PokedexListObj_SetAnim(work, POKEDEX_LIST_OBJ_SHORTCUT, TOUCHBAR_SEQUENCE_CHECK_OFF);
    } else {
        GameData_SetKeyItemRegistration(work->param->gameData, SHORTCUT_POKEDEX_LIST, TRUE);
        PokedexListObj_SetAnim(work, POKEDEX_LIST_OBJ_SHORTCUT, TOUCHBAR_SEQUENCE_CHECK_ON);
    }
}
