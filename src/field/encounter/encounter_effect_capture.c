#include "field/encounter/encounter_effect_capture.h"
#include "types.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/map/map.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nnsys/gfd.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"

// The capture is a 256x256 direct color texture in a whole VRAM bank
#define CAPTURE_TEX_SIZE (256 * 256 * sizeof(u16))
// The size of a VRAM bank of A to D in the texture image slots
#define TEX_BANK_SIZE 0x20000

// The steps of the flash event
enum {
    FLASH_SEQUENCE_FADE_TO_WHITE,
    FLASH_SEQUENCE_WAIT_WHITE,
    FLASH_SEQUENCE_WAIT_CLEAR,
    FLASH_SEQUENCE_CAPTURE,
    FLASH_SEQUENCE_WAIT_CAPTURE,
    FLASH_SEQUENCE_RUN_EFFECT,
    FLASH_SEQUENCE_END,
};

// The steps of the event without a flash
enum {
    CAPTURE_SEQUENCE_CAPTURE,
    CAPTURE_SEQUENCE_WAIT_CAPTURE,
    CAPTURE_SEQUENCE_RUN_EFFECT,
    CAPTURE_SEQUENCE_END,
};

static GameEventReturnCode EncounterEffectCaptureFlash_Callback(GameEvent *event, u32 *state, void *data);
static void EncounterEffectCapture_StartCapture(EncounterEffectCaptureWork *work);
static void EncounterEffectCapture_CaptureTask(TCB *tcb, void *data);
static NNSGfdTexKey EncounterEffectCapture_GetTexKey(void);
static GameEventReturnCode EncounterEffectCapture_Callback(GameEvent *event, u32 *state, void *data);

GameEvent *EncounterEffectCapture_CreateFlashEvent(GameSystem *gsys, const VecFx32 *pos,
                                                   GameEvent *(*init)(GameSystem *gsys),
                                                   void (*render)(EncounterEffectGrid *grid)) {
    GameEvent *event;
    EncounterEffectCaptureWork *work;

    event = GameEvent_Create(gsys, NULL, EncounterEffectCaptureFlash_Callback, sizeof(EncounterEffectCaptureWork));
    work = GameEvent_GetData(event);
    MI_CpuFill8(work, 0, sizeof(EncounterEffectCaptureWork));
    work->camPos = *pos;
    work->init = init;
    work->render = render;
    return event;
}

GameEvent *EncounterEffectCapture_CreateEvent(GameSystem *gsys, const VecFx32 *pos,
                                              GameEvent *(*init)(GameSystem *gsys),
                                              void (*render)(EncounterEffectGrid *grid)) {
    GameEvent *event;
    EncounterEffectCaptureWork *work;

    event = GameEvent_Create(gsys, NULL, EncounterEffectCapture_Callback, sizeof(EncounterEffectCaptureWork));
    work = GameEvent_GetData(event);
    MI_CpuFill8(work, 0, sizeof(EncounterEffectCaptureWork));
    work->camPos = *pos;
    work->init = init;
    work->render = render;
    return event;
}

// Sets up the camera and the captured screen's texture, then calls the effect's render function
void EncounterEffectCapture_Draw(EncounterEffectCaptureWork *work) {
    G3i_PerspectiveW_(FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)), FX32_ONE * 4 / 3, FX32_ONE,
                      FX32_CONST(1024), FX32_ONE, TRUE, NULL);
    G3X_Reset();
    {
        VecFx32 camUp = { 0, FX32_ONE, 0 };
        VecFx32 target = { 0, 0, 0 };
        VecFx32 camPos = work->camPos;

        G3i_LookAt_(&camPos, &camUp, &target, TRUE, NULL);
    }
    G3_TexImageParam(GX_TEXFMT_DIRECT, GX_TEXGEN_TEXCOORD, GX_TEXSIZE_S256, GX_TEXSIZE_T256, GX_TEXREPEAT_NONE,
                     GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, NNS_GfdGetTexKeyAddr(work->texKey));
    work->render(work->effectWork);
}

static GameEventReturnCode EncounterEffectCaptureFlash_Callback(GameEvent *event, u32 *state, void *data) {
    EncounterEffectCaptureWork *work = data;
    GameSystem *gsys;
    Field *field;
    GameEvent *next;

    gsys = GameEvent_GetGameSystem(event);
    field = GSYS_GetField(gsys);
    switch (*state) {
    case FLASH_SEQUENCE_FADE_TO_WHITE:
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 0, 16, 0);
        (*state)++;
        // Fall through to check the fade in the same frame
    case FLASH_SEQUENCE_WAIT_WHITE:
        if (!GFL_FadeIsRunning()) {
            GFL_FadeSet(FADE_ENGINE_A_WHITE, 16, 0, 0);
            (*state)++;
        }
        break;
    case FLASH_SEQUENCE_WAIT_CLEAR:
        if (!GFL_FadeIsRunning()) {
            work->flashes++;
            if (work->flashes < 2) {
                GFL_FadeSet(FADE_ENGINE_A_WHITE, 0, 16, 0);
                *state = FLASH_SEQUENCE_WAIT_WHITE;
            } else {
                (*state)++;
            }
        }
        break;
    case FLASH_SEQUENCE_CAPTURE:
        EncounterEffectCapture_StartCapture(work);
        (*state)++;
        break;
    case FLASH_SEQUENCE_WAIT_CAPTURE:
        if (work->captured) {
            GFL_BGSystemSetBGPriority(0, 0);
            GFL_BGSystemSetBGPriority(2, 3);
            work->renderMode = Field_GetRenderMode(field);
            work->texBanks = GX_GetBankForTex();
            work->addedTexBank = FALSE;
            if (!(work->texBanks & GX_VRAM_D)) {
                work->texBanks |= GX_VRAM_D;
                work->addedTexBank = TRUE;
            }
            GX_DisableBankForLCDC();
            GX_SetBankForTex(work->texBanks);
            work->texKey = EncounterEffectCapture_GetTexKey();
            (*state)++;
        }
        break;
    case FLASH_SEQUENCE_RUN_EFFECT:
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(0, TRUE);
        Field_SetRenderMode(field, 2);
        next = work->init(gsys);
        work->effectWork = EncounterEffect_GetWorkArea(Field_GetEncounterEffect(field));
        GameEvent_ChainNext(event, next);
        (*state)++;
        break;
    case FLASH_SEQUENCE_END:
        if (work->addedTexBank == TRUE) {
            work->texBanks &= ~GX_VRAM_D;
            GX_SetBankForTex(work->texBanks);
        }
        Field_SetRenderMode(field, work->renderMode);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Turns bank D over to the LCDC and captures the 3D screen to it at the next V-blank
static void EncounterEffectCapture_StartCapture(EncounterEffectCaptureWork *work) {
    work->captured = FALSE;
    GX_SetBankForLCDC(GX_VRAM_D);
    GFL_VBlankTCBAdd(EncounterEffectCapture_CaptureTask, &work->captured, 0);
}

static void EncounterEffectCapture_CaptureTask(TCB *tcb, void *data) {
    BOOL *captured = data;

    GX_SetCapture(GX_CAPTURE_SIZE_256x192, GX_CAPTURE_MODE_A, GX_CAPTURE_SRCA_3D, GX_CAPTURE_SRCB_VRAM_0x00000,
                  GX_CAPTURE_DEST_VRAM_D_0x00000, 16, 0);
    GFL_TCBRemove(tcb);
    if (captured != NULL) {
        *captured = TRUE;
    }
}

// The key of bank D in the texture VRAM: the texture image slots are the texture banks in order
static NNSGfdTexKey EncounterEffectCapture_GetTexKey(void) {
    u32 texBanks = GX_GetBankForTex();
    u32 offset = 0;

    // BUG: `|=` for `&`, which is always true, so banks A to C are all counted, texture banks or not. This is right
    // only while they all hold textures (system/ui/ui_screen_texture.c has the same bug)
#ifdef BUGFIX
    if (texBanks & GX_VRAM_C) {
#else
    if (texBanks |= GX_VRAM_C) {
#endif
        offset += TEX_BANK_SIZE;
    }
#ifdef BUGFIX
    if (texBanks & GX_VRAM_B) {
#else
    if (texBanks |= GX_VRAM_B) {
#endif
        offset += TEX_BANK_SIZE;
    }
#ifdef BUGFIX
    if (texBanks & GX_VRAM_A) {
#else
    if (texBanks |= GX_VRAM_A) {
#endif
        offset += TEX_BANK_SIZE;
    }
    return NNS_GfdMakeTexKey(offset, CAPTURE_TEX_SIZE, FALSE);
}

static GameEventReturnCode EncounterEffectCapture_Callback(GameEvent *event, u32 *state, void *data) {
    EncounterEffectCaptureWork *work = data;
    GameSystem *gsys;
    Field *field;
    GameEvent *next;

    gsys = GameEvent_GetGameSystem(event);
    field = GSYS_GetField(gsys);
    switch (*state) {
    case CAPTURE_SEQUENCE_CAPTURE:
        EncounterEffectCapture_StartCapture(work);
        (*state)++;
        break;
    case CAPTURE_SEQUENCE_WAIT_CAPTURE:
        if (work->captured) {
            GFL_BGSystemSetBGPriority(0, 0);
            GFL_BGSystemSetBGPriority(2, 3);
            work->renderMode = Field_GetRenderMode(field);
            work->texBanks = GX_GetBankForTex();
            work->addedTexBank = FALSE;
            if (!(work->texBanks & GX_VRAM_D)) {
                work->texBanks |= GX_VRAM_D;
                work->addedTexBank = TRUE;
            }
            GX_DisableBankForLCDC();
            GX_SetBankForTex(work->texBanks);
            work->texKey = EncounterEffectCapture_GetTexKey();
            (*state)++;
        }
        break;
    case CAPTURE_SEQUENCE_RUN_EFFECT:
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(0, TRUE);
        Field_SetRenderMode(field, 2);
        next = work->init(gsys);
        work->effectWork = EncounterEffect_GetWorkArea(Field_GetEncounterEffect(field));
        GameEvent_ChainNext(event, next);
        (*state)++;
        break;
    case CAPTURE_SEQUENCE_END:
        if (work->addedTexBank == TRUE) {
            work->texBanks &= ~GX_VRAM_D;
            GX_SetBankForTex(work->texBanks);
        }
        Field_SetRenderMode(field, work->renderMode);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
