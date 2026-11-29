#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The interactive sound system (ISS), which changes the field BGM's tracks as the player moves: it owns the road, city,
// dungeon, zone, switch and 3D sound subsystems and enables the one that the BGM uses. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except InteractiveSound_ChangeRoadSystemZone,
// InteractiveSoundSubsystemFuncs and the ISSSubsystem enum's values

// The subsystem a BGM uses, from the BGM info archive
enum {
    INTERACTIVE_SOUND_SUBSYSTEM_NONE,
    // 1 and 6 have no subsystem
    INTERACTIVE_SOUND_SUBSYSTEM_UNUSED_1,
    INTERACTIVE_SOUND_SUBSYSTEM_ROAD,
    INTERACTIVE_SOUND_SUBSYSTEM_CITY,
    INTERACTIVE_SOUND_SUBSYSTEM_3D_SOUND,
    INTERACTIVE_SOUND_SUBSYSTEM_DUNGEON,
    INTERACTIVE_SOUND_SUBSYSTEM_UNUSED_6,
    INTERACTIVE_SOUND_SUBSYSTEM_SWITCH,
    INTERACTIVE_SOUND_SUBSYSTEM_ZONE,
    INTERACTIVE_SOUND_SUBSYSTEM_COUNT,
};

ISS *InteractiveSound_Create(GameData *gameData, HeapID heapId);
void InteractiveSound_Free(ISS *iss);
void InteractiveSound_Update(ISS *iss);
void ISS_ChangeZone(ISS *iss, u16 zoneId);
ISSSwitchSys *ISS_GetSwitchSys(ISS *iss);
ISS3DSoundSys *ISS_Get3DSoundSys(ISS *iss);
ISSDungeonSys *ISS_GetDungeonSys(ISS *iss);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SYSTEM_H
