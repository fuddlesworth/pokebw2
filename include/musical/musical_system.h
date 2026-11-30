#ifndef POKEBW2_MUSICAL_MUSICAL_SYSTEM_H
#define POKEBW2_MUSICAL_MUSICAL_SYSTEM_H

// Overlay 210's musical_system.c (named after its string): the musical's Pokémon, made from a party Pokémon or from
// a photo's record, and the program's data, loaded from one of the built-in programs' archives or from a downloaded
// program in the save data

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// An empty prop slot
#define MUSICAL_ITEM_NONE 0xff

// The program's sound-file pointer and size-header slots
enum {
    MUSICAL_SOUND_SEQUENCE = 0,
    MUSICAL_SOUND_BANK = 1,
    MUSICAL_SOUND_WAVE_ARCHIVE = 2,
};

// The musical's data
struct Ov210Work {
    // The program: 0 to 3 for the built-in ones, 4 or more for the downloaded one
    u8 program;
    // The program's data, which the program (overlay 12) reads
    void *programData;
    // The archive of the program's messages
    void *messageArc;
    // The program's script for overlay 209's stage, a table of the offsets of its scripts
    u32 *script;
    // One allocation holding the sizes of the three sound files, then the files
    u32 *soundData;
    // The program's sound data, which the stage passes to the sound functions
    void *sound[3];
    // The sizes of programData, messageArc and script
    u32 size[3];
    // The size of soundData
    u32 soundDataSize;
};

// A prop a Pokémon wears on the stage
typedef struct {
    u16 itemId;
    s16 rotation;
    // The slot it is worn on
    u8 slot;
} MusicalPokemonEquip;

// Who frees a MusicalPokemon: the event, the communication or the stage, and none yet when it is made
// 3 is unused
enum {
    MUSICAL_POKEMON_OWNER_EVENT,
    MUSICAL_POKEMON_OWNER_COMM,
    MUSICAL_POKEMON_OWNER_STAGE,
    MUSICAL_POKEMON_OWNER_NONE = 4,
};

// A Pokémon on the stage
struct MusicalPokemon {
    // MUSICAL_POKE_OWNER_*
    u32 owner;
    // The party Pokémon it was made from, or NULL
    PartyPkm *pkm;
    u16 species;
    u8 sex;
    u8 form;
    u8 rare;
    u32 personality;
    MusicalPokemonEquip equips[9];
    u16 points;
    // The points of its props of each kind
    u16 kindPoints[4];
    // The props, by equip, that scored when the audience looked at them
    BOOL likedEquips[9];
    // When it uses a hand prop on the stage, STA_ACTING_USE_* or the frame to use it on
    u16 handPropUse;
};

// Whether a party Pokémon can join the musical: not an egg, and not in a form it would lose in a box
BOOL MusicalSystem_CanJoin(PartyPkm *pkm);
MusicalPokemon *MusicalSystem_InitPokemonFromPkm(PartyPkm *pkm, HeapID heapId);
MusicalPokemon *MusicalSystem_InitPokemon(u16 species, u8 sex, u8 form, u8 rare, u32 personality, HeapID heapId);
Ov210Work *MusicalSystem_InitProgramData(HeapID heapId);
void MusicalSystem_FreeProgramData(Ov210Work *work);
// Loads a program's data
void MusicalSystem_LoadProgramData(Ov210Work *work, SaveControl *save, GameData *gameData, u8 program, HeapID heapId);

#endif // POKEBW2_MUSICAL_MUSICAL_SYSTEM_H
