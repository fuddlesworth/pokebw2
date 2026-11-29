// The ROM names this file wbt_makematch.c.
#include "tournament/world_tournament/world_tournament_make_match.h"
#include "types.h"
#include "battle/facility/facility_tool.h"
#include "constants/pokemon.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_trainer_tool.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_world_tournament.h"
#include "tournament/world_tournament/world_tournament.h"

// wbt_makematch.c, named after the string the ROM keeps for its asserts (overlay 135, whose only file it is): the
// Pokémon World Tournament's entrance, which script plugin 6 drives. It picks the eight Trainers of a tournament,
// puts them into the bracket, and gives the party the player enters with and the screens that pick it

// What picks the Trainers: the table of all Trainers, and the tournament's rules
typedef struct {
    HeapID heapId;
    u32 tournament;
    u8 type;
    u16 trainerCount;
    WorldTournamentTrainer *trainers;
    u64 seed;
    // The seven Trainers of a downloaded tournament
    const WorldTournamentDownloadNetEntrantSlot *downloadSlots;
} WorldTournamentMatchParam;

typedef struct {
    const WorldTournamentMatchParam *param;
    MATHRandContext32 rand;
    // Per Trainer of the table: 0 when it isn't up for the pick, 1 when it is, 2 when it was picked
    u8 *status;
    // Per Trainer: 0 for an eligible, tracked, unbeaten Trainer; otherwise 1
    u8 *encountered;
} WorldTournamentMakeMatch;

// One of the eight Trainers picked: the number of its Trainer, which is in the table unless the kind says otherwise
typedef union {
    struct {
        u8 index;
        u8 kind;
    };
    u16 value;
} WorldTournamentBracketEntry;

// The slots of the save's downloaded tournaments; slot 0 is none
typedef enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_SLOT_FIRST = 1,
    WORLD_TOURNAMENT_DOWNLOAD_NET_SLOT_END = 4
} WorldTournamentDownloadNetSlot;

enum {
    WORLD_TOURNAMENT_STATUS_UNUSED,
    WORLD_TOURNAMENT_STATUS_CANDIDATE,
    WORLD_TOURNAMENT_STATUS_PICKED,
};

// What a slot of a downloaded tournament picks
enum {
    WORLD_TOURNAMENT_SLOT_FIRST_TEN,
    WORLD_TOURNAMENT_SLOT_SECOND_TEN,
    WORLD_TOURNAMENT_SLOT_DOWNLOADED,
    WORLD_TOURNAMENT_SLOT_NUMBER,
};

// Packed bracket entry: index 0, with the PLAYER kind in its high byte.
#define WORLD_TOURNAMENT_BRACKET_PLAYER_VALUE 0xff00

// The table entry whose displayed name comes from the player's rival-name save.
#define WORLD_TOURNAMENT_RIVAL_TRAINER_INDEX 0x37

// Any, for the count of Trainers the player has beaten
#define WORLD_TOURNAMENT_ANY 2

enum {
    WORLD_TOURNAMENT_KIND_TABLE,
    // The first of four kinds that stand for a Trainer of the downloaded tournament
    WORLD_TOURNAMENT_KIND_CAST_FIRST = 0xf1,
    WORLD_TOURNAMENT_KIND_CAST_LAST = 0xf4,
    WORLD_TOURNAMENT_KIND_PLAYER = 0xff,
};

static WorldTournamentMakeMatch *WorldTournamentMakeMatch_Create(HeapID heapId, WorldTournamentSave *record,
                                                                 const WorldTournamentMatchParam *param);
static void WorldTournamentMakeMatch_Free(WorldTournamentMakeMatch *m);
static void WorldTournamentMakeMatch_GetPicks(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static u32 WorldTournamentMakeMatch_CountCandidates(WorldTournamentMakeMatch *m, u32 status, u32 rank, u32 encountered);
static u32 WorldTournamentMakeMatch_FindCandidate(WorldTournamentMakeMatch *m, u32 rank, u32 encountered, u8 n);
static int WorldTournamentMakeMatch_PickRank(WorldTournamentMakeMatch *m, u32 rank, u8 count);
static BOOL WorldTournamentMakeMatch_IsEligible(const WorldTournamentMatchParam *param,
                                                WorldTournamentTrainer *trainer);
static void WorldTournamentMakeMatch_InitStatus(WorldTournamentMakeMatch *m, WorldTournamentSave *record);
static void WorldTournamentMakeMatch_PickDownloaded(const WorldTournamentDownloadNetEntrantSlot *slots,
                                                    WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickChampions(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickWorldLeaders(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickRegionalLeaders(WorldTournamentMakeMatch *m,
                                                         WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickDefault(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickFirstDriftveil(WorldTournamentMakeMatch *m,
                                                        WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickRental(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickMix(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickRentalMaster(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickMixMaster(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickTypeExpert(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_PickBracket(GameData *gameData, WorldTournamentMatchParam *param,
                                                 WorldTournamentBracketEntry *result);
static void WorldTournamentMakeMatch_ShuffleEntrants(MATHRandContext32 *rand, WorldTournamentEntrant **items,
                                                     u32 count);
static void WorldTournamentMakeMatch_PlaceEntrants(WorldTournamentEntrant *entrants, u64 seed, HeapID heapId);
static void WorldTournamentEntrant_Set(WorldTournamentEntrant *entrant, u32 kind, u32 trainerId, u8 gender, u8 rank,
                                       u8 iv, u8 downloadedRound, BOOL hasSpecialPokemon, u8 type, u16 objCode,
                                       u16 trainerClass, u8 aiBits);
static void WorldTournamentEntrant_SetFromTable(WorldTournamentSystem *sys, HeapID heapId,
                                                WorldTournamentEntrant *entrant, u32 index);
static void WorldTournamentEntrant_SetPlayer(WorldTournamentEntrant *entrant, WorldTournamentSystem *sys,
                                             GameData *gameData);
static void WorldTournamentEntrant_SetDownloaded(WorldTournamentEntrant *entrant,
                                                 const WorldTournamentDownloadedTrainer *trainer, u32 downloadedRound,
                                                 u8 rank);
static void WorldTournamentEntrant_SetTableForDownloaded(WorldTournamentEntrant *entrant, WorldTournamentSystem *sys,
                                                         u8 index, WorldTournamentDownloadedTrainer *trainer,
                                                         u32 downloadedRound, u32 rank);
static void WorldTournamentMakeMatch_SetEntrants(WorldTournamentSystem *sys, GameData *gameData,
                                                 WorldTournamentBracketEntry *result);
static BOOL WorldTournamentMakeMatch_IsDownloadValid(GameData *gameData, u32 slot);
static void WorldTournamentMakeMatch_ClearDownload(WorldTournamentSystem *sys);

static WorldTournamentMakeMatch *WorldTournamentMakeMatch_Create(HeapID heapId, WorldTournamentSave *record,
                                                                 const WorldTournamentMatchParam *param) {
    WorldTournamentMakeMatch *m =
        GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(WorldTournamentMakeMatch), FALSE, "wbt_makematch.c", 71);

    m->param = param;
    m->status = GFL_HeapAllocate(HEAPID_TAIL(heapId), param->trainerCount, FALSE, "wbt_makematch.c", 74);
    m->encountered = GFL_HeapAllocate(HEAPID_TAIL(heapId), param->trainerCount, FALSE, "wbt_makematch.c", 75);
    WorldTournamentMakeMatch_InitStatus(m, record);
    MATH_InitRand32(&m->rand, param->seed);
    return m;
}

static void WorldTournamentMakeMatch_Free(WorldTournamentMakeMatch *m) {
    GFL_HeapFree(m->status);
    GFL_HeapFree(m->encountered);
    GFL_HeapFree(m);
}

// Puts the picked Trainers after the player in the order of the table
static void WorldTournamentMakeMatch_GetPicks(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    u32 count;
    u32 i;

    count = 0;
    result[count++].value = WORLD_TOURNAMENT_BRACKET_PLAYER_VALUE;
    for (i = 0; i < m->param->trainerCount; i++) {
        if (m->status[i] == WORLD_TOURNAMENT_STATUS_PICKED && count < 8) {
            result[count].kind = WORLD_TOURNAMENT_KIND_TABLE;
            result[count].index = i;
            count++;
        }
    }
}

// How many Trainers of the rank have the status, and have or haven't been beaten by the player
static u32 WorldTournamentMakeMatch_CountCandidates(WorldTournamentMakeMatch *m, u32 status, u32 rank,
                                                    u32 encountered) {
    u32 count = 0;
    int i;

    for (i = 0; i < m->param->trainerCount; i++) {
        if (m->status[i] == status && (rank == 0 || rank == m->param->trainers[i].rank) &&
            (encountered == WORLD_TOURNAMENT_ANY || encountered == m->encountered[i])) {
            count++;
        }
    }
    return count;
}

// The nth candidate of the rank that has or hasn't been beaten by the player, or the number of Trainers
static u32 WorldTournamentMakeMatch_FindCandidate(WorldTournamentMakeMatch *m, u32 rank, u32 encountered, u8 n) {
    u32 left = n;
    u32 i;

    for (i = 0; i < m->param->trainerCount; i++) {
        if (m->status[i] == WORLD_TOURNAMENT_STATUS_CANDIDATE && (rank == 0 || rank == m->param->trainers[i].rank) &&
            (encountered == WORLD_TOURNAMENT_ANY || encountered == m->encountered[i])) {
            left--;
            if (left == 0) {
                return i;
            }
        }
    }
    return i;
}

// Picks count Trainers of the rank at random, the ones the player hasn't beaten first. Returns how many it
// couldn't pick
static int WorldTournamentMakeMatch_PickRank(WorldTournamentMakeMatch *m, u32 rank, u8 count) {
    u8 *status = m->status;
    u32 candidates =
        WorldTournamentMakeMatch_CountCandidates(m, WORLD_TOURNAMENT_STATUS_CANDIDATE, rank, WORLD_TOURNAMENT_ANY);
    u32 unbeaten = WorldTournamentMakeMatch_CountCandidates(m, WORLD_TOURNAMENT_STATUS_CANDIDATE, rank, 0);
    u32 remaining = count;
    int i;

    while (remaining != 0) {
        u32 pick;

        if (candidates == 1) {
            pick = WorldTournamentMakeMatch_FindCandidate(m, rank, WORLD_TOURNAMENT_ANY, 1);
        } else if (unbeaten == 0) {
            pick = WorldTournamentMakeMatch_FindCandidate(m, rank, WORLD_TOURNAMENT_ANY,
                                                          MATH_Rand32(&m->rand, candidates) + 1);
        } else if (unbeaten == 1) {
            pick = WorldTournamentMakeMatch_FindCandidate(m, rank, 0, 1);
        } else {
            pick = WorldTournamentMakeMatch_FindCandidate(m, rank, 0, MATH_Rand32(&m->rand, unbeaten) + 1);
        }
        status[pick] = WORLD_TOURNAMENT_STATUS_PICKED;
        candidates--;
        unbeaten = WorldTournamentMakeMatch_CountCandidates(m, WORLD_TOURNAMENT_STATUS_CANDIDATE, rank, 0);
        remaining--;
        if (candidates == 0 && remaining != 0) {
            return remaining;
        }
    }
    for (i = 0; i < m->param->trainerCount; i++) {
        if (status[i] == WORLD_TOURNAMENT_STATUS_CANDIDATE && (rank == 0 || rank == m->param->trainers[i].rank)) {
            status[i] = WORLD_TOURNAMENT_STATUS_UNUSED;
        }
    }
    return 0;
}

// Whether the tournament takes the Trainer
static BOOL WorldTournamentMakeMatch_IsEligible(const WorldTournamentMatchParam *param,
                                                WorldTournamentTrainer *trainer) {
    switch (param->tournament) {
    case WORLD_TOURNAMENT_TOURNAMENT_MIX:
        return trainer->inTournament14;
    case WORLD_TOURNAMENT_TOURNAMENT_MIX_MASTER:
        return trainer->inTournament15;
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL:
        return trainer->inTournament12;
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER:
        return trainer->inTournament13;
    case WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS:
    case WORLD_TOURNAMENT_TOURNAMENT_UNOVA_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_KANTO_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_JOHTO_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_HOENN_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_SINNOH_LEADERS:
        return trainer->tournament == param->tournament;
    case WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT:
        return trainer->expertType == param->type || trainer->expertType == TYPE_NULL;
    case WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL:
        return trainer->inTournament4;
    case WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST:
        return trainer->inTournament11;
    case WORLD_TOURNAMENT_TOURNAMENT_WORLD_LEADERS:
        return trainer->inTournament10;
    case WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED:
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentMakeMatch_InitStatus(WorldTournamentMakeMatch *m, WorldTournamentSave *record) {
    int i;

    MI_CpuFill8(m->status, WORLD_TOURNAMENT_STATUS_UNUSED, m->param->trainerCount);
    MI_CpuFill8(m->encountered, 1, m->param->trainerCount);
    for (i = 0; i < m->param->trainerCount; i++) {
        if (WorldTournamentMakeMatch_IsEligible(m->param, &m->param->trainers[i]) == TRUE) {
            m->status[i] = WORLD_TOURNAMENT_STATUS_CANDIDATE;
            if (i < 0x40 && !WorldTournamentSave_IsTrainerBeaten(record, i)) {
                m->encountered[i] = 0;
            }
        }
    }
}

// A downloaded tournament picks from the table ten Trainers at random and has seven slots, each a Trainer of the
// table, of the first or the second ten, or of the downloaded tournament, or by its number
static void WorldTournamentMakeMatch_PickDownloaded(const WorldTournamentDownloadNetEntrantSlot *slots,
                                                    WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    u8 order[10];
    int i = 0;
    int next = 0;
    int n;

    for (n = 0; n < 10; n++) {
        order[n] = n;
    }
    for (n = 10; n > 0; n--) {
        u8 j = GFL_RandomLCAlt(n);
        u8 tmp = order[n - 1];

        order[n - 1] = order[j];
        order[j] = tmp;
    }
    MI_CpuFill8(result, 0, 8 * sizeof(WorldTournamentBracketEntry));
    result[i++].value = WORLD_TOURNAMENT_BRACKET_PLAYER_VALUE;
    for (; i < 8; i++) {
        int slot = i - 1;

        switch (slots[slot].type) {
        case WORLD_TOURNAMENT_SLOT_FIRST_TEN:
        default:
            result[i].kind = WORLD_TOURNAMENT_KIND_TABLE;
            result[i].index = 0x44 + order[next++];
            break;
        case WORLD_TOURNAMENT_SLOT_SECOND_TEN:
            result[i].kind = WORLD_TOURNAMENT_KIND_TABLE;
            result[i].index = 0x4e + order[next++];
            break;
        case WORLD_TOURNAMENT_SLOT_NUMBER:
            result[i].kind = WORLD_TOURNAMENT_KIND_TABLE;
            result[i].index = slots[slot].index;
            break;
        case WORLD_TOURNAMENT_SLOT_DOWNLOADED:
            result[i].kind = WORLD_TOURNAMENT_KIND_CAST_FIRST + slot;
            result[i].index = slots[slot].index;
            break;
        }
    }
}

// Tournament 1 takes its Trainers in the order of the table
static void WorldTournamentMakeMatch_PickChampions(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    int i;
    int count;

    MI_CpuFill8(result, 0, 8 * sizeof(WorldTournamentBracketEntry));
    count = 0;
    result[count++].value = WORLD_TOURNAMENT_BRACKET_PLAYER_VALUE;
    for (i = 0; i < m->param->trainerCount; i++) {
        if (m->param->trainers[i].tournament == WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS) {
            result[count].kind = WORLD_TOURNAMENT_KIND_TABLE;
            result[count].index = i;
            count++;
            if (count >= 8) {
                break;
            }
        }
    }
}

// Tournament 10
static void WorldTournamentMakeMatch_PickWorldLeaders(WorldTournamentMakeMatch *m,
                                                      WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 7);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournaments 5 to 9
static void WorldTournamentMakeMatch_PickRegionalLeaders(WorldTournamentMakeMatch *m,
                                                         WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 7);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournaments 0 and 4
static void WorldTournamentMakeMatch_PickDefault(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 2);
    WorldTournamentMakeMatch_PickRank(m, 2, 1);
    WorldTournamentMakeMatch_PickRank(m, 1, 4);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournament 11
static void WorldTournamentMakeMatch_PickFirstDriftveil(WorldTournamentMakeMatch *m,
                                                        WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 5, 1);
    WorldTournamentMakeMatch_PickRank(m, 4, 1);
    WorldTournamentMakeMatch_PickRank(m, 3, 1);
    WorldTournamentMakeMatch_PickRank(m, 1, 4);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournament 12
static void WorldTournamentMakeMatch_PickRental(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 2);
    WorldTournamentMakeMatch_PickRank(m, 2, 2);
    WorldTournamentMakeMatch_PickRank(m, 1, 3);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournament 14
static void WorldTournamentMakeMatch_PickMix(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 2);
    WorldTournamentMakeMatch_PickRank(m, 2, 2);
    WorldTournamentMakeMatch_PickRank(m, 1, 3);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournament 13
static void WorldTournamentMakeMatch_PickRentalMaster(WorldTournamentMakeMatch *m,
                                                      WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 7);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Tournament 15
static void WorldTournamentMakeMatch_PickMixMaster(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch_PickRank(m, 3, 7);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// The Type Expert Tournament takes as many Trainers of each rank as there are
static void WorldTournamentMakeMatch_PickTypeExpert(WorldTournamentMakeMatch *m, WorldTournamentBracketEntry *result) {
    u32 rank3 = WorldTournamentMakeMatch_CountCandidates(m, WORLD_TOURNAMENT_STATUS_CANDIDATE, 3, WORLD_TOURNAMENT_ANY);
    u32 rank2;

    WorldTournamentMakeMatch_PickRank(m, 3, rank3);
    rank2 = WorldTournamentMakeMatch_CountCandidates(m, WORLD_TOURNAMENT_STATUS_CANDIDATE, 2, WORLD_TOURNAMENT_ANY);
    WorldTournamentMakeMatch_PickRank(m, 2, rank2);
    WorldTournamentMakeMatch_PickRank(m, 1, 7 - rank3 - rank2);
    WorldTournamentMakeMatch_GetPicks(m, result);
}

// Picks the eight Trainers of the tournament, the player first
static void WorldTournamentMakeMatch_PickBracket(GameData *gameData, WorldTournamentMatchParam *param,
                                                 WorldTournamentBracketEntry *result) {
    WorldTournamentMakeMatch *m =
        WorldTournamentMakeMatch_Create(param->heapId, GameData_GetWorldTournamentSave(gameData), param);

    switch (param->tournament) {
    default:
        WorldTournamentMakeMatch_PickDefault(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS:
        WorldTournamentMakeMatch_PickChampions(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT:
        WorldTournamentMakeMatch_PickTypeExpert(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_UNOVA_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_KANTO_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_JOHTO_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_HOENN_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_SINNOH_LEADERS:
        WorldTournamentMakeMatch_PickRegionalLeaders(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_WORLD_LEADERS:
        WorldTournamentMakeMatch_PickWorldLeaders(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST:
        WorldTournamentMakeMatch_PickFirstDriftveil(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_MIX:
        WorldTournamentMakeMatch_PickMix(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_MIX_MASTER:
        WorldTournamentMakeMatch_PickMixMaster(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL:
        WorldTournamentMakeMatch_PickRental(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER:
        WorldTournamentMakeMatch_PickRentalMaster(m, result);
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED:
        WorldTournamentMakeMatch_PickDownloaded(param->downloadSlots, m, result);
        break;
    }
    WorldTournamentMakeMatch_Free(m);
}

// Shuffles the items
static void WorldTournamentMakeMatch_ShuffleEntrants(MATHRandContext32 *rand, WorldTournamentEntrant **items,
                                                     u32 count) {
    while (count != 0) {
        u32 j = MATH_Rand32(rand, count);
        WorldTournamentEntrant *tmp;

        count--;
        tmp = items[count];
        items[count] = items[j];
        items[j] = tmp;
    }
}

// Where the highest ranks of the eight sit, by the player's place in the bracket
static const u8 sFirstPlace[8] = { 4, 4, 4, 4, 0, 0, 0, 0 };
static const u8 sSecondPlace[8] = { 2, 2, 0, 0, 6, 6, 4, 4 };
static const u8 sThirdPlace[8] = { 1, 0, 3, 2, 5, 4, 7, 6 };

static inline void WorldTournamentMakeMatch_SwapEntrants(WorldTournamentEntrant **items, u32 a, u32 b) {
    WorldTournamentEntrant *tmp = items[a];

    items[a] = items[b];
    items[b] = tmp;
}

// Puts the eight Trainers into the bracket's places: the player at random, the best two of the others as far from
// the player as they can be, and the rest at random
static void WorldTournamentMakeMatch_PlaceEntrants(WorldTournamentEntrant *entrants, u64 seed, HeapID heapId) {
    WorldTournamentEntrant *others[8];
    WorldTournamentEntrant *places[8];
    MATHRandContext32 rand;
    WorldTournamentEntrant *copy;
    int playerPlace;
    int i;
    int j;
    int next;

    MATH_InitRand32(&rand, seed);
    MI_CpuFill8(others, 0, sizeof(others));
    MI_CpuFill8(places, 0, sizeof(places));
    for (i = 0; i < 8; i++) {
        others[i] = &entrants[i];
    }
    WorldTournamentMakeMatch_ShuffleEntrants(&rand, others, 8);
    playerPlace = 8 - 9;
    for (i = 0; i < 8; i++) {
        if (WorldTournamentEntrant_GetKind(others[i]) == WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER) {
            places[i] = others[i];
            playerPlace = i;
            for (; i < 7; i++) {
                others[i] = others[i + 1];
            }
            break;
        }
    }
    others[7] = NULL;
    for (j = 0; j < 6; j++) {
        for (i = j + 1; i < 7; i++) {
            if (WorldTournamentEntrant_GetRank(others[j]) < WorldTournamentEntrant_GetRank(others[i])) {
                WorldTournamentMakeMatch_SwapEntrants(others, j, i);
            }
        }
    }
    places[(u8)(sFirstPlace[playerPlace] + MATH_Rand32(&rand, 4))] = others[0];
    places[(u8)(sSecondPlace[playerPlace] + MATH_Rand32(&rand, 2))] = others[1];
    places[sThirdPlace[playerPlace]] = others[2];
    WorldTournamentMakeMatch_ShuffleEntrants(&rand, &others[3], 4);
    for (next = 3, i = 0; i < 8; i++) {
        if (places[i] == NULL) {
            places[i] = others[next];
            next++;
            if (next >= 7) {
                break;
            }
        }
    }
    copy = GFL_HeapAllocate(HEAPID_TAIL(heapId), 8 * sizeof(WorldTournamentEntrant), FALSE, "wbt_makematch.c", 738);
    for (i = 0; i < 8; i++) {
        copy[i] = *places[i];
    }
    MIi_CpuCopy32(copy, entrants, 8 * sizeof(WorldTournamentEntrant));
    GFL_HeapFree(copy);
}

static void WorldTournamentEntrant_Set(WorldTournamentEntrant *entrant, u32 kind, u32 trainerId, u8 gender, u8 rank,
                                       u8 iv, u8 downloadedRound, BOOL hasSpecialPokemon, u8 type, u16 objCode,
                                       u16 trainerClass, u8 aiBits) {
    entrant->kind = kind;
    entrant->trainerId = trainerId;
    entrant->gender = gender;
    entrant->rank = rank;
    entrant->iv = iv;
    entrant->downloadedRound = downloadedRound;
    entrant->hasSpecialPokemon = hasSpecialPokemon;
    entrant->type = type;
    entrant->objCode = objCode;
    entrant->trainerClass = trainerClass;
    entrant->aiBits = aiBits;
}

// A Trainer of the table
static void WorldTournamentEntrant_SetFromTable(WorldTournamentSystem *sys, HeapID heapId,
                                                WorldTournamentEntrant *entrant, u32 index) {
    WorldTournamentTrainer trainer;

    WorldTournamentTrainers_Get(sys->trainers, index, &trainer);
    WorldTournamentEntrant_Set(entrant, WORLD_TOURNAMENT_ENTRANT_KIND_TABLE, index, trainer.gender, trainer.rank,
                               trainer.iv, 0, trainer.specialPokemon != 0, trainer.type, trainer.objCode,
                               trainer.trainerClass, 15);
    WorldTournamentTool_LoadTrainerName(heapId, index, entrant->name);
}

static void WorldTournamentEntrant_SetPlayer(WorldTournamentEntrant *entrant, WorldTournamentSystem *sys,
                                             GameData *gameData) {
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    void *worldTournamentSave = GameData_GetWorldTournamentSave(gameData);
    u16 objCode = 0xe7;
    u8 playerTrainerClass = 0;
    u8 gender = getTrainerGender(playerInfo);
    u8 rank = 3;

    if (WorldTournamentSave_GetCount(worldTournamentSave, WORLD_TOURNAMENT_RECORD_CHAMPIONS)) {
        rank = 4;
    }
    if (gender == GENDER_FEMALE) {
        objCode = 0xf0;
        playerTrainerClass = 1;
    }
    WorldTournamentEntrant_Set(entrant, WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER, 0, gender, rank, 0, 0, FALSE,
                               WorldTournamentTool_GetPartyMainType(sys->playerParty, sys->seed), objCode,
                               playerTrainerClass, 1);
    textCopy(playerInfo->name, entrant->name);
}

// A Trainer of a downloaded tournament
static void WorldTournamentEntrant_SetDownloaded(WorldTournamentEntrant *entrant,
                                                 const WorldTournamentDownloadedTrainer *trainer, u32 downloadedRound,
                                                 u8 rank) {
    u32 trainerClass = WorldTournamentTool_GetDownloadedTrainerClass(trainer->classIndex);
    u32 objCode = BattleInst_GetTrainerClassObjCode(trainerClass);

    WorldTournamentEntrant_Set(entrant, WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED, 0, TrainerClass_GetSex(trainerClass),
                               rank, 0, downloadedRound, FALSE, TYPE_NULL, objCode, trainerClass, trainer->aiBits);
    GFL_StringBufLoadFixedString(entrant->name, trainer->name, 14);
    GFL_StringBufLoadFixedString(entrant->className, trainer->className, 22);
}

// A Trainer of the table that a downloaded tournament uses in place of one of its own; the original takes the
// downloaded Trainer and a rank too, and does nothing with them
static void WorldTournamentEntrant_SetTableForDownloaded(WorldTournamentEntrant *entrant, WorldTournamentSystem *sys,
                                                         u8 index, WorldTournamentDownloadedTrainer *trainer,
                                                         u32 downloadedRound, u32 rank) {
    WorldTournamentTrainer table;

    WorldTournamentTrainers_Get(sys->trainers, index, &table);
    WorldTournamentEntrant_Set(entrant, WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED_TABLE, index, table.gender, table.rank,
                               table.iv, downloadedRound, FALSE, table.type, table.objCode, table.trainerClass, 15);
    WorldTournamentTool_LoadTrainerName(sys->heapId, index, entrant->name);
}

// Fills in the eight Trainers from the picks
static void WorldTournamentMakeMatch_SetEntrants(WorldTournamentSystem *sys, GameData *gameData,
                                                 WorldTournamentBracketEntry *result) {
    int i;
    int rankIndex = 0;

    for (i = 0; i < 8; i++) {
        WorldTournamentEntrant *entrant = &sys->entrants[i];
        WorldTournamentDownloadedTrainer *trainer;
        u8 slot;

        switch (result[i].kind) {
        case WORLD_TOURNAMENT_KIND_PLAYER:
            WorldTournamentEntrant_SetPlayer(entrant, sys, gameData);
            WorldTournamentTool_LoadTrainerClassName(sys->heapId, entrant->trainerId, entrant->className);
            break;
        case WORLD_TOURNAMENT_KIND_CAST_FIRST:
        case WORLD_TOURNAMENT_KIND_CAST_FIRST + 1:
        case WORLD_TOURNAMENT_KIND_CAST_FIRST + 2:
        case WORLD_TOURNAMENT_KIND_CAST_LAST:
            slot = result[i].kind - WORLD_TOURNAMENT_KIND_CAST_FIRST;
            trainer = &sys->download.trainers[slot];
            if (result[i].index == 0) {
                WorldTournamentEntrant_SetDownloaded(entrant, trainer,
                                                     result[i].kind - WORLD_TOURNAMENT_KIND_CAST_FIRST, 3);
            } else {
                u8 index = result[i].index - 1;

                WorldTournamentEntrant_SetTableForDownloaded(entrant, sys, index, trainer,
                                                             result[i].kind - WORLD_TOURNAMENT_KIND_CAST_FIRST, 3);
                WorldTournamentTool_LoadTrainerClassName(sys->heapId, index, entrant->className);
            }
            break;
        default:
            WorldTournamentEntrant_SetFromTable(sys, sys->heapId, entrant, result[i].index);
            // The rival's number in the table, whose name the player chose
            if (result[i].index == WORLD_TOURNAMENT_RIVAL_TRAINER_INDEX) {
                GFL_StringBufLoadString(entrant->name,
                                        getPtrToRivalName(getHollow_RivalData(GameData_GetSaveControl(gameData))));
            }
            WorldTournamentTool_LoadTrainerClassName(sys->heapId, entrant->trainerId, entrant->className);
            break;
        }
        if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED &&
            entrant->kind != WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER) {
            entrant->rank = sys->download.entrantSlots[rankIndex].rank;
            rankIndex++;
        }
        switch (sys->tournament) {
        case WORLD_TOURNAMENT_TOURNAMENT_RENTAL:
        case WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER:
        case WORLD_TOURNAMENT_TOURNAMENT_MIX:
        case WORLD_TOURNAMENT_TOURNAMENT_MIX_MASTER:
            entrant->type = TYPE_NULL;
            break;
        }
    }
}

void WorldTournamentMakeMatch_Make(WorldTournamentSystem *sys, GameData *gameData) {
    WorldTournamentBracketEntry result[8];
    WorldTournamentMatchParam param;

    MI_CpuFill8(&param, 0, sizeof(WorldTournamentMatchParam));
    param.heapId = sys->heapId;
    param.tournament = sys->tournament;
    param.type = sys->type;
    param.trainerCount = sys->trainers->count;
    param.trainers = sys->trainers->trainers;
    param.seed = sys->seed;
    param.downloadSlots = NULL;
    if (sys->downloadValid != 0) {
        param.downloadSlots = sys->download.entrantSlots;
    }
    WorldTournamentMakeMatch_PickBracket(gameData, &param, result);
    WorldTournamentMakeMatch_SetEntrants(sys, gameData, result);
    WorldTournamentMakeMatch_PlaceEntrants(sys->entrants, sys->seed, sys->heapId);
}

u8 WorldTournamentMakeMatch_GetBattlePoints(WorldTournamentSystem *sys) {
    if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS ||
        sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_WORLD_LEADERS) {
        u8 total;
        int i;

        for (i = 0, total = 0; i < 3; i++) {
            total += sys->roundRemaining[i];
        }
        return total;
    }
    return WorldTournamentTournament_GetBattlePoints(sys->tournament, sys->style);
}

// Whether the downloaded tournament of the slot is in the save and its checksum holds
static BOOL WorldTournamentMakeMatch_IsDownloadValid(GameData *gameData, u32 slot) {
    SaveControl *save;
    u32 block;
    BOOL valid;

    block = slot + 0x10;
    valid = FALSE;
    save = GameData_GetSaveControl(gameData);

    if (SaveControl_OpenExtraBlock(save, block, HEAPID_GAME_EVENT) == TRUE) {
        valid = WorldTournamentDownloadNetData_IsCRCValid(getAddressOfExtraSaveBlk(save, block, 0));
    }
    freeIntermediateSaveExtraBlksAfterLoad(save, block);
    return valid;
}

// How many downloaded tournaments are in the save
u32 WorldTournamentMakeMatch_CountDownloads(WorldTournamentSystem *sys, GameData *gameData) {
    u32 count;
    WorldTournamentDownloadNetSlot slot;

    for (slot = WORLD_TOURNAMENT_DOWNLOAD_NET_SLOT_FIRST, count = 0; slot < WORLD_TOURNAMENT_DOWNLOAD_NET_SLOT_END;
         slot++) {
        if (WorldTournamentMakeMatch_IsDownloadValid(gameData, slot) == TRUE) {
            count++;
        }
    }
    return count;
}

static void WorldTournamentMakeMatch_ClearDownload(WorldTournamentSystem *sys) {
    MIi_CpuClear32(0, &sys->download, sizeof(sys->download));
    sys->downloadValid = FALSE;
}

// Loads the downloaded tournament that the slot of the system picked
void WorldTournamentMakeMatch_LoadDownload(WorldTournamentSystem *sys, GameData *gameData) {
    u32 slot;
    u32 block;
    BOOL valid;
    SaveControl *save;
    void *data;

    slot = sys->downloadSlot;
    valid = FALSE;
    if (slot == 0) {
        WorldTournamentMakeMatch_ClearDownload(sys);
        return;
    }
    block = slot + 0x10;
    save = GameData_GetSaveControl(gameData);
    if (SaveControl_OpenExtraBlock(save, block, HEAPID_GAME_EVENT) == TRUE) {
        data = getAddressOfExtraSaveBlk(save, block, 0);
        valid = WorldTournamentDownloadNetData_IsCRCValid(data);
    }
    if (valid) {
        MIi_CpuCopy32(data, &sys->download, sizeof(sys->download));
        sys->style = WorldTournamentStyle_Clamp(sys->download.rules.battleType);
    } else {
        MIi_CpuClear32(0, &sys->download, sizeof(sys->download));
    }
    freeIntermediateSaveExtraBlksAfterLoad(save, block);
    sys->downloadValid = valid;
}

void WorldTournamentMakeMatch_ReadPick(WorldTournamentSystem *sys, PokemonListParam *param) {
    MI_CpuCopy8(param->picked, sys->castSlots, sizeof(sys->castSlots));
    sys->listIndex = param->index;
    sys->listResult = param->result;
    if (sys->listResult != PARTY_LIST_RESULT_DONE || sys->listIndex == PARTY_LIST_CURSOR_CANCEL ||
        sys->listIndex == PARTY_LIST_CURSOR_CLOSE) {
        *sys->resultVar = 0;
    } else {
        *sys->resultVar = 1;
    }
}

PokemonParty *WorldTournamentMakeMatch_GetParty(WorldTournamentSystem *sys, GameData *gameData) {
    if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_RENTAL ||
        sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER) {
        return sys->initialParty;
    }
    if (sys->useBattleBox == 0) {
        return GameData_GetParty(gameData);
    }
    return sys->battleBoxParty;
}

void WorldTournamentMakeMatch_LoadBattleBoxParty(WorldTournamentSystem *sys, GameData *gameData) {
    BattleBoxSave *battleBox = getBattleBox(GameData_GetSaveControl(gameData));

    if (BattleBoxSave_HasPkm(battleBox)) {
        sys->battleBoxParty = convertBoxedPokemonSetToParty(battleBox, sys->heapId);
    }
}

void WorldTournamentMakeMatch_SetupPokemonList(WorldTournamentSystem *sys, GameData *gameData,
                                               PokemonListParam *param) {
    int mode;

    PokemonListParam_Setup(param, gameData, PARTY_LIST_MODE_BATTLE_TEAM_CANCEL,
                           WorldTournamentMakeMatch_GetParty(sys, gameData));
    switch (sys->style) {
    case WORLD_TOURNAMENT_STYLE_SINGLE:
    default:
        mode = 0;
        break;
    case WORLD_TOURNAMENT_STYLE_DOUBLE:
        mode = 1;
        break;
    case WORLD_TOURNAMENT_STYLE_TRIPLE:
        mode = 3;
        break;
    case WORLD_TOURNAMENT_STYLE_ROTATION:
        mode = 4;
        break;
    }
    param->regulation = WorldTournamentSystem_GetRegulation(sys);
    param->extraRule = WorldTournamentSystem_GetExtraRule(sys);
    param->unk48 = mode;
}

void WorldTournamentMakeMatch_SetupPokemonStatus(WorldTournamentSystem *sys, GameData *gameData,
                                                 PokemonStatusParam *param) {
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);
    PokemonParty *party;

    MIi_CpuClear32(0, param, sizeof(PokemonStatusParam));
    party = WorldTournamentMakeMatch_GetParty(sys, gameData);
    param->party = party;
    param->dataType = PSTATUS_DATA_PARTY;
    param->partyCount = PokemonParty_GetPkmCount(party);
    param->mode = PSTATUS_MODE_NORMAL;
    param->page = 0;
    param->gameData = gameData;
    param->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
}
