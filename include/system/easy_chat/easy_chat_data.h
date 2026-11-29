#ifndef POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_DATA_H
#define POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_DATA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// Sentence banks for mail templates and word formatting; word-format record 1 is blank.
enum {
    EASY_CHAT_SENTENCE_TYPE_MAIL_TEMPLATES = 5,
    EASY_CHAT_SENTENCE_TYPE_WORD_FORMAT = 6,
};

// Sentences (pms_data.c, a guessed name): a sentence from one of the message files of sentence types, with up to two
// words filled into its word set commands, as trainers' greetings and the mail use them

// The sentence types, the message file each one's sentences are in
#define EASY_CHAT_SENTENCE_TYPE_COUNT 7
// Up to two words fill a sentence
#define EASY_CHAT_SENTENCE_WORD_MAX 2

struct PMSData {
    // EASY_CHAT_WORD_NULL when the sentence is empty
    u16 type;
    u16 id;
    u16 words[EASY_CHAT_SENTENCE_WORD_MAX];
};

void EasyChatData_Clear(PMSData *data);
void EasyChatData_Init(PMSData *data, u16 type);
void EasyChatData_InitWithSentence(PMSData *data, u16 type, u16 id);
// One of four fixed sentences
void EasyChatData_InitPreset(PMSData *data, u32 preset);
void EasyChatData_InitGreeting(PMSData *data);
StrBuf *EasyChatData_ToString(const PMSData *data, u32 heapId);
// The sentence with its first wordCount words filled in
StrBuf *EasyChatData_ToStringWithWords(const PMSData *data, u32 heapId, int wordCount);
// The sentence without its words filled in
StrBuf *EasyChatData_GetSentenceString(const PMSData *data, u32 heapId);
BOOL EasyChatData_IsNotEmpty(const PMSData *data);
// Whether every word the sentence has a command for is filled in
BOOL EasyChatData_IsComplete(const PMSData *data, HeapID heapId);
u16 EasyChatData_GetWordIndex(const PMSData *data, u32 index);
u16 EasyChatData_GetWord(const PMSData *data, u32 index);
BOOL EasyChatData_IsWordNumber(const PMSData *data, u32 index);
BOOL EasyChatWord_IsNumber(u16 word);
int EasyChatWord_GetNumber(u16 word);
u16 EasyChatData_GetType(const PMSData *data);
u16 EasyChatData_GetID(const PMSData *data);
BOOL EasyChatData_Equals(const PMSData *data, const PMSData *other);
void EasyChatData_Copy(PMSData *dest, const PMSData *src);
// The number of sentences of a type
u32 EasyChatData_GetSentenceCount(u32 type);
void EasyChatData_SetSentence(PMSData *data, u32 type, u32 id);
void EasyChatData_SetWord(PMSData *data, u32 index, u16 word);
// Empties the words the sentence has no command for
void EasyChatData_ClearUnusedWords(PMSData *data, HeapID heapId);
BOOL EasyChatData_IsValid(const PMSData *data, u32 heapId);
// Replaces an invalid sentence or word with a default one, and returns whether all of it was valid
BOOL EasyChatData_Validate(PMSData *data, BOOL allowEmpty, HeapID heapId);
BOOL EasyChatWord_Validate(u16 *word, BOOL allowEmpty, BOOL allowNumber);
BOOL EasyChatNumber_Validate(int *number, BOOL allowZero);

#endif // POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_DATA_H
