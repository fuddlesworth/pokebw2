// The ROM names this file iss_switch.c.
#include "types.h"
#include "gfl/heap/heap.h"
#include "system/sound/interactive_sound/interactive_sound_switch.h"
#include "system/sound/sound_system.h"

// One switch of the interactive sound system's BGM switch sets: a group of the BGM's tracks that is on or muted, or
// fades between the two. Names and layout from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

typedef enum {
    INTERACTIVE_SOUND_SWITCH_ON,
    INTERACTIVE_SOUND_SWITCH_MUTED,
    INTERACTIVE_SOUND_SWITCH_FADE_IN,
    INTERACTIVE_SOUND_SWITCH_FADE_OUT,
} InteractiveSoundSwitchState;

struct ISSSwitch {
    InteractiveSoundSwitchState state;
    // The frames the fade has run, and its length
    u16 nowFrame;
    u16 endFrame;
    // The BGM's tracks the switch controls
    u16 trackMask;
};

static ISSSwitch *InteractiveSoundSwitch_Alloc(HeapID heapId);
static void InteractiveSoundSwitch_FreeCore(ISSSwitch *sw);
static void InteractiveSoundSwitch_Reset(ISSSwitch *sw);
static void InteractiveSoundSwitch_SetCore(ISSSwitch *sw, u16 fadeFrames, u16 trackMask);
static void InteractiveSoundSwitch_AdvanceFade(ISSSwitch *sw);
static BOOL InteractiveSoundSwitch_IsFadeOver(ISSSwitch *sw);
static void InteractiveSoundSwitch_UpdateCore(ISSSwitch *sw);
static void InteractiveSoundSwitch_Update_ON(ISSSwitch *sw);
static void InteractiveSoundSwitch_Update_OFF(ISSSwitch *sw);
static void InteractiveSoundSwitch_Update_FADE_IN(ISSSwitch *sw);
static void InteractiveSoundSwitch_Update_FADE_OUT(ISSSwitch *sw);
static void InteractiveSoundSwitch_RequestFadeInCore(ISSSwitch *sw);
static void InteractiveSoundSwitch_RequestFadeOutCore(ISSSwitch *sw);
static void InteractiveSoundSwitch_UnmuteCore(ISSSwitch *sw);
static void InteractiveSoundSwitch_MuteCore(ISSSwitch *sw);
static InteractiveSoundSwitchState InteractiveSoundSwitch_GetState(ISSSwitch *sw);
static void InteractiveSoundSwitch_SetState(ISSSwitch *sw, InteractiveSoundSwitchState state);
static int InteractiveSoundSwitch_CalculationVolume(ISSSwitch *sw);
static void InteractiveSoundSwitch_CommitVolumeCore(ISSSwitch *sw, int masterVolume);
static BOOL InteractiveSoundSwitch_IsOnCore(ISSSwitch *sw);
static BOOL InteractiveSoundSwitch_IsOffCore(ISSSwitch *sw);

ISSSwitch *InteractiveSoundSwitch_Create(HeapID heapId) {
    ISSSwitch *sw = InteractiveSoundSwitch_Alloc(heapId);

    InteractiveSoundSwitch_Reset(sw);
    return sw;
}

void InteractiveSoundSwitch_Free(ISSSwitch *sw) {
    InteractiveSoundSwitch_FreeCore(sw);
}

void InteractiveSoundSwitch_Set(ISSSwitch *sw, u16 fadeFrames, u16 trackMask) {
    InteractiveSoundSwitch_SetCore(sw, fadeFrames, trackMask);
}

BOOL InteractiveSoundSwitch_IsOn(ISSSwitch *sw) {
    return InteractiveSoundSwitch_IsOnCore(sw);
}

void InteractiveSoundSwitch_RequestFadeIn(ISSSwitch *sw) {
    InteractiveSoundSwitch_RequestFadeInCore(sw);
}

void InteractiveSoundSwitch_RequestFadeOut(ISSSwitch *sw) {
    InteractiveSoundSwitch_RequestFadeOutCore(sw);
}

void InteractiveSoundSwitch_Unmute(ISSSwitch *sw) {
    InteractiveSoundSwitch_UnmuteCore(sw);
}

void InteractiveSoundSwitch_Mute(ISSSwitch *sw) {
    InteractiveSoundSwitch_MuteCore(sw);
}

void InteractiveSoundSwitch_Update(ISSSwitch *sw) {
    InteractiveSoundSwitch_UpdateCore(sw);
}

void InteractiveSoundSwitch_CommitVolume(ISSSwitch *sw, int masterVolume) {
    InteractiveSoundSwitch_CommitVolumeCore(sw, masterVolume);
}

static ISSSwitch *InteractiveSoundSwitch_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(ISSSwitch), FALSE, "iss_switch.c", 278);
}

static void InteractiveSoundSwitch_FreeCore(ISSSwitch *sw) {
    GFL_HeapFree(sw);
}

static void InteractiveSoundSwitch_Reset(ISSSwitch *sw) {
    sw->state = INTERACTIVE_SOUND_SWITCH_MUTED;
    sw->nowFrame = 0;
    sw->endFrame = 0;
    sw->trackMask = 0;
}

static void InteractiveSoundSwitch_SetCore(ISSSwitch *sw, u16 fadeFrames, u16 trackMask) {
    sw->endFrame = fadeFrames;
    sw->trackMask = trackMask;
}

static void InteractiveSoundSwitch_AdvanceFade(ISSSwitch *sw) {
    sw->nowFrame++;
    if (sw->endFrame < sw->nowFrame) {
        sw->nowFrame = sw->endFrame;
    }
}

static BOOL InteractiveSoundSwitch_IsFadeOver(ISSSwitch *sw) {
    if (sw->endFrame <= sw->nowFrame) {
        return TRUE;
    }
    return FALSE;
}

static void InteractiveSoundSwitch_UpdateCore(ISSSwitch *sw) {
    switch (InteractiveSoundSwitch_GetState(sw)) {
    case INTERACTIVE_SOUND_SWITCH_ON:
        InteractiveSoundSwitch_Update_ON(sw);
        break;
    case INTERACTIVE_SOUND_SWITCH_MUTED:
        InteractiveSoundSwitch_Update_OFF(sw);
        break;
    case INTERACTIVE_SOUND_SWITCH_FADE_IN:
        InteractiveSoundSwitch_Update_FADE_IN(sw);
        break;
    case INTERACTIVE_SOUND_SWITCH_FADE_OUT:
        InteractiveSoundSwitch_Update_FADE_OUT(sw);
        break;
    }
}

static void InteractiveSoundSwitch_Update_ON(ISSSwitch *sw) {
}

static void InteractiveSoundSwitch_Update_OFF(ISSSwitch *sw) {
}

static void InteractiveSoundSwitch_Update_FADE_IN(ISSSwitch *sw) {
    InteractiveSoundSwitch_AdvanceFade(sw);
    if (InteractiveSoundSwitch_IsFadeOver(sw) == TRUE) {
        InteractiveSoundSwitch_SetState(sw, INTERACTIVE_SOUND_SWITCH_ON);
    }
}

static void InteractiveSoundSwitch_Update_FADE_OUT(ISSSwitch *sw) {
    InteractiveSoundSwitch_AdvanceFade(sw);
    if (InteractiveSoundSwitch_IsFadeOver(sw) == TRUE) {
        InteractiveSoundSwitch_SetState(sw, INTERACTIVE_SOUND_SWITCH_MUTED);
    }
}

static void InteractiveSoundSwitch_RequestFadeInCore(ISSSwitch *sw) {
    if (InteractiveSoundSwitch_IsOnCore(sw) != TRUE) {
        InteractiveSoundSwitch_SetState(sw, INTERACTIVE_SOUND_SWITCH_FADE_IN);
    }
}

static void InteractiveSoundSwitch_RequestFadeOutCore(ISSSwitch *sw) {
    if (InteractiveSoundSwitch_IsOffCore(sw) != TRUE) {
        InteractiveSoundSwitch_SetState(sw, INTERACTIVE_SOUND_SWITCH_FADE_OUT);
    }
}

static void InteractiveSoundSwitch_UnmuteCore(ISSSwitch *sw) {
    InteractiveSoundSwitch_SetState(sw, INTERACTIVE_SOUND_SWITCH_ON);
}

static void InteractiveSoundSwitch_MuteCore(ISSSwitch *sw) {
    InteractiveSoundSwitch_SetState(sw, INTERACTIVE_SOUND_SWITCH_MUTED);
}

static InteractiveSoundSwitchState InteractiveSoundSwitch_GetState(ISSSwitch *sw) {
    return sw->state;
}

static void InteractiveSoundSwitch_SetState(ISSSwitch *sw, InteractiveSoundSwitchState state) {
    sw->state = state;
    sw->nowFrame = 0;
}

static int InteractiveSoundSwitch_CalculationVolume(ISSSwitch *sw) {
    int volume;

    switch (InteractiveSoundSwitch_GetState(sw)) {
    case INTERACTIVE_SOUND_SWITCH_ON:
        return SND_VOLUME_MAX;
    case INTERACTIVE_SOUND_SWITCH_MUTED:
        return 0;
    case INTERACTIVE_SOUND_SWITCH_FADE_IN:
        volume = SND_VOLUME_MAX * sw->nowFrame / sw->endFrame;
        break;
    case INTERACTIVE_SOUND_SWITCH_FADE_OUT:
        volume = SND_VOLUME_MAX - SND_VOLUME_MAX * sw->nowFrame / sw->endFrame;
        break;
    }
    return volume;
}

static void InteractiveSoundSwitch_CommitVolumeCore(ISSSwitch *sw, int masterVolume) {
    GFL_SoundBGMSetVolume(sw->trackMask, InteractiveSoundSwitch_CalculationVolume(sw) * masterVolume / SND_VOLUME_MAX);
}

static BOOL InteractiveSoundSwitch_IsOnCore(ISSSwitch *sw) {
    switch (InteractiveSoundSwitch_GetState(sw)) {
    case INTERACTIVE_SOUND_SWITCH_ON:
        return TRUE;
    case INTERACTIVE_SOUND_SWITCH_MUTED:
        return FALSE;
    case INTERACTIVE_SOUND_SWITCH_FADE_IN:
        return TRUE;
    case INTERACTIVE_SOUND_SWITCH_FADE_OUT:
        return FALSE;
    }
    return FALSE;
}

static BOOL InteractiveSoundSwitch_IsOffCore(ISSSwitch *sw) {
    switch (InteractiveSoundSwitch_GetState(sw)) {
    case INTERACTIVE_SOUND_SWITCH_ON:
        return FALSE;
    case INTERACTIVE_SOUND_SWITCH_MUTED:
        return TRUE;
    case INTERACTIVE_SOUND_SWITCH_FADE_IN:
        return FALSE;
    case INTERACTIVE_SOUND_SWITCH_FADE_OUT:
        return TRUE;
    }
    return FALSE;
}
