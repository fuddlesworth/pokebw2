#ifndef POKEBW2_BATTLE_SELECT_SELECT_POKEMON_SELECT_H
#define POKEBW2_BATTLE_SELECT_SELECT_POKEMON_SELECT_H

// Overlay 169's btl_poke_select.c (named descriptively, as the original file isn't known: the code is a small
// accessor set for the two structs the battle client hands the party list screen, so it could also be the head of
// the next file): the party list command's parameters and the list of party Pokemon the player chose to send out.
// Names are not swan's, which has none for these

#include "types.h"
#include "struct_decls.h"

#define POKEMON_LIST_MAX_SLOTS 6
#define POKEMON_SELECT_MAX 3

// What the party list screen shows: the party, how many Pokemon it lists, a state for each of them and the mode
struct BattleViewPokemonListCommand {
    BattleParty *party;
    u8 count;
    u8 slotState[POKEMON_LIST_MAX_SLOTS];
    u8 mode;
};

// The Pokemon chosen on the party list, in order, each with the battle position it replaces
struct BattleViewPokemonSelectParam {
    u8 partyIndex[POKEMON_SELECT_MAX];
    u8 position[POKEMON_SELECT_MAX];
    u8 count;
    u8 max;
    u8 selecting;
};

void PokemonListCommand_Init(BattleViewPokemonListCommand *cmd, BattleParty *party, u8 count, u8 mode);
void PokemonListCommand_SetCoverSlots(BattleViewPokemonListCommand *cmd, u8 numberCoverPosition);
void PokemonSelect_Init(BattleViewPokemonSelectParam *select, const BattleViewPokemonListCommand *cmd);
void PokemonSelect_Push(BattleViewPokemonSelectParam *select, u8 index, u8 slot);
void PokemonSelect_Pop(BattleViewPokemonSelectParam *select);
BOOL PokemonSelect_IsSelecting(BattleViewPokemonSelectParam *select);
u32 PokemonSelect_GetCount(BattleViewPokemonSelectParam *select);
u8 PokemonSelect_GetLast(BattleViewPokemonSelectParam *select);
u8 PokemonSelect_Get(BattleViewPokemonSelectParam *select, u8 index);

#endif // POKEBW2_BATTLE_SELECT_SELECT_POKEMON_SELECT_H
