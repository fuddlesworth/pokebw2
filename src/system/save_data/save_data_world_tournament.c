#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "system/battle/battle_examination.h"
#include "system/save_data/save_data_world_tournament.h"

// The Pokémon World Tournament's part of the Trial House's save block: how often each tournament was won, the
// Trainers beaten and three slots. The ROM has no string for the file, so the name is descriptive.

void WorldTournamentSave_Init(WorldTournamentSave *worldTournament) {
    int i;

    MI_CpuFill8(worldTournament, 0, sizeof(WorldTournamentSave));
    for (i = 0; i < WORLD_TOURNAMENT_SLOT_COUNT; i++) {
        worldTournament->slots[i] = WORLD_TOURNAMENT_SLOT_NONE;
    }
}

WorldTournamentSave *TrialHouseSave_GetWorldTournamentSave(SaveControl *save) {
    return &TrialHouseSave_Get(save)->worldTournament;
}

u16 WorldTournamentSave_GetCount(WorldTournamentSave *worldTournament, u32 tournament) {
    return worldTournament->counts[tournament];
}

void WorldTournamentSave_IncrementCount(WorldTournamentSave *worldTournament, u32 tournament) {
    if (worldTournament->counts[tournament] < WORLD_TOURNAMENT_COUNT_MAX) {
        worldTournament->counts[tournament]++;
    }
}

BOOL WorldTournamentSave_IsTrainerBeaten(WorldTournamentSave *worldTournament, int trainer) {
    int mask = 1 << (trainer % 8);
    u8 beaten = worldTournament->beaten[trainer / 8] & mask;

    if (beaten) {
        return TRUE;
    }
    return FALSE;
}

void WorldTournamentSave_SetTrainerBeaten(WorldTournamentSave *worldTournament, int trainer) {
    worldTournament->beaten[trainer / 8] |= 1 << (trainer % 8);
}

void WorldTournamentSave_SetSlot(WorldTournamentSave *worldTournament, u8 index, u16 value) {
    worldTournament->slots[index] = value;
}

u16 WorldTournamentSave_GetSlot(WorldTournamentSave *worldTournament, u8 index) {
    return worldTournament->slots[index];
}
