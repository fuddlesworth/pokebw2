// The ROM names this file iss_switch_set.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "nitro/math.h"
#include "system/sound/interactive_sound/interactive_sound_switch.h"
#include "system/sound/interactive_sound/interactive_sound_switch_set.h"
#include "system/sound/sound_system.h"

// A BGM's switch set in the interactive sound system: the switches of the BGM's tracks, the zones the set plays in and
// the master volume, which fades. Names and layout from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0),
// except InteractiveSoundSwitchSet_ResetState and InteractiveSoundSwitchSet_ApplyVolume. swan names
// InteractiveSoundSwitchSystem_GetZoneIDCount and InteractiveSoundSwitchSystem_GetZoneID after the switch system,
// though they read the set

#define INTERACTIVE_SOUND_SWITCH_SET_ZONE_MAX 9

typedef enum {
    INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP,
    INTERACTIVE_SOUND_SWITCH_SET_VOLUME_LOWER,
    INTERACTIVE_SOUND_SWITCH_SET_VOLUME_RAISE,
} InteractiveSoundSwitchSetVolumeFadeState;

struct InteractiveSoundSwitchSet {
    InteractiveSoundSwitchSetVolumeFadeState fadeStatus;
    u32 bgmId;
    // The zones the set plays in
    u16 zoneIds[INTERACTIVE_SOUND_SWITCH_SET_ZONE_MAX];
    u8 zoneIdCount;
    InteractiveSoundSwitch *switches[INTERACTIVE_SOUND_SWITCH_COUNT];
    int masterVolume;
    // The fade's change of volume, and the volume it started from
    int fadeVolumeAddend;
    int baseVolume;
    // The frames the fade has run, and its length
    u16 nowFrame;
    u16 endFrame;
};

static void InteractiveSoundSwitchSet_Init(InteractiveSoundSwitchSet *set);
static InteractiveSoundSwitchSet *InteractiveSoundSwitchSet_Alloc(HeapID heapId);
static void InteractiveSoundSwitchSet_FreeCore(InteractiveSoundSwitchSet *set);
static void InteractiveSoundSwitchSet_CreateSwitches(InteractiveSoundSwitchSet *set, HeapID heapId);
static void InteractiveSoundSwitchSet_FreeSwitches(InteractiveSoundSwitchSet *set);
static void InteractiveSoundSwitchSet_LoadArcDataCore(InteractiveSoundSwitchSet *set, u32 dataId);
static void InteractiveSoundSwitchSet_UpdateCore(InteractiveSoundSwitchSet *set);
static void InteractiveSoundSwitchSet_RequestSwitchFadeInCore(InteractiveSoundSwitchSet *set,
                                                              InteractiveSoundSwitchIndex switchIndex);
static void InteractiveSoundSwitchSet_RequestSwitchFadeOutCore(InteractiveSoundSwitchSet *set,
                                                               InteractiveSoundSwitchIndex switchIndex);
static void InteractiveSoundSwitchSet_Reset(InteractiveSoundSwitchSet *set);
static u32 InteractiveSoundSwitchSet_GetBGMIdCore(InteractiveSoundSwitchSet *set);
static u8 InteractiveSoundSwitchSystem_GetZoneIDCount(InteractiveSoundSwitchSet *set);
static u16 InteractiveSoundSwitchSystem_GetZoneID(InteractiveSoundSwitchSet *set, int index);
static BOOL InteractiveSoundSwitchSet_CheckHasZoneCore(InteractiveSoundSwitchSet *set, u16 zoneId);
static BOOL InteractiveSoundSwitchSet_IsSwitchOnCore(InteractiveSoundSwitchSet *set,
                                                     InteractiveSoundSwitchIndex switchIndex);
static InteractiveSoundSwitch *InteractiveSoundSwitchSet_GetSwitch(InteractiveSoundSwitchSet *set,
                                                                   InteractiveSoundSwitchIndex switchIndex);
static void InteractiveSoundSwitchSet_CommitVolume(InteractiveSoundSwitchSet *set);
static void InteractiveSoundSwitchSet_UpdateFadeIn(InteractiveSoundSwitchSet *set);
static void InteractiveSoundSwitchSet_UpdateFadeOut(InteractiveSoundSwitchSet *set);
static void InteractiveSoundSwitchSet_AdvanceFade(InteractiveSoundSwitchSet *set);
static BOOL InteractiveSoundSwitchSet_IsFadeOver(InteractiveSoundSwitchSet *set);

InteractiveSoundSwitchSet *InteractiveSoundSwitchSet_Create(HeapID heapId) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSet_Alloc(heapId);

    InteractiveSoundSwitchSet_Init(set);
    InteractiveSoundSwitchSet_CreateSwitches(set, heapId);
    return set;
}

void InteractiveSoundSwitchSet_Free(InteractiveSoundSwitchSet *set) {
    InteractiveSoundSwitchSet_FreeSwitches(set);
    InteractiveSoundSwitchSet_FreeCore(set);
}

void InteractiveSoundSwitchSet_LoadArcData(InteractiveSoundSwitchSet *set, u32 dataId, HeapID heapId) {
    InteractiveSoundSwitchSet_LoadArcDataCore(set, dataId);
}

void InteractiveSoundSwitchSet_Update(InteractiveSoundSwitchSet *set) {
    InteractiveSoundSwitchSet_UpdateCore(set);
}

void InteractiveSoundSwitchSet_RequestSwitchFadeIn(InteractiveSoundSwitchSet *set,
                                                   InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitchSet_RequestSwitchFadeInCore(set, switchIndex);
}

void InteractiveSoundSwitchSet_UnmuteSwitch(InteractiveSoundSwitchSet *set, InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitch_Unmute(InteractiveSoundSwitchSet_GetSwitch(set, switchIndex));
}

void InteractiveSoundSwitchSet_RequestSwitchFadeOut(InteractiveSoundSwitchSet *set,
                                                    InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitchSet_RequestSwitchFadeOutCore(set, switchIndex);
}

void InteractiveSoundSwitchSet_MuteSwitch(InteractiveSoundSwitchSet *set, InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitch_Mute(InteractiveSoundSwitchSet_GetSwitch(set, switchIndex));
}

void InteractiveSoundSwitchSet_ResetState(InteractiveSoundSwitchSet *set) {
    InteractiveSoundSwitchSet_Reset(set);
}

u32 InteractiveSoundSwitchSet_GetBGMId(InteractiveSoundSwitchSet *set) {
    return InteractiveSoundSwitchSet_GetBGMIdCore(set);
}

BOOL InteractiveSoundSwitchSet_CheckHasZone(InteractiveSoundSwitchSet *set, u16 zoneId) {
    return InteractiveSoundSwitchSet_CheckHasZoneCore(set, zoneId);
}

BOOL InteractiveSoundSwitchSet_IsSwitchOn(InteractiveSoundSwitchSet *set, InteractiveSoundSwitchIndex switchIndex) {
    return InteractiveSoundSwitchSet_IsSwitchOnCore(set, switchIndex);
}

void InteractiveSoundSwitchSet_ApplyVolume(InteractiveSoundSwitchSet *set) {
    InteractiveSoundSwitchSet_CommitVolume(set);
}

void InteractiveSoundSwitchSet_SetMasterVolumeFade(InteractiveSoundSwitchSet *set, int volume, u16 frames) {
    if (frames == 0) {
        set->masterVolume = volume;
        set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP;
        return;
    }
    if (set->masterVolume < volume) {
        set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_RAISE;
    } else if (set->masterVolume > volume) {
        set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_LOWER;
    } else {
        set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP;
        return;
    }
    set->nowFrame = 0;
    set->endFrame = frames;
    set->fadeVolumeAddend = MATH_ABS(set->masterVolume - volume);
    set->baseVolume = set->masterVolume;
}

static void InteractiveSoundSwitchSet_Init(InteractiveSoundSwitchSet *set) {
    int i;

    set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP;
    set->bgmId = 0;
    set->zoneIdCount = 0;
    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_SET_ZONE_MAX; i++) {
        set->zoneIds[i] = 0;
    }
    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        set->switches[i] = NULL;
    }
    set->masterVolume = SND_VOLUME_MAX;
    set->fadeVolumeAddend = SND_VOLUME_MAX;
    set->baseVolume = SND_VOLUME_MAX;
    set->nowFrame = 0;
    set->endFrame = 0;
}

static InteractiveSoundSwitchSet *InteractiveSoundSwitchSet_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(InteractiveSoundSwitchSet), FALSE, "iss_switch_set.c", 408);
}

static void InteractiveSoundSwitchSet_FreeCore(InteractiveSoundSwitchSet *set) {
    GFL_HeapFree(set);
}

static void InteractiveSoundSwitchSet_CreateSwitches(InteractiveSoundSwitchSet *set, HeapID heapId) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        set->switches[i] = InteractiveSoundSwitch_Create(heapId);
    }
}

static void InteractiveSoundSwitchSet_FreeSwitches(InteractiveSoundSwitchSet *set) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        InteractiveSoundSwitch_Free(set->switches[i]);
        set->switches[i] = NULL;
    }
}

// The file holds the BGM, each switch's tracks, the length of the switches' fades, then the count of zones and the
// zones
static void InteractiveSoundSwitchSet_LoadArcDataCore(InteractiveSoundSwitchSet *set, u32 dataId) {
    u16 fadeFrames;
    u16 trackMasks[INTERACTIVE_SOUND_SWITCH_COUNT];
    // Both start at 0 in their declarations, as the original's shared zero register shows
    int i = 0;
    u32 offset = 0;

    GFL_ArcSystemReadRange(&set->bgmId, ARCID_ISS_SWITCH, dataId, offset, sizeof(set->bgmId));
    offset += sizeof(set->bgmId);
    for (; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        GFL_ArcSystemReadRange(&trackMasks[i], ARCID_ISS_SWITCH, dataId, offset, sizeof(u16));
        offset += sizeof(u16);
    }
    GFL_ArcSystemReadRange(&fadeFrames, ARCID_ISS_SWITCH, dataId, offset, sizeof(u16));
    offset += sizeof(u16);
    GFL_ArcSystemReadRange(&set->zoneIdCount, ARCID_ISS_SWITCH, dataId, offset, sizeof(u8));
    offset += sizeof(u8);
    GFL_ArcSystemReadRange(set->zoneIds, ARCID_ISS_SWITCH, dataId, offset, set->zoneIdCount * sizeof(u16));
    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        InteractiveSoundSwitch_Set(InteractiveSoundSwitchSet_GetSwitch(set, i), fadeFrames, trackMasks[i]);
    }
}

static void InteractiveSoundSwitchSet_UpdateCore(InteractiveSoundSwitchSet *set) {
    int i;

    switch (set->fadeStatus) {
    case INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP:
        break;
    case INTERACTIVE_SOUND_SWITCH_SET_VOLUME_RAISE:
        InteractiveSoundSwitchSet_UpdateFadeIn(set);
        break;
    case INTERACTIVE_SOUND_SWITCH_SET_VOLUME_LOWER:
        InteractiveSoundSwitchSet_UpdateFadeOut(set);
        break;
    }
    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        InteractiveSoundSwitch_Update(InteractiveSoundSwitchSet_GetSwitch(set, i));
    }
}

static void InteractiveSoundSwitchSet_RequestSwitchFadeInCore(InteractiveSoundSwitchSet *set,
                                                              InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitch_RequestFadeIn(InteractiveSoundSwitchSet_GetSwitch(set, switchIndex));
}

static void InteractiveSoundSwitchSet_RequestSwitchFadeOutCore(InteractiveSoundSwitchSet *set,
                                                               InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitch_RequestFadeOut(InteractiveSoundSwitchSet_GetSwitch(set, switchIndex));
}

static void InteractiveSoundSwitchSet_Reset(InteractiveSoundSwitchSet *set) {
    int i;

    set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP;
    set->masterVolume = SND_VOLUME_MAX;
    set->fadeVolumeAddend = SND_VOLUME_MAX;
    set->baseVolume = SND_VOLUME_MAX;
    set->nowFrame = 0;
    set->endFrame = 0;
    InteractiveSoundSwitch_Unmute(InteractiveSoundSwitchSet_GetSwitch(set, 0));
    for (i = 1; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        InteractiveSoundSwitch_Mute(InteractiveSoundSwitchSet_GetSwitch(set, i));
    }
}

static u32 InteractiveSoundSwitchSet_GetBGMIdCore(InteractiveSoundSwitchSet *set) {
    return set->bgmId;
}

static u8 InteractiveSoundSwitchSystem_GetZoneIDCount(InteractiveSoundSwitchSet *set) {
    return set->zoneIdCount;
}

static u16 InteractiveSoundSwitchSystem_GetZoneID(InteractiveSoundSwitchSet *set, int index) {
    return set->zoneIds[index];
}

static BOOL InteractiveSoundSwitchSet_CheckHasZoneCore(InteractiveSoundSwitchSet *set, u16 zoneId) {
    int count = InteractiveSoundSwitchSystem_GetZoneIDCount(set);
    int i;

    for (i = 0; i < count; i++) {
        if (zoneId == InteractiveSoundSwitchSystem_GetZoneID(set, i)) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL InteractiveSoundSwitchSet_IsSwitchOnCore(InteractiveSoundSwitchSet *set,
                                                     InteractiveSoundSwitchIndex switchIndex) {
    return InteractiveSoundSwitch_IsOn(InteractiveSoundSwitchSet_GetSwitch(set, switchIndex));
}

static InteractiveSoundSwitch *InteractiveSoundSwitchSet_GetSwitch(InteractiveSoundSwitchSet *set,
                                                                   InteractiveSoundSwitchIndex switchIndex) {
    return set->switches[switchIndex];
}

static void InteractiveSoundSwitchSet_CommitVolume(InteractiveSoundSwitchSet *set) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_COUNT; i++) {
        InteractiveSoundSwitch_CommitVolume(InteractiveSoundSwitchSet_GetSwitch(set, i), set->masterVolume);
    }
}

static void InteractiveSoundSwitchSet_UpdateFadeIn(InteractiveSoundSwitchSet *set) {
    InteractiveSoundSwitchSet_AdvanceFade(set);
    set->masterVolume = set->baseVolume + set->fadeVolumeAddend * set->nowFrame / set->endFrame;
    if (InteractiveSoundSwitchSet_IsFadeOver(set) == TRUE) {
        set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP;
    }
}

static void InteractiveSoundSwitchSet_UpdateFadeOut(InteractiveSoundSwitchSet *set) {
    InteractiveSoundSwitchSet_AdvanceFade(set);
    set->masterVolume = set->baseVolume - set->fadeVolumeAddend * set->nowFrame / set->endFrame;
    if (InteractiveSoundSwitchSet_IsFadeOver(set) == TRUE) {
        set->fadeStatus = INTERACTIVE_SOUND_SWITCH_SET_VOLUME_KEEP;
    }
}

static void InteractiveSoundSwitchSet_AdvanceFade(InteractiveSoundSwitchSet *set) {
    set->nowFrame++;
    if (set->endFrame < set->nowFrame) {
        set->nowFrame = set->endFrame;
    }
}

static BOOL InteractiveSoundSwitchSet_IsFadeOver(InteractiveSoundSwitchSet *set) {
    if (set->endFrame <= set->nowFrame) {
        return TRUE;
    }
    return FALSE;
}
