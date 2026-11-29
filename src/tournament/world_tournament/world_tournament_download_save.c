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

static BOOL WorldTournamentDownloadSave_LoadSlot(TDownloadWork *wk, int slot);
static int WorldTournamentDownloadSave_LoadReceived(TDownloadWork *wk);
static BOOL WorldTournamentDownloadSave_IsCaught(TDownloadWork *wk, int species);
static void WorldTournamentDownloadSave_CopyToSlot(TDownloadWork *wk);

int WorldTournamentDownloadSave_LoadSaved(TDownloadWork *wk) {
    int i;
    int count = 0;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        if (WorldTournamentDownloadSave_LoadSlot(wk, i) == TRUE) {
            wk->saveFlags |= WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i);
            wk->lastSlot = i;
            count++;
        }
    }
    return count;
}

static BOOL WorldTournamentDownloadSave_LoadSlot(TDownloadWork *wk, int slot) {
    SaveControl *save;
    BOOL loaded = FALSE;
    u32 block;
    void *src;

    wk->savedData[slot] = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(WorldTournamentDownloadNetData), FALSE,
                                           "t_download_save.c", 138);
    MIi_CpuClear32(0, wk->savedData[slot], sizeof(WorldTournamentDownloadNetData));
    save = GameData_GetSaveControl(GSYS_GetGameData(wk->param->gsys));
    block = sWorldTournamentDownloadSaveBlocks[slot].block;
    if (SaveControl_OpenExtraBlock(save, block, wk->heapId) == TRUE) {
        src = getAddressOfExtraSaveBlk(save, block, sWorldTournamentDownloadSaveBlocks[slot].offset);
        MIi_CpuCopy32(src, wk->savedData[slot], sizeof(WorldTournamentDownloadNetData));
        loaded = TRUE;
    }
    freeIntermediateSaveExtraBlksAfterLoad(save, block);
    return loaded;
}

void WorldTournamentDownloadSave_FreeSaved(TDownloadWork *wk) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        if (wk->savedData[i] != NULL) {
            GFL_HeapFree(wk->savedData[i]);
            wk->savedData[i] = NULL;
        }
    }
}

int WorldTournamentDownloadSave_LoadDownloaded(TDownloadWork *wk) {
    return WorldTournamentDownloadSave_LoadReceived(wk);
}

void WorldTournamentDownloadSave_LoadString(TDownloadWork *wk, const WorldTournamentDownloadNetData *data, int kind,
                                            StrBuf *stringBuffer) {
    if (kind == WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME) {
        GFL_StringBufLoadFixedString(stringBuffer, data->name, WORLD_TOURNAMENT_DOWNLOAD_NET_NAME_LENGTH);
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_STRING_AUTHOR) {
        GFL_StringBufLoadFixedString(stringBuffer, data->author, WORLD_TOURNAMENT_DOWNLOAD_NET_AUTHOR_LENGTH);
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_STRING_TEXT) {
        GFL_StringBufLoadFixedString(stringBuffer, data->text, WORLD_TOURNAMENT_DOWNLOAD_NET_TEXT_LENGTH);
    }
}

int WorldTournamentDownloadSave_CountEntries(TDownloadWork *wk, const WorldTournamentDownloadNetData *data, int kind) {
    int i, j;
    int count = 0;
    const u8 *bits;

    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES) {
        bits = data->rules.bannedSpecies;
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_SPECIES_BYTES; i++) {
            for (j = 0; j < 8; j++) {
                if (bits[i] & (1 << j)) {
                    if (WorldTournamentDownloadSave_IsCaught(wk, i * 8 + j) == TRUE) {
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

u32 WorldTournamentDownloadSave_GetEntry(TDownloadWork *wk, const WorldTournamentDownloadNetData *data, int kind,
                                         int number) {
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
                    if (WorldTournamentDownloadSave_IsCaught(wk, i * 8 + j) == TRUE) {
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

void WorldTournamentDownloadSave_StartSave(TDownloadWork *wk, int src, int dest) {
    GameData *gameData;
    SaveControl *save;
    u32 block;
    WorldTournamentDownloadNetData *data;

    if (!(wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING)) {
        data = wk->receivedData[src];
        wk->copySrc = src;
        wk->copyDest = dest;
        gameData = GSYS_GetGameData(wk->param->gsys);
        save = GameData_GetSaveControl(gameData);
        block = sWorldTournamentDownloadSaveBlocks[dest].block;
        SaveControl_OpenExtraBlock(save, block, wk->heapId);
        MIi_CpuCopy32(data, getAddressOfExtraSaveBlk(save, block, sWorldTournamentDownloadSaveBlocks[dest].offset),
                      sizeof(WorldTournamentDownloadNetData));
        GameData_StartSaveBlock(gameData, block);
        wk->saveFlags |= WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING;
    }
}

BOOL WorldTournamentDownloadSave_UpdateSave(TDownloadWork *wk) {
    BOOL saving = TRUE;
    GameData *gameData;
    SaveControl *save;
    int dest;
    u32 block;
    u32 state;

    if (!(wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING)) {
        return FALSE;
    }
    dest = wk->copyDest;
    gameData = GSYS_GetGameData(wk->param->gsys);
    save = GameData_GetSaveControl(gameData);
    block = sWorldTournamentDownloadSaveBlocks[dest].block;
    state = GameData_UpdateSaveBlock(gameData, block);
    if (state == SAVE_RESULT_OK || state == SAVE_RESULT_NG) {
        freeIntermediateSaveExtraBlksAfterLoad(save, block);
        wk->saveFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SAVING;
        WorldTournamentDownloadSave_CopyToSlot(wk);
        saving = FALSE;
    }
    return saving;
}

void WorldTournamentDownloadSave_CreateWaitIcon(TDownloadWork *wk) {
    wk->waitIcon = WaitIcon_CreateTCBEx(wk->tcbEx, wk->windows[WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE].window, 15, 16,
                                        wk->heapId);
}

void WorldTournamentDownloadSave_UpdateWaitIcon(TDownloadWork *wk) {
    if (wk->waitIcon != NULL) {
        WaitIcon_Main(wk->waitIcon);
    }
}

void WorldTournamentDownloadSave_FreeWaitIcon(TDownloadWork *wk) {
    if (wk->waitIcon != NULL) {
        WaitIcon_Free(wk->waitIcon);
        wk->waitIcon = NULL;
    }
}

int WorldTournamentDownloadSave_FindFreeSlot(TDownloadWork *wk) {
    return WorldTournamentDownloadSave_FindSlot(wk, 1);
}

BOOL WorldTournamentDownloadSave_IsSaved(TDownloadWork *wk, int index) {
    BOOL found = FALSE;
    u16 id = wk->receivedData[index]->id;
    s16 i;

    for (i = 0; i < wk->lastSlot + 1; i++) {
        if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i)) {
            if (id == wk->savedData[i]->id) {
                found = TRUE;
                break;
            }
        }
    }
    return found;
}

static void WorldTournamentDownloadSave_CopyToSlot(TDownloadWork *wk) {
    int i;
    int count;

    MIi_CpuCopy32(wk->receivedData[wk->copySrc], wk->savedData[wk->copyDest], sizeof(WorldTournamentDownloadNetData));
    wk->saveFlags |= WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(wk->copyDest);
    count = 0;
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
        if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i)) {
            wk->lastSlot = i;
            count++;
        }
    }
    if (count > WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS) {
        count = WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS;
    }
    wk->slotCount = count;
}

static BOOL WorldTournamentDownloadSave_IsCaught(TDownloadWork *wk, int species) {
    return PokemonDex_IsCaught(GameData_GetPokedex(GSYS_GetGameData(wk->param->gsys)), species);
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

static int WorldTournamentDownloadSave_LoadReceived(TDownloadWork *wk) {
    int i;
    int count = 0;
    WorldTournamentDownloadNetData *data;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_RECEIVED_MAX; i++) {
        data = (WorldTournamentDownloadNetData *)wk->param->downloadBuffer + i;
        if (WorldTournamentDownloadSave_IsValid(data) == TRUE) {
            wk->receivedData[count] = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(WorldTournamentDownloadNetData),
                                                       TRUE, "t_download_save.c", 695);
            MIi_CpuCopy32(data, wk->receivedData[count], sizeof(WorldTournamentDownloadNetData));
            count++;
        }
    }
    return count;
}

int WorldTournamentDownloadSave_FindSlot(TDownloadWork *wk, int findFree) {
    int i;

    if (findFree == 0) {
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
            if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i)) {
                return i;
            }
        }
    } else {
        for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_SAVE_SLOTS; i++) {
            if (!(wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(i))) {
                return i;
            }
        }
    }
    return -1;
}

int WorldTournamentDownloadSave_NextSlot(TDownloadWork *wk, BOOL down, int pos) {
    if (down == FALSE) {
        if (pos == 1) {
            if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(0)) {
                pos = 0;
            }
        } else if (pos == 2) {
            if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(1)) {
                pos = 1;
            } else if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(0)) {
                pos = 0;
            }
        }
    } else {
        if (pos == 1) {
            if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(2)) {
                pos = 2;
            }
        } else if (pos == 0) {
            if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(1)) {
                pos = 1;
            } else if (wk->saveFlags & WORLD_TOURNAMENT_DOWNLOAD_SAVE_FLAG_SLOT(2)) {
                pos = 2;
            }
        }
    }
    return pos;
}
