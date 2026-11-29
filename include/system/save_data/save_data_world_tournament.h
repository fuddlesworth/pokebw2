#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_WORLD_TOURNAMENT_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_WORLD_TOURNAMENT_H

#include "types.h"
#include "struct_decls.h"
#include "system/save_data/save_data_extra_block.h"

// The Pokémon World Tournament's save data, from GameData_GetWorldTournamentSave. It counts to 9999 for each of 29
// tournaments (wbt_savedata.c, a descriptive name). It is 0x5c bytes into the Trial House's save block, 0x3f

#define WORLD_TOURNAMENT_TOURNAMENT_COUNT 29
#define WORLD_TOURNAMENT_COUNT_MAX 9999
#define WORLD_TOURNAMENT_SLOT_COUNT 3
#define WORLD_TOURNAMENT_SLOT_NONE 0xff

struct WorldTournamentSave {
    u16 counts[WORLD_TOURNAMENT_TOURNAMENT_COUNT];
    // A bit for each Trainer beaten
    u8 beaten[8];
    u16 slots[WORLD_TOURNAMENT_SLOT_COUNT];
    u8 padding48[4];
};

// WorldTournamentSave_Init, which clears it, is declared in system/battle/battle_examination.h, whose block it is part
// of
WorldTournamentSave *TrialHouseSave_GetWorldTournamentSave(SaveControl *save);
u16 WorldTournamentSave_GetCount(WorldTournamentSave *save, u32 tournament);
void WorldTournamentSave_IncrementCount(WorldTournamentSave *save, u32 tournament);
// Sets the count of a tournament's slot, and a bit of the table of Trainers beaten
void WorldTournamentSave_SetSlot(WorldTournamentSave *save, u8 index, u16 value);
BOOL WorldTournamentSave_IsTrainerBeaten(WorldTournamentSave *worldTournament, int trainer);
void WorldTournamentSave_SetTrainerBeaten(WorldTournamentSave *save, int trainer);
u16 WorldTournamentSave_GetSlot(WorldTournamentSave *save, u8 index);
// Whether the checksum of a downloaded tournament's extra save block holds
BOOL WorldTournamentDownloadNetData_IsCRCValid(WorldTournamentDownloadNetData *download);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_WORLD_TOURNAMENT_H
