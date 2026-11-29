#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_DUNGEON_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_DUNGEON_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The interactive sound system's dungeons: in a zone that the dungeon archive lists, sets the BGM's tempo and the
// pitch of its tracks for the season. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

InteractiveSoundDungeonSystem *InteractiveSoundDungeonSystem_Create(GameData *gameData, PlayerState *playerState,
                                                                    HeapID heapId);
void InteractiveSoundDungeonSystem_Free(InteractiveSoundDungeonSystem *sys);
void InteractiveSoundDungeonSystem_Update(InteractiveSoundDungeonSystem *sys);
// The zone changes on the next update
void InteractiveSoundDungeonSystem_RequestChangeZone(InteractiveSoundDungeonSystem *sys, u16 zoneId);
void InteractiveSoundDungeonSystem_Enable(InteractiveSoundDungeonSystem *sys);
void InteractiveSoundDungeonSystem_Disable(InteractiveSoundDungeonSystem *sys);
BOOL InteractiveSoundDungeonSystem_IsEnabled(InteractiveSoundDungeonSystem *sys);
// Whether the dungeon archive lists the zone
BOOL InteractiveSoundDungeonSystem_IsZoneRegist(InteractiveSoundDungeonSystem *sys, u16 zoneId);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_DUNGEON_SYSTEM_H
