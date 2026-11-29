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

struct MessageData {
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
static void GFL_MessageDataDecryptStringBuffer(StringBuf *stringBuffer, u32 messageId);
static MessageFileHeader *GFL_MessageDataLoadHeader(ArcTool *arc, u32 offset, HeapID heapId);
static void GFL_MessageDataPreloadFull(MessageData *messageData);
static void GFL_MessageDataUpdateLanguage(MessageData *messageData);
static u8 GFL_MessageDataInitValidLangID(const MessageFileHeader *header);

static u8 sDefaultLangID;

MessageData *GFL_MessageSystemLoadData(BOOL preload, u16 arcId, u16 fileId, HeapID heapId) {
    MessageData *messageData = GFL_HeapAllocate(heapId, sizeof(MessageData), FALSE, "msgdata.c", 104);

    messageData->heapId = heapId;
    messageData->arc = GFL_ArcSystemCreateFileHandle(arcId, heapId);
    messageData->fileOffset = GFL_ArcToolGetDataOffset(messageData->arc, fileId);
    messageData->preloaded = preload;
    messageData->header = GFL_MessageDataLoadHeader(messageData->arc, messageData->fileOffset, messageData->heapId);
    messageData->lang = GFL_MessageDataInitValidLangID(messageData->header);
    if (!messageData->preloaded) {
        messageData->block = NULL;
    } else {
        messageData->block =
            GFL_HeapAllocate(messageData->heapId, messageData->header->maxBlockSize, FALSE, "msgdata.c", 123);
        GFL_MessageDataPreloadFull(messageData);
    }
    return messageData;
}

void GFL_MessageDataFree(MessageData *messageData) {
    if (messageData->arc != NULL) {
        GFL_HeapFree(messageData->header);
        if (messageData->block != NULL) {
            GFL_HeapFree(messageData->block);
        }
        GFL_ArcToolFree(messageData->arc);
    }
    GFL_HeapFree(messageData);
}

MessageData *GFL_MessageDataCreateFromHandle(void *file, HeapID heapId) {
    MessageData *messageData = GFL_HeapAllocate(heapId, sizeof(MessageData), FALSE, "msgdata.c", 166);

    messageData->heapId = heapId;
    messageData->arc = NULL;
    messageData->fileOffset = 0;
    messageData->preloaded = TRUE;
    messageData->header = file;
    messageData->lang = GFL_MessageDataInitValidLangID(file);
    GFL_MessageDataPreloadFull(messageData);
    return messageData;
}

void GFL_MessageDataLoadStringBuffer(MessageData *messageData, u32 messageId, StringBuf *stringBuffer) {
    MessageEntry *entry;

    if (messageId >= messageData->header->lineCount) {
        GFL_StringBufClear(stringBuffer);
        return;
    }
    GFL_MessageDataUpdateLanguage(messageData);
    if (!messageData->preloaded) {
        GFL_ArcToolSeek(messageData->arc, messageData->fileOffset +
                                              messageData->header->langOffsets[messageData->lang] +
                                              (messageId * sizeof(MessageEntry) + sizeof(u32)));
        GFL_ArcToolReadRaw(messageData->arc, sizeof(MessageEntry), &messageData->entry);
        entry = &messageData->entry;
    } else {
        entry = (MessageEntry *)((u8 *)messageData->block + sizeof(u32)) + messageId;
    }
    if (!messageData->preloaded) {
        u32 size = entry->length * sizeof(u16);
        u16 *buf = GFL_HeapAllocate(HEAPID_TAIL(messageData->heapId), size, FALSE, "msgdata.c", 214);

        if (buf != NULL) {
            GFL_ArcToolSeek(messageData->arc, entry->offset + (messageData->fileOffset +
                                                               messageData->header->langOffsets[messageData->lang]));
            GFL_ArcToolReadRaw(messageData->arc, size, buf);
            GFL_StringBufCopyString(stringBuffer, buf, entry->length);
            GFL_HeapFree(buf);
        }
    } else {
        GFL_StringBufCopyString(stringBuffer, (u16 *)((u8 *)messageData->block + entry->offset), entry->length);
    }
    GFL_MessageDataDecryptStringBuffer(stringBuffer, messageId);
}

static void GFL_MessageDataDecryptStringBuffer(StringBuf *stringBuffer, u32 messageId) {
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

StringBuf *GFL_MessageDataLoadStringBufferNew(MessageData *messageData, u32 messageId) {
    MessageEntry *entry;
    StringBuf *stringBuffer;

    GFL_MessageDataUpdateLanguage(messageData);
    if (!messageData->preloaded) {
        GFL_ArcToolSeek(messageData->arc, messageData->fileOffset +
                                              messageData->header->langOffsets[messageData->lang] +
                                              (messageId * sizeof(MessageEntry) + sizeof(u32)));
        GFL_ArcToolReadRaw(messageData->arc, sizeof(MessageEntry), &messageData->entry);
        entry = &messageData->entry;
    } else {
        entry = (MessageEntry *)((u8 *)messageData->block + sizeof(u32)) + messageId;
    }
    stringBuffer = GFL_StringBufCreate(entry->length, messageData->heapId);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, stringBuffer);
    return stringBuffer;
}

u32 GFL_MessageDataGetLineCount(MessageData *messageData) {
    return messageData->header->lineCount;
}

void GFL_MessageDataLoadRawString(MessageData *messageData, u32 messageId, u16 *dest, u32 size) {
    MessageEntry *entry;
    u32 length;

    GFL_MessageDataUpdateLanguage(messageData);
    if (!messageData->preloaded) {
        GFL_ArcToolSeek(messageData->arc, messageData->fileOffset +
                                              messageData->header->langOffsets[messageData->lang] +
                                              (messageId * sizeof(MessageEntry) + sizeof(u32)));
        GFL_ArcToolReadRaw(messageData->arc, sizeof(MessageEntry), &messageData->entry);
        entry = &messageData->entry;
    } else {
        entry = (MessageEntry *)((u8 *)messageData->block + sizeof(u32)) + messageId;
    }
    length = entry->length;
    if (length > size) {
        length = size;
    }
    if (!messageData->preloaded) {
        u32 bytes = length * sizeof(u16);

        if (bytes > size * sizeof(u16)) {
            bytes = size * sizeof(u16);
        }
        GFL_ArcToolSeek(messageData->arc, entry->offset + (messageData->fileOffset +
                                                           messageData->header->langOffsets[messageData->lang]));
        GFL_ArcToolReadRaw(messageData->arc, bytes, dest);
    } else {
        u16 *src = (u16 *)((u8 *)messageData->block + entry->offset);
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

static inline u32 GFL_MessageDataGetLangOffset(const MessageData *messageData) {
    return messageData->header->langOffsets[messageData->lang];
}

static void GFL_MessageDataPreloadFull(MessageData *messageData) {
    u32 offset = GFL_MessageDataGetLangOffset(messageData);
    u32 size;

    if (messageData->arc != NULL) {
        GFL_ArcToolSeek(messageData->arc, messageData->fileOffset + offset);
        GFL_ArcToolReadRaw(messageData->arc, sizeof(u32), &size);
        GFL_ArcToolSeek(messageData->arc, messageData->fileOffset + offset);
        GFL_ArcToolReadRaw(messageData->arc, size, messageData->block);
    } else {
        messageData->block = (u8 *)messageData->header + offset;
    }
}

// Follows a change of the default language
static void GFL_MessageDataUpdateLanguage(MessageData *messageData) {
    u8 lang = GFL_MessageDataInitValidLangID(messageData->header);

    if (messageData->lang != lang) {
        messageData->lang = lang;
        if (messageData->preloaded == TRUE) {
            GFL_MessageDataPreloadFull(messageData);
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
