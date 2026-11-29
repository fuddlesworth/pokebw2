// The ROM names this file pmsi_search.c.
#include "app/easy_chat/easy_chat_input_search.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input_data.h"
#include "app/easy_chat/easy_chat_input_initial_data.h"
#include "app/ui/ui_message_search.h"
#include "constants/arc.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"

// The phrase input's search: the letters typed are kept as initials, and the words of the first letter's initial
// whose names start with them are listed. The names are ours, guessed

// The words of the others' initial that the search leaves out
#define EASY_CHAT_INPUT_SEARCH_EXCLUDED_COUNT 10
// How many words a search lists
#define EASY_CHAT_INPUT_SEARCH_RESULT_MAX 264

struct EasyChatInputSearch {
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
    u16 heapId;
    // The names of the words of each initial
    MessageData *messageData[EASY_CHAT_INPUT_INITIAL_COUNT];
    MessageSearch *search;
    MessageSearchResult results[EASY_CHAT_INPUT_SEARCH_RESULT_MAX];
    u16 words[EASY_CHAT_INPUT_SEARCH_RESULT_MAX + 2];
    StringBuf *inputString;
    u16 input[EASY_CHAT_INPUT_SEARCH_INPUT_MAX + 1];
    u8 inputLen;
    u8 resultCount;
};

static const u16 sEasyChatInputSearchExcludedWords[EASY_CHAT_INPUT_SEARCH_EXCLUDED_COUNT] = {
    1732, 1733, 1734, 1735, 1736, 1737, 1738, 1739, 1740, 1741,
};

// The message files of the words of each initial
static const u16 sEasyChatInputSearchInitialMessageFiles[EASY_CHAT_INPUT_INITIAL_COUNT] = {
    113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126,
    127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139,
};

EasyChatInputSearch *EasyChatInputSearch_Create(const EasyChatInputWork *mwk, const EasyChatInputData *dwk,
                                                HeapID heapId) {
    int i;
    EasyChatInputSearch *ss;

    ss = GFL_HeapAllocate(heapId, sizeof(EasyChatInputSearch), TRUE, "pmsi_search.c", 137);
    ss->mwk = mwk;
    ss->dwk = dwk;
    ss->heapId = heapId;
    EasyChatInputSearch_Reset(ss);
    for (i = 0; i < EASY_CHAT_INPUT_INITIAL_COUNT; i++) {
        ss->messageData[i] =
            GFL_MessageSystemLoadData(TRUE, ARCID_SYSTEM_MESSAGE, sEasyChatInputSearchInitialMessageFiles[i], heapId);
    }
    ss->search = MessageSearch_Create(ss->messageData, EASY_CHAT_INPUT_INITIAL_COUNT, ss->heapId);
    ss->inputString = GFL_StringBufCreate(27, heapId);
    return ss;
}

void EasyChatInputSearch_Delete(EasyChatInputSearch *ss) {
    int i;

    GFL_StringBufFree(ss->inputString);
    MessageSearch_Free(ss->search);
    for (i = 0; i < EASY_CHAT_INPUT_INITIAL_COUNT; i++) {
        GFL_MessageDataFree(ss->messageData[i]);
    }
    GFL_HeapFree(ss);
}

void EasyChatInputSearch_AddChar(EasyChatInputSearch *ss, u16 initial) {
    int len;

    ss->input[ss->inputLen] = initial;
    len = ss->inputLen + 1;
    ss->inputLen =
        len > EASY_CHAT_INPUT_SEARCH_INPUT_MAX - 1 ? EASY_CHAT_INPUT_SEARCH_INPUT_MAX - 1 : (len < 0 ? 0 : len);
}

BOOL EasyChatInputSearch_DelChar(EasyChatInputSearch *ss) {
    if (ss->inputLen == 0) {
        return FALSE;
    }
    if (ss->input[EASY_CHAT_INPUT_SEARCH_INPUT_MAX - 1] == EASY_CHAT_INPUT_SEARCH_INPUT_NONE) {
        ss->inputLen--;
    }
    ss->input[ss->inputLen] = EASY_CHAT_INPUT_SEARCH_INPUT_NONE;
    return TRUE;
}

u8 EasyChatInputSearch_GetInputLen(EasyChatInputSearch *ss) {
    return ss->inputLen;
}

void EasyChatInputSearch_Reset(EasyChatInputSearch *ss) {
    int i;

    for (i = 0; i < EASY_CHAT_INPUT_SEARCH_INPUT_MAX; i++) {
        ss->input[i] = EASY_CHAT_INPUT_SEARCH_INPUT_NONE;
    }
    ss->inputLen = 0;
    ss->resultCount = 0;
}

void EasyChatInputSearch_GetInputString(EasyChatInputSearch *ss, StringBuf *buf) {
    u16 str[EASY_CHAT_INPUT_SEARCH_INPUT_MAX + 1];
    int i;

    for (i = 0; i < EASY_CHAT_INPUT_SEARCH_INPUT_MAX; i++) {
        if (ss->input[i] == EASY_CHAT_INPUT_SEARCH_INPUT_NONE) {
            str[i] = GFL_StringBufGetTerminator();
            break;
        }
        str[i] = EasyChatInputInitial_GetCode(ss->input[i]);
    }
    str[EASY_CHAT_INPUT_SEARCH_INPUT_MAX] = GFL_StringBufGetTerminator();
    GFL_StringBufLoadString(buf, str);
}

BOOL EasyChatInputSearch_Search(EasyChatInputSearch *ss) {
    u32 count;
    u32 initial;
    u32 i;

    initial = ss->input[0];
    if (initial >= EASY_CHAT_INPUT_INITIAL_COUNT) {
        ss->resultCount = 0;
        return FALSE;
    }
    GFL_StringBufClear(ss->inputString);
    EasyChatInputSearch_GetInputString(ss, ss->inputString);
    if (initial == EASY_CHAT_INPUT_INITIAL_COUNT - 1) {
        count = GFL_MessageDataGetLineCount(ss->messageData[initial]);
        u32 n = 0;
        u16 words[EASY_CHAT_INPUT_SEARCH_RESULT_MAX + 1] = { 0 };

        for (i = 0; i < count; i++) {
            u16 word = EasyChatInputData_GetInitialWordCode(ss->dwk, initial, i);
            BOOL excluded = FALSE;
            u32 j;

            for (j = 0; j < EASY_CHAT_INPUT_SEARCH_EXCLUDED_COUNT; j++) {
                if (word == sEasyChatInputSearchExcludedWords[j]) {
                    excluded = TRUE;
                    break;
                }
            }
            if (!excluded) {
                ss->results[n].file = initial;
                ss->results[n].line = i;
                words[n] = word;
                n++;
            }
        }
        words[n] = EasyChatInputData_GetEndWord(ss->dwk);
        ss->resultCount = EasyChatInputData_CountTableWords(ss->dwk, words, ss->words);
        if (ss->resultCount) {
            return TRUE;
        }
        return FALSE;
    } else {
        u16 words[EASY_CHAT_INPUT_SEARCH_RESULT_MAX + 1] = { 0 };
        u32 n;

        n = MessageSearch_Find(ss->search, initial, 0, ss->inputString, ss->results, EASY_CHAT_INPUT_SEARCH_RESULT_MAX);
        for (i = 0; i < n; i++) {
            words[i] = EasyChatInputData_GetInitialWordCode(ss->dwk, initial, ss->results[i].line);
        }
        words[n] = EasyChatInputData_GetEndWord(ss->dwk);
        ss->resultCount = EasyChatInputData_CountTableWords(ss->dwk, words, ss->words);
        if (ss->resultCount) {
            return TRUE;
        }
        return FALSE;
    }
}

u8 EasyChatInputSearch_GetResultCount(EasyChatInputSearch *ss) {
    return ss->resultCount;
}

void EasyChatInputSearch_GetResultString(EasyChatInputSearch *ss, u8 index, StringBuf *buf) {
    EasyChatInputData_GetWordString(ss->dwk, ss->words[index], buf);
}

u16 EasyChatInputSearch_GetResultWord(EasyChatInputSearch *ss, u32 index) {
    return ss->words[index];
}
