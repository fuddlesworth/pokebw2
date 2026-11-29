// The ROM names this file t_download_save.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_time_icon.h"
#include "tournament/world_tournament/world_tournament_download_local.h"
#include "tournament/world_tournament/world_tournament_download_save.h"
#include <stddef.h>

// The Pokémon World Tournament's downloaded tournaments, as the save's extra blocks keep them and as the download
// leaves them, named after the ROM's "t_download_save.c". The names are ours

// The bit of the work's saveFlags that says save slot i holds a tournament
#define WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i) (1 << ((i) + WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT_SHIFT))

// The save's extra block of each slot, and where the tournament is in it
typedef struct {
    u32 block;
    u32 offset;
} WorldTournamentDownloadSaveBlock;

static const WorldTournamentDownloadSaveBlock
    sWorldTournamentDownloadSaveBlocks[WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS] = {
        { SAVE_EXTRA_ID_TOURNAMENT_0, 0 },
        { SAVE_EXTRA_ID_TOURNAMENT_1, 0 },
        { SAVE_EXTRA_ID_TOURNAMENT_2, 0 },
    };

static BOOL WorldTournamentDownloadSave_LoadSlot(WorldTournamentDownloadWork *work, int slot);
static int WorldTournamentDownloadSave_LoadReceived(WorldTournamentDownloadWork *work);
static BOOL WorldTournamentDownloadSave_IsCaught(WorldTournamentDownloadWork *work, int species);
static void WorldTournamentDownloadSave_CopyToSlot(WorldTournamentDownloadWork *work);

int WorldTournamentDownloadSave_LoadSaved(WorldTournamentDownloadWork *work) {
    int i;
    int count = 0;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        if (WorldTournamentDownloadSave_LoadSlot(work, i) == TRUE) {
            work->saveFlags |= WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i);
            work->lastSlot = i;
            count++;
        }
    }
    return count;
}

static BOOL WorldTournamentDownloadSave_LoadSlot(WorldTournamentDownloadWork *work, int slot) {
    SaveControl *save;
    BOOL loaded = FALSE;
    u32 block;
    void *src;

    work->savedData[slot] = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(WorldTournamentDownloadNetData), FALSE,
                                             "t_download_save.c", 138);
    MIi_CpuClear32(0, work->savedData[slot], sizeof(WorldTournamentDownloadNetData));
    save = GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys));
    block = sWorldTournamentDownloadSaveBlocks[slot].block;
    if (SaveControl_OpenExtraBlock(save, block, work->heapId) == TRUE) {
        src = getAddressOfExtraSaveBlk(save, block, sWorldTournamentDownloadSaveBlocks[slot].offset);
        MIi_CpuCopy32(src, work->savedData[slot], sizeof(WorldTournamentDownloadNetData));
        loaded = TRUE;
    }
    freeIntermediateSaveExtraBlksAfterLoad(save, block);
    return loaded;
}

void WorldTournamentDownloadSave_FreeSaved(WorldTournamentDownloadWork *work) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        if (work->savedData[i] != NULL) {
            GFL_HeapFree(work->savedData[i]);
            work->savedData[i] = NULL;
        }
    }
}

int WorldTournamentDownloadSave_LoadDownloaded(WorldTournamentDownloadWork *work) {
    return WorldTournamentDownloadSave_LoadReceived(work);
}

void WorldTournamentDownloadSave_LoadString(WorldTournamentDownloadWork *work,
                                            const WorldTournamentDownloadNetData *data, int kind,
                                            StringBuf *stringBuffer) {
    if (kind == WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME) {
        GFL_StringBufLoadFixedString(stringBuffer, data->name, WORLD_TOURNAMENT_DOWNLOAD_NET_NAME_LENGTH);
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_STRING_AUTHOR) {
        GFL_StringBufLoadFixedString(stringBuffer, data->author, WORLD_TOURNAMENT_DOWNLOAD_NET_AUTHOR_LENGTH);
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_STRING_TEXT) {
        GFL_StringBufLoadFixedString(stringBuffer, data->text, WORLD_TOURNAMENT_DOWNLOAD_NET_TEXT_LENGTH);
    }
}

int WorldTournamentDownloadSave_CountEntries(WorldTournamentDownloadWork *work,
                                             const WorldTournamentDownloadNetData *data, int kind) {
    int i, j;
    int count = 0;
    const u8 *bits;

    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES) {
        bits = data->rules.bannedSpecies;
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_SPECIES_BYTES; i++) {
            for (j = 0; j < 8; j++) {
                if (bits[i] & (1 << j)) {
                    if (WorldTournamentDownloadSave_IsCaught(work, i * 8 + j) == TRUE) {
                        count++;
                    }
                }
            }
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS) {
        bits = data->rules.bannedItems;
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_ITEM_BYTES; i++) {
            for (j = 0; j < 8; j++) {
                if (bits[i] & (1 << j)) {
                    count++;
                }
            }
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE) {
        for (i = 1; i < 560; i++) {
            if ((u16)i == data->rules.bannedMove) {
                count++;
            }
        }
        if (count >= 1) {
            count = 1;
        }
    }
    return count;
}

u32 WorldTournamentDownloadSave_GetEntry(WorldTournamentDownloadWork *work, const WorldTournamentDownloadNetData *data,
                                         int kind, int number) {
    int i, j;
    int count;
    const u8 *bits;
    const u8 *items;

    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES) {
        bits = data->rules.bannedSpecies;
        count = 0;
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_SPECIES_BYTES; i++) {
            for (j = 0; j < 8; j++) {
                if (bits[i] & (1 << j)) {
                    if (WorldTournamentDownloadSave_IsCaught(work, i * 8 + j) == TRUE) {
                        count++;
                        if (number == count) {
                            return i * 8 + j;
                        }
                    }
                }
            }
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS) {
        items = data->rules.bannedItems;
        count = 0;
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_ITEM_BYTES; i++) {
            for (j = 0; j < 8; j++) {
                if (items[i] & (1 << j)) {
                    count++;
                    if (number == count) {
                        return i * 8 + j;
                    }
                }
            }
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE) {
        for (i = 1; i < 560; i++) {
            if ((u16)i == data->rules.bannedMove) {
                return i;
            }
        }
        return 0;
    }
    return 0;
}

void WorldTournamentDownloadSave_StartSave(WorldTournamentDownloadWork *work, int src, int dest) {
    GameData *gameData;
    SaveControl *save;
    u32 block;
    WorldTournamentDownloadNetData *data;

    if (!(work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING)) {
        data = work->receivedData[src];
        work->copySrc = src;
        work->copyDest = dest;
        gameData = GSYS_GetGameData(work->param->gsys);
        save = GameData_GetSaveControl(gameData);
        block = sWorldTournamentDownloadSaveBlocks[dest].block;
        SaveControl_OpenExtraBlock(save, block, work->heapId);
        MIi_CpuCopy32(data, getAddressOfExtraSaveBlk(save, block, sWorldTournamentDownloadSaveBlocks[dest].offset),
                      sizeof(WorldTournamentDownloadNetData));
        GameData_StartSaveBlock(gameData, block);
        work->saveFlags |= WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING;
    }
}

BOOL WorldTournamentDownloadSave_UpdateSave(WorldTournamentDownloadWork *work) {
    BOOL saving = TRUE;
    GameData *gameData;
    SaveControl *save;
    int dest;
    u32 block;
    u32 state;

    if (!(work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING)) {
        return FALSE;
    }
    dest = work->copyDest;
    gameData = GSYS_GetGameData(work->param->gsys);
    save = GameData_GetSaveControl(gameData);
    block = sWorldTournamentDownloadSaveBlocks[dest].block;
    state = GameData_UpdateSaveBlock(gameData, block);
    if (state == SAVE_RESULT_OK || state == SAVE_RESULT_NG) {
        freeIntermediateSaveExtraBlksAfterLoad(save, block);
        work->saveFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING;
        WorldTournamentDownloadSave_CopyToSlot(work);
        saving = FALSE;
    }
    return saving;
}

void WorldTournamentDownloadSave_CreateWaitIcon(WorldTournamentDownloadWork *work) {
    work->waitIcon = WaitIcon_CreateTCBEx(work->tcbEx, work->windows[WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE].window,
                                          15, 16, work->heapId);
}

void WorldTournamentDownloadSave_UpdateWaitIcon(WorldTournamentDownloadWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Main(work->waitIcon);
    }
}

void WorldTournamentDownloadSave_FreeWaitIcon(WorldTournamentDownloadWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
}

int WorldTournamentDownloadSave_FindFreeSlot(WorldTournamentDownloadWork *work) {
    return WorldTournamentDownloadSave_FindSlot(work, 1);
}

BOOL WorldTournamentDownloadSave_IsSaved(WorldTournamentDownloadWork *work, int index) {
    BOOL found = FALSE;
    u16 id = work->receivedData[index]->id;
    s16 i;

    for (i = 0; i < work->lastSlot + 1; i++) {
        if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i)) {
            if (id == work->savedData[i]->id) {
                found = TRUE;
                break;
            }
        }
    }
    return found;
}

static void WorldTournamentDownloadSave_CopyToSlot(WorldTournamentDownloadWork *work) {
    int i;
    int count;

    MIi_CpuCopy32(work->receivedData[work->copySrc], work->savedData[work->copyDest],
                  sizeof(WorldTournamentDownloadNetData));
    work->saveFlags |= WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(work->copyDest);
    count = 0;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i)) {
            work->lastSlot = i;
            count++;
        }
    }
    if (count > WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS) {
        count = WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS;
    }
    work->slotCount = count;
}

static BOOL WorldTournamentDownloadSave_IsCaught(WorldTournamentDownloadWork *work, int species) {
    return PokemonDex_IsCaught(GameData_GetPokedex(GSYS_GetGameData(work->param->gsys)), species);
}

static inline BOOL WorldTournamentDownloadSave_IsKindUsable(u32 kind) {
    switch (kind) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_KIND_WHITE2:
#ifdef WHITE2
        return TRUE;
#else
        return FALSE;
#endif
    case WORLD_TOURNAMENT_DOWNLOAD_NET_KIND_BLACK2:
#ifdef BLACK2
        return TRUE;
#else
        return FALSE;
#endif
    case WORLD_TOURNAMENT_DOWNLOAD_NET_KIND_BOTH:
        return TRUE;
    }
    return FALSE;
}

static inline BOOL WorldTournamentDownloadSave_IsCRCValid(WorldTournamentDownloadNetData *data) {
    if (getCRC16(data, offsetof(WorldTournamentDownloadNetData, crc)) == data->crc) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL WorldTournamentDownloadSave_IsValid(WorldTournamentDownloadNetData *data) {
    if (data->id != 0 && WorldTournamentDownloadSave_IsKindUsable(data->kind) &&
        data->state == WORLD_TOURNAMENT_DOWNLOAD_NET_STATE_VALID && WorldTournamentDownloadSave_IsCRCValid(data)) {
        return TRUE;
    }
    return FALSE;
}

static int WorldTournamentDownloadSave_LoadReceived(WorldTournamentDownloadWork *work) {
    int i;
    int count = 0;
    WorldTournamentDownloadNetData *data;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_MAX; i++) {
        data = (WorldTournamentDownloadNetData *)work->param->downloadBuffer + i;
        if (WorldTournamentDownloadSave_IsValid(data) == TRUE) {
            work->receivedData[count] = GFL_HeapAllocate(
                HEAPID_TAIL(work->heapId), sizeof(WorldTournamentDownloadNetData), TRUE, "t_download_save.c", 695);
            MIi_CpuCopy32(data, work->receivedData[count], sizeof(WorldTournamentDownloadNetData));
            count++;
        }
    }
    return count;
}

int WorldTournamentDownloadSave_FindSlot(WorldTournamentDownloadWork *work, int findFree) {
    int i;

    if (findFree == 0) {
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
            if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i)) {
                return i;
            }
        }
    } else {
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
            if (!(work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i))) {
                return i;
            }
        }
    }
    return -1;
}

int WorldTournamentDownloadSave_NextSlot(WorldTournamentDownloadWork *work, BOOL down, int pos) {
    if (down == FALSE) {
        if (pos == 1) {
            if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(0)) {
                pos = 0;
            }
        } else if (pos == 2) {
            if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(1)) {
                pos = 1;
            } else if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(0)) {
                pos = 0;
            }
        }
    } else {
        if (pos == 1) {
            if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(2)) {
                pos = 2;
            }
        } else if (pos == 0) {
            if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(1)) {
                pos = 1;
            } else if (work->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(2)) {
                pos = 2;
            }
        }
    }
    return pos;
}
