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

typedef u32 (*HallOfFamePCSequenceFunction)(HallOfFamePCWork *work);

static u32 HallOfFamePCSequence_Init(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_Release(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_Wipe(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_ButtonAnim(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_PageMain(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_PageChange(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_PokemonIn(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_PokemonMain(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_PokemonOut(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_PokemonTurn(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_EndSet(HallOfFamePCWork *work);
static u32 HallOfFamePCSequence_SetFadeIn(HallOfFamePCWork *work, u32 next);
static u32 HallOfFamePCSequence_SetFadeOut(HallOfFamePCWork *work, u32 next);
static u32 HallOfFamePCSequence_SetButtonAnim(HallOfFamePCWork *work, u32 id, u32 sequence, u32 next);
static BOOL HallOfFamePCSequence_MovePage(HallOfFamePCWork *work, s8 move);
static BOOL HallOfFamePCSequence_MovePokemon(HallOfFamePCWork *work, s8 move);
static BOOL HallOfFamePCSequence_IsPokemonOnLeft(HallOfFamePCWork *work, s32 pos);
static u8 HallOfFamePCSequence_CountTurnSteps(HallOfFamePCWork *work, s8 from, s8 to, s8 direction);
static void HallOfFamePCSequence_SetTurn(HallOfFamePCWork *work, s8 move);
static BOOL HallOfFamePCSequence_Turn(HallOfFamePCWork *work);

// How far apart the ring's Pokémon are, in degrees, and how many degrees the ring turns in a frame, by their number
static const u8 sHallOfFamePCSequenceTurnAngle[HALL_OF_FAME_TEAM_SIZE] = { 0, 180, 120, 90, 72, 60 };
static const u8 sHallOfFamePCSequenceTurnSpeed[HALL_OF_FAME_TEAM_SIZE] = { 5, 5, 5, 5, 4, 4 };

static const HallOfFamePCSequenceFunction sHallOfFamePCSequenceFuncs[] = {
    HallOfFamePCSequence_Init,        HallOfFamePCSequence_Release,     HallOfFamePCSequence_Wipe,
    HallOfFamePCSequence_ButtonAnim,  HallOfFamePCSequence_PageMain,    HallOfFamePCSequence_PageChange,
    HallOfFamePCSequence_PokemonIn,   HallOfFamePCSequence_PokemonMain, HallOfFamePCSequence_PokemonOut,
    HallOfFamePCSequence_PokemonTurn, HallOfFamePCSequence_EndSet,
};

BOOL HallOfFamePCSequence_Main(HallOfFamePCWork *work) {
    work->seq = sHallOfFamePCSequenceFuncs[work->seq](work);
    if (work->seq == HALL_OF_FAME_PC_SEQUENCE_END) {
        return FALSE;
    }
    HallOfFamePCObj_Animate(work);
    HallOfFamePCBmp_PrintUpdate(work);
    return TRUE;
}

static u32 HallOfFamePCSequence_Init(HallOfFamePCWork *work) {
    GFL_OvlLoad(OVERLAY_ID(139));

    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    // The main engine drives the touch screen
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);

    HallOfFamePCMain_LoadTeams(work);
    HallOfFamePCMain_InitVram();
    HallOfFamePCMain_InitBg();
    HallOfFamePCMain_LoadBgGraphic();
    HallOfFamePCMain_InitPaletteFade(work);
    HallOfFamePCMain_InitMessage(work);
    HallOfFamePCBmp_Init(work);
    HallOfFamePCObj_Init(work);
    HallOfFamePCSequence_PageChange(work);
    HallOfFamePCMain_SetBlend();
    GFL_NetSetIconScreen(TRUE, HEAPID_HALL_OF_FAME_PC);
    HallOfFamePCMain_InitVBlank(work);

    return HallOfFamePCSequence_SetFadeIn(work, HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN);
}

static u32 HallOfFamePCSequence_Release(HallOfFamePCWork *work) {
    HallOfFamePCMain_ExitVBlank(work);
    HallOfFamePCObj_Exit(work);
    HallOfFamePCBmp_Exit(work);
    HallOfFamePCMain_ExitMessage(work);
    HallOfFamePCMain_ExitPaletteFade(work);
    HallOfFamePCMain_ExitBg();
    HallOfFamePCMain_FreeTeams(work);

    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);

    GFL_OvlUnload(OVERLAY_ID(139));
    return HALL_OF_FAME_PC_SEQUENCE_END;
}

static u32 HallOfFamePCSequence_Wipe(HallOfFamePCWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue) == TRUE && GFL_WipeIsFinished() == TRUE) {
        return work->wipeNext;
    }
    return HALL_OF_FAME_PC_SEQUENCE_WIPE;
}

static u32 HallOfFamePCSequence_ButtonAnim(HallOfFamePCWork *work) {
    if (HallOfFamePCObj_IsAnimating(work, work->animObj) == FALSE) {
        return work->animNext;
    }
    return HALL_OF_FAME_PC_SEQUENCE_BUTTON_ANIM;
}

static u32 HallOfFamePCSequence_PageMain(HallOfFamePCWork *work) {
    u32 ret;

    if (PrintQueue_IsEmpty(work->printQueue) == FALSE) {
        return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
    }

    ret = HallOfFamePCUi_PageMain(work);
    switch (ret) {
    case HALL_OF_FAME_PC_UI_LEFT:
        if (HallOfFamePCSequence_MovePage(work, -1) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT4);
            return HallOfFamePCSequence_SetButtonAnim(work, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, 12,
                                                      HALL_OF_FAME_PC_SEQUENCE_PAGE_CHANGE);
        }
        break;
    case HALL_OF_FAME_PC_UI_RIGHT:
        if (HallOfFamePCSequence_MovePage(work, 1) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT4);
            return HallOfFamePCSequence_SetButtonAnim(work, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, 13,
                                                      HALL_OF_FAME_PC_SEQUENCE_PAGE_CHANGE);
        }
        break;
    case HALL_OF_FAME_PC_UI_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        work->param->result = HALL_OF_FAME_PC_RESULT_CLOSE;
        return HallOfFamePCSequence_SetButtonAnim(work, HALL_OF_FAME_PC_OBJ_CLOSE, 8, HALL_OF_FAME_PC_SEQUENCE_END_SET);
    case HALL_OF_FAME_PC_UI_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->param->result = HALL_OF_FAME_PC_RESULT_RETURN;
        return HallOfFamePCSequence_SetButtonAnim(work, HALL_OF_FAME_PC_OBJ_RETURN, 9,
                                                  HALL_OF_FAME_PC_SEQUENCE_END_SET);
    case HALL_OF_FAME_PC_UI_DECIDE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        work->pokemonNext = work->pokemonPosition;
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN;
    case HALL_OF_FAME_PC_UI_POKEMON:
    case HALL_OF_FAME_PC_UI_POKEMON + 1:
    case HALL_OF_FAME_PC_UI_POKEMON + 2:
    case HALL_OF_FAME_PC_UI_POKEMON + 3:
    case HALL_OF_FAME_PC_UI_POKEMON + 4:
    case HALL_OF_FAME_PC_UI_POKEMON + 5:
        work->pokemonNext = ret - HALL_OF_FAME_PC_UI_POKEMON;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN;
    }
    return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
}

static u32 HallOfFamePCSequence_PageChange(HallOfFamePCWork *work) {
    work->pokemonPosition = 0;
    HallOfFamePCObj_LoadPokemon(work);
    HallOfFamePCBmp_PutTitle(work);
    HallOfFamePCBmp_PutPage(work);
    return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
}

// The sub-steps of bringing a Pokémon's page in and out: start the palettes' fade and wait for it
enum {
    HALL_OF_FAME_PC_SUBSEQ_START_FADE,
    HALL_OF_FAME_PC_SUBSEQ_WAIT_FADE,
};

static u32 HallOfFamePCSequence_PokemonIn(HallOfFamePCWork *work) {
    s8 pos;

    switch (work->subSequence) {
    case HALL_OF_FAME_PC_SUBSEQ_START_FADE:
        HallOfFamePCObj_SetAnim(work, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, 18);
        HallOfFamePCObj_SetAnim(work, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, 19);
        HallOfFamePCObj_SetAnim(work, HALL_OF_FAME_PC_OBJ_CLOSE, 14);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
        HallOfFamePCObj_SetPokemonFade(work, TRUE);
        HallOfFamePCMain_BlendPokemonPalettes(work);
        work->subSequence++;
        break;
    case HALL_OF_FAME_PC_SUBSEQ_WAIT_FADE:
        if (HallOfFamePCMain_IsPaletteFading(work) == FALSE) {
            work->subSequence = HALL_OF_FAME_PC_SUBSEQ_START_FADE;
            pos = work->pokemonPosition;
            if (work->pokemonNext == pos) {
                work->pokemonPosition = work->pokemonNext;
                HallOfFamePCBmp_PutPokemonInfo(work);
                return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
            }
            work->pokemonPosition = work->pokemonNext;
            if (HallOfFamePCSequence_IsPokemonOnLeft(work, work->pokemonNext) == TRUE) {
                work->speed = -sHallOfFamePCSequenceTurnSpeed[work->teams[work->page].count - 1];
                HallOfFamePCSequence_SetTurn(work,
                                             -HallOfFamePCSequence_CountTurnSteps(work, pos, work->pokemonNext, 1));
            } else {
                work->speed = sHallOfFamePCSequenceTurnSpeed[work->teams[work->page].count - 1];
                HallOfFamePCSequence_SetTurn(work,
                                             HallOfFamePCSequence_CountTurnSteps(work, pos, work->pokemonNext, -1));
            }
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    }
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_IN;
}

static u32 HallOfFamePCSequence_PokemonMain(HallOfFamePCWork *work) {
    u32 ret;
    s8 pos;

    if (PrintQueue_IsEmpty(work->printQueue) == FALSE) {
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
    }

    ret = HallOfFamePCUi_PokemonMain(work);
    switch (ret) {
    case HALL_OF_FAME_PC_UI_LEFT:
        if (HallOfFamePCSequence_MovePokemon(work, 1) == TRUE) {
            work->speed = -sHallOfFamePCSequenceTurnSpeed[work->teams[work->page].count - 1];
            HallOfFamePCSequence_SetTurn(work, -1);
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    case HALL_OF_FAME_PC_UI_RIGHT:
        if (HallOfFamePCSequence_MovePokemon(work, -1) == TRUE) {
            work->speed = sHallOfFamePCSequenceTurnSpeed[work->teams[work->page].count - 1];
            HallOfFamePCSequence_SetTurn(work, 1);
            GFL_SoundSEPlay(SEQ_SE_TRIPLE_S);
            return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
        }
        break;
    case HALL_OF_FAME_PC_UI_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return HallOfFamePCSequence_SetButtonAnim(work, HALL_OF_FAME_PC_OBJ_RETURN, 9,
                                                  HALL_OF_FAME_PC_SEQUENCE_POKEMON_OUT);
    case HALL_OF_FAME_PC_UI_POKEMON:
    case HALL_OF_FAME_PC_UI_POKEMON + 1:
    case HALL_OF_FAME_PC_UI_POKEMON + 2:
    case HALL_OF_FAME_PC_UI_POKEMON + 3:
    case HALL_OF_FAME_PC_UI_POKEMON + 4:
    case HALL_OF_FAME_PC_UI_POKEMON + 5:
        pos = work->pokemonPosition;
        if (ret - HALL_OF_FAME_PC_UI_POKEMON != pos) {
            work->pokemonPosition = ret - HALL_OF_FAME_PC_UI_POKEMON;
            if (HallOfFamePCSequence_IsPokemonOnLeft(work, ret - HALL_OF_FAME_PC_UI_POKEMON) == TRUE) {
                work->speed = -sHallOfFamePCSequenceTurnSpeed[work->teams[work->page].count - 1];
                HallOfFamePCSequence_SetTurn(
                    work, -HallOfFamePCSequence_CountTurnSteps(work, pos, ret - HALL_OF_FAME_PC_UI_POKEMON, 1));
            } else {
                work->speed = sHallOfFamePCSequenceTurnSpeed[work->teams[work->page].count - 1];
                HallOfFamePCSequence_SetTurn(
                    work, HallOfFamePCSequence_CountTurnSteps(work, pos, ret - HALL_OF_FAME_PC_UI_POKEMON, -1));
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

static u32 HallOfFamePCSequence_PokemonOut(HallOfFamePCWork *work) {
    switch (work->subSequence) {
    case HALL_OF_FAME_PC_SUBSEQ_START_FADE:
        HallOfFamePCObj_SetPokemonFade(work, FALSE);
        HallOfFamePCMain_BlendPokemonPalettes(work);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
        work->subSequence++;
        break;
    case HALL_OF_FAME_PC_SUBSEQ_WAIT_FADE:
        if (HallOfFamePCMain_IsPaletteFading(work) == FALSE) {
            HallOfFamePCObj_SetAnim(work, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, 4);
            HallOfFamePCObj_SetAnim(work, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, 5);
            HallOfFamePCObj_SetAnim(work, HALL_OF_FAME_PC_OBJ_CLOSE, 0);
            HallOfFamePCBmp_ClearPokemonInfo(work);
            work->subSequence = HALL_OF_FAME_PC_SUBSEQ_START_FADE;
            return HALL_OF_FAME_PC_SEQUENCE_PAGE_MAIN;
        }
        break;
    }
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_OUT;
}

static u32 HallOfFamePCSequence_PokemonTurn(HallOfFamePCWork *work) {
    u32 i;

    if (HallOfFamePCSequence_Turn(work) == FALSE) {
        for (i = 0; i < work->teams[work->page].count; i++) {
            work->fade[i] = work->fadeNext[i];
        }
        HallOfFamePCMain_IsPaletteFading(work);
        HallOfFamePCBmp_PutPokemonInfo(work);
        return HALL_OF_FAME_PC_SEQUENCE_POKEMON_MAIN;
    }

    for (i = 0; i < work->teams[work->page].count; i++) {
        if (work->fadeNow[i] > work->fadeNext[i]) {
            work->fadeNow[i]--;
        } else if (work->fadeNow[i] < work->fadeNext[i]) {
            work->fadeNow[i]++;
        }
    }
    HallOfFamePCMain_BlendPokemonPalettes(work);
    return HALL_OF_FAME_PC_SEQUENCE_POKEMON_TURN;
}

static u32 HallOfFamePCSequence_EndSet(HallOfFamePCWork *work) {
    return HallOfFamePCSequence_SetFadeOut(work, HALL_OF_FAME_PC_SEQUENCE_RELEASE);
}

static u32 HallOfFamePCSequence_SetFadeIn(HallOfFamePCWork *work, u32 next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_HALL_OF_FAME_PC);
    work->wipeNext = next;
    return HALL_OF_FAME_PC_SEQUENCE_WIPE;
}

static u32 HallOfFamePCSequence_SetFadeOut(HallOfFamePCWork *work, u32 next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_HALL_OF_FAME_PC);
    work->wipeNext = next;
    return HALL_OF_FAME_PC_SEQUENCE_WIPE;
}

static u32 HallOfFamePCSequence_SetButtonAnim(HallOfFamePCWork *work, u32 id, u32 sequence, u32 next) {
    HallOfFamePCObj_SetAnim(work, id, sequence);
    work->animObj = id;
    work->animNext = next;
    return HALL_OF_FAME_PC_SEQUENCE_BUTTON_ANIM;
}

// Moves to another page, around the ends, and returns whether the page changed
static BOOL HallOfFamePCSequence_MovePage(HallOfFamePCWork *work, s8 move) {
    s8 old = work->page;

    work->page += move;
    if (work->page < 0) {
        work->page = work->pageMax - 1;
    } else if (work->page >= work->pageMax) {
        work->page = 0;
    }
    if (work->page != old) {
        return TRUE;
    }
    return FALSE;
}

static BOOL HallOfFamePCSequence_MovePokemon(HallOfFamePCWork *work, s8 move) {
    s8 old = work->pokemonPosition;

    work->pokemonPosition += move;
    if (work->pokemonPosition < 0) {
        work->pokemonPosition = work->teams[work->page].count - 1;
    } else if (work->pokemonPosition >= work->teams[work->page].count) {
        work->pokemonPosition = 0;
    }
    if (work->pokemonPosition != old) {
        return TRUE;
    }
    return FALSE;
}

static BOOL HallOfFamePCSequence_IsPokemonOnLeft(HallOfFamePCWork *work, s32 pos) {
    s16 x, y;

    HallOfFamePCObj_GetPosition(work, pos + HallOfFamePCObj_GetPokemonBase(work), &x, &y);
    if (x < 128) {
        return TRUE;
    }
    return FALSE;
}

// How many places apart two Pokémon are, going around the ring in a direction
static u8 HallOfFamePCSequence_CountTurnSteps(HallOfFamePCWork *work, s8 from, s8 to, s8 direction) {
    u8 i;

    for (i = 1; i < HALL_OF_FAME_TEAM_SIZE; i++) {
        from += direction;
        if (from < 0) {
            from = work->teams[work->page].count - 1;
        } else if (from >= work->teams[work->page].count) {
            from = 0;
        }
        if (from == to) {
            break;
        }
    }
    return i;
}

// Starts turning the ring by a number of places: each Pokémon goes to where the one that many places on is
static void HallOfFamePCSequence_SetTurn(HallOfFamePCWork *work, s8 move) {
    u32 i;
    s16 pos = work->pokemonPosition;
    s16 next = pos + move;
    s32 speed, places, frames;

    if (next < 0) {
        next += work->teams[work->page].count;
    } else if (next >= work->teams[work->page].count) {
        next -= work->teams[work->page].count;
    }

    for (i = 0; i < work->teams[work->page].count; i++) {
        work->angleNext[pos] = work->angle[next];
        work->fadeNext[pos] = work->fade[next];

        pos += move / MATH_ABS(move);
        if (pos < 0) {
            pos = work->teams[work->page].count - 1;
        } else if (pos >= work->teams[work->page].count) {
            pos = 0;
        }
        next += move / MATH_ABS(move);
        if (next < 0) {
            next = work->teams[work->page].count - 1;
        } else if (next >= work->teams[work->page].count) {
            next = 0;
        }
    }

    // The frames a place takes, for each place
    speed = MATH_ABS(work->speed);
    places = MATH_ABS(move);
    frames = sHallOfFamePCSequenceTurnAngle[work->teams[work->page].count - 1] / speed;
    work->stepCount = frames * places;
}

// Turns the ring a step, and returns whether it is still turning
static BOOL HallOfFamePCSequence_Turn(HallOfFamePCWork *work) {
    u32 i;
    u32 base = HallOfFamePCObj_GetPokemonBase(work);

    if (work->stepCount == 0) {
        for (i = 0; i < work->teams[work->page].count; i++) {
            work->angle[i] = work->angleNext[i];
            HallOfFamePCObj_SetPokemonPosition(work, base + i, work->angle[i]);
        }
        HallOfFamePCObj_SortPriority(work);
        return FALSE;
    }

    for (i = 0; i < work->teams[work->page].count; i++) {
        work->angle[i] += work->speed;
        if (work->angle[i] < 0) {
            work->angle[i] += 360;
        } else if (work->angle[i] >= 360) {
            work->angle[i] -= 360;
        }
        HallOfFamePCObj_SetPokemonPosition(work, base + i, work->angle[i]);
    }
    HallOfFamePCObj_SortPriority(work);
    work->stepCount--;
    return TRUE;
}
