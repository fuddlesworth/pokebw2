// The ROM names this file fld_vreq.c.
#include "types.h"
#include "field/effect/effect_vblank_request.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "nitro/hw.h"

// The procs of the requests, by request
static void (*FIELD_DISPLAY_CONTROL_PROCS[])(const u32 *params, u32 screen) = {
    NULL,
    FieldDisplayControlProc_ResetBrightness,
    FieldDisplayControlProc_SetAlpha,
    FieldDisplayControlProc_SetBrightness,
    FieldDisplayControlProc_SetAll,
    FieldDisplayControlProc_AdjustAlpha,
    FieldDisplayControlProc_AdjustBrightness,
};

FieldDisplayControl *FieldDisplayControl_Create(HeapID heapId) {
    FieldDisplayControl *control;

    control = GFL_HeapAllocate(heapId, sizeof(FieldDisplayControl), TRUE, "fld_vreq.c", 128);
    MI_CpuFill8(control->bgEnabled, FIELD_DISPLAY_BG_UNCHANGED, sizeof(control->bgEnabled));
    return control;
}

void FieldDisplayControl_Free(FieldDisplayControl *control) {
    GFL_HeapFree(control);
}

void FieldDisplayControl_Update(FieldDisplayControl *control) {
    void (*proc)(const u32 *, u32);
    s32 i;

    proc = FIELD_DISPLAY_CONTROL_PROCS[control->requestA];
    if (proc != NULL) {
        proc(&control->alphaA, 1);
        control->requestA = FIELD_DISPLAY_REQUEST_NONE;
    }

    proc = FIELD_DISPLAY_CONTROL_PROCS[control->requestB];
    if (proc != NULL) {
        proc(&control->alphaB, 0);
        control->requestB = FIELD_DISPLAY_REQUEST_NONE;
    }

    for (i = 0; i < 8; i++) {
        if (control->bgEnabled[i] != FIELD_DISPLAY_BG_UNCHANGED) {
            GFL_BGSystemSetBGEnabled(i, control->bgEnabled[i]);
            control->bgEnabled[i] = FIELD_DISPLAY_BG_UNCHANGED;
        }
    }

    if (control->brightnessRequest[0] != 0) {
        GX_SetMasterBrightness(control->brightnessValue[0]);
        control->brightnessRequest[0] = 0;
    }
    if (control->brightnessRequest[1] != 0) {
        GXS_SetMasterBrightness(control->brightnessValue[1]);
        control->brightnessRequest[1] = 0;
    }
}

void FieldDisplayControl_RequestSetBGEnabled(FieldDisplayControl *control, u32 bgId, BOOL enabled) {
    control->bgEnabled[bgId] = enabled;
}

void FieldDisplayControl_RequestSetAlphaA(FieldDisplayControl *control, u32 alpha, u32 beta, u32 planeMask,
                                          u32 complement) {
    control->requestA = FIELD_DISPLAY_REQUEST_SET_ALPHA;
    control->alphaA = alpha;
    control->betaA = beta;
    control->planeMaskA = planeMask;
    control->complementA = complement;
}

void FieldDisplayControl_RequestSetAllA(FieldDisplayControl *control, u32 alpha, u32 beta, u32 planeMask,
                                        u32 complement, u32 all) {
    control->requestA = FIELD_DISPLAY_REQUEST_SET_ALL;
    control->alphaA = alpha;
    control->betaA = beta;
    control->planeMaskA = planeMask;
    control->complementA = complement;
    control->allA = all;
}

void FieldDisplayControl_RequestAdjustAlphaA(FieldDisplayControl *control, u32 alpha, u32 complement) {
    control->requestA = FIELD_DISPLAY_REQUEST_ADJUST_ALPHA;
    control->alphaA = alpha;
    control->betaA = complement;
}

void FieldDisplayControl_RequestSetAlphaB(FieldDisplayControl *control, u32 alpha, u32 beta, u32 planeMask,
                                          u32 complement) {
    control->requestB = FIELD_DISPLAY_REQUEST_SET_ALPHA;
    control->alphaB = alpha;
    control->betaB = beta;
    control->planeMaskB = planeMask;
    control->complementB = complement;
}

void FieldDisplayControlProc_ResetBrightness(const u32 *params, u32 screen) {
    if (screen != 0) {
        *(vu16 *)REG_BLDCNT_ADDR = 0;
    } else {
        *(vu16 *)REG_DB_BLDCNT_ADDR = 0;
    }
}

void FieldDisplayControlProc_SetAlpha(const u32 *params, u32 screen) {
    if (screen != 0) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, params[0], params[1], params[2], params[3]);
    } else {
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, params[0], params[1], params[2], params[3]);
    }
}

void FieldDisplayControlProc_SetBrightness(const u32 *params, u32 screen) {
    if (screen != 0) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, params[0], params[1]);
    } else {
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, params[0], params[1]);
    }
}

void FieldDisplayControlProc_SetAll(const u32 *params, u32 screen) {
    if (screen != 0) {
        G2x_SetBlendBrightnessExt_(REG_BLDCNT_ADDR, params[0], params[1], params[2], params[3], params[4]);
    } else {
        G2x_SetBlendBrightnessExt_(REG_DB_BLDCNT_ADDR, params[0], params[1], params[2], params[3], params[4]);
    }
}

void FieldDisplayControlProc_AdjustAlpha(const u32 *params, u32 screen) {
    if (screen != 0) {
        *(vu16 *)REG_BLDALPHA_ADDR = params[0] | (params[1] << 8);
    } else {
        *(vu16 *)REG_DB_BLDALPHA_ADDR = params[0] | (params[1] << 8);
    }
}

void FieldDisplayControlProc_AdjustBrightness(const u32 *params, u32 screen) {
    if (screen != 0) {
        G2x_ChangeBlendBrightness_(REG_BLDCNT_ADDR, params[0]);
    } else {
        G2x_ChangeBlendBrightness_(REG_DB_BLDCNT_ADDR, params[0]);
    }
}
