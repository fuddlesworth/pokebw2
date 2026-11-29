#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_CITY_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_CITY_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The interactive sound system's cities (iss_city_sys.c): while the player is in a zone that has a city sound unit,
// sets the volume of the BGM's city tracks from how far the player is from the unit's center, and fades them in and
// out on zone changes. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// InteractiveSoundCitySystem_Free, InteractiveSoundCitySystem_Init, InteractiveSoundCitySystem_UnloadUnits and
// InteractiveSoundCitySystem_UnloadUnitsCore

ISSCitySys *InteractiveSoundCitySystem_Create(PlayerState *player, HeapID heapId);
void InteractiveSoundCitySystem_Free(ISSCitySys *sys);
void InteractiveSoundCitySystem_Update(ISSCitySys *sys);
void InteractiveSoundCitySystem_Enable(ISSCitySys *sys);
void InteractiveSoundCitySystem_Disable(ISSCitySys *sys);
void InteractiveSoundCitySystem_ChangeZone(ISSCitySys *sys, u16 zoneId);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_CITY_SYSTEM_H
