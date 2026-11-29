#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_ENCOUNTER_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_ENCOUNTER_H

#include "types.h"
#include "struct_decls.h"

// Block 0x37, the wild encounters' save (encounter_savedata.c, a guessed name): the roaming Pokémon, the swarm, the
// repel and the special Pokémon that were caught
// The roaming entries are aletheia's MovePokemonSave, Black 1's block 0x38, whose 0x14-byte entry and entryState
// B2W2 keeps

#define ENCOUNTER_SAVE_ROAMING_COUNT 2
// The special Pokémon that caughtFlags has a bit for
#define ENCOUNTER_SAVE_N_POKEMON_COUNT 14
// The swarm's locations
#define ENCOUNTER_SAVE_SWARM_LOCATION_COUNT 19

// The fields of a roaming Pokémon, for EncounterSave_GetRoamingPkmParam
enum {
    ROAMING_PKM_PARAM_ZONE = 1,
    ROAMING_PKM_PARAM_IVS,
    ROAMING_PKM_PARAM_PERSONALITY,
    ROAMING_PKM_PARAM_SPECIES,
    ROAMING_PKM_PARAM_HP,
    ROAMING_PKM_PARAM_LEVEL,
    ROAMING_PKM_PARAM_STATUS,
    ROAMING_PKM_PARAM_ACTIVE,
    // The spawned flag, aletheia's MovePokemonEntry.spawned
    ROAMING_PKM_PARAM_SPAWNED,
    ROAMING_PKM_PARAM_NATURE,
};

typedef struct {
    u16 zone;
    u8 nature;
    u32 ivs;
    u32 personality;
    u16 species;
    u16 hp;
    u8 level;
    u8 status;
    // Whether the Pokémon roams
    u8 active;
    // Whether the Pokémon has spawned; aletheia's MovePokemonEntry keeps the same 0x14-byte record, byte
    // for byte, with spawned at 0x13
    u8 spawned;
} RoamingPkm;

struct EncounterSave {
    RoamingPkm roamingPkm[ENCOUNTER_SAVE_ROAMING_COUNT];
    // Each roaming Pokémon's place in ROAMING_POKEMON_ZONES
    u8 roamingZoneClocks[ENCOUNTER_SAVE_ROAMING_COUNT];
    // Aletheia's MovePokemonSave.entryState: the two bytes after its entryLocation, which B2W2 calls
    // roamingZoneClocks
    u8 entryState[ENCOUNTER_SAVE_ROAMING_COUNT];
    // An index of overlay 36's swarm table
    u8 swarmLocation;
    u8 repelSteps;
    // The repel that was used last
    u16 repelItem;
    // A bit for each special Pokémon that was caught
    u16 caughtFlags;
};

// The size of the block
u32 EncounterSave_GetBlockSize(void);
void EncounterSave_Init(EncounterSave *save);
void EncounterSave_RerollSwarmLocation(SaveControl *save);
// The swarm's location, an index of overlay 36's swarm table
u8 EncounterSave_GetSwarmLocation(EncounterSave *save);
u8 EncounterSave_GetEntryState(EncounterSave *save, u8 index);
u8 EncounterSave_GetRoamingPkmZoneClock(EncounterSave *save, u8 slot);
// The roaming Pokémon of the slot, whether it roams, and its parameters
BOOL EncounterSave_GetRoamingPkmStatus(EncounterSave *save, u8 slot);
RoamingPkm *EncounterSave_GetRoamingPkm(EncounterSave *save, u8 slot);
u32 EncounterSave_GetRoamingPkmParam(const RoamingPkm *roamingPkm, u32 param);
void EncounterSave_SetRepelSteps(EncounterSave *save, u8 steps);
// Takes a step off the repel, and returns whether that was its last
BOOL EncounterSave_DecrementRepelSteps(EncounterSave *save);
// Whether the repel has run out
BOOL EncounterSave_IsRepelDepleted(EncounterSave *save);
// Sets the repel that was used last
void EncounterSave_SetUsedRepelItemID(EncounterSave *save, u16 item);
// The Repel that was used last
u16 EncounterSave_GetUsedRepelItemID(EncounterSave *save);
int GetAlreadyCaughtNPokemonCount(EncounterSave *save);
BOOL IsNPokemonAlreadyCaught(EncounterSave *save, u8 index);
// Marks the special Pokémon of the index caught
void SetNPokemonCaught(EncounterSave *save, u8 index);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_ENCOUNTER_H
