#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// One switch of a BGM's switch set: a group of tracks that fades in and out. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

InteractiveSoundSwitch *InteractiveSoundSwitch_Create(HeapID heapId);
void InteractiveSoundSwitch_Free(InteractiveSoundSwitch *sw);
// Sets the length of the switch's fades, in frames, and its tracks
void InteractiveSoundSwitch_Set(InteractiveSoundSwitch *sw, u16 fadeFrames, u16 trackMask);
BOOL InteractiveSoundSwitch_IsOn(InteractiveSoundSwitch *sw);
void InteractiveSoundSwitch_RequestFadeIn(InteractiveSoundSwitch *sw);
void InteractiveSoundSwitch_RequestFadeOut(InteractiveSoundSwitch *sw);
void InteractiveSoundSwitch_Unmute(InteractiveSoundSwitch *sw);
void InteractiveSoundSwitch_Mute(InteractiveSoundSwitch *sw);
void InteractiveSoundSwitch_Update(InteractiveSoundSwitch *sw);
// Sets the volume of the switch's tracks, scaled by the switch set's master volume
void InteractiveSoundSwitch_CommitVolume(InteractiveSoundSwitch *sw, int masterVolume);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SWITCH_H
