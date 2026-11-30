// The ROM names this file pokewood_system.c.
#include "types.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/regulations.h"
#include "constants/types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "pokestar/pokestar_system.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"

// The regulation of the movies' battles, in arc 106
#define POKESTAR_REGULATION REGULATION_SINGLE
// The movies of a series, until POKESTAR_SERIES_END, and the medal for making them all
#define SERIES_COUNT 13
#define POKESTAR_SERIES_END 0xff

typedef struct {
    u8 movies[5];
    u8 medal;
} PokestarSeries;

// What PokestarSystem_AddGradePoints adds for each result
static s32 sAmounts[] = { 1, 3, 15 };
// The change to the cast's Pokéstar fame for each result
static s32 sFameChanges[] = { -50, 25, 255 };

PokestarSystem *PokestarSystem_Create(HeapID heapId) {
    PokestarSystem *sys = GFL_HeapAllocate(heapId, sizeof(PokestarSystem), TRUE, "pokewood_system.c", 51);

    sys->heapId = heapId;
    sys->pokestarBlk = GFL_HeapAllocate(heapId, getSizeOfPokestarBlock(), TRUE, "pokewood_system.c", 55);
    return sys;
}

void PokestarSystem_Free(PokestarSystem *sys) {
    GFL_HeapFree(sys->pokestarBlk);
    GFL_HeapFree(sys);
}

void PokestarSystem_SetCastFromPokemonList(PokestarSystem *sys, const PokemonListParam *param) {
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

void PokestarSystem_SetupPokemonList(PokestarSystem *sys, GameData *gameData, PokemonListParam *param) {
    PokestarMovie *movie;

    PokemonListParam_Setup(param, gameData, PARTY_LIST_MODE_BATTLE_TEAM_CANCEL, GameData_GetParty(gameData));
    PokemonRegulation_Load(POKESTAR_REGULATION, &sys->regulation);
    movie = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, sys->movie, HEAPID_GAME_EVENT);
    sys->regulation.minCount = movie->castCount;
    sys->regulation.maxCount = movie->castCount;
    GFL_HeapFree(movie);
    sys->extraRuleType = TYPE_NULL;
    sys->extraRuleBanMoves = TRUE;
    sys->extraRuleMove = MOVE_TRANSFORM;
    param->regulation = &sys->regulation;
    param->extraRule = &sys->extraRuleType;
    param->unk48 = 0;
}

void PokestarSystem_SetupPokemonStatus(PokestarSystem *sys, GameData *gameData, PokemonStatusParam *param) {
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);

    MIi_CpuClear32(0, param, sizeof(PokemonStatusParam));
    param->party = GameData_GetParty(gameData);
    param->dataType = PSTATUS_DATA_PARTY;
    param->partyCount = PokemonParty_GetPkmCount(param->party);
    param->mode = PSTATUS_MODE_NORMAL;
    param->page = PSTATUS_PAGE_INFO;
    param->gameData = gameData;
    param->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
}

void PokestarSystem_SetResultVar(PokestarSystem *sys, u16 *var) {
    sys->resultVar = var;
}

u16 *PokestarSystem_GetResultVar(PokestarSystem *sys) {
    return sys->resultVar;
}

void PokestarSystem_SetUsePlayerCast(PokestarSystem *sys, u16 value) {
    sys->usePlayerCast = value;
}

u16 PokestarSystem_GetUsePlayerCast(PokestarSystem *sys) {
    return sys->usePlayerCast;
}

void PokestarSystem_SetMovie(PokestarSystem *sys, int movie) {
    sys->movie = movie;
}

u16 PokestarSystem_GetMovie(PokestarSystem *sys) {
    return sys->movie;
}

void PokestarSystem_SetSaveSlot(PokestarSystem *sys, u16 value) {
    sys->saveSlot = value;
}

u16 PokestarSystem_GetSaveSlot(PokestarSystem *sys) {
    return sys->saveSlot;
}

PokestarBlock *PokestarSystem_GetPokestarBlk(PokestarSystem *sys) {
    return sys->pokestarBlk;
}

// Fills party with healed copies of the cast
void PokestarSystem_CopyCast(PokestarSystem *sys, GameData *gameData, PokemonParty *party) {
    PokemonParty *playerParty;
    PartyPkm *copy;
    PartyPkm *pkm;
    u32 i;
    u32 count;
    HeapID heapId;
    u8 slot;

    PokemonParty_InitCore(party, 6);
    playerParty = GameData_GetParty(gameData);
    heapId = HEAPID_TAIL(sys->heapId);
    copy = GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), FALSE, "pokewood_system.c", 269);
    PokemonParty_ClearPkm(copy);
    count = sys->regulation.maxCount;
    for (i = 0; i < count; i++) {
        slot = sys->castSlots[i];
        if (slot == 0) {
            slot = 1;
        }
        pkm = PokemonParty_GetPkm(playerParty, slot - 1);
        PokemonParty_Recover(pkm);
        copyPartyPkm(pkm, copy);
        PokemonParty_AddPkm(party, copy);
    }
    GFL_HeapFree(copy);
}

void PokestarSystem_SetResultFlag(PokestarSystem *sys, GameData *gameData, u32 movie, u32 result) {
    PokestarSave *save = PokestarSave_Get(gameData);

    if (result == STUDIO_ENDING_HIT) {
        PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_HIT_ENDING, movie);
    } else if (result == STUDIO_ENDING_STRANGE) {
        PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_STRANGE_ENDING, movie);
    } else if (result == STUDIO_ENDING_FLOP) {
        PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_FLOP_ENDING, movie);
    }
}

static const PokestarSeries sSeries[SERIES_COUNT] = {
    { { 0, POKESTAR_SERIES_END }, 0xcb },
    { { 1, 2, POKESTAR_SERIES_END }, 0xcc },
    { { 3, 4, 5, 6, POKESTAR_SERIES_END }, 0xcd },
    { { 7, 8, 9, 10, POKESTAR_SERIES_END }, 0xce },
    { { 11, 12, 13, 14, POKESTAR_SERIES_END }, 0xcf },
    { { 15, 16, 17, POKESTAR_SERIES_END }, 0xd0 },
    { { 18, 19, 20, POKESTAR_SERIES_END }, 0xd1 },
    { { 21, 22, 23, POKESTAR_SERIES_END }, 0xd2 },
    { { 24, 25, 26, 27, POKESTAR_SERIES_END }, 0xd3 },
    { { 28, 29, 30, POKESTAR_SERIES_END }, 0xd4 },
    { { 31, 32, 33, 34, POKESTAR_SERIES_END }, 0xd5 },
    { { 35, 36, 37, 38, POKESTAR_SERIES_END }, 0xd6 },
    { { 39, POKESTAR_SERIES_END }, 0xd7 },
};

// Whether every movie of a series is in flag list 1
static BOOL Pokestar_IsSeriesComplete(PokestarSave *save, u32 series) {
    u32 i;

    for (i = 0; sSeries[series].movies[i] != POKESTAR_SERIES_END; i++) {
        if (PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_FILMED, sSeries[series].movies[i]) == FALSE) {
            break;
        }
    }
    if (sSeries[series].movies[i] == POKESTAR_SERIES_END) {
        return TRUE;
    }
    return FALSE;
}

void Pokestar_CheckMedals(GameData *gameData) {
    MedalBox *box = SaveControl_GetMedalBox(GameData_GetSaveControl(gameData));
    PokestarSave *save = PokestarSave_Get(gameData);
    u32 i;
    u32 count;

    for (i = 0; i < SERIES_COUNT; i++) {
        if (Pokestar_IsSeriesComplete(save, i)) {
            MedalBox_GiveMedal(box, sSeries[i].medal);
        }
    }
    if (PokestarSave_CountFlags(save, POKESTAR_FLAG_LIST_FILMED) == POKESTAR_MOVIE_COUNT) {
        MedalBox_GiveMedal(box, 0xd8);
        MedalBox_DiscoverMedal(box, 0xdc);
    }
    if (PokestarSave_CountFlags(save, POKESTAR_FLAG_LIST_HIT_ENDING) == POKESTAR_MOVIE_COUNT) {
        MedalBox_GiveMedal(box, 0xd9);
    }
    if (PokestarSave_GetLevelOfPoints(PokestarSave_GetLevelPoints(save)) >= 2) {
        MedalBox_DiscoverMedal(box, 0xd9);
    }
    count = PokestarSave_CountFlags(save, POKESTAR_FLAG_LIST_STRANGE_ENDING);
    if (count != 0) {
        MedalBox_GiveMedal(box, 0xdb);
    }
    if (count == POKESTAR_MOVIE_COUNT) {
        MedalBox_GiveMedal(box, 0xdc);
    }
}

void PokestarSystem_SetRecord(PokestarSystem *sys, const BattleSetup *setup, u32 movie) {
    PokemonParty *party = setup->party[0];
    PokestarRecord record;
    PartyPkm *pkm;
    u32 species;
    u32 form;
    int i = 0;

    MI_CpuFill8(&record, 0, sizeof(record));
    record.score = setup->studioScore;
    for (; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        record.cast[i] = PokemonIcon_PackSpecies(species, form, PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL));
        if (PML_GetPokestarFameLevel(PokemonParty_GetParam(pkm, PKM_PARAM_POKESTAR_FAME, NULL)) >= 2) {
            record.famousCast |= (u8)(1 << i);
        }
    }
    sys->record = record;
    sys->studioEnding = setup->studioEnding;
}

void PokestarSystem_KeepBestRecord(GameData *gameData, PokestarSystem *sys) {
    PokestarSave *save = PokestarSave_Get(gameData);

    if (sys->record.score >= PokestarSave_GetRecord(save, sys->movie)->score) {
        PokestarSave_UpdateRecord(save, sys->movie, &sys->record);
    }
}

void PokestarSystem_RecordScore(GameData *gameData, PokestarSystem *sys) {
    GameRecords *records = getTrainerCardInfoBlkAddress(GameData_GetSaveControl(gameData));

    if (sys->record.score > 0) {
        RecordSetIfHigher(records, 0x33, sys->record.score);
    }
    if (sys->record.score > 0) {
        RecordAdd(records, 0x34, sys->record.score);
    }
}

void PokestarSystem_AddGradePoints(GameData *gameData, PokestarSystem *sys, u32 result, u32 slot) {
    PokestarSave *save = PokestarSave_Get(gameData);

    if (PokestarSave_IsSlotWatched(save, slot) == 0) {
        PokestarSave_AddLevelPoints(save, sAmounts[result]);
    }
}

void PokestarSystem_UpdateCastFame(GameData *gameData, PokestarSystem *sys) {
    PokemonParty *party = GameData_GetParty(gameData);
    PartyPkm *pkm;
    int fame;
    int i;
    int count;

    if (sys->usePlayerCast != 0) {
        count = sys->regulation.maxCount;
        for (i = 0; i < count; i++) {
            pkm = PokemonParty_GetPkm(party, sys->castSlots[i] - 1);
            fame = PokemonParty_GetParam(pkm, PKM_PARAM_POKESTAR_FAME, NULL);
            fame += sFameChanges[sys->studioEnding];
            if (fame < 0) {
                fame = 0;
            }
            if (fame > 255) {
                fame = 255;
            }
            PokemonParty_SetParam(pkm, PKM_PARAM_POKESTAR_FAME, fame);
        }
    }
}

void PokestarSystem_PushLastSeries(GameData *gameData, PokestarSystem *sys, u32 slot) {
    // The series of each movie. The table has room for 4 more movies, left 0
    static const u8 sMovieSeries[POKESTAR_MOVIE_COUNT + 4] = {
        0, 11, 11, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4,  4,  4,  5,  5,
        5, 6,  6,  6, 7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 12,
    };
    PokestarSave *save = PokestarSave_Get(gameData);

    if (sys->movie < POKESTAR_MOVIE_COUNT) {
        PokestarSave_PushLastSeries(save, slot, sMovieSeries[sys->movie] + 1, sys->slotSeries);
    }
}

void PokestarSystem_SetSlotInfo(PokestarSystem *sys, const u8 *src) {
    int i;

    for (i = 0; i < 8; i++) {
        sys->slotSeries[i] = src[i];
    }
}
