#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_SEARCH_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_SEARCH_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// The phrase input's search, of overlay 185's pmsi_search.c: the player types the first letters of a word, and the
// search lists the unlocked words that start with them. The names are ours, guessed

// How many letters the player can type
#define EASY_CHAT_INPUT_SEARCH_INPUT_MAX 13
// No letter
#define EASY_CHAT_INPUT_SEARCH_INPUT_NONE 0xff

PMSISearch *EasyChatInputSearch_Create(const PMSInputWork *mwk, const PMSInputData *dwk, HeapID heapId);
void EasyChatInputSearch_Delete(PMSISearch *ss);
// Types the letter of an initial
void EasyChatInputSearch_AddChar(PMSISearch *ss, u16 initial);
// Erases the last letter, or returns FALSE if there is none
BOOL EasyChatInputSearch_DelChar(PMSISearch *ss);
u8 EasyChatInputSearch_GetInputLen(PMSISearch *ss);
void EasyChatInputSearch_Reset(PMSISearch *ss);
// The letters typed
void EasyChatInputSearch_GetInputString(PMSISearch *ss, StrBuf *buf);
// Lists the words that start with the letters typed, and returns whether there are any
BOOL EasyChatInputSearch_Search(PMSISearch *ss);
u8 EasyChatInputSearch_GetResultCount(PMSISearch *ss);
void EasyChatInputSearch_GetResultString(PMSISearch *ss, u8 index, StrBuf *buf);
u16 EasyChatInputSearch_GetResultWord(PMSISearch *ss, u32 index);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_SEARCH_H
