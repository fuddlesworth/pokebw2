#ifndef POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EVENT_WILD_BATTLE_H
#define POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EVENT_WILD_BATTLE_H

#include "types.h"
#include "struct_decls.h"

// How a random encounter starts: by the player's steps, from an effect encounter's shaking grass or rippling water,
// or by Sweet Scent. The last two skip the encounter rate
// 3 is unused
enum {
    ENCOUNTER_MODE_NORMAL,
    ENCOUNTER_MODE_EFFECT,
    ENCOUNTER_MODE_SWEET_SCENT,
    // The fishing event's mode for a bite off a calm spot, which takes the water's effect and BGM; a bite off a
    // rippling spot is ENCOUNTER_MODE_EFFECT
    ENCOUNTER_MODE_FISHING = 4,
};

GameEvent *EventWildBattleCall_CreateRandom(EncounterSystem *encounterSystem, u32 mode);

#endif // POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EVENT_WILD_BATTLE_H
