// The ROM names this file palette_anime.c.
#include "types.h"
#include "app/research_radar/research_radar_palette_anim.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/ui/ui_palette_anim.h"

// How the colors move toward the animation's color, as a blend of 0 to 16
enum {
    // Pulses, with the period and the strongest blend
    MODE_PULSE_60_10,
    MODE_PULSE_30_3,
    MODE_PULSE_90_3,
    // Flashes every 4 frames, then stops and puts the colors back
    MODE_FLASH_20_6,
    MODE_FLASH_10_6,
    MODE_FLASH_30_6,
    MODE_FLASH_20_9,
    // Fades to 7 and stays
    MODE_FADE_IN,
    // Fades from 7, then stops and puts the colors back
    MODE_FADE_OUT,
    MODE_HOLD,
};

struct PaletteAnime {
    HeapID heapId;
    BOOL setUp;
    u16 *dst;
    u16 *backup;
    u8 count;
    u16 color;
    BOOL active;
    u32 mode;
    u32 frames;
};

static void PaletteAnim_StartCore(PaletteAnime *anim, u32 mode, u16 color);
static void PaletteAnim_StopCore(PaletteAnime *anim);
static void PaletteAnim_UpdateCore(PaletteAnime *anim);
static void PaletteAnim_Pulse60(PaletteAnime *anim);
static void PaletteAnim_Pulse30(PaletteAnime *anim);
static void PaletteAnim_Pulse90(PaletteAnime *anim);
static void PaletteAnim_Flash20(PaletteAnime *anim);
static void PaletteAnim_Flash10(PaletteAnime *anim);
static void PaletteAnim_Flash30(PaletteAnime *anim);
static void PaletteAnim_FlashStrong20(PaletteAnime *anim);
static void PaletteAnim_FadeIn(PaletteAnime *anim);
static void PaletteAnim_FadeOut(PaletteAnime *anim);
static void PaletteAnim_Hold(PaletteAnime *anim);
static void PaletteAnim_RestoreCore(PaletteAnime *anim);
static BOOL PaletteAnim_IsActiveCore(PaletteAnime *anim);
static PaletteAnime *PaletteAnim_Alloc(HeapID heapId);
static void PaletteAnim_Free(PaletteAnime *anim);
static void PaletteAnim_InitWork(PaletteAnime *anim);
static void PaletteAnim_SetupCore(PaletteAnime *anim, u16 *dst, const u16 *src, u8 count);
static void PaletteAnim_Release(PaletteAnime *anim);

PaletteAnime *PaletteAnim_Create(HeapID heapId) {
    PaletteAnime *anim = PaletteAnim_Alloc(heapId);

    PaletteAnim_InitWork(anim);
    return anim;
}

void PaletteAnim_Delete(PaletteAnime *anim) {
    PaletteAnim_Release(anim);
    PaletteAnim_Free(anim);
}

void PaletteAnim_Setup(PaletteAnime *anim, u16 *dst, const u16 *src, u8 count) {
    PaletteAnim_SetupCore(anim, dst, src, count);
}

void PaletteAnim_Update(PaletteAnime *anim) {
    PaletteAnim_UpdateCore(anim);
}

void PaletteAnim_Start(PaletteAnime *anim, u32 mode, u16 color) {
    PaletteAnim_StartCore(anim, mode, color);
}

void PaletteAnim_Stop(PaletteAnime *anim) {
    PaletteAnim_StopCore(anim);
}

void PaletteAnim_Restore(PaletteAnime *anim) {
    PaletteAnim_RestoreCore(anim);
}

BOOL PaletteAnim_IsActive(PaletteAnime *anim) {
    return PaletteAnim_IsActiveCore(anim);
}

static void PaletteAnim_StartCore(PaletteAnime *anim, u32 mode, u16 color) {
    anim->active = TRUE;
    anim->mode = mode;
    anim->frames = 0;
    anim->color = color;
}

static void PaletteAnim_StopCore(PaletteAnime *anim) {
    anim->active = FALSE;
}

static void PaletteAnim_UpdateCore(PaletteAnime *anim) {
    if (!anim->setUp || !anim->active) {
        return;
    }

    switch (anim->mode) {
    case MODE_PULSE_60_10:
        PaletteAnim_Pulse60(anim);
        break;
    case MODE_PULSE_30_3:
        PaletteAnim_Pulse30(anim);
        break;
    case MODE_PULSE_90_3:
        PaletteAnim_Pulse90(anim);
        break;
    case MODE_FLASH_20_6:
        PaletteAnim_Flash20(anim);
        break;
    case MODE_FLASH_10_6:
        PaletteAnim_Flash10(anim);
        break;
    case MODE_FLASH_30_6:
        PaletteAnim_Flash30(anim);
        break;
    case MODE_FLASH_20_9:
        PaletteAnim_FlashStrong20(anim);
        break;
    case MODE_FADE_IN:
        PaletteAnim_FadeIn(anim);
        break;
    case MODE_FADE_OUT:
        PaletteAnim_FadeOut(anim);
        break;
    case MODE_HOLD:
        PaletteAnim_Hold(anim);
        break;
    }
}

static void PaletteAnim_Pulse60(PaletteAnime *anim) {
    u8 evy = (int)(16.0f + 16.0f * FX_FX32_TO_F32(FX_SinIdx((u16)((anim->frames << 16) / 60))));

    evy = evy * 10 / 32;
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
}

static void PaletteAnim_Pulse30(PaletteAnime *anim) {
    u8 evy = (int)(16.0f + 16.0f * FX_FX32_TO_F32(FX_SinIdx((u16)((anim->frames << 16) / 30))));

    evy = evy * 3 / 32;
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
}

static void PaletteAnim_Pulse90(PaletteAnime *anim) {
    u8 evy = (int)(16.0f + 16.0f * FX_FX32_TO_F32(FX_SinIdx((u16)((anim->frames << 16) / 90))));

    evy = evy * 3 / 32;
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
}

static void PaletteAnim_Flash20(PaletteAnime *anim) {
    u8 evy;

    if (((anim->frames >> 2) & 1) == 0) {
        evy = 0;
    } else {
        evy = 6;
    }
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
    if (anim->frames > 20) {
        PaletteAnim_StopCore(anim);
        PaletteAnim_RestoreCore(anim);
    }
}

static void PaletteAnim_Flash10(PaletteAnime *anim) {
    u8 evy;

    if (((anim->frames >> 2) & 1) == 0) {
        evy = 0;
    } else {
        evy = 6;
    }
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
    if (anim->frames > 10) {
        PaletteAnim_StopCore(anim);
        PaletteAnim_RestoreCore(anim);
    }
}

static void PaletteAnim_Flash30(PaletteAnime *anim) {
    u8 evy;

    if (((anim->frames >> 2) & 1) == 0) {
        evy = 0;
    } else {
        evy = 6;
    }
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
    if (anim->frames > 30) {
        PaletteAnim_StopCore(anim);
        PaletteAnim_RestoreCore(anim);
    }
}

static void PaletteAnim_FlashStrong20(PaletteAnime *anim) {
    u8 evy;

    if (((anim->frames >> 2) & 1) == 0) {
        evy = 0;
    } else {
        evy = 9;
    }
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
    if (anim->frames > 20) {
        PaletteAnim_StopCore(anim);
        PaletteAnim_RestoreCore(anim);
    }
}

static void PaletteAnim_FadeIn(PaletteAnime *anim) {
    u8 evy;

    if (anim->frames < 20) {
        evy = anim->frames * 7 / 20;
    } else {
        evy = 7;
    }
    BlendColors(anim->backup, anim->dst, anim->count, evy, anim->color);
    anim->frames++;
}

static void PaletteAnim_FadeOut(PaletteAnime *anim) {
    BlendColors(anim->backup, anim->dst, anim->count, 7 - anim->frames * 7 / 30, anim->color);
    anim->frames++;
    if (anim->frames > 30) {
        PaletteAnim_StopCore(anim);
        PaletteAnim_RestoreCore(anim);
    }
}

static void PaletteAnim_Hold(PaletteAnime *anim) {
    BlendColors(anim->backup, anim->dst, anim->count, 7, anim->color);
    anim->frames++;
}

static void PaletteAnim_RestoreCore(PaletteAnime *anim) {
    MI_CpuCopy8(anim->backup, anim->dst, anim->count * sizeof(u16));
}

static BOOL PaletteAnim_IsActiveCore(PaletteAnime *anim) {
    return anim->active;
}

static PaletteAnime *PaletteAnim_Alloc(HeapID heapId) {
    PaletteAnime *anim = GFL_HeapAllocate(heapId, sizeof(PaletteAnime), FALSE, "palette_anime.c", 667);

    anim->heapId = heapId;
    return anim;
}

static void PaletteAnim_Free(PaletteAnime *anim) {
    GFL_HeapFree(anim);
}

static void PaletteAnim_InitWork(PaletteAnime *anim) {
    HeapID heapId = anim->heapId;

    MI_CpuFill8(anim, 0, sizeof(PaletteAnime));
    anim->heapId = heapId;
}

static void PaletteAnim_SetupCore(PaletteAnime *anim, u16 *dst, const u16 *src, u8 count) {
    int i;

    anim->setUp = TRUE;
    anim->dst = dst;
    anim->count = count;
    anim->backup = GFL_HeapAllocate(anim->heapId, count * sizeof(u16), FALSE, "palette_anime.c", 728);
    for (i = 0; i < count; i++) {
        anim->backup[i] = src[i];
    }
}

static void PaletteAnim_Release(PaletteAnime *anim) {
    GFL_HeapFree(anim->backup);
    anim->setUp = FALSE;
}
