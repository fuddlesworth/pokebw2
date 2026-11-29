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
} WbtBattleStyle;

static const u16 sTrainerArcs[] = { 248, 251, 254 };
static const u8 sDownloadedTrainerClasses[] = {
    2, 50, 24, 17, 52, 74, 57, 15, 3, 49, 25, 18, 46, 65, 62, 14, 27, 28, 70, 71, 4, 5, 35, 36, 51, 64, 66, 67, 48, 87,
};
static const WbtBattleStyle sBattleStyles[] = {
    { 0, 3, 0 },
    { 1, 4, 1 },
    { 2, 6, 2 },
    { 3, 4, 3 },
};

static int WbtStyle_GetIndex(int style);
static void WbtTournament_LoadWinCounts(GameData *gameData, u16 *counts);
static BOOL WbtTournament_IsOpenByCounts(GameData *gameData, u32 tournament, u16 *counts);

void WbtTool_LoadTrainerName(HeapID heapId, u32 message, StrBuf *stringBuffer) {
    MsgData *msgData =
        GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_TRAINER_NAMES, heapId);

    if (msgData != NULL) {
        GFL_MsgDataLoadStrbuf(msgData, message, stringBuffer);
        GFL_MsgDataFree(msgData);
    }
}

void WbtTool_LoadTrainerClassName(HeapID heapId, u32 message, StrBuf *stringBuffer) {
    MsgData *msgData =
        GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_TRAINER_CLASS_NAMES, heapId);

    if (msgData != NULL) {
        GFL_MsgDataLoadStrbuf(msgData, message, stringBuffer);
        GFL_MsgDataFree(msgData);
    }
}

WbtTrainers *WbtTrainers_Load(HeapID heapId) {
    ArcTool *handle = GFL_ArcSysCreateFileHandle(ARCID_WBT_TOOL, HEAPID_TAIL(heapId));
    u32 size = GFL_ArcToolGetDataLength(handle, 0);
    WbtTrainers *trainers = GFL_HeapAllocate(heapId, size + 4, TRUE, "wbt_tool.c", 126);

    trainers->count = size / sizeof(WbtTrainer);
    GFL_ArcToolRead(handle, 0, trainers->trainers);
    GFL_ArcToolFree(handle);
    return trainers;
}

void WbtTrainers_Free(WbtTrainers *trainers) {
    GFL_HeapFree(trainers);
}

void WbtTrainers_Get(WbtTrainers *trainers, u32 index, WbtTrainer *dest) {
    *dest = trainers->trainers[index];
}

BOOL WbtTrainers_IsValid(WbtTrainers *trainers, u8 index) {
    if (index < trainers->count) {
        return TRUE;
    }
    return FALSE;
}

u16 WbtTrainers_GetObjCode(WbtTrainers *trainers, u8 index) {
    return trainers->trainers[index].objCode;
}

int WbtTrainers_GetRank(WbtTrainers *trainers, u8 index) {
    return trainers->trainers[index].rank;
}

// Meant to keep the style in range, but it can never change it
static int WbtStyle_GetIndex(int style) {
    if (style < WBT_STYLE_SINGLE && style > WBT_STYLE_ROTATION) {
        style = 0;
    }
    return style;
}

void WbtStyle_LoadName(int style, StrBuf *stringBuffer) {
    u16 message = sBattleStyles[WbtStyle_GetIndex(style)].name;
    MsgData *msgData =
        GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_PARTY, HEAPID_FIELDMAP);

    if (msgData != NULL) {
        GFL_MsgDataLoadStrbuf(msgData, message, stringBuffer);
        GFL_MsgDataFree(msgData);
    }
}

u8 WbtStyle_GetPokemonCount(int style) {
    return sBattleStyles[WbtStyle_GetIndex(style)].count;
}

u32 WbtStyle_GetBattleMode(int style) {
    return sBattleStyles[WbtStyle_GetIndex(style)].battleMode;
}

int WbtStyle_Clamp(int style) {
    return WbtStyle_GetIndex(style);
}

u8 WbtTool_GetPartyMainType(PokeParty *party, u64 seed) {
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
    count = PokeParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        pkm = PokeParty_GetPkm(party, i);
        type1 = PokeParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
        type2 = PokeParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL);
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

static void WbtTournament_LoadWinCounts(GameData *gameData, u16 *counts) {
    void *save = GameData_GetWbtSave(gameData);
    int i;

    for (i = 0; i < WBT_TOURNAMENT_COUNT; i++) {
        counts[i] = WbtSave_GetCount(save, i);
    }
}

// Whether the tournament is open, by the save's counts of wins. The leaders' tournaments of the other regions open one
// after another
static BOOL WbtTournament_IsOpenByCounts(GameData *gameData, u32 tournament, u16 *counts) {
    EventWork *eventWork = GameData_GetEventWork(gameData);
    BOOL allLeaders = FALSE;
    BOOL throughHoenn = FALSE;
    BOOL throughJohto = FALSE;
    BOOL throughKanto = FALSE;

    if (counts[WBT_RECORD_UNOVA_LEADERS] != 0 && counts[WBT_RECORD_KANTO_LEADERS] != 0) {
        throughKanto = TRUE;
    }
    if (throughKanto && counts[WBT_RECORD_JOHTO_LEADERS] != 0) {
        throughJohto = TRUE;
    }
    if (throughJohto && counts[WBT_RECORD_HOENN_LEADERS] != 0) {
        throughHoenn = TRUE;
    }
    if (throughHoenn && counts[WBT_RECORD_SINNOH_LEADERS] != 0) {
        allLeaders = TRUE;
    }
    switch (tournament) {
    case WBT_TOURNAMENT_NONE:
        break;
    case WBT_TOURNAMENT_CHAMPIONS:
        return counts[WBT_RECORD_WORLD_LEADERS] >= 10;
    case WBT_TOURNAMENT_TYPE_EXPERT:
        return allLeaders;
    case WBT_TOURNAMENT_DOWNLOADED:
        return counts[WBT_RECORD_DRIFTVEIL] != 0;
    case WBT_TOURNAMENT_DRIFTVEIL_FIRST:
        return counts[WBT_RECORD_DRIFTVEIL] == 0;
    case WBT_TOURNAMENT_DRIFTVEIL:
    case WBT_TOURNAMENT_RENTAL:
    case WBT_TOURNAMENT_MIX:
        return counts[WBT_RECORD_DRIFTVEIL] != 0;
    case WBT_TOURNAMENT_UNOVA_LEADERS:
        return EventWork_FlagGet(eventWork, 2400);
    case WBT_TOURNAMENT_KANTO_LEADERS:
    case WBT_TOURNAMENT_JOHTO_LEADERS:
    case WBT_TOURNAMENT_HOENN_LEADERS:
    case WBT_TOURNAMENT_SINNOH_LEADERS:
        return counts[WBT_RECORD_UNOVA_LEADERS] != 0;
    case WBT_TOURNAMENT_RENTAL_MASTER:
        return counts[WBT_RECORD_RENTAL] != 0 && allLeaders;
    case WBT_TOURNAMENT_MIX_MASTER:
        return counts[WBT_RECORD_MIX] != 0 && allLeaders;
    case WBT_TOURNAMENT_WORLD_LEADERS:
        return allLeaders;
    }
    return FALSE;
}

BOOL WbtTournament_IsOpen(GameData *gameData, u32 tournament) {
    u16 counts[30];

    WbtTournament_LoadWinCounts(gameData, counts);
    return WbtTournament_IsOpenByCounts(gameData, tournament, counts);
}

BOOL WbtTournament_WouldOpen(GameData *gameData, u32 won, u32 tournament) {
    u16 counts[30];
    BOOL before;
    BOOL after;
    u32 record;

    WbtTournament_LoadWinCounts(gameData, counts);
    before = WbtTournament_IsOpenByCounts(gameData, tournament, counts);
    record = WbtTournament_GetRecord(won, 0);
    if (record != WBT_RECORD_MAX) {
        counts[record]++;
    }
    after = WbtTournament_IsOpenByCounts(gameData, tournament, counts);
    if (before == FALSE && after != before) {
        return TRUE;
    }
    return FALSE;
}

u32 WbtTournament_GetRecord(u32 tournament, u32 type) {
    if (tournament != WBT_TOURNAMENT_TYPE_EXPERT) {
        type = GetPWTTournamentInfo(tournament)->record;
    }
    return type;
}

u32 WbtTournament_FromRecord(int record) {
    u32 i;

    if (record <= TYPE_DARK) {
        return WBT_TOURNAMENT_TYPE_EXPERT;
    }
    for (i = 0; i < NELEMS(PWT_TOURNAMENT_INFO); i++) {
        if (record == PWT_TOURNAMENT_INFO[i].record) {
            return i + 1;
        }
    }
    return WBT_TOURNAMENT_DRIFTVEIL;
}

u32 WbtTournament_GetKind(u32 tournament) {
    return GetPWTTournamentInfo(tournament)->kind;
}

BOOL WbtTournament_IsInCategory(u32 tournament, u32 value) {
    const WbtTournamentInfo *info = GetPWTTournamentInfo(tournament);

    if (info->category == value) {
        return TRUE;
    }
    return FALSE;
}

u16 WbtTournament_GetTrainerArc(u32 tournament) {
    return sTrainerArcs[GetPWTTournamentInfo(tournament)->trainerArc];
}

u32 WbtTournament_GetBattlePoints(u32 tournament, int style) {
    int index = WbtStyle_GetIndex(style);

    return GetPWTTournamentInfo(tournament)->battlePoints[index];
}

u8 WbtTool_GetDownloadedTrainerClass(u32 index) {
    if (index >= NELEMS(sDownloadedTrainerClasses)) {
        index = 0;
    }
    return sDownloadedTrainerClasses[index];
}
