#ifndef POKEBW2_APP_UI_UI_MESSAGE_SEARCH_H
#define POKEBW2_APP_UI_UI_MESSAGE_SEARCH_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"

// msgsearch.c: A search of message files for the strings that start with a prefix
typedef struct MessageSearch MessageSearch;

// A string found: its message file and its line
typedef struct {
    u32 file;
    u32 line;
} MessageSearchResult;

MessageSearch *MessageSearch_Create(MessageData **files, u32 count, HeapID heapId);
void MessageSearch_Free(MessageSearch *search);
// Fills results with the strings of a file that start with prefix, up to max, and returns how many it found
u32 MessageSearch_Find(MessageSearch *search, u32 file, u32 unused, StringBuf *prefix, MessageSearchResult *results,
                       u32 max);

#endif // POKEBW2_APP_UI_UI_MESSAGE_SEARCH_H
