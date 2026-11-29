#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_bmp.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_main.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_obj.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_sequence.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_ui.h"
#include "constants/sound.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// The Hall of Fame PC's sequences: the pages of teams, and a page's Pokémon turning on their ring to bring the
// chosen one to the front. The ROM doesn't name this file; the name is a guess, after box2_seq.c

enum {
    HALL_OF_FAME_PC_SEQUENCE_INIT,
    HALL_OF_FAME_PC_SEQUENCE_RELEASE,
    HALL_OF_FAME_PC_SEQUENCE_WIPE,
    HALL_OF_FAME_PC_SEQUENCE_BUTTON_ANIM,
    HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN,
    HALL_OF_FAME_PC_SEQUENCE_PAGE_CHANGE,
    HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN,
    HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN,
    HALL_OF_FAME_PC_SEQUENCE_POKEMON_OUT,
    HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN,
    HALL_OF_FAME_PC_SEQUENCE_END_SET,
    HALL_OF_FAME_PC_SEQUENCE_END,
};

typedef u32 (*HallOfFamePCSequenceFunction)(HallOfFamePCWork *wk);

static u32 HallOfFamePCSequence_Init(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_Release(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_Wipe(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_ButtonAnim(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_PageMain(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_PageChange(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_PokemonIn(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_PokemonMain(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_PokemonOut(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_PokemonTurn(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_EndSet(HallOfFamePCWork *wk);
static u32 HallOfFamePCSequence_SetFadeIn(HallOfFamePCWork *wk, u32 next);
static u32 HallOfFamePCSequence_SetFadeOut(HallOfFamePCWork *wk, u32 next);
static u32 HallOfFamePCSequence_SetButtonAnim(HallOfFamePCWork *wk, u32 id, u32 sequence, u32 next);
static BOOL HallOfFamePCSequence_MovePage(HallOfFamePCWork *wk, s8 move);
static BOOL HallOfFamePCSequence_MovePokemon(HallOfFamePCWork *wk, s8 move);
static BOOL HallOfFamePCSequence_IsPokemonOnLeft(HallOfFamePCWork *wk, s32 pos);
static u8 HallOfFamePCSequence_CountTurnSteps(HallOfFamePCWork *wk, s8 from, s8 to, s8 direction);
static void HallOfFamePCSequence_SetTurn(HallOfFamePCWork *wk, s8 move);
static BOOL HallOfFamePCSequence_Turn(HallOfFamePCWork *wk);

// How far apart the ring's Pokémon are, in degrees, and how many degrees the ring turns in a frame, by their number
static const u8 sHallOfFamePCSequenceTurnAngle[HALL_OF_FAME_TEAM_SIZE] = { 0, 180, 120, 90, 72, 60 };
static const u8 sHallOfFamePCSequenceTurnSpeed[HALL_OF_FAME_TEAM_SIZE] = { 5, 5, 5, 5, 4, 4 };

static const HallOfFamePCSequenceFunction sHallOfFamePCSequenceFuncs[] = {
    HallOfFamePCSequence_Init,        HallOfFamePCSequence_Release,     HallOfFamePCSequence_Wipe,
    HallOfFamePCSequence_ButtonAnim,  HallOfFamePCSequence_PageMain,    HallOfFamePCSequence_PageChange,
    HallOfFamePCSequence_PokemonIn,   HallOfFamePCSequence_PokemonMain, HallOfFamePCSequence_PokemonOut,
    HallOfFamePCSequence_PokemonTurn, HallOfFamePCSequence_EndSet,
};

BOOL HallOfFamePCSequence_Main(HallOfFamePCWork *wk) {
    wk->seq = sHallOfFamePCSequenceFuncs[wk->seq](wk);
    if (wk->seq == HALL_OF_FAME_PC_SEQUENCE_END) {
        return FALSE;
    }
    HallOfFamePCObj_Animate(wk);
    HallOfFamePCBmp_PrintUpdate(wk);
    return TRUE;
}

static u32 HallOfFamePCSequence_Init(HallOfFamePCWork *wk) {
    GFL_OvlLoad(OVERLAY_ID(139));

    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    // The main engine drives the touch screen
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);

    HallOfFamePCMain_LoadTeams(wk);
    HallOfFamePCMain_InitVram();
    HallOfFamePCMain_InitBg();
    HallOfFamePCMain_LoadBgGraphic();
    HallOfFamePCMain_InitPaletteFade(wk);
    HallOfFamePCMain_InitMessage(wk);
    HallOfFamePCBmp_Init(wk);
    HallOfFamePCObj_Init(wk);
    HallOfFamePCSequence_PageChange(wk);
    HallOfFamePCMain_SetBlend();
    GFL_NetSetIconScreen(TRUE, HEAPID_HALL_OF_FAME_PC);
    HallOfFamePCMain_InitVBlank(wk);

    return HallOfFamePCSequence_SetFadeIn(wk, HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN);
}

static u32 HallOfFamePCSequence_Release(HallOfFamePCWork *wk) {
    HallOfFamePCMain_ExitVBlank(wk);
    HallOfFamePCObj_Exit(wk);
    HallOfFamePCBmp_Exit(wk);
    HallOfFamePCMain_ExitMessage(wk);
    HallOfFamePCMain_ExitPaletteFade(wk);
    HallOfFamePCMain_ExitBg();
    HallOfFamePCMain_FreeTeams(wk);

    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);

    GFL_OvlUnload(OVERLAY_ID(139));
    return HALL_OF_FAME_PC_SEQUENCE_END;
}

static u32 HallOfFamePCSequence_Wipe(HallOfFamePCWork *wk) {
    if (PrintQueue_IsEmpty(wk->printQueue) == TRUE && GFL_WipeIsFinished() == TRUE) {
        return wk->wipeNext;
    }
    return HALL_OF_FAME_PC_SEQUENCE_WIPE;
}

static u32 HallOfFamePCSequence_ButtonAnim(HallOfFamePCWork *wk) {
    if (HallOfFamePCObj_IsAnimating(wk, wk->animObj) == FALSE) {
        return wk->animNext;
    }
    return HALL_OF_FAME_PC_SEQUENCE_BUTTON_ANIM;
}

static u32 HallOfFamePCSequence_PageMain(HallOfFamePCWork *wk) {
    u32 ret;

    if (PrintQueue_IsEmpty(wk->printQueue) == FALSE) {
        return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
    }

    ret = HallOfFamePCUi_PageMain(wk);
    switch (ret) {
    case HALL_OF_FAME_PC_UI_LEFT:
        if (HallOfFamePCSequence_MovePage(wk, -1) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT4);
            return HallOfFamePCSequence_SetButtonAnim(wk, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, 12,
                                                      HALL_OF_FAME_PC_SEQUENCE_PAGE_CHANGE);
        }
        break;
    case HALL_OF_FAME_PC_UI_RIGHT:
        if (HallOfFamePCSequence_MovePage(wk, 1) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT4);
            return HallOfFamePCSequence_SetButtonAnim(wk, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, 13,
                                                      HALL_OF_FAME_PC_SEQUENCE_PAGE_CHANGE);
        }
        break;
    case HALL_OF_FAME_PC_UI_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        wk->param->result = HALL_OF_FAME_PC_RESULT_CLOSE;
        return HallOfFamePCSequence_SetButtonAnim(wk, HALL_OF_FAME_PC_OBJ_CLOSE, 8, HALL_OF_FAME_PC_SEQUENCE_END_SET);
    case HALL_OF_FAME_PC_UI_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        wk->param->result = HALL_OF_FAME_PC_RESULT_RETURN;
        return HallOfFamePCSequence_SetButtonAnim(wk, HALL_OF_FAME_PC_OBJ_RETURN, 9, HALL_OF_FAME_PC_SEQUENCE_END_SET);
    case HALL_OF_FAME_PC_UI_DECIDE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        wk->pokemonNext = wk->pokemonPosition;
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN;
    case HALL_OF_FAME_PC_UI_POKEMON:
    case HALL_OF_FAME_PC_UI_POKEMON + 1:
    case HALL_OF_FAME_PC_UI_POKEMON + 2:
    case HALL_OF_FAME_PC_UI_POKEMON + 3:
    case HALL_OF_FAME_PC_UI_POKEMON + 4:
    case HALL_OF_FAME_PC_UI_POKEMON + 5:
        wk->pokemonNext = ret - HALL_OF_FAME_PC_UI_POKEMON;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN;
    }
    return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
}

static u32 HallOfFamePCSequence_PageChange(HallOfFamePCWork *wk) {
    wk->pokemonPosition = 0;
    HallOfFamePCObj_LoadPokemon(wk);
    HallOfFamePCBmp_PutTitle(wk);
    HallOfFamePCBmp_PutPage(wk);
    return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
}

// The sub-steps of bringing a Pokémon's page in and out: start the palettes' fade and wait for it
enum {
    HALL_OF_FAME_PC_SUBSEQ_START_FADE,
    HALL_OF_FAME_PC_SUBSEQ_WAIT_FADE,
};

static u32 HallOfFamePCSequence_PokemonIn(HallOfFamePCWork *wk) {
    s8 pos;

    switch (wk->subSequence) {
    case HALL_OF_FAME_PC_SUBSEQ_START_FADE:
        HallOfFamePCObj_SetAnim(wk, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, 18);
        HallOfFamePCObj_SetAnim(wk, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, 19);
        HallOfFamePCObj_SetAnim(wk, HALL_OF_FAME_PC_OBJ_CLOSE, 14);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
        HallOfFamePCObj_SetPokemonFade(wk, TRUE);
        HallOfFamePCMain_BlendPokemonPalettes(wk);
        wk->subSequence++;
        break;
    case HALL_OF_FAME_PC_SUBSEQ_WAIT_FADE:
        if (HallOfFamePCMain_IsPaletteFading(wk) == FALSE) {
            wk->subSequence = HALL_OF_FAME_PC_SUBSEQ_START_FADE;
            pos = wk->pokemonPosition;
            if (wk->pokemonNext == pos) {
                wk->pokemonPosition = wk->pokemonNext;
                HallOfFamePCBmp_PutPokemonInfo(wk);
                return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
            }
            wk->pokemonPosition = wk->pokemonNext;
            if (HallOfFamePCSequence_IsPokemonOnLeft(wk, wk->pokemonNext) == TRUE) {
                wk->speed = -sHallOfFamePCSequenceTurnSpeed[wk->teams[wk->page].count - 1];
                HallOfFamePCSequence_SetTurn(wk, -HallOfFamePCSequence_CountTurnSteps(wk, pos, wk->pokemonNext, 1));
            } else {
                wk->speed = sHallOfFamePCSequenceTurnSpeed[wk->teams[wk->page].count - 1];
                HallOfFamePCSequence_SetTurn(wk, HallOfFamePCSequence_CountTurnSteps(wk, pos, wk->pokemonNext, -1));
            }
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    }
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN;
}

static u32 HallOfFamePCSequence_PokemonMain(HallOfFamePCWork *wk) {
    u32 ret;
    s8 pos;

    if (PrintQueue_IsEmpty(wk->printQueue) == FALSE) {
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
    }

    ret = HallOfFamePCUi_PokemonMain(wk);
    switch (ret) {
    case HALL_OF_FAME_PC_UI_LEFT:
        if (HallOfFamePCSequence_MovePokemon(wk, 1) == TRUE) {
            wk->speed = -sHallOfFamePCSequenceTurnSpeed[wk->teams[wk->page].count - 1];
            HallOfFamePCSequence_SetTurn(wk, -1);
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    case HALL_OF_FAME_PC_UI_RIGHT:
        if (HallOfFamePCSequence_MovePokemon(wk, -1) == TRUE) {
            wk->speed = sHallOfFamePCSequenceTurnSpeed[wk->teams[wk->page].count - 1];
            HallOfFamePCSequence_SetTurn(wk, 1);
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    case HALL_OF_FAME_PC_UI_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return HallOfFamePCSequence_SetButtonAnim(wk, HALL_OF_FAME_PC_OBJ_RETURN, 9,
                                                  HALL_OF_FAME_PC_SEQUENCE_POKEMON_OUT);
    case HALL_OF_FAME_PC_UI_POKEMON:
    case HALL_OF_FAME_PC_UI_POKEMON + 1:
    case HALL_OF_FAME_PC_UI_POKEMON + 2:
    case HALL_OF_FAME_PC_UI_POKEMON + 3:
    case HALL_OF_FAME_PC_UI_POKEMON + 4:
    case HALL_OF_FAME_PC_UI_POKEMON + 5:
        pos = wk->pokemonPosition;
        if (ret - HALL_OF_FAME_PC_UI_POKEMON != pos) {
            wk->pokemonPosition = ret - HALL_OF_FAME_PC_UI_POKEMON;
            if (HallOfFamePCSequence_IsPokemonOnLeft(wk, ret - HALL_OF_FAME_PC_UI_POKEMON) == TRUE) {
                wk->speed = -sHallOfFamePCSequenceTurnSpeed[wk->teams[wk->page].count - 1];
                HallOfFamePCSequence_SetTurn(
                    wk, -HallOfFamePCSequence_CountTurnSteps(wk, pos, ret - HALL_OF_FAME_PC_UI_POKEMON, 1));
            } else {
                wk->speed = sHallOfFamePCSequenceTurnSpeed[wk->teams[wk->page].count - 1];
                HallOfFamePCSequence_SetTurn(
                    wk, HallOfFamePCSequence_CountTurnSteps(wk, pos, ret - HALL_OF_FAME_PC_UI_POKEMON, -1));
            }
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    case HALL_OF_FAME_PC_UI_CLOSE:
    case HALL_OF_FAME_PC_UI_DECIDE:
        break;
    }
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
}

static u32 HallOfFamePCSequence_PokemonOut(HallOfFamePCWork *wk) {
    switch (wk->subSequence) {
    case HALL_OF_FAME_PC_SUBSEQ_START_FADE:
        HallOfFamePCObj_SetPokemonFade(wk, FALSE);
        HallOfFamePCMain_BlendPokemonPalettes(wk);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
        wk->subSequence++;
        break;
    case HALL_OF_FAME_PC_SUBSEQ_WAIT_FADE:
        if (HallOfFamePCMain_IsPaletteFading(wk) == FALSE) {
            HallOfFamePCObj_SetAnim(wk, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, 4);
            HallOfFamePCObj_SetAnim(wk, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, 5);
            HallOfFamePCObj_SetAnim(wk, HALL_OF_FAME_PC_OBJ_CLOSE, 0);
            HallOfFamePCBmp_ClearPokemonInfo(wk);
            wk->subSequence = HALL_OF_FAME_PC_SUBSEQ_START_FADE;
            return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
        }
        break;
    }
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_OUT;
}

static u32 HallOfFamePCSequence_PokemonTurn(HallOfFamePCWork *wk) {
    u32 i;

    if (HallOfFamePCSequence_Turn(wk) == FALSE) {
        for (i = 0; i < wk->teams[wk->page].count; i++) {
            wk->fade[i] = wk->fadeNext[i];
        }
        HallOfFamePCMain_IsPaletteFading(wk);
        HallOfFamePCBmp_PutPokemonInfo(wk);
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
    }

    for (i = 0; i < wk->teams[wk->page].count; i++) {
        if (wk->fadeNow[i] > wk->fadeNext[i]) {
            wk->fadeNow[i]--;
        } else if (wk->fadeNow[i] < wk->fadeNext[i]) {
            wk->fadeNow[i]++;
        }
    }
    HallOfFamePCMain_BlendPokemonPalettes(wk);
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
}

static u32 HallOfFamePCSequence_EndSet(HallOfFamePCWork *wk) {
    return HallOfFamePCSequence_SetFadeOut(wk, HALL_OF_FAME_PC_SEQUENCE_RELEASE);
}

static u32 HallOfFamePCSequence_SetFadeIn(HallOfFamePCWork *wk, u32 next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_HALL_OF_FAME_PC);
    wk->wipeNext = next;
    return HALL_OF_FAME_PC_SEQUENCE_WIPE;
}

static u32 HallOfFamePCSequence_SetFadeOut(HallOfFamePCWork *wk, u32 next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_HALL_OF_FAME_PC);
    wk->wipeNext = next;
    return HALL_OF_FAME_PC_SEQUENCE_WIPE;
}

static u32 HallOfFamePCSequence_SetButtonAnim(HallOfFamePCWork *wk, u32 id, u32 sequence, u32 next) {
    HallOfFamePCObj_SetAnim(wk, id, sequence);
    wk->animObj = id;
    wk->animNext = next;
    return HALL_OF_FAME_PC_SEQUENCE_BUTTON_ANIM;
}

// Moves to another page, around the ends, and returns whether the page changed
static BOOL HallOfFamePCSequence_MovePage(HallOfFamePCWork *wk, s8 move) {
    s8 old = wk->page;

    wk->page += move;
    if (wk->page < 0) {
        wk->page = wk->pageMax - 1;
    } else if (wk->page >= wk->pageMax) {
        wk->page = 0;
    }
    if (wk->page != old) {
        return TRUE;
    }
    return FALSE;
}

static BOOL HallOfFamePCSequence_MovePokemon(HallOfFamePCWork *wk, s8 move) {
    s8 old = wk->pokemonPosition;

    wk->pokemonPosition += move;
    if (wk->pokemonPosition < 0) {
        wk->pokemonPosition = wk->teams[wk->page].count - 1;
    } else if (wk->pokemonPosition >= wk->teams[wk->page].count) {
        wk->pokemonPosition = 0;
    }
    if (wk->pokemonPosition != old) {
        return TRUE;
    }
    return FALSE;
}

static BOOL HallOfFamePCSequence_IsPokemonOnLeft(HallOfFamePCWork *wk, s32 pos) {
    s16 x, y;

    HallOfFamePCObj_GetPosition(wk, pos + HallOfFamePCObj_GetPokemonBase(wk), &x, &y);
    if (x < 128) {
        return TRUE;
    }
    return FALSE;
}

// How many places apart two Pokémon are, going around the ring in a direction
static u8 HallOfFamePCSequence_CountTurnSteps(HallOfFamePCWork *wk, s8 from, s8 to, s8 direction) {
    u8 i;

    for (i = 1; i < HALL_OF_FAME_TEAM_SIZE; i++) {
        from += direction;
        if (from < 0) {
            from = wk->teams[wk->page].count - 1;
        } else if (from >= wk->teams[wk->page].count) {
            from = 0;
        }
        if (from == to) {
            break;
        }
    }
    return i;
}

// Starts turning the ring by a number of places: each Pokémon goes to where the one that many places on is
static void HallOfFamePCSequence_SetTurn(HallOfFamePCWork *wk, s8 move) {
    u32 i;
    s16 pos = wk->pokemonPosition;
    s16 next = pos + move;
    s32 speed, places, frames;

    if (next < 0) {
        next += wk->teams[wk->page].count;
    } else if (next >= wk->teams[wk->page].count) {
        next -= wk->teams[wk->page].count;
    }

    for (i = 0; i < wk->teams[wk->page].count; i++) {
        wk->angleNext[pos] = wk->angle[next];
        wk->fadeNext[pos] = wk->fade[next];

        pos += move / MATH_ABS(move);
        if (pos < 0) {
            pos = wk->teams[wk->page].count - 1;
        } else if (pos >= wk->teams[wk->page].count) {
            pos = 0;
        }
        next += move / MATH_ABS(move);
        if (next < 0) {
            next = wk->teams[wk->page].count - 1;
        } else if (next >= wk->teams[wk->page].count) {
            next = 0;
        }
    }

    // The frames a place takes, for each place
    speed = MATH_ABS(wk->speed);
    places = MATH_ABS(move);
    frames = sHallOfFamePCSequenceTurnAngle[wk->teams[wk->page].count - 1] / speed;
    wk->stepCount = frames * places;
}

// Turns the ring a step, and returns whether it is still turning
static BOOL HallOfFamePCSequence_Turn(HallOfFamePCWork *wk) {
    u32 i;
    u32 base = HallOfFamePCObj_GetPokemonBase(wk);

    if (wk->stepCount == 0) {
        for (i = 0; i < wk->teams[wk->page].count; i++) {
            wk->angle[i] = wk->angleNext[i];
            HallOfFamePCObj_SetPokemonPosition(wk, base + i, wk->angle[i]);
        }
        HallOfFamePCObj_SortPriority(wk);
        return FALSE;
    }

    for (i = 0; i < wk->teams[wk->page].count; i++) {
        wk->angle[i] += wk->speed;
        if (wk->angle[i] < 0) {
            wk->angle[i] += 360;
        } else if (wk->angle[i] >= 360) {
            wk->angle[i] -= 360;
        }
        HallOfFamePCObj_SetPokemonPosition(wk, base + i, wk->angle[i]);
    }
    HallOfFamePCObj_SortPriority(wk);
    wk->stepCount--;
    return TRUE;
}
