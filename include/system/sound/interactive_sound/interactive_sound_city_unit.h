#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_CITY_UNIT_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_CITY_UNIT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// A city sound unit of the interactive sound system (iss_city_unit.c): a zone's center and, along each axis, the
// volume of the city tracks at six distances from it. Names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0), except InteractiveSoundCityUnit_Free

// Loads unit `index` of ARCID_ISS_CITY
ISSCityUnit *InteractiveSoundCityUnit_Create(HeapID heapId, u32 index);
void InteractiveSoundCityUnit_Free(ISSCityUnit *unit);
u16 InteractiveSoundCityUnit_GetZoneID(const ISSCityUnit *unit);
// The city tracks' volume, 0 to 127, at a position
u8 InteractiveSoundCityUnit_CalculationEmitterVolume(const ISSCityUnit *unit, const VecFx32 *pos);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_CITY_UNIT_H
