#include "types.h"
#include "constants/sound.h"
#include "demo/hall_of_fame/hall_of_fame_demo.h"
#include "demo/hall_of_fame/hall_of_fame_main.h"
#include "demo/hall_of_fame/hall_of_fame_obj.h"
#include "demo/hall_of_fame/hall_of_fame_sequence.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_wipe.h"

// The Hall of Fame entry demo's sequences: the set-up, the first scene, which shows the team's Pokémon one by one,
// and the second, which shows the trainer with the team until a button is pressed (overlay 265). The file's name is
// a guess, after the Hall of Fame PC's hall_of_fame_pc_seq.c

// The sequences, which return the one to run next
enum {
    SEQUENCE_INIT,
    SEQUENCE_RELEASE,
    SEQUENCE_WIPE,
    SEQUENCE_WAIT,
    SEQUENCE_1ST_INIT,
    SEQUENCE_1ST_MAIN,
    SEQUENCE_1ST_EXIT,
    SEQUENCE_2ND_INIT,
    SEQUENCE_2ND_MAIN,
    SEQUENCE_2ND_EXIT,
    SEQUENCE_END,
};

typedef int (*HallOfFameDemoSequenceFunction)(HallOfFameDemoWork *wk);

// The steps of the first part, which shows each Pokémon: a sprite slides in, then the plates, and all slide out
enum {
    FIRST_STEP_WAIT,
    FIRST_STEP_SOUND,
    FIRST_STEP_WAIT_SOUND,
    FIRST_STEP_SHOW_POKEMON,
    FIRST_STEP_SLIDE_BACK_SPRITE,
    FIRST_STEP_TYPE_PARTICLES,
    FIRST_STEP_NAME_PARTICLE_1,
    FIRST_STEP_SLIDE_TITLE,
    FIRST_STEP_NAME_PARTICLE_0,
    FIRST_STEP_SLIDE_NAME,
    FIRST_STEP_SLIDE_FRONT_SPRITE,
    FIRST_STEP_CRY,
    FIRST_STEP_WAIT_CRY,
    FIRST_STEP_SLIDE_OUT_SPRITE,
    FIRST_STEP_SLIDE_OUT_NAME,
    FIRST_STEP_SLIDE_OUT_TITLE,
    FIRST_STEP_NEXT,
};

// The steps of the second part, in which the trainer drops in and the Pokémon cross the screen
enum {
    SECOND_STEP_WAIT,
    SECOND_STEP_SOUND,
    SECOND_STEP_DROP_TRAINERS,
    SECOND_STEP_OPEN_PLATES,
    SECOND_STEP_WAIT_PLATES,
    SECOND_STEP_SHOW_PLAYER,
    SECOND_STEP_SHOW_TITLE,
    SECOND_STEP_CONFETTI,
    SECOND_STEP_WAIT_POKEMON,
    SECOND_STEP_SLIDE_IN_POKEMON,
    SECOND_STEP_HOLD_POKEMON,
    SECOND_STEP_SLIDE_OUT_POKEMON,
};

static int HallOfFameDemoSequence_Init(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Release(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Wipe(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Wait(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Init1st(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Exit1st(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Main1st(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Init2nd(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Exit2nd(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_Main2nd(HallOfFameDemoWork *wk);
static int HallOfFameDemoSequence_SetFadeIn(HallOfFameDemoWork *wk, int next);
static int HallOfFameDemoSequence_SetFadeOut(HallOfFameDemoWork *wk, int next, int division);
static int HallOfFameDemoSequence_SetWait(HallOfFameDemoWork *wk, int wait);
static void HallOfFameDemoSequence_InitShake(HallOfFameDemoWork *wk);
static BOOL HallOfFameDemoSequence_Shake(HallOfFameDemoWork *wk, u32 id);
static void HallOfFameDemoSequence_RotateBg(HallOfFameDemoWork *wk);

static const HallOfFameDemoSequenceFunction sHallOfFameDemoSequenceFunctions[] = {
    HallOfFameDemoSequence_Init,    HallOfFameDemoSequence_Release, HallOfFameDemoSequence_Wipe,
    HallOfFameDemoSequence_Wait,    HallOfFameDemoSequence_Init1st, HallOfFameDemoSequence_Main1st,
    HallOfFameDemoSequence_Exit1st, HallOfFameDemoSequence_Init2nd, HallOfFameDemoSequence_Main2nd,
    HallOfFameDemoSequence_Exit2nd,
};

BOOL HallOfFameDemoSequence_Main(HallOfFameDemoWork *wk) {
    wk->mainSequence = sHallOfFameDemoSequenceFunctions[wk->mainSequence](wk);
    if (wk->mainSequence == SEQUENCE_END) {
        return FALSE;
    }
    if (wk->scene == HALL_OF_FAME_DEMO_SCENE_1ST) {
        HallOfFameDemoObj_Main1st(wk);
        HallOfFameDemoMain_MainDouble3D(wk);
    } else if (wk->scene == HALL_OF_FAME_DEMO_SCENE_2ND) {
        HallOfFameDemoObj_Main2nd(wk);
        HallOfFameDemoMain_Main3D(wk);
        HallOfFameDemoSequence_RotateBg(wk);
    }
    return TRUE;
}

static int HallOfFameDemoSequence_Init(HallOfFameDemoWork *wk) {
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    HallOfFameDemoMain_InitBg();
    HallOfFameDemoMain_InitMessage(wk);
    HallOfFameDemoMain_InitSound(wk);
    HallOfFameDemoMain_GetPokemonMax(wk);
    return SEQUENCE_1ST_INIT;
}

static int HallOfFameDemoSequence_Release(HallOfFameDemoWork *wk) {
    HallOfFameDemoMain_ExitSound(wk);
    HallOfFameDemoMain_ExitMessage(wk);
    HallOfFameDemoMain_ExitBg();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    return SEQUENCE_END;
}

static int HallOfFameDemoSequence_Wipe(HallOfFameDemoWork *wk) {
    if (GFL_WipeIsFinished() == TRUE) {
        return wk->nextSequence;
    }
    return SEQUENCE_WIPE;
}

static int HallOfFameDemoSequence_Wait(HallOfFameDemoWork *wk) {
    if (wk->count == 0) {
        return wk->nextSequence;
    }
    wk->count--;
    return SEQUENCE_WAIT;
}

static int HallOfFameDemoSequence_Init1st(HallOfFameDemoWork *wk) {
    HallOfFameDemoMain_InitVram(0);
    HallOfFameDemoMain_InitBgMode();
    HallOfFameDemoMain_Init3D(wk);
    HallOfFameDemoMain_InitParticle();
    HallOfFameDemoMain_InitDouble3D();
    HallOfFameDemoObj_Init(wk, 0);
    HallOfFameDemoObj_Init1st(wk);
    HallOfFameDemoMain_SetBlendAlpha();
    HallOfFameDemoMain_InitVBlank1st(wk);
    wk->scene = HALL_OF_FAME_DEMO_SCENE_1ST;
    return SEQUENCE_1ST_MAIN;
}

static int HallOfFameDemoSequence_Exit1st(HallOfFameDemoWork *wk) {
    HallOfFameDemoMain_ExitVBlank(wk);
    G2_BlendNone();
    G2S_BlendNone();
    HallOfFameDemoObj_Exit1st(wk);
    HallOfFameDemoObj_Exit(wk);
    HallOfFameDemoMain_ExitDouble3D();
    HallOfFameDemoMain_ExitParticle();
    HallOfFameDemoMain_Exit3D(wk);
    wk->scene = HALL_OF_FAME_DEMO_SCENE_NONE;
    return SEQUENCE_2ND_INIT;
}

// Shows a Pokémon: its sprites slide in from the left, the title and name plates from both sides, each shaking as
// it stops, then the Pokémon cries and all slide out again
static int HallOfFameDemoSequence_Main1st(HallOfFameDemoWork *wk) {
    switch (wk->subSequence) {
    case FIRST_STEP_WAIT:
        wk->subSequence++;
        return HallOfFameDemoSequence_SetWait(wk, 32);
    case FIRST_STEP_SOUND:
        GFL_SoundSEPlay(SEQ_SE_DDEMO_02A);
        wk->subSequence++;
        break;
    case FIRST_STEP_WAIT_SOUND:
        wk->count++;
        if (wk->count == 48) {
            GFL_SoundSEPlay(SEQ_SE_DDEMO_02B);
            wk->count = 0;
            wk->subSequence++;
        }
        break;
    case FIRST_STEP_SHOW_POKEMON:
        if (GFL_SoundIsPlaying(SEQ_SE_DDEMO_02B) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DDEMO_01);
            HallOfFameDemoMain_GetPokemonData(wk);
            HallOfFameDemoMain_LoadPokemonVoice(wk);
            HallOfFameDemoMain_CreateTypeParticle(wk);
            HallOfFameDemoMain_CreateNameParticle(wk);
            HallOfFameDemoObj_AddPokemon(wk);
            HallOfFameDemoObj_PrintPokemonInfo(wk);
            HallOfFameDemoObj_MoveFontOam(wk);
            HallOfFameDemoObj_LoadTypePalette(wk);
            wk->subSequence++;
            return HallOfFameDemoSequence_SetFadeIn(wk, SEQUENCE_1ST_MAIN);
        }
        break;
    case FIRST_STEP_SLIDE_BACK_SPRITE:
        if (wk->count == 22) {
            wk->subSequence++;
            return HallOfFameDemoSequence_SetWait(wk, 8);
        }
        HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_BACK, -16, 0);
        wk->count++;
        break;
    case FIRST_STEP_TYPE_PARTICLES:
        HallOfFameDemoMain_SetTypeParticle(wk, 0);
        HallOfFameDemoMain_SetTypeParticle(wk, 1);
        wk->subSequence++;
        return HallOfFameDemoSequence_SetWait(wk, 8);
    case FIRST_STEP_NAME_PARTICLE_1:
        HallOfFameDemoMain_SetNameParticle(wk, 1);
        wk->subSequence++;
        // fallthrough
    case FIRST_STEP_SLIDE_TITLE: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, &x, &y);
        if (x != 168) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, 16, 0);
        } else {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            HallOfFameDemoSequence_InitShake(wk);
            wk->shakeBaseX = x;
            wk->shakeBaseY = y;
            wk->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(wk);
        break;
    }
    case FIRST_STEP_NAME_PARTICLE_0:
        HallOfFameDemoMain_SetNameParticle(wk, 0);
        wk->subSequence++;
        // fallthrough
    case FIRST_STEP_SLIDE_NAME: {
        BOOL shaking = HallOfFameDemoSequence_Shake(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE);
        s16 x, y;

        HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, &x, &y);
        if (x != 88) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, -16, 0);
        } else if (shaking == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            HallOfFameDemoSequence_InitShake(wk);
            wk->shakeBaseX = x;
            wk->shakeBaseY = y;
            wk->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(wk);
        break;
    }
    case FIRST_STEP_SLIDE_FRONT_SPRITE: {
        BOOL shaking = HallOfFameDemoSequence_Shake(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME);
        s16 x, y;

        HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, &x, &y);
        if (x != 48) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, 16, 0);
        } else if (shaking == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            HallOfFameDemoSequence_InitShake(wk);
            wk->shakeBaseX = x;
            wk->shakeBaseY = y;
            wk->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(wk);
        break;
    }
    case FIRST_STEP_CRY:
        if (HallOfFameDemoSequence_Shake(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT) == FALSE) {
            PokemonVoice_StartPlayback(wk->voice);
            HallOfFameDemoObj_SetVisible(wk, HALL_OF_FAME_DEMO_OBJ_FLASH, TRUE);
            HallOfFameDemoObj_SetAnim(wk, HALL_OF_FAME_DEMO_OBJ_FLASH, 6);
            wk->subSequence++;
            return HallOfFameDemoSequence_SetWait(wk, 128);
        }
        break;
    case FIRST_STEP_WAIT_CRY:
        if (PokemonVoice_IsPlaying(wk->voice) == FALSE &&
            HallOfFameDemoObj_IsAnimating(wk, HALL_OF_FAME_DEMO_OBJ_FLASH) == FALSE) {
            wk->subSequence++;
        }
        break;
    case FIRST_STEP_SLIDE_OUT_SPRITE: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, &x, &y);
        if (x != -48) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, -16, 0);
        } else {
            wk->subSequence++;
        }
        break;
    }
    case FIRST_STEP_SLIDE_OUT_NAME: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, &x, &y);
        if (x != 264) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, 16, 0);
        } else {
            wk->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(wk);
        break;
    }
    case FIRST_STEP_SLIDE_OUT_TITLE: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, &x, &y);
        if (x != -8) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, -16, 0);
            HallOfFameDemoObj_MoveFontOam(wk);
            break;
        }
        wk->subSequence++;
        return HallOfFameDemoSequence_SetFadeOut(wk, SEQUENCE_1ST_MAIN, 6);
    }
    case FIRST_STEP_NEXT:
        HallOfFameDemoMain_DeleteNameParticle(wk);
        HallOfFameDemoMain_DeleteTypeParticle(wk);
        wk->monIndex++;
        if (wk->monIndex == wk->monCount) {
            wk->monIndex = 0;
            wk->subSequence = FIRST_STEP_WAIT;
            return SEQUENCE_1ST_EXIT;
        }
        wk->subSequence = FIRST_STEP_SHOW_POKEMON;
        break;
    }
    return SEQUENCE_1ST_MAIN;
}

static int HallOfFameDemoSequence_Init2nd(HallOfFameDemoWork *wk) {
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
    HallOfFameDemoMain_InitVram(1);
    HallOfFameDemoMain_InitBgMode();
    HallOfFameDemoMain_InitBg2nd();
    HallOfFameDemoMain_LoadBg();
    HallOfFameDemoMain_Init3D(wk);
    HallOfFameDemoMain_InitMultiCellSprite(wk);
    HallOfFameDemoObj_Init(wk, 1);
    HallOfFameDemoObj_Init2nd(wk);
    HallOfFameDemoMain_InitVBlank2nd(wk);
    wk->scene = HALL_OF_FAME_DEMO_SCENE_2ND;
    return HallOfFameDemoSequence_SetFadeIn(wk, SEQUENCE_2ND_MAIN);
}

static int HallOfFameDemoSequence_Exit2nd(HallOfFameDemoWork *wk) {
    HallOfFameDemoMain_ExitVBlank(wk);
    HallOfFameDemoObj_Exit2nd(wk);
    HallOfFameDemoObj_Exit(wk);
    HallOfFameDemoMain_ExitBg2nd();
    HallOfFameDemoMain_ExitMultiCellSprite(wk);
    HallOfFameDemoMain_Exit3D(wk);
    wk->scene = HALL_OF_FAME_DEMO_SCENE_NONE;
    return SEQUENCE_RELEASE;
}

// The trainer drops in on both screens and the plates open, then the team's Pokémon cross the screen in turn, again
// and again, until A, B or a touch ends the demo
static int HallOfFameDemoSequence_Main2nd(HallOfFameDemoWork *wk) {
    if (wk->end == TRUE && GFL_WipeIsFinished() == TRUE && GFL_SoundBGMIsFading() == FALSE) {
        GFL_SoundBGMStopImmediate();
        return SEQUENCE_2ND_EXIT;
    }
    switch (wk->subSequence) {
    case SECOND_STEP_WAIT:
        wk->subSequence++;
        return HallOfFameDemoSequence_SetWait(wk, 32);
    case SECOND_STEP_SOUND:
        GFL_SoundSEPlay(SEQ_SE_DDEMO_03);
        wk->subSequence++;
        break;
    case SECOND_STEP_DROP_TRAINERS:
        if (wk->count != 51) {
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_TRAINER_MAIN, 0, 8);
            HallOfFameDemoObj_Move(wk, HALL_OF_FAME_DEMO_OBJ_TRAINER_SUB, 0, 8);
            wk->count++;
        } else {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            wk->subSequence++;
            return HallOfFameDemoSequence_SetWait(wk, 32);
        }
        break;
    case SECOND_STEP_OPEN_PLATES:
        HallOfFameDemoObj_SetVisible(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER, TRUE);
        HallOfFameDemoObj_SetVisible(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_LOWER, TRUE);
        HallOfFameDemoObj_SetAnim(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER, 2);
        HallOfFameDemoObj_SetAnim(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_LOWER, 2);
        wk->subSequence++;
        break;
    case SECOND_STEP_WAIT_PLATES:
        if (HallOfFameDemoObj_IsAnimating(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DDEMO_04);
            wk->subSequence++;
            return HallOfFameDemoSequence_SetWait(wk, 16);
        }
        break;
    case SECOND_STEP_SHOW_PLAYER:
        HallOfFameDemoObj_SetFontOamVisible(wk, HALL_OF_FAME_DEMO_FOAM_PLAYER, TRUE);
        wk->subSequence++;
        return HallOfFameDemoSequence_SetWait(wk, 32);
    case SECOND_STEP_SHOW_TITLE:
        HallOfFameDemoObj_SetFontOamVisible(wk, HALL_OF_FAME_DEMO_FOAM_TITLE_2ND, TRUE);
        wk->subSequence++;
        break;
    case SECOND_STEP_CONFETTI:
        if (wk->count == 300) {
            wk->count = 0;
            wk->subSequence++;
        } else {
            wk->count++;
        }
        break;
    case SECOND_STEP_WAIT_POKEMON: {
        BOOL start = FALSE;

        if (wk->monIndex == 0) {
            if (wk->count == 256) {
                start = TRUE;
            }
        } else {
            if (wk->count == 128) {
                start = TRUE;
            }
        }
        if (start == TRUE) {
            HallOfFameDemoMain_AddMultiCellSprite(wk);
            wk->count = 0;
            wk->subSequence++;
        } else {
            wk->count++;
        }
        break;
    }
    case SECOND_STEP_SLIDE_IN_POKEMON:
        if (wk->count != 20) {
            HallOfFameDemoMain_MoveMultiCellSprite(wk, -8);
            wk->count++;
        } else {
            MultiCellSprite_ResumeAnimation(wk->multiCellSprite);
            wk->count = 0;
            wk->subSequence++;
        }
        break;
    case SECOND_STEP_HOLD_POKEMON:
        if (wk->count != 128) {
            wk->count++;
        } else {
            HallOfFameDemoMain_SetMultiCellSpriteCallBack(wk);
            wk->count = 0;
            wk->subSequence++;
        }
        break;
    case SECOND_STEP_SLIDE_OUT_POKEMON:
        if (wk->multiCellSpriteAnimEnd != FALSE) {
            if (wk->count != 24) {
                HallOfFameDemoMain_MoveMultiCellSprite(wk, -8);
                wk->count++;
            } else {
                HallOfFameDemoMain_DelMultiCellSprite(wk);
                wk->count = 0;
                wk->monIndex++;
                if (wk->monIndex == wk->monCount) {
                    wk->monIndex = 0;
                }
                wk->subSequence = SECOND_STEP_WAIT_POKEMON;
            }
        }
        break;
    }
    if (wk->subSequence >= SECOND_STEP_SHOW_TITLE) {
        HallOfFameDemoObj_MainConfetti(wk);
    }
    if (wk->subSequence >= SECOND_STEP_WAIT_POKEMON && wk->end == FALSE) {
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() == TRUE) {
            wk->end = TRUE;
            GFL_SoundBGMFadeOut(220);
            HallOfFameDemoSequence_SetFadeOut(wk, SEQUENCE_2ND_EXIT, 188);
        }
    }
    return SEQUENCE_2ND_MAIN;
}

static int HallOfFameDemoSequence_SetFadeIn(HallOfFameDemoWork *wk, int next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_HALL_OF_FAME_DEMO);
    wk->nextSequence = next;
    return SEQUENCE_WIPE;
}

static int HallOfFameDemoSequence_SetFadeOut(HallOfFameDemoWork *wk, int next, int division) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, division, 1,
                HEAPID_HALL_OF_FAME_DEMO);
    wk->nextSequence = next;
    return SEQUENCE_WIPE;
}

// Waits for the given frames, then goes on with the sequence that runs
static int HallOfFameDemoSequence_SetWait(HallOfFameDemoWork *wk, int wait) {
    wk->count = wait;
    wk->nextSequence = wk->mainSequence;
    return SEQUENCE_WAIT;
}

static void HallOfFameDemoSequence_InitShake(HallOfFameDemoWork *wk) {
    u32 i;

    wk->shakeIndex = 0;
    for (i = 0; i < HALL_OF_FAME_DEMO_SHAKE_COUNT; i++) {
        wk->shakeX[i] = GFL_RandomLC(8) - 4;
        wk->shakeY[i] = GFL_RandomLC(8) - 4;
    }
}

// Moves an actor to the next place of the shake, or back in place and returns FALSE once it is over
static BOOL HallOfFameDemoSequence_Shake(HallOfFameDemoWork *wk, u32 id) {
    if (wk->shakeIndex == HALL_OF_FAME_DEMO_SHAKE_COUNT) {
        HallOfFameDemoObj_SetPosition(wk, id, wk->shakeBaseX, wk->shakeBaseY);
        return FALSE;
    }
    HallOfFameDemoObj_SetPosition(wk, id, wk->shakeBaseX + wk->shakeX[wk->shakeIndex],
                                  wk->shakeBaseY + wk->shakeY[wk->shakeIndex]);
    wk->shakeIndex++;
    return TRUE;
}

static void HallOfFameDemoSequence_RotateBg(HallOfFameDemoWork *wk) {
    GFL_BGSystemRotateBGRequest(3, BG_ROTATE_ADD, 1);
    GFL_BGSystemRotateBGRequest(BGSYS_BG_SUB + 3, BG_ROTATE_ADD, 1);
}
