#ifndef POKEBW2_FIELD_EFFECT_EFFECT_VBLANK_REQUEST_H
#define POKEBW2_FIELD_EFFECT_EFFECT_VBLANK_REQUEST_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// A request of each screen's blending, which FieldDisplayControl_Update makes once, by its proc
enum {
    FIELD_DISPLAY_REQUEST_NONE,
    FIELD_DISPLAY_REQUEST_RESET_BRIGHTNESS,
    FIELD_DISPLAY_REQUEST_SET_ALPHA,
    FIELD_DISPLAY_REQUEST_SET_BRIGHTNESS,
    FIELD_DISPLAY_REQUEST_SET_ALL,
    FIELD_DISPLAY_REQUEST_ADJUST_ALPHA,
    FIELD_DISPLAY_REQUEST_ADJUST_BRIGHTNESS,
};

// A background whose shown state no request changes
#define FIELD_DISPLAY_BG_UNCHANGED 0xff

struct FieldDispControl {
    // A FIELD_DISP_REQUEST_ value
    u16 requestA;
    u16 requestB;
    u32 alphaA;
    u32 betaA;
    u32 planeMaskA;
    u32 complementA;
    u32 allA;
    u32 alphaB;
    u32 betaB;
    u32 planeMaskB;
    u32 complementB;
    u32 allB;
    // TRUE, FALSE or FIELD_DISPLAY_BG_UNCHANGED
    u8 bgEnabled[8];
    u8 brightnessRequest[2];
    s8 brightnessValue[2];
};

extern const char data_ov036_021d56f0[];

FieldDispControl *FieldDisplayControl_Create(HeapID heapId);
void FieldDisplayControl_Free(FieldDispControl *control);
void FieldDisplayControl_Update(FieldDispControl *control);
void FieldDisplayControlProc_ResetBrightness(const u32 *params, u32 screen);
void FieldDisplayControlProc_SetAlpha(const u32 *params, u32 screen);
void FieldDisplayControlProc_SetBrightness(const u32 *params, u32 screen);
void FieldDisplayControlProc_SetAll(const u32 *params, u32 screen);
void FieldDisplayControlProc_AdjustAlpha(const u32 *params, u32 screen);
void FieldDisplayControlProc_AdjustBrightness(const u32 *params, u32 screen);
void FieldDisplayControl_RequestAdjustAlphaA(FieldDispControl *control, u32 alpha, u32 complement);
void FieldDisplayControl_RequestSetAlphaA(FieldDispControl *control, u32 alpha, u32 beta, u32 planeMask,
                                          u32 complement);
void FieldDisplayControl_RequestSetAllA(FieldDispControl *control, u32 alpha, u32 beta, u32 planeMask, u32 complement,
                                        u32 all);
void FieldDisplayControl_RequestSetAlphaB(FieldDispControl *control, u32 alpha, u32 beta, u32 planeMask,
                                          u32 complement);
void FieldDisplayControl_RequestSetBGEnabled(FieldDispControl *control, u32 bgId, BOOL enabled);

#endif // POKEBW2_FIELD_EFFECT_EFFECT_VBLANK_REQUEST_H
