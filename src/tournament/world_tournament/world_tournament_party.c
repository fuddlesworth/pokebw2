// The ROM names this file wbt_party.c.
#include "types.h"
#include "battle/facility/facility_tool.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "text/system/world_tournament_party.h"
#include "tournament/battle_subway/battle_subway_script.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_battle.h"

// The exclusion lists and their unused file marker.
#define WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY 12
#define WORLD_TOURNAMENT_PARTY_FILE_NONE 0xffff
#define WORLD_TOURNAMENT_RENTAL_MIXED_SECOND_POOL_COUNT 3

typedef struct {
    u8 available;
    u16 file;
    BSubwayPokemonData data;
} WorldTournamentPartyChoice;

typedef struct {
    u16 count;
    WorldTournamentPartyChoice *choices;
} WorldTournamentPartyChoices;

// The first and last files of the rental Pokémon, by the group and the tournament
static u16 sRentalFiles[2][2][2] = {
    { { 1, 132 }, { 209, 558 } },
    { { 133, 208 }, { 559, 908 } },
};

static u16 WorldTournamentParty_Random(MATHRandContext32 *rand);
static BOOL WorldTournamentPartyFilter_Excludes(const WorldTournamentPartyFilter *filter, u16 species, u16 item,
                                                s16 file);
static WorldTournamentPartyChoices *WorldTournamentPartyChoices_Load(HeapID heapId, u32 arcId, u16 count,
                                                                     const u16 *files);
static void WorldTournamentPartyChoices_Free(WorldTournamentPartyChoices *choices);
static u16 WorldTournamentPartyChoices_Filter(WorldTournamentPartyChoices *choices, WorldTournamentPartyFilter *filter);
static u16 WorldTournamentPartyChoices_GetAvailable(WorldTournamentPartyChoices *choices, u32 index);
static void WorldTournamentPartyChoices_Take(WorldTournamentPartyChoices *choices, WorldTournamentPartyFilter *filter,
                                             u16 index);
static void WorldTournamentPartyChoices_Pick(u16 *dest, WorldTournamentPartyChoices *choices, u32 count,
                                             WorldTournamentPartyFilter *filter, MATHRandContext32 *rand,
                                             HeapID heapId);
static void WorldTournamentParty_GetRentalFileRange(u32 tournament, u32 group, u16 *first, u16 *last);
static u16 *WorldTournamentParty_CreateRentalFiles(u32 tournament, u32 group, HeapID heapId, u16 *count);
static void WorldTournamentParty_MakeParty(WorldTournamentSystem *sys, PokemonParty *party, u32 id, u8 iv, u8 count,
                                           const u16 *species);

// A random number below 0x10000, from rand, or from GFL_RandomLC without it
static u16 WorldTournamentParty_Random(MATHRandContext32 *rand) {
    if (rand == NULL) {
        return GFL_RandomLC(0xffffffff) / 0xffff;
    }
    return MATH_Rand32(rand, 0xffffffff) / 0xffff;
}

WorldTournamentPartyFilter *WorldTournamentPartyFilter_Create(HeapID heapId, u32 tournament) {
    WorldTournamentPartyFilter *filter =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentPartyFilter), TRUE, "wbt_party.c", 127);

    filter->allowSameSpecies = FALSE;
    if (tournament != WORLD_TOURNAMENT_TOURNAMENT_RENTAL &&
        WorldTournamentTournament_GetKind(tournament) == WORLD_TOURNAMENT_TOURNAMENT_KIND_UNRESTRICTED) {
        filter->allowSameSpecies = TRUE;
    }
    filter->speciesCount = WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY;
    filter->itemCount = WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY;
    filter->fileCount = WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY;
    filter->species =
        GFL_HeapAllocate(heapId, WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY * sizeof(u16), TRUE, "wbt_party.c", 136);
    filter->items =
        GFL_HeapAllocate(heapId, WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY * sizeof(u16), TRUE, "wbt_party.c", 137);
    filter->files =
        GFL_HeapAllocate(heapId, WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY * sizeof(u16), FALSE, "wbt_party.c", 138);
    MIi_CpuClear16(WORLD_TOURNAMENT_PARTY_FILE_NONE, filter->files,
                   WORLD_TOURNAMENT_PARTY_FILTER_CAPACITY * sizeof(u16));
    return filter;
}

void WorldTournamentPartyFilter_Free(WorldTournamentPartyFilter *filter) {
    GFL_HeapFree(filter->species);
    GFL_HeapFree(filter->items);
    GFL_HeapFree(filter->files);
    GFL_HeapFree(filter);
}

void WorldTournamentPartyFilter_AddItem(WorldTournamentPartyFilter *filter, u16 item) {
    int i;

    for (i = 0; i < filter->itemCount; i++) {
        if (filter->items[i] == 0) {
            filter->items[i] = item;
            return;
        }
    }
}

void WorldTournamentPartyFilter_AddSpecies(WorldTournamentPartyFilter *filter, u16 species) {
    int i;

    for (i = 0; i < filter->speciesCount; i++) {
        if (filter->species[i] == 0) {
            filter->species[i] = species;
            return;
        }
    }
}

void WorldTournamentPartyFilter_AddFile(WorldTournamentPartyFilter *filter, s16 file) {
    int i;

    for (i = 0; i < filter->fileCount; i++) {
        if (filter->files[i] == WORLD_TOURNAMENT_PARTY_FILE_NONE) {
            filter->files[i] = file;
            return;
        }
    }
}

// Whether the filter keeps out the Pokémon
static BOOL WorldTournamentPartyFilter_Excludes(const WorldTournamentPartyFilter *filter, u16 species, u16 item,
                                                s16 file) {
    int i;

    if (filter == NULL) {
        return TRUE;
    }
    if (filter->allowSameSpecies == FALSE) {
        for (i = 0; i < filter->speciesCount; i++) {
            if (species != 0 && species == filter->species[i]) {
                return TRUE;
            }
        }
    }
    for (i = 0; i < filter->itemCount; i++) {
        if (item != 0 && item == filter->items[i]) {
            return TRUE;
        }
    }
    for (i = 0; i < filter->fileCount; i++) {
        if (file != WORLD_TOURNAMENT_PARTY_FILE_NONE && file == filter->files[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static WorldTournamentPartyChoices *WorldTournamentPartyChoices_Load(HeapID heapId, u32 arcId, u16 count,
                                                                     const u16 *files) {
    WorldTournamentPartyChoices *choices =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentPartyChoices), TRUE, "wbt_party.c", 274);
    ArcTool *handle;
    int i;

    choices->count = count;
    choices->choices = GFL_HeapAllocate(heapId, count * sizeof(WorldTournamentPartyChoice), TRUE, "wbt_party.c", 276);
    handle = GFL_ArcSystemCreateFileHandle(arcId, HEAPID_TAIL(heapId));
    for (i = 0; i < count; i++) {
        WorldTournamentPartyChoice *choice = &choices->choices[i];

        choice->available = TRUE;
        choice->file = files[i];
        GFL_ArcToolRead(handle, files[i], &choice->data);
    }
    GFL_ArcToolFree(handle);
    return choices;
}

static void WorldTournamentPartyChoices_Free(WorldTournamentPartyChoices *choices) {
    GFL_HeapFree(choices->choices);
    GFL_HeapFree(choices);
}

// Takes the choices the filter keeps out away, and counts those left
static u16 WorldTournamentPartyChoices_Filter(WorldTournamentPartyChoices *choices,
                                              WorldTournamentPartyFilter *filter) {
    int count = 0;
    int i;

    for (i = 0; i < choices->count; i++) {
        WorldTournamentPartyChoice *choice = &choices->choices[i];

        if (WorldTournamentPartyFilter_Excludes(filter, choice->data.species, choice->data.item, choice->file) ==
            TRUE) {
            choice->available = FALSE;
        }
        if (choice->available) {
            count++;
        }
    }
    return count;
}

// The index of the choice that is the index-th of those left
static u16 WorldTournamentPartyChoices_GetAvailable(WorldTournamentPartyChoices *choices, u32 index) {
    u32 i;

    for (i = 0; i < choices->count; i++) {
        if (choices->choices[i].available) {
            if (index == 0) {
                break;
            }
            index--;
        }
    }
    return i;
}

static void WorldTournamentPartyChoices_Take(WorldTournamentPartyChoices *choices, WorldTournamentPartyFilter *filter,
                                             u16 index) {
    WorldTournamentPartyChoice *choice;

    choices->choices[index].available = FALSE;
    choice = &choices->choices[index];
    WorldTournamentPartyFilter_AddSpecies(filter, choice->data.species);
    WorldTournamentPartyFilter_AddItem(filter, choice->data.item);
}

static void WorldTournamentPartyChoices_Pick(u16 *dest, WorldTournamentPartyChoices *choices, u32 count,
                                             WorldTournamentPartyFilter *filter, MATHRandContext32 *rand,
                                             HeapID heapId) {
    u16 picked[6];
    u16 index;
    int i;
    int j;

    i = 0;
    MI_CpuFill8(picked, 0, sizeof(picked));
    for (; i != count; i++) {
        u32 left = WorldTournamentPartyChoices_Filter(choices, filter);

        index = WorldTournamentPartyChoices_GetAvailable(choices, WorldTournamentParty_Random(rand) % left);
        WorldTournamentPartyChoices_Take(choices, filter, index);
        picked[i] = index;
    }
    for (j = 0; j < i; j++) {
        dest[j] = choices->choices[picked[j]].file;
    }
}

static void WorldTournamentParty_GetRentalFileRange(u32 tournament, u32 group, u16 *first, u16 *last) {
    int master;

    switch (tournament) {
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL:
    default:
        master = 0;
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER:
        master = 1;
        break;
    }
    *first = sRentalFiles[group][master][0];
    *last = sRentalFiles[group][master][1];
}

static u16 *WorldTournamentParty_CreateRentalFiles(u32 tournament, u32 group, HeapID heapId, u16 *count) {
    u16 first;
    u16 last;
    u16 n;
    u16 *files;
    int i;

    WorldTournamentParty_GetRentalFileRange(tournament, group, &first, &last);
    n = last - first + 1;
    files = GFL_HeapAllocate(heapId, n * sizeof(u16), TRUE, "wbt_party.c", 505);
    for (i = 0; i < n; i++) {
        files[i] = first + i;
    }
    *count = n;
    return files;
}

void WorldTournamentParty_PickFiles(u16 *dest, WorldTournamentPartyFilter *filter, HeapID heapId, u16 fileCount,
                                    const u16 *files, u32 arcId, u8 count, MATHRandContext32 *rand) {
    WorldTournamentPartyChoices *choices;

    OS_GetTick();
    choices = WorldTournamentPartyChoices_Load(heapId, arcId, fileCount, files);
    WorldTournamentPartyChoices_Pick(dest, choices, count, filter, rand, heapId);
    WorldTournamentPartyChoices_Free(choices);
    OS_GetTick();
}

static void WorldTournamentParty_MakeParty(WorldTournamentSystem *sys, PokemonParty *party, u32 id, u8 iv, u8 count,
                                           const u16 *species) {
    HeapID heapId = HEAPID_TAIL(sys->heapId);
    WorldTournamentPartyFilter *filter = WorldTournamentPartyFilter_Create(heapId, sys->tournament);
    u16 fileCount;
    u16 picked[6];
    u16 *files;
    BSubwayPokemon *pkms;
    int i;

    if (species != NULL) {
        for (i = 0; i < count; i++) {
            WorldTournamentPartyFilter_AddSpecies(filter, species[i]);
        }
    }
    MI_CpuFill8(picked, 0, sizeof(picked));
    switch (sys->rentalMode) {
    case WORLD_TOURNAMENT_RENTAL_MODE_FIRST_POOL:
    default:
        files = WorldTournamentParty_CreateRentalFiles(sys->tournament, 0, heapId, &fileCount);
        WorldTournamentParty_PickFiles(picked, filter, heapId, fileCount, files, 257, count, NULL);
        GFL_HeapFree(files);
        break;
    case WORLD_TOURNAMENT_RENTAL_MODE_SECOND_POOL:
        files = WorldTournamentParty_CreateRentalFiles(sys->tournament, 1, heapId, &fileCount);
        WorldTournamentParty_PickFiles(picked, filter, heapId, fileCount, files, 257, count, NULL);
        GFL_HeapFree(files);
        break;
    case WORLD_TOURNAMENT_RENTAL_MODE_MIXED_POOLS:
        files = WorldTournamentParty_CreateRentalFiles(sys->tournament, 1, heapId, &fileCount);
        WorldTournamentParty_PickFiles(picked, filter, heapId, fileCount, files, 257,
                                       WORLD_TOURNAMENT_RENTAL_MIXED_SECOND_POOL_COUNT, NULL);
        GFL_HeapFree(files);
        if (count > WORLD_TOURNAMENT_RENTAL_MIXED_SECOND_POOL_COUNT) {
            files = WorldTournamentParty_CreateRentalFiles(sys->tournament, 0, heapId, &fileCount);
            WorldTournamentParty_PickFiles(&picked[WORLD_TOURNAMENT_RENTAL_MIXED_SECOND_POOL_COUNT], filter, heapId,
                                           fileCount, files, 257,
                                           count - WORLD_TOURNAMENT_RENTAL_MIXED_SECOND_POOL_COUNT, NULL);
            GFL_HeapFree(files);
        }
        break;
    }
    WorldTournamentPartyFilter_Free(filter);
    pkms = GFL_HeapAllocate(HEAPID_TAIL(heapId), 6 * sizeof(BSubwayPokemon), FALSE, "wbt_party.c", 626);
    for (i = 0; i < count; i++) {
        BattleInst_MakeRomPokemon(&pkms[i], 257, picked[i], id, 0, iv, i, 0, heapId);
    }
    BattleInst_MakeParty(party, pkms, 50, count, heapId);
    GFL_HeapFree(pkms);
}

// Makes the rental party
void WorldTournamentParty_MakeRentalParty(WorldTournamentSystem *sys, u32 rentalMode, PlayerInfo *playerInfo,
                                          u16 placeName) {
    HeapID heapId;
    StringBuf *name;
    MessageData *messageData;
    PartyPkm *pkm;
    int i;

    WorldTournamentParty_MakeParty(sys, sys->initialParty, 41122, 20, 6, NULL);
    heapId = HEAPID_TAIL(sys->heapId);
    name = GFL_StringBufCreate(14, heapId);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_PARTY, heapId);
    if (messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, WorldTournamentParty_Text_Empty, name);
        GFL_MessageDataFree(messageData);
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        pkm = PokemonParty_GetPkm(sys->initialParty, i);
        PokemonParty_SetupMetData(pkm, 0, playerInfo, placeName, heapId);
        PokemonParty_SetParam(pkm, PKM_PARAM_OT_NAME, (u32)name);
        PokemonParty_SetParam(pkm, PKM_PARAM_OT_GENDER, 0);
        PokemonParty_SetParam(pkm, PKM_PARAM_ID, 41122);
    }
    GFL_StringBufFree(name);
}

// Makes the party of the player's opponent, without the species of the player's party
void WorldTournamentParty_MakeOpponentParty(WorldTournamentSystem *sys) {
    u32 count = WorldTournamentSystem_GetEntryCount(sys);
    int n = PokemonParty_GetPkmCount(sys->playerParty);
    u8 iv = WorldTournamentEntrant_GetIv(WorldTournamentBattle_GetOpponent(sys));
    u16 species[6];
    int i;

    MI_CpuFill8(species, 0, sizeof(species));
    for (i = 0; i < n; i++) {
        species[i] = PokemonParty_GetParam(PokemonParty_GetPkm(sys->playerParty, i), PKM_PARAM_SPECIES, NULL);
    }
    WorldTournamentParty_MakeParty(sys, sys->opponentParty, 12345, iv, count, species);
}
