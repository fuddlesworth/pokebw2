// The ROM names this file btl_rec.c.
#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_record.h"
#include "constants/battle.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"

// A recorded chunk's type, in bits 4 to 6 of its header byte
typedef enum {
    BATTLE_RECORD_CHUNK_NONE,
    // The clients' actions
    BATTLE_RECORD_CHUNK_ACTIONS,
    // A turn without actions
    BATTLE_RECORD_CHUNK_TURN,
    // A timeout
    BATTLE_RECORD_CHUNK_TIMEOUT,
} BattleRecordChunkType;

// A recorded chunk's header byte
static inline u8 MakeHeader(u8 num, BattleRecordChunkType type, u8 chapter) {
    return (num & 0xf) | (((chapter & 1) << 7) | ((type & 7) << 4));
}

// What a client records of the server's commands
struct BattleRecorder {
    u16 size;
    u8 overflow;
    // Not used here
    u32 unk04;
    u8 data[0xc00];
    u32 capacity;
};

BattleRecorder *BattleRecorder_Create(HeapID heapId, u32 studioMode) {
    BattleRecorder *recorder = GFL_HeapAllocate(heapId, sizeof(BattleRecorder), TRUE, "btl_rec.c", 0x67);
    // A Pokéstar Studios movie records less
    if (studioMode == BTL_STUDIO_MODE_NONE) {
        recorder->capacity = sizeof(recorder->data);
    } else {
        recorder->capacity = 0x164;
    }
    return recorder;
}

void BattleRecorder_Delete(BattleRecorder *recorder) {
    GFL_HeapFree(recorder);
}

void BattleRecorder_AddData(BattleRecorder *recorder, const void *data, u32 size) {
    if (!recorder->overflow) {
        u32 end = recorder->size + (size - 1);
        if (end <= recorder->capacity) {
            MI_CpuCopy8((const u8 *)data + 1, &recorder->data[recorder->size], size - 1);
            recorder->size = end;
        } else {
            recorder->overflow = TRUE;
        }
    }
}

u8 BattleRecord_GetCommandCheckRequest(const void *data) {
    return *(const u8 *)data;
}

void *BattleRecorder_GetData(BattleRecorder *recorder, u32 *size) {
    *size = recorder->size;
    return recorder->data;
}

void BattleRecordReader_Init(BattleRecordReader *reader, const void *data, u32 size) {
    u32 i;

    reader->data = data;
    reader->size = size;
    reader->error = FALSE;
    for (i = 0; i < 4; i++) {
        reader->pos[i] = 0;
    }
}

void BattleRecordReader_Reset(BattleRecordReader *reader) {
    u32 i;

    for (i = 0; i < 4; i++) {
        reader->pos[i] = 0;
    }
}

BOOL BattleRecordReader_SkipTurnChunk(BattleRecordReader *reader, u8 clientId) {
    u8 header = reader->data[reader->pos[clientId]];
    BattleRecordChunkType type = (header >> 4) & 7;
    u8 chapter = (header >> 7) & 1;

    if (type == BATTLE_RECORD_CHUNK_TURN) {
        reader->pos[clientId]++;
        return chapter;
    }
    return FALSE;
}

BattleAction *BattleRecordReader_ReadActions(BattleRecordReader *reader, u8 clientId, u8 *count, u8 *chapter) {
    u32 *pos;
    BattleAction *actions;

    if (reader->error) {
        actions = reader->actions[clientId];
        BattleAction_SetRecordError(actions);
        *count = 1;
        *chapter = 0;
        return actions;
    }

    pos = &reader->pos[clientId];
    while (*pos < reader->size) {
        u8 header = reader->data[*pos];
        u8 num = header & 0xf;
        BattleRecordChunkType type = (header >> 4) & 7;
        *chapter = (header >> 7) & 1;
        (*pos)++;
        if (*pos > reader->size) {
            break;
        }
        if (type == BATTLE_RECORD_CHUNK_ACTIONS) {
            BattleAction *result = NULL;
            u32 i;
            if (num == 0 || num > 4) {
                break;
            }
            for (i = 0; i < num; i++) {
                u8 byte = reader->data[(*pos)++];
                u8 id = (byte >> 5) & 7;
                u8 n = byte & 0x1f;
                if (*pos >= reader->size) {
                    break;
                }
                if (id != clientId) {
                    *pos += n * sizeof(BattleAction);
                } else {
                    MI_CpuCopy8(&reader->data[*pos], reader->actions[clientId], n * sizeof(BattleAction));
                    result = reader->actions[clientId];
                    *pos += n * sizeof(BattleAction);
                    *count = n;
                }
            }
            if (result != NULL) {
                return result;
            }
        } else if (type == BATTLE_RECORD_CHUNK_TIMEOUT) {
            actions = reader->actions[clientId];
            BattleAction_SetRecordTimeout(actions);
            *count = 1;
            *chapter = 0;
            return actions;
        } else if (type != BATTLE_RECORD_CHUNK_TURN) {
            break;
        }
        if (*pos >= reader->size) {
            break;
        }
    }

    reader->error = TRUE;
    actions = reader->actions[clientId];
    BattleAction_SetRecordError(actions);
    *count = 1;
    *chapter = 0;
    return actions;
}

u32 BattleRecordReader_CountChapters(BattleRecordReader *reader) {
    u32 pos, chapters;

    pos = 0;
    chapters = 0;
    while (pos < reader->size) {
        u8 header = reader->data[pos++];
        u8 num = header & 0xf;
        BattleRecordChunkType type = (header >> 4) & 7;
        u8 chapter = (header >> 7) & 1;
        if (chapter) {
            chapters++;
        }
        if (pos >= reader->size) {
            break;
        }
        if (type != BATTLE_RECORD_CHUNK_ACTIONS) {
            pos += num;
        } else {
            u32 i;
            for (i = 0; i < num; i++) {
                u8 n = reader->data[pos++] & 0x1f;
                pos += n * sizeof(BattleAction);
                if (pos >= reader->size) {
                    break;
                }
            }
        }
    }
    return chapters;
}

BOOL BattleRecordReader_IsReadComplete(BattleRecordReader *reader, u8 clientId) {
    if (!reader->error) {
        u32 pos = reader->pos[clientId];
        if (pos == reader->size) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void BattleRecordTool_Init(BattleRecordTool *tool, BOOL chapter) {
    MI_CpuFill8(tool, 0, sizeof(BattleRecordTool));
    tool->chapter = chapter;
}

void *BattleRecordTool_MakeTurnChunk(BattleRecordTool *tool, u32 *size, BOOL chapter) {
    tool->data[0] = BATTLE_RECORD_CHECK_START;
    tool->data[1] = MakeHeader(0, BATTLE_RECORD_CHUNK_TURN, chapter);
    *size = 2;
    return tool->data;
}

void BattleRecordTool_AddClientActions(BattleRecordTool *tool, u8 clientId, const BattleAction *actions, u8 count) {
    if (tool->size == 0) {
        tool->type = 1;
        tool->size = 2;
    }
    if (!(tool->clientFlags & (1 << clientId))) {
        u32 bytes = count * sizeof(BattleAction);
        u32 end = tool->size + (bytes + 1);
        if (end <= sizeof(tool->data)) {
            tool->clientFlags |= (1 << clientId);
            tool->numberClients++;
            tool->data[tool->size] = (clientId << 5) | count;
            MI_CpuCopy8(actions, &tool->data[tool->size + 1], bytes);
            tool->size = end;
        } else {
            tool->overflow = TRUE;
        }
    }
}

void *BattleRecordTool_FinishChunk(BattleRecordTool *tool, u8 value, u32 *size) {
    if (!tool->overflow) {
        tool->data[0] = value;
        tool->data[1] = MakeHeader(tool->numberClients, tool->type, tool->chapter);
        *size = tool->size;
        return tool->data;
    }
    return NULL;
}

void *BattleRecordTool_MakeTimeoutChunk(BattleRecordTool *tool, u32 *size) {
    tool->data[0] = BATTLE_RECORD_CHECK_NONE;
    tool->data[1] = MakeHeader(0, BATTLE_RECORD_CHUNK_TIMEOUT, FALSE);
    *size = 2;
    return tool->data;
}

void BattleRecordTool_SetData(BattleRecordTool *tool, const void *data, u32 size) {
    MI_CpuCopy8(data, tool->data, size);
    tool->size = size;
    tool->clientFlags = 0;
    tool->numberClients = 0;
    tool->type = 0;
    tool->chapter = 0;
    tool->overflow = 0;
}

BOOL BattleRecordTool_ReadClientActions(BattleRecordTool *tool, u32 *pos, u8 *clientId, u8 *count,
                                        BattleAction *actions) {
    if (*pos == 0) {
        *pos = 2;
    }
    if (*pos < tool->size) {
        u8 byte = tool->data[*pos];
        u32 bytes;
        *clientId = (byte >> 5) & 7;
        *count = byte & 0x1f;
        bytes = *count * sizeof(BattleAction);
        (*pos)++;
        MI_CpuCopy8(&tool->data[*pos], actions, bytes);
        *pos += bytes;
        return TRUE;
    }
    return FALSE;
}
