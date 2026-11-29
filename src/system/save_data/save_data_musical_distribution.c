// The ROM names this file musical_dist_save.c.
#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_musical_distribution.h"
#include "system/save_data/save_data_save_control.h"

// The downloaded musical, extra save block 6: reading it for the musical, and writing the one Game Sync downloaded.
// The name is the ROM's string, from GFL_HeapAllocate's calls. The function names are ours

#define SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION 6

u32 MusicalDistribution_GetSaveSize(void) {
    return MUSICAL_DISTRIBUTION_SAVE_SIZE;
}

void MusicalDistribution_InitBlock(void *block) {
}

MusicalDistWork *MusicalDist_Load(GameData *gameData, HeapID heapId) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    MusicalDistWork *wk = GFL_HeapAllocate(heapId, sizeof(MusicalDistWork), TRUE, "musical_dist_save.c", 82);
    u32 result;

    wk->block = GFL_HeapAllocate(heapId, MUSICAL_DISTRIBUTION_BUFFER_SIZE, TRUE, "musical_dist_save.c", 84);
    result = SaveControl_LoadExtraBlock(save, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION, heapId, wk->block,
                                        MUSICAL_DISTRIBUTION_BUFFER_SIZE);
    wk->heapId = heapId;
    wk->gameData = gameData;
    wk->seq = 0;
    if (result == 1) {
        wk->loaded = TRUE;
        wk->block = getAddressOfExtraSaveBlk(save, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION, 0);
        wk->blockHeader = wk->block;
        wk->data = (u8 *)wk->block + sizeof(MusicalDistributionHeader);
    } else {
        wk->loaded = FALSE;
        wk->block = getAddressOfExtraSaveBlk(save, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION, 0);
        wk->blockHeader = wk->block;
        wk->data = (u8 *)wk->block + sizeof(MusicalDistributionHeader);
    }
    return wk;
}

void MusicalDist_Free(MusicalDistWork *wk) {
    freeIntermediateSaveExtraBlksAfterLoad(GameData_GetSaveControl(wk->gameData),
                                           SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION);
    if (wk->block != NULL) {
        GFL_HeapFree(wk->block);
    }
    GFL_HeapFree(wk);
}

MusicalDistWork *MusicalDist_StartWrite(GameData *gameData, void *data, u32 size, HeapID heapId) {
    MusicalDistWork *wk = MusicalDist_Load(gameData, heapId);

    if (wk->block != NULL) {
        wk->header.size = size;
        MI_CpuCopy8(&wk->header, wk->block, sizeof(MusicalDistributionHeader));
        MI_CpuCopy8(data, wk->data, size);
    }
    return wk;
}

BOOL MusicalDist_WriteStep(MusicalDistWork *wk) {
    switch (wk->seq) {
    case 0:
        if (wk->block == NULL) {
            MusicalDist_Free(wk);
            return TRUE;
        }
        {
            MusicalSave *musical = getAddressOfMusicalDataInfo(GameData_GetSaveControl(wk->gameData));
            ArcTool *arc;
            void *file;
            MsgData *msgData;
            StrBuf *title;
            u32 size;

            MusicalSave_SetHasDistanceProgram(musical, 1);
            arc = GFL_ArcSysCreateMemoryHandle(wk->data, wk->header.size, HEAPID_TAIL(wk->heapId));
            file = GFL_ArcToolReadHeapNewLZGetLen(arc, 1, FALSE, HEAPID_TAIL(wk->heapId), &size);
            msgData = GFL_MsgDataCreateFromHandle(file, HEAPID_TAIL(wk->heapId));
            title = GFL_MsgDataLoadStrbufNew(msgData, 0);
            GFL_StrBufStoreString(title, (u16 *)MusicalSave_GetName(musical), 0x25);
            GFL_StrBufFree(title);
            GFL_MsgDataFree(msgData);
            GFL_HeapFree(file);
            GFL_ArcToolFree(arc);
            GameData_StartSaveBlock(wk->gameData, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION);
            wk->seq++;
        }
        break;
    case 1:
        if (GameData_UpdateSaveBlock(wk->gameData, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION) == 2) {
            MusicalDist_Free(wk);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void *MusicalDist_GetData(MusicalDistWork *wk) {
    return wk->data;
}

u32 MusicalDist_GetDataSize(MusicalDistWork *wk) {
    return wk->blockHeader->size;
}
