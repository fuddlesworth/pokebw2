#ifndef POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_WORD_H
#define POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_WORD_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/save_data/save_data_save_control.h"

// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except the ones config/names.txt records

// The words that fill sentences (pms_word.c): each is a message of one of the word categories' message files,
// numbered across the categories in order and named in constants/pms_words.h, and the save block of sentences and
// language flags

// No word
#define EASY_CHAT_WORD_NULL 0xffff
// A word with this bit set is a number, in its low bits, rather than a message
#define EASY_CHAT_WORD_NUMBER_SHIFT 11
#define EASY_CHAT_WORD_INDEX_MASK 0x7ff

// The word categories, each with a message file
#define EASY_CHAT_WORD_CATEGORY_COUNT 13

// The message files of the word categories, loaded for a while
EasyChatWordBank *EasyChatWordBank_Create(u32 heapId);
void EasyChatWordBank_Free(EasyChatWordBank *bank);
void EasyChatWordBank_LoadWord(EasyChatWordBank *bank, u16 word, StringBuf *stringBuffer);
// Loads one word, or clears the string for EASY_CHAT_WORD_NULL
void loadSayingToString(u16 saying, StringBuf *stringBuffer, HeapID heapId);
// The word that message index of message file fileId is, or EASY_CHAT_WORD_NULL
u16 EasyChatWord_FromMessage(u16 fileId, u16 index);
// The category and message index of a word, FALSE if it is past the last category
BOOL EasyChatWord_GetMessage(u32 word, u32 *category, u32 *index);
EasyChatData *EasyChatWordSave_GetSentence(EasyChatWordSave *save, int index);
void EasyChatWordSave_SetSentence(EasyChatWordSave *save, int index, const EasyChatData *sentence);
u32 EasyChatWordSave_GetSize(void);
void EasyChatWordSave_Init(EasyChatWordSave *save);
EasyChatWordSave *getDexBlkAddress(SaveControl *save);
// A flag for each of seven languages, by their order in the save's language table; a new save sets the game's own
BOOL EasyChatWordSave_GetLanguageFlag(EasyChatWordSave *save, u32 bit);
void EasyChatWordSave_SetLanguageFlag(EasyChatWordSave *save, u32 bit);
// Whether two words are the same word, or two of a group of words that count as the same
BOOL EasyChatWord_AreEquivalent(u16 word, u16 other);

#endif // POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_WORD_H
