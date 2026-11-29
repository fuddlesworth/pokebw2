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

EasyChatInputSearch *EasyChatInputSearch_Create(const EasyChatInputWork *mwk, const EasyChatInputData *dwk,
                                                HeapID heapId);
void EasyChatInputSearch_Delete(EasyChatInputSearch *ss);
// Types the letter of an initial
void EasyChatInputSearch_AddChar(EasyChatInputSearch *ss, u16 initial);
// Erases the last letter, or returns FALSE if there is none
BOOL EasyChatInputSearch_DelChar(EasyChatInputSearch *ss);
u8 EasyChatInputSearch_GetInputLen(EasyChatInputSearch *ss);
void EasyChatInputSearch_Reset(EasyChatInputSearch *ss);
// The letters typed
void EasyChatInputSearch_GetInputString(EasyChatInputSearch *ss, StringBuf *buf);
// Lists the words that start with the letters typed, and returns whether there are any
BOOL EasyChatInputSearch_Search(EasyChatInputSearch *ss);
u8 EasyChatInputSearch_GetResultCount(EasyChatInputSearch *ss);
void EasyChatInputSearch_GetResultString(EasyChatInputSearch *ss, u8 index, StringBuf *buf);
u16 EasyChatInputSearch_GetResultWord(EasyChatInputSearch *ss, u32 index);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_SEARCH_H
