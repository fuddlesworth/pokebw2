#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_TOOL_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_TOOL_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"
#include "system/battle/battle_record.h"
#include "system/save_data/save_data_pokestar.h"

// The stored data to load; independent of the battle's studio mode
enum {
    BATTLE_RECORD_TOOL_SOURCE_VIDEO = 0,
    BATTLE_RECORD_TOOL_SOURCE_POKESTAR = 1,
};

// battle_rec_tool.c (overlay 273, the name its allocations pass): converts a battle's setup to the form a battle video
// or Pokéstar Studios' block keeps, and back

// Makes a party Pokémon of a recorded one, which it encrypts
void BattleRecordTool_LoadPkm(BattleRecordPkm *record, PartyPkm *pkm);
// Store a battle's setup in the loaded video, or in Pokéstar Studios' block when setup->studioMode is 1 or 2, and load
// it from either, by BATTLE_REC_TOOL_SOURCE_*
void BattleRecordTool_StoreSetup(BattleSetup *setup);
void BattleRecordTool_LoadSetup(BattleSetup *setup, u32 source, HeapID heapId);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_TOOL_H
