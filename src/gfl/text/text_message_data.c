// The ROM names this file msgdata.c.
#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"

// A message file starts with this header, followed by the offset of each language's block. A block is its size,
// followed by an entry for each message and then the messages
typedef struct {
    u16 langCount;
    u16 lineCount;
    u32 maxBlockSize;
    u32 reserved;
    u32 langOffsets[0];
} MessageFileHeader;

typedef struct {
    u32 offset;
    u16 length;
    u16 reserved;
} MessageEntry;

struct MsgData {
    MessageFileHeader *header;
    // The block of the language, when it is preloaded
    void *block;
    // The entry of the last message read from the archive
    MessageEntry entry;
    // Where the file is in the archive, or 0 and NULL when the file is in memory
    u32 fileOffset;
    ArcTool *arc;
    HeapID heapId;
    u8 lang;
    u8 preloaded;
};

static u32 GFL_MessageDataDecryptString(u16 *str, u32 length, u32 messageId);
static void GFL_MessageDataDecryptStringBuffer(StrBuf *stringBuffer, u32 messageId);
static MessageFileHeader *GFL_MessageDataLoadHeader(ArcTool *arc, u32 offset, HeapID heapId);
static void GFL_MessageDataPreloadFull(MsgData *msgData);
static void GFL_MessageDataUpdateLanguage(MsgData *msgData);
static u8 GFL_MessageDataInitValidLangID(const MessageFileHeader *header);

static u8 sDefaultLangID;

MsgData *GFL_MessageSystemLoadData(BOOL preload, u16 arcId, u16 fileId, HeapID heapId) {
    MsgData *msgData = GFL_HeapAllocate(heapId, sizeof(MsgData), FALSE, "msgdata.c", 104);

    msgData->heapId = heapId;
    msgData->arc = GFL_ArcSystemCreateFileHandle(arcId, heapId);
    msgData->fileOffset = GFL_ArcToolGetDataOffset(msgData->arc, fileId);
    msgData->preloaded = preload;
    msgData->header = GFL_MessageDataLoadHeader(msgData->arc, msgData->fileOffset, msgData->heapId);
    msgData->lang = GFL_MessageDataInitValidLangID(msgData->header);
    if (!msgData->preloaded) {
        msgData->block = NULL;
    } else {
        msgData->block = GFL_HeapAllocate(msgData->heapId, msgData->header->maxBlockSize, FALSE, "msgdata.c", 123);
        GFL_MessageDataPreloadFull(msgData);
    }
    return msgData;
}

void GFL_MessageDataFree(MsgData *msgData) {
    if (msgData->arc != NULL) {
        GFL_HeapFree(msgData->header);
        if (msgData->block != NULL) {
            GFL_HeapFree(msgData->block);
        }
        GFL_ArcToolFree(msgData->arc);
    }
    GFL_HeapFree(msgData);
}

MsgData *GFL_MessageDataCreateFromHandle(void *file, HeapID heapId) {
    MsgData *msgData = GFL_HeapAllocate(heapId, sizeof(MsgData), FALSE, "msgdata.c", 166);

    msgData->heapId = heapId;
    msgData->arc = NULL;
    msgData->fileOffset = 0;
    msgData->preloaded = TRUE;
    msgData->header = file;
    msgData->lang = GFL_MessageDataInitValidLangID(file);
    GFL_MessageDataPreloadFull(msgData);
    return msgData;
}

void GFL_MessageDataLoadStringBuffer(MsgData *msgData, u32 messageId, StrBuf *stringBuffer) {
    MessageEntry *entry;

    if (messageId >= msgData->header->lineCount) {
        GFL_StringBufClear(stringBuffer);
        return;
    }
    GFL_MessageDataUpdateLanguage(msgData);
    if (!msgData->preloaded) {
        GFL_ArcToolSeek(msgData->arc, msgData->fileOffset + msgData->header->langOffsets[msgData->lang] +
                                          (messageId * sizeof(MessageEntry) + sizeof(u32)));
        GFL_ArcToolReadRaw(msgData->arc, sizeof(MessageEntry), &msgData->entry);
        entry = &msgData->entry;
    } else {
        entry = (MessageEntry *)((u8 *)msgData->block + sizeof(u32)) + messageId;
    }
    if (!msgData->preloaded) {
        u32 size = entry->length * sizeof(u16);
        u16 *buf = GFL_HeapAllocate(HEAPID_TAIL(msgData->heapId), size, FALSE, "msgdata.c", 214);

        if (buf != NULL) {
            GFL_ArcToolSeek(msgData->arc,
                            entry->offset + (msgData->fileOffset + msgData->header->langOffsets[msgData->lang]));
            GFL_ArcToolReadRaw(msgData->arc, size, buf);
            GFL_StringBufCopyString(stringBuffer, buf, entry->length);
            GFL_HeapFree(buf);
        }
    } else {
        GFL_StringBufCopyString(stringBuffer, (u16 *)((u8 *)msgData->block + entry->offset), entry->length);
    }
    GFL_MessageDataDecryptStringBuffer(stringBuffer, messageId);
}

static void GFL_MessageDataDecryptStringBuffer(StrBuf *stringBuffer, u32 messageId) {
    u32 length = GFL_StringBufGetCharCount(stringBuffer);

    GFL_StringBufInsertTerminator(
        stringBuffer,
        GFL_MessageDataDecryptString((u16 *)GFL_StringBufGetStringPtr(stringBuffer), length + 1, messageId));
}

// Decrypts a message up to its terminator, and returns its length
static u32 GFL_MessageDataDecryptString(u16 *str, u32 length, u32 messageId) {
    u16 terminator = GFL_StringBufGetTerminator();
    u16 key = (messageId + 3) * 0x2983;
    u32 i;

    for (i = 0; i < length; i++) {
        *str ^= key;
        if (*str == terminator) {
            return i;
        }
        str++;
        key = ((key & 0xe000) >> 13) | (u16)(key << 3);
    }
    return length;
}

StrBuf *GFL_MessageDataLoadStringBufferNew(MsgData *msgData, u32 messageId) {
    MessageEntry *entry;
    StrBuf *stringBuffer;

    GFL_MessageDataUpdateLanguage(msgData);
    if (!msgData->preloaded) {
        GFL_ArcToolSeek(msgData->arc, msgData->fileOffset + msgData->header->langOffsets[msgData->lang] +
                                          (messageId * sizeof(MessageEntry) + sizeof(u32)));
        GFL_ArcToolReadRaw(msgData->arc, sizeof(MessageEntry), &msgData->entry);
        entry = &msgData->entry;
    } else {
        entry = (MessageEntry *)((u8 *)msgData->block + sizeof(u32)) + messageId;
    }
    stringBuffer = GFL_StringBufCreate(entry->length, msgData->heapId);
    GFL_MessageDataLoadStringBuffer(msgData, messageId, stringBuffer);
    return stringBuffer;
}

u32 GFL_MessageDataGetLineCount(MsgData *msgData) {
    return msgData->header->lineCount;
}

void GFL_MessageDataLoadRawString(MsgData *msgData, u32 messageId, u16 *dest, u32 size) {
    MessageEntry *entry;
    u32 length;

    GFL_MessageDataUpdateLanguage(msgData);
    if (!msgData->preloaded) {
        GFL_ArcToolSeek(msgData->arc, msgData->fileOffset + msgData->header->langOffsets[msgData->lang] +
                                          (messageId * sizeof(MessageEntry) + sizeof(u32)));
        GFL_ArcToolReadRaw(msgData->arc, sizeof(MessageEntry), &msgData->entry);
        entry = &msgData->entry;
    } else {
        entry = (MessageEntry *)((u8 *)msgData->block + sizeof(u32)) + messageId;
    }
    length = entry->length;
    if (length > size) {
        length = size;
    }
    if (!msgData->preloaded) {
        u32 bytes = length * sizeof(u16);

        if (bytes > size * sizeof(u16)) {
            bytes = size * sizeof(u16);
        }
        GFL_ArcToolSeek(msgData->arc,
                        entry->offset + (msgData->fileOffset + msgData->header->langOffsets[msgData->lang]));
        GFL_ArcToolReadRaw(msgData->arc, bytes, dest);
    } else {
        u16 *src = (u16 *)((u8 *)msgData->block + entry->offset);
        u32 i;

        for (i = 0; i < length; i++) {
            dest[i] = src[i];
        }
    }
    length = GFL_MessageDataDecryptString(dest, length, messageId);
    dest[length] = GFL_StringBufGetTerminator();
}

static MessageFileHeader *GFL_MessageDataLoadHeader(ArcTool *arc, u32 offset, HeapID heapId) {
    u8 buf[sizeof(MessageFileHeader)];
    MessageFileHeader *header;
    MessageFileHeader *result;

    GFL_ArcToolSeek(arc, offset);
    header = (MessageFileHeader *)buf;
    GFL_ArcToolReadRaw(arc, sizeof(MessageFileHeader), header);
    result =
        GFL_HeapAllocate(heapId, sizeof(MessageFileHeader) + header->langCount * sizeof(u32), FALSE, "msgdata.c", 499);
    MI_CpuCopy8(header, result, sizeof(MessageFileHeader));
    GFL_ArcToolReadRaw(arc, result->langCount * sizeof(u32), result->langOffsets);
    return result;
}

static inline u32 GFL_MessageDataGetLangOffset(const MsgData *msgData) {
    return msgData->header->langOffsets[msgData->lang];
}

static void GFL_MessageDataPreloadFull(MsgData *msgData) {
    u32 offset = GFL_MessageDataGetLangOffset(msgData);
    u32 size;

    if (msgData->arc != NULL) {
        GFL_ArcToolSeek(msgData->arc, msgData->fileOffset + offset);
        GFL_ArcToolReadRaw(msgData->arc, sizeof(u32), &size);
        GFL_ArcToolSeek(msgData->arc, msgData->fileOffset + offset);
        GFL_ArcToolReadRaw(msgData->arc, size, msgData->block);
    } else {
        msgData->block = (u8 *)msgData->header + offset;
    }
}

// Follows a change of the default language
static void GFL_MessageDataUpdateLanguage(MsgData *msgData) {
    u8 lang = GFL_MessageDataInitValidLangID(msgData->header);

    if (msgData->lang != lang) {
        msgData->lang = lang;
        if (msgData->preloaded == TRUE) {
            GFL_MessageDataPreloadFull(msgData);
        }
    }
}

// The default language, or the first if the file does not have it
static u8 GFL_MessageDataInitValidLangID(const MessageFileHeader *header) {
    u8 lang = GFL_MessageDataGetDefaultLangID();

    if (lang >= header->langCount) {
        lang = 0;
    }
    return lang;
}

void GFL_MessageDataSetDefaultLangID(u8 langId) {
    sDefaultLangID = langId;
}

u8 GFL_MessageDataGetDefaultLangID(void) {
    return sDefaultLangID;
}
