// The ROM names this file pokewood_rec.c.
#include "types.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_rtc_cache.h"
#include "gfl/heap/heap.h"
#include "pokestar/pokestar_system.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"

// pokewood_rec.c, the name its allocation passes: the movie of Pokéstar Studios that is loaded, which the save keeps
// in an extra block for each of the eight downloaded movies.

// The file of ARCID_POKEWOOD_MOVIE that loadPokestarAndCheck loads
#define POKESTAR_DEFAULT_MOVIE_FILE 41

static void setBlockField(u32 field, u32 value);
static u32 getSlotExtraBlock(int slot);

// The extra save block of each slot
static const u32 sSlotExtraBlocks[POKESTAR_DOWNLOAD_SLOT_COUNT] = {
    9, 10, 11, 12, 13, 14, 15, 16,
};

// The movie that is loaded
static PokestarBlock *sBlock;

void clearPokestarBlock(PokestarBlock *block) {
    MI_CpuFill8(block, 0, sizeof(PokestarBlock));
}

u32 getSizeOfPokestarBlock(void) {
    return sizeof(PokestarBlock);
}

void allocatePokestarBlk(HeapID heapId) {
    sBlock = GFL_HeapAllocate(heapId, POKESTAR_EXTRA_BLOCK_SIZE, TRUE, "pokewood_rec.c", 102);
}

void freeAndClearPokestarBlk(void) {
    GFL_HeapFree(sBlock);
    sBlock = NULL;
}

void savePokestarBlk(PokestarBlock *dest) {
    MIi_CpuCopy32(sBlock, dest, sizeof(PokestarBlock));
}

void setPokestarBlk(const PokestarBlock *src) {
    MIi_CpuCopy32(src, sBlock, sizeof(PokestarBlock));
}

u32 Pokestar_LoadDownloadedMovie(SaveControl *save, HeapID heapId, u32 slot) {
    u32 block = getSlotExtraBlock(slot);
    u32 result;

    MI_CpuFill8(sBlock, 0, POKESTAR_EXTRA_BLOCK_SIZE);
    result = SaveControl_LoadExtraBlock(save, block, heapId, sBlock, POKESTAR_EXTRA_BLOCK_SIZE);
    freeIntermediateSaveExtraBlksAfterLoad(save, block);
    if (result == 0) {
        return 0;
    }
    if (result != 1) {
        return 4;
    }
    if (sBlock->crc == getCRC16(sBlock, POKESTAR_BLOCK_CRC_SIZE)) {
        return 1;
    }
    return 2;
}

u32 loadPokestarAndCheck(SaveControl *save, HeapID heapId, u32 slot) {
    MI_CpuFill8(sBlock, 0, POKESTAR_EXTRA_BLOCK_SIZE);
    GFL_ArcSystemRead(sBlock, ARCID_POKEWOOD_MOVIE, POKESTAR_DEFAULT_MOVIE_FILE);
    if (sBlock->crc == getCRC16(sBlock, POKESTAR_BLOCK_CRC_SIZE)) {
        return 1;
    }
    return 2;
}

u32 Pokestar_SaveDownloadedMovie(GameData *gameData, HeapID heapId, u32 slot, u16 *state) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    u32 block = getSlotExtraBlock(slot);
    RTCDate date;
    RTCTime time;
    u32 result;

    switch (*state) {
    case 0: {
        u32 dateValue;
        u32 timeValue;

        RTC_GetCachedDateTime(&date, &time);
        timeValue = ((time.hour & 0xff) << 16) | ((time.minute & 0xff) << 8) | time.second;
        dateValue = (date.year << 24) | ((date.month & 0xff) << 16) | ((date.day & 0xff) << 8) | date.week;
        setBlockField(POKESTAR_BLOCK_FIELD_DATE, dateValue);
        setBlockField(POKESTAR_BLOCK_FIELD_TIME, timeValue);
        sBlock->crc = getCRC16(sBlock, POKESTAR_BLOCK_CRC_SIZE);
        SaveControl_InitExtraBlock(save, block, heapId, sBlock, POKESTAR_EXTRA_BLOCK_SIZE);
        GameData_StartSaveBlock(gameData, block);
        (*state)++;
        break;
    }
    case 1:
        result = GameData_UpdateSaveBlock(gameData, block);
        if (result == 2 || result == 3) {
            freeIntermediateSaveExtraBlksAfterLoad2(save, block);
            return result;
        }
        break;
    }
    return 0;
}

BOOL Pokestar_IsLoadedMovieValid(void) {
    if (addUpDataStream((const u8 *)sBlock, POKESTAR_EXTRA_BLOCK_SIZE) != 0 &&
        sBlock->crc == getCRC16(sBlock, POKESTAR_BLOCK_CRC_SIZE)) {
        return TRUE;
    }
    return FALSE;
}

PokestarBlock *getPokestarBlock(void) {
    return sBlock;
}

u32 Pokestar_GetLoadedMovieField(u32 field, PartyPkm *pkm) {
    switch (field) {
    case POKESTAR_BLOCK_FIELD_MOVIE:
        return sBlock->info.movie;
    case POKESTAR_BLOCK_FIELD_ENDING:
        return sBlock->info.ending;
    case POKESTAR_BLOCK_FIELD_PKM_0:
    case POKESTAR_BLOCK_FIELD_PKM_0 + 1:
    case POKESTAR_BLOCK_FIELD_PKM_0 + 2:
    case POKESTAR_BLOCK_FIELD_PKM_0 + 3:
    case POKESTAR_BLOCK_FIELD_PKM_0 + 4:
    case POKESTAR_BLOCK_FIELD_PKM_5:
        BattleRecordTool_LoadPkm(&sBlock->party.pkm[field - POKESTAR_BLOCK_FIELD_PKM_0], pkm);
        return 1;
    case POKESTAR_BLOCK_FIELD_AUDIENCE_COUNT:
        return sBlock->audienceCount;
    case POKESTAR_BLOCK_FIELD_STUDIO_CAST:
        return sBlock->studioCast;
    case POKESTAR_BLOCK_FIELD_DATE:
        return sBlock->date;
    case POKESTAR_BLOCK_FIELD_TIME:
        return sBlock->time;
    case POKESTAR_BLOCK_FIELD_SCORE:
        return sBlock->score;
    }
    return 0;
}

static void setBlockField(u32 field, u32 value) {
    switch (field) {
    case POKESTAR_BLOCK_FIELD_DATE:
        sBlock->date = value;
        break;
    case POKESTAR_BLOCK_FIELD_TIME:
        sBlock->time = value;
        break;
    }
}

static u32 getSlotExtraBlock(int slot) {
    if (slot >= NELEMS(sSlotExtraBlocks) || slot < 0) {
        slot = 0;
    }
    return sSlotExtraBlocks[slot];
}
