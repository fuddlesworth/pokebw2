#ifndef POKEBW2_BATTLE_BATTLE_RECORD_H
#define POKEBW2_BATTLE_BATTLE_RECORD_H

// Overlay 167's btl_rec.c (named by its string): the recording of a battle's actions, and its playback

#include "types.h"
#include "battle/battle_action.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// What a recorded chunk asks its playback to check: the server step that made it, in the chunk's first byte
enum {
    // A timeout, which checks no step
    BATTLE_RECORD_CHECK_NONE,
    // A turn's actions
    BATTLE_RECORD_CHECK_TURN,
    // The switch after a faint
    BATTLE_RECORD_CHECK_FAINT_SWITCH,
    // The switch a move makes in the middle of a turn
    BATTLE_RECORD_CHECK_MID_TURN_SWITCH,
    // The battle's start
    BATTLE_RECORD_CHECK_START,
};

// The actions of a turn, as a chunk of the recording: the check request in data[0], the chunk's header in data[1], then
// the clients in clientFlags, each with a byte (client ID in bits 5 to 7, action count in bits 0 to 4) and its actions
typedef struct {
    u8 size;
    u8 clientFlags;
    u8 numberClients;
    // The chunk's type and whether it starts a chapter, for its header
    u8 type : 6;
    u8 chapter : 1;
    u8 overflow : 1;
    u8 data[0x3c];
} BattleRecordTool;

void BattleRecordTool_Init(BattleRecordTool *tool, BOOL chapter);
void *BattleRecordTool_MakeTurnChunk(BattleRecordTool *tool, u32 *size, BOOL chapter);
void BattleRecordTool_AddClientActions(BattleRecordTool *tool, u8 clientId, const BattleAction *actions, u8 count);
void *BattleRecordTool_FinishChunk(BattleRecordTool *tool, u8 value, u32 *size);
void *BattleRecordTool_MakeTimeoutChunk(BattleRecordTool *tool, u32 *size);
void BattleRecordTool_SetData(BattleRecordTool *tool, const void *data, u32 size);
BOOL BattleRecordTool_ReadClientActions(BattleRecordTool *tool, u32 *pos, u8 *clientId, u8 *count,
                                        BattleAction *actions);

// A recording is a stream of chunks, each starting with a header byte: the count in bits 0 to 3, the chunk type in bits
// 4 to 6 (1 for the clients' actions, 2 for a turn without them, 3 for a timeout) and the start of a chapter in bit 7.
// Each client's actions in a type 1 chunk start with a byte holding the client ID in bits 5 to 7 and the action count
// in bits 0 to 4.

// The reader of a recorded battle's actions, which the main module holds
typedef struct {
    const u8 *data;
    u32 size : 31;
    // Set when the recording ran out or was corrupt; every client gets a blank action from then on
    u32 error : 1;
    // Each client's read position
    u32 pos[4];
    // Each client's actions of the last chunk read
    BattleAction actions[4][16];
} BattleRecordReader;

BattleRecorder *BattleRecorder_Create(HeapID heapId, u32 studioMode);
void BattleRecorder_Delete(BattleRecorder *recorder);
void BattleRecorder_AddData(BattleRecorder *recorder, const void *data, u32 size);
u8 BattleRecord_GetCommandCheckRequest(const void *data);
void *BattleRecorder_GetData(BattleRecorder *recorder, u32 *size);
void BattleRecordReader_Init(BattleRecordReader *reader, const void *data, u32 size);
void BattleRecordReader_Reset(BattleRecordReader *reader);
BOOL BattleRecordReader_SkipTurnChunk(BattleRecordReader *reader, u8 clientId);
BattleAction *BattleRecordReader_ReadActions(BattleRecordReader *reader, u8 clientId, u8 *count, u8 *chapter);
u32 BattleRecordReader_CountChapters(BattleRecordReader *reader);
BOOL BattleRecordReader_IsReadComplete(BattleRecordReader *reader, u8 clientId);

#endif // POKEBW2_BATTLE_BATTLE_RECORD_H
