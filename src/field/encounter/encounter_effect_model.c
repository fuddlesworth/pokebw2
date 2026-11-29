#include "field/encounter/encounter_effect_model.h"
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/map/map.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_fade.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_screen_texture.h"

// The encounter effects that play an animated 3D model, textured with a capture of the screen. The name is
// descriptive, since the overlay embeds no name

// The steps of the event
enum {
    STEP_START_FLASH,
    STEP_WAIT_FLASH_IN,
    STEP_WAIT_FLASH_OUT,
    STEP_LOAD_MODEL,
    STEP_PLAY_MODEL,
    STEP_END,
};

typedef struct EncounterModelWork {
    // The flashes so far
    s32 flashes;
    Field *field;
    u32 texBanks;
    // Whether the effect added bank D to the texture banks
    BOOL addedTexBank;
    u32 renderMode;
    G3DResource *modelResource;
    G3DResource *screenTex;
    G3DResource *animResource;
    G3DModel *model;
    G3DAnimation *anim;
    G3DActor *actor;
    u32 modelId;
    u32 animId;
    u32 fadeMode;
    BOOL fadeStarted;
    // The animation frame at which the closing fade starts
    fx32 fadeFrame;
    // The sound effect to play with the animation, or -1
    s32 se;
} EncounterModelWork;

GameEvent *EncounterEffectModel_CreateModel7(GameSystem *gsys, Field *field, BOOL white) {
    return EncounterEffectModel_Create(gsys, field, 7, 6, white);
}

GameEvent *EncounterEffectModel_CreateModel9(GameSystem *gsys, Field *field, BOOL white) {
    return EncounterEffectModel_Create(gsys, field, 9, 8, white);
}

GameEvent *EncounterEffectModel_CreateModel5(GameSystem *gsys, Field *field, BOOL white) {
    return EncounterEffectModel_Create(gsys, field, 5, 4, white);
}

GameEvent *EncounterEffectModel_CreateModel3(GameSystem *gsys, Field *field, BOOL white) {
    return EncounterEffectModel_Create(gsys, field, 3, 2, white);
}

GameEvent *EncounterEffectModel_CreateModel1(GameSystem *gsys, Field *field, BOOL white) {
    return EncounterEffectModel_Create(gsys, field, 1, 0, white);
}

GameEvent *EncounterEffectModel_CreateZoroark(GameSystem *gsys, Field *field, BOOL white) {
    GameEvent *event;
    EncounterModelWork *work;

    event = EncounterEffectModel_Create(gsys, field, 11, 10, white);
    work = EncounterEffect_GetWorkArea(Field_GetEncounterEffect(field));
    work->se = SEQ_SE_ZORO_01;
    return event;
}

GameEvent *EncounterEffectModel_Create(GameSystem *gsys, Field *field, u32 modelId, u32 animId, BOOL white) {
    EncounterModelWork *work;
    GameEvent *event;

    work =
        EncounterEffect_AllocWorkArea(Field_GetEncounterEffect(GSYS_GetField(gsys)), sizeof(EncounterModelWork), 0x50);
    event = GameEvent_Create(gsys, NULL, EncounterEffectModel_EventCallback, 0);
    work->field = field;
    work->modelId = modelId;
    work->animId = animId;
    work->se = -1;
    if (white) {
        work->fadeMode = FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE;
    } else {
        work->fadeMode = FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK;
    }
    return event;
}

void EncounterEffectModel_Render(EncounterEffect *effect) {
    EncounterModelWork *work = EncounterEffect_GetWorkArea(effect);

    GFL_G3DAnimMdlDrawHeadless(work->actor);
}

static inline fx32 GetAnimFrame(G3DActor *actor) {
    fx32 frame;

    GFL_G3DActorGetAnimFrame(actor, 0, &frame);
    return frame;
}

GameEventReturnCode EncounterEffectModel_EventCallback(GameEvent *event, u32 *state, void *data) {
    EncounterModelWork *work;
    fx32 frameCount;
    fx32 frame;

    work = EncounterEffect_GetWorkArea(Field_GetEncounterEffect(GSYS_GetField(GameEvent_GetGameSystem(event))));

    switch (*state) {
    case STEP_START_FLASH:
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 0, 16, 0);
        (*state)++;
        // Fall through to check the fade in the same frame.
    case STEP_WAIT_FLASH_IN:
        if (!GFL_FadeIsRunning()) {
            GFL_FadeSet(FADE_ENGINE_A_WHITE, 16, 0, 0);
            (*state)++;
        }
        break;
    case STEP_WAIT_FLASH_OUT:
        if (!GFL_FadeIsRunning()) {
            work->flashes++;
            if (work->flashes < 2) {
                GFL_FadeSet(FADE_ENGINE_A_WHITE, 0, 16, 0);
                *state = STEP_WAIT_FLASH_IN;
            } else {
                (*state)++;
            }
        }
        break;
    case STEP_LOAD_MODEL:
        work->texBanks = GX_GetBankForTex();
        work->addedTexBank = FALSE;
        if (!(work->texBanks & GX_VRAM_D)) {
            work->addedTexBank = TRUE;
            work->texBanks |= GX_VRAM_D;
            GX_SetBankForTex(work->texBanks);
        }
        work->modelResource = GFL_G3DSystemReadArcSystemResource(ARCID_ENCOUNT_EFFECT_MODEL, work->modelId);
        work->animResource = GFL_G3DSystemReadArcSystemResource(ARCID_ENCOUNT_EFFECT_MODEL, work->animId);
        work->screenTex = GFL_G3DScreenTexCreate(Field_GetHeapID(work->field), SCREEN_TEXTURE_BANK_D);
        work->model = GFL_G3DMdlCreate(work->modelResource, 0, work->screenTex);
        work->anim = GFL_G3DAnimCreate(work->model, work->animResource, 0);
        work->actor = GFL_G3DActorCreate(work->model, &work->anim, 1);
        GFL_G3DActorBindAnim(work->actor, 0);
        GFL_G3DScreenTexCapture(SCREEN_TEXTURE_BANK_D, SCREEN_TEXTURE_BANK_D);
        work->renderMode = Field_GetRenderMode(work->field);
        Field_SetRenderMode(work->field, 2);
        work->fadeStarted = FALSE;
        GFL_G3DActorGetAnimFrameCount(work->actor, 0, &frameCount);
        work->fadeFrame = frameCount - FX32_CONST(20);
        if (work->se != -1) {
            GFL_SoundSEPlay(work->se);
        }
        (*state)++;
        break;
    case STEP_PLAY_MODEL:
        frame = GetAnimFrame(work->actor);
        if (!work->fadeStarted && frame >= work->fadeFrame) {
            GFL_FadeSet(work->fadeMode, 0, 16, 3);
            work->fadeStarted = TRUE;
        }
        if (!GFL_G3DActorStepAnimFrame(work->actor, 0, FX32_ONE) && !GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case STEP_END:
        if (work->addedTexBank == TRUE) {
            work->texBanks &= ~GX_VRAM_D;
            GX_SetBankForTex(work->texBanks);
        }
        GFL_G3DActorFree(work->actor);
        GFL_G3DAnimFree(work->anim);
        GFL_G3DMdlFree(work->model);
        GFL_G3DResourceFree(work->animResource);
        GFL_G3DResourceFree(work->screenTex);
        GFL_G3DResourceFree(work->modelResource);
        Field_SetRenderMode(work->field, work->renderMode);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
