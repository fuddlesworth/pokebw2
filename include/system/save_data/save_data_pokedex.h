#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_POKEDEX_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_POKEDEX_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Pokédex's save block 0x36 (swan's getPokedexSaveAddress). The lists of bits are by species - 1, and the ones of
// forms by the form's place in pokemonFormList

#define POKEDEX_SPECIES_BYTES 0x54
#define POKEDEX_FORM_BYTES 0xb
// The species that the Pokédex has entries in other languages of
#define POKEDEX_LANGUAGE_SPECIES_MAX 493
#define POKEDEX_LANGUAGE_COUNT 7
#define POKEDEX_LANGUAGE_BYTES 0x1b0
#define POKEDEX_MAGIC 0xbeefcafe

// The lists of species seen and shown: by sex, and then the same of shiny Pokémon
enum {
    POKEDEX_KIND_MALE,
    POKEDEX_KIND_FEMALE,
    POKEDEX_KIND_RARE_MALE,
    POKEDEX_KIND_RARE_FEMALE,
    POKEDEX_KIND_COUNT,
};

struct PokemonDexSave {
    u32 magic;
    u32 nationalObtained : 1;
    u32 habitatListEnabled : 1;
    // Set to 1 when the player is given the Pokédex, which the list's search and the detail screen check
    u32 given : 8;
    // Which Pokédex the list shows and the detail screen counts, a DEX_* value (PokemonDex_GetMode)
    u32 mode : 2;
    // The species that the Pokédex's list was last on
    u32 lastSpecies : 10;
    u32 unused4_22 : 10;
    u8 caught[POKEDEX_SPECIES_BYTES];
    // A list of POKEDEX_SPECIES_BYTES for each kind
    u8 seen[POKEDEX_KIND_COUNT * POKEDEX_SPECIES_BYTES];
    // Which of them the Pokédex shows of a species: one bit set among the four lists
    u8 shown[POKEDEX_KIND_COUNT * POKEDEX_SPECIES_BYTES];
    // The forms seen and the form shown: a list of POKEDEX_FORM_BYTES for the normal ones, then one for the shiny
    u8 seenForms[2 * POKEDEX_FORM_BYTES];
    u8 shownForms[2 * POKEDEX_FORM_BYTES];
    // The languages a species was caught in, POKEDEX_LANGUAGE_COUNT bits a species
    u8 languages[POKEDEX_LANGUAGE_BYTES];
    // The personality of the first Spinda seen
    u32 spindaPersonality;
}; // size: 0x4dc

BOOL PokemonDex_IsNationalObtained(PokemonDexSave *pokedex);
u32 getSizeofPokedexData(void);
void initPokedex(PokemonDexSave *pokedex);
void PokemonDex_SetNationalObtained(PokemonDexSave *pokedex);
void PokemonDex_EnableHabitatList(PokemonDexSave *pokedex);
BOOL PokemonDex_IsHabitatListEnabled(PokemonDexSave *pokedex);
void givePlayerPokedex(PokemonDexSave *pokedex);
u32 PokemonDex_IsGiven(PokemonDexSave *pokedex);
// Which Pokédex the list shows and the detail screen counts: the regional one, the national one, or the habitat list,
// which the list's select button goes to when the player does not have the national one
enum {
    DEX_REGIONAL,
    DEX_NATIONAL,
    DEX_HABITAT,
};

u32 PokemonDex_GetMode(PokemonDexSave *pokedex);
// Sets which Pokédex the list shows, a DEX_* value
void PokemonDex_SetMode(PokemonDexSave *pokedex, u32 mode);
BOOL PokemonDex_IsCaught(PokemonDexSave *pokedex, u16 species);
BOOL PokemonDex_IsSeen(PokemonDexSave *pokedex, u16 species);
// The species that the Pokédex's list was last on, and sets it
void PokemonDex_SetLastSpecies(PokemonDexSave *pokedex, u16 species);
u16 PokemonDex_GetLastSpecies(PokemonDexSave *pokedex);
// Sets the sex, shininess and form that the Pokédex shows of a species
void addToDex(PokemonDexSave *pokedex, u16 species, u32 sex, BOOL rare, u32 form);
// The forms of a species, 1 for one without any
u16 getNumberOfForms(u16 species);
// The sex, shininess and form that the Pokédex shows of a species
void PokemonDex_GetShownSexRareForm(PokemonDexSave *pokedex, u16 species, u32 *sex, u32 *rare, u32 *form,
                                    HeapID heapId);
// Whether the Pokédex has seen the species in that sex, shininess and form
BOOL PokemonDex_HasSeenVariant(PokemonDexSave *pokedex, u16 species, u32 sex, BOOL rare, u32 form);
// The personality of the Spinda the Pokédex shows, for index 0
u32 PokemonDex_GetSpindaPersonality(PokemonDexSave *pokedex, u32 index);
// Whether the Pokédex has the species' entry in a language
BOOL PokemonDex_HasLanguage(PokemonDexSave *pokedex, u16 species, u32 language);
u16 PokemonDex_GetSeenNoNational(PokemonDexSave *pokedex);
u16 PokemonDex_GetCaughtNoNational(PokemonDexSave *pokedex);
// The same of the regional Pokédex, whose table they load on the heap
u16 PokemonDex_GetSeenNoUnova(PokemonDexSave *pokedex, HeapID heapId);
u16 PokemonDex_GetCaughtNoUnova(PokemonDexSave *pokedex, HeapID heapId);
// Registers a Pokémon as seen
void PokemonDex_RegistPkm(PokemonDexSave *pokedex, PartyPkm *pkm);
// Registers a Pokémon as seen and caught, with its language
void addPkmToDex(PokemonDexSave *pokedex, PartyPkm *pkm);
// The count of seen Pokémon, in the national Pokédex once the player has it
u32 countSeenDexPokes(PokemonDexSave *pokedex, HeapID heapId);
// Whether all the species are caught but the mythical ones, in the regional Pokédex too, and whether all of the
// regional one are seen
BOOL PokemonDex_IsCompleteNational(PokemonDexSave *pokedex);
BOOL PokemonDex_IsCompleteUnova(PokemonDexSave *pokedex, HeapID heapId);
BOOL PokemonDex_IsSeenAllUnova(PokemonDexSave *pokedex, HeapID heapId);
// What the professor says of the Pokédex: the message, the count it tells and the jingle that plays, which the tables
// give for the count without the mythical species, for one of these modes
enum {
    POKEDEX_EVALUATION_NATIONAL_CAUGHT = 1,
    POKEDEX_EVALUATION_REGIONAL_SEEN,
    POKEDEX_EVALUATION_REGIONAL_CAUGHT,
};

void PokemonDex_GetEvaluationParams(PokemonDexSave *pokedex, u16 mode, HeapID heapId, u16 *message, u16 *count,
                                    u16 *jingle);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_POKEDEX_H
