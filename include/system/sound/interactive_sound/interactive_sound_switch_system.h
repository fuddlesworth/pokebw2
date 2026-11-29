#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/sound/interactive_sound/interactive_sound_switch_set.h"

// The interactive sound system's BGM switches: the switch set of the BGM that is playing, whose switches fade the
// BGM's tracks in and out, and requests that wait for a BGM to play. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except InteractiveSoundSwitchSystem_ResetSwitches,
// InteractiveSoundSwitchSystem_ResetMuteStateChangeRequests and
// InteractiveSoundSwitchSystem_ResetMasterVolumeChangeRequest

InteractiveSoundSwitchSystem *InteractiveSoundSwitchSystem_Create(HeapID heapId);
void InteractiveSoundSwitchSystem_Free(InteractiveSoundSwitchSystem *switchSystem);
void InteractiveSoundSwitchSystem_Update(InteractiveSoundSwitchSystem *switchSystem);
void InteractiveSoundSwitchSystem_Enable(InteractiveSoundSwitchSystem *switchSystem);
void InteractiveSoundSwitchSystem_Disable(InteractiveSoundSwitchSystem *switchSystem);
// Disables the system when the BGM's switch set does not play in the zone
void InteractiveSoundSwitchSystem_ChangeZone(InteractiveSoundSwitchSystem *switchSystem, u16 zoneId);
void InteractiveSoundSwitchSystem_SequenceMasterVolumeFade(InteractiveSoundSwitchSystem *switchSystem, int volume,
                                                           u16 frames);
void InteractiveSoundSwitchSystem_RequestSwitchFadeIn(InteractiveSoundSwitchSystem *switchSystem,
                                                      InteractiveSoundSwitchIndex switchIndex);
void InteractiveSoundSwitchSystem_RequestSwitchFadeOut(InteractiveSoundSwitchSystem *switchSystem,
                                                       InteractiveSoundSwitchIndex switchIndex);
BOOL InteractiveSoundSwitchSystem_IsSwitchOn(InteractiveSoundSwitchSystem *switchSystem,
                                             InteractiveSoundSwitchIndex switchIndex);
void InteractiveSoundSwitchSystem_ResetSwitches(InteractiveSoundSwitchSystem *switchSystem);
// Mutes or unmutes a switch's tracks when the BGM is playing, or else when it next plays
void InteractiveSoundSwitch_RequestSwitchMuteStateChange(InteractiveSoundSwitchSystem *switchSystem,
                                                         InteractiveSoundSwitchIndex switchIndex, BOOL unmute, u32 bgm);
void InteractiveSoundSwitchSystem_ResetMuteStateChangeRequests(InteractiveSoundSwitchSystem *switchSystem);
// Fades the master volume when the BGM is playing, or else when it next plays
void InteractiveSoundSwitchSystem_RequestMasterVolumeChange(InteractiveSoundSwitchSystem *switchSystem, int volume,
                                                            u16 frames, u32 bgm);
void InteractiveSoundSwitchSystem_ResetMasterVolumeChangeRequest(InteractiveSoundSwitchSystem *switchSystem);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SYSTEM_H
