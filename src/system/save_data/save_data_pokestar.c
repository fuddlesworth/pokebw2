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
    for (i = 0; i < POKESTAR_MOVIE_COUNT; i++) {
        save->records[i].score = POKESTAR_SCORE_NONE;
    }
    PokestarSave_UnlockMovie(save, 0);
    PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_ANNOUNCED, 0);
    PokestarSave_SetLevelBit(save, 0, 1);
}

PokewoodSave *PokestarSave_Get(GameData *gameData) {
    return SaveControl_GetBlockPtr(GameData_GetSaveControl(gameData), SAVE_BLOCK_POKESTAR);
}

static void getFlagPosition(int movie, int *word, int *bit) {
    *word = movie / 32;
    *bit = movie - *word * 32;
}

static u32 *getFlagList(PokewoodSave *save, u32 list) {
    switch (list) {
    case POKESTAR_FLAG_LIST_UNLOCKED:
        return save->unlockedMovies;
    case POKESTAR_FLAG_LIST_FILMED:
        return save->filmedMovies;
    case POKESTAR_FLAG_LIST_HIT_ENDING:
        return save->hitEndings;
    case POKESTAR_FLAG_LIST_ANNOUNCED:
        return save->announcedMovies;
    case POKESTAR_FLAG_LIST_STRANGE_ENDING:
        return save->strangeEndings;
    case POKESTAR_FLAG_LIST_WATCHED:
        return save->watchedMovies;
    case POKESTAR_FLAG_LIST_FLOP_ENDING:
        return save->flopEndings;
    }
    return NULL;
}

BOOL PokestarSave_CheckFlag(PokewoodSave *save, u32 list, u32 movie) {
    u32 *flags = getFlagList(save, list);
    int word;
    int bit;

    getFlagPosition(movie, &word, &bit);
    return (flags[word] >> bit) & 1;
}

void PokestarSave_SetFlag(PokewoodSave *save, u32 list, u32 movie) {
    u32 *flags = getFlagList(save, list);
    int word;
    int bit;

    getFlagPosition(movie, &word, &bit);
    flags[word] |= 1 << bit;
}

BOOL PokestarSave_IsMovieUnlocked(PokewoodSave *save, u32 movie) {
    return PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, movie);
}

static void PokestarSave_UnlockMovie(PokewoodSave *save, u32 movie) {
    PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, movie);
}

BOOL PokestarSave_IsMovieFilmed(PokewoodSave *save, u32 movie) {
    return PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_FILMED, movie);
}

void PokestarSave_SetMovieFilmed(PokewoodSave *save, u32 movie) {
    PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_FILMED, movie);
}

void PokestarSave_UpdateRecord(PokewoodSave *save, u32 movie, const PokestarRecord *record) {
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

void PokestarSave_MarkRecordSeen(PokewoodSave *save, u32 movie) {
    save->records[movie].hasRecord = TRUE;
    save->records[movie].isNewRecord = FALSE;
}

PokestarRecord *PokestarSave_GetRecord(PokewoodSave *save, u32 movie) {
    return &save->records[movie];
}

u8 PokestarSave_IsSlotWatched(PokewoodSave *save, u32 slot) {
    return save->slotWatched[slot];
}

void PokestarSave_SetSlotWatched(PokewoodSave *save, u32 slot, u8 value) {
    save->slotWatched[slot] = value;
}

s16 PokestarSave_GetLevelPoints(PokewoodSave *save) {
    if (save->levelPoints > POKESTAR_LEVEL_POINTS_MAX || save->levelPoints < 0) {
        save->levelPoints = 0;
    }
    return save->levelPoints;
}

void PokestarSave_AddLevelPoints(PokewoodSave *save, int amount) {
    save->levelPoints += (s16)amount;
    if (save->levelPoints > POKESTAR_LEVEL_POINTS_MAX) {
        save->levelPoints = POKESTAR_LEVEL_POINTS_MAX;
    }
}

int PokestarSave_GetLevelOfPoints(int value) {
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

BOOL PokestarSave_GetLevelBit(PokewoodSave *save, u32 bit) {
    return (save->levelBits >> bit) & 1;
}

void PokestarSave_SetLevelBit(PokewoodSave *save, u32 bit, u32 value) {
    save->levelBits &= 0xffff ^ (1 << bit);
    save->levelBits |= value << bit;
}

u8 PokestarSave_GetLastSeries(PokewoodSave *save, u32 index) {
    return save->lastSeries[index];
}

void PokestarSave_PushLastSeries(PokewoodSave *save, u32 slot, u32 series, u8 *slotSeries) {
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

u32 PokestarSave_CountFlags(PokewoodSave *save, u32 list) {
    int i;
    u32 count = 0;

    for (i = 0; i < POKESTAR_MOVIE_COUNT; i++) {
        if (PokestarSave_CheckFlag(save, list, i)) {
            count++;
        }
    }
    return count;
}
