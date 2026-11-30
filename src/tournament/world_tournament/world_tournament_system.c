// The ROM names this file wbt_system.c.
#include "types.h"
#include "constants/moves.h"
#include "constants/regulations.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_party.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_make_match.h"

// Multipliers in quarters: the type chart holds only 0, 2, 4 and 8
enum {
    WORLD_TOURNAMENT_TYPE_DAMAGE_IMMUNE = 0,
    WORLD_TOURNAMENT_TYPE_DAMAGE_RESISTED = 2,
    WORLD_TOURNAMENT_TYPE_DAMAGE_NEUTRAL = 4,
    WORLD_TOURNAMENT_TYPE_DAMAGE_SUPER_EFFECTIVE = 8,
};

enum {
    WORLD_TOURNAMENT_TYPE_EFFECT_IMMUNE = 0,
    WORLD_TOURNAMENT_TYPE_EFFECT_RESISTED = 1,
    WORLD_TOURNAMENT_TYPE_EFFECT_NEUTRAL = 2,
    WORLD_TOURNAMENT_TYPE_EFFECT_SUPER_EFFECTIVE = 3,
};

enum {
    WORLD_TOURNAMENT_MATCH_TOP_RANKS = 0,
    WORLD_TOURNAMENT_MATCH_LARGE_RANK_WINDOW = 1,
    WORLD_TOURNAMENT_MATCH_SMALL_RANK_WINDOW = 2,
    WORLD_TOURNAMENT_MATCH_EQUAL_RANKS = 3,
    WORLD_TOURNAMENT_MATCH_UPSET = 4,
};

static void WorldTournamentEntrant_Init(WorldTournamentEntrant *entrant, HeapID heapId);
static void WorldTournamentEntrant_Free(WorldTournamentEntrant *entrant);
static void WorldTournamentMatch_Play(WorldTournamentMatch *match, MATHRandContext32 *rand,
                                      WorldTournamentEntrant *first, WorldTournamentEntrant *second);
static u8 WorldTournamentMatch_GetTypeEffectiveness(u32 attackType, u32 defenseType);

WorldTournamentSystem *WorldTournamentSystem_Create(HeapID heapId, BOOL clearOpponentSlots) {
    int i;
    WorldTournamentSystem *sys = GFL_HeapAllocate(heapId, sizeof(WorldTournamentSystem), TRUE, "wbt_system.c", 51);

    sys->heapId = heapId;
    sys->clearOpponentSlots = clearOpponentSlots;
    sys->tournament = WORLD_TOURNAMENT_TOURNAMENT_NONE;
    sys->style = WORLD_TOURNAMENT_STYLE_COUNT;
    sys->round = WORLD_TOURNAMENT_ROUND_NONE;
    sys->seed = ((u64)GFL_RandomMT() << 32) + GFL_RandomMT();
    MATH_InitRand32(&sys->rand, sys->seed);
    sys->season = GFL_RandomLC(4);
    for (i = 0; i < 8; i++) {
        WorldTournamentEntrant_Init(&sys->entrants[i], heapId);
    }
    sys->playerParty = PokemonParty_Create(sys->heapId);
    sys->opponentParty = PokemonParty_Create(sys->heapId);
    sys->initialParty = PokemonParty_Create(sys->heapId);
    sys->battleBoxParty = NULL;
    sys->trainers = WorldTournamentTrainers_Load(sys->heapId);
    return sys;
}

void WorldTournamentSystem_Free(WorldTournamentSystem *sys) {
    int i;

    WorldTournamentTrainers_Free(sys->trainers);
    GFL_HeapFree(sys->initialParty);
    GFL_HeapFree(sys->playerParty);
    GFL_HeapFree(sys->opponentParty);
    if (sys->battleBoxParty != NULL) {
        GFL_HeapFree(sys->battleBoxParty);
    }
    for (i = 0; i < 8; i++) {
        WorldTournamentEntrant_Free(&sys->entrants[i]);
    }
    GFL_HeapFree(sys);
}

void WorldTournamentSystem_SetTournament(WorldTournamentSystem *sys, u32 tournament) {
    sys->tournament = tournament;
}

u32 WorldTournamentSystem_GetTournament(WorldTournamentSystem *sys) {
    return sys->tournament;
}

void WorldTournamentSystem_SetStyle(WorldTournamentSystem *sys, u32 style) {
    sys->style = style;
}

u32 WorldTournamentSystem_GetStyle(WorldTournamentSystem *sys) {
    return sys->style;
}

void WorldTournamentSystem_SetType(WorldTournamentSystem *sys, u8 type) {
    sys->type = type;
}

u8 WorldTournamentSystem_GetType(WorldTournamentSystem *sys) {
    return sys->type;
}

void WorldTournamentSystem_SetCategory(WorldTournamentSystem *sys, u32 value) {
    sys->category = value;
}

u32 WorldTournamentSystem_GetCategory(WorldTournamentSystem *sys) {
    return sys->category;
}

void WorldTournamentSystem_SetRound(WorldTournamentSystem *sys, u32 round) {
    sys->round = round;
}

u32 WorldTournamentSystem_GetRound(WorldTournamentSystem *sys) {
    return sys->round;
}

u64 WorldTournamentSystem_GetSeed(WorldTournamentSystem *sys) {
    return sys->seed;
}

void WorldTournamentSystem_SetDownloadSlot(WorldTournamentSystem *sys, u8 value) {
    sys->downloadSlot = value;
}

u8 WorldTournamentSystem_GetDownloadSlot(WorldTournamentSystem *sys) {
    return sys->downloadSlot;
}

void WorldTournamentSystem_SetResultVar(WorldTournamentSystem *sys, u16 *var) {
    sys->resultVar = var;
}

u16 *WorldTournamentSystem_GetResultVar(WorldTournamentSystem *sys) {
    return sys->resultVar;
}

void WorldTournamentSystem_SetUseBattleBox(WorldTournamentSystem *sys, u8 value) {
    sys->useBattleBox = value;
}

void WorldTournamentSystem_SetPartyList(WorldTournamentSystem *sys, WorldTournamentPartyList *list) {
    sys->partyList = list;
}

WorldTournamentPartyList *WorldTournamentSystem_GetPartyList(WorldTournamentSystem *sys) {
    return sys->partyList;
}

void WorldTournamentSystem_SetRentalMode(WorldTournamentSystem *sys, u32 value) {
    sys->rentalMode = value;
}

WorldTournamentEntrant *WorldTournamentSystem_GetEntrant(WorldTournamentSystem *sys, u32 index) {
    return &sys->entrants[index];
}

// The player's entrant
WorldTournamentEntrant *WorldTournamentSystem_GetPlayerEntrant(WorldTournamentSystem *sys) {
    int i;

    for (i = 0; i < 8; i++) {
        if (sys->entrants[i].kind == WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER) {
            return &sys->entrants[i];
        }
    }
    return sys->entrants;
}

void WorldTournamentSystem_LoadTournamentName(WorldTournamentSystem *sys, u32 tournament, StringBuf *stringBuffer) {
    if (tournament == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED) {
        GFL_StringBufLoadFixedString(stringBuffer, sys->download.name, NELEMS(sys->download.name));
    } else {
        LoadPWTTournamentTypeText(sys->heapId, tournament, stringBuffer);
    }
}

PokemonParty *WorldTournamentSystem_GetPlayerParty(WorldTournamentSystem *sys) {
    return sys->playerParty;
}

PokemonParty *WorldTournamentSystem_GetOpponentParty(WorldTournamentSystem *sys) {
    return sys->opponentParty;
}

u32 WorldTournamentSystem_GetEntryCount(WorldTournamentSystem *sys) {
    return WorldTournamentStyle_GetPokemonCount(sys->style);
}

static void WorldTournamentEntrant_Init(WorldTournamentEntrant *entrant, HeapID heapId) {
    entrant->kind = WORLD_TOURNAMENT_ENTRANT_KIND_TABLE;
    entrant->gender = 0;
    entrant->rank = 1;
    entrant->hasSpecialPokemon = 0;
    entrant->type = 0;
    entrant->trainerId = 0;
    entrant->iv = 0;
    entrant->downloadedRound = 0;
    entrant->objCode = 0xe7;
    entrant->trainerClass = 0;
    entrant->aiBits = 1;
    entrant->name = GFL_StringBufCreate(16, heapId);
    entrant->className = GFL_StringBufCreate(0x16, heapId);
}

static void WorldTournamentEntrant_Free(WorldTournamentEntrant *entrant) {
    GFL_StringBufFree(entrant->name);
    GFL_StringBufFree(entrant->className);
}

u32 WorldTournamentEntrant_GetRank(WorldTournamentEntrant *entrant) {
    return entrant->rank;
}

u8 WorldTournamentEntrant_GetIv(WorldTournamentEntrant *entrant) {
    return entrant->iv;
}

u32 WorldTournamentEntrant_GetDownloadedRound(WorldTournamentEntrant *entrant) {
    return entrant->downloadedRound;
}

u8 WorldTournamentEntrant_GetTrainerId(WorldTournamentEntrant *entrant) {
    return entrant->trainerId;
}

u16 WorldTournamentEntrant_GetTrainerClass(WorldTournamentEntrant *entrant) {
    return entrant->trainerClass;
}

u32 WorldTournamentEntrant_GetKind(WorldTournamentEntrant *entrant) {
    return entrant->kind;
}

void WorldTournamentEntrant_GetName(const WorldTournamentEntrant *entrant, StringBuf *dest) {
    GFL_StringBufCopy(dest, entrant->name);
}

u32 WorldTournamentEntrant_HasSpecialPokemon(WorldTournamentEntrant *entrant) {
    return entrant->hasSpecialPokemon;
}

// Copies the Pokémon picked for the tournament into its parties
void WorldTournamentSystem_SetPickedParty(WorldTournamentSystem *sys, GameData *gameData) {
    PokemonParty *party = PokemonParty_Create(HEAPID_TAIL(sys->heapId));
    PokemonParty *src;
    PartyPkm *copy;
    HeapID heapId;
    u32 count;
    u32 n;
    u32 i;
    u8 slot;

    PokemonParty_Init(party);
    src = WorldTournamentMakeMatch_GetParty(sys, gameData);
    heapId = HEAPID_TAIL(sys->heapId);
    copy = GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), FALSE, "wbt_system.c", 468);
    n = 0;
    PokemonParty_ClearPkm(copy);
    count = WorldTournamentSystem_GetEntryCount(sys);
    if (WorldTournamentTournament_GetKind(sys->tournament) == WORLD_TOURNAMENT_TOURNAMENT_KIND_DOWNLOADED) {
        for (i = 0; i < NELEMS(sys->castSlots); i++) {
            if (sys->castSlots[i] != 0) {
                n++;
            }
        }
        count = n;
    }
    for (i = 0; i < count; i++) {
        slot = sys->castSlots[i];
        if (slot == 0) {
            slot = 1;
        }
        copyPartyPkm(PokemonParty_GetPkm(src, slot - 1), copy);
        PokemonParty_AddPkm(party, copy);
    }
    PokemonParty_Copy(party, sys->playerParty);
    PokemonParty_Copy(party, sys->initialParty);
    GFL_HeapFree(party);
    GFL_HeapFree(copy);
}

static const u8 sUnrestrictedRegulations[] = {
    REGULATION_WORLD_TOURNAMENT_UNRESTRICTED_SINGLE,
    REGULATION_WORLD_TOURNAMENT_UNRESTRICTED_DOUBLE,
    REGULATION_WORLD_TOURNAMENT_UNRESTRICTED_TRIPLE,
    REGULATION_WORLD_TOURNAMENT_UNRESTRICTED_ROTATION,
};
static const u8 sRestrictedRegulations[] = {
    REGULATION_WORLD_TOURNAMENT_RESTRICTED_SINGLE,
    REGULATION_WORLD_TOURNAMENT_RESTRICTED_DOUBLE,
    REGULATION_WORLD_TOURNAMENT_RESTRICTED_TRIPLE,
    REGULATION_WORLD_TOURNAMENT_RESTRICTED_ROTATION,
};

// The tournament's regulation, in arc 106
u8 WorldTournamentSystem_GetRegulationId(WorldTournamentSystem *sys) {
    const u8 *regulations;

    if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST) {
        return REGULATION_WORLD_TOURNAMENT_DRIFTVEIL_FIRST;
    }
    switch (WorldTournamentTournament_GetKind(sys->tournament)) {
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_UNRESTRICTED:
    case 3:
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_DOWNLOADED:
    default:
        regulations = sUnrestrictedRegulations;
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_RESTRICTED:
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_TYPE_EXPERT:
        regulations = sRestrictedRegulations;
        break;
    }
    return regulations[sys->style];
}

Regulation *WorldTournamentSystem_GetRegulation(WorldTournamentSystem *sys) {
    if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED) {
        WorldTournamentDownloadNetRules *downloaded = &sys->download.rules;
        int i;

        MI_CpuFill8(&sys->regulation, 0, sizeof(sys->regulation));
        sys->regulation.minCount = downloaded->minCount;
        sys->regulation.maxCount = downloaded->maxCount;
        sys->regulation.level = downloaded->level;
        sys->regulation.levelMode = downloaded->levelMode;
        sys->regulation.maxLevelTotal = downloaded->maxLevelTotal;
        sys->regulation.allowSameSpecies = downloaded->allowSameSpecies;
        sys->regulation.allowSameItem = downloaded->allowSameItem;
        for (i = 0; i < 0x52; i++) {
            sys->regulation.bannedSpecies[i] = downloaded->bannedSpecies[i];
        }
        for (i = 0; i < 0x4c; i++) {
            sys->regulation.bannedItems[i] = downloaded->bannedItems[i];
        }
        sys->regulation.battleType = downloaded->battleType;
    } else {
        PokemonRegulation_Load(WorldTournamentSystem_GetRegulationId(sys), &sys->regulation);
        if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST ||
            sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL) {
            sys->regulation.level = 25;
        }
    }
    return &sys->regulation;
}

RegulationExtraRule *WorldTournamentSystem_GetExtraRule(WorldTournamentSystem *sys) {
    u8 type = TYPE_NULL;
    u16 move = MOVE_NONE;

    switch (WorldTournamentTournament_GetKind(sys->tournament)) {
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_UNRESTRICTED:
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_RESTRICTED:
        move = MOVE_SKY_DROP;
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_TYPE_EXPERT:
        type = sys->type;
        move = MOVE_SKY_DROP;
        break;
    case 3:
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_KIND_DOWNLOADED:
        type = sys->download.rules.requiredType;
        move = sys->download.rules.bannedMove;
        break;
    }
    sys->extraRule.type = type;
    sys->extraRule.banMoves = FALSE;
    sys->extraRule.move = move;
    return &sys->extraRule;
}

// The score of a match, by how it was won and how the Trainers' types matched up
static const u8 sScores[5][3] = {
    { 3, 3, 4 }, { 0, 0, 0 }, { 1, 1, 1 }, { 2, 2, 4 }, { 3, 3, 4 },
};

// The opponent of each seat in the first round, and which match of the one before each seat's next opponent comes from
static const u32 sFirstOpponents[] = { 1, 0, 3, 2, 5, 4, 7, 6 };
static const u32 sSecondMatches[] = { 1, 1, 0, 0, 3, 3, 2, 2 };
static const u32 sThirdMatches[] = { 1, 1, 1, 1, 0, 0, 0, 0 };

// The seat of the player's opponent in the current round
u32 WorldTournamentSystem_GetOpponentSeat(WorldTournamentSystem *sys) {
    u8 firstWinners[4];
    u8 secondWinners[2];
    WorldTournamentMatch *matches;
    u32 player;
    u32 opponent;
    int i;
    int seat;

    matches = sys->matches;
    player = 0;
    opponent = 0;
    for (i = 0; i < 4; i++) {
        seat = i * 2 + (matches[i].firstWon == TRUE ? 0 : 1);
        firstWinners[i] = seat;
    }
    for (i = 0; i < 2; i++) {
        seat = i * 2 + (matches[i + 4].firstWon == TRUE ? 0 : 1);
        secondWinners[i] = firstWinners[seat];
    }
    for (i = 0; i < 8; i++) {
        if (sys->entrants[i].kind == WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER) {
            player = i;
            break;
        }
    }
    switch (WorldTournamentSystem_GetRound(sys)) {
    case WORLD_TOURNAMENT_ROUND_PREVIEW:
    case WORLD_TOURNAMENT_ROUND_FIRST:
        opponent = sFirstOpponents[player];
        break;
    case WORLD_TOURNAMENT_ROUND_SEMIFINAL:
        opponent = firstWinners[sSecondMatches[player]];
        break;
    case WORLD_TOURNAMENT_ROUND_FINAL:
        opponent = secondWinners[sThirdMatches[player]];
        break;
    case WORLD_TOURNAMENT_ROUND_COMPLETE:
        break;
    }
    return opponent;
}

static void WorldTournamentMatch_Play(WorldTournamentMatch *match, MATHRandContext32 *rand,
                                      WorldTournamentEntrant *first, WorldTournamentEntrant *second) {
    int firstRank = first->rank;
    int secondRank = second->rank;
    u8 firstEffect = WorldTournamentMatch_GetTypeEffectiveness(first->type, second->type);
    u8 secondEffect = WorldTournamentMatch_GetTypeEffectiveness(second->type, first->type);
    int kind;
    int sign;

    if (firstRank == secondRank) {
        if (firstEffect == secondEffect) {
            match->firstWon = MATH_Rand32(rand, 2) == 0;
        } else {
            match->firstWon = firstEffect > secondEffect;
            if (MATH_Rand32(rand, 10) >= 7) {
                match->firstWon = match->firstWon == FALSE;
            }
        }
    } else {
        match->firstWon = firstRank > secondRank;
    }
    if (first->kind == WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER) {
        match->firstWon = TRUE;
    } else if (second->kind == WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER) {
        match->firstWon = FALSE;
    }
    if (firstRank >= 4 && secondRank >= 4) {
        kind = WORLD_TOURNAMENT_MATCH_TOP_RANKS;
    } else if ((firstRank - secondRank >= 2 && match->firstWon == TRUE) ||
               (secondRank - firstRank >= 2 && match->firstWon == FALSE)) {
        kind = WORLD_TOURNAMENT_MATCH_LARGE_RANK_WINDOW;
    } else if ((firstRank - secondRank == 1 && match->firstWon == TRUE) ||
               (secondRank - firstRank == 1 && match->firstWon == FALSE)) {
        kind = WORLD_TOURNAMENT_MATCH_SMALL_RANK_WINDOW;
    } else {
        kind = firstRank == secondRank ? WORLD_TOURNAMENT_MATCH_EQUAL_RANKS : WORLD_TOURNAMENT_MATCH_UPSET;
    }
    if (firstEffect > secondEffect) {
        sign = -1;
    } else if (firstEffect < secondEffect) {
        sign = 1;
    } else {
        sign = 0;
    }
    if (match->firstWon == FALSE) {
        sign *= -1;
    }
    match->score = sScores[kind][sign + 1];
}

// Plays the first two rounds of the bracket
void WorldTournamentSystem_PlayFirstRounds(WorldTournamentSystem *sys, MATHRandContext32 *rand) {
    WorldTournamentEntrant *entrants[2];
    WorldTournamentMatch *match;
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        WorldTournamentMatch_Play(&sys->matches[i], rand, &sys->entrants[i * 2], &sys->entrants[i * 2 + 1]);
    }
    for (i = 0; i < 2; i++) {
        match = &sys->matches[i + 4];
        for (j = 0; j < 2; j++) {
            if (sys->matches[i * 2 + j].firstWon) {
                entrants[j] = &sys->entrants[i * 4 + j * 2];
            } else {
                entrants[j] = &sys->entrants[i * 4 + j * 2 + 1];
            }
        }
        WorldTournamentMatch_Play(match, rand, entrants[0], entrants[1]);
    }
}

// The type chart, in damage multiples of 4
// clang-format off
static const u8 sTypeChart[17][17] = {
    { 4, 4, 4, 4, 4, 2, 4, 0, 2, 4, 4, 4, 4, 4, 4, 4, 4 },
    { 8, 4, 2, 2, 4, 8, 2, 0, 8, 4, 4, 4, 4, 2, 8, 4, 8 },
    { 4, 8, 4, 4, 4, 2, 8, 4, 2, 4, 4, 8, 2, 4, 4, 4, 4 },
    { 4, 4, 4, 2, 2, 2, 4, 2, 0, 4, 4, 8, 4, 4, 4, 4, 4 },
    { 4, 4, 0, 8, 4, 8, 2, 4, 8, 8, 4, 2, 8, 4, 4, 4, 4 },
    { 4, 2, 8, 4, 2, 4, 8, 4, 2, 8, 4, 4, 4, 4, 8, 4, 4 },
    { 4, 2, 2, 2, 4, 4, 4, 2, 2, 2, 4, 8, 4, 8, 4, 4, 8 },
    { 0, 4, 4, 4, 4, 4, 4, 8, 2, 4, 4, 4, 4, 8, 4, 4, 2 },
    { 4, 4, 4, 4, 4, 8, 4, 4, 2, 2, 2, 4, 2, 4, 8, 4, 4 },
    { 4, 4, 4, 4, 4, 2, 8, 4, 8, 2, 2, 8, 4, 4, 8, 2, 4 },
    { 4, 4, 4, 4, 8, 8, 4, 4, 4, 8, 2, 2, 4, 4, 4, 2, 4 },
    { 4, 4, 2, 2, 8, 8, 2, 4, 2, 2, 8, 2, 4, 4, 4, 2, 4 },
    { 4, 4, 8, 4, 0, 4, 4, 4, 4, 4, 8, 2, 2, 4, 4, 2, 4 },
    { 4, 8, 4, 8, 4, 4, 4, 4, 2, 4, 4, 4, 4, 2, 4, 4, 0 },
    { 4, 4, 8, 4, 8, 4, 4, 4, 2, 2, 2, 8, 4, 4, 2, 8, 4 },
    { 4, 4, 4, 4, 4, 4, 4, 4, 2, 4, 4, 4, 4, 4, 4, 8, 4 },
    { 4, 2, 4, 4, 4, 4, 4, 8, 2, 4, 4, 4, 4, 8, 4, 4, 2 },
};

// clang-format on

// How well one type attacks another: 0 not at all, 1 not very well, 2 normally and 3 super effectively. Type 17 is
// no type
static u8 WorldTournamentMatch_GetTypeEffectiveness(u32 attackType, u32 defenseType) {
    if (attackType == TYPE_NULL || defenseType == TYPE_NULL) {
        return WORLD_TOURNAMENT_TYPE_EFFECT_NEUTRAL;
    }
    switch (sTypeChart[attackType][defenseType]) {
    case WORLD_TOURNAMENT_TYPE_DAMAGE_IMMUNE:
        return WORLD_TOURNAMENT_TYPE_EFFECT_IMMUNE;
    case WORLD_TOURNAMENT_TYPE_DAMAGE_RESISTED:
        return WORLD_TOURNAMENT_TYPE_EFFECT_RESISTED;
    case WORLD_TOURNAMENT_TYPE_DAMAGE_NEUTRAL:
        return WORLD_TOURNAMENT_TYPE_EFFECT_NEUTRAL;
    case WORLD_TOURNAMENT_TYPE_DAMAGE_SUPER_EFFECTIVE:
        return WORLD_TOURNAMENT_TYPE_EFFECT_SUPER_EFFECTIVE;
    }
    return WORLD_TOURNAMENT_TYPE_EFFECT_IMMUNE;
}
