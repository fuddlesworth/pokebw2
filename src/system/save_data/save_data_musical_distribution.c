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

MusicalDistributionWork *MusicalDistribution_Load(GameData *gameData, HeapID heapId) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    MusicalDistributionWork *work =
        GFL_HeapAllocate(heapId, sizeof(MusicalDistributionWork), TRUE, "musical_dist_save.c", 82);
    u32 result;

    work->block = GFL_HeapAllocate(heapId, MUSICAL_DISTRIBUTION_BUFFER_SIZE, TRUE, "musical_dist_save.c", 84);
    result = SaveControl_LoadExtraBlock(save, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION, heapId, work->block,
                                        MUSICAL_DISTRIBUTION_BUFFER_SIZE);
    work->heapId = heapId;
    work->gameData = gameData;
    work->seq = 0;
    if (result == 1) {
        work->loaded = TRUE;
        work->block = getAddressOfExtraSaveBlk(save, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION, 0);
        work->blockHeader = work->block;
        work->data = (u8 *)work->block + sizeof(MusicalDistributionHeader);
    } else {
        work->loaded = FALSE;
        work->block = getAddressOfExtraSaveBlk(save, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION, 0);
        work->blockHeader = work->block;
        work->data = (u8 *)work->block + sizeof(MusicalDistributionHeader);
    }
    return work;
}

void MusicalDistribution_Free(MusicalDistributionWork *work) {
    freeIntermediateSaveExtraBlksAfterLoad(GameData_GetSaveControl(work->gameData),
                                           SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION);
    if (work->block != NULL) {
        GFL_HeapFree(work->block);
    }
    GFL_HeapFree(work);
}

MusicalDistributionWork *MusicalDistribution_StartWrite(GameData *gameData, void *data, u32 size, HeapID heapId) {
    MusicalDistributionWork *work = MusicalDistribution_Load(gameData, heapId);

    if (work->block != NULL) {
        work->header.size = size;
        MI_CpuCopy8(&work->header, work->block, sizeof(MusicalDistributionHeader));
        MI_CpuCopy8(data, work->data, size);
    }
    return work;
}

BOOL MusicalDistribution_WriteStep(MusicalDistributionWork *work) {
    switch (work->seq) {
    case 0:
        if (work->block == NULL) {
            MusicalDistribution_Free(work);
            return TRUE;
        }
        {
            MusicalSave *musical = getAddressOfMusicalDataInfo(GameData_GetSaveControl(work->gameData));
            ArcTool *arc;
            void *file;
            MessageData *messageData;
            StringBuf *title;
            u32 size;

            MusicalSave_SetHasDistanceProgram(musical, 1);
            arc = GFL_ArcSystemCreateMemoryHandle(work->data, work->header.size, HEAPID_TAIL(work->heapId));
            file = GFL_ArcToolReadHeapNewLZGetLen(arc, 1, FALSE, HEAPID_TAIL(work->heapId), &size);
            messageData = GFL_MessageDataCreateFromHandle(file, HEAPID_TAIL(work->heapId));
            title = GFL_MessageDataLoadStringBufferNew(messageData, 0);
            GFL_StringBufStoreString(title, (u16 *)MusicalSave_GetName(musical), 0x25);
            GFL_StringBufFree(title);
            GFL_MessageDataFree(messageData);
            GFL_HeapFree(file);
            GFL_ArcToolFree(arc);
            GameData_StartSaveBlock(work->gameData, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION);
            work->seq++;
        }
        break;
    case 1:
        if (GameData_UpdateSaveBlock(work->gameData, SAVE_EXTRA_BLOCK_MUSICAL_DISTRIBUTION) == 2) {
            MusicalDistribution_Free(work);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void *MusicalDistribution_GetData(MusicalDistributionWork *work) {
    return work->data;
}

u32 MusicalDistribution_GetDataSize(MusicalDistributionWork *work) {
    return work->blockHeader->size;
}
