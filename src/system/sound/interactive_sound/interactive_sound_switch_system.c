// The ROM names this file iss_switch_sys.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/sound/interactive_sound/interactive_sound_switch_set.h"
#include "system/sound/interactive_sound/interactive_sound_switch_system.h"
#include "system/sound/sound_system.h"

// The interactive sound system's BGM switches. Each BGM with switches has a switch set, loaded from ARCID_ISS_SWITCH;
// the system updates the set of the BGM that is playing, and keeps requests to mute switches or fade the master volume
// until their BGM plays. Names and layouts from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// InteractiveSoundSwitchSystem_ResetSwitches, InteractiveSoundSwitchSystem_ResetMuteStateChangeRequests and
// InteractiveSoundSwitchSystem_ResetMasterVolumeChangeRequest

#define INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX 4

typedef struct {
    BOOL enabled;
    BOOL isUnmute;
    u32 bgmId;
    InteractiveSoundSwitchIndex switchIndex;
} InteractiveSoundSwitchMuteStateChangeRequest;

typedef struct {
    BOOL enabled;
    u32 bgmId;
    int targetVolume;
    // The fade's length, in frames
    u16 interval;
} InteractiveSoundSwitchMasterVolumeChangeRequest;

struct InteractiveSoundSwitchSystem {
    BOOL isEnabled;
    u8 setCount;
    InteractiveSoundSwitchSet **switchSets;
    // The switch set of the BGM that is playing
    InteractiveSoundSwitchSet *nowSwitchSet;
    InteractiveSoundSwitchMuteStateChangeRequest muteStateChangeRequests[INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX];
    InteractiveSoundSwitchMasterVolumeChangeRequest volumeChangeRequest;
};

static void InteractiveSoundSwitchSystem_Reset(InteractiveSoundSwitchSystem *switchSystem);
static InteractiveSoundSwitchSystem *InteractiveSoundSwitchSystem_Alloc(HeapID heapId);
static void InteractiveSoundSwitchSystem_FreeCore(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitchSystem_LoadArcData(InteractiveSoundSwitchSystem *switchSystem, HeapID heapId);
static void InteractiveSoundSwitchSystem_FreeSwitchSets(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitchSystem_UpdateSwitchSet(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitchSystem_EnableCore(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitchSystem_DisableCore(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitchSystem_ChangeZoneCore(InteractiveSoundSwitchSystem *switchSystem, u16 zoneId);
static u8 InteractiveSoundSwitchSystem_GetSwitchSetCount(InteractiveSoundSwitchSystem *switchSystem);
static InteractiveSoundSwitchSet *InteractiveSoundSwitchSystem_GetSwitchSet(InteractiveSoundSwitchSystem *switchSystem,
                                                                            u8 index);
static InteractiveSoundSwitchSet *
InteractiveSoundSwitchSystem_GetNowSwitchSet(InteractiveSoundSwitchSystem *switchSystem);
static BOOL InteractiveSoundSwitchSystem_IsZoneIDNoNeedSetup(InteractiveSoundSwitchSystem *switchSystem, u16 zoneId);
static InteractiveSoundSwitchSet *
InteractiveSoundSwitchSystem_GetSwitchSetForBGM(InteractiveSoundSwitchSystem *switchSystem, u32 bgm);
static BOOL InteractiveSoundSwitchSystem_ChangeSwitchSetForBGM(InteractiveSoundSwitchSystem *switchSystem, u32 bgm);
static void InteractiveSoundSwitchSystem_CommitVolume(InteractiveSoundSwitchSystem *switchSystem);
static u32 InteractiveSoundSwitchSystem_GetBGMID(void);
static BOOL InteractiveSoundSwitchSystem_IsEnabled(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitchSystem_ResetSwitchSetState(InteractiveSoundSwitchSystem *switchSystem);
static void InteractiveSoundSwitch_RequestSwitchMuteStateChangeCore(InteractiveSoundSwitchSystem *switchSystem,
                                                                    InteractiveSoundSwitchIndex switchIndex,
                                                                    BOOL unmute, u32 bgm);
static void InteractiveSoundSwitchMuteStateChangeRequest_Set(InteractiveSoundSwitchMuteStateChangeRequest *request,
                                                             InteractiveSoundSwitchIndex switchIndex, BOOL unmute,
                                                             u32 bgm);
static void InteractiveSoundSwitchMuteStateChangeRequest_Reset(InteractiveSoundSwitchMuteStateChangeRequest *request);
static void
InteractiveSoundSwitchSystem_ProcessMuteStateChangeRequest(InteractiveSoundSwitchMuteStateChangeRequest *request,
                                                           InteractiveSoundSwitchSystem *switchSystem);
static BOOL
InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(InteractiveSoundSwitchMuteStateChangeRequest *request);
static void InteractiveSoundSwitchSystem_RequestMasterVolumeChangeCore(InteractiveSoundSwitchSystem *switchSystem,
                                                                       int volume, u16 frames, u32 bgm);
static void
InteractiveSoundSwitchMasterVolumeChangeRequest_Set(InteractiveSoundSwitchMasterVolumeChangeRequest *request,
                                                    int volume, u16 frames, u32 bgm);
static void
InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(InteractiveSoundSwitchMasterVolumeChangeRequest *request);
static void
InteractiveSoundSwitchSystem_ProcessMasterVolumeChangeRequest(InteractiveSoundSwitchMasterVolumeChangeRequest *request,
                                                              InteractiveSoundSwitchSystem *switchSystem);
static BOOL
InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(InteractiveSoundSwitchMasterVolumeChangeRequest *request);

InteractiveSoundSwitchSystem *InteractiveSoundSwitchSystem_Create(HeapID heapId) {
    InteractiveSoundSwitchSystem *switchSystem = InteractiveSoundSwitchSystem_Alloc(heapId);

    InteractiveSoundSwitchSystem_Reset(switchSystem);
    InteractiveSoundSwitchSystem_LoadArcData(switchSystem, heapId);
    return switchSystem;
}

void InteractiveSoundSwitchSystem_Free(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSystem_FreeSwitchSets(switchSystem);
    InteractiveSoundSwitchSystem_FreeCore(switchSystem);
}

void InteractiveSoundSwitchSystem_Update(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchMasterVolumeChangeRequest *volumeRequest;
    int i;

    if (InteractiveSoundSwitchSystem_IsEnabled(switchSystem)) {
        for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
            if (InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(&switchSystem->muteStateChangeRequests[i])) {
                InteractiveSoundSwitchSystem_ProcessMuteStateChangeRequest(&switchSystem->muteStateChangeRequests[i],
                                                                           switchSystem);
            }
        }
        volumeRequest = &switchSystem->volumeChangeRequest;
        if (InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(volumeRequest)) {
            InteractiveSoundSwitchSystem_ProcessMasterVolumeChangeRequest(volumeRequest, switchSystem);
        }
        InteractiveSoundSwitchSystem_UpdateSwitchSet(switchSystem);
        InteractiveSoundSwitchSystem_CommitVolume(switchSystem);
    }
}

void InteractiveSoundSwitchSystem_Enable(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSystem_EnableCore(switchSystem);
}

void InteractiveSoundSwitchSystem_Disable(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSystem_DisableCore(switchSystem);
}

void InteractiveSoundSwitchSystem_ChangeZone(InteractiveSoundSwitchSystem *switchSystem, u16 zoneId) {
    InteractiveSoundSwitchSystem_ChangeZoneCore(switchSystem, zoneId);
}

void InteractiveSoundSwitchSystem_SequenceMasterVolumeFade(InteractiveSoundSwitchSystem *switchSystem, int volume,
                                                           u16 frames) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        InteractiveSoundSwitchSet_SetMasterVolumeFade(set, volume, frames);
    }
}

void InteractiveSoundSwitchSystem_RequestSwitchFadeIn(InteractiveSoundSwitchSystem *switchSystem,
                                                      InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        InteractiveSoundSwitchSet_RequestSwitchFadeIn(set, switchIndex);
    }
}

void InteractiveSoundSwitchSystem_RequestSwitchFadeOut(InteractiveSoundSwitchSystem *switchSystem,
                                                       InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        InteractiveSoundSwitchSet_RequestSwitchFadeOut(set, switchIndex);
    }
}

BOOL InteractiveSoundSwitchSystem_IsSwitchOn(InteractiveSoundSwitchSystem *switchSystem,
                                             InteractiveSoundSwitchIndex switchIndex) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        return InteractiveSoundSwitchSet_IsSwitchOn(set, switchIndex);
    }
    return FALSE;
}

void InteractiveSoundSwitchSystem_ResetSwitches(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSystem_ResetSwitchSetState(switchSystem);
}

void InteractiveSoundSwitch_RequestSwitchMuteStateChange(InteractiveSoundSwitchSystem *switchSystem,
                                                         InteractiveSoundSwitchIndex switchIndex, BOOL unmute,
                                                         u32 bgm) {
    InteractiveSoundSwitch_RequestSwitchMuteStateChangeCore(switchSystem, switchIndex, unmute, bgm);
}

void InteractiveSoundSwitchSystem_ResetMuteStateChangeRequests(InteractiveSoundSwitchSystem *switchSystem) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
        InteractiveSoundSwitchMuteStateChangeRequest_Reset(&switchSystem->muteStateChangeRequests[i]);
    }
}

void InteractiveSoundSwitchSystem_RequestMasterVolumeChange(InteractiveSoundSwitchSystem *switchSystem, int volume,
                                                            u16 frames, u32 bgm) {
    InteractiveSoundSwitchSystem_RequestMasterVolumeChangeCore(switchSystem, volume, frames, bgm);
}

void InteractiveSoundSwitchSystem_ResetMasterVolumeChangeRequest(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(&switchSystem->volumeChangeRequest);
}

static void InteractiveSoundSwitchSystem_Reset(InteractiveSoundSwitchSystem *switchSystem) {
    int i;

    switchSystem->isEnabled = FALSE;
    switchSystem->setCount = 0;
    switchSystem->switchSets = NULL;
    switchSystem->nowSwitchSet = NULL;
    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
        InteractiveSoundSwitchMuteStateChangeRequest_Reset(&switchSystem->muteStateChangeRequests[i]);
    }
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(&switchSystem->volumeChangeRequest);
}

static InteractiveSoundSwitchSystem *InteractiveSoundSwitchSystem_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(InteractiveSoundSwitchSystem), FALSE, "iss_switch_sys.c", 409);
}

static void InteractiveSoundSwitchSystem_FreeCore(InteractiveSoundSwitchSystem *switchSystem) {
    GFL_HeapFree(switchSystem);
}

static void InteractiveSoundSwitchSystem_LoadArcData(InteractiveSoundSwitchSystem *switchSystem, HeapID heapId) {
    int count = GFL_ArcSystemGetDataMax(ARCID_ISS_SWITCH);
    int i;

    switchSystem->setCount = count;
    switchSystem->switchSets =
        GFL_HeapAllocate(heapId, count * sizeof(InteractiveSoundSwitchSet *), FALSE, "iss_switch_sys.c", 457);
    for (i = 0; i < count; i++) {
        InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSet_Create(heapId);

        InteractiveSoundSwitchSet_LoadArcData(set, i, heapId);
        switchSystem->switchSets[i] = set;
    }
}

static void InteractiveSoundSwitchSystem_FreeSwitchSets(InteractiveSoundSwitchSystem *switchSystem) {
    int count = switchSystem->setCount;
    int i;

    for (i = 0; i < count; i++) {
        InteractiveSoundSwitchSet_Free(switchSystem->switchSets[i]);
    }
    GFL_HeapFree(switchSystem->switchSets);
    switchSystem->setCount = 0;
    switchSystem->switchSets = NULL;
    switchSystem->nowSwitchSet = NULL;
}

static void InteractiveSoundSwitchSystem_UpdateSwitchSet(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        InteractiveSoundSwitchSet_Update(set);
    }
}

static void InteractiveSoundSwitchSystem_EnableCore(InteractiveSoundSwitchSystem *switchSystem) {
    if (InteractiveSoundSwitchSystem_IsEnabled(switchSystem) == TRUE) {
        return;
    }
    switchSystem->isEnabled = TRUE;
    if (InteractiveSoundSwitchSystem_ChangeSwitchSetForBGM(switchSystem, InteractiveSoundSwitchSystem_GetBGMID()) ==
        TRUE) {
        InteractiveSoundSwitchSystem_ResetSwitchSetState(switchSystem);
        InteractiveSoundSwitchSystem_CommitVolume(switchSystem);
    }
}

static void InteractiveSoundSwitchSystem_DisableCore(InteractiveSoundSwitchSystem *switchSystem) {
    if (InteractiveSoundSwitchSystem_IsEnabled(switchSystem)) {
        switchSystem->isEnabled = FALSE;
    }
}

static void InteractiveSoundSwitchSystem_ChangeZoneCore(InteractiveSoundSwitchSystem *switchSystem, u16 zoneId) {
    if (InteractiveSoundSwitchSystem_IsEnabled(switchSystem) &&
        InteractiveSoundSwitchSystem_IsZoneIDNoNeedSetup(switchSystem, zoneId) == FALSE) {
        InteractiveSoundSwitchSystem_ResetSwitchSetState(switchSystem);
        InteractiveSoundSwitchSystem_DisableCore(switchSystem);
    }
}

static u8 InteractiveSoundSwitchSystem_GetSwitchSetCount(InteractiveSoundSwitchSystem *switchSystem) {
    return switchSystem->setCount;
}

static InteractiveSoundSwitchSet *InteractiveSoundSwitchSystem_GetSwitchSet(InteractiveSoundSwitchSystem *switchSystem,
                                                                            u8 index) {
    return switchSystem->switchSets[index];
}

static InteractiveSoundSwitchSet *
InteractiveSoundSwitchSystem_GetNowSwitchSet(InteractiveSoundSwitchSystem *switchSystem) {
    return switchSystem->nowSwitchSet;
}

// Whether the BGM's switch set also plays in the zone
static BOOL InteractiveSoundSwitchSystem_IsZoneIDNoNeedSetup(InteractiveSoundSwitchSystem *switchSystem, u16 zoneId) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set == NULL) {
        return FALSE;
    }
    return InteractiveSoundSwitchSet_CheckHasZone(set, zoneId);
}

static InteractiveSoundSwitchSet *
InteractiveSoundSwitchSystem_GetSwitchSetForBGM(InteractiveSoundSwitchSystem *switchSystem, u32 bgm) {
    int count = InteractiveSoundSwitchSystem_GetSwitchSetCount(switchSystem);
    int i;

    for (i = 0; i < count; i++) {
        InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetSwitchSet(switchSystem, i);

        if (bgm == InteractiveSoundSwitchSet_GetBGMId(set)) {
            return set;
        }
    }
    return NULL;
}

// Returns whether the switch set changed
static BOOL InteractiveSoundSwitchSystem_ChangeSwitchSetForBGM(InteractiveSoundSwitchSystem *switchSystem, u32 bgm) {
    InteractiveSoundSwitchSet *nowSet = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetSwitchSetForBGM(switchSystem, bgm);

    if (nowSet == set) {
        return FALSE;
    }
    switchSystem->nowSwitchSet = set;
    return TRUE;
}

static void InteractiveSoundSwitchSystem_CommitVolume(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        InteractiveSoundSwitchSet_ApplyVolume(set);
    }
}

static u32 InteractiveSoundSwitchSystem_GetBGMID(void) {
    return GFL_SoundBGMGetID();
}

static BOOL InteractiveSoundSwitchSystem_IsEnabled(InteractiveSoundSwitchSystem *switchSystem) {
    return switchSystem->isEnabled;
}

static void InteractiveSoundSwitchSystem_ResetSwitchSetState(InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);

    if (set != NULL) {
        InteractiveSoundSwitchSet_ResetState(set);
    }
}

static void InteractiveSoundSwitch_RequestSwitchMuteStateChangeCore(InteractiveSoundSwitchSystem *switchSystem,
                                                                    InteractiveSoundSwitchIndex switchIndex,
                                                                    BOOL unmute, u32 bgm) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
        if (InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(&switchSystem->muteStateChangeRequests[i]) ==
            FALSE) {
            InteractiveSoundSwitchMuteStateChangeRequest_Set(&switchSystem->muteStateChangeRequests[i], switchIndex,
                                                             unmute, bgm);
            return;
        }
    }
}

static void InteractiveSoundSwitchMuteStateChangeRequest_Set(InteractiveSoundSwitchMuteStateChangeRequest *request,
                                                             InteractiveSoundSwitchIndex switchIndex, BOOL unmute,
                                                             u32 bgm) {
    InteractiveSoundSwitchMuteStateChangeRequest_Reset(request);
    request->switchIndex = switchIndex;
    request->isUnmute = unmute;
    request->bgmId = bgm;
    request->enabled = TRUE;
}

static void InteractiveSoundSwitchMuteStateChangeRequest_Reset(InteractiveSoundSwitchMuteStateChangeRequest *request) {
    MI_CpuFill8(request, 0, sizeof(InteractiveSoundSwitchMuteStateChangeRequest));
}

static void
InteractiveSoundSwitchSystem_ProcessMuteStateChangeRequest(InteractiveSoundSwitchMuteStateChangeRequest *request,
                                                           InteractiveSoundSwitchSystem *switchSystem) {
    InteractiveSoundSwitchSet *set;

    if (request->enabled == FALSE || InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem) == NULL ||
        request->bgmId != InteractiveSoundSwitchSystem_GetBGMID()) {
        return;
    }
    set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem);
    if (request->isUnmute) {
        if (set != NULL) {
            InteractiveSoundSwitchSet_UnmuteSwitch(set, request->switchIndex);
        }
    } else {
        if (set != NULL) {
            InteractiveSoundSwitchSet_MuteSwitch(set, request->switchIndex);
        }
    }
    InteractiveSoundSwitchMuteStateChangeRequest_Reset(request);
}

static BOOL
InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(InteractiveSoundSwitchMuteStateChangeRequest *request) {
    return request->enabled;
}

static void InteractiveSoundSwitchSystem_RequestMasterVolumeChangeCore(InteractiveSoundSwitchSystem *switchSystem,
                                                                       int volume, u16 frames, u32 bgm) {
    InteractiveSoundSwitchMasterVolumeChangeRequest *request = &switchSystem->volumeChangeRequest;

    if (InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(request) == FALSE) {
        InteractiveSoundSwitchMasterVolumeChangeRequest_Set(request, volume, frames, bgm);
    }
}

static void
InteractiveSoundSwitchMasterVolumeChangeRequest_Set(InteractiveSoundSwitchMasterVolumeChangeRequest *request,
                                                    int volume, u16 frames, u32 bgm) {
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(request);
    request->targetVolume = volume;
    request->interval = frames;
    request->bgmId = bgm;
    request->enabled = TRUE;
}

static void
InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(InteractiveSoundSwitchMasterVolumeChangeRequest *request) {
    MI_CpuFill8(request, 0, sizeof(InteractiveSoundSwitchMasterVolumeChangeRequest));
}

static void
InteractiveSoundSwitchSystem_ProcessMasterVolumeChangeRequest(InteractiveSoundSwitchMasterVolumeChangeRequest *request,
                                                              InteractiveSoundSwitchSystem *switchSystem) {
    if (request->enabled == FALSE || InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem) == NULL ||
        request->bgmId != InteractiveSoundSwitchSystem_GetBGMID()) {
        return;
    }
    InteractiveSoundSwitchSet_SetMasterVolumeFade(InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSystem),
                                                  request->targetVolume, request->interval);
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(request);
}

static BOOL
InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(InteractiveSoundSwitchMasterVolumeChangeRequest *request) {
    return request->enabled;
}
