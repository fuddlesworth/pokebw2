#ifndef POKEBW2_BATTLE_FACILITY_FACILITY_TOOL_H
#define POKEBW2_BATTLE_FACILITY_FACILITY_TOOL_H

// Overlay 12's fld_btl_inst_tool.c: the trainers, Pokémon and battles of the battle facilities, the Battle Subway and
// the Trial House. BattleInst_MakeParty, BattleInst_MakeRomPokemon and BattleInst_MakeRomTrainer are in
// field/bsubway_scr.h

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/math.h"
#include "struct_decls.h"

// A file of a battle facility's Pokémon arc
typedef struct {
    u16 species;
    u16 moves[4];
    // A bit for each stat that gets effort values
    u8 evFlags;
    u8 nature;
    u16 item;
    u16 form;
} BSubwayPokemonData;

// What a trainer class gives, for the Trial House and Battle Subway
u16 BattleInst_GetTrainerClassObjCode(u32 trainerClass);
// Loads the trainer of the file, and count Pokémon for it, none of species and none holding items
BOOL BattleInst_MakeRomTrainerAndTeam(BSubwayTrainer *trainer, u16 trainerId, u32 count, const u16 *species,
                                      const u16 *items, BSubwayTeamConfig *config, HeapID heapId);
// A Trial House battle against one trainer, of levels between minLevel and maxLevel
BattleSetup *SetupInfinityDungeonBattle(GameSystem *gsys, PokemonParty *party, int partyCount, int mode, int count,
                                        BSubwayTrainer *trainer, u32 a6, u32 trainerIdBase, u16 maxLevel, u16 minLevel,
                                        u32 a10, u8 version, u32 bgType, Field *field, MATHRandContext32 *rand);
// A battle with the player's rental Pokémon
BattleSetup *BattleSetup_SetTrainerRental(GameSystem *gsys, PokemonParty *party, int mode);
BattleSetup *SetupTrialHouseBattle(GameSystem *gsys, PokemonParty *party, u32 mode, BSubwayTrainer *trainers,
                                   BSubwayTrainer *partner, int count);
// A file of the arc, loaded
void *BattleInst_LoadTrainerData(u32 arcId, u16 file, HeapID heapId);
BOOL BattleInst_MakeRomTeam(const u16 *trainerData, u16 trainerId, BSubwayPokemon *pkms, u8 count, u32 arcId,
                            const u16 *species, const u16 *items, BSubwayTeamConfig *config, MATHRandContext32 *rand,
                            u8 iv, HeapID heapId);
u16 BattleInst_GetRomTrainerObjCode(u32 arcId, u16 file, HeapID heapId);
u16 BattleInst_GetRomTrainerClass(u32 arcId, u16 file, HeapID heapId);

#endif // POKEBW2_BATTLE_FACILITY_FACILITY_TOOL_H
