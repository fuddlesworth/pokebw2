// The ROM names this file battle_rec.c.
#include "types.h"
#include "constants/species.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "pml/pml_regulation.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"

// battle_rec.c (the name its allocation passes): the battle video that is loaded, and loading it from and saving it
// to the extra save blocks of the four slots. Its body is encrypted with its CRC as the key.

static BattleRecVideo *BattleRecord_AllocVideo(HeapID heapId);
static BOOL BattleRecord_LoadSlot(SaveControl *save, BattleRecVideo *video, HeapID heapId, u32 *result, u32 slot);
static void BattleRecord_MakeHeader(SaveControl *save, BattleRecHeader *header, BattleRecordBody *body, u32 modeIndex,
                                    u32 counter);
static BOOL BattleRecord_IsEmpty(SaveControl *save, BattleRecVideo *video);
static BOOL BattleRecord_IsValid(SaveControl *save, BattleRecVideo *video);
static void __decryptData(void *data, u32 size, u32 seed);
static u32 BattleRecord_GetExtraBlock(u32 slot);

// The battle modes that a header's mode can be. A video's mode is given as an index into them
static const u16 sBattleRecordModes[BATTLE_RECORD_MODE_MAX] = {
    0x018, 0x218, 0x098, 0x298, 0x019, 0x219, 0x099, 0x299, 0x01a, 0x21a, 0x09a, 0x29a, 0x01b, 0x21b,
    0x09b, 0x29b, 0x01c, 0x21c, 0x09c, 0x29c, 0x000, 0x001, 0x004, 0x028, 0x029, 0x02a, 0x02b, 0x0aa,
    0x068, 0x069, 0x06a, 0x06b, 0x0ea, 0x038, 0x0b8, 0x039, 0x0b9, 0x03a, 0x0ba, 0x03b, 0x0bb,
};

// The battle video loaded or being recorded, which the functions below work on
BattleRecVideo *gBattleRecordVideo;

// The key that a body is encrypted with, of its CRC
#define BATTLE_RECORD_KEY(body) ((body)->crc + (((body)->crc ^ 0xffff) << 16))

static BattleRecVideo *BattleRecord_AllocVideo(HeapID heapId) {
    BattleRecVideo *video = GFL_HeapAllocate(heapId, BATTLE_RECORD_BLOCK_SIZE, TRUE, "battle_rec.c", 104);

    clearVSPlayerBlk(video);
    return video;
}

void BattleRecord_Init(HeapID heapId) {
    if (gBattleRecordVideo != NULL) {
        GFL_HeapFree(gBattleRecordVideo);
        gBattleRecordVideo = NULL;
    }
    gBattleRecordVideo = BattleRecord_AllocVideo(heapId);
}

void freeVSPlayerBlkClearPtr(void) {
    GFL_HeapFree(gBattleRecordVideo);
    gBattleRecordVideo = NULL;
}

void BattleRecord_FreeVideo(BattleRecVideo *video) {
    GFL_HeapFree(video);
}

u32 getSizeOfVSPlayer(void) {
    return sizeof(BattleRecVideo);
}

void clearVSPlayerBlk(BattleRecVideo *video) {
    MIi_CpuClear32(0, video, sizeof(BattleRecVideo));
}

BOOL BattleRecord_HasVideo(void) {
    if (addUpDataStream((u8 *)&gBattleRecordVideo->body, sizeof(BattleRecordBody)) != 0) {
        return TRUE;
    }
    return FALSE;
}

void clearVSPlayer(void) {
    clearVSPlayerBlk(gBattleRecordVideo);
}

void BattleRecord_DecryptBody(void) {
    __decryptData(&gBattleRecordVideo->body, BATTLE_RECORD_BODY_CRC_SIZE, BATTLE_RECORD_KEY(&gBattleRecordVideo->body));
}

void BattleRecord_EncryptBody(void) {
    decryptVSPlayer(&gBattleRecordVideo->body, BATTLE_RECORD_BODY_CRC_SIZE,
                    BATTLE_RECORD_KEY(&gBattleRecordVideo->body));
}

static BOOL BattleRecord_LoadSlot(SaveControl *save, BattleRecVideo *video, HeapID heapId, u32 *result, u32 slot) {
    BattleRecordBody *body;

    *result =
        SaveControl_LoadExtraBlock(save, BattleRecord_GetExtraBlock(slot), heapId, video, BATTLE_RECORD_BLOCK_SIZE);
    freeIntermediateSaveExtraBlksAfterLoad(save, BattleRecord_GetExtraBlock(slot));
    if (*result == SAVE_LOAD_RESULT_NONE) {
        *result = BATTLE_RECORD_LOAD_RESULT_EMPTY;
        return TRUE;
    }
    if (*result != SAVE_LOAD_RESULT_OK) {
        *result = BATTLE_RECORD_LOAD_RESULT_LOAD_FAILED;
        return TRUE;
    }

    body = &video->body;
    __decryptData(body, BATTLE_RECORD_BODY_CRC_SIZE, BATTLE_RECORD_KEY(body));
    if (BattleRecord_IsEmpty(save, video) == TRUE) {
        *result = BATTLE_RECORD_LOAD_RESULT_EMPTY;
        return TRUE;
    }
    if (!BattleRecord_IsValid(save, video)) {
        *result = BATTLE_RECORD_LOAD_RESULT_INVALID;
        return TRUE;
    }
    *result = BATTLE_RECORD_LOAD_RESULT_VALID;
    return TRUE;
}

void BattleRecord_LoadToCurrent(SaveControl *save, HeapID heapId, u32 *result, u32 slot) {
    if (gBattleRecordVideo != NULL) {
        clearVSPlayerBlk(gBattleRecordVideo);
    } else {
        BattleRecord_Init(heapId);
    }
    BattleRecord_LoadSlot(save, gBattleRecordVideo, heapId, result, slot);
}

BattleRecVideo *BattleRecord_LoadVideo(SaveControl *save, HeapID heapId, u32 *result, u32 slot) {
    BattleRecVideo *video = BattleRecord_AllocVideo(heapId);

    BattleRecord_LoadSlot(save, video, heapId, result, slot);
    return video;
}

// Whether a slot has a valid video, without keeping it. result gets the u32 result of BattleRecord_LoadToCurrent
u32 BattleRecord_IsSlotValid(SaveControl *save, HeapID heapId, u32 *result, u32 slot) {
    BattleRecVideo *video;
    BattleRecordBody *body;

    *result = SaveControl_OpenExtraBlock(save, BattleRecord_GetExtraBlock(slot), heapId);
    video = getAddressOfExtraSaveBlk(save, BattleRecord_GetExtraBlock(slot), 0);
    if (*result == SAVE_LOAD_RESULT_NONE) {
        *result = BATTLE_RECORD_LOAD_RESULT_EMPTY;
        freeIntermediateSaveExtraBlksAfterLoad(save, BattleRecord_GetExtraBlock(slot));
        return FALSE;
    }
    if (*result != SAVE_LOAD_RESULT_OK) {
        *result = BATTLE_RECORD_LOAD_RESULT_LOAD_FAILED;
        freeIntermediateSaveExtraBlksAfterLoad(save, BattleRecord_GetExtraBlock(slot));
        return FALSE;
    }

    body = &video->body;
    __decryptData(body, BATTLE_RECORD_BODY_CRC_SIZE, BATTLE_RECORD_KEY(body));
    if (BattleRecord_IsEmpty(save, video) == TRUE) {
        *result = BATTLE_RECORD_LOAD_RESULT_EMPTY;
        freeIntermediateSaveExtraBlksAfterLoad(save, BattleRecord_GetExtraBlock(slot));
        return FALSE;
    }
    if (!BattleRecord_IsValid(save, video)) {
        *result = BATTLE_RECORD_LOAD_RESULT_INVALID;
        freeIntermediateSaveExtraBlksAfterLoad(save, BattleRecord_GetExtraBlock(slot));
        return FALSE;
    }
    *result = BATTLE_RECORD_LOAD_RESULT_VALID;
    freeIntermediateSaveExtraBlksAfterLoad(save, BattleRecord_GetExtraBlock(slot));
    return TRUE;
}

u32 BattleRecord_SaveSlot(GameData *gameData, BattleRecVideo *video, u32 slot, u16 *seq, HeapID heapId) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    u32 result;

    switch (*seq) {
    case 0:
        SaveControl_InitExtraBlock(save, BattleRecord_GetExtraBlock(slot), heapId, gBattleRecordVideo,
                                   BATTLE_RECORD_BLOCK_SIZE);
        GameData_StartSaveBlock(gameData, BattleRecord_GetExtraBlock(slot));
        (*seq)++;
        break;
    case 1:
        result = GameData_UpdateSaveBlock(gameData, BattleRecord_GetExtraBlock(slot));
        if (result == 2 || result == 3) {
            freeIntermediateSaveExtraBlksAfterLoad2(save, BattleRecord_GetExtraBlock(slot));
            return result;
        }
        break;
    }
    return 0;
}

// Makes the loaded video's header from the index of its battle mode and its counter, signs and encrypts the video and
// saves it to a slot, a step each call like BattleRecord_SaveSlot, whose step saveSequence is. 3 if no video is loaded
u32 BattleRecord_FinishAndSaveSlot(GameData *gameData, HeapID heapId, u32 modeIndex, u32 counter, u32 slot, u16 *seq,
                                   u16 *saveSequence) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    BattleRecHeader *header;
    BattleRecordBody *body;

    switch (*seq) {
    case 0:
        if (gBattleRecordVideo == NULL) {
            return 3;
        }
        header = &gBattleRecordVideo->header;
        body = &gBattleRecordVideo->body;
        BattleRecord_MakeHeader(save, header, body, modeIndex, counter);
        header->magic = BATTLE_RECORD_MAGIC;
        header->crc = getCRC16(header, BATTLE_RECORD_HEADER_CRC_SIZE);
        body->magic = BATTLE_RECORD_MAGIC;
        BattleRecord_UpdateBodyCRC(body);
        decryptVSPlayer(body, BATTLE_RECORD_BODY_CRC_SIZE, BATTLE_RECORD_KEY(body));
        *saveSequence = 0;
        (*seq)++;
        break;
    case 1:
        return BattleRecord_SaveSlot(gameData, gBattleRecordVideo, slot, saveSequence, heapId);
    }
    return 0;
}

void BattleRecord_GetModeCounts(u16 mode, s32 *clientCount, s32 *pkmCount) {
    s32 i;

    for (i = 0; i < BATTLE_RECORD_MODE_MAX; i++) {
        if (mode == sBattleRecordModes[i]) {
            switch (i) {
            case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS:
            case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_FLAT:
            case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS_LAUNCHER:
            case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_FLAT_LAUNCHER:
            case BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI:
                *clientCount = 4;
                *pkmCount = 3;
                return;
            }
        }
    }
    *clientCount = 2;
    *pkmCount = 6;
}

static void BattleRecord_MakeHeader(SaveControl *save, BattleRecHeader *header, BattleRecordBody *body, u32 modeIndex,
                                    u32 counter) {
    s32 client;
    s32 i;
    s32 n = 0;
    s32 clientCount;
    s32 pkmCount;
    u16 mode;

    MI_CpuFill8(header, 0, sizeof(BattleRecHeader));
    mode = sBattleRecordModes[modeIndex];
    BattleRecord_GetModeCounts(mode, &clientCount, &pkmCount);
    for (client = 0; client < clientCount; client++) {
        for (i = 0; i < pkmCount; i++) {
            BattleRecordPkm *pkm = &body->parties[client].pkm[i];

            if (!pkm->isEgg && !pkm->badEgg) {
                header->species[n] = pkm->species;
                header->formGender[n] = (pkm->form & 0x7f) | (pkm->gender << 7);
            }
            n++;
        }
    }
    header->counter = counter;
    header->mode = mode;
    header->version = BATTLE_RECORD_VERSION;
}

// Whether a video is not one: a slot that was never saved to
static BOOL BattleRecord_IsEmpty(SaveControl *save, BattleRecVideo *video) {
    BattleRecHeader *header = &video->header;

    if (video->body.magic != BATTLE_RECORD_MAGIC || header->magic != BATTLE_RECORD_MAGIC) {
        return TRUE;
    }
    return FALSE;
}

// Whether a video's magic numbers and CRCs are right
static BOOL BattleRecord_IsValid(SaveControl *save, BattleRecVideo *video) {
    BattleRecordBody *body = &video->body;
    BattleRecHeader *header = &video->header;
    u16 crc;

    if (body->magic != BATTLE_RECORD_MAGIC || header->magic != BATTLE_RECORD_MAGIC) {
        return FALSE;
    }
    crc = getCRC16(header, BATTLE_RECORD_HEADER_CRC_SIZE);
    if (crc != header->crc) {
        return FALSE;
    }
    crc = getCRC16(body, BATTLE_RECORD_BODY_CRC_SIZE);
    if (crc == body->crc) {
        return TRUE;
    }
    return FALSE;
}

static void __decryptData(void *data, u32 size, u32 seed) {
    _decryptData(data, size, seed);
}

// The extra save block of a slot
static u32 BattleRecord_GetExtraBlock(u32 slot) {
    switch (slot) {
    default:
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    }
}

void decryptVSPlayer(void *data, u32 size, u32 seed) {
    decryptData(data, size, seed);
}

GdsProfile *getVSPlayerAllocation(void) {
    return (GdsProfile *)gBattleRecordVideo->profile;
}

BattleRecordBody *BattleRecord_GetBody(void) {
    return &gBattleRecordVideo->body;
}

BattleRecHeader *BattleRecord_GetHeader(void) {
    return &gBattleRecordVideo->header;
}

BattleRecHeader *BattleRecord_GetVideoHeader(BattleRecVideo *video) {
    return &video->header;
}

void BattleRecord_StoreDownloaded(const GdsProfile *profile, const BattleRecHeader *header,
                                  const BattleRecordBody *body, SaveControl *save) {
    MI_CpuCopy8(header, &gBattleRecordVideo->header, sizeof(BattleRecHeader));
    MI_CpuCopy8(body, &gBattleRecordVideo->body, sizeof(BattleRecordBody));
    MI_CpuCopy8(profile, gBattleRecordVideo->profile, sizeof(gBattleRecordVideo->profile));
    __decryptData(&gBattleRecordVideo->body, BATTLE_RECORD_BODY_CRC_SIZE, BATTLE_RECORD_KEY(&gBattleRecordVideo->body));
}

u64 BattleRecord_GetHeaderValue(BattleRecHeader *header, u32 id, u32 index) {
    s32 i;

    switch (id) {
    case BATTLE_RECORD_HEADER_SPECIES:
        if (header->species[index] > SPECIES_GENESECT) {
            return 0;
        }
        return header->species[index];
    case BATTLE_RECORD_HEADER_FORM:
        return header->formGender[index] & 0x7f;
    case BATTLE_RECORD_HEADER_COUNTER:
        if (header->counter > 9999) {
            return 9999;
        }
        return header->counter;
    case BATTLE_RECORD_HEADER_MODE:
        for (i = 0; i < BATTLE_RECORD_MODE_MAX; i++) {
            if (header->mode == sBattleRecordModes[i]) {
                return i;
            }
        }
        return 0;
    case BATTLE_RECORD_HEADER_DATA_NUMBER:
        return header->dataNumber;
    case BATTLE_RECORD_HEADER_SECURE:
        return header->secure;
    case BATTLE_RECORD_HEADER_GENDER:
        return (header->formGender[index] & 0x80) >> 7;
    case BATTLE_RECORD_HEADER_VERSION:
        return header->version;
    }
    return 0;
}

// Whether a video of this version can be played
u32 BattleRecord_IsVersionSupported(u8 version) {
    if (version <= BATTLE_RECORD_VERSION) {
        return TRUE;
    }
    return FALSE;
}

void BattleRecord_UpdateBodyCRC(BattleRecordBody *body) {
    body->crc = getCRC16(body, BATTLE_RECORD_BODY_CRC_SIZE);
}

// Load and unload battle_rec_tool.c's overlay
void BattleRecord_LoadToolOverlay(void) {
    GFL_OvlLoad(OVERLAY_ID(273));
}

void BattleRecord_UnloadToolOverlay(void) {
    GFL_OvlUnload(OVERLAY_ID(273));
}
