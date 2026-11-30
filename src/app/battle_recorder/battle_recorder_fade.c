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

typedef BOOL (*BattleRecorderFadeFunction)(BattleRecorderFade *work, u32 *sequence);

struct BattleRecorderFade {
    BOOL isEnd;
    u32 display;
    u32 dir;
    u32 seq;
    u32 cnt;
    u32 countMax;
    u32 sync;
    BattleRecorderFadeFunction fadeFunction;
    PaletteFade *pfd;
    u16 fadeColor;
    u8 padding26[0x16];
    // Set to 0xffff and never read
    u32 unused3C;
};

static BOOL BattleRecorderFade_Fade_MasterBright_Black(BattleRecorderFade *work, u32 *sequence);
static BOOL BattleRecorderFade_Fade_MasterBright_White(BattleRecorderFade *work, u32 *sequence);
static BOOL BattleRecorderFade_Fade_Alpha_BG012(BattleRecorderFade *work, u32 *sequence);
static BOOL BattleRecorderFade_Fade_Pltt(BattleRecorderFade *work, u32 *sequence);
static BOOL BattleRecorderFade_Fade_MasterBrightAndAlpha(BattleRecorderFade *work, u32 *sequence);
static BattleRecorderFadeFunction BattleRecorderFade_GetFadeFunction(u32 type);

BattleRecorderFade *BattleRecorderFade_Init(HeapID heapId) {
    BattleRecorderFade *work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderFade), FALSE, "br_fade.c", 98);

    MI_CpuFill8(work, 0, sizeof(BattleRecorderFade));
    work->unused3C = 0xffff;
    work->pfd = PaletteFade_Create(heapId);
    PaletteFade_AllocBuffer(work->pfd, PALFADE_BUFFER_MAIN_BG, 0x200, heapId);
    PaletteFade_AllocBuffer(work->pfd, PALFADE_BUFFER_MAIN_OBJ, 0x1c0, heapId);
    PaletteFade_AllocBuffer(work->pfd, PALFADE_BUFFER_SUB_BG, 0x200, heapId);
    PaletteFade_AllocBuffer(work->pfd, PALFADE_BUFFER_SUB_OBJ, 0x1c0, heapId);
    PaletteFade_SetTransferAll(work->pfd, TRUE);
    return work;
}

void BattleRecorderFade_Exit(BattleRecorderFade *work) {
    PaletteFade_FreeBuffer(work->pfd, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_FreeBuffer(work->pfd, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->pfd, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_FreeBuffer(work->pfd, PALFADE_BUFFER_SUB_BG);
    PaletteFade_Free(work->pfd);
    GFL_HeapFree(work);
}

void BattleRecorderFade_Main(BattleRecorderFade *work) {
    if (work->fadeFunction != NULL) {
        work->isEnd = work->fadeFunction(work, &work->seq);
        if (work->isEnd) {
            work->fadeFunction = NULL;
        }
    }
}

void BattleRecorderFade_StartFade(BattleRecorderFade *work, u32 type, u32 display, u32 dir) {
    BattleRecorderFade_StartFadeEx(work, type, display, dir, 0);
}

void BattleRecorderFade_StartFadeEx(BattleRecorderFade *work, u32 type, u32 display, u32 dir, u32 sync) {
    work->display = display;
    work->sync = sync;
    work->dir = dir;
    work->fadeFunction = BattleRecorderFade_GetFadeFunction(type);
    work->isEnd = FALSE;
    work->seq = BATTLE_RECORDER_FADE_SEQUENCE_START;
}

BOOL BattleRecorderFade_IsEnd(const BattleRecorderFade *work) {
    return work->isEnd;
}

void BattleRecorderFade_LoadPltt(BattleRecorderFade *work) {
    PaletteFade_LoadFromVRAM(work->pfd, PALFADE_VRAM_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->pfd, PALFADE_VRAM_MAIN_OBJ, 0, 0x1c0);
    PaletteFade_LoadFromVRAM(work->pfd, PALFADE_VRAM_SUB_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->pfd, PALFADE_VRAM_SUB_OBJ, 0, 0x1c0);
}

void BattleRecorderFade_SetColor(BattleRecorderFade *work, u16 color) {
    work->fadeColor = color;
}

void BattleRecorderFade_FillColor(BattleRecorderFade *work, u32 display) {
    if (display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
        PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_MAIN_BG, 0xbfff, 16, work->fadeColor);
    }
    if (display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
        PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_SUB_BG, 0xbfff, 16, work->fadeColor);
    }
    PaletteFade_SetAllActive(work->pfd, TRUE);
    PaletteFade_Transfer(work->pfd);
}

void BattleRecorderFade_SetAlpha(BattleRecorderFade *work, u32 display, u32 ev) {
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

void BattleRecorderFade_LoadPlttArc(BattleRecorderFade *work, ArcTool *handle, u32 fileId, u32 buffer, u32 offset,
                                    u32 size, HeapID heapId) {
    PaletteFade_LoadArcNCLREx(work->pfd, handle, fileId, heapId, buffer, size, offset, 0);
}

static BOOL BattleRecorderFade_Fade_MasterBright_Black(BattleRecorderFade *work, u32 *sequence) {
    switch (*sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START: {
        u32 mode = 0;
        s32 start, end;

        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            mode |= FADE_ENGINE_A_BLACK;
        }
        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            mode |= FADE_ENGINE_B_BLACK;
        }
        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            start = 16;
            end = 0;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            start = 0;
            end = 16;
        }
        GFL_FadeSet(mode, start, end, work->sync);
        *sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (!GFL_FadeIsRunning()) {
            *sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderFade_Fade_MasterBright_White(BattleRecorderFade *work, u32 *sequence) {
    switch (*sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START: {
        u32 mode = 0;
        s32 start, end;

        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            mode |= FADE_ENGINE_A_WHITE;
        }
        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            mode |= FADE_ENGINE_B_WHITE;
        }
        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            start = 16;
            end = 0;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            start = 0;
            end = 16;
        }
        GFL_FadeSet(mode, start, end, work->sync);
        *sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (!GFL_FadeIsRunning()) {
            *sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

// ev1 and ev2 are the alphas of the first and second targets when the blend is set up, and the other way round when
// it steps
static BOOL BattleRecorderFade_Fade_Alpha_BG012(BattleRecorderFade *work, u32 *sequence) {
    s32 ev1, ev2;

    switch (*sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START:
        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            ev1 = 0;
            ev2 = 16;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            ev1 = 16;
            ev2 = 0;
        }
        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                               BATTLE_RECORDER_FADE_BLEND_ALL, ev1, ev2);
        }
        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, ev1, ev2);
        }
        work->cnt = 0;
        work->countMax = work->sync != 0 ? work->sync : 16 / GFL_FadeGetUpdateFreq();
        *sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            ev2 = work->cnt * 16 / work->countMax;
            ev1 = 16 - ev2;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            ev1 = work->cnt * 16 / work->countMax;
            ev2 = 16 - ev1;
        }
        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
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
        if (work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
            G2S_ChangeBlendAlpha(ev2, ev1);
            if (ev2 == 0) {
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
            } else {
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
            }
        }
        if (work->cnt++ >= work->countMax) {
            *sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderFade_Fade_Pltt(BattleRecorderFade *work, u32 *sequence) {
    u8 evy;

    switch (*sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START:
        work->cnt = 0;
        work->countMax = work->sync != 0 ? work->sync : 16 / GFL_FadeGetUpdateFreq();
        PaletteFade_SetAllActive(work->pfd, TRUE);
        *sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN:
        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            evy = 16 - work->cnt * 16 / work->countMax;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            evy = work->cnt * 16 / work->countMax;
        }
        // Not one of the BR_FADE_DISPLAY_* masks: sub BG palettes 12 and 13 to white
        if (work->display == BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE) {
            PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_SUB_BG, 0x3000, evy, 0xffff);
        } else {
            if (work->display & BATTLE_RECORDER_FADE_DISPLAY_MAIN) {
                PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_MAIN_OBJ, 0x3fff, evy, work->fadeColor);
                PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_MAIN_BG, 0xbfff, evy, work->fadeColor);
            }
            if (work->display & BATTLE_RECORDER_FADE_DISPLAY_SUB) {
                PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_SUB_OBJ, 0x3fff, evy, work->fadeColor);
                PaletteFade_BlendPalettes(work->pfd, PALFADE_BUFFER_SUB_BG, 0xbfff, evy, work->fadeColor);
            }
        }
        PaletteFade_Transfer(work->pfd);
        if (work->cnt++ >= work->countMax) {
            *sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
        }
        break;
    case BATTLE_RECORDER_FADE_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleRecorderFade_Fade_MasterBrightAndAlpha(BattleRecorderFade *work, u32 *sequence) {
    switch (*sequence) {
    case BATTLE_RECORDER_FADE_SEQUENCE_START: {
        s32 start, end;
        s32 eva, evb;

        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            start = 16;
            end = 0;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            start = 0;
            end = 16;
        }
        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            eva = 0;
            evb = 16;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            eva = 16;
            evb = 0;
        }
        GFL_FadeSet(FADE_ENGINE_A_WHITE, start, end, work->sync);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, eva, evb);
        work->cnt = 0;
        work->countMax = work->sync != 0 ? work->sync : 16 / GFL_FadeGetUpdateFreq();
        *sequence = BATTLE_RECORDER_FADE_SEQUENCE_RUN;
        break;
    }
    case BATTLE_RECORDER_FADE_SEQUENCE_RUN: {
        BOOL isEnd = TRUE;
        s32 eva, evb;

        if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_IN) {
            eva = work->cnt * 16 / work->countMax;
            evb = 16 - eva;
        } else if (work->dir == BATTLE_RECORDER_FADE_DIRECTION_OUT) {
            evb = work->cnt * 16 / work->countMax;
            eva = 16 - evb;
        }
        G2S_ChangeBlendAlpha(eva, evb);
        if (eva == 0) {
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, FALSE);
        } else {
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, TRUE);
        }
        // Ends once both the steps and the master brightness fade are done
        isEnd &= work->cnt++ >= work->countMax;
        if ((GFL_FadeIsRunning() == FALSE) & isEnd) {
            *sequence = BATTLE_RECORDER_FADE_SEQUENCE_END;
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
