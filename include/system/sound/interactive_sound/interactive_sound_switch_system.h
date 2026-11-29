#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/sound/interactive_sound/interactive_sound_switch_set.h"

// The interactive sound system's BGM switches: the switch set of the BGM that is playing, whose switches fade the
// BGM's tracks in and out, and requests that wait for a BGM to play. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except ISSSwitchSys_ResetSwitches,
// ISSSwitchSys_ResetMuteStateChangeRequests and ISSSwitchSys_ResetMasterVolumeChangeRequest

ISSSwitchSys *InteractiveSoundSwitchSystem_Create(HeapID heapId);
void InteractiveSoundSwitchSystem_Free(ISSSwitchSys *switchSys);
void InteractiveSoundSwitchSystem_Update(ISSSwitchSys *switchSys);
void InteractiveSoundSwitchSystem_Enable(ISSSwitchSys *switchSys);
void InteractiveSoundSwitchSystem_Disable(ISSSwitchSys *switchSys);
// Disables the system when the BGM's switch set does not play in the zone
void InteractiveSoundSwitchSystem_ChangeZone(ISSSwitchSys *switchSys, u16 zoneId);
void ISSSwitchSys_SeqMasterVolumeFade(ISSSwitchSys *switchSys, int volume, u16 frames);
void ISSSwitchSys_ReqSwitchFadeIn(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex);
void ISSSwitchSys_ReqSwitchFadeOut(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex);
BOOL ISSSwitchSys_IsSwitchOn(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex);
void ISSSwitchSys_ResetSwitches(ISSSwitchSys *switchSys);
// Mutes or unmutes a switch's tracks when the BGM is playing, or else when it next plays
void ISSSwitch_ReqSwitchMuteStateChange(ISSSwitchSys *switchSys, InteractiveSoundSwitchIndex switchIndex, BOOL unmute,
                                        u32 bgm);
void ISSSwitchSys_ResetMuteStateChangeRequests(ISSSwitchSys *switchSys);
// Fades the master volume when the BGM is playing, or else when it next plays
void ISSSwitchSys_ReqMasterVolumeChange(ISSSwitchSys *switchSys, int volume, u16 frames, u32 bgm);
void ISSSwitchSys_ResetMasterVolumeChangeRequest(ISSSwitchSys *switchSys);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_SYSTEM_H
