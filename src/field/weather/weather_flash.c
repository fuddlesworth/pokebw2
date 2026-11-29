// The ROM names this file field_flash.c.
// The darkness of a dark cave around the player: a sphere drawn around the camera that Flash widens. The name is the
// ROM's string
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/sound.h"
#include "field/effect/effect_wipe_3d_obj.h"
#include "field/weather/weather_flash.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"
#include "system/system_aeabi.h"

typedef struct FieldFlashAnimation {
    fx32 scale;
    u8 alpha;
    u16 frame;
    u16 frameCount;
    fx32 scaleStart;
    fx32 scaleDelta;
    s16 alphaStart;
    s16 alphaDelta;
} FieldFlashAnimation;

struct FieldFlash {
    FieldFlashG3D *g3d;
    FieldFlashAnimation animation;
    u16 state;
    u16 request;
};

void FieldFlashAnimation_Init(FieldFlashAnimation *animation);
void FieldFlashAnimation_Reset(FieldFlashAnimation *animation);
void FieldFlashAnimation_Set(FieldFlashAnimation *animation, fx32 scaleStart, fx32 scaleEnd, s16 alphaStart,
                             u8 alphaEnd, u32 frameCount);
BOOL FieldFlashAnimation_Update(FieldFlashAnimation *animation);
fx32 FieldFlashAnimation_GetScale(FieldFlashAnimation *animation);
void FieldFlashAnimation_SetScale(FieldFlashAnimation *animation, fx32 scale);
u8 FieldFlashAnimation_GetAlpha(FieldFlashAnimation *animation);
void FieldFlashAnimation_SetAlpha(FieldFlashAnimation *animation, u32 alpha);

void FieldFlashAnimation_CommandInit(FieldFlash *flash);
void FieldFlashAnimation_CommandExpand(FieldFlash *flash);
void FieldFlashAnimation_ShowExpanded(FieldFlash *flash);
void FieldFlashAnimation_HideMask(FieldFlash *flash);

static void (*const FIELD_FLASH_FUNCTIONS[])(FieldFlash *) = {
    FieldFlashAnimation_CommandInit,
    FieldFlashAnimation_CommandExpand,
    FieldFlashAnimation_ShowExpanded,
    FieldFlashAnimation_HideMask,
};

FieldFlash *FieldFlash_Create(HeapID heapId) {
    FieldFlash *flash;

    flash = GFL_HeapAllocate(heapId, sizeof(FieldFlash), TRUE, "field_flash.c", 0x7a);
    flash->g3d = FieldFlashG3D_Create(heapId);
    flash->state = FIELD_FLASH_STATE_OFF;
    flash->request = FIELD_FLASH_REQUEST_NONE;
    FieldFlashAnimation_Init(&flash->animation);
    return flash;
}

void FieldFlash_Free(FieldFlash *flash) {
    if (flash) {
        FieldFlashAnimation_Reset(&flash->animation);
        FieldFlashG3D_Free(flash->g3d);
        GFL_HeapFree(flash);
    }
}

void FieldFlash_Update(FieldFlash *flash) {
    if (flash) {
        if (flash->request != FIELD_FLASH_REQUEST_NONE) {
            FIELD_FLASH_FUNCTIONS[flash->request](flash);
            flash->request = FIELD_FLASH_REQUEST_NONE;
        }
        if (flash->state == FIELD_FLASH_STATE_WIDENING) {
            if (FieldFlashAnimation_Update(&flash->animation)) {
                flash->state = FIELD_FLASH_STATE_LIT;
            }
        }
    }
}

void FieldFlash_Draw(FieldFlash *flash) {
    if (flash) {
        fx32 scale = FieldFlashAnimation_GetScale(&flash->animation);
        u8 alpha = FieldFlashAnimation_GetAlpha(&flash->animation);
        FieldFlashG3D_Draw(flash->g3d, scale, alpha);
    }
}

void FieldFlash_RequestState(FieldFlash *flash, u32 request) {
    flash->request = request;
}

u16 FieldFlash_GetState(FieldFlash *flash) {
    return flash->state;
}

void FieldFlashAnimation_Init(FieldFlashAnimation *animation) {
    MI_CpuFill8(animation, 0, sizeof(FieldFlashAnimation));
}

void FieldFlashAnimation_Reset(FieldFlashAnimation *animation) {
    MI_CpuFill8(animation, 0, sizeof(FieldFlashAnimation));
}

void FieldFlashAnimation_Set(FieldFlashAnimation *animation, fx32 scaleStart, fx32 scaleEnd, s16 alphaStart,
                             u8 alphaEnd, u32 frameCount) {
    animation->scale = scaleStart;
    animation->scaleStart = scaleStart;
    animation->scaleDelta = scaleEnd - scaleStart;
    animation->alpha = alphaStart;
    animation->alphaStart = alphaStart;
    animation->alphaDelta = alphaEnd - alphaStart;
    animation->frame = 0;
    animation->frameCount = frameCount;
}

BOOL FieldFlashAnimation_Update(FieldFlashAnimation *animation) {
    if (animation->frame < animation->frameCount) {
        animation->frame++;
        animation->scale = animation->scaleStart +
                           FX_Div(FX_MUL(animation->scaleDelta, animation->frame << 12), animation->frameCount << 12);
        animation->alpha = animation->alphaStart + animation->alphaDelta * animation->frame / animation->frameCount;
        return FALSE;
    }
    return TRUE;
}

fx32 FieldFlashAnimation_GetScale(FieldFlashAnimation *animation) {
    return animation->scale;
}

void FieldFlashAnimation_SetScale(FieldFlashAnimation *animation, fx32 scale) {
    animation->scale = scale;
}

u8 FieldFlashAnimation_GetAlpha(FieldFlashAnimation *animation) {
    return animation->alpha;
}

void FieldFlashAnimation_SetAlpha(FieldFlashAnimation *animation, u32 alpha) {
    animation->alpha = alpha;
}

void FieldFlashAnimation_CommandInit(FieldFlash *flash) {
    flash->state = FIELD_FLASH_STATE_DARK;
    FieldFlashAnimation_SetScale(&flash->animation, 0x3000);
    FieldFlashAnimation_SetAlpha(&flash->animation, 0x1f);
}

void FieldFlashAnimation_CommandExpand(FieldFlash *flash) {
    flash->state = FIELD_FLASH_STATE_WIDENING;
    FieldFlashAnimation_Set(&flash->animation, 0x3000, 0xaa00, 0x1f, 0x1f, 0xf);
    GFL_SoundSEPlay(SEQ_SE_FLD_127);
}

void FieldFlashAnimation_ShowExpanded(FieldFlash *flash) {
    flash->state = FIELD_FLASH_STATE_LIT;
    FieldFlashAnimation_SetScale(&flash->animation, 0xaa00);
    FieldFlashAnimation_SetAlpha(&flash->animation, 0x1f);
}

void FieldFlashAnimation_HideMask(FieldFlash *flash) {
    flash->state = FIELD_FLASH_STATE_OFF;
    FieldFlashAnimation_SetScale(&flash->animation, 0);
}
