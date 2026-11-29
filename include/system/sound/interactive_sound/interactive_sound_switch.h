#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// One switch of a BGM's switch set: a group of tracks that fades in and out. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

ISSSwitch *InteractiveSoundSwitch_Create(HeapID heapId);
void InteractiveSoundSwitch_Free(ISSSwitch *sw);
// Sets the length of the switch's fades, in frames, and its tracks
void InteractiveSoundSwitch_Set(ISSSwitch *sw, u16 fadeFrames, u16 trackMask);
BOOL InteractiveSoundSwitch_IsOn(ISSSwitch *sw);
void InteractiveSoundSwitch_RequestFadeIn(ISSSwitch *sw);
void InteractiveSoundSwitch_RequestFadeOut(ISSSwitch *sw);
void InteractiveSoundSwitch_Unmute(ISSSwitch *sw);
void InteractiveSoundSwitch_Mute(ISSSwitch *sw);
void InteractiveSoundSwitch_Update(ISSSwitch *sw);
// Sets the volume of the switch's tracks, scaled by the switch set's master volume
void InteractiveSoundSwitch_CommitVolume(ISSSwitch *sw, int masterVolume);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_H
