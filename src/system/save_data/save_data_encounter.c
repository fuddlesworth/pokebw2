#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "system/save_data/save_data_encounter.h"
#include "system/save_data/save_data_save_control.h"

// The wild encounters' save: the roaming Pokémon, the swarm's location, the repel and the special Pokémon that were
// caught. The ROM has no string for the file, so the name is a guess. Block 0x37.

u32 EncounterSave_GetBlockSize(void) {
    return sizeof(EncounterSave);
}

EncounterSave *SaveControl_GetEncounterSave(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_ENCOUNTER);
}

void EncounterSave_Init(EncounterSave *save) {
    MI_CpuFill8(save, 0, sizeof(EncounterSave));
    save->swarmLocation = 0;
    save->repelSteps = 0;
    save->repelItem = 0;
}

void EncounterSave_RerollSwarmLocation(SaveControl *save) {
    EncounterSave *encounter = SaveControl_GetEncounterSave(save);

    encounter->swarmLocation = GFL_RandomLCAlt(ENCOUNTER_SAVE_SWARM_LOCATION_COUNT);
}

u8 EncounterSave_GetSwarmLocation(EncounterSave *save) {
    return save->swarmLocation;
}

u8 EncounterSave_GetEntryState(EncounterSave *save, u8 index) {
    return save->entryState[index];
}

u8 EncounterSave_GetRoamingPkmZoneClock(EncounterSave *save, u8 slot) {
    return save->roamingZoneClocks[slot];
}

BOOL EncounterSave_GetRoamingPkmStatus(EncounterSave *save, u8 slot) {
    return save->roamingPkm[slot].active;
}

RoamingPkm *EncounterSave_GetRoamingPkm(EncounterSave *save, u8 slot) {
    return &save->roamingPkm[slot];
}

u32 EncounterSave_GetRoamingPkmParam(const RoamingPkm *roamingPkm, u32 param) {
    switch (param) {
    case ROAMING_PKM_PARAM_ZONE:
        return roamingPkm->zone;
    case ROAMING_PKM_PARAM_IVS:
        return roamingPkm->ivs;
    case ROAMING_PKM_PARAM_PERSONALITY:
        return roamingPkm->personality;
    case ROAMING_PKM_PARAM_NATURE:
        return roamingPkm->nature;
    case ROAMING_PKM_PARAM_SPECIES:
        return roamingPkm->species;
    case ROAMING_PKM_PARAM_HP:
        return roamingPkm->hp;
    case ROAMING_PKM_PARAM_LEVEL:
        return roamingPkm->level;
    case ROAMING_PKM_PARAM_STATUS:
        return roamingPkm->status;
    case ROAMING_PKM_PARAM_ACTIVE:
        return roamingPkm->active;
    case ROAMING_PKM_PARAM_SPAWNED:
        return roamingPkm->spawned;
    }
    return 0;
}

void EncounterSave_SetRepelSteps(EncounterSave *save, u8 steps) {
    save->repelSteps = steps;
}

BOOL EncounterSave_DecrementRepelSteps(EncounterSave *save) {
    if (save->repelSteps != 0) {
        save->repelSteps--;
        if (save->repelSteps == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL EncounterSave_IsRepelDepleted(EncounterSave *save) {
    if (save->repelSteps == 0) {
        return TRUE;
    }
    return FALSE;
}

void EncounterSave_SetUsedRepelItemID(EncounterSave *save, u16 item) {
    save->repelItem = item;
}

u16 EncounterSave_GetUsedRepelItemID(EncounterSave *save) {
    return save->repelItem;
}

// BUG: adds up the bits of the special Pokémon that were caught instead of counting them, so the count is far too
// high once any but the first was caught
int GetAlreadyCaughtNPokemonCount(EncounterSave *save) {
    int i;
    int count = 0;
    u16 flags = save->caughtFlags;

    for (i = 0; i < ENCOUNTER_SAVE_N_POKEMON_COUNT; i++) {
#ifdef BUGFIX
        if (flags & (1 << i)) {
            count++;
        }
#else
        count += flags & (1 << i);
#endif
    }
    return count;
}

BOOL IsNPokemonAlreadyCaught(EncounterSave *save, u8 index) {
    return save->caughtFlags & (1 << index);
}

void SetNPokemonCaught(EncounterSave *save, u8 index) {
    save->caughtFlags |= 1 << index;
}
