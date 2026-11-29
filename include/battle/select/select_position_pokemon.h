#ifndef POKEBW2_BATTLE_SELECT_SELECT_POSITION_POKEMON_H
#define POKEBW2_BATTLE_SELECT_SELECT_POSITION_POKEMON_H

// Overlay 169's btl_pospoke.c, named descriptively after the table it keeps: which mon stands at each battle
// position, and where each mon stands. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where
// it has them

#include "types.h"
#include "struct_decls.h"

#define BATTLE_POSITION_POKEMON_NUMBER_POSITION 6
#define BATTLE_POSITION_NONE 6
#define BATTLE_POSITION_POKEMON_NO_MON 0x1f

// A battle position: whether it exists in this battle style, the client it belongs to, and the mon on it
typedef struct BattlePositionPokemonEntry {
    u8 exists;
    u8 clientId;
    u8 monId; // BATTLE_POSITION_POKEMON_NO_MON when empty
} BattlePositionPokemonEntry;

typedef struct BattlePositionPokemon {
    BattlePositionPokemonEntry entries[BATTLE_POSITION_POKEMON_NUMBER_POSITION];
    u8 positionOfMon[BATTLE_POSITION_POKEMON_NUMBER_POSITION]; // the position of a mon ID, BATTLE_POSITION_NONE if it
                                                               // has none
} BattlePositionPokemon;

// Sets up the positions of a battle style and the mons that start on them (battleStyle is not used)
void BattlePositionPokemon_Init(BattlePositionPokemon *positionPokemon, BattleMainModule *mainModule,
                                BattlePokemonCon *pokemonCon, u32 battleStyle);
// Forgets the mon with an ID, leaving its position empty
void BattlePositionPokemon_RemoveMon(BattlePositionPokemon *positionPokemon, u8 monId);
// Puts a mon on a position, and has it and the opponents on the field record each other (for EXP)
void BattlePositionPokemon_SetMon(BattlePositionPokemon *positionPokemon, u8 pos, u8 monId,
                                  BattlePokemonCon *pokemonCon);
// Rotates the mons of a client in a rotation battle: the party slot that comes in swaps with the active one
void BattlePositionPokemon_Rotate(BattlePositionPokemon *positionPokemon, u8 slot, u8 clientId, BattleMon *mon,
                                  BattlePokemonCon *pokemonCon);
// Swaps the mons of two positions
void BattlePositionPokemon_Swap(BattlePositionPokemon *positionPokemon, u8 firstPosition, u8 secondPosition);
// Collects the empty positions of a client into positions and returns how many there are
u8 BattlePositionPokemon_GetEmptyPositions(BattlePositionPokemon *positionPokemon, u8 clientId, u8 *positions);
BOOL DoesBattleMonExist(BattlePositionPokemon *positionPokemon, u8 monId);
// Whether a mon has a position that the battle's main module accepts (name guessed)
BOOL BattlePositionPokemon_IsMonAtActivePosition(BattlePositionPokemon *positionPokemon, BattleMainModule *mainModule,
                                                 u8 monId);
// The position of a mon, or BATTLE_POSITION_NONE
u8 GetBattlePosition(BattlePositionPokemon *positionPokemon, u8 monId);
// The position that a mon ID is recorded to be at, even if it has left the position since
u8 BattlePositionPokemon_GetPositionOfMon(BattlePositionPokemon *positionPokemon, u8 monId);
// The mon on a position, or BATTLE_POSITION_POKEMON_NO_MON
u8 GetExistPokemonID(BattlePositionPokemon *positionPokemon, u8 pos);

#endif // POKEBW2_BATTLE_SELECT_SELECT_POSITION_POKEMON_H
