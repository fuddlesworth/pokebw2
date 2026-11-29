// What the Global Data Server client and the Battle Recorder do with the loaded battle video on its way to the server
// and into the save. The ROM does not name the file: the name is a guess, after the Generation 4 games'
// battle_rec_ov.c, which holds the same functions after the GDS client's files.

#include "types.h"
#include "app/battle_recorder/battle_recorder_overlay.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/save/save_backup_system.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_save_control.h"

// What the video saves in: each step, then the save
enum {
    SAVE_STEP_PREPARE,
    SAVE_STEP_WRITE,
};

// The key that a body is encrypted with, of its CRC
#define BATTLE_RECORD_KEY(body) ((body)->crc + (((body)->crc ^ 0xffff) << 16))

u32 BattleRecordOv_SaveVideo(GameData *gameData, u32 slot, BOOL secure, u16 *seq, u16 *saveSequence, HeapID heapId) {
    switch (*seq) {
    case SAVE_STEP_PREPARE:
        if (secure == TRUE) {
            gBattleRecordVideo->header.secure = secure;
            gBattleRecordVideo->header.magic = BATTLE_RECORD_MAGIC;
            gBattleRecordVideo->header.crc = getCRC16(&gBattleRecordVideo->header, BATTLE_RECORD_HEADER_CRC_SIZE);
        }
        decryptVSPlayer(&gBattleRecordVideo->body, BATTLE_RECORD_BODY_CRC_SIZE,
                        BATTLE_RECORD_KEY(&gBattleRecordVideo->body));
        (*seq)++;
        break;
    case SAVE_STEP_WRITE:
        return BattleRecord_SaveSlot(gameData, gBattleRecordVideo, slot, saveSequence, heapId);
    }
    return 0;
}

void BattleRecordOv_EncryptBody(SaveControl *save) {
    decryptVSPlayer(&gBattleRecordVideo->body, BATTLE_RECORD_BODY_CRC_SIZE,
                    BATTLE_RECORD_KEY(&gBattleRecordVideo->body));
}

u32 BattleRecordOv_SaveDataNumber(GameData *gameData, u64 dataNumber, u16 *seq, u16 *saveSequence, HeapID heapId) {
    switch (*seq) {
    case SAVE_STEP_PREPARE:
        gBattleRecordVideo->header.dataNumber = dataNumber;
        (*seq)++;
        break;
    case SAVE_STEP_WRITE:
        return BattleRecord_SaveSlot(gameData, gBattleRecordVideo, 0, saveSequence, heapId);
    }
    return 0;
}

u32 BattleRecordOv_SaveSecureVideo(GameData *gameData, u32 slot, u16 *seq, u16 *saveSequence, HeapID heapId) {
    switch (*seq) {
    case SAVE_STEP_PREPARE:
        gBattleRecordVideo->header.secure = TRUE;
        gBattleRecordVideo->header.magic = BATTLE_RECORD_MAGIC;
        gBattleRecordVideo->header.crc = getCRC16(&gBattleRecordVideo->header, BATTLE_RECORD_HEADER_CRC_SIZE);
        decryptVSPlayer(&gBattleRecordVideo->body, BATTLE_RECORD_BODY_CRC_SIZE,
                        BATTLE_RECORD_KEY(&gBattleRecordVideo->body));
        (*seq)++;
        break;
    case SAVE_STEP_WRITE:
        return BattleRecord_SaveSlot(gameData, gBattleRecordVideo, slot, saveSequence, heapId);
    }
    return 0;
}

void BattleRecordOv_StartDeleteVideo(GameData *gameData, HeapID heapId, u32 block) {
    SaveControl *save = GameData_GetSaveControl(gameData);

    SaveControl_OpenExtraBlock(save, block, heapId);
    clearVSPlayerBlk(getAddressOfExtraSaveBlk(save, block, 0));
    GameData_StartSaveBlock(gameData, block);
}

u32 BattleRecordOv_DeleteVideoMain(GameData *gameData, u32 block) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    u32 result = GameData_UpdateSaveBlock(gameData, block);

    if (result == SAVE_RESULT_OK || result == SAVE_RESULT_NG) {
        freeIntermediateSaveExtraBlksAfterLoad(save, block);
    }
    return result;
}

BattleRecVideo *BattleRecordOv_GetVideo(void) {
    return gBattleRecordVideo;
}
