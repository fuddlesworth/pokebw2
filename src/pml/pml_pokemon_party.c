// The ROM names this file pokeparty.c.
#include "types.h"
#include "constants/pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_save_control.h"

// The party: a save block of six Pokémon with their count. The file's name is the ROM's string; the functions' names
// are swan's

typedef BOOL (*PokemonPartyMemberFunction)(PartyPkm *pkm);

static BOOL PML_PkmIsBattleReady(PartyPkm *pkm);
static BOOL PML_PkmIsEgg(PartyPkm *pkm);
static int PokemonParty_FindMemberCore(PokemonParty *party, PokemonPartyMemberFunction func);

u32 PokemonParty_GetSaveDataSize(void) {
    return sizeof(PokemonParty);
}

PokemonParty *PokemonParty_Create(HeapID heapId) {
    PokemonParty *party = GFL_HeapAllocate(heapId, sizeof(PokemonParty), FALSE, "pokeparty.c", 65);

    PokemonParty_Init(party);
    return party;
}

void PokemonParty_Init(PokemonParty *party) {
    PokemonParty_InitCore(party, PARTY_SIZE);
}

void PokemonParty_InitCore(PokemonParty *party, u32 capacity) {
    int i;

    MIi_CpuClearFast(0, party, sizeof(PokemonParty));
    party->capacity = capacity;
    party->count = 0;
    party->slotExists = 0;
    for (i = 0; i < PARTY_SIZE; i++) {
        PokemonParty_ClearPkm(&party->pkms[i]);
    }
}

BOOL PokemonParty_AddPkm(PokemonParty *party, PartyPkm *pkm) {
    if (party->count >= party->capacity) {
        return FALSE;
    }
    party->pkms[party->count] = *pkm;
    PokemonParty_SetSlotExists(party, party->count, TRUE);
    party->count++;
    return TRUE;
}

BOOL PokemonParty_RemovePkm(PokemonParty *party, u32 index) {
    int i;

    for (i = index; i < party->count - 1; i++) {
        party->pkms[i] = party->pkms[i + 1];
    }
    PokemonParty_ClearPkm(&party->pkms[i]);
    party->count--;
    return TRUE;
}

int PokemonParty_GetCapacity(PokemonParty *party) {
    return party->capacity;
}

int PokemonParty_GetPkmCount(PokemonParty *party) {
    return party->count;
}

int howManyPartyPokesAreNotEggs(PokemonParty *party) {
    int i;
    int result = 0;
    int count = PokemonParty_GetPkmCount(party);

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) != TRUE) {
            result++;
        }
    }
    return result;
}

int howManyPokesAreAbleToFight(PokemonParty *party) {
    int i;
    int result = 0;
    int count = PokemonParty_GetPkmCount(party);

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        pkm = PokemonParty_GetPkm(party, i);
        if (PML_PkmIsBattleReady(pkm)) {
            result++;
        }
    }
    return result;
}

// The eggs that are not bad eggs
int countAllEggsInParty(PokemonParty *party) {
    int i;
    int result = 0;
    int count = PokemonParty_GetPkmCount(party);

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);
        u32 isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
        u32 badEgg = PokemonParty_GetParam(pkm, PKM_PARAM_BAD_EGG, NULL);

        if (isEgg == TRUE && badEgg == FALSE) {
            result++;
        }
    }
    return result;
}

// The bad eggs
int countSanityEggsInParty(PokemonParty *party) {
    int i;
    int result = 0;
    int count = PokemonParty_GetPkmCount(party);

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_BAD_EGG, NULL) == TRUE) {
            result++;
        }
    }
    return result;
}

// The first Pokémon that can battle, or the party's count if none can
u32 PokemonParty_GetFirstBattleReady(PokemonParty *party) {
    return PokemonParty_FindMemberCore(party, PML_PkmIsBattleReady);
}

// The first Pokémon that is not an egg, or the party's count if all are
u32 isEggInParty(PokemonParty *party) {
    return PokemonParty_FindMemberCore(party, PML_PkmIsEgg);
}

PartyPkm *PokemonParty_GetPkm(PokemonParty *party, u32 index) {
    return &party->pkms[index];
}

// Replaces the Pokémon of a slot. The count changes by the slot's validity less the new Pokémon's, which is nothing
// when one Pokémon replaces another
void copyPkmIntoPartyBlk(PokemonParty *party, u32 index, PartyPkm *pkm) {
    int change = PokemonParty_GetParam(&party->pkms[index], PKM_PARAM_SPECIES_VALID, NULL) -
                 PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL);

    party->pkms[index] = *pkm;
    party->count += change;
}

BOOL PokemonParty_SwapPkms(PokemonParty *party, u32 indexA, u32 indexB, HeapID heapId) {
    PartyPkm *temp = GFL_HeapAllocate(heapId, sizeof(PartyPkm), FALSE, "pokeparty.c", 382);
    BOOL existsA;
    BOOL existsB;

    *temp = party->pkms[indexA];
    party->pkms[indexA] = party->pkms[indexB];
    party->pkms[indexB] = *temp;
    GFL_HeapFree(temp);
    existsA = PokemonParty_GetSlotExists(party, indexA);
    existsB = PokemonParty_GetSlotExists(party, indexB);
    PokemonParty_SetSlotExists(party, indexA, existsB);
    PokemonParty_SetSlotExists(party, indexB, existsA);
    return FALSE;
}

// Reorders the party: order[i] is the slot of the Pokémon that goes to slot i. Does nothing to a full party
void PokemonParty_Reorder(PokemonParty *party, u32 *order, HeapID heapId) {
    PartyPkm *pkms[PARTY_SIZE];
    BOOL exists[PARTY_SIZE];
    u32 i;

    if (party->count < PARTY_SIZE) {
        for (i = 0; i < party->count; i++) {
            pkms[i] = GFL_HeapAllocate(heapId, sizeof(PartyPkm), FALSE, "pokeparty.c", 420);
            *pkms[i] = party->pkms[i];
            exists[i] = PokemonParty_GetSlotExists(party, i);
        }
        for (i = 0; i < party->count; i++) {
            copyPkmIntoPartyBlk(party, i, pkms[order[i]]);
            PokemonParty_SetSlotExists(party, i, exists[order[i]]);
            MI_CpuFill8(pkms[order[i]], 0xff, sizeof(PartyPkm));
            GFL_HeapFree(pkms[order[i]]);
        }
    }
}

void PokemonParty_Copy(const PokemonParty *src, PokemonParty *dest) {
    *dest = *src;
}

BOOL CheckSpeciesInParty(PokemonParty *party, u32 species) {
    int i;

    for (i = 0; i < party->count; i++) {
        if (species == PokemonParty_GetParam(&party->pkms[i], PKM_PARAM_SPECIES, NULL)) {
            break;
        }
    }
    if (i != party->count) {
        return TRUE;
    }
    return FALSE;
}

int countActivePkms(PokemonParty *party) {
    int i;
    int count = PokemonParty_GetPkmCount(party);
    int result = 0;

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL) != 0 &&
            PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == FALSE) {
            result++;
        }
    }
    return result;
}

BOOL PokemonParty_GetSlotExists(PokemonParty *party, u32 slot) {
    return (party->slotExists & (1 << slot)) != 0;
}

void PokemonParty_SetSlotExists(PokemonParty *party, u32 slot, BOOL exists) {
    if (exists == TRUE) {
        party->slotExists = party->slotExists | (1 << slot);
    } else {
        party->slotExists &= 0xff - (1 << slot);
    }
}

PokemonParty *SaveControl_GetPokemonPartySave(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, 26);
}

static BOOL PML_PkmIsBattleReady(PartyPkm *pkm) {
    u32 isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    u32 hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);

    if (isEgg != TRUE && hp != 0) {
        return TRUE;
    }
    return FALSE;
}

// Whether the Pokémon is not an egg
static BOOL PML_PkmIsEgg(PartyPkm *pkm) {
    BOOL result = FALSE;

    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) != TRUE) {
        result = TRUE;
    }
    return result;
}

// The first Pokémon for which func returns TRUE, or the party's count
static int PokemonParty_FindMemberCore(PokemonParty *party, PokemonPartyMemberFunction func) {
    int i;
    int count = PokemonParty_GetPkmCount(party);

    for (i = 0; i < count; i++) {
        if (func(PokemonParty_GetPkm(party, i))) {
            return i;
        }
    }
    return count;
}
