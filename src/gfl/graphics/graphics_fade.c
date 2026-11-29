// The ROM names this file fade.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "nitro/hw.h"

// A fade steps the brightness by step every wait frames until it reaches the end. updateFreq scales the step and
// divides the wait, for callers that update the fade less often than every frame
typedef struct {
    u32 mode;
    s32 brightnessStart;
    s32 brightness;
    s32 brightnessEnd;
    s32 wait;
    s32 waitFrames;
    s32 step;
    s32 updateFreq;
} FadeManager;

static FadeManager *sFadeManager;

void GFL_FadeCreate(u32 heapId) {
    sFadeManager = GFL_HeapAllocate(heapId, sizeof(FadeManager), FALSE, "fade.c", 50);
    MI_CpuFill8(sFadeManager, 0, sizeof(FadeManager));
    GFL_FadeSetUpdateFreqOne();
}

void GFL_FadeUpdate(void) {
    if (sFadeManager == NULL || !(sFadeManager->mode & 0xf)) {
        return;
    }
    if (sFadeManager->wait != 0) {
        sFadeManager->wait--;
        return;
    }
    sFadeManager->wait = sFadeManager->waitFrames;
    sFadeManager->brightness += sFadeManager->step;
    if ((sFadeManager->brightness >= sFadeManager->brightnessEnd && sFadeManager->step > 0) ||
        (sFadeManager->brightness <= sFadeManager->brightnessEnd && sFadeManager->step < 0)) {
        sFadeManager->brightness = sFadeManager->brightnessEnd;
    }
    GFL_FadeFlush();
    if (sFadeManager->brightness == sFadeManager->brightnessEnd) {
        sFadeManager->mode = 0;
    }
}

s32 GFL_FadeGetUpdateFreq(void) {
    return sFadeManager->updateFreq;
}

void GFL_FadeSetUpdateFreq(s32 updateFreq) {
    sFadeManager->updateFreq = updateFreq;
}

void GFL_FadeSetUpdateFreqOne(void) {
    sFadeManager->updateFreq = 1;
}

void GFL_FadeSet(u32 mode, s32 brightnessStart, s32 brightnessEnd, s32 slowness) {
    sFadeManager->mode = mode;
    sFadeManager->brightnessStart = brightnessStart;
    sFadeManager->brightnessEnd = brightnessEnd;
    // A negative slowness steps by more than 1 each frame instead of waiting
    if (slowness < 0) {
        sFadeManager->step = (slowness < 0 ? -slowness : slowness) + 1;
        sFadeManager->wait = 0;
        sFadeManager->waitFrames = 0;
    } else {
        sFadeManager->step = 1;
        sFadeManager->wait = slowness;
        sFadeManager->waitFrames = slowness;
    }
    sFadeManager->step *= sFadeManager->updateFreq;
    if (slowness > 0) {
        sFadeManager->wait /= sFadeManager->updateFreq;
        sFadeManager->waitFrames = slowness;
    }
    if (sFadeManager->brightnessStart > sFadeManager->brightnessEnd) {
        sFadeManager->step *= -1;
    }
    sFadeManager->brightness = sFadeManager->brightnessStart;
    GFL_FadeFlush();
}

BOOL GFL_FadeIsRunning(void) {
    return sFadeManager->mode != 0 ? TRUE : FALSE;
}

void GFL_FadeFlush(void) {
    if (sFadeManager->mode & FADE_ENGINE_A_BLACK) {
        GX_SetMasterBrightness(-sFadeManager->brightness);
    }
    if (sFadeManager->mode & FADE_ENGINE_B_BLACK) {
        GXS_SetMasterBrightness(-sFadeManager->brightness);
    }
    if (sFadeManager->mode & FADE_ENGINE_A_WHITE) {
        GX_SetMasterBrightness(sFadeManager->brightness);
    }
    if (sFadeManager->mode & FADE_ENGINE_B_WHITE) {
        GXS_SetMasterBrightness(sFadeManager->brightness);
    }
}
