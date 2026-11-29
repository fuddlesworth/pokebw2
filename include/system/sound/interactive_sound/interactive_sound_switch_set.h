#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SET_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SET_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// A BGM's switch set: the switches of its tracks, the zones it plays in and its master volume. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except InteractiveSoundSwitchSet_ResetState and
// InteractiveSoundSwitchSet_ApplyVolume

// A switch of the zone's music. The Battle Subway only fades in switches below INTERACTIVE_SOUND_SWITCH_COUNT
typedef enum {
    INTERACTIVE_SOUND_SWITCH_COUNT = 9,
} InteractiveSoundSwitchIndex;

InteractiveSoundSwitchSet *InteractiveSoundSwitchSet_Create(HeapID heapId);
void InteractiveSoundSwitchSet_Free(InteractiveSoundSwitchSet *set);
// Loads the set's BGM, switches and zones from a file of ARCID_ISS_SWITCH
void InteractiveSoundSwitchSet_LoadArcData(InteractiveSoundSwitchSet *set, u32 dataId, HeapID heapId);
void InteractiveSoundSwitchSet_Update(InteractiveSoundSwitchSet *set);
void InteractiveSoundSwitchSet_RequestSwitchFadeIn(InteractiveSoundSwitchSet *set,
                                                   InteractiveSoundSwitchIndex switchIndex);
void InteractiveSoundSwitchSet_UnmuteSwitch(InteractiveSoundSwitchSet *set, InteractiveSoundSwitchIndex switchIndex);
void InteractiveSoundSwitchSet_RequestSwitchFadeOut(InteractiveSoundSwitchSet *set,
                                                    InteractiveSoundSwitchIndex switchIndex);
void InteractiveSoundSwitchSet_MuteSwitch(InteractiveSoundSwitchSet *set, InteractiveSoundSwitchIndex switchIndex);
// Ends any fade, turns on the first switch and mutes the others
void InteractiveSoundSwitchSet_ResetState(InteractiveSoundSwitchSet *set);
u32 InteractiveSoundSwitchSet_GetBGMId(InteractiveSoundSwitchSet *set);
BOOL InteractiveSoundSwitchSet_CheckHasZone(InteractiveSoundSwitchSet *set, u16 zoneId);
BOOL InteractiveSoundSwitchSet_IsSwitchOn(InteractiveSoundSwitchSet *set, InteractiveSoundSwitchIndex switchIndex);
// Sets the volume of each switch's tracks
void InteractiveSoundSwitchSet_ApplyVolume(InteractiveSoundSwitchSet *set);
// Fades the master volume to volume over a number of frames, or sets it at once if frames is 0
void InteractiveSoundSwitchSet_SetMasterVolumeFade(InteractiveSoundSwitchSet *set, int volume, u16 frames);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SET_H
