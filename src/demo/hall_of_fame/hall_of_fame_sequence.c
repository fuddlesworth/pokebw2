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

typedef int (*HallOfFameDemoSequenceFunction)(HallOfFameDemoWork *work);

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

static int HallOfFameDemoSequence_Init(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Release(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Wipe(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Wait(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Init1st(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Exit1st(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Main1st(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Init2nd(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Exit2nd(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_Main2nd(HallOfFameDemoWork *work);
static int HallOfFameDemoSequence_SetFadeIn(HallOfFameDemoWork *work, int next);
static int HallOfFameDemoSequence_SetFadeOut(HallOfFameDemoWork *work, int next, int division);
static int HallOfFameDemoSequence_SetWait(HallOfFameDemoWork *work, int wait);
static void HallOfFameDemoSequence_InitShake(HallOfFameDemoWork *work);
static BOOL HallOfFameDemoSequence_Shake(HallOfFameDemoWork *work, u32 id);
static void HallOfFameDemoSequence_RotateBg(HallOfFameDemoWork *work);

static const HallOfFameDemoSequenceFunction sHallOfFameDemoSequenceFunctions[] = {
    HallOfFameDemoSequence_Init,    HallOfFameDemoSequence_Release, HallOfFameDemoSequence_Wipe,
    HallOfFameDemoSequence_Wait,    HallOfFameDemoSequence_Init1st, HallOfFameDemoSequence_Main1st,
    HallOfFameDemoSequence_Exit1st, HallOfFameDemoSequence_Init2nd, HallOfFameDemoSequence_Main2nd,
    HallOfFameDemoSequence_Exit2nd,
};

BOOL HallOfFameDemoSequence_Main(HallOfFameDemoWork *work) {
    work->mainSequence = sHallOfFameDemoSequenceFunctions[work->mainSequence](work);
    if (work->mainSequence == SEQUENCE_END) {
        return FALSE;
    }
    if (work->scene == HALL_OF_FAME_DEMO_SCENE_1ST) {
        HallOfFameDemoObj_Main1st(work);
        HallOfFameDemoMain_MainDouble3D(work);
    } else if (work->scene == HALL_OF_FAME_DEMO_SCENE_2ND) {
        HallOfFameDemoObj_Main2nd(work);
        HallOfFameDemoMain_Main3D(work);
        HallOfFameDemoSequence_RotateBg(work);
    }
    return TRUE;
}

static int HallOfFameDemoSequence_Init(HallOfFameDemoWork *work) {
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    HallOfFameDemoMain_InitBg();
    HallOfFameDemoMain_InitMessage(work);
    HallOfFameDemoMain_InitSound(work);
    HallOfFameDemoMain_GetPokemonMax(work);
    return SEQUENCE_1ST_INIT;
}

static int HallOfFameDemoSequence_Release(HallOfFameDemoWork *work) {
    HallOfFameDemoMain_ExitSound(work);
    HallOfFameDemoMain_ExitMessage(work);
    HallOfFameDemoMain_ExitBg();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    return SEQUENCE_END;
}

static int HallOfFameDemoSequence_Wipe(HallOfFameDemoWork *work) {
    if (GFL_WipeIsFinished() == TRUE) {
        return work->nextSequence;
    }
    return SEQUENCE_WIPE;
}

static int HallOfFameDemoSequence_Wait(HallOfFameDemoWork *work) {
    if (work->count == 0) {
        return work->nextSequence;
    }
    work->count--;
    return SEQUENCE_WAIT;
}

static int HallOfFameDemoSequence_Init1st(HallOfFameDemoWork *work) {
    HallOfFameDemoMain_InitVram(0);
    HallOfFameDemoMain_InitBgMode();
    HallOfFameDemoMain_Init3D(work);
    HallOfFameDemoMain_InitParticle();
    HallOfFameDemoMain_InitDouble3D();
    HallOfFameDemoObj_Init(work, 0);
    HallOfFameDemoObj_Init1st(work);
    HallOfFameDemoMain_SetBlendAlpha();
    HallOfFameDemoMain_InitVBlank1st(work);
    work->scene = HALL_OF_FAME_DEMO_SCENE_1ST;
    return SEQUENCE_1ST_MAIN;
}

static int HallOfFameDemoSequence_Exit1st(HallOfFameDemoWork *work) {
    HallOfFameDemoMain_ExitVBlank(work);
    G2_BlendNone();
    G2S_BlendNone();
    HallOfFameDemoObj_Exit1st(work);
    HallOfFameDemoObj_Exit(work);
    HallOfFameDemoMain_ExitDouble3D();
    HallOfFameDemoMain_ExitParticle();
    HallOfFameDemoMain_Exit3D(work);
    work->scene = HALL_OF_FAME_DEMO_SCENE_NONE;
    return SEQUENCE_2ND_INIT;
}

// Shows a Pokémon: its sprites slide in from the left, the title and name plates from both sides, each shaking as
// it stops, then the Pokémon cries and all slide out again
static int HallOfFameDemoSequence_Main1st(HallOfFameDemoWork *work) {
    switch (work->subSequence) {
    case FIRST_STEP_WAIT:
        work->subSequence++;
        return HallOfFameDemoSequence_SetWait(work, 32);
    case FIRST_STEP_SOUND:
        GFL_SoundSEPlay(SEQ_SE_DDEMO_02A);
        work->subSequence++;
        break;
    case FIRST_STEP_WAIT_SOUND:
        work->count++;
        if (work->count == 48) {
            GFL_SoundSEPlay(SEQ_SE_DDEMO_02B);
            work->count = 0;
            work->subSequence++;
        }
        break;
    case FIRST_STEP_SHOW_POKEMON:
        if (GFL_SoundIsPlaying(SEQ_SE_DDEMO_02B) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DDEMO_01);
            HallOfFameDemoMain_GetPokemonData(work);
            HallOfFameDemoMain_LoadPokemonVoice(work);
            HallOfFameDemoMain_CreateTypeParticle(work);
            HallOfFameDemoMain_CreateNameParticle(work);
            HallOfFameDemoObj_AddPokemon(work);
            HallOfFameDemoObj_PrintPokemonInfo(work);
            HallOfFameDemoObj_MoveFontOam(work);
            HallOfFameDemoObj_LoadTypePalette(work);
            work->subSequence++;
            return HallOfFameDemoSequence_SetFadeIn(work, SEQUENCE_1ST_MAIN);
        }
        break;
    case FIRST_STEP_SLIDE_BACK_SPRITE:
        if (work->count == 22) {
            work->subSequence++;
            return HallOfFameDemoSequence_SetWait(work, 8);
        }
        HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_POKEMON_BACK, -16, 0);
        work->count++;
        break;
    case FIRST_STEP_TYPE_PARTICLES:
        HallOfFameDemoMain_SetTypeParticle(work, 0);
        HallOfFameDemoMain_SetTypeParticle(work, 1);
        work->subSequence++;
        return HallOfFameDemoSequence_SetWait(work, 8);
    case FIRST_STEP_NAME_PARTICLE_1:
        HallOfFameDemoMain_SetNameParticle(work, 1);
        work->subSequence++;
        // fallthrough
    case FIRST_STEP_SLIDE_TITLE: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(work, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, &x, &y);
        if (x != 168) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, 16, 0);
        } else {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            HallOfFameDemoSequence_InitShake(work);
            work->shakeBaseX = x;
            work->shakeBaseY = y;
            work->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(work);
        break;
    }
    case FIRST_STEP_NAME_PARTICLE_0:
        HallOfFameDemoMain_SetNameParticle(work, 0);
        work->subSequence++;
        // fallthrough
    case FIRST_STEP_SLIDE_NAME: {
        BOOL shaking = HallOfFameDemoSequence_Shake(work, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE);
        s16 x, y;

        HallOfFameDemoObj_GetPosition(work, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, &x, &y);
        if (x != 88) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, -16, 0);
        } else if (shaking == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            HallOfFameDemoSequence_InitShake(work);
            work->shakeBaseX = x;
            work->shakeBaseY = y;
            work->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(work);
        break;
    }
    case FIRST_STEP_SLIDE_FRONT_SPRITE: {
        BOOL shaking = HallOfFameDemoSequence_Shake(work, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME);
        s16 x, y;

        HallOfFameDemoObj_GetPosition(work, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, &x, &y);
        if (x != 48) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, 16, 0);
        } else if (shaking == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            HallOfFameDemoSequence_InitShake(work);
            work->shakeBaseX = x;
            work->shakeBaseY = y;
            work->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(work);
        break;
    }
    case FIRST_STEP_CRY:
        if (HallOfFameDemoSequence_Shake(work, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT) == FALSE) {
            PokemonVoice_StartPlayback(work->voice);
            HallOfFameDemoObj_SetVisible(work, HALL_OF_FAME_DEMO_OBJ_FLASH, TRUE);
            HallOfFameDemoObj_SetAnim(work, HALL_OF_FAME_DEMO_OBJ_FLASH, 6);
            work->subSequence++;
            return HallOfFameDemoSequence_SetWait(work, 128);
        }
        break;
    case FIRST_STEP_WAIT_CRY:
        if (PokemonVoice_IsPlaying(work->voice) == FALSE &&
            HallOfFameDemoObj_IsAnimating(work, HALL_OF_FAME_DEMO_OBJ_FLASH) == FALSE) {
            work->subSequence++;
        }
        break;
    case FIRST_STEP_SLIDE_OUT_SPRITE: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(work, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, &x, &y);
        if (x != -48) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT, -16, 0);
        } else {
            work->subSequence++;
        }
        break;
    }
    case FIRST_STEP_SLIDE_OUT_NAME: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(work, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, &x, &y);
        if (x != 264) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, 16, 0);
        } else {
            work->subSequence++;
        }
        HallOfFameDemoObj_MoveFontOam(work);
        break;
    }
    case FIRST_STEP_SLIDE_OUT_TITLE: {
        s16 x, y;

        HallOfFameDemoObj_GetPosition(work, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, &x, &y);
        if (x != -8) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, -16, 0);
            HallOfFameDemoObj_MoveFontOam(work);
            break;
        }
        work->subSequence++;
        return HallOfFameDemoSequence_SetFadeOut(work, SEQUENCE_1ST_MAIN, 6);
    }
    case FIRST_STEP_NEXT:
        HallOfFameDemoMain_DeleteNameParticle(work);
        HallOfFameDemoMain_DeleteTypeParticle(work);
        work->monIndex++;
        if (work->monIndex == work->monCount) {
            work->monIndex = 0;
            work->subSequence = FIRST_STEP_WAIT;
            return SEQUENCE_1ST_EXIT;
        }
        work->subSequence = FIRST_STEP_SHOW_POKEMON;
        break;
    }
    return SEQUENCE_1ST_MAIN;
}

static int HallOfFameDemoSequence_Init2nd(HallOfFameDemoWork *work) {
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
    HallOfFameDemoMain_InitVram(1);
    HallOfFameDemoMain_InitBgMode();
    HallOfFameDemoMain_InitBg2nd();
    HallOfFameDemoMain_LoadBg();
    HallOfFameDemoMain_Init3D(work);
    HallOfFameDemoMain_InitMultiCellSprite(work);
    HallOfFameDemoObj_Init(work, 1);
    HallOfFameDemoObj_Init2nd(work);
    HallOfFameDemoMain_InitVBlank2nd(work);
    work->scene = HALL_OF_FAME_DEMO_SCENE_2ND;
    return HallOfFameDemoSequence_SetFadeIn(work, SEQUENCE_2ND_MAIN);
}

static int HallOfFameDemoSequence_Exit2nd(HallOfFameDemoWork *work) {
    HallOfFameDemoMain_ExitVBlank(work);
    HallOfFameDemoObj_Exit2nd(work);
    HallOfFameDemoObj_Exit(work);
    HallOfFameDemoMain_ExitBg2nd();
    HallOfFameDemoMain_ExitMultiCellSprite(work);
    HallOfFameDemoMain_Exit3D(work);
    work->scene = HALL_OF_FAME_DEMO_SCENE_NONE;
    return SEQUENCE_RELEASE;
}

// The trainer drops in on both screens and the plates open, then the team's Pokémon cross the screen in turn, again
// and again, until A, B or a touch ends the demo
static int HallOfFameDemoSequence_Main2nd(HallOfFameDemoWork *work) {
    if (work->end == TRUE && GFL_WipeIsFinished() == TRUE && GFL_SoundBGMIsFading() == FALSE) {
        GFL_SoundBGMStopImmediate();
        return SEQUENCE_2ND_EXIT;
    }
    switch (work->subSequence) {
    case SECOND_STEP_WAIT:
        work->subSequence++;
        return HallOfFameDemoSequence_SetWait(work, 32);
    case SECOND_STEP_SOUND:
        GFL_SoundSEPlay(SEQ_SE_DDEMO_03);
        work->subSequence++;
        break;
    case SECOND_STEP_DROP_TRAINERS:
        if (work->count != 51) {
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_TRAINER_MAIN, 0, 8);
            HallOfFameDemoObj_Move(work, HALL_OF_FAME_DEMO_OBJ_TRAINER_SUB, 0, 8);
            work->count++;
        } else {
            GFL_SoundSEPlay(SEQ_SE_ROTATION_B);
            work->subSequence++;
            return HallOfFameDemoSequence_SetWait(work, 32);
        }
        break;
    case SECOND_STEP_OPEN_PLATES:
        HallOfFameDemoObj_SetVisible(work, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER, TRUE);
        HallOfFameDemoObj_SetVisible(work, HALL_OF_FAME_DEMO_OBJ_PLATE_LOWER, TRUE);
        HallOfFameDemoObj_SetAnim(work, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER, 2);
        HallOfFameDemoObj_SetAnim(work, HALL_OF_FAME_DEMO_OBJ_PLATE_LOWER, 2);
        work->subSequence++;
        break;
    case SECOND_STEP_WAIT_PLATES:
        if (HallOfFameDemoObj_IsAnimating(work, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_DDEMO_04);
            work->subSequence++;
            return HallOfFameDemoSequence_SetWait(work, 16);
        }
        break;
    case SECOND_STEP_SHOW_PLAYER:
        HallOfFameDemoObj_SetFontOamVisible(work, HALL_OF_FAME_DEMO_FOAM_PLAYER, TRUE);
        work->subSequence++;
        return HallOfFameDemoSequence_SetWait(work, 32);
    case SECOND_STEP_SHOW_TITLE:
        HallOfFameDemoObj_SetFontOamVisible(work, HALL_OF_FAME_DEMO_FOAM_TITLE_2ND, TRUE);
        work->subSequence++;
        break;
    case SECOND_STEP_CONFETTI:
        if (work->count == 300) {
            work->count = 0;
            work->subSequence++;
        } else {
            work->count++;
        }
        break;
    case SECOND_STEP_WAIT_POKEMON: {
        BOOL start = FALSE;

        if (work->monIndex == 0) {
            if (work->count == 256) {
                start = TRUE;
            }
        } else {
            if (work->count == 128) {
                start = TRUE;
            }
        }
        if (start == TRUE) {
            HallOfFameDemoMain_AddMultiCellSprite(work);
            work->count = 0;
            work->subSequence++;
        } else {
            work->count++;
        }
        break;
    }
    case SECOND_STEP_SLIDE_IN_POKEMON:
        if (work->count != 20) {
            HallOfFameDemoMain_MoveMultiCellSprite(work, -8);
            work->count++;
        } else {
            MultiCellSprite_ResumeAnimation(work->multiCellSprite);
            work->count = 0;
            work->subSequence++;
        }
        break;
    case SECOND_STEP_HOLD_POKEMON:
        if (work->count != 128) {
            work->count++;
        } else {
            HallOfFameDemoMain_SetMultiCellSpriteCallBack(work);
            work->count = 0;
            work->subSequence++;
        }
        break;
    case SECOND_STEP_SLIDE_OUT_POKEMON:
        if (work->multiCellSpriteAnimEnd != FALSE) {
            if (work->count != 24) {
                HallOfFameDemoMain_MoveMultiCellSprite(work, -8);
                work->count++;
            } else {
                HallOfFameDemoMain_DelMultiCellSprite(work);
                work->count = 0;
                work->monIndex++;
                if (work->monIndex == work->monCount) {
                    work->monIndex = 0;
                }
                work->subSequence = SECOND_STEP_WAIT_POKEMON;
            }
        }
        break;
    }
    if (work->subSequence >= SECOND_STEP_SHOW_TITLE) {
        HallOfFameDemoObj_MainConfetti(work);
    }
    if (work->subSequence >= SECOND_STEP_WAIT_POKEMON && work->end == FALSE) {
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() == TRUE) {
            work->end = TRUE;
            GFL_SoundBGMFadeOut(220);
            HallOfFameDemoSequence_SetFadeOut(work, SEQUENCE_2ND_EXIT, 188);
        }
    }
    return SEQUENCE_2ND_MAIN;
}

static int HallOfFameDemoSequence_SetFadeIn(HallOfFameDemoWork *work, int next) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_HALL_OF_FAME_DEMO);
    work->nextSequence = next;
    return SEQUENCE_WIPE;
}

static int HallOfFameDemoSequence_SetFadeOut(HallOfFameDemoWork *work, int next, int division) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, division, 1,
                HEAPID_HALL_OF_FAME_DEMO);
    work->nextSequence = next;
    return SEQUENCE_WIPE;
}

// Waits for the given frames, then goes on with the sequence that runs
static int HallOfFameDemoSequence_SetWait(HallOfFameDemoWork *work, int wait) {
    work->count = wait;
    work->nextSequence = work->mainSequence;
    return SEQUENCE_WAIT;
}

static void HallOfFameDemoSequence_InitShake(HallOfFameDemoWork *work) {
    u32 i;

    work->shakeIndex = 0;
    for (i = 0; i < HALL_OF_FAME_DEMO_SHAKE_COUNT; i++) {
        work->shakeX[i] = GFL_RandomLC(8) - 4;
        work->shakeY[i] = GFL_RandomLC(8) - 4;
    }
}

// Moves an actor to the next place of the shake, or back in place and returns FALSE once it is over
static BOOL HallOfFameDemoSequence_Shake(HallOfFameDemoWork *work, u32 id) {
    if (work->shakeIndex == HALL_OF_FAME_DEMO_SHAKE_COUNT) {
        HallOfFameDemoObj_SetPosition(work, id, work->shakeBaseX, work->shakeBaseY);
        return FALSE;
    }
    HallOfFameDemoObj_SetPosition(work, id, work->shakeBaseX + work->shakeX[work->shakeIndex],
                                  work->shakeBaseY + work->shakeY[work->shakeIndex]);
    work->shakeIndex++;
    return TRUE;
}

static void HallOfFameDemoSequence_RotateBg(HallOfFameDemoWork *work) {
    GFL_BGSystemRotateBGRequest(3, BG_ROTATE_ADD, 1);
    GFL_BGSystemRotateBGRequest(BGSYS_BG_SUB + 3, BG_ROTATE_ADD, 1);
}
