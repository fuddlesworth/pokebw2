// msgsearch.c: finding the lines of a message file that start with a prefix, as the easy chat input searches its words

#include "app/ui/ui_message_search.h"
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/mi.h"

struct MessageSearch {
    StringBuf *line;
    u32 count;
    MessageData *files[];
};

static BOOL StartsWith(const StringBuf *str, const StringBuf *prefix, u32 length);

MessageSearch *MessageSearch_Create(MessageData **files, u32 count, HeapID heapId) {
    u32 size = sizeof(MessageSearch) + count * sizeof(MessageData *);
    MessageSearch *search = GFL_HeapAllocate(heapId, size, FALSE, "msgsearch.c", 64);
    u32 i;

    MI_CpuFill8(search, 0, size);
    search->count = count;
    for (i = 0; i < count; i++) {
        search->files[i] = files[i];
    }
    search->line = GFL_StringBufCreate(128, heapId);
    return search;
}

void MessageSearch_Free(MessageSearch *search) {
    GFL_StringBufFree(search->line);
    GFL_HeapFree(search);
}

u32 MessageSearch_Find(MessageSearch *search, u32 file, u32 unused, StringBuf *prefix, MessageSearchResult *results,
                       u32 max) {
    u32 found = 0;
    u32 line;
    u32 stored;
    u32 lineCount;
    MessageData *messageData;
    u32 length = GFL_StringBufGetCharCount(prefix);

    MIi_CpuClear32(0xffffffff, results, max * sizeof(MessageSearchResult));
    if (length != 0) {
        lineCount = GFL_MessageDataGetLineCount(search->files[file]);
        messageData = search->files[file];
        line = 0;
        stored = 0;
        for (;;) {
            if (line >= lineCount || stored >= max) {
                break;
            }
            GFL_MessageDataLoadStringBuffer(messageData, line, search->line);
            if (StartsWith(prefix, search->line, GFL_StringBufGetCharCount(prefix))) {
                if (stored < max) {
                    results[stored].file = file;
                    results[stored].line = line;
                    stored++;
                }
                found++;
            }
            line++;
        }
    }
    return found;
}

static BOOL StartsWith(const StringBuf *str, const StringBuf *prefix, u32 length) {
    const u16 *a;
    const u16 *b;
    u32 i;

    if (GFL_StringBufGetCharCount(str) < length) {
        return FALSE;
    }
    if (GFL_StringBufGetCharCount(prefix) < length) {
        return FALSE;
    }
    a = GFL_StringBufGetStringPtr(str);
    b = GFL_StringBufGetStringPtr(prefix);
    for (i = 0; i < length; i++) {
        if (*a++ != *b++) {
            return FALSE;
        }
    }
    return TRUE;
}
