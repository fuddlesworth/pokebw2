// The ROM names this file br_fade.c.
// The Battle Recorder's fades between its screens: by the master brightness, by alpha blending the BGs, or by
// fading the palettes to the color the player chose. The name is the ROM's string, from GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/ui/ui_palette_anim.h"

// The main screen's BGs blend over everything but the backdrop
#define BATTLE_RECORDER_FADE_BLEND_ALL                                                                                 \
    (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |               \
     GX_BLEND_PLANEMASK_OBJ)

enum {
    BATTLE_RECORDER_FADE_SEQUENCE_START = 0,
    BATTLE_RECORDER_FADE_SEQUENCE_RUN = 1,
    BATTLE_RECORDER_FADE_SEQUENCE_END = 2,
};

typedef BOOL (*BattleRecorderFadeFunction)(BattleRecorderFade *p_work, u32 *p_sequence);

struct BattleRecorderFade {
    BOOL is_end;
    u32 display;
    u32 dir;
    u32 seq;
    u32 cnt;
    u32 count_max;
    u32 sync;
    BattleRecorderFadeFunction fade_function;
    PaletteFade *pfd;
    u16 fade_color;
    u8 padding26[0x16];
    // Set to 0xffff and never read
    u32 unused3C;
};

static BOOL BattleRecorderFade_Fade_MasterBright_Black(BattleRecorderFade *p_work, u32 *p_sequence);
static BOOL BattleRecorderFade_Fade_MasterBright_White(BattleRecorderFade *p_work, u32 *p_sequence);
static BOOL BattleRecorderFade_Fade_Alpha_BG012(BattleRecorderFade *p_work, u32 *p_sequence);
static BOOL BattleRecorderFade_Fade_Pltt(BattleRecorderFade *p_work, u32 *p_sequence);
static BOOL BattleRecorderFade_Fade_MasterBrightAndAlpha(BattleRecorderFade *p_work, u32 *p_sequence);
static BattleRecorderFadeFunction BattleRecorderFade_GetFadeFunction(u32 type);

BattleRecorderFade *BattleRecorderFade_Init(HeapID heapId) {
    BattleRecorderFade *p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderFade), FALSE, "br_fade.c", 98);

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderFade));
    p_work->unused3C = 0xffff;
    p_work->pfd = PaletteFade_Create(heapId);
    PaletteFade_AllocBuffer(p_work->pfd, PALFADE_BUFFER_MAIN_BG, 0x200, heapId);
    PaletteFade_AllocBuffer(p_work->pfd, PALFADE_BUFFER_MAIN_OBJ, 0x1c0, heapId);
    PaletteFade_AllocBuffer(p_work->pfd, PALFADE_BUFFER_SUB_BG, 0x200, heapId);
    PaletteFade_AllocBuffer(p_work->pfd, PALFADE_BUFFER_SUB_OBJ, 0x1c0, heapId);
    PaletteFade_SetTransferAll(p_work->pfd, TRUE);
    return p_work;
}

void BattleRecorderFade_Exit(BattleRecorderFade *p_work) {
    PaletteFade_FreeBuffer(p_work->pfd, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(p_work->pfd, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(p_work->pfd, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_FreeBuffer(p_work->pfd, PALFADE_BUFFER_SUB_BG);
    PaletteFade_Free(p_work->pfd);
    GFL_HeapFree(p_work);
}

void BattleRecorderFade_Main(BattleRecorderFade *p_work) {
    if (p_work->fade_function != NULL) {
        p_work->is_end = p_work->fade_function(p_work, &p_work->seq);
        if (p_work->is_end) {
            p_work->fade_function = NULL;
        }
    }
}

void BattleRecorderFade_StartFade(BattleRecorderFade *p_work, u32 type, u32 display, u32 dir) {
    BattleRecorderFade_StartFadeEx(p_work, type, display, dir, 0);
}

void BattleRecorderFade_StartFadeEx(BattleRecorderFade *p_work, u32 type, u32 display, u32 dir, u32 sync) {
    p_work->display = display;
    p_work->sync = sync;
    p_work->dir = dir;
    p_work->fade_function = BattleRecorderFade_GetFadeFunction(type);
    p_work->is_end = FALSE;
    p_work->seq = BATTLE_RECORDER_FADE_SEQUENCE_START;
}

BOOL BattleRecorderFade_IsEnd(const BattleRecorderFade *cp_work) {
    return cp_work->is_end;
}

void BattleRecorderFade_LoadPltt(BattleRecorderFade *p_work) {
    PaletteFade_LoadFromVRAM(p_work->pfd, PALFADE_VRAM_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(p_work->pfd, PALFADE_VRAM_MAIN_OBJ, 0, 0x1c0);
    PaletteFade_LoadFromVRAM(p_work->pfd, PALFADE_VRAM_SUB_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(p_work->pfd, PALFADE_VRAM_SUB_OBJ, 0, 0x1c0);
}

void BattleRecorderFade_SetColor(BattleRecorderFade *p_work, u16 color) {
    p_work->fade_color = color;
}

void BattleRecorderFade_FillColor(BattleRecorderFade *p_work, u32 display) {
    if (display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
        PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_MAIN_BG, 0xbfff, 16, p_work->fade_color);
    }
    if (display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
        PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_SUB_BG, 0xbfff, 16, p_work->fade_color);
    }
    PaletteFade_SetAllActive(p_work->pfd, TRUE);
    PaletteFade_Transfer(p_work->pfd);
}

void BattleRecorderFade_SetAlpha(BattleRecorderFade *p_work, u32 display, u32 ev) {
    if (display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                           BATTLE_RECORDER_FADE_BLEND_ALL, ev, 16 - ev);
        if (ev == 0) {
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
        } else {
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, TRUE);
        }
    }
    if (display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, ev, 16 - ev);
        if (ev == 0) {
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
        } else {
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
        }
    }
}

void BattleRecorderFade_LoadPlttArc(BattleRecorderFade *p_work, ArcTool *handle, u32 fileId, u32 buffer, u32 offset,
                                    u32 size, HeapID heapId) {
    PaletteFade_LoadArcNCLREx(p_work->pfd, handle, fileId, heapId, buffer, size, offset, 0);
}

static BOOL BattleRecorderFade_Fade_MasterBright_Black(BattleRecorderFade *p_work, u32 *p_sequence) {
    switch (*p_sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START: {
        u32 mode = 0;
        s32 start, end;

        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            mode |= FADE_ENGINE_A_BLACK;
        }
        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            mode |= FADE_ENGINE_B_BLACK;
        }
        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            start = 16;
            end = 0;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            start = 0;
            end = 16;
        }
        GFL_FadeSet(mode, start, end, p_work->sync);
        *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (!GFL_FadeIsRunning()) {
            *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderFade_Fade_MasterBright_White(BattleRecorderFade *p_work, u32 *p_sequence) {
    switch (*p_sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START: {
        u32 mode = 0;
        s32 start, end;

        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            mode |= FADE_ENGINE_A_WHITE;
        }
        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            mode |= FADE_ENGINE_B_WHITE;
        }
        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            start = 16;
            end = 0;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            start = 0;
            end = 16;
        }
        GFL_FadeSet(mode, start, end, p_work->sync);
        *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (!GFL_FadeIsRunning()) {
            *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

// ev1 and ev2 are the alphas of the first and second targets when the blend is set up, and the other way round when
// it steps
static BOOL BattleRecorderFade_Fade_Alpha_BG012(BattleRecorderFade *p_work, u32 *p_sequence) {
    s32 ev1, ev2;

    switch (*p_sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START:
        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            ev1 = 0;
            ev2 = 16;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            ev1 = 16;
            ev2 = 0;
        }
        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                               BATTLE_RECORDER_FADE_BLEND_ALL, ev1, ev2);
        }
        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, ev1, ev2);
        }
        p_work->cnt = 0;
        p_work->count_max = p_work->sync != 0 ? p_work->sync : 16 / GFL_FadeGetUpdateFreq();
        *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            ev2 = p_work->cnt * 16 / p_work->count_max;
            ev1 = 16 - ev2;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            ev1 = p_work->cnt * 16 / p_work->count_max;
            ev2 = 16 - ev1;
        }
        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            G2_ChangeBlendAlpha(ev2, ev1);
            if (ev2 == 0) {
                GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
                GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
                GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
            } else {
                GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
                GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
                GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, TRUE);
            }
        }
        if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            G2S_ChangeBlendAlpha(ev2, ev1);
            if (ev2 == 0) {
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
            } else {
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
            }
        }
        if (p_work->cnt++ >= p_work->count_max) {
            *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderFade_Fade_Pltt(BattleRecorderFade *p_work, u32 *p_sequence) {
    u8 evy;

    switch (*p_sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START:
        p_work->cnt = 0;
        p_work->count_max = p_work->sync != 0 ? p_work->sync : 16 / GFL_FadeGetUpdateFreq();
        PaletteFade_SetAllActive(p_work->pfd, TRUE);
        *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            evy = 16 - p_work->cnt * 16 / p_work->count_max;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            evy = p_work->cnt * 16 / p_work->count_max;
        }
        // Not one of the BR_FADE_DISPLAY_* masks: sub BG palettes 12 and 13 to white
        if (p_work->display == BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE) {
            PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_SUB_BG, 0x3000, evy, 0xffff);
        } else {
            if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
                PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_MAIN_OBJ, 0x3fff, evy, p_work->fade_color);
                PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_MAIN_BG, 0xbfff, evy, p_work->fade_color);
            }
            if (p_work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
                PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_SUB_OBJ, 0x3fff, evy, p_work->fade_color);
                PaletteFade_BlendPalettes(p_work->pfd, PALFADE_BUFFER_SUB_BG, 0xbfff, evy, p_work->fade_color);
            }
        }
        PaletteFade_Transfer(p_work->pfd);
        if (p_work->cnt++ >= p_work->count_max) {
            *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderFade_Fade_MasterBrightAndAlpha(BattleRecorderFade *p_work, u32 *p_sequence) {
    switch (*p_sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START: {
        s32 start, end;
        s32 eva, evb;

        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            start = 16;
            end = 0;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            start = 0;
            end = 16;
        }
        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            eva = 0;
            evb = 16;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            eva = 16;
            evb = 0;
        }
        GFL_FadeSet(FADE_ENGINE_A_WHITE, start, end, p_work->sync);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, eva, evb);
        p_work->cnt = 0;
        p_work->count_max = p_work->sync != 0 ? p_work->sync : 16 / GFL_FadeGetUpdateFreq();
        *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN: {
        BOOL isEnd = TRUE;
        s32 eva, evb;

        if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            eva = p_work->cnt * 16 / p_work->count_max;
            evb = 16 - eva;
        } else if (p_work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            evb = p_work->cnt * 16 / p_work->count_max;
            eva = 16 - evb;
        }
        G2S_ChangeBlendAlpha(eva, evb);
        if (eva == 0) {
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, FALSE);
        } else {
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, TRUE);
        }
        // Ends once both the steps and the master brightness fade are done
        isEnd &= p_work->cnt++ >= p_work->count_max;
        if ((GFL_FadeIsRunning() == FALSE) & isEnd) {
            *p_sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BattleRecorderFadeFunction BattleRecorderFade_GetFadeFunction(u32 type) {
    switch (type) {
    case BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_BLACK:
        return BattleRecorderFade_Fade_MasterBright_Black;
    case BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE:
        return BattleRecorderFade_Fade_MasterBright_White;
    case BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012:
        return BattleRecorderFade_Fade_Alpha_BG012;
    case BATTLE_RECORDER_FADE_TYPE_PLTT:
        return BattleRecorderFade_Fade_Pltt;
    case BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA:
        return BattleRecorderFade_Fade_MasterBrightAndAlpha;
    default:
        return NULL;
    }
}
