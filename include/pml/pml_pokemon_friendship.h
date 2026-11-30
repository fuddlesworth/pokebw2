#ifndef POKEBW2_PML_PML_POKEMON_FRIENDSHIP_H
#define POKEBW2_PML_PML_POKEMON_FRIENDSHIP_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The changes of a Pokémon's friendship (poke_friendship.c, a guessed name: the ROM has no string for it).
// FriendshipManagerCalculation, FriendshipManagerCalculationItem and FriendshipManagerCalculationParty are declared in
// pml/pml_pokemon_party.h. The names are swan's (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// The reasons of FriendshipManagerCalculation, rows of its table. Only those the code shows are named
enum {
    // A Pokemon gains a level in battle
    FRIENDSHIP_REASON_LEVEL_UP = 0,
    FRIENDSHIP_REASON_LEVEL_UP_PARTY = 2,
    FRIENDSHIP_REASON_WALK,
    // A Pokemon faints in a battle against a trainer or a wild Pokemon, and when the foe's highest level is 30 or
    // more above its own
    FRIENDSHIP_REASON_FAINT,
    FRIENDSHIP_REASON_FAINT_LEVEL_GAP,
    // A Pokemon takes part in a musical
    FRIENDSHIP_REASON_MUSICAL,
    // A Pokemon learns a move from the party list, except from a TM or by forgetting one at a level up
    FRIENDSHIP_REASON_LEARN_MOVE,
    FRIENDSHIP_REASON_COUNT = 8,
};

// The friendship of walking, which a Pokémon gets half the times
void happinessAdd(PartyPkm *pkm, u16 zoneId, HeapID heapId);

#endif // POKEBW2_PML_PML_POKEMON_FRIENDSHIP_H
