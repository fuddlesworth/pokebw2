// The ROM names this file wbt_tool.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "constants/types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/save_data/save_data_world_tournament.h"
#include "tournament/world_tournament/world_tournament.h"

typedef struct {
    u16 name;
    u8 count;
    u32 battleMode;
} WorldTournamentBattleStyle;

static const u16 sTrainerArcs[] = { 248, 251, 254 };
static const u8 sDownloadedTrainerClasses[] = {
    2, 50, 24, 17, 52, 74, 57, 15, 3, 49, 25, 18, 46, 65, 62, 14, 27, 28, 70, 71, 4, 5, 35, 36, 51, 64, 66, 67, 48, 87,
};
static const WorldTournamentBattleStyle sBattleStyles[] = {
    { 0, 3, 0 },
    { 1, 4, 1 },
    { 2, 6, 2 },
    { 3, 4, 3 },
};

static int WorldTournamentStyle_GetIndex(int style);
static void WorldTournamentTournament_LoadWindowCounts(GameData *gameData, u16 *counts);
static BOOL WorldTournamentTournament_IsOpenByCounts(GameData *gameData, u32 tournament, u16 *counts);

void WorldTournamentTool_LoadTrainerName(HeapID heapId, u32 message, StringBuf *stringBuffer) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_TRAINER_NAMES, heapId);

    if (messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, message, stringBuffer);
        GFL_MessageDataFree(messageData);
    }
}

void WorldTournamentTool_LoadTrainerClassName(HeapID heapId, u32 message, StringBuf *stringBuffer) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_TRAINER_CLASS_NAMES, heapId);

    if (messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, message, stringBuffer);
        GFL_MessageDataFree(messageData);
    }
}

WorldTournamentTrainers *WorldTournamentTrainers_Load(HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_WBT_TOOL, HEAPID_TAIL(heapId));
    u32 size = GFL_ArcToolGetDataLength(handle, 0);
    WorldTournamentTrainers *trainers = GFL_HeapAllocate(heapId, size + 4, TRUE, "wbt_tool.c", 126);

    trainers->count = size / sizeof(WorldTournamentTrainer);
    GFL_ArcToolRead(handle, 0, trainers->trainers);
    GFL_ArcToolFree(handle);
    return trainers;
}

void WorldTournamentTrainers_Free(WorldTournamentTrainers *trainers) {
    GFL_HeapFree(trainers);
}

void WorldTournamentTrainers_Get(WorldTournamentTrainers *trainers, u32 index, WorldTournamentTrainer *dest) {
    *dest = trainers->trainers[index];
}

BOOL WorldTournamentTrainers_IsValid(WorldTournamentTrainers *trainers, u8 index) {
    if (index < trainers->count) {
        return TRUE;
    }
    return FALSE;
}

u16 WorldTournamentTrainers_GetObjCode(WorldTournamentTrainers *trainers, u8 index) {
    return trainers->trainers[index].objCode;
}

int WorldTournamentTrainers_GetRank(WorldTournamentTrainers *trainers, u8 index) {
    return trainers->trainers[index].rank;
}

// Meant to keep the style in range, but it can never change it
static int WorldTournamentStyle_GetIndex(int style) {
    if (style < WORLD_TOURNAMENT_STYLE_SINGLE && style > WORLD_TOURNAMENT_STYLE_ROTATION) {
        style = 0;
    }
    return style;
}

void WorldTournamentStyle_LoadName(int style, StringBuf *stringBuffer) {
    u16 message = sBattleStyles[WorldTournamentStyle_GetIndex(style)].name;
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_PARTY, HEAPID_FIELD_MAP);

    if (messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, message, stringBuffer);
        GFL_MessageDataFree(messageData);
    }
}

u8 WorldTournamentStyle_GetPokemonCount(int style) {
    return sBattleStyles[WorldTournamentStyle_GetIndex(style)].count;
}

u32 WorldTournamentStyle_GetBattleMode(int style) {
    return sBattleStyles[WorldTournamentStyle_GetIndex(style)].battleMode;
}

int WorldTournamentStyle_Clamp(int style) {
    return WorldTournamentStyle_GetIndex(style);
}

u8 WorldTournamentTool_GetPartyMainType(PokemonParty *party, u64 seed) {
    u8 counts[17];
    u8 types[17];
    MATHRandContext32 rand;
    PartyPkm *pkm;
    u32 i;
    u32 count;
    u32 type1;
    u32 type2;
    u8 max;
    u8 n;

    MI_CpuFill8(counts, 0, sizeof(counts));
    count = PokemonParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        pkm = PokemonParty_GetPkm(party, i);
        type1 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
        type2 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL);
        if (type1 != TYPE_NULL) {
            counts[type1]++;
        }
        if (type1 != type2 && type2 != TYPE_NULL) {
            counts[type2]++;
        }
    }
    max = 0;
    n = 0;
    MI_CpuFill8(types, 0, sizeof(types));
    for (i = 0; i < 17; i++) {
        if (counts[i] > max) {
            max = counts[i];
        }
    }
    for (i = 0; i < 17; i++) {
        if (counts[i] == max) {
            types[n] = i;
            n++;
        }
    }
    MATH_InitRand32(&rand, seed);
    return types[MATH_Rand32(&rand, n)];
}

static void WorldTournamentTournament_LoadWindowCounts(GameData *gameData, u16 *counts) {
    void *save = GameData_GetWorldTournamentSave(gameData);
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_TOURNAMENT_COUNT; i++) {
        counts[i] = WorldTournamentSave_GetCount(save, i);
    }
}

// Whether the tournament is open, by the save's counts of wins. The leaders' tournaments of the other regions open one
// after another
static BOOL WorldTournamentTournament_IsOpenByCounts(GameData *gameData, u32 tournament, u16 *counts) {
    EventWork *eventWork = GameData_GetEventWork(gameData);
    BOOL allLeaders = FALSE;
    BOOL throughHoenn = FALSE;
    BOOL throughJohto = FALSE;
    BOOL throughKanto = FALSE;

    if (counts[WORLD_TOURNAMENT_RECORD_UNOVA_LEADERS] != 0 && counts[WORLD_TOURNAMENT_RECORD_KANTO_LEADERS] != 0) {
        throughKanto = TRUE;
    }
    if (throughKanto && counts[WORLD_TOURNAMENT_RECORD_JOHTO_LEADERS] != 0) {
        throughJohto = TRUE;
    }
    if (throughJohto && counts[WORLD_TOURNAMENT_RECORD_HOENN_LEADERS] != 0) {
        throughHoenn = TRUE;
    }
    if (throughHoenn && counts[WORLD_TOURNAMENT_RECORD_SINNOH_LEADERS] != 0) {
        allLeaders = TRUE;
    }
    switch (tournament) {
    case WORLD_TOURNAMENT_TOURNAMENT_NONE:
        break;
    case WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS:
        return counts[WORLD_TOURNAMENT_RECORD_WORLD_LEADERS] >= 10;
    case WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT:
        return allLeaders;
    case WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED:
        return counts[WORLD_TOURNAMENT_RECORD_DRIFTVEIL] != 0;
    case WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST:
        return counts[WORLD_TOURNAMENT_RECORD_DRIFTVEIL] == 0;
    case WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL:
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL:
    case WORLD_TOURNAMENT_TOURNAMENT_MIX:
        return counts[WORLD_TOURNAMENT_RECORD_DRIFTVEIL] != 0;
    case WORLD_TOURNAMENT_TOURNAMENT_UNOVA_LEADERS:
        return EventWork_FlagGet(eventWork, 2400);
    case WORLD_TOURNAMENT_TOURNAMENT_KANTO_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_JOHTO_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_HOENN_LEADERS:
    case WORLD_TOURNAMENT_TOURNAMENT_SINNOH_LEADERS:
        return counts[WORLD_TOURNAMENT_RECORD_UNOVA_LEADERS] != 0;
    case WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER:
        return counts[WORLD_TOURNAMENT_RECORD_RENTAL] != 0 && allLeaders;
    case WORLD_TOURNAMENT_TOURNAMENT_MIX_MASTER:
        return counts[WORLD_TOURNAMENT_RECORD_MIX] != 0 && allLeaders;
    case WORLD_TOURNAMENT_TOURNAMENT_WORLD_LEADERS:
        return allLeaders;
    }
    return FALSE;
}

BOOL WorldTournamentTournament_IsOpen(GameData *gameData, u32 tournament) {
    u16 counts[30];

    WorldTournamentTournament_LoadWindowCounts(gameData, counts);
    return WorldTournamentTournament_IsOpenByCounts(gameData, tournament, counts);
}

BOOL WorldTournamentTournament_WouldOpen(GameData *gameData, u32 won, u32 tournament) {
    u16 counts[30];
    BOOL before;
    BOOL after;
    u32 record;

    WorldTournamentTournament_LoadWindowCounts(gameData, counts);
    before = WorldTournamentTournament_IsOpenByCounts(gameData, tournament, counts);
    record = WorldTournamentTournament_GetRecord(won, 0);
    if (record != WORLD_TOURNAMENT_RECORD_MAX) {
        counts[record]++;
    }
    after = WorldTournamentTournament_IsOpenByCounts(gameData, tournament, counts);
    if (before == FALSE && after != before) {
        return TRUE;
    }
    return FALSE;
}

u32 WorldTournamentTournament_GetRecord(u32 tournament, u32 type) {
    if (tournament != WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT) {
        type = GetPWTTournamentInfo(tournament)->record;
    }
    return type;
}

u32 WorldTournamentTournament_FromRecord(int record) {
    u32 i;

    if (record <= TYPE_DARK) {
        return WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT;
    }
    for (i = 0; i < NELEMS(PWT_TOURNAMENT_INFO); i++) {
        if (record == PWT_TOURNAMENT_INFO[i].record) {
            return i + 1;
        }
    }
    return WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL;
}

u32 WorldTournamentTournament_GetKind(u32 tournament) {
    return GetPWTTournamentInfo(tournament)->kind;
}

BOOL WorldTournamentTournament_IsInCategory(u32 tournament, u32 value) {
    const WorldTournamentTournamentInfo *info = GetPWTTournamentInfo(tournament);

    if (info->category == value) {
        return TRUE;
    }
    return FALSE;
}

u16 WorldTournamentTournament_GetTrainerArc(u32 tournament) {
    return sTrainerArcs[GetPWTTournamentInfo(tournament)->trainerArc];
}

u32 WorldTournamentTournament_GetBattlePoints(u32 tournament, int style) {
    int index = WorldTournamentStyle_GetIndex(style);

    return GetPWTTournamentInfo(tournament)->battlePoints[index];
}

u8 WorldTournamentTool_GetDownloadedTrainerClass(u32 index) {
    if (index >= NELEMS(sDownloadedTrainerClasses)) {
        index = 0;
    }
    return sDownloadedTrainerClasses[index];
}
