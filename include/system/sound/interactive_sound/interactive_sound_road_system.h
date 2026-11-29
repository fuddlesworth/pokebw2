#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_ROAD_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_ROAD_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The interactive sound system's routes (iss_road_sys.c): raises the volume of the BGM's extra tracks while the player
// moves and lowers it while they stand still. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0),
// except InteractiveSoundRoadSystem_Free, InteractiveSoundRoadSystem_Disable and InteractiveSoundRoadSystem_DisableCore

InteractiveSoundRoadSystem *InteractiveSoundRoadSystem_Create(PlayerState *player, HeapID heapId);
void InteractiveSoundRoadSystem_Free(InteractiveSoundRoadSystem *sys);
void InteractiveSoundRoadSystem_Update(InteractiveSoundRoadSystem *sys);
void InteractiveSoundRoadSystem_Enable(InteractiveSoundRoadSystem *sys);
void InteractiveSoundRoadSystem_Disable(InteractiveSoundRoadSystem *sys);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_ROAD_SYSTEM_H
