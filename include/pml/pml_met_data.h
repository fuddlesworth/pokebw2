#ifndef POKEBW2_PML_PML_MET_DATA_H
#define POKEBW2_PML_PML_MET_DATA_H

#include "types.h"
#include "constants/met_locations.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Where, when and by whom a Pokémon was met, and the special event Pokémon. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except PokemonParty_IsSpecialTransfer,
// PokemonParty_SetSpecialTransferUsed, PML_PkmSetSpecialTransferUsed, MetLocation_GetNameFile and
// MetLocation_GetNameIndex, which are ours

// The message files of the place names, as MetLocation_GetNameFile returns them
#define PLACE_FILE_UNOVA 0x6d
#define PLACE_FILE_EVENT 0x6e
#define PLACE_FILE_EXTERNAL 0x6f
#define PLACE_FILE_SPECIAL 0x70

// The kind of met data PokemonParty_SetupMetData records. Kinds 3 and 4 change nothing
// 3 and 4 are unused
enum {
    // Caught or received, met at placeName with the player as its Trainer
    MET_DATA_CAUGHT,
    // An in-game trade
    MET_DATA_IN_GAME_TRADE,
    // Hatched, an egg of the player's keeping where it was received as its egg's place
    MET_DATA_HATCHED,
    // An egg received at placeName
    MET_DATA_EGG_RECEIVED = 5,
    // A link trade, at placeName
    MET_DATA_LINK_TRADE,
    // One of N's Pokémon
    MET_DATA_N_POKEMON,
};

// Records how and where a party Pokémon was met
void PokemonParty_SetupMetData(PartyPkm *pkm, u32 kind, PlayerInfo *playerInfo, u32 placeName, HeapID heapId);
void PML_UtilSetupMetData(BoxPkm *pkm, u32 kind, PlayerInfo *playerInfo, u32 placeName, HeapID heapId);
// Sets the date the Pokémon was met to today
void setMetCurrentDateTime(BoxPkm *pkm);
// Marks the Pokémon as met in a fateful encounter, at the location and on the date
void setFatefulEncounterPkmData(BoxPkm *pkm, u16 location, u32 year, u32 month, u32 day);
// Records a Pokémon as met through the Dream Radar
void setDreamRadarPokemonMetInfo(BoxPkm *pkm);
// The kind of special event Pokémon PokemonParty_IsSpecialTransfer checks: the Celebi and the beasts whose event hasn't
// run or has, Keldeo, Meloetta, Genesect, Shaymin, and Landorus from the Dream Radar
enum {
    SPECIAL_TRANSFER_CELEBI,
    SPECIAL_TRANSFER_CELEBI_USED,
    SPECIAL_TRANSFER_BEASTS,
    SPECIAL_TRANSFER_BEASTS_USED,
    SPECIAL_TRANSFER_KELDEO,
    SPECIAL_TRANSFER_MELOETTA,
    SPECIAL_TRANSFER_GENESECT,
    SPECIAL_TRANSFER_SHAYMIN,
    SPECIAL_TRANSFER_LANDORUS,
};

// Whether the Pokémon came by one of the kinds of special event for the player
BOOL PokemonParty_IsSpecialTransfer(PartyPkm *pkm, u32 kind, PlayerInfo *playerInfo);
BOOL SpecialTransfers(BoxPkm *pkm, u32 kind, PlayerInfo *playerInfo);
// Marks the event of an event Celebi or beast as run
void PokemonParty_SetSpecialTransferUsed(PartyPkm *pkm, u32 kind, PlayerInfo *playerInfo);
// The message file of a location's name, PLACE_FILE_*, and the name's index in it
u32 MetLocation_GetNameFile(u32 location);
u32 MetLocation_GetNameIndex(u32 location);

#endif // POKEBW2_PML_PML_MET_DATA_H
