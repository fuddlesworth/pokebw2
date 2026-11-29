#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_DATA_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_DATA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The words that the phrase input offers, of overlay 185's pms_input_data.c: which words of each category and of each
// initial the player has unlocked. The names are ours, guessed

// The categories of words
#define EASY_CHAT_INPUT_CATEGORY_COUNT 12
// The initials the words are sorted by, A to Z and the others
#define EASY_CHAT_INPUT_INITIAL_COUNT 27

// The marks in the word tables: a group of words shown as one, and the end of a table
#define EASY_CHAT_WORD_DUPLICATE 0xfffe
#define EASY_CHAT_WORD_END 0xffff

EasyChatInputData *EasyChatInputData_Create(u32 heapId, const EasyChatInputParam *param);
void EasyChatInputData_Delete(EasyChatInputData *data);
u32 EasyChatInputData_GetCategoryWordCount(const EasyChatInputData *data, u32 category);
void EasyChatInputData_GetCategoryWord(const EasyChatInputData *data, u32 category, u32 index, StringBuf *buf);
u16 EasyChatInputData_GetCategoryWordCode(const EasyChatInputData *data, u32 category, u32 index);
// Copies the unlocked words of a table to dst, and returns how many
u32 EasyChatInputData_CountTableWords(const EasyChatInputData *data, const u16 *table, u16 *dst);
// The word at a position of an initial's table, or 0
u16 EasyChatInputData_GetInitialWordCode(const EasyChatInputData *data, u32 initial, u32 index);
void EasyChatInputData_GetWordString(const EasyChatInputData *data, u16 word, StringBuf *buf);
u16 EasyChatInputData_GetEndWord(const EasyChatInputData *data);

// Categories 2, 4, 8, 9 and 10, whose words are always unlocked. Nothing reads them
#define EASY_CHAT_INPUT_FIXED_CATEGORY_COUNT 5
extern const u8 EASY_CHAT_INPUT_FIXED_CATEGORIES[EASY_CHAT_INPUT_FIXED_CATEGORY_COUNT];

// Reconstructed, not known from the ROM. MWCC puts the table above in the same section as the file's other data, as
// the original has it, only when some code reads it before its definition, even code it never emits. Nothing calls
// this accessor
static inline u32 EasyChatInputData_GetFixedCategory(u32 index) {
    return EASY_CHAT_INPUT_FIXED_CATEGORIES[index];
}

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_DATA_H
