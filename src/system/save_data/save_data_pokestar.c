#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"

// The save block of Pokéstar Studios, which the game calls Pokewood: the flag lists with a flag for each movie, each
// movie's best result and the last series filmed. The ROM has no string for the file, so the name is a guess; the
// movie that is loaded is pokewood_rec.c's. Block 0x47.

#define POKESTAR_SCORE_NONE (-9999)
#define POKESTAR_LEVEL_POINTS_MAX 99

static void getFlagPosition(int movie, int *word, int *bit);
static u32 *getFlagList(PokewoodSave *save, u32 list);
static void PokestarSave_UnlockMovie(PokewoodSave *save, u32 movie);

u32 PokestarSave_GetSize(void) {
    return sizeof(PokewoodSave);
}

void PokestarSave_Init(PokewoodSave *save) {
    int i;

    MI_CpuFill8(save, 0, sizeof(PokewoodSave));
    for (i = 0; i < POKEWOOD_MOVIE_COUNT; i++) {
        save->records[i].score = POKESTAR_SCORE_NONE;
    }
    PokestarSave_UnlockMovie(save, 0);
    PokewoodSave_SetFlag(save, POKEWOOD_FLAG_LIST_ANNOUNCED, 0);
    PokewoodSave_SetLevelBit(save, 0, 1);
}

PokewoodSave *PokewoodSave_Get(GameData *gameData) {
    return SaveControl_GetBlockPtr(GameData_GetSaveControl(gameData), SAVE_BLOCK_POKESTAR);
}

static void getFlagPosition(int movie, int *word, int *bit) {
    *word = movie / 32;
    *bit = movie - *word * 32;
}

static u32 *getFlagList(PokewoodSave *save, u32 list) {
    switch (list) {
    case POKEWOOD_FLAG_LIST_UNLOCKED:
        return save->unlockedMovies;
    case POKEWOOD_FLAG_LIST_FILMED:
        return save->filmedMovies;
    case POKEWOOD_FLAG_LIST_HIT_ENDING:
        return save->hitEndings;
    case POKEWOOD_FLAG_LIST_ANNOUNCED:
        return save->announcedMovies;
    case POKEWOOD_FLAG_LIST_STRANGE_ENDING:
        return save->strangeEndings;
    case POKEWOOD_FLAG_LIST_WATCHED:
        return save->watchedMovies;
    case POKEWOOD_FLAG_LIST_FLOP_ENDING:
        return save->flopEndings;
    }
    return NULL;
}

BOOL PokewoodSave_CheckFlag(PokewoodSave *save, u32 list, u32 movie) {
    u32 *flags = getFlagList(save, list);
    int word;
    int bit;

    getFlagPosition(movie, &word, &bit);
    return (flags[word] >> bit) & 1;
}

void PokewoodSave_SetFlag(PokewoodSave *save, u32 list, u32 movie) {
    u32 *flags = getFlagList(save, list);
    int word;
    int bit;

    getFlagPosition(movie, &word, &bit);
    flags[word] |= 1 << bit;
}

BOOL PokewoodSave_IsMovieUnlocked(PokewoodSave *save, u32 movie) {
    return PokewoodSave_CheckFlag(save, POKEWOOD_FLAG_LIST_UNLOCKED, movie);
}

static void PokestarSave_UnlockMovie(PokewoodSave *save, u32 movie) {
    PokewoodSave_SetFlag(save, POKEWOOD_FLAG_LIST_UNLOCKED, movie);
}

BOOL PokewoodSave_IsMovieFilmed(PokewoodSave *save, u32 movie) {
    return PokewoodSave_CheckFlag(save, POKEWOOD_FLAG_LIST_FILMED, movie);
}

void PokewoodSave_SetMovieFilmed(PokewoodSave *save, u32 movie) {
    PokewoodSave_SetFlag(save, POKEWOOD_FLAG_LIST_FILMED, movie);
}

void PokewoodSave_UpdateRecord(PokewoodSave *save, u32 movie, const PokewoodRecord *record) {
    if (record->score >= save->records[movie].score) {
        if (!save->records[movie].hasRecord) {
            save->records[movie] = *record;
        } else {
            save->records[movie] = *record;
            save->records[movie].isNewRecord = TRUE;
            save->records[movie].hasRecord = TRUE;
        }
    }
}

void PokewoodSave_MarkRecordSeen(PokewoodSave *save, u32 movie) {
    save->records[movie].hasRecord = TRUE;
    save->records[movie].isNewRecord = FALSE;
}

PokewoodRecord *PokewoodSave_GetRecord(PokewoodSave *save, u32 movie) {
    return &save->records[movie];
}

u8 PokewoodSave_IsSlotWatched(PokewoodSave *save, u32 slot) {
    return save->slotWatched[slot];
}

void PokewoodSave_SetSlotWatched(PokewoodSave *save, u32 slot, u8 value) {
    save->slotWatched[slot] = value;
}

s16 PokewoodSave_GetLevelPoints(PokewoodSave *save) {
    if (save->levelPoints > POKESTAR_LEVEL_POINTS_MAX || save->levelPoints < 0) {
        save->levelPoints = 0;
    }
    return save->levelPoints;
}

void PokewoodSave_AddLevelPoints(PokewoodSave *save, int amount) {
    save->levelPoints += (s16)amount;
    if (save->levelPoints > POKESTAR_LEVEL_POINTS_MAX) {
        save->levelPoints = POKESTAR_LEVEL_POINTS_MAX;
    }
}

int PokewoodSave_GetLevelOfPoints(int value) {
    if (value >= 0 && value < 20) {
        return 0;
    }
    if (value >= 20 && value < 40) {
        return 1;
    }
    if (value >= 40 && value < 70) {
        return 2;
    }
    if (value >= 70 && value < 95) {
        return 3;
    }
    if (value >= 95 && value <= POKESTAR_LEVEL_POINTS_MAX) {
        return 4;
    }
    return 0;
}

BOOL PokewoodSave_GetLevelBit(PokewoodSave *save, u32 bit) {
    return (save->levelBits >> bit) & 1;
}

void PokewoodSave_SetLevelBit(PokewoodSave *save, u32 bit, u32 value) {
    save->levelBits &= 0xffff ^ (1 << bit);
    save->levelBits |= value << bit;
}

u8 PokewoodSave_GetLastSeries(PokewoodSave *save, u32 index) {
    return save->lastSeries[index];
}

void PokewoodSave_PushLastSeries(PokewoodSave *save, u32 slot, u32 series, u8 *slotSeries) {
    int i;
    int j;
    int count;

    save->lastSeries[3] = save->lastSeries[2];
    save->lastSeries[2] = save->lastSeries[1];
    save->lastSeries[1] = save->lastSeries[0];
    save->lastSeries[0] = series;
    slotSeries[slot] = 0;
    for (i = 1; i < POKESTAR_LAST_SERIES_COUNT; i++) {
        count = 0;
        for (j = 0; j < POKESTAR_SLOT_COUNT; j++) {
            if (save->lastSeries[i] == slotSeries[j]) {
                count++;
            }
        }
        if (count == 0) {
            save->lastSeries[i] = 0;
        }
    }
}

u32 PokewoodSave_CountFlags(PokewoodSave *save, u32 list) {
    int i;
    u32 count = 0;

    for (i = 0; i < POKEWOOD_MOVIE_COUNT; i++) {
        if (PokewoodSave_CheckFlag(save, list, i)) {
            count++;
        }
    }
    return count;
}
