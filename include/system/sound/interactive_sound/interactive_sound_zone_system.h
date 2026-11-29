#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_ZONE_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_ZONE_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The interactive sound system's zone fades: on a zone change, fades in and out the BGM's tracks that each zone sets.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except InteractiveSoundZoneSystem_Free,
// InteractiveSoundZoneSystem_Disable and InteractiveSoundZoneSystem_DisableCore

InteractiveSoundZoneSystem *InteractiveSoundZoneSystem_Create(HeapID heapId);
void InteractiveSoundZoneSystem_Free(InteractiveSoundZoneSystem *sys);
void InteractiveSoundZoneSystem_Update(InteractiveSoundZoneSystem *sys);
void InteractiveSoundZoneSystem_ChangeZone(InteractiveSoundZoneSystem *sys, u16 zoneId);
void InteractiveSoundZoneSystem_Enable(InteractiveSoundZoneSystem *sys, u16 zoneId);
void InteractiveSoundZoneSystem_Disable(InteractiveSoundZoneSystem *sys);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_ZONE_SYSTEM_H
