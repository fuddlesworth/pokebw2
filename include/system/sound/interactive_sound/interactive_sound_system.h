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

INTERACTIVE_SOUND *InteractiveSound_Create(GameData *gameData, HeapID heapId);
void InteractiveSound_Free(INTERACTIVE_SOUND *interactiveSound);
void InteractiveSound_Update(INTERACTIVE_SOUND *interactiveSound);
void InteractiveSound_ChangeZone(INTERACTIVE_SOUND *interactiveSound, u16 zoneId);
InteractiveSoundSwitchSystem *InteractiveSound_GetSwitchSystem(INTERACTIVE_SOUND *interactiveSound);
InteractiveSound3DSoundSystem *InteractiveSound_Get3DSoundSystem(INTERACTIVE_SOUND *interactiveSound);
InteractiveSoundDungeonSystem *InteractiveSound_GetDungeonSystem(INTERACTIVE_SOUND *interactiveSound);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_SYSTEM_H
