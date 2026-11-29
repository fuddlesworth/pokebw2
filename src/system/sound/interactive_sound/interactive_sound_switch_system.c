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
// ISSSwitchSys_ResetSwitches, ISSSwitchSys_ResetMuteStateChangeRequests and
// ISSSwitchSys_ResetMasterVolumeChangeRequest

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

struct ISSSwitchSys {
    BOOL isEnabled;
    u8 setCount;
    ISSSwitchSet **switchSets;
    // The switch set of the BGM that is playing
    ISSSwitchSet *nowSwitchSet;
    InteractiveSoundSwitchMuteStateChangeRequest muteStateChangeRequests[INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX];
    InteractiveSoundSwitchMasterVolumeChangeRequest volumeChangeRequest;
};

static void InteractiveSoundSwitchSystem_Reset(ISSSwitchSys *switchSys);
static ISSSwitchSys *InteractiveSoundSwitchSystem_Alloc(HeapID heapId);
static void InteractiveSoundSwitchSystem_FreeCore(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitchSystem_LoadArcData(ISSSwitchSys *switchSys, HeapID heapId);
static void InteractiveSoundSwitchSystem_FreeSwitchSets(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitchSystem_UpdateSwitchSet(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitchSystem_EnableCore(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitchSystem_DisableCore(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitchSystem_ChangeZoneCore(ISSSwitchSys *switchSys, u16 zoneId);
static u8 InteractiveSoundSwitchSystem_GetSwitchSetCount(ISSSwitchSys *switchSys);
static ISSSwitchSet *InteractiveSoundSwitchSystem_GetSwitchSet(ISSSwitchSys *switchSys, u8 index);
static ISSSwitchSet *InteractiveSoundSwitchSystem_GetNowSwitchSet(ISSSwitchSys *switchSys);
static BOOL InteractiveSoundSwitchSystem_IsZoneIDNoNeedSetup(ISSSwitchSys *switchSys, u16 zoneId);
static ISSSwitchSet *InteractiveSoundSwitchSystem_GetSwitchSetForBGM(ISSSwitchSys *switchSys, u32 bgm);
static BOOL InteractiveSoundSwitchSystem_ChangeSwitchSetForBGM(ISSSwitchSys *switchSys, u32 bgm);
static void InteractiveSoundSwitchSystem_CommitVolume(ISSSwitchSys *switchSys);
static u32 InteractiveSoundSwitchSystem_GetBGMID(void);
static BOOL InteractiveSoundSwitchSystem_IsEnabled(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitchSystem_ResetSwitchSetState(ISSSwitchSys *switchSys);
static void InteractiveSoundSwitch_RequestSwitchMuteStateChangeCore(ISSSwitchSys *switchSys,
                                                                    InteractiveSoundSwitchIndex switchIndex,
                                                                    BOOL unmute, u32 bgm);
static void InteractiveSoundSwitchMuteStateChangeRequest_Set(InteractiveSoundSwitchMuteStateChangeRequest *request,
                                                             InteractiveSoundSwitchIndex switchIndex, BOOL unmute,
                                                             u32 bgm);
static void InteractiveSoundSwitchMuteStateChangeRequest_Reset(InteractiveSoundSwitchMuteStateChangeRequest *request);
static void
InteractiveSoundSwitchSystem_ProcessMuteStateChangeRequest(InteractiveSoundSwitchMuteStateChangeRequest *request,
                                                           ISSSwitchSys *switchSys);
static BOOL
InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(InteractiveSoundSwitchMuteStateChangeRequest *request);
static void InteractiveSoundSwitchSystem_RequestMasterVolumeChangeCore(ISSSwitchSys *switchSys, int volume, u16 frames,
                                                                       u32 bgm);
static void
InteractiveSoundSwitchMasterVolumeChangeRequest_Set(InteractiveSoundSwitchMasterVolumeChangeRequest *request,
                                                    int volume, u16 frames, u32 bgm);
static void
InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(InteractiveSoundSwitchMasterVolumeChangeRequest *request);
static void
InteractiveSoundSwitchSystem_ProcessMasterVolumeChangeRequest(InteractiveSoundSwitchMasterVolumeChangeRequest *request,
                                                              ISSSwitchSys *switchSys);
static BOOL
InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(InteractiveSoundSwitchMasterVolumeChangeRequest *request);

ISSSwitchSys *InteractiveSoundSwitchSystem_Create(HeapID heapId) {
    ISSSwitchSys *switchSys = InteractiveSoundSwitchSystem_Alloc(heapId);

    InteractiveSoundSwitchSystem_Reset(switchSys);
    InteractiveSoundSwitchSystem_LoadArcData(switchSys, heapId);
    return switchSys;
}

void InteractiveSoundSwitchSystem_Free(ISSSwitchSys *switchSys) {
    InteractiveSoundSwitchSystem_FreeSwitchSets(switchSys);
    InteractiveSoundSwitchSystem_FreeCore(switchSys);
}

void InteractiveSoundSwitchSystem_Update(ISSSwitchSys *switchSys) {
    InteractiveSoundSwitchMasterVolumeChangeRequest *volumeRequest;
    int i;

    if (InteractiveSoundSwitchSystem_IsEnabled(switchSys)) {
        for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
            if (InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(&switchSys->muteStateChangeRequests[i])) {
                InteractiveSoundSwitchSystem_ProcessMuteStateChangeRequest(&switchSys->muteStateChangeRequests[i],
                                                                           switchSys);
            }
        }
        volumeRequest = &switchSys->volumeChangeRequest;
        if (InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(volumeRequest)) {
            InteractiveSoundSwitchSystem_ProcessMasterVolumeChangeRequest(volumeRequest, switchSys);
        }
        InteractiveSoundSwitchSystem_UpdateSwitchSet(switchSys);
        InteractiveSoundSwitchSystem_CommitVolume(switchSys);
    }
}

void InteractiveSoundSwitchSystem_Enable(ISSSwitchSys *switchSys) {
    InteractiveSoundSwitchSystem_EnableCore(switchSys);
}

void InteractiveSoundSwitchSystem_Disable(ISSSwitchSys *switchSys) {
    InteractiveSoundSwitchSystem_DisableCore(switchSys);
}

void InteractiveSoundSwitchSystem_ChangeZone(ISSSwitchSys *switchSys, u16 zoneId) {
    InteractiveSoundSwitchSystem_ChangeZoneCore(switchSys, zoneId);
}

void ISSSwitchSys_SeqMasterVolumeFade(ISSSwitchSys *switchSys, int volume, u16 frames) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        InteractiveSoundSwitchSet_SetMasterVolumeFade(set, volume, frames);
    }
}

void ISSSwitchSys_ReqSwitchFadeIn(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        InteractiveSoundSwitchSet_RequestSwitchFadeIn(set, switchIndex);
    }
}

void ISSSwitchSys_ReqSwitchFadeOut(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        InteractiveSoundSwitchSet_RequestSwitchFadeOut(set, switchIndex);
    }
}

BOOL ISSSwitchSys_IsSwitchOn(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        return InteractiveSoundSwitchSet_IsSwitchOn(set, switchIndex);
    }
    return FALSE;
}

void ISSSwitchSys_ResetSwitches(ISSSwitchSys *switchSys) {
    InteractiveSoundSwitchSystem_ResetSwitchSetState(switchSys);
}

void ISSSwitch_ReqSwitchMuteStateChange(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex, BOOL unmute,
                                        u32 bgm) {
    InteractiveSoundSwitch_RequestSwitchMuteStateChangeCore(switchSys, switchIndex, unmute, bgm);
}

void ISSSwitchSys_ResetMuteStateChangeRequests(ISSSwitchSys *switchSys) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
        InteractiveSoundSwitchMuteStateChangeRequest_Reset(&switchSys->muteStateChangeRequests[i]);
    }
}

void ISSSwitchSys_ReqMasterVolumeChange(ISSSwitchSys *switchSys, int volume, u16 frames, u32 bgm) {
    InteractiveSoundSwitchSystem_RequestMasterVolumeChangeCore(switchSys, volume, frames, bgm);
}

void ISSSwitchSys_ResetMasterVolumeChangeRequest(ISSSwitchSys *switchSys) {
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(&switchSys->volumeChangeRequest);
}

static void InteractiveSoundSwitchSystem_Reset(ISSSwitchSys *switchSys) {
    int i;

    switchSys->isEnabled = FALSE;
    switchSys->setCount = 0;
    switchSys->switchSets = NULL;
    switchSys->nowSwitchSet = NULL;
    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
        InteractiveSoundSwitchMuteStateChangeRequest_Reset(&switchSys->muteStateChangeRequests[i]);
    }
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(&switchSys->volumeChangeRequest);
}

static ISSSwitchSys *InteractiveSoundSwitchSystem_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(ISSSwitchSys), FALSE, "iss_switch_sys.c", 409);
}

static void InteractiveSoundSwitchSystem_FreeCore(ISSSwitchSys *switchSys) {
    GFL_HeapFree(switchSys);
}

static void InteractiveSoundSwitchSystem_LoadArcData(ISSSwitchSys *switchSys, HeapID heapId) {
    int count = GFL_ArcSysGetDataMax(ARCID_ISS_SWITCH);
    int i;

    switchSys->setCount = count;
    switchSys->switchSets = GFL_HeapAllocate(heapId, count * sizeof(ISSSwitchSet *), FALSE, "iss_switch_sys.c", 457);
    for (i = 0; i < count; i++) {
        ISSSwitchSet *set = InteractiveSoundSwitchSet_Create(heapId);

        InteractiveSoundSwitchSet_LoadArcData(set, i, heapId);
        switchSys->switchSets[i] = set;
    }
}

static void InteractiveSoundSwitchSystem_FreeSwitchSets(ISSSwitchSys *switchSys) {
    int count = switchSys->setCount;
    int i;

    for (i = 0; i < count; i++) {
        InteractiveSoundSwitchSet_Free(switchSys->switchSets[i]);
    }
    GFL_HeapFree(switchSys->switchSets);
    switchSys->setCount = 0;
    switchSys->switchSets = NULL;
    switchSys->nowSwitchSet = NULL;
}

static void InteractiveSoundSwitchSystem_UpdateSwitchSet(ISSSwitchSys *switchSys) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        InteractiveSoundSwitchSet_Update(set);
    }
}

static void InteractiveSoundSwitchSystem_EnableCore(ISSSwitchSys *switchSys) {
    if (InteractiveSoundSwitchSystem_IsEnabled(switchSys) == TRUE) {
        return;
    }
    switchSys->isEnabled = TRUE;
    if (InteractiveSoundSwitchSystem_ChangeSwitchSetForBGM(switchSys, InteractiveSoundSwitchSystem_GetBGMID()) ==
        TRUE) {
        InteractiveSoundSwitchSystem_ResetSwitchSetState(switchSys);
        InteractiveSoundSwitchSystem_CommitVolume(switchSys);
    }
}

static void InteractiveSoundSwitchSystem_DisableCore(ISSSwitchSys *switchSys) {
    if (InteractiveSoundSwitchSystem_IsEnabled(switchSys)) {
        switchSys->isEnabled = FALSE;
    }
}

static void InteractiveSoundSwitchSystem_ChangeZoneCore(ISSSwitchSys *switchSys, u16 zoneId) {
    if (InteractiveSoundSwitchSystem_IsEnabled(switchSys) &&
        InteractiveSoundSwitchSystem_IsZoneIDNoNeedSetup(switchSys, zoneId) == FALSE) {
        InteractiveSoundSwitchSystem_ResetSwitchSetState(switchSys);
        InteractiveSoundSwitchSystem_DisableCore(switchSys);
    }
}

static u8 InteractiveSoundSwitchSystem_GetSwitchSetCount(ISSSwitchSys *switchSys) {
    return switchSys->setCount;
}

static ISSSwitchSet *InteractiveSoundSwitchSystem_GetSwitchSet(ISSSwitchSys *switchSys, u8 index) {
    return switchSys->switchSets[index];
}

static ISSSwitchSet *InteractiveSoundSwitchSystem_GetNowSwitchSet(ISSSwitchSys *switchSys) {
    return switchSys->nowSwitchSet;
}

// Whether the BGM's switch set also plays in the zone
static BOOL InteractiveSoundSwitchSystem_IsZoneIDNoNeedSetup(ISSSwitchSys *switchSys, u16 zoneId) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set == NULL) {
        return FALSE;
    }
    return InteractiveSoundSwitchSet_CheckHasZone(set, zoneId);
}

static ISSSwitchSet *InteractiveSoundSwitchSystem_GetSwitchSetForBGM(ISSSwitchSys *switchSys, u32 bgm) {
    int count = InteractiveSoundSwitchSystem_GetSwitchSetCount(switchSys);
    int i;

    for (i = 0; i < count; i++) {
        ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetSwitchSet(switchSys, i);

        if (bgm == InteractiveSoundSwitchSet_GetBGMId(set)) {
            return set;
        }
    }
    return NULL;
}

// Returns whether the switch set changed
static BOOL InteractiveSoundSwitchSystem_ChangeSwitchSetForBGM(ISSSwitchSys *switchSys, u32 bgm) {
    ISSSwitchSet *nowSet = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetSwitchSetForBGM(switchSys, bgm);

    if (nowSet == set) {
        return FALSE;
    }
    switchSys->nowSwitchSet = set;
    return TRUE;
}

static void InteractiveSoundSwitchSystem_CommitVolume(ISSSwitchSys *switchSys) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        InteractiveSoundSwitchSet_ApplyVolume(set);
    }
}

static u32 InteractiveSoundSwitchSystem_GetBGMID(void) {
    return GFL_SndBGMGetID();
}

static BOOL InteractiveSoundSwitchSystem_IsEnabled(ISSSwitchSys *switchSys) {
    return switchSys->isEnabled;
}

static void InteractiveSoundSwitchSystem_ResetSwitchSetState(ISSSwitchSys *switchSys) {
    ISSSwitchSet *set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);

    if (set != NULL) {
        InteractiveSoundSwitchSet_ResetState(set);
    }
}

static void InteractiveSoundSwitch_RequestSwitchMuteStateChangeCore(ISSSwitchSys *switchSys,
                                                                    InteractiveSoundSwitchIndex switchIndex,
                                                                    BOOL unmute, u32 bgm) {
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SWITCH_MUTE_REQUEST_MAX; i++) {
        if (InteractiveSoundSwitchMuteStateChangeRequest_IsEnabled(&switchSys->muteStateChangeRequests[i]) == FALSE) {
            InteractiveSoundSwitchMuteStateChangeRequest_Set(&switchSys->muteStateChangeRequests[i], switchIndex,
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
                                                           ISSSwitchSys *switchSys) {
    ISSSwitchSet *set;

    if (request->enabled == FALSE || InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys) == NULL ||
        request->bgmId != InteractiveSoundSwitchSystem_GetBGMID()) {
        return;
    }
    set = InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys);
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

static void InteractiveSoundSwitchSystem_RequestMasterVolumeChangeCore(ISSSwitchSys *switchSys, int volume, u16 frames,
                                                                       u32 bgm) {
    InteractiveSoundSwitchMasterVolumeChangeRequest *request = &switchSys->volumeChangeRequest;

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
                                                              ISSSwitchSys *switchSys) {
    if (request->enabled == FALSE || InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys) == NULL ||
        request->bgmId != InteractiveSoundSwitchSystem_GetBGMID()) {
        return;
    }
    InteractiveSoundSwitchSet_SetMasterVolumeFade(InteractiveSoundSwitchSystem_GetNowSwitchSet(switchSys),
                                                  request->targetVolume, request->interval);
    InteractiveSoundSwitchMasterVolumeChangeRequest_Reset(request);
}

static BOOL
InteractiveSoundSwitchMasterVolumeChangeRequest_IsEnabled(InteractiveSoundSwitchMasterVolumeChangeRequest *request) {
    return request->enabled;
}
